#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_opengl/juce_opengl.h>
#include "PluginProcessor.h"
#include "GUI/MicLookAndFeel.h"
#include "GUI/Controls.h"
#include "GUI/Displays.h"
#include "GUI/Stage.h"
#include "GUI/SlotStrip.h"
#include "GUI/Rack.h"
#include "GUI/Overlays.h"

class MateoMicModelerAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit MateoMicModelerAudioProcessorEditor (MateoMicModelerAudioProcessor&);
    ~MateoMicModelerAudioProcessorEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;

    static constexpr int baseW = 1400, baseH = 880;
    void setScale (float s);

    // testy / zrzuty ekranu
    void renderFrames (int n) { for (int i = 0; i < n; ++i) timerCallback(); }
    void openBrowserForTest (int slot) { browser.open (slot); }
    void openAIForTest() { aiPanel.open(); aiPanel.start(); }
    mmm::UIContext& getContext() { return ctx; }

private:
    struct Root : public juce::Component
    {
        explicit Root (MateoMicModelerAudioProcessorEditor& e) : ed (e) {}
        void paint (juce::Graphics& g) override { ed.paintRoot (g); }
        MateoMicModelerAudioProcessorEditor& ed;
    };

    void paintRoot (juce::Graphics&);
    void timerCallback() override;
    void updateHelp();
    void showSizeMenu();
    void showPresetMenu();
    void savePreset();

    MateoMicModelerAudioProcessor& proc;
    mmm::MicLookAndFeel lnf;
    mmm::UIContext ctx;
    mmm::MicImageLoader loader;
    Root root { *this };
    juce::OpenGLContext gl;

    // nagłówek
    juce::TextButton presetName, presetPrev { "<" }, presetNext { ">" }, saveB, undoB { "UNDO" }, redoB { "REDO" },
                     abA { "A" }, abB { "B" }, abCopy { "COPY" }, aiB { "AI" }, infoB { "i" }, learnB { "MIDI" }, sizeB { "SIZE" };

    // źródło
    mmm::SourceMicView source;
    mmm::ScaleKnob srcAmt, inTrim;
    mmm::StepSelector rumble, micCount;
    mmm::LedMeter inMeter, outMeter;

    // scena i paski
    mmm::StudioStage stage;
    juce::OwnedArray<mmm::SlotStrip> strips;
    mmm::PolarView polar;
    mmm::ResponseView response;
    mmm::RackView rack;

    // wyjście
    mmm::ScaleKnob width, mix, output;
    mmm::ParamButton autoGain, hq, bypass;

    // nakładki
    mmm::MicBrowser browser;
    mmm::AIPanel aiPanel;

    juce::ComponentBoundsConstrainer constrainer;
    juce::Rectangle<int> preFull;
    double lastTime = 0.0;
    float logoShine = -1.0f, nextShine = 2.0f, aiGlow = 0.0f;
    int lastCount = -1;
    juce::String helpText;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MateoMicModelerAudioProcessorEditor)
};
