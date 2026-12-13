#include "PluginEditor.h"

using namespace mmm;
using namespace juce;

namespace
{
    constexpr int kWood = 22;
    const Rectangle<int> rHeader { 30, 28, 1340, 56 };
    const Rectangle<int> rSource { 30, 92, 232, 302 };
    const Rectangle<int> rCount  { 30, 400, 232, 68 };
    const Rectangle<int> rPolar  { 30, 474, 232, 232 };
    const Rectangle<int> rOut    { 30, 712, 232, 140 };
    const Rectangle<int> rStage  { 270, 92, 770, 402 };
    const Rectangle<int> rStrips { 270, 500, 770, 206 };
    const Rectangle<int> rResp   { 270, 712, 770, 140 };
    const Rectangle<int> rRack   { 1048, 92, 322, 760 };
    const float kScales[] = { 0.8f, 1.0f, 1.25f, 1.5f, 2.0f };
}

MateoMicModelerAudioProcessorEditor::MateoMicModelerAudioProcessorEditor (MateoMicModelerAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p), ctx (p),
      source (ctx, loader),
      srcAmt (ctx, pSourceAmt, "KOREKTA"), inTrim (ctx, pInTrim, PL ("WEJŚCIE")),
      rumble (ctx, pRumble, { "Off", "40", "60", "80", "120", "160" }, Pal::ledAmber),
      micCount (ctx, pMicCount, { "1", "2", "3", "4" }, Pal::gold),
      inMeter (ctx, [this] (int c) { return proc.engine.inPeak[c].load(); }, 2, "IN"),
      outMeter (ctx, [this] (int c) { return proc.engine.outPeak[c].load(); }, 2, "OUT"),
      stage (ctx, loader), polar (ctx), response (ctx), rack (ctx),
      width (ctx, pWidth, PL ("SZEROKOŚĆ")), mix (ctx, pMix, "MIX"), output (ctx, pOutput, PL ("WYJŚCIE")),
      autoGain (ctx, pAutoGain, "AUTO"), hq (ctx, pHQ, "HQ 4x", Pal::ledAmber), bypass (ctx, pBypass, "BYPASS", Pal::ledRed),
      browser (ctx, loader), aiPanel (ctx)
{
    setLookAndFeel (&lnf);
    addAndMakeVisible (root);
    root.setBounds (0, 0, baseW, baseH);

    for (int s = 0; s < kNumSlots; ++s) root.addChildComponent (strips.add (new SlotStrip (ctx, s)));
    for (auto* c : std::initializer_list<Component*> {
            &presetName, &presetPrev, &presetNext, &saveB, &undoB, &redoB, &abA, &abB, &abCopy, &aiB, &infoB, &learnB, &sizeB,
            &source, &srcAmt, &inTrim, &rumble, &micCount, &inMeter, &outMeter, &stage, &polar, &response, &rack,
            &width, &mix, &output, &autoGain, &hq, &bypass })
        root.addAndMakeVisible (c);
    root.addChildComponent (browser);
    root.addChildComponent (aiPanel);

    ctx.openMicBrowser = [this] (int slot) { browser.open (slot); };

    saveB.setButtonText (PL ("ZAPISZ"));
    presetName.onClick = [this] { showPresetMenu(); };
    presetPrev.onClick = [this] { proc.stepPreset (-1); };
    presetNext.onClick = [this] { proc.stepPreset (1); };
    saveB.onClick = [this] { savePreset(); };
    undoB.onClick = [this] { proc.undoManager.undo(); };
    redoB.onClick = [this] { proc.undoManager.redo(); };
    for (auto* b : { &abA, &abB }) { b->setClickingTogglesState (true); b->setRadioGroupId (11); b->getProperties().set ("noLed", true); }
    abA.setToggleState (proc.getABSlot() == 0, dontSendNotification);
    abB.setToggleState (proc.getABSlot() == 1, dontSendNotification);
    abA.onClick = [this] { if (abA.getToggleState()) proc.selectAB (0); };
    abB.onClick = [this] { if (abB.getToggleState()) proc.selectAB (1); };
    abCopy.onClick = [this] { proc.copyAB(); };
    aiB.onClick = [this] { aiPanel.open(); };
    infoB.setClickingTogglesState (true);
    infoB.getProperties().set ("noLed", true);
    infoB.setToggleState (proc.getShowInfo(), dontSendNotification);
    infoB.onClick = [this] { proc.setShowInfo (infoB.getToggleState()); };
    learnB.setClickingTogglesState (true);
    learnB.onClick = [this] { proc.midiLearnMode = learnB.getToggleState(); if (! learnB.getToggleState()) proc.setLearnTarget (-1); };
    sizeB.onClick = [this] { showSizeMenu(); };

    setHelp (presetName, PL ("Kliknij: lista presetów fabrycznych i Twoich (kategorie)."));
    setHelp (presetPrev, PL ("Poprzedni preset"));
    setHelp (presetNext, PL ("Następny preset"));
    setHelp (saveB, PL ("Zapisz bieżące ustawienia jako własny preset"));
    setHelp (undoB, PL ("Cofnij (Ctrl+Z)"));
    setHelp (redoB, PL ("Ponów (Ctrl+Shift+Z)"));
    setHelp (abA, PL ("Porównanie A/B: ustawienie A"));
    setHelp (abB, PL ("Porównanie A/B: ustawienie B"));
    setHelp (abCopy, PL ("Skopiuj bieżące ustawienie do drugiego slotu A/B"));
    setHelp (aiB, PL ("AI - sztuczna inteligencja słucha nagrania i dobiera mikrofon(y), preamp i ustawienia"));
    setHelp (infoB, PL ("Pokaż / ukryj opisy mikrofonów na scenie"));
    setHelp (learnB, PL ("MIDI Learn / kontroler sprzętowy: kliknij pokrętło i porusz kontrolerem"));
    setHelp (sizeB, PL ("Rozmiar okna (do 4K), pełny ekran, akceleracja GPU"));
    setHelp (srcAmt, PL ("KOREKTA: jak mocno kompensować barwę mikrofonu źródłowego (0 = wcale, 100 % = pełna korekta)."));
    setHelp (inTrim, PL ("WEJŚCIE: poziom sygnału przed modelowaniem (wpływa na nasycenie lamp i preampu)."));
    setHelp (rumble, PL ("Filtr dudnienia na wejściu (Hz) - usuwa stuki statywu i niskie szumy."));
    setHelp (micCount, PL ("Ile mikrofonów jednocześnie (1-4). Mieszaj ich charakterystyki pokrętłami POZIOM, PANORAMA i ODLEGŁOŚĆ."));
    setHelp (width, PL ("Szerokość stereo (M/S) całego wyjścia."));
    setHelp (mix, PL ("MIX: równoległe mieszanie z sygnałem bez modelowania."));
    setHelp (output, PL ("Poziom wyjścia (±12 dB)."));
    setHelp (autoGain, PL ("AUTO GAIN: wyrównuje głośność, aby porównywać mikrofony uczciwie (wolno, bez pompowania)."));
    setHelp (hq, PL ("HQ: 4x nadpróbkowanie preampu (mniej aliasingu przy mocnym przesterze, więcej CPU)."));
    setHelp (bypass, PL ("Bypass (płynny, z kompensacją opóźnienia)."));

    constrainer.setFixedAspectRatio ((double) baseW / baseH);
    constrainer.setSizeLimits (baseW * 6 / 10, baseH * 6 / 10, baseW * 3, baseH * 3);
    setConstrainer (&constrainer);
    setResizable (true, true);
    setScale (kScales[jlimit (0, 4, proc.getUiSize())]);
    if (proc.getGpu()) gl.attachTo (*this);
    setWantsKeyboardFocus (true);
    lastTime = Time::getMillisecondCounterHiRes();
    startTimerHz (40);
}

