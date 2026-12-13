#pragma once

#include "Controls.h"
#include "Stage.h"

namespace mmm
{
    // Okno wyboru mikrofonu (siatka zdjęć z opisem) - również dla mikrofonu źródłowego
    class MicBrowser : public juce::Component, public Animated
    {
    public:
        MicBrowser (UIContext& ctx, MicImageLoader& loader);
        ~MicBrowser() override;
        void open (int slot);            // -1 = źródło
        void close();
        void paint (juce::Graphics&) override;
        void resized() override;
        void tick (float dt) override;
        bool keyPressed (const juce::KeyPress&) override;
        void mouseDown (const juce::MouseEvent&) override;

        struct Tiles : public juce::Component
        {
            explicit Tiles (MicBrowser& b) : owner (b) {}
            void paint (juce::Graphics&) override;
            void mouseMove (const juce::MouseEvent&) override;
            void mouseExit (const juce::MouseEvent&) override { owner.hovered = -1; repaint(); owner.repaint(); }
            void mouseDown (const juce::MouseEvent&) override;
            void mouseDoubleClick (const juce::MouseEvent&) override;
            int itemAt (juce::Point<int>) const;
            juce::Rectangle<int> tileBounds (int pos) const;
            MicBrowser& owner;
        };

    private:
        friend struct Tiles;
        void rebuild();
        void choose (int item, bool closeAfter);
        int current() const;
        juce::String titleText() const;

        UIContext& ctx;
        MicImageLoader& loader;
        int slot = 0;
        int category = -1;
        std::vector<int> items;    // indeksy modeli / źródeł
        int hovered = -1;
        float fade = 0.0f;
        bool closing = false;
        juce::OwnedArray<juce::TextButton> tabs;
        juce::TextButton closeB { "X" }, okB { "OK" };
        juce::Viewport view;
        Tiles tiles { *this };
        juce::Rectangle<int> panel, info;
        static constexpr int cols = 5, tileW = 150, tileH = 196;
    };

    // AI dobór mikrofonu
    class AIPanel : public juce::Component, public Animated
    {
    public:
        explicit AIPanel (UIContext& ctx);
        ~AIPanel() override;
        void open();
        void start();
        void paint (juce::Graphics&) override;
        void resized() override;
        void tick (float dt) override;
    private:
        enum State { idle, listening, thinking, done };
        UIContext& ctx;
        State state = idle;
        int target = 0, character = 0;
        juce::OwnedArray<juce::TextButton> targetB, charB;
        juce::TextButton listenB, undoB, closeB;
        juce::TextEditor result;
        juce::Rectangle<int> panel, vis;
        float fade = 0.0f, prog = 0.0f;
        std::array<float, 32> bars {};
    };
}
