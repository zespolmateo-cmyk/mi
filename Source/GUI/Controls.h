#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Theme.h"

class MateoMicModelerAudioProcessor;

namespace mmm
{
    struct Animated
    {
        virtual ~Animated() = default;
        virtual void tick (float dt) = 0;
    };

    struct UIContext
    {
        explicit UIContext (MateoMicModelerAudioProcessor& p) : proc (p) {}
        MateoMicModelerAudioProcessor& proc;
        float time = 0.0f;
        std::vector<Animated*> animated;
        void addAnimated (Animated* a)    { animated.push_back (a); }
        void removeAnimated (Animated* a) { animated.erase (std::remove (animated.begin(), animated.end(), a), animated.end()); }
        std::function<void (int slot)> openMicBrowser;     // -1 = mikrofon źródłowy
    };

    inline void setHelp (juce::Component& c, const juce::String& text) { c.getProperties().set ("help", text); }

    // Pokrętło z kolorową skalą (srebrne lub z kolorową nasadką jak w modułach 500)
    class ScaleKnob : public juce::Slider, public Animated
    {
    public:
        enum Style { Silver, ColourCap };
        ScaleKnob (UIContext& ctx, int param, const juce::String& label, Style style = Silver, juce::Colour cap = juce::Colours::white);
        ~ScaleKnob() override;
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void tick (float) override;
        int getParam() const { return param; }
        void setValueOverride (std::function<juce::String()> f) { valueOverride = std::move (f); }
        void setStepLabels (const juce::StringArray& s) { stepLabels = s; repaint(); }
        void setScaleNumbers (const juce::StringArray& s) { scaleNumbers = s; repaint(); }
        void setTicks (int n) { ticks = n; }
        void setLabelColour (juce::Colour c) { labelCol = c; }
        void setAccent (juce::Colour c) { accent = c; repaint(); }
        void setCap (juce::Colour c) { if (c != cap) { cap = c; repaint(); } }
        void setShowValue (bool b) { showValue = b; }
        void setBipolar (bool b) { bipolarForced = b ? 1 : 0; }

    private:
        void showMenu();
        UIContext& ctx;
        int param;
        juce::String label;
        Style style;
        juce::Colour cap, labelCol { Pal::text }, accent { Pal::gold };
        std::unique_ptr<juce::SliderParameterAttachment> att;
        std::function<juce::String()> valueOverride;
        juce::StringArray stepLabels, scaleNumbers;
        int ticks = 21, bipolarForced = -1;
        bool showValue = true, lastLearn = false;
        float shownValue = -1.0f;
    };

    // Przycisk z diodą przypięty do parametru bool
    class ParamButton : public juce::TextButton
    {
    public:
        ParamButton (UIContext& ctx, int param, const juce::String& text, juce::Colour led = Pal::ledGreen);
    private:
        std::unique_ptr<juce::ButtonParameterAttachment> att;
    };

    // Przycisk przełączający kolejne pozycje parametru wyboru (np. AIR Off/1/2)
    class CycleButton : public juce::TextButton, private juce::AudioProcessorParameter::Listener, private juce::AsyncUpdater
    {
    public:
        CycleButton (UIContext& ctx, int param, const juce::String& prefix, juce::Colour led = Pal::ledAmber);
        ~CycleButton() override;
    private:
        void parameterValueChanged (int, float) override { triggerAsyncUpdate(); }
        void parameterGestureChanged (int, bool) override {}
        void handleAsyncUpdate() override;
        UIContext& ctx;
        int param;
        juce::String prefix;
    };

    // Segmentowy wybór (rząd przycisków) dla parametru wyboru
    class StepSelector : public juce::Component, private juce::AudioProcessorParameter::Listener, private juce::AsyncUpdater
    {
    public:
        StepSelector (UIContext& ctx, int param, juce::StringArray labels = {}, juce::Colour accent = Pal::gold);
        ~StepSelector() override;
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseMove (const juce::MouseEvent&) override { repaint(); }
        void mouseExit (const juce::MouseEvent&) override { repaint(); }
    private:
        void parameterValueChanged (int, float) override { triggerAsyncUpdate(); }
        void parameterGestureChanged (int, bool) override {}
        void handleAsyncUpdate() override { repaint(); }
        UIContext& ctx;
        int param;
        juce::StringArray labels;
        juce::Colour accent;
    };
}