MateoMicModelerAudioProcessorEditor::~MateoMicModelerAudioProcessorEditor()
{
    stopTimer();
    gl.detach();
    setLookAndFeel (nullptr);
}

void MateoMicModelerAudioProcessorEditor::setScale (float s)
{
    s = jlimit (0.6f, 3.0f, s);
    setSize (roundToInt (baseW * s), roundToInt (baseH * s));
}

void MateoMicModelerAudioProcessorEditor::resized()
{
    const float s = (float) getWidth() / (float) baseW;
    root.setTransform (AffineTransform::scale (s));
    browser.setBounds (0, 0, baseW, baseH);
    aiPanel.setBounds (0, 0, baseW, baseH);

    // nagłówek
    auto h = rHeader;
    h.removeFromLeft (300);
    auto right = h.removeFromRight (560);
    auto pr = h.withSizeKeepingCentre (jmin (h.getWidth(), 430), 32);
    presetPrev.setBounds (pr.removeFromLeft (30));
    saveB.setBounds (pr.removeFromRight (74));
    presetNext.setBounds (pr.removeFromRight (30));
    presetName.setBounds (pr.reduced (3, 0));
    auto rr = right.withSizeKeepingCentre (right.getWidth(), 32);
    sizeB.setBounds (rr.removeFromRight (56)); rr.removeFromRight (4);
    learnB.setBounds (rr.removeFromRight (70)); rr.removeFromRight (4);
    infoB.setBounds (rr.removeFromRight (32)); rr.removeFromRight (6);
    aiB.setBounds (rr.removeFromRight (70)); rr.removeFromRight (8);
    abCopy.setBounds (rr.removeFromRight (58));
    abB.setBounds (rr.removeFromRight (32));
    abA.setBounds (rr.removeFromRight (32)); rr.removeFromRight (6);
    redoB.setBounds (rr.removeFromRight (60));
    undoB.setBounds (rr.removeFromRight (60));

    // źródło
    {
        auto r = rSource.reduced (10, 8).withTrimmedTop (20);
        auto top = r.removeFromTop (150);
        inMeter.setBounds (top.removeFromRight (24));
        top.removeFromRight (4);
        source.setBounds (top);
        r.removeFromTop (4);
        auto kn = r.removeFromTop (82);
        srcAmt.setBounds (kn.removeFromLeft (kn.getWidth() / 2));
        inTrim.setBounds (kn);
        r.removeFromTop (14);
        rumble.setBounds (r.removeFromTop (22));
    }
    micCount.setBounds (rCount.reduced (12, 8).withTrimmedTop (22));
    polar.setBounds (rPolar.reduced (8, 6).withTrimmedTop (18));
    {
        auto r = rOut.reduced (8, 6).withTrimmedTop (18);
        outMeter.setBounds (r.removeFromRight (24));
        r.removeFromRight (4);
        auto btn = r.removeFromBottom (24);
        const int bw = btn.getWidth() / 3;
        autoGain.setBounds (btn.removeFromLeft (bw).reduced (1, 0));
        hq.setBounds (btn.removeFromLeft (bw).reduced (1, 0));
        bypass.setBounds (btn.reduced (1, 0));
        const int kw = r.getWidth() / 3;
        width.setBounds (r.removeFromLeft (kw));
        mix.setBounds (r.removeFromLeft (kw));
        output.setBounds (r);
    }

    stage.setBounds (rStage);
    response.setBounds (rResp);
    rack.setBounds (rRack);

    const int n = jlimit (1, kNumSlots, (int) proc.getValue (pMicCount) + 1);
    const int sw = rStrips.getWidth() / n;
    for (int k = 0; k < kNumSlots; ++k)
    {
        strips[k]->setVisible (k < n);
        if (k < n) strips[k]->setBounds (rStrips.getX() + k * sw, rStrips.getY(), sw, rStrips.getHeight());
    }
    lastCount = n;
}

