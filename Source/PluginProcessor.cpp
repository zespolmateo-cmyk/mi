#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace mmm;

MateoMicModelerAudioProcessor::MateoMicModelerAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, &undoManager, "MateoMicModeler", createLayout())
{
    for (int i = 0; i < kNumParams; ++i)
    {
        params.push_back (apvts.getParameter (paramDefs()[(size_t) i].id));
        raw.push_back (apvts.getRawParameterValue (paramDefs()[(size_t) i].id));
        jassert (params.back() != nullptr && raw.back() != nullptr);
    }
    for (auto& c : ccMap) c.store (-1);
    addListener (this);
    setPresetName ("Default");
    startTimerHz (30);
}

MateoMicModelerAudioProcessor::~MateoMicModelerAudioProcessor()
{
    stopTimer();
    removeListener (this);
    aiPool.removeAllJobs (true, 20000);
}

bool MateoMicModelerAudioProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet(), in = l.getMainInputChannelSet();
    const auto mono = juce::AudioChannelSet::mono(), stereo = juce::AudioChannelSet::stereo();
    if (out != mono && out != stereo) return false;
    if (in != mono && in != stereo) return false;
    if (out == mono && in != mono) return false;
    return true;
}

void MateoMicModelerAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    prepared = false;
    engine.prepare (sampleRate, samplesPerBlock, getChannelCountOfBus (true, 0), getChannelCountOfBus (false, 0));
    analyzer.prepare (sampleRate);
    anBuf.assign ((size_t) std::max (512, samplesPerBlock) * 2, 0.0f);
    setLatencySamples (engine.getLatencySamples());
    prepared = true;
}

void MateoMicModelerAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    if (! prepared.load (std::memory_order_relaxed)) { buffer.clear(); return; }

    // MIDI learn / kontrolery sprzętowe
    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
        if (! m.isController()) continue;
        const int cc = m.getControllerNumber(), t = learnTarget.load();
        int idx = -1; float val = 0.0f;
        if (midiLearnMode.load() && t >= 0) { idx = -2 - cc; val = (float) t; }
        else if (ccMap[cc].load() >= 0)     { idx = ccMap[cc].load(); val = (float) m.getControllerValue() / 127.0f; }
        if (idx != -1)
        {
            int s1, n1, s2, n2;
            ccFifo.prepareToWrite (1, s1, n1, s2, n2);
            if (n1 > 0) ccEvents[(size_t) s1] = { idx, val }; else if (n2 > 0) ccEvents[(size_t) s2] = { idx, val };
            ccFifo.finishedWrite (n1 + n2);
        }
    }

    for (int i = 0; i < kNumParams; ++i) blockValues[(size_t) i] = raw[(size_t) i]->load (std::memory_order_relaxed);

    auto inBus = getBusBuffer (buffer, true, 0);
    auto outBus = getBusBuffer (buffer, false, 0);
    const int numIn = std::min (2, inBus.getNumChannels()), numOut = std::min (2, outBus.getNumChannels());

    // AI: nasłuch wejścia
    if (analyzer.isRunning() && numIn > 0 && n * 2 <= (int) anBuf.size())
    {
        float* l = anBuf.data(); float* r = anBuf.data() + n;
        for (int i = 0; i < n; ++i)
        {
            l[i] = inBus.getSample (0, i);
            r[i] = numIn > 1 ? inBus.getSample (1, i) : l[i];
        }
        analyzer.process (l, r, n);
    }

    const float* in[2] { nullptr, nullptr };
    float* out[2] { nullptr, nullptr };
    for (int c = 0; c < numIn; ++c) in[c] = inBus.getReadPointer (c);
    for (int c = 0; c < numOut; ++c) out[c] = outBus.getWritePointer (c);
    engine.process (in, numIn, out, numOut, n, blockValues);
    for (int c = numOut; c < outBus.getNumChannels(); ++c) outBus.clear (c, 0, n);
}

