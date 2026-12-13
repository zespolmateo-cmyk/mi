#pragma once

#include "Controls.h"
#include "MicRenderer.h"
#include <set>

namespace mmm
{
    // Renderowanie zdjęć mikrofonów w tle (bez zacinania interfejsu)
    class MicImageLoader
    {
    public:
        ~MicImageLoader() { pool.removeAllJobs (true, 10000); }
        // zwraca gotowy obraz albo pusty (wtedy renderuje w tle i odświeża komponent)
        juce::Image get (int shape, int heightPx, float widthPx, juce::Component* toRepaint);
    private:
        juce::ThreadPool pool { juce::ThreadPoolOptions{}.withNumberOfThreads (2).withThreadName ("Mateo Mic Render") };
        std::set<juce::int64> pending;
        juce::CriticalSection lock;
    };

    // Jeden mikrofon na scenie
    class MicSlotView : public juce::Component, public Animated, private juce::AudioProcessorParameter::Listener
    {
    public:
        MicSlotView (UIContext& ctx, MicImageLoader& loader, int slot);
        ~MicSlotView() override;
        void paint (juce::Graphics&) override;
        void resized() override;
        void tick (float dt) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseEnter (const juce::MouseEvent&) override { repaint(); }
        void mouseExit (const juce::MouseEvent&) override { repaint(); }
        void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
        void appear() { appearT = 0.0f; }

    private:
        void parameterValueChanged (int, float) override { modelDirty = true; }
        void parameterGestureChanged (int, bool) override {}
        juce::Rectangle<float> micArea() const;
        void step (int d);

        UIContext& ctx;
        MicImageLoader& loader;
        int slot;
        juce::TextButton prevB, nextB;
        ParamButton onB, soloB;
        int shownModel = -1, oldModel = -1;
        float trans = 1.0f, appearT = 1.0f, glow = 0.0f, active = 1.0f;
        std::atomic<bool> modelDirty { true };
        juce::Image lastImg, oldImg;
    };

    // Scena studyjna: tło, światła bokeh, 1-4 mikrofony
    class StudioStage : public juce::Component, public Animated
    {
    public:
        StudioStage (UIContext& ctx, MicImageLoader& loader);
        ~StudioStage() override;
        void paint (juce::Graphics&) override;
        void resized() override;
        void tick (float dt) override;
    private:
        void renderBackground();
        UIContext& ctx;
        juce::OwnedArray<MicSlotView> slots;
        juce::Image bg;
        float bgScale = 0.0f;
        int count = -1;
        struct Bokeh { float x, y, r, vx, vy, ph, hue; };
        std::vector<Bokeh> bokeh;
    };

    // Mikrofon źródłowy (Twój prawdziwy mikrofon)
    class SourceMicView : public juce::Component, public Animated
    {
    public:
        SourceMicView (UIContext& ctx, MicImageLoader& loader);
        ~SourceMicView() override;
        void paint (juce::Graphics&) override;
        void resized() override;
        void tick (float dt) override;
        void mouseDown (const juce::MouseEvent&) override;
    private:
        UIContext& ctx;
        MicImageLoader& loader;
        juce::TextButton prevB, nextB;
        int shown = -1;
        float flash = 0.0f;
    };
}