void MateoMicModelerAudioProcessorEditor::paint (Graphics& g) { g.fillAll (Pal::panelBot); }

void MateoMicModelerAudioProcessorEditor::paintRoot (Graphics& g)
{
    const auto all = Rectangle<float> (0.0f, 0.0f, (float) baseW, (float) baseH);
    drawMainPanel (g, all);
    drawWoodFrame (g, all, (float) kWood);

    // logo i tytuł
    const auto logo = Rectangle<float> ((float) rHeader.getX() + 2.0f, (float) rHeader.getY() + 2.0f, 52.0f, 52.0f);
    drawMLogo (g, logo, logoShine);
    drawEngraved (g, "MATEO", Rectangle<float> (logo.getRight() + 10.0f, logo.getY() + 3.0f, 200.0f, 14.0f), 12.0f, Justification::left, true, Pal::gold);
    g.setFont (uiFont (25.0f, true).withExtraKerningFactor (0.05f));
    g.setColour (Colours::black.withAlpha (0.6f));
    g.drawText ("MIC MODELER", Rectangle<float> (logo.getRight() + 9.0f, logo.getY() + 19.0f, 240.0f, 30.0f), Justification::left, false);
    ColourGradient tg (Pal::goldHi, 0.0f, logo.getY() + 18.0f, Pal::goldDeep, 0.0f, logo.getY() + 46.0f, false);
    g.setGradientFill (tg);
    g.drawText ("MIC MODELER", Rectangle<float> (logo.getRight() + 9.0f, logo.getY() + 18.0f, 240.0f, 30.0f), Justification::left, false);
    drawEngraved (g, PL ("37 MIKROFONÓW · 13 PREAMPÓW"), Rectangle<float> (logo.getRight() + 110.0f, logo.getY() + 3.0f, 170.0f, 14.0f), 9.0f, Justification::left, true, Pal::textDim);

    drawSection (g, rSource.toFloat(), PL ("TWÓJ MIKROFON (ŹRÓDŁO)"));
    drawEngraved (g, PL ("FILTR DUDNIENIA (Hz)"), Rectangle<float> ((float) rumble.getX(), (float) rumble.getY() - 14.0f, (float) rumble.getWidth(), 12.0f), 9.5f, Justification::centredLeft, true, Pal::textDim);
    drawSection (g, rCount.toFloat(), PL ("LICZBA MIKROFONÓW"));
    drawSection (g, rPolar.toFloat(), PL ("CHARAKTERYSTYKA KIERUNKOWA"));
    drawSection (g, rOut.toFloat(), PL ("WYJŚCIE"));
    drawSection (g, rStrips.toFloat().expanded (4.0f, 2.0f), "");

    if (aiGlow > 0.01f) drawGlow (g, aiB.getBounds().toFloat(), Pal::scale (0.15f).withAlpha (aiGlow), 8.0f);

    if (proc.getValue (pBypass) > 0.5f)
    {
        g.setColour (Colours::black.withAlpha (0.18f));
        g.fillRect (all.reduced ((float) kWood));
    }
}