// ---- parametry i presety ----------------------------------------------------------------------
void MateoMicModelerAudioProcessor::setValue (int i, float real)
{
    auto* p = params[(size_t) i];
    const float nrm = p->convertTo0to1 (real);
    if (std::abs (p->getValue() - nrm) < 1.0e-7f) return;
    p->beginChangeGesture();
    p->setValueNotifyingHost (nrm);
    p->endChangeGesture();
}

Values MateoMicModelerAudioProcessor::currentValues() const
{
    Values v {};
    for (int i = 0; i < kNumParams; ++i) v[(size_t) i] = raw[(size_t) i]->load();
    return v;
}

void MateoMicModelerAudioProcessor::applyValues (const Values& v, const juce::String& undoName)
{
    undoManager.beginNewTransaction (undoName);
    for (int i = 0; i < kNumParams; ++i) setValue (i, v[(size_t) i]);
}

void MateoMicModelerAudioProcessor::loadPreset (int index)
{
    if (! juce::isPositiveAndBelow (index, library.size())) return;
    applyValues (library.valuesFor (index, currentValues()), "Preset");
    setPresetName (library[index].name);
}

void MateoMicModelerAudioProcessor::stepPreset (int delta)
{
    if (library.size() == 0) return;
    const int cur = library.indexOf (getPresetName());
    const int n = library.size();
    const int next = cur < 0 ? (delta > 0 ? 0 : n - 1) : (cur + delta + n) % n;
    loadPreset (next);
}

void MateoMicModelerAudioProcessor::saveUserPreset (const juce::String& name)
{
    library.saveUser (name, currentValues());
    setPresetName (name);
}

// ---- timer: MIDI learn --------------------------------------------------------------------------
void MateoMicModelerAudioProcessor::timerCallback()
{
    if (engine.takeLatencyChange()) setLatencySamples (engine.getLatencySamples());

    int s1, n1, s2, n2;
    ccFifo.prepareToRead (ccFifo.getNumReady(), s1, n1, s2, n2);
    auto handle = [this] (const std::pair<int, float>& e)
    {
        if (e.first <= -2)
        {
            const int cc = -2 - e.first, t = (int) e.second;
            for (auto& c : ccMap) if (c.load() == t) c.store (-1);
            ccMap[cc].store (t);
            learnTarget.store (-1);
            writeLearn();
        }
        else if (juce::isPositiveAndBelow (e.first, kNumParams)) params[(size_t) e.first]->setValueNotifyingHost (e.second);
    };
    for (int i = 0; i < n1; ++i) handle (ccEvents[(size_t) (s1 + i)]);
    for (int i = 0; i < n2; ++i) handle (ccEvents[(size_t) (s2 + i)]);
    ccFifo.finishedRead (n1 + n2);
}

int MateoMicModelerAudioProcessor::getCCFor (int p) const
{
    for (int cc = 0; cc < 128; ++cc) if (ccMap[cc].load() == p) return cc;
    return -1;
}

void MateoMicModelerAudioProcessor::clearLearn (int p)
{
    for (auto& c : ccMap) if (c.load() == p) c.store (-1);
    writeLearn();
}

void MateoMicModelerAudioProcessor::writeLearn()
{
    auto ml = apvts.state.getChildWithName ("MIDILEARN");
    if (! ml.isValid()) { ml = juce::ValueTree ("MIDILEARN"); apvts.state.appendChild (ml, nullptr); }
    ml.removeAllProperties (nullptr);
    for (int cc = 0; cc < 128; ++cc)
        if (const int p = ccMap[cc].load(); p >= 0) ml.setProperty ("cc" + juce::String (cc), paramDefs()[(size_t) p].id, nullptr);
}

void MateoMicModelerAudioProcessor::readLearn()
{
    for (auto& c : ccMap) c.store (-1);
    auto ml = apvts.state.getChildWithName ("MIDILEARN");
    for (int i = 0; i < ml.getNumProperties(); ++i)
    {
        const int cc = ml.getPropertyName (i).toString().substring (2).getIntValue();
        const int p = paramIndex (ml.getProperty (ml.getPropertyName (i)).toString());
        if (juce::isPositiveAndBelow (cc, 128) && p >= 0) ccMap[cc].store (p);
    }
}

