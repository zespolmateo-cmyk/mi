#pragma once

#include "Controls.h"
#include "Displays.h"

namespace mmm
{
    // Moduł preampu 500 (kolor panelu zależy od modelu)
    class PreampModule : public juce::Component, public Animated
    {
    public:
        explicit PreampModule (UIContext& ctx);
        ~PreampModule() override;
        void paint (juce::Graphics&) override;
        void paintOverChildren (juce::Graphics&) override;
        void resized() override;
        void tick (float dt) override;
        void mouseDown (const juce::MouseEvent&) override;
    private:
        void showModelMenu();
        UIContext& ctx;
        juce::TextButton prevB, nextB;
        VuMeter vu;
        ScaleKnob gain, trim, color, comp;
        StepSelector hpf;
        ParamButton phase, pad, connect;
        CycleButton imp, air;
        int model = -1;
        juce::Colour face, faceDark, text, accent;
        float grShown = 0.0f;
        bool lastOn = true;
        juce::Rectangle<float> lcdArea;
    };

    // Kolorowy moduł EQ z pasmem AIR
    class EqModule : public juce::Component, public Animated
    {
    public:
        explicit EqModule (UIContext& ctx);
        ~EqModule() override;
        void paint (juce::Graphics&) override;
        void paintOverChildren (juce::Graphics&) override;
        void resized() override;
        void tick (float dt) override;
    private:
        UIContext& ctx;
        ScaleKnob airFreq, airGain, b2k5, b650, b160, b40, sub;
        ParamButton connect;
        float signal = 0.0f;
        bool lastOn = false;
    };

    // Obudowa "lunchbox" na dwa moduły z animacją podłączania / odłączania
    class RackView : public juce::Component, public Animated
    {
    public:
        explicit RackView (UIContext& ctx);
        ~RackView() override;
        void paint (juce::Graphics&) override;
        void resized() override;
        void tick (float dt) override;
    private:
        UIContext& ctx;
        PreampModule pre;
        EqModule eq;
        float preOn = 1.0f, eqOn = 0.0f;
        juce::Rectangle<int> slotA, slotB;
    };
}
