#include "MicRenderer.h"
#include "Common/MicLibrary.h"

namespace mmm
{
    using namespace juce;

    // =============================================================================================
    //  Geometria
    // =============================================================================================
    namespace
    {
        struct PB   // budowniczy profilu
        {
            MicPart& p;
            PB& at (float y, float r) { p.ys.push_back (y); p.rs.push_back (jmax (0.0f, r)); return *this; }
            PB& capTop (float y0, float h, float R, int steps = 24)        // wierzchołek w y0
            {
                for (int i = 0; i <= steps; ++i)
                {
                    const float t = (float) i / (float) steps;
                    at (y0 + h * (1.0f - std::cos (t * MathConstants<float>::halfPi)), R * std::sin (t * MathConstants<float>::halfPi));
                }
                return *this;
            }
            PB& capBot (float y0, float h, float R, int steps = 24)        // od pełnego promienia w y0 do zera
            {
                for (int i = 0; i <= steps; ++i)
                {
                    const float t = (float) i / (float) steps;
                    at (y0 + h * std::sin (t * MathConstants<float>::halfPi), R * std::cos (t * MathConstants<float>::halfPi));
                }
                return *this;
            }
            PB& roundCorner (float yStart, float R, float rr, bool top, int steps = 12)
            {
                // top: od (yStart, R-rr) do (yStart+rr, R); bottom: od (yStart-rr, R) do (yStart, R-rr)
                for (int i = 0; i <= steps; ++i)
                {
                    const float a = (float) i / (float) steps * MathConstants<float>::halfPi;
                    if (top) at (yStart + rr - rr * std::cos (a), R - rr + rr * std::sin (a));
                    else     at (yStart - rr + rr * std::sin (a), R - rr + rr * std::cos (a));
                }
                return *this;
            }
            PB& ribs (float y0, float y1, float rOut, float rIn, float period)
            {
                for (float y = y0; y < y1 - 0.01f; y += period)
                {
                    at (y + period * 0.08f, rOut); at (y + period * 0.45f, rOut);
                    at (y + period * 0.55f, rIn);  at (y + period * 0.92f, rIn);
                }
                return *this;
            }
        };

        MatSpec M (Mat t, uint32 c, float rough, float pitch = 1.5f) { return { t, Colour (c), rough, pitch }; }
        const MatSpec nickel  () { return M (Mat::Satin,     0xffcac8c3, 0.22f); }
        const MatSpec nickelW () { return M (Mat::Satin,     0xffd6ccb8, 0.22f); }
        const MatSpec chrome  () { return M (Mat::Chrome,    0xffe8e8ea, 0.05f); }
        const MatSpec dChrome () { return M (Mat::DarkChrome,0xff5c5e64, 0.09f); }
        const MatSpec meshN (float p = 1.4f)  { return M (Mat::Mesh,      0xffd2d2d2, 0.18f, p); }
        const MatSpec meshD (float p = 1.4f)  { return M (Mat::MeshDark,  0xff6f727a, 0.22f, p); }
        const MatSpec meshG (float p = 1.6f)  { return M (Mat::MeshGold,  0xffe3b65a, 0.18f, p); }
        const MatSpec meshB (float p = 1.2f)  { return M (Mat::MeshBlack, 0xff2c2c2f, 0.35f, p); }
        const MatSpec black   () { return M (Mat::BlackSatin,0xff161618, 0.33f); }
        const MatSpec dgrey   () { return M (Mat::BlackSatin,0xff2c2d31, 0.33f); }
        const MatSpec gun     () { return M (Mat::Gunmetal,  0xff6b6f79, 0.22f); }
        const MatSpec paint (uint32 c) { return M (Mat::Paint, c, 0.30f); }
        const MatSpec brass   () { return M (Mat::Brass,     0xffd8a95a, 0.20f); }

        struct SB
        {
            MicShape s;
            PB part (MatSpec m, float n = 2.0f, float depth = 1.0f, float cx = 0.0f)
            {
                s.parts.push_back ({});
                auto& p = s.parts.back();
                p.mat = m; p.n = n; p.depth = depth; p.cx = cx;
                return { p };
            }
            MicPart& last() { return s.parts.back(); }
            void face (MatSpec m, float cx, float cy, float R, float rim, float zBias = 0.0f)
            {
                s.parts.push_back ({});
                auto& p = s.parts.back();
                p.mat = m; p.face = true; p.cx = cx; p.cy = cy; p.rs = { R }; p.ys = { cy }; p.faceRim = rim; p.zBias = zBias;
            }
            void hbar (MatSpec m, float y, float x0, float x1, float r)
            {
                s.parts.push_back ({});
                auto& p = s.parts.back();
                p.mat = m; p.horizontal = true; p.cy = y;
                p.ys = { x0, x0 + r * 0.5f, x1 - r * 0.5f, x1 }; p.rs = { r * 0.6f, r, r, r * 0.6f };
            }
            void vbar (MatSpec m, float cx, float y0, float y1, float r)
            {
                part (m, 2.0f, 1.0f, cx).at (y0, r * 0.7f).at (y0 + r * 0.4f, r).at (y1 - r * 0.4f, r).at (y1, r * 0.7f);
            }
            void badge (float y, float size, bool onDark, float x = 0.0f) { s.badgeY = y; s.badgeSize = size; s.badgeOnDark = onDark; s.badgeX = x; }
        };

