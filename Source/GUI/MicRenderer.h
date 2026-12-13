#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <map>

namespace mmm
{
    // Fotorealistyczny renderer mikrofonów: bryły obrotowe (przekrój superelipsy), materiały PBR-lite,
    // studyjne oświetlenie z softboxami i okrągłe logo M. Wszystko liczone lokalnie - bez zdjęć.
    enum class Mat { Satin, Chrome, DarkChrome, Mesh, MeshDark, MeshGold, MeshBlack, SlotsH, SlotsV,
                     Perforated, Honeycomb, Ribs, Foam, BlackSatin, Paint, Gunmetal, Knurl, Brass, Glass };

    struct MatSpec
    {
        Mat type = Mat::Satin;
        juce::Colour col { 0xffc8c8c8 };
        float rough = 0.25f;
        float pitch = 1.6f;          // mm - gęstość siatki / perforacji
    };

    struct MicPart
    {
        MatSpec mat;
        std::vector<float> ys, rs;   // profil (mm od góry) - promień
        float cx = 0.0f, cy = 0.0f;  // oś (cx) / środek tarczy
        float n = 2.0f, depth = 1.0f;// przekrój superelipsy
        bool face = false;           // tarcza zwrócona do widza (promień = rs[0])
        bool horizontal = false;     // oś pozioma (ys = x)
        float faceRim = 4.0f;
        float capR = 0.0f, capY = 0.0f;   // widoczna kapsuła za siatką
        juce::Colour capCol { 0xffd08a3a };
        float zBias = 0.0f;
    };

    struct MicShape
    {
        std::vector<MicPart> parts;
        float badgeX = 0.0f, badgeY = 50.0f, badgeSize = 18.0f;
        bool badgeOnDark = false;
        juce::Rectangle<float> bounds;   // mm, liczone automatycznie
    };

    class MicRenderer
    {
    public:
        // shape: 0..36 = modele mikrofonów, 100..109 = mikrofony źródłowe
        static juce::Image render (int shape, int heightPx, float widthLimitPx = 0.0f);
        static juce::Image cached (int shape, int heightPx, float widthLimitPx = 0.0f);   // wątkowo bezpieczne
        static bool isCached (int shape, int heightPx, float widthLimitPx = 0.0f);
        static const MicShape& getShape (int shape);
        static float aspect (int shape);   // szerokość / wysokość
        static void clearCache();
    };

    // Okrągłe logo M jako tłoczona plakietka (na korpusie mikrofonu i preampach)
    void drawMBadge (juce::Graphics& g, juce::Point<float> c, float diameter, bool onDark, juce::Colour accent = juce::Colour (0xfff7c71e));
}
