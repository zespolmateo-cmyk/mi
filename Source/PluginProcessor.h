#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Common/Params.h"
#include "DSP/MicEngine.h"
#include "AI/AIAnalyzer.h"
#include "AI/MicAI.h"
#include "Presets/PresetLibrary.h"

class MateoMicModelerAudioProcessor : public juce::AudioProcessor,
                                      private juce::AudioProcessorListener,
                                      private juce::Timer
{
public:
    MateoMicModelerAudioProcessor();
    ~MateoMicModelerAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override  { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.1; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    juce::AudioProcessorParameter* getBypassParameter() const override { return params[mmm::pBypass]; }

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // ---- dla GUI ----
    juce::UndoManager undoManager { 30000, 60 };
    juce::AudioProcessorValueTreeState apvts;
    mmm::PresetLibrary library;
    mmm::MicEngine engine;
    mmm::AIAnalyzer analyzer;

    juce::RangedAudioParameter* param (int i) const { return params[(size_t) i]; }
    float getValue (int i) const { return raw[(size_t) i]->load(); }
    void  setValue (int i, float real);
    mmm::Values currentValues() const;
    void  applyValues (const mmm::Values& v, const juce::String& undoName);

    void loadPreset (int index);
    void stepPreset (int delta);
    void saveUserPreset (const juce::String& name);
    juce::String getPresetName() const { return apvts.state.getProperty ("presetName", "Default").toString(); }
    void setPresetName (const juce::String& n) { apvts.state.setProperty ("presetName", n, nullptr); }

    bool isStereoInput() const { return getChannelCountOfBus (true, 0) >= 2; }

    // AI
    void launchAI (mmm::AnalysisResult r, int target, int character);
    bool isAIThinking() const { return aiThinking.load(); }
    float getAIProgress() const { return aiProgress.load(); }
    bool takeAISuggestion (mmm::MicAI::Suggestion& out);
    void applyAI (const mmm::MicAI::Suggestion& s);
    void undoAI();
    bool canUndoAI() const { return aiBackupValid; }

    // A/B
    void selectAB (int slot);
    void copyAB();
    int getABSlot() const { return abSlot; }

    // MIDI learn
    std::atomic<bool> midiLearnMode { false };
    void setLearnTarget (int p) { learnTarget.store (p); }
    int  getLearnTarget() const { return learnTarget.load(); }
    int  getCCFor (int p) const;
    void clearLearn (int p);

    // UI
    int getUiSize() const;
    void setUiSize (int s);
    bool getGpu() const;
    void setGpu (bool on);
    bool getShowInfo() const;
    void setShowInfo (bool on);
    static bool defaultGpu();

private:
    void timerCallback() override;
    void audioProcessorParameterChanged (juce::AudioProcessor*, int, float) override {}
    void audioProcessorChanged (juce::AudioProcessor*, const juce::AudioProcessorListener::ChangeDetails&) override {}
    void audioProcessorParameterChangeGestureBegin (juce::AudioProcessor*, int) override { undoManager.beginNewTransaction(); }
    void writeLearn();
    void readLearn();
    juce::ValueTree ui();

    std::vector<juce::RangedAudioParameter*> params;
    std::vector<std::atomic<float>*> raw;
    mmm::Values blockValues {};
    std::atomic<bool> prepared { false };
    std::vector<float> anBuf;

    std::atomic<int> ccMap[128];
    std::atomic<int> learnTarget { -1 };
    juce::AbstractFifo ccFifo { 256 };
    std::array<std::pair<int, float>, 256> ccEvents {};

    juce::ThreadPool aiPool { juce::ThreadPoolOptions{}.withNumberOfThreads (1).withThreadName ("Mateo Mic AI") };
    juce::CriticalSection aiLock;
    mmm::MicAI::Suggestion aiResult;
    std::atomic<bool> aiThinking { false }, aiReady { false };
    std::atomic<float> aiProgress { 0.0f };
    mmm::Values aiBackup {};
    juce::String aiBackupName;
    bool aiBackupValid = false;

    mmm::Values abValues[2] {};
    juce::String abNames[2];
    bool abValid[2] { false, false };
    int abSlot = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MateoMicModelerAudioProcessor)
};
