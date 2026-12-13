#pragma once

#include "Controls.h"

namespace mmm
{
    // Pasek regulacji jednego mikrofonu: FILTR, BLISKOŚĆ, OŚ, POZIOM, PANORAMA, ODLEGŁOŚĆ, faza
    class SlotStrip : public juce::Component, public Animated
    {
    public:
        SlotStrip (UIContext& ctx, int slot);
        ~SlotStrip() override;
        void paint (juce::Graphics&) override;
        void resized() override;
        void tick (float dt) override;
    private:
        UIContext& ctx;
        int slot;
        ScaleKnob filter, prox, axis, level, pan, dist;
        ParamButton phase;
        int shownModel = -1;
    };
}