        MicShape shapeFor (const String& name)
        {
            SB b;
            if (name == "M-47K")
            {
                b.part (meshN (1.35f)).capTop (0, 30, 31.5f).at (84, 31.5f);
                b.part (chrome()).at (84, 31.8f).at (85, 32.8f).at (99, 32.8f).at (100, 31.8f);
                b.part (nickel()).at (100, 31.6f).at (226, 31.0f).roundCorner (232, 31.0f, 4, false);
                b.part (chrome()).at (232, 27.5f).at (240, 27.5f);
                b.part (black()).at (240, 21).at (252, 19);
                b.badge (162, 22, false);
            }
            else if (name == "M-47 FET")
            {
                b.part (meshN (1.4f)).capTop (0, 27, 35).at (78, 35);
                b.part (chrome()).at (78, 35.4f).at (79, 36.2f).at (89, 36.2f).at (90, 35.4f);
                b.part (nickel()).at (90, 35).at (180, 34.5f).roundCorner (186, 34.5f, 5, false);
                b.part (black()).at (186, 27).at (198, 25);
                b.badge (136, 22, false);
            }
            else if (name == "M-67 NOS")
            {
                b.part (meshN (1.3f)).roundCorner (0, 29, 10, true).at (70, 29).at (73, 27.8f);
                b.part (chrome()).at (73, 28.3f).at (75, 28.6f).at (79, 28.6f).at (80, 28.2f);
                b.part (nickelW()).at (80, 28).at (232, 22.5f);
                b.part (chrome()).at (232, 22.2f).at (240, 22.2f);
                b.part (black()).at (240, 17.5f).at (250, 16.5f);
                b.badge (112, 20, false);
            }
            else if (name == "M-87 Vintage")
            {
                b.part (meshN (1.3f)).roundCorner (0, 28, 9, true).at (58, 28).at (61, 26.8f);
                b.part (nickel()).at (61, 27.4f).at (67, 27.4f);
                b.part (M (Mat::Satin, 0xffb7b6b2, 0.25f)).at (67, 27.2f).at (195, 21.5f);
                b.part (chrome()).at (195, 21.2f).at (202, 21.2f);
                b.part (black()).at (202, 17).at (210, 16);
                b.badge (100, 19, false);
            }
            else if (name == "M-103")
            {
                b.part (meshN (1.3f)).roundCorner (0, 30, 14, true).at (66, 30.5f);
                b.part (chrome()).at (66, 31).at (67, 32).at (83, 32).at (84, 31);
                b.part (nickel()).at (84, 27).at (110, 25.5f);
                b.part (black()).at (110, 20).at (128, 18.5f);
                b.badge (75.5f, 13, false);
            }
            else if (name == "M-12")
            {
                b.part (meshN (1.15f)).capTop (0, 18, 22.5f).at (78, 22.5f);
                b.last().capR = 15.0f; b.last().capY = 42.0f; b.last().capCol = Colour (0xffc8783a);
                b.part (chrome()).at (78, 23).at (79, 23.6f).at (83, 23.6f).at (84, 23);
                b.part (nickel()).at (84, 22.6f).at (240, 22.0f);
                b.part (chrome()).at (240, 20).at (246, 20);
                b.part (black()).at (246, 16).at (256, 15);
                b.badge (150, 17, false);
            }
            else if (name == "M-251")
            {
                b.part (meshN (1.35f)).capTop (0, 22, 27).at (72, 27);
                b.part (chrome()).at (72, 27.4f).at (73, 28).at (79, 28).at (80, 27.4f);
                b.part (paint (0xffd3dabe)).at (80, 27).at (226, 26.6f);
                b.part (nickel()).at (226, 26.4f).at (234, 26.4f).roundCorner (240, 26.4f, 4, false);
                b.part (black()).at (240, 18).at (248, 17);
                b.badge (138, 18, false);
            }
            else if (name == "M-414 US")
            {
                b.part (meshN (1.3f), 4.0f, 0.72f).roundCorner (0, 29, 9, true).at (70, 29);
                b.part (black(), 4.0f, 0.62f).at (70, 28.5f).at (150, 18);
                b.part (black()).at (150, 13).at (172, 12.5f);
                b.badge (98, 17, true);
            }
            else if (name == "M-800")
            {
                b.part (meshD (1.5f)).capTop (0, 26, 34).at (84, 34);
                b.last().capR = 22.0f; b.last().capY = 42.0f; b.last().capCol = Colour (0xffcf6a2c);
                b.part (dChrome()).at (84, 34.4f).at (85, 35.2f).at (91, 35.2f).at (92, 34.4f);
                b.part (gun()).at (92, 33).at (200, 33);
                b.part (dChrome()).at (200, 33).ribs (200, 244, 35.0f, 32.0f, 5.5f).at (244, 32);
                b.part (black()).at (244, 22).at (258, 20);
                b.badge (142, 20, true);
            }
            else if (name == "M-4050")
            {
                b.part (meshD (1.3f)).roundCorner (0, 27, 10, true).at (70, 27);
                b.part (black()).at (70, 27.2f).at (76, 27.2f);
                b.part (black()).at (76, 26.5f).at (170, 25);
                b.part (black()).at (170, 20).at (185, 19);
                b.badge (114, 18, true);
            }
            else if (name == "M-7")
            {
                b.part (M (Mat::Foam, 0xff2a2a2d, 1.0f)).capTop (0, 30, 31).at (100, 31);
                b.part (dChrome()).at (100, 31.6f).at (101, 32.4f).at (111, 32.4f).at (112, 31.6f);
                b.part (black()).at (112, 30).at (162, 28.5f).roundCorner (170, 28.5f, 8, false);
                b.vbar (dChrome(), -37, 116, 172, 3.2f);
                b.vbar (dChrome(), 37, 116, 172, 3.2f);
                b.face (dChrome(), -37, 140, 6.5f, 2.0f, 1.0f);
                b.face (dChrome(), 37, 140, 6.5f, 2.0f, 1.0f);
                b.hbar (dChrome(), 172, -37, 37, 3.2f);
                b.part (black()).at (172, 5).at (204, 5);
                b.badge (141, 18, true);
            }
            else if (name == "M-20")
            {
                b.part (paint (0xffd9cfb6)).capTop (0, 9, 27).at (10, 27);
                b.part (M (Mat::SlotsH, 0xffd9cfb6, 0.3f, 3.4f)).at (10, 27).at (118, 27);
                b.part (paint (0xffd9cfb6)).at (118, 27).at (205, 20);
                b.part (paint (0xffb3a78d)).at (205, 17.5f).at (215, 17);
                b.badge (150, 18, false);
            }
            else if (name == "M-77DX")
            {
                const float n = 2.6f, d = 0.66f;
                b.part (M (Mat::Honeycomb, 0xffdcdcde, 0.12f, 2.6f), n, d).capTop (0, 45, 33).at (120, 33);
                b.part (black(), n, d).at (120, 33.5f).at (136, 33.5f);
                b.part (M (Mat::Chrome, 0xffe2e2e4, 0.08f), n, d).at (136, 33).at (168, 32).capBot (168, 46, 32);
                b.vbar (chrome(), -41, 96, 248, 3.4f);
                b.vbar (chrome(), 41, 96, 248, 3.4f);
                b.face (dChrome(), -41, 124, 7.0f, 2.5f, 1.0f);
                b.face (dChrome(), 41, 124, 7.0f, 2.5f, 1.0f);
                b.hbar (chrome(), 248, -41, 41, 3.4f);
                b.part (chrome()).at (248, 6).at (292, 6);
                b.badge (128, 13, true);
            }
            else if (name == "M-88")
            {
                b.part (meshB (1.1f)).capTop (0, 16, 20).at (42, 20).at (46, 18);
                b.part (chrome()).at (46, 18).at (50, 18);
                b.part (black()).at (50, 17.5f).at (180, 14.5f);
                b.badge (86, 15, true);
            }
            else if (name == "M-441")
            {
                b.part (meshN (1.2f), 3.0f, 0.78f).capTop (0, 12, 17).at (58, 17);
                b.part (black(), 3.0f, 0.78f).at (58, 17).at (198, 15.5f);
                b.part (chrome(), 3.0f, 0.78f).at (198, 15).at (206, 14.5f);
                b.badge (100, 15, true);
            }
            else if (name == "M-58")
            {
                auto p = b.part (meshN (1.25f));
                for (int i = 0; i <= 40; ++i)
                {
                    const float y = 43.7f * (float) i / 40.0f;
                    p.at (y, std::sqrt (jmax (0.0f, 26.0f * 26.0f - (y - 26.0f) * (y - 26.0f))));
                }
                b.part (chrome()).at (43.7f, 19.6f).at (47, 19.6f);
                b.part (dgrey()).at (47, 19).at (175, 13);
                b.part (chrome()).at (175, 12.6f).at (182, 12);
                b.badge (88, 14, true);
            }
            else if (name == "M-57")
            {
                b.part (meshD (1.1f)).roundCorner (0, 16, 5, true).at (38, 16);
                b.part (dgrey()).at (38, 16.3f).at (158, 15);
                b.badge (82, 13, true);
            }
            else if (name == "M-545")
            {
                b.part (meshB (1.1f)).roundCorner (0, 16, 5, true).at (36, 16);
                b.part (black()).at (36, 16.8f).at (58, 16.8f);
                b.part (chrome()).at (58, 16.8f).at (88, 16.8f);
                b.part (black()).at (88, 16.9f).at (98, 16.9f);
                b.part (chrome()).at (98, 16.8f).at (136, 16).roundCorner (142, 16, 5, false);
                b.badge (47, 12, true);
            }
            else if (name == "M-604")
            {
                b.face (meshD (1.3f), 0, 29, 26, 3.5f, 2.0f);
                b.face (black(), 0, 29, 29, 3.0f, 0.0f);
                b.part (black(), 4.0f, 0.6f).at (50, 10).at (58, 12).at (88, 13).roundCorner (94, 13, 4, false);
                b.badge (74, 12, true);
            }
            else if (name == "M-409U")
            {
                b.part (meshG (1.5f), 6.0f, 0.42f).roundCorner (0, 28, 7, true).at (62, 28).roundCorner (70, 28, 7, false);
                b.part (chrome()).at (70, 11).at (76, 11);
                b.part (black()).at (76, 10).at (150, 9.5f);
                b.badge (106, 13, true);
            }
            else if (name == "M-409N")
            {
                b.part (meshG (1.5f), 6.0f, 0.45f).roundCorner (0, 26, 7, true).at (58, 26).roundCorner (66, 26, 7, false);
                b.part (black()).at (66, 10.5f).at (118, 10.5f);
                b.part (brass()).at (118, 11.6f).at (160, 11);
                b.badge (92, 13, true);
            }
            else if (name == "M-421B" || name == "M-421S")
            {
                const bool s = name == "M-421S";
                b.part (meshN (1.2f), 3.0f, 0.72f).roundCorner (0, 24, 8, true).at (68, 24);
                b.part (s ? paint (0xffe6e0cf) : black(), 3.0f, 0.72f).at (68, 24).at (205, 13.5f);
                b.part (chrome()).at (205, 13).at (212, 12.5f);
                b.badge (100, 16, ! s);
            }
            else if (name == "M-160")
            {
                b.part (meshN (1.15f)).capTop (0, 14, 16).at (40, 16).at (43, 13);
                b.part (nickel()).at (43, 12.5f).at (168, 12.5f);
                b.part (black()).at (168, 11).at (178, 10.5f);
                b.badge (95, 13, false);
            }
            else if (name == "M-121")
            {
                b.part (M (Mat::SlotsV, 0xffcfcfcf, 0.2f, 2.4f), 5.0f, 0.55f).roundCorner (0, 13, 4, true).at (110, 13);
                b.part (nickel(), 5.0f, 0.55f).at (110, 13).at (152, 13).roundCorner (158, 13, 5, false);
                b.badge (132, 12, false);
            }
            else if (name == "M-4038")
            {
                b.part (M (Mat::Perforated, 0xffc9c7c2, 0.2f, 2.8f), 6.0f, 0.42f).roundCorner (0, 48, 16, true).at (84, 48).roundCorner (100, 48, 16, false);
                b.vbar (chrome(), -54, 26, 122, 3.4f);
                b.vbar (chrome(), 54, 26, 122, 3.4f);
                b.face (dChrome(), -54, 50, 6.5f, 2.5f, 1.0f);
                b.face (dChrome(), 54, 50, 6.5f, 2.5f, 1.0f);
                b.hbar (chrome(), 122, -54, 54, 3.4f);
                b.part (chrome()).at (122, 6).at (152, 6);
                b.badge (50, 18, false);
            }
            else if (name == "M-K54")
            {
                b.part (M (Mat::SlotsV, 0xffcfcfcf, 0.2f, 2.2f)).capTop (0, 6, 10).at (30, 10);
                b.part (nickel()).at (30, 10).at (96, 10);
                b.part (M (Mat::Knurl, 0xff1c1c1e, 0.4f, 1.6f)).at (96, 11).at (128, 11);
                b.badge (60, 11, false);
            }
            else if (name == "M-56")
            {
                b.part (meshN (1.0f)).capTop (0, 8, 11).at (40, 11);
                b.part (chrome()).at (40, 10.6f).at (43, 10.6f);
                b.part (nickel()).at (43, 10.5f).at (138, 10.5f);
                b.part (chrome()).at (138, 10).at (145, 9.5f);
                b.badge (76, 11, false);
            }
            else if (name == "M-84")
            {
                b.part (M (Mat::SlotsH, 0xffcfcfcf, 0.2f, 2.6f)).capTop (0, 3, 11).at (22, 11);
                b.part (nickel()).at (22, 11).at (99, 11).roundCorner (104, 11, 4, false);
                b.badge (68, 11, false);
            }
            else if (name == "M-86")
            {
                b.part (meshN (1.1f)).capTop (0, 12, 17).at (36, 17).at (40, 15);
                b.part (chrome()).at (40, 12).at (44, 12);
                b.part (nickel()).at (44, 11).at (150, 11);
                b.badge (104, 11, false);
            }
            else if (name == "M-451")
            {
                b.part (M (Mat::SlotsH, 0xffcfcfcf, 0.2f, 2.4f)).capTop (0, 4, 10.5f).at (24, 10.5f);
                b.part (nickel()).at (24, 10).at (26, 10);
                b.part (nickel()).at (26, 10.5f).at (148, 10.5f).roundCorner (152, 10.5f, 3, false);
                b.badge (70, 11, false);
            }
            else if (name == "M-4")
            {
                b.part (meshD (1.2f)).roundCorner (0, 18, 6, true).at (40, 18);
                b.last().capR = 12.0f; b.last().capY = 20.0f; b.last().capCol = Colour (0xff8a4a1f);
                b.part (black()).at (40, 18.5f).at (48, 18.5f);
                b.part (black()).at (48, 16).at (110, 15);
                b.badge (80, 13, true);
            }
            else if (name == "M-12A")
            {
                auto p = b.part (meshD (1.8f));
                for (int i = 0; i <= 50; ++i)
                {
                    const float y = 58.7f * (float) i / 50.0f;
                    p.at (y, std::sqrt (jmax (0.0f, 31.0f * 31.0f - (y - 31.0f) * (y - 31.0f))));
                }
                b.part (chrome()).at (58.7f, 14.5f).at (64, 14.5f);
                b.part (chrome()).at (64, 13).at (128, 12);
                b.badge (98, 13, false);
            }
            else if (name == "M-112")
            {
                auto p = b.part (meshD (2.0f));
                for (int i = 0; i <= 60; ++i)
                {
                    const float t = (float) i / 60.0f;
                    p.at (128.0f * t, 40.0f * std::sqrt (std::sin (MathConstants<float>::pi * t)) * (1.0f - 0.16f * (t - 0.5f)));
                }
                b.part (black()).at (124, 9).at (148, 9);
                b.badge (64, 18, true);
            }
            else if (name == "M-6")
            {
                b.part (meshD (1.4f)).roundCorner (0, 30, 12, true).at (36, 30);
                b.part (black()).at (36, 30.5f).at (44, 30.5f);
                b.part (black()).at (44, 28).at (98, 20);
                b.badge (68, 16, true);
            }
            else if (name == "M-52")
            {
                b.part (meshD (1.5f)).capTop (0, 34, 34).at (46, 34).at (50, 30);
                b.part (gun()).at (50, 24).at (56, 24);
                b.part (gun()).at (56, 23).at (168, 14);
                b.badge (100, 15, true);
            }
            else if (name == "M-SUB")
            {
                b.face (meshB (2.0f), 0, 64, 60, 3.0f, 2.0f);
                b.face (chrome(), 0, 64, 66, 4.0f, 0.0f);
                b.badge (64, 24, true);
            }
            else if (name == "SRC-MEAS")
            {
                b.part (nickel()).capTop (0, 3, 4).at (12, 4).at (16, 6.5f);
                b.part (nickel()).at (16, 6.5f).at (125, 9.5f);
                b.part (black()).at (125, 8).at (140, 8);
                b.badge (60, 9, false);
            }
            else if (name == "SRC-LDC")
            {
                b.part (meshN (1.3f)).roundCorner (0, 27, 10, true).at (70, 27);
                b.part (chrome()).at (70, 27.2f).at (76, 27.2f);
                b.part (nickel()).at (76, 26.5f).at (170, 25);
                b.part (black()).at (170, 20).at (185, 19);
                b.badge (114, 18, false);
            }
            else if (name == "SRC-USB")
            {
                b.part (meshD (1.3f)).roundCorner (0, 26, 12, true).at (60, 26);
                b.part (black()).at (60, 24).at (120, 22);
                b.part (black()).at (120, 5).at (150, 5);
                b.hbar (black(), 152, -42, 42, 4.0f);
                b.badge (90, 16, true);
            }
            else if (name == "SRC-PHONE")
            {
                b.part (M (Mat::Glass, 0xff0e0f12, 0.05f), 10.0f, 0.12f).roundCorner (0, 36, 9, true).at (141, 36).roundCorner (150, 36, 9, false);
                b.badge (120, 12, true);
            }
            else if (name == "SRC-LAV")
            {
                b.part (meshB (0.8f)).capTop (0, 5, 6).at (14, 6);
                b.part (black()).at (14, 6).at (26, 5);
                b.hbar (dChrome(), 20, -12, 6, 2.0f);
                b.part (black()).at (26, 1.5f).at (90, 1.5f);
                b.badge (20, 6, true);
            }

            // granice
            float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f;
            for (const auto& p : b.s.parts)
            {
                if (p.face) { const float R = p.rs[0]; x0 = jmin (x0, p.cx - R); x1 = jmax (x1, p.cx + R); y0 = jmin (y0, p.cy - R); y1 = jmax (y1, p.cy + R); continue; }
                float rmax = 0; for (float r : p.rs) rmax = jmax (rmax, r);
                if (p.horizontal) { x0 = jmin (x0, p.ys.front()); x1 = jmax (x1, p.ys.back()); y0 = jmin (y0, p.cy - rmax); y1 = jmax (y1, p.cy + rmax); }
                else { x0 = jmin (x0, p.cx - rmax); x1 = jmax (x1, p.cx + rmax); y0 = jmin (y0, p.ys.front()); y1 = jmax (y1, p.ys.back()); }
            }
            b.s.bounds = { x0, y0, x1 - x0, y1 - y0 };
            return b.s;
        }