void MateoMicModelerAudioProcessorEditor::updateHelp()
{
    auto* c = Desktop::getInstance().getMainMouseSource().getComponentUnderMouse();
    String t;
    while (c != nullptr && t.isEmpty())
    {
        if (! isParentOf (c)) break;
        t = c->getProperties().getWithDefault ("help", var()).toString();
        if (t.isEmpty()) if (auto* tc = dynamic_cast<TooltipClient*> (c)) t = tc->getTooltip();
        c = c->getParentComponent();
    }
    if (t.isEmpty()) t = PL ("Mateo Mic Modeler: kliknij mikrofon na scenie, aby wybrać model. Najedź na element, aby zobaczyć opis.");
    t = t.replaceCharacter ('\n', ' ');
    if (t != helpText) { helpText = t; response.setHelpText (t); }
}

void MateoMicModelerAudioProcessorEditor::timerCallback()
{
    const double now = Time::getMillisecondCounterHiRes();
    const float dt = jlimit (0.001f, 0.1f, (float) ((now - lastTime) * 0.001));
    lastTime = now;
    ctx.time += dt;
    for (size_t i = 0; i < ctx.animated.size(); ++i) ctx.animated[i]->tick (dt);

    const int n = (int) proc.getValue (pMicCount) + 1;
    if (n != lastCount) resized();

    nextShine -= dt;
    if (nextShine <= 0.0f) { logoShine = 0.0f; nextShine = 7.0f; }
    if (logoShine >= 0.0f) { logoShine += dt * 0.9f; if (logoShine > 1.0f) logoShine = -1.0f; root.repaint (rHeader.withWidth (70)); }

    const float target = proc.isAIThinking() || proc.analyzer.isRunning() ? 0.5f + 0.4f * std::sin (ctx.time * 6.0f) : 0.2f + 0.1f * std::sin (ctx.time * 1.5f);
    if (std::abs (target - aiGlow) > 0.005f) { aiGlow = target; root.repaint (aiB.getBounds().expanded (12)); }

    undoB.setEnabled (proc.undoManager.canUndo());
    redoB.setEnabled (proc.undoManager.canRedo());
    if (presetName.getButtonText() != proc.getPresetName()) presetName.setButtonText (proc.getPresetName());
    if (learnB.getToggleState() != proc.midiLearnMode.load()) learnB.setToggleState (proc.midiLearnMode.load(), dontSendNotification);

    static int counter = 0;
    if (++counter % 5 == 0) updateHelp();
}