// ---- AI -----------------------------------------------------------------------------------------
void MateoMicModelerAudioProcessor::launchAI (AnalysisResult r, int target, int character)
{
    if (aiThinking.exchange (true)) return;
    aiReady = false;
    aiProgress = 0.05f;
    const auto cur = currentValues();
    aiPool.addJob ([this, r = std::move (r), target, character, cur]
    {
        auto s = MicAI::suggest (r, target, character, cur, &aiProgress);
        { const juce::ScopedLock sl (aiLock); aiResult = std::move (s); }
        aiReady = true;
        aiThinking = false;
    });
}

bool MateoMicModelerAudioProcessor::takeAISuggestion (MicAI::Suggestion& out)
{
    if (! aiReady.exchange (false)) return false;
    const juce::ScopedLock sl (aiLock);
    out = aiResult;
    return true;
}

void MateoMicModelerAudioProcessor::applyAI (const MicAI::Suggestion& s)
{
    aiBackup = currentValues();
    aiBackupName = getPresetName();
    aiBackupValid = true;
    applyValues (s.values, "AI");
    setPresetName (s.name);
}

void MateoMicModelerAudioProcessor::undoAI()
{
    if (! aiBackupValid) return;
    applyValues (aiBackup, "Undo AI");
    setPresetName (aiBackupName);
    aiBackupValid = false;
}

// ---- A/B ------------------------------------------------------------------------------------------
void MateoMicModelerAudioProcessor::selectAB (int slot)
{
    slot = juce::jlimit (0, 1, slot);
    if (slot == abSlot) return;
    abValues[abSlot] = currentValues(); abNames[abSlot] = getPresetName(); abValid[abSlot] = true;
    abSlot = slot;
    if (abValid[slot]) { applyValues (abValues[slot], "A/B"); setPresetName (abNames[slot]); }
}

void MateoMicModelerAudioProcessor::copyAB()
{
    abValues[1 - abSlot] = currentValues(); abNames[1 - abSlot] = getPresetName(); abValid[1 - abSlot] = true;
}

// ---- UI -------------------------------------------------------------------------------------------
juce::ValueTree MateoMicModelerAudioProcessor::ui()
{
    auto u = apvts.state.getChildWithName ("UI");
    if (! u.isValid()) { u = juce::ValueTree ("UI"); apvts.state.appendChild (u, nullptr); }
    return u;
}

int  MateoMicModelerAudioProcessor::getUiSize() const { return (int) apvts.state.getChildWithName ("UI").getProperty ("size", 1); }
void MateoMicModelerAudioProcessor::setUiSize (int s) { ui().setProperty ("size", s, nullptr); }
bool MateoMicModelerAudioProcessor::getGpu() const    { return (bool) apvts.state.getChildWithName ("UI").getProperty ("gpu", defaultGpu()); }
void MateoMicModelerAudioProcessor::setGpu (bool on)  { ui().setProperty ("gpu", on, nullptr); }

bool MateoMicModelerAudioProcessor::getShowInfo() const { return (bool) apvts.state.getChildWithName ("UI").getProperty ("info", false); }
void MateoMicModelerAudioProcessor::setShowInfo (bool on) { ui().setProperty ("info", on, nullptr); }

bool MateoMicModelerAudioProcessor::defaultGpu()
{
   #if JUCE_WINDOWS
    return true;
   #else
    return false;
   #endif
}

// ---- stan -------------------------------------------------------------------------------------------
void MateoMicModelerAudioProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    writeLearn();
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, dest);
}

void MateoMicModelerAudioProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            readLearn();
            undoManager.clearUndoHistory();
        }
}

juce::AudioProcessorEditor* MateoMicModelerAudioProcessor::createEditor() { return new MateoMicModelerAudioProcessorEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MateoMicModelerAudioProcessor(); }