        String shapeName (int shape)
        {
            if (isPositiveAndBelow (shape, numMics())) return micModels()[(size_t) shape].name;
            switch (shape)
            {
                case 100: return "SRC-MEAS";
                case 101: return "SRC-LDC";
                case 102: return "M-58";
                case 103: return "M-57";
                case 104: return "M-7";
                case 105: return "M-451";
                case 106: return "M-121";
                case 107: return "SRC-USB";
                case 108: return "SRC-PHONE";
                case 109: return "SRC-LAV";
                default: break;
            }
            return "M-47K";
        }

        // =========================================================================================
        //  Oświetlenie i materiały
        // =========================================================================================
        struct V3 { float x, y, z; };
        inline V3 operator+ (V3 a, V3 b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
        inline V3 operator- (V3 a, V3 b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
        inline V3 operator* (V3 a, float k) { return { a.x * k, a.y * k, a.z * k }; }
        inline V3 mul (V3 a, V3 b) { return { a.x * b.x, a.y * b.y, a.z * b.z }; }
        inline float dot (V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
        inline V3 norm (V3 a) { const float l = std::sqrt (dot (a, a)); return l > 1e-9f ? a * (1.0f / l) : V3 { 0, 0, 1 }; }
        inline V3 col3 (Colour c) { auto f = [] (uint8 v) { return std::pow ((float) v / 255.0f, 2.2f); }; return { f (c.getRed()), f (c.getGreen()), f (c.getBlue()) }; }
        inline float sstep (float e0, float e1, float x) { const float t = jlimit (0.0f, 1.0f, (x - e0) / (e1 - e0)); return t * t * (3.0f - 2.0f * t); }
        inline float fract (float x) { return x - std::floor (x); }

        struct Light { V3 d, right, up; float w, h, I; V3 c; };

        std::vector<Light> makeLights()
        {
            auto L = [] (V3 d, float w, float h, float I, V3 c)
            {
                d = norm (d);
                V3 right = norm ({ d.z, 0.0f, -d.x });
                if (dot (right, right) < 0.5f) right = { 1, 0, 0 };
                const V3 up = norm ({ right.y * d.z - right.z * d.y, right.z * d.x - right.x * d.z, right.x * d.y - right.y * d.x });
                return Light { d, right, up, w, h, I, c };
            };
            return {
                L ({ -0.55f, -0.40f, 0.72f }, 0.16f, 0.42f, 3.2f, { 1.0f, 0.96f, 0.90f }),   // główny softbox (wysoki pas)
                L ({  0.78f, -0.22f, 0.55f }, 0.22f, 0.40f, 1.0f, { 0.82f, 0.90f, 1.0f }),   // wypełnienie
                L ({ -0.96f, -0.10f, -0.22f }, 0.10f, 0.50f, 2.6f, { 1.0f, 0.74f, 0.42f }),  // kontra ciepła
                L ({  0.97f, -0.12f, -0.18f }, 0.10f, 0.50f, 2.0f, { 0.70f, 0.86f, 1.0f }),  // kontra zimna
                L ({  0.0f, -1.0f, 0.20f }, 0.45f, 0.20f, 1.0f, { 1.0f, 0.97f, 0.92f }),     // górny pas
            };
        }

        const std::vector<Light>& lights() { static const auto l = makeLights(); return l; }

        V3 ambient (V3 d)
        {
            const V3 up { 0.20f, 0.17f, 0.14f }, hor { 0.095f, 0.085f, 0.08f }, down { 0.03f, 0.026f, 0.024f };
            const float t = -d.y;
            if (t >= 0.0f) return hor + (up - hor) * jmin (1.0f, t);
            return hor + (down - hor) * jmin (1.0f, -t * 1.5f);
        }

        V3 env (V3 r, float rough)
        {
            V3 c = ambient (r);
            for (const auto& l : lights())
            {
                const float cz = dot (r, l.d);
                if (cz <= 0.0f) continue;
                const float ax = dot (r, l.right), ay = dot (r, l.up);
                const float w = l.w + rough * 0.9f, h = l.h + rough * 0.9f;
                const float q = jmax (std::abs (ax) / w, std::abs (ay) / h);
                const float soft = 0.12f + rough * 1.5f;
                const float k = sstep (1.0f + soft, 1.0f - soft, q);
                if (k > 0.0f) c = c + l.c * (l.I * k * (l.w * l.h) / (w * h));
            }
            return c;
        }

        V3 irradiance (V3 n)
        {
            V3 c = ambient (n) * 0.9f;
            for (const auto& l : lights())
                c = c + l.c * (l.I * jmax (0.0f, dot (n, l.d)) * l.w * l.h * 2.2f);
            return c;
        }

        inline float hash (float x, float y) { return fract (std::sin (x * 127.1f + y * 311.7f) * 43758.5453f); }
        float vnoise (float x, float y)
        {
            const float ix = std::floor (x), iy = std::floor (y), fx = x - ix, fy = y - iy;
            const float a = hash (ix, iy), b = hash (ix + 1, iy), c = hash (ix, iy + 1), d = hash (ix + 1, iy + 1);
            const float ux = fx * fx * (3 - 2 * fx), uy = fy * fy * (3 - 2 * fy);
            return a + (b - a) * ux + (c - a) * uy + (a - b - c + d) * ux * uy;
        }

        V3 metal (V3 n, V3 base, float rough)
        {
            const V3 r = { 2.0f * n.z * n.x, 2.0f * n.z * n.y, 2.0f * n.z * n.z - 1.0f };
            const float fres = 1.0f + 0.25f * std::pow (1.0f - jmax (0.0f, n.z), 5.0f);
            return mul (env (r, rough), base) * (0.92f * fres) + mul (irradiance (n), base) * 0.06f;
        }

        V3 dielectric (V3 n, V3 base, float rough)
        {
            const V3 r = { 2.0f * n.z * n.x, 2.0f * n.z * n.y, 2.0f * n.z * n.z - 1.0f };
            const float f = 0.04f + 0.96f * std::pow (1.0f - jmax (0.0f, n.z), 5.0f);
            return mul (irradiance (n), base) * 0.75f + env (r, rough) * (f * (1.0f - rough * 0.6f));
        }

        struct Hit
        {
            bool ok = false;
            float z = -1e9f, cov = 0.0f;
            V3 n { 0, 0, 1 };
            float u = 0, v = 0, fw = 0.1f;   // współrzędne materiału (mm), szerokość piksela w mm
            float px = 0.1f;                 // rozmiar piksela (mm)
            float ao = 1.0f;
            float X = 0, Y = 0;
            const MicPart* part = nullptr;
        };

        V3 shade (const Hit& h)
        {
            const auto& m = h.part->mat;
            const V3 base = col3 (m.col);
            V3 n = h.n;
            auto holeInterior = [&] () -> V3
            {
                if (h.part->capR > 0.0f)
                {
                    const float dx = h.X - h.part->cx, dy = h.Y - h.part->capY;
                    const float d = std::sqrt (dx * dx + dy * dy) / h.part->capR;
                    if (d < 1.0f)
                    {
                        const V3 cc = col3 (h.part->capCol);
                        const float sh = 0.35f + 0.65f * (1.0f - d * d) * (0.6f + 0.4f * (-dy / h.part->capR + 1.0f) * 0.5f);
                        const float ring = d > 0.86f ? 0.55f : 1.0f;
                        return cc * (sh * ring * 0.55f);
                    }
                }
                return V3 { 0.012f, 0.011f, 0.011f };
            };

            switch (m.type)
            {
                case Mat::Satin:
                {
                    const float br = 0.9f + 0.2f * vnoise (h.u * 0.8f, h.v * 0.02f) + 0.05f * vnoise (h.u * 6.0f, h.v * 0.1f);
                    return metal (n, base, m.rough) * br;
                }
                case Mat::Chrome:     return metal (n, base, m.rough);
                case Mat::DarkChrome: return metal (n, base, m.rough);
                case Mat::Gunmetal:   return metal (n, base, m.rough) * (0.92f + 0.12f * vnoise (h.u * 0.7f, h.v * 0.03f));
                case Mat::Brass:      return metal (n, base, m.rough);
                case Mat::Paint:      return dielectric (n, base, m.rough);
                case Mat::BlackSatin: return dielectric (n, base, m.rough);
                case Mat::Glass:      return dielectric (n, base, 0.03f) * 1.4f;
                case Mat::Foam:
                {
                    const float nz = vnoise (h.u * 1.6f, h.v * 1.6f) * 0.6f + vnoise (h.u * 4.0f, h.v * 4.0f) * 0.4f;
                    const V3 nn = norm (n + V3 { (nz - 0.5f) * 0.6f, (vnoise (h.v * 1.6f, h.u * 1.6f) - 0.5f) * 0.6f, 0.0f });
                    return mul (irradiance (nn), base) * (0.55f + 0.6f * nz);
                }
                case Mat::Knurl:
                {
                    const float a = fract ((h.u + h.v) / m.pitch) - 0.5f, b2 = fract ((h.u - h.v) / m.pitch) - 0.5f;
                    const V3 nn = norm (n + V3 { (a + b2) * 0.5f, (a - b2) * 0.5f, 0.0f });
                    return dielectric (nn, base, m.rough);
                }
                case Mat::Ribs: return dielectric (n, base, m.rough);
                case Mat::Mesh: case Mat::MeshDark: case Mat::MeshGold: case Mat::MeshBlack:
                {
                    const float p = jmax (m.pitch, 3.4f * h.px);    // siatka zawsze czytelna
                    const float d1 = (h.u + h.v) / p, d2 = (h.u - h.v) / p;
                    const float f1 = fract (d1) - 0.5f, f2 = fract (d2) - 0.5f;
                    const float ww = 0.22f;
                    const float aa = jmax (0.04f, h.fw / p * 0.9f);
                    const float w1 = sstep (ww + aa, ww - aa, std::abs (f1)), w2 = sstep (ww + aa, ww - aa, std::abs (f2));
                    const bool over = (((int) std::floor (d1) + (int) std::floor (d2)) & 1) != 0;
                    float cov = jmin (1.0f, w1 + w2);
                    const float density = 1.0f - (1.0f - 2.0f * ww) * (1.0f - 2.0f * ww);
                    const float blend = sstep (0.14f, 0.34f, h.fw / p);        // daleko: uśredniona tekstura
                    // normalne drutów
                    const float s1 = jlimit (-1.0f, 1.0f, f1 / ww), s2 = jlimit (-1.0f, 1.0f, f2 / ww);
                    const V3 tu = norm ({ n.z, 0.0f, -n.x });
                    const V3 tv { 0, 1, 0 };
                    const bool top1 = over ? (w1 >= w2) : (w1 > w2 * 1.2f);
                    const float s = top1 ? s1 : s2;
                    const V3 dir = top1 ? norm (tu + tv) : norm (tu - tv);
                    const V3 nw = norm (n + dir * (s * 0.75f));
                    const float rough = m.rough;
                    V3 wire = m.type == Mat::MeshBlack ? dielectric (nw, base, rough) : metal (nw, base, rough);
                    wire = wire * (0.75f + 0.25f * (1.0f - std::abs (s)));
                    // druga, wewnętrzna warstwa siatki
                    const float e1 = fract ((h.u * 1.3f + h.v * 0.7f) / (p * 0.8f) + 0.25f) - 0.5f;
                    const float inner = sstep (0.32f, 0.18f, std::abs (e1)) * (1.0f - blend);
                    V3 hole = holeInterior();
                    hole = hole + metal (n, base, 0.4f) * (0.18f * inner);
                    const V3 sharp = wire * cov + hole * (1.0f - cov);
                    const V3 avg = metal (n, base, rough + 0.15f) * density + hole * (1.0f - density);
                    return sharp * (1.0f - blend) + avg * blend;
                }
                case Mat::SlotsH: case Mat::SlotsV: case Mat::Perforated: case Mat::Honeycomb:
                {
                    const float p = jmax (m.pitch, (m.type == Mat::SlotsH || m.type == Mat::SlotsV ? 3.6f : 4.2f) * h.px);
                    float hole = 0.0f;
                    const float aa = jmax (0.05f, h.fw / p);
                    if (m.type == Mat::SlotsH)
                    {
                        const float fv = fract (h.v / p), fu = fract (h.u / (p * 3.2f));
                        hole = sstep (0.0f, aa, fv) * sstep (0.5f, 0.5f - aa, fv) * sstep (0.0f, aa, fu) * sstep (0.86f, 0.86f - aa, fu);
                    }
                    else if (m.type == Mat::SlotsV)
                    {
                        const float fu = fract (h.u / p), fv = fract (h.v / (p * 7.0f));
                        hole = sstep (0.0f, aa, fu) * sstep (0.5f, 0.5f - aa, fu) * sstep (0.0f, aa * 0.3f, fv) * sstep (0.9f, 0.9f - aa * 0.3f, fv);
                    }
                    else
                    {
                        // heksagonalna siatka otworów
                        const float rowH = p * 0.866f;
                        const float row = std::floor (h.v / rowH);
                        const float off = std::fmod (std::abs (row), 2.0f) > 0.5f ? p * 0.5f : 0.0f;
                        const float cxh = (std::floor ((h.u - off) / p) + 0.5f) * p + off;
                        const float cyh = (row + 0.5f) * rowH;
                        float best = 1e9f;
                        for (int dy = -1; dy <= 1; ++dy)
                            for (int dx = -1; dx <= 1; ++dx)
                            {
                                const float rr = row + (float) dy;
                                const float o2 = std::fmod (std::abs (rr), 2.0f) > 0.5f ? p * 0.5f : 0.0f;
                                const float hx = (std::floor ((h.u - o2) / p) + 0.5f + (float) dx) * p + o2;
                                const float hy = (rr + 0.5f) * rowH;
                                best = jmin (best, std::hypot (h.u - hx, h.v - hy));
                            }
                        ignoreUnused (cxh, cyh);
                        const float rad = (m.type == Mat::Honeycomb ? 0.40f : 0.30f) * p;
                        hole = sstep (rad + aa * p * 0.5f, rad - aa * p * 0.5f, best);
                    }
                    const float blend = sstep (0.25f, 0.6f, h.fw / p);
                    const float meanHole = m.type == Mat::SlotsH ? 0.43f : m.type == Mat::SlotsV ? 0.45f : (m.type == Mat::Honeycomb ? 0.55f : 0.33f);
                    hole = hole * (1.0f - blend) + meanHole * blend;
                    const V3 surf = (m.type == Mat::SlotsH && m.col.getRed() < 240 && m.col.getBlue() < 200) ? dielectric (n, base, m.rough) : metal (n, base, m.rough);
                    return surf * (1.0f - hole) + holeInterior() * hole;
                }
            }
            return base;
        }

        // ---- trafienie w część ----
        inline float sampleProfile (const MicPart& p, float y, float& slope)
        {
            const auto& ys = p.ys; const auto& rs = p.rs;
            if (y < ys.front() || y > ys.back()) { slope = 0; return -1.0f; }
            auto it = std::upper_bound (ys.begin(), ys.end(), y);
            size_t i = (size_t) std::max<long> (1, (long) (it - ys.begin())) ;
            if (i >= ys.size()) i = ys.size() - 1;
            const float y0 = ys[i - 1], y1 = ys[i];
            const float t = y1 > y0 ? (y - y0) / (y1 - y0) : 0.0f;
            slope = y1 > y0 ? (rs[i] - rs[i - 1]) / (y1 - y0) : 0.0f;
            return rs[i - 1] + (rs[i] - rs[i - 1]) * t;
        }

        bool hitPart (const MicPart& p, float X, float Y, float pxmm, Hit& h)
        {
            if (p.face)
            {
                const float R = p.rs[0], dx = X - p.cx, dy = Y - p.cy, rho = std::sqrt (dx * dx + dy * dy);
                if (rho > R + pxmm) return false;
                const float rim = jmin (p.faceRim, R * 0.5f);
                float z = 10.0f + p.zBias;
                V3 n { 0, 0, 1 };
                if (rho > R - rim)
                {
                    const float t = jlimit (0.0f, 1.0f, (rho - (R - rim)) / rim);
                    const float s = std::sqrt (jmax (0.0f, 1.0f - t * t));
                    z = 10.0f + p.zBias - rim * (1.0f - s);
                    const float k = t / jmax (0.05f, s);
                    n = norm ({ dx / jmax (1e-4f, rho) * k, dy / jmax (1e-4f, rho) * k, 1.0f });
                }
                if (z <= h.z) return false;
                h.ok = true; h.z = z; h.n = n; h.u = X; h.v = Y; h.fw = pxmm; h.px = pxmm; h.part = &p; h.X = X; h.Y = Y;
                h.cov = jlimit (0.0f, 1.0f, (R - rho) / pxmm + 0.5f);
                h.ao = 1.0f;
                return true;
            }

            const float a0 = p.horizontal ? X : Y;          // współrzędna wzdłuż osi
            const float b0 = p.horizontal ? Y - p.cy : X - p.cx;   // współrzędna poprzeczna
            float slope = 0.0f;
            const float r = sampleProfile (p, a0, slope);
            if (r <= 0.0f || std::abs (b0) > r + pxmm) return false;
            const float a = r, bd = r * p.depth;
            const float xn = jlimit (-1.0f, 1.0f, b0 / a), t = std::abs (xn);
            const float zn = exactlyEqual (p.n, 2.0f) ? std::sqrt (jmax (0.0f, 1.0f - t * t)) : std::pow (jmax (0.0f, 1.0f - std::pow (t, p.n)), 1.0f / p.n);
            const float z = bd * zn + p.zBias;
            if (z <= h.z) return false;
            // normalna przekroju
            const float Fx = p.n * std::pow (t, p.n - 1.0f) * (xn < 0 ? -1.0f : 1.0f) / a;
            const float Fz = p.n * std::pow (jmax (zn, 1e-4f), p.n - 1.0f) / bd;
            float nx = Fx, nz = Fz;
            const float l = std::sqrt (nx * nx + nz * nz); nx /= l; nz /= l;
            const float ny = -(nx * xn * slope + nz * zn * slope * p.depth);
            V3 n = norm ({ nx, ny, nz });
            if (p.horizontal) n = { n.y, n.x, n.z };
            h.ok = true; h.z = z; h.n = n; h.part = &p; h.X = X; h.Y = Y;
            const float phi = std::asin (xn);
            h.u = phi * a; h.v = a0;
            h.fw = pxmm / jmax (0.12f, zn);
            h.px = pxmm;
            h.cov = jlimit (0.0f, 1.0f, (r - std::abs (b0)) / pxmm + 0.5f);
            // okluzja przy złączach części
            const float dEnd = jmin (a0 - p.ys.front(), p.ys.back() - a0);
            h.ao = 0.62f + 0.38f * sstep (0.0f, 1.4f, dEnd);
            return true;
        }

        inline uint8 toByte (float x) { return (uint8) jlimit (0, 255, roundToInt (x * 255.0f)); }
    }

    // =============================================================================================
    const MicShape& MicRenderer::getShape (int shape)
    {
        static std::map<int, MicShape> shapes;
        static CriticalSection lock;
        const ScopedLock sl (lock);
        auto it = shapes.find (shape);
        if (it == shapes.end()) it = shapes.emplace (shape, shapeFor (shapeName (shape))).first;
        return it->second;
    }

    float MicRenderer::aspect (int shape)
    {
        const auto& s = getShape (shape);
        return s.bounds.getWidth() / jmax (1.0f, s.bounds.getHeight());
    }

    Image MicRenderer::render (int shape, int heightPx, float widthLimitPx)
    {
        const auto& s = getShape (shape);
        const float margin = jmax (2.0f, (float) heightPx * 0.02f);
        float scale = ((float) heightPx - 2.0f * margin) / s.bounds.getHeight();
        if (widthLimitPx > 0.0f && s.bounds.getWidth() * scale > widthLimitPx - 2.0f * margin)
            scale = (widthLimitPx - 2.0f * margin) / s.bounds.getWidth();
        const int W = jmax (4, roundToInt (s.bounds.getWidth() * scale + 2.0f * margin));
        const int H = jmax (4, roundToInt (s.bounds.getHeight() * scale + 2.0f * margin));
        Image img (Image::ARGB, W, H, true);
        const float pxmm = 1.0f / scale;
        {
            Image::BitmapData bd (img, Image::BitmapData::writeOnly);
            for (int py = 0; py < H; ++py)
            {
                const float Y = s.bounds.getY() + ((float) py + 0.5f - margin) * pxmm;
                for (int px = 0; px < W; ++px)
                {
                    const float X = s.bounds.getX() + ((float) px + 0.5f - margin) * pxmm;
                    Hit front, back;
                    for (const auto& p : s.parts)
                    {
                        Hit h;
                        if (! hitPart (p, X, Y, pxmm, h)) continue;
                        if (h.z > front.z) { back = front; front = h; }
                        else if (h.z > back.z) back = h;
                    }
                    if (! front.ok) continue;
                    V3 c = shade (front) * front.ao;
                    float alpha = front.cov;
                    if (front.cov < 1.0f && back.ok)
                    {
                        const V3 cb = shade (back) * back.ao;
                        const float ab = back.cov * (1.0f - front.cov);
                        c = c * front.cov + cb * ab;
                        alpha = front.cov + ab;
                        if (alpha > 0.0f) c = c * (1.0f / alpha);
                    }
                    // mapowanie tonów + gamma
                    auto tm = [] (float x) { x = 1.0f - std::exp (-x * 1.25f); return std::pow (jmax (0.0f, x), 1.0f / 2.2f); };
                    const float r = tm (c.x), g = tm (c.y), b = tm (c.z);
                    bd.setPixelColour (px, py, Colour::fromFloatRGBA (r, g, b, 1.0f).withAlpha (jlimit (0.0f, 1.0f, alpha)));
                }
            }
        }

        // okrągłe logo M na korpusie
        {
            Graphics g (img);
            const Point<float> c ((s.badgeX - s.bounds.getX()) * scale + margin, (s.badgeY - s.bounds.getY()) * scale + margin);
            drawMBadge (g, c, s.badgeSize * scale, s.badgeOnDark);
        }
        return img;
    }

    namespace
    {
        std::map<int64, Image>& cacheMap() { static std::map<int64, Image> m; return m; }
        CriticalSection& cacheLock() { static CriticalSection c; return c; }
        int64 cacheKey (int shape, int h, float w) { return ((int64) shape << 40) | ((int64) h << 20) | (int64) roundToInt (w); }
    }

    Image MicRenderer::cached (int shape, int heightPx, float widthLimitPx)
    {
        const int64 key = cacheKey (shape, heightPx, widthLimitPx);
        {
            const ScopedLock sl (cacheLock());
            auto it = cacheMap().find (key);
            if (it != cacheMap().end()) return it->second;
        }
        auto img = render (shape, heightPx, widthLimitPx);
        const ScopedLock sl (cacheLock());
        if (cacheMap().size() > 400) cacheMap().clear();
        cacheMap()[key] = img;
        return img;
    }

    bool MicRenderer::isCached (int shape, int heightPx, float widthLimitPx)
    {
        const ScopedLock sl (cacheLock());
        return cacheMap().count (cacheKey (shape, heightPx, widthLimitPx)) > 0;
    }

    void MicRenderer::clearCache() { const ScopedLock sl (cacheLock()); cacheMap().clear(); }

    // =============================================================================================
    void drawMBadge (Graphics& g, Point<float> c, float D, bool onDark, Colour accent)
    {
        if (D < 3.0f) return;
        const float R = D * 0.5f;
        // cień
        g.setColour (Colours::black.withAlpha (0.45f));
        g.fillEllipse (c.x - R, c.y - R + R * 0.12f, D, D);
        // chromowany pierścień
        ColourGradient ring (Colour (0xfff7f7f8), c.x - R * 0.6f, c.y - R, Colour (0xff4a4b50), c.x + R * 0.5f, c.y + R, false);
        ring.addColour (0.45, Colour (0xffb9bac0));
        ring.addColour (0.62, Colour (0xff77787e));
        g.setGradientFill (ring);
        g.fillEllipse (c.x - R, c.y - R, D, D);
        g.setColour (Colours::black.withAlpha (onDark ? 0.6f : 0.4f));
        g.drawEllipse (c.x - R, c.y - R, D, D, jmax (0.5f, R * 0.05f));
        // ciemne wnętrze
        const float ri = R * 0.8f;
        ColourGradient in (Colour (0xff1d1e24), c.x, c.y - ri, Colour (0xff050506), c.x, c.y + ri, false);
        g.setGradientFill (in);
        g.fillEllipse (c.x - ri, c.y - ri, 2 * ri, 2 * ri);
        ColourGradient glow (accent.withAlpha (0.35f), c.x, c.y, accent.withAlpha (0.0f), c.x + ri, c.y, true);
        g.setGradientFill (glow);
        g.fillEllipse (c.x - ri, c.y - ri, 2 * ri, 2 * ri);
        g.setColour (accent.withAlpha (0.75f));
        g.drawEllipse (c.x - ri, c.y - ri, 2 * ri, 2 * ri, jmax (0.4f, R * 0.045f));
        // litera M
        g.setFont (Font (FontOptions (ri * 1.45f, Font::bold)));
        const Rectangle<float> tr (c.x - ri, c.y - ri * 1.02f, 2 * ri, 2 * ri);
        g.setColour (Colours::black.withAlpha (0.6f));
        g.drawText ("M", tr.translated (0.0f, R * 0.06f), Justification::centred, false);
        ColourGradient gold (accent.brighter (0.5f), c.x, c.y - ri * 0.6f, accent.darker (0.35f), c.x, c.y + ri * 0.6f, false);
        g.setGradientFill (gold);
        g.drawText ("M", tr, Justification::centred, false);
        // połysk
        ColourGradient gloss (Colours::white.withAlpha (0.35f), c.x, c.y - R, Colours::white.withAlpha (0.0f), c.x, c.y, false);
        g.setGradientFill (gloss);
        g.fillEllipse (c.x - ri, c.y - ri, 2 * ri, ri * 1.1f);
    }
}