bool MateoMicModelerAudioProcessorEditor::keyPressed (const KeyPress& k)
{
    if (k == KeyPress ('z', ModifierKeys::commandModifier, 0)) { proc.undoManager.undo(); return true; }
    if (k == KeyPress ('z', ModifierKeys::commandModifier | ModifierKeys::shiftModifier, 0) || k == KeyPress ('y', ModifierKeys::commandModifier, 0)) { proc.undoManager.redo(); return true; }
    return false;
}

void MateoMicModelerAudioProcessorEditor::showPresetMenu()
{
    PopupMenu m;
    const auto cats = proc.library.categories();
    const String cur = proc.getPresetName();
    for (const auto& c : cats)
    {
        PopupMenu sub;
        for (int i = 0; i < proc.library.size(); ++i)
            if (proc.library[i].category == c)
                sub.addItem (i + 1, proc.library[i].name + (proc.library[i].note.isNotEmpty() ? "   -   " + proc.library[i].note : String()), true, proc.library[i].name == cur);
        m.addSubMenu (c, sub);
    }
    m.addSeparator();
    m.addItem (10000, PL ("Zapisz jako własny preset..."));
    m.addItem (10001, PL ("Otwórz folder presetów użytkownika"));
    SafePointer<MateoMicModelerAudioProcessorEditor> safe (this);
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (&presetName), [safe] (int r)
    {
        if (safe == nullptr || r == 0) return;
        if (r == 10000) { safe->savePreset(); return; }
        if (r == 10001) { PresetLibrary::userDir().createDirectory(); PresetLibrary::userDir().startAsProcess(); return; }
        safe->proc.loadPreset (r - 1);
    });
}

void MateoMicModelerAudioProcessorEditor::savePreset()
{
    auto* w = new AlertWindow (PL ("Zapisz preset"), PL ("Nazwa presetu:"), MessageBoxIconType::NoIcon, this);
    w->addTextEditor ("name", proc.getPresetName());
    w->addButton (PL ("Zapisz"), 1, KeyPress (KeyPress::returnKey));
    w->addButton (PL ("Anuluj"), 0, KeyPress (KeyPress::escapeKey));
    SafePointer<MateoMicModelerAudioProcessorEditor> safe (this);
    w->enterModalState (true, ModalCallbackFunction::create ([safe, w] (int r)
    {
        if (safe != nullptr && r == 1)
        {
            const auto name = w->getTextEditorContents ("name").trim();
            if (name.isNotEmpty()) safe->proc.saveUserPreset (name);
        }
    }), true);
}

void MateoMicModelerAudioProcessorEditor::showSizeMenu()
{
    PopupMenu m;
    m.addSectionHeader (PL ("Rozmiar okna"));
    const StringArray names { "S (80%)", "M (100%)", "L (125%)", "XL (150%)", PL ("4K (200%)") };
    for (int i = 0; i < 5; ++i) m.addItem (1 + i, names[i], true, proc.getUiSize() == i);
    m.addItem (10, PL ("Pełny ekran / przywróć"));
    m.addSeparator();
    m.addItem (20, PL ("Akceleracja GPU (OpenGL)"), true, proc.getGpu());
    SafePointer<MateoMicModelerAudioProcessorEditor> safe (this);
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (&sizeB), [safe] (int r)
    {
        if (safe == nullptr || r == 0) return;
        auto& e = *safe;
        if (r >= 1 && r <= 5) { e.proc.setUiSize (r - 1); e.setScale (kScales[r - 1]); }
        if (r == 10)
        {
            if (! e.preFull.isEmpty()) { e.setSize (e.preFull.getWidth(), e.preFull.getHeight()); e.preFull = {}; return; }
            e.preFull = e.getBounds();
            if (auto* d = Desktop::getInstance().getDisplays().getDisplayForRect (e.getScreenBounds()))
            {
                const auto a = d->userArea;
                e.setScale (jmin ((float) a.getWidth() / baseW, (float) (a.getHeight() - 40) / baseH));
                if (auto* top = e.getTopLevelComponent()) top->setTopLeftPosition (a.getX(), a.getY());
            }
        }
        if (r == 20)
        {
            const bool on = ! e.proc.getGpu();
            e.proc.setGpu (on);
            if (on) e.gl.attachTo (e); else e.gl.detach();
        }
    });
}
