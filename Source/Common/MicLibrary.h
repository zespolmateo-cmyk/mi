#pragma once

#include <juce_core/juce_core.h>
#include <vector>

#ifndef PL
 #define PL(x) juce::String::fromUTF8 (x)
#endif

namespace mmm
{
    // ---- filtry opisujące charakterystyki ----------------------------------------------------------
    enum class BT { HP, LP, LS, HS, PK };
    struct Band { BT type; float f, q, g; };
    using Bands = std::vector<Band>;

    double bandsDb (const Bands& b, double f, double fs, float gainScale = 1.0f);

    // ---- mikrofony ------------------------------------------------------------------------------------
    enum class Pattern { Omni, Wide, Cardioid, Super, Hyper, Fig8 };
    enum class Capsule { LDC, SDC, Dynamic, Ribbon, Speaker };
    enum Category { catLDC = 0, catDynamic, catRibbon, catSDC, catDrum, kNumCategories };

    struct FilterSet { const char* label; Bands bands; };

    struct MicModel
    {
        const char* name;              // "M-47K"
        Category cat;
        Pattern pattern;
        Capsule capsule;
        Bands bands;                   // charakterystyka na osi, odległość odniesienia
        FilterSet filters[3];          // pozycje 1..3 przełącznika FILTR
        float proxMax;                 // dB podbicia basu przy BLISKOŚĆ = +100
        float proxFreq;                // częstotliwość efektu zbliżeniowego
        float lfWiden;                 // jak bardzo charakterystyka rozszerza się w basie (LDC)
        float axisHF;                  // utrata góry poza osią
        float tube, xfmr;              // lampa / transformator (barwa nieliniowa)
        bool  windscreen180;           // oś 180° = model bez osłony (M-7)
        const char* type;              // UTF-8: "Lampowy pojemnościowy"
        const char* desc;              // UTF-8
        const char* useFor;            // UTF-8
    };

    const std::vector<MicModel>& micModels();
    int numMics();
    int micIndex (const juce::String& name);
    float patternA (Pattern p);        // a + (1 - a) cos(theta)
    juce::String patternName (Pattern p);
    juce::String categoryName (int c);
    juce::String categoryNameUpper (int c);
    juce::String filterLabel (int mic, int pos);   // pos 0..3
    float impedanceSensitivity (const MicModel& m);

    // ---- mikrofon źródłowy (Twój prawdziwy mikrofon) -----------------------------------------------
    struct SourceMic
    {
        const char* name;      // UTF-8
        const char* desc;      // UTF-8
        Bands correction;      // odwrotność typowej charakterystyki
        int shape;             // kształt renderu (indeks w MicRenderer)
    };
    const std::vector<SourceMic>& sourceMics();

    // ---- preampy ----------------------------------------------------------------------------------------
    enum class Stage { ClassA, OpAmp, Tube, Germanium, Valve60s, Clean, Sculpt, Helios };

    struct PreampModel
    {
        const char* name;          // "M-73 Brit"
        const char* desc;          // UTF-8
        Stage stage;
        float asym;                // asymetria (parzyste harmoniczne)
        float hardness;            // twardość kolana
        float headroom;            // skala wejścia nieliniowości
        float inXfmr, outXfmr;     // nasycenie transformatorów
        Bands tone;                // własna barwa (skalowana pokrętłem CHARAKTER)
        float hfRoll;              // Hz, 0 = brak
        juce::uint32 face, faceDark, knob, accent, text;   // kolory panelu
        const char* colorName;     // UTF-8: nazwa koloru charakteru
    };
    const std::vector<PreampModel>& preampModels();
    int numPreamps();
}
