#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "Common/Params.h"

namespace mmm
{
    struct Pal
    {
        static inline const juce::Colour gold       { 0xfff7c71e };
        static inline const juce::Colour goldHi     { 0xffffdf5c };
        static inline const juce::Colour goldDeep   { 0xffb88405 };
        static inline const juce::Colour panelTop   { 0xff2a303c };
        static inline const juce::Colour panelBot   { 0xff161a22 };
        static inline const juce::Colour ink        { 0xff1b1d22 };
        static inline const juce::Colour screen     { 0xff0b0c10 };
        static inline const juce::Colour text       { 0xfff2f1ec };
        static inline const juce::Colour textDim    { 0xff9ea5b2 };
        static inline const juce::Colour ledGreen   { 0xff36f07a };
        static inline const juce::Colour ledRed     { 0xffff4040 };
        static inline const juce::Colour ledAmber   { 0xffffb020 };
        static inline const juce::Colour lcd        { 0xffffb648 };

        // kolorowa skala (0..1): niebieski -> turkus -> zieleń -> pomarańcz -> czerwień -> magenta
        static juce::Colour scale (float t);
    };

    juce::Font uiFont (float h, bool bold = false);
    juce::Point<float> angleDir (float a);

    void fillAngularMetal (juce::Graphics&, juce::Point<float> c, float r, float base, float amp, juce::Colour tint = juce::Colours::white);
    void drawMLogo (juce::Graphics&, juce::Rectangle<float> area, float shine);
    void drawScrew (juce::Graphics&, juce::Point<float> c, float r, float angle);
    void drawWoodFrame (juce::Graphics&, juce::Rectangle<float> outer, float thickness);
    void drawMainPanel (juce::Graphics&, juce::Rectangle<float> r);
    void drawSection (juce::Graphics&, juce::Rectangle<float> r, const juce::String& title, juce::Colour accent = Pal::gold);
    void drawScreen (juce::Graphics&, juce::Rectangle<float> r, float corner = 8.0f);
    void drawGlow (juce::Graphics&, juce::Rectangle<float> r, juce::Colour c, float radius);
    void drawSilverKnob (juce::Graphics&, juce::Point<float> c, float R, float angle, bool hover, juce::Colour pointer, juce::Colour capTint = juce::Colours::white);
    void drawColourKnob (juce::Graphics&, juce::Point<float> c, float R, float angle, juce::Colour cap, bool hover);
    void drawEngraved (juce::Graphics&, const juce::String& text, juce::Rectangle<float> r, float size, juce::Justification j = juce::Justification::centred, bool bold = true, juce::Colour col = Pal::text);
    void drawLcd (juce::Graphics&, juce::Rectangle<float> r, const juce::String& text, juce::Colour col, float fontH);
    void drawLed (juce::Graphics&, juce::Point<float> c, float r, juce::Colour col, float on);
}
