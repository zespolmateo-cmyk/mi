#pragma once

#include "Controls.h"

namespace mmm
{
    // Pionowy miernik LED (1-2 kanały) z kolorową skalą i pamięcią szczytu
    class LedMeter : public juce::Component, public Animated
    {
    public:
        LedMeter (UIContext& ctx, std::function<float (int)> getter, int channels, juce::String label = {});
        ~LedMeter() override;
        void paint (juce::Graphics&) override;
        void tick (float dt) override;
    private:
        UIContext& ctx;
        std::function<float (int)> get;
        int channels;
        juce::String label;
        float level[2] { -60.0f, -60.0f }, peak[2] { -60.0f, -60.0f }, hold[2] { 0.0f, 0.0f };
    };

    // Analogowy wskaźnik VU (preamp) - wskazówka z balistyką
    class VuMeter : public juce::Component, public Animated
    {
    public:
        VuMeter (UIContext& ctx, std::function<float()> rms);
        ~VuMeter() override;
        void paint (juce::Graphics&) override;
        void tick (float dt) override;
        void setFace (juce::Colour c) { face = c; repaint(); }
    private:
        UIContext& ctx;
        std::function<float()> rms;
        float needle = -20.0f, vel = 0.0f, peakLed = 0.0f;
        juce::Colour face { 0xfff3e7c4 };
    };

    // Charakterystyka kierunkowa aktywnych mikrofonów (obrót = OŚ)
    class PolarView : public juce::Component, public Animated
    {
    public:
        explicit PolarView (UIContext& ctx);
        ~PolarView() override;
        void paint (juce::Graphics&) override;
        void tick (float dt) override;
    private:
        UIContext& ctx;
        struct S { float a = 0.5f, aLF = 0.6f, aHF = 0.4f, axis = 0.0f, alpha = 0.0f; };
        S shown[kNumSlots];
    };

    // Krzywe pasma przenoszenia: każdy mikrofon w swoim kolorze + suma całego toru
    class ResponseView : public juce::Component, public Animated
    {
    public:
        explicit ResponseView (UIContext& ctx);
        ~ResponseView() override;
        void paint (juce::Graphics&) override;
        void tick (float dt) override;
        void setHelpText (const juce::String& t) { if (t != help) { help = t; repaint(); } }
    private:
        void recompute();
        UIContext& ctx;
        static constexpr int kPts = 160;
        std::array<std::array<float, kPts>, kNumSlots + 1> target {}, shown {};
        std::array<float, kNumSlots + 1> alphaT {}, alpha {};
        Values last {};
        bool first = true;
        juce::String help;
    };
}
