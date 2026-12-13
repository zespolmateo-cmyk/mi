#include "MicLibrary.h"
#include "DSP/BandFilter.h"
#include <map>

namespace mmm
{
    namespace
    {
        Band HP (float f, float q = 0.707f)    { return { BT::HP, f, q, 0.0f }; }
        Band LP (float f, float q = 0.707f)    { return { BT::LP, f, q, 0.0f }; }
        Band LS (float f, float q, float g)    { return { BT::LS, f, q, g }; }
        Band HS (float f, float q, float g)    { return { BT::HS, f, q, g }; }
        Band PK (float f, float q, float g)    { return { BT::PK, f, q, g }; }

        // typowe zestawy dodane tam, gdzie prawdziwy mikrofon nie ma przełączników
        FilterSet lowA (float f)  { return { "Low 1", { LS (f, 0.6f, -4.0f) } }; }
        FilterSet lowB (float f)  { return { "Low 2", { LS (f, 0.6f, -7.0f) } }; }
        FilterSet lowSoft (float f, float hf = 9000.0f) { return { "Low+Soft", { LS (f, 0.6f, -7.0f), HS (hf, 0.7f, -2.0f) } }; }
    }

    double bandsDb (const Bands& b, double f, double fs, float gainScale)
    {
        double sum = 0.0;
        for (const auto& band : b)
        {
            Biquad bq;
            setBand (bq, band, fs, gainScale);
            sum += biquadMagDb (bq, f, fs);
        }
        return sum;
    }

    // -------------------------------------------------------------------------------------------------
    // Charakterystyki na podstawie opublikowanych wykresów i opisów (przybliżenia filtrami 2. rzędu).
    // -------------------------------------------------------------------------------------------------
    const std::vector<MicModel>& micModels()
    {
        static const std::vector<MicModel> m = {
            // ===================== POJEMNOŚCIOWE WIELKOMEMBRANOWE =====================
            { "M-47K", catLDC, Pattern::Cardioid, Capsule::LDC,
              { HP (30), LS (120, 0.7f, 1.0f), PK (250, 0.9f, 1.0f), PK (900, 1.2f, 0.5f), PK (4500, 1.2f, 2.5f), PK (9000, 2.5f, -1.5f), PK (12000, 2.0f, 1.0f), HS (14500, 0.7f, -2.5f) },
              { lowA (100), lowB (160), lowSoft (160) },
              9.0f, 180.0f, 0.35f, 1.0f, 0.50f, 0.50f, false,
              "Lampowy pojemnościowy, lata 50.",
              "Lampowy klasyk wielkomembranowy. Gęsty, ciepły dół i środek, wyraźna prezencja ok. 5 kHz, przycięte sybilanty ok. 9 kHz i łagodna góra.",
              "Wokal, gitara akustyczna, wzmacniacz basowy" },

            { "M-47 FET", catLDC, Pattern::Cardioid, Capsule::LDC,
              { HP (25), PK (80, 0.8f, 1.0f), PK (400, 1.0f, -1.0f), PK (6500, 1.0f, 3.0f), PK (11000, 2.0f, 1.0f), HS (15000, 0.7f, -2.5f) },
              { { "Bass Cut", { LS (140, 0.6f, -6.0f) } }, { "Kick", { PK (60, 1.0f, 3.0f), PK (400, 1.0f, -3.0f) } }, { "Cut+Kick", { LS (140, 0.6f, -4.0f), PK (60, 1.0f, 3.0f), PK (400, 1.0f, -3.0f) } } },
              9.0f, 170.0f, 0.35f, 1.0f, 0.0f, 0.55f, false,
              "Tranzystorowy pojemnościowy, lata 70.",
              "Tranzystorowy następca lampowej legendy: zwarty, mocny dół, wyraźna prezencja 6-7 kHz i kontrolowana góra. Znakomity na stopę i bas.",
              "Stopa, bas, wokal rockowy, wzmacniacz" },

            { "M-67 NOS", catLDC, Pattern::Cardioid, Capsule::LDC,
              { HP (45, 0.6f), LS (150, 0.6f, -1.5f), PK (300, 0.8f, 0.8f), PK (1500, 1.0f, 0.5f), PK (5000, 1.0f, 1.5f), PK (9500, 1.6f, 2.0f), HS (15000, 0.7f, -2.5f) },
              { { "HPF", { LS (360, 0.6f, -10.0f) } }, { "Pad", { LS (100, 0.6f, -3.0f), HS (7200, 0.7f, -3.0f) } }, { "HPF+Pad", { LS (360, 0.6f, -10.0f), HS (7200, 0.7f, -3.0f) } } },
              9.0f, 180.0f, 0.35f, 1.0f, 0.40f, 0.45f, false,
              "Lampowy pojemnościowy, lata 60.",
              "Lampowy mikrofon z nowej kapsuły z dawnych zapasów. Pełny i ciepły, z autorytatywnym środkiem, łagodnie przyciętą górą i spokojnym dołem.",
              "Wokal, gitara akustyczna, fortepian" },

            { "M-87 Vintage", catLDC, Pattern::Cardioid, Capsule::LDC,
              { HP (32), PK (200, 0.8f, 0.5f), PK (3000, 1.2f, 1.0f), PK (10000, 1.5f, 2.5f), HS (16000, 0.7f, -2.5f) },
              { { "HPF", { LS (180, 0.6f, -6.0f) } }, { "Pad", { LS (100, 0.6f, -1.0f), HS (7400, 0.7f, -2.5f) } }, { "HPF+Pad", { LS (180, 0.6f, -6.0f), HS (7400, 0.7f, -3.0f) } } },
              9.0f, 180.0f, 0.35f, 1.0f, 0.0f, 0.30f, false,
              "Tranzystorowy pojemnościowy, lata 70.",
              "Studyjny standard z dzieloną płytką kapsuły. Gładka charakterystyka z delikatnym podbiciem wyższego środka i góry - wokal łatwo siada w miksie.",
              "Wokal, gitara akustyczna, wzmacniacz gitarowy" },

            { "M-103", catLDC, Pattern::Cardioid, Capsule::LDC,
              { HP (40, 0.6f), HS (6000, 0.7f, 3.5f), PK (10000, 1.2f, 1.0f), HS (16500, 0.7f, -2.0f) },
              { { "Low 80", { LS (80, 0.6f, -5.0f) } }, lowB (150), lowSoft (150, 8000.0f) },
              9.0f, 180.0f, 0.35f, 1.0f, 0.0f, 0.0f, false,
              "Beztransformatorowy pojemnościowy, lata 90.",
              "Nowoczesny klasyk: płaski do ok. 5 kHz, powyżej szeroka prezencja +4 dB. Bezpośredni, czysty, bardzo niski szum.",
              "Wokal, lektor, gitara akustyczna, smyczki" },

            { "M-12", catLDC, Pattern::Cardioid, Capsule::LDC,
              { HP (30), PK (180, 0.8f, 0.6f), PK (2000, 1.4f, -1.5f), PK (6000, 1.2f, 1.5f), PK (11500, 1.4f, 3.5f), HS (16000, 0.7f, 0.5f) },
              { lowA (100), { "Soft", { HS (9000, 0.7f, -2.5f) } }, { "Low+Soft", { LS (100, 0.6f, -4.0f), HS (9000, 0.7f, -2.5f) } } },
              9.0f, 180.0f, 0.30f, 0.9f, 0.40f, 0.30f, false,
              "Lampowy pojemnościowy, lata 50.",
              "Lampowy klasyk z charakterystycznym małym dołkiem ok. 2 kHz i lśniącą, powietrzną górą. Oddechowy wokal bez wyostrzania sybilantów.",
              "Wokal, fortepian, overheady" },

            { "M-251", catLDC, Pattern::Cardioid, Capsule::LDC,
              { HP (28), LS (120, 0.7f, 1.2f), PK (400, 1.0f, 0.8f), PK (2200, 1.4f, -1.2f), PK (5500, 1.2f, 1.0f), PK (12000, 1.3f, 3.0f), HS (16000, 0.7f, -0.5f) },
              { lowA (110), lowB (180), lowSoft (180) },
              9.0f, 180.0f, 0.30f, 0.9f, 0.45f, 0.40f, false,
              "Lampowy pojemnościowy, lata 50.",
              "Lampa i mosiężna kapsuła: powietrzna góra jak w M-12, a do tego bardziej autorytatywny, rocznikowy dolny środek.",
              "Wokal, fortepian, overheady" },

            { "M-414 US", catLDC, Pattern::Cardioid, Capsule::LDC,
              { HP (30), PK (150, 0.8f, 0.5f), PK (2500, 1.4f, -0.5f), PK (7000, 1.2f, 1.0f), PK (12000, 1.5f, 1.5f), HS (17000, 0.7f, -1.5f) },
              { { "75 Hz", { HP (75) } }, { "150 Hz", { HP (150) } }, { "150+Pad", { HP (150), HS (8000, 0.7f, -1.0f) } } },
              9.0f, 180.0f, 0.35f, 1.0f, 0.0f, 0.15f, false,
              "Tranzystorowy pojemnościowy, lata 70.",
              "Jeden z najpowszechniejszych pojemnościowych. Kapsuła z nylonową membraną: brzmienie neutralne z lekko otwartą górą - idealny w parach stereo.",
              "Fortepian, overheady, smyczki, para stereo" },

            { "M-800", catLDC, Pattern::Cardioid, Capsule::LDC,
              { HP (35), PK (250, 0.9f, -1.0f), PK (1200, 0.9f, 0.8f), PK (4000, 1.0f, 1.5f), PK (9000, 1.2f, 2.5f), PK (13000, 1.6f, 3.5f), HS (18000, 0.7f, -1.0f) },
              { lowA (100), { "Smooth", { PK (8500, 1.2f, -3.0f) } }, { "Low+Smooth", { LS (100, 0.6f, -4.0f), PK (8500, 1.2f, -3.0f) } } },
              8.0f, 190.0f, 0.30f, 1.0f, 0.30f, 0.15f, false,
              "Lampowy pojemnościowy, nowoczesny",
              "Nowoczesny lampowy z chłodzeniem: bardzo jasny, powietrzny i szczegółowy, ze zwartym dołem. Wokal natychmiast przebija się przez miks.",
              "Wokal pop / hip-hop / R&B, gitara akustyczna, smyczki" },

            { "M-4050", catLDC, Pattern::Cardioid, Capsule::LDC,
              { HP (30), PK (5000, 1.0f, 1.0f), PK (10000, 1.5f, 1.5f), HS (16000, 0.7f, -1.0f) },
              { { "80 Hz", { HP (80) } }, lowB (150), { "80+Soft", { HP (80), HS (9000, 0.7f, -2.0f) } } },
              9.0f, 180.0f, 0.35f, 1.0f, 0.0f, 0.05f, false,
              "Tranzystorowy pojemnościowy, wielowzorowy",
              "Wszechstronny wielowzorowy pojemnościowy: neutralny, lekko jasny, z ogromnym zapasem głośności.",
              "Wokal, wzmacniacze, overheady, chór" },

            // ===================== DYNAMICZNE =====================
            { "M-7", catDynamic, Pattern::Cardioid, Capsule::Dynamic,
              { HP (50), PK (200, 0.8f, 1.0f), PK (1100, 1.0f, -0.5f), PK (4500, 1.0f, 1.5f), HS (9000, 0.7f, -3.0f), LP (16000) },
              { { "Bass Roll", { LS (400, 0.5f, -4.0f) } }, { "Presence", { PK (4000, 0.8f, 4.0f) } }, { "Roll+Pres", { LS (400, 0.5f, -4.0f), PK (4000, 0.8f, 4.0f) } } },
              8.0f, 200.0f, 0.25f, 0.8f, 0.0f, 0.10f, true,
              "Dynamiczny studyjny / lektorski",
              "Dynamiczny klasyk studia i radia: ciepły, gładki, odporny na sybilanty. OŚ 180° = model bez osłony przeciwwietrznej (jaśniejszy).",
              "Lektor, wokal, werbel od spodu, wzmacniacz gitarowy" },

            { "M-20", catDynamic, Pattern::Cardioid, Capsule::Dynamic,
              { HP (45, 0.6f), PK (150, 0.8f, 0.5f), PK (2500, 1.0f, 1.0f), PK (6000, 2.0f, -1.5f), HS (9000, 0.7f, -2.0f), LP (17500) },
              { { "Bass Tilt", { LS (400, 0.5f, -4.5f) } }, { "Tilt 2", { LS (400, 0.5f, -7.0f) } }, { "Tilt+Pres", { LS (400, 0.5f, -4.5f), PK (4000, 0.9f, 3.0f) } } },
              2.5f, 220.0f, 0.15f, 0.6f, 0.0f, 0.05f, false,
              "Dynamiczny wielkomembranowy, broadcast",
              "Wielkomembranowy dynamiczny z konstrukcją ograniczającą efekt zbliżeniowy. Płaski i naturalny, z przycięciem sybilantów; przełącznik 'bass tilt' ok. -4,5 dB poniżej 400 Hz.",
              "Lektor, wokal, stopa, wzmacniacz basowy" },

            { "M-88", catDynamic, Pattern::Hyper, Capsule::Dynamic,
              { HP (35), LS (180, 0.7f, 1.0f), PK (400, 1.0f, 0.5f), PK (3000, 0.7f, 2.0f), PK (7000, 0.9f, 2.5f), PK (12000, 1.2f, 1.0f), HS (16000, 0.7f, -2.0f) },
              { lowA (120), lowB (200), { "Low+Bright", { LS (120, 0.6f, -4.0f), HS (8000, 0.7f, 2.0f) } } },
              11.0f, 190.0f, 0.20f, 0.8f, 0.0f, 0.05f, false,
              "Dynamiczny hiperkardioidalny",
              "Bogaty dolny środek i szeroka prezencja od 1,5 do 15 kHz. Wyraźny efekt zbliżeniowy - pochlebny, ale nie przytłaczający.",
              "Wokal, wzmacniacz basowy, tomy, stopa" },

            { "M-441", catDynamic, Pattern::Super, Capsule::Dynamic,
              { HP (40), PK (4000, 1.0f, 1.0f), PK (10000, 1.2f, 1.0f), HS (16000, 0.7f, -2.0f) },
              { { "Brilliance", { HS (6000, 0.7f, 5.0f) } }, { "S2", { LS (300, 0.6f, -6.0f) } }, { "S3", { LS (300, 0.6f, -12.0f) } } },
              10.0f, 190.0f, 0.20f, 0.7f, 0.0f, 0.05f, false,
              "Dynamiczny superkardioidalny",
              "Klasyk o dobrze zrównoważonym, naturalnym brzmieniu. Przełącznik 'Brilliance' i wielostopniowe obcięcie basu.",
              "Wokal, werbel z góry i od spodu, wzmacniacz gitarowy" },

            { "M-58", catDynamic, Pattern::Cardioid, Capsule::Dynamic,
              { HP (50, 0.6f), LS (150, 0.7f, -2.0f), PK (5000, 1.0f, 4.5f), PK (9000, 2.0f, 2.0f), HS (11000, 0.7f, -4.0f), LP (15000) },
              { { "Low", { LS (150, 0.6f, -4.0f) } }, { "Smooth", { PK (5000, 1.0f, -3.0f) } }, { "Low+Smooth", { LS (150, 0.6f, -4.0f), PK (5000, 1.0f, -3.0f) } } },
              10.0f, 200.0f, 0.20f, 0.8f, 0.0f, 0.05f, false,
              "Dynamiczny wokalowy",
              "Najpopularniejszy wokalowy dynamiczny świata: prezencja ok. 5 kHz i opadający dół, który kompensuje efekt zbliżeniowy przy śpiewie z bliska.",
              "Wokal na żywo, rap, chórki" },

            { "M-57", catDynamic, Pattern::Cardioid, Capsule::Dynamic,
              { HP (60, 0.6f), LS (200, 0.7f, -2.5f), PK (400, 1.5f, -1.5f), PK (5500, 1.2f, 5.5f), PK (9000, 2.5f, 2.0f), HS (11000, 0.7f, -5.0f), LP (15000, 0.8f) },
              { { "Low", { LS (200, 0.6f, -4.0f) } }, { "Smooth", { PK (5500, 1.2f, -3.0f) } }, { "Low+Smooth", { LS (200, 0.6f, -4.0f), PK (5500, 1.2f, -3.0f) } } },
              10.0f, 200.0f, 0.20f, 0.8f, 0.0f, 0.05f, false,
              "Dynamiczny instrumentalny",
              "Prawdopodobnie najlepiej sprzedający się mikrofon studyjny: mocna prezencja 5-6 kHz, lekki dołek ok. 400 Hz usuwający 'nosowość' gitar i werbla.",
              "Werbel z góry i od spodu, wzmacniacz gitarowy" },

            { "M-545", catDynamic, Pattern::Cardioid, Capsule::Dynamic,
              { HP (55, 0.6f), LS (200, 0.7f, -1.5f), PK (300, 1.0f, 0.5f), PK (5000, 1.2f, 3.5f), HS (9000, 0.7f, -5.0f), LP (14000) },
              { { "Low", { LS (200, 0.6f, -4.0f) } }, { "Smooth", { PK (5000, 1.2f, -2.5f) } }, { "Low+Smooth", { LS (200, 0.6f, -4.0f), PK (5000, 1.2f, -2.5f) } } },
              10.0f, 200.0f, 0.20f, 0.8f, 0.0f, 0.10f, false,
              "Dynamiczny, lata 60.",
              "Przodek M-57 z tej samej rodziny kapsuł - cieplejszy i nieco ciemniejszy, z mniejszą prezencją. Klasyczne brzmienie lat 60.",
              "Werbel, wzmacniacz gitarowy, wokal vintage" },

            { "M-409U", catDynamic, Pattern::Super, Capsule::Dynamic,
              { HP (100, 0.6f), PK (250, 1.0f, 1.0f), PK (3500, 1.0f, 2.5f), PK (8000, 1.5f, -1.0f), HS (12000, 0.7f, -3.0f), LP (16000) },
              { lowA (150), lowB (250), lowSoft (150, 8000.0f) },
              10.0f, 210.0f, 0.15f, 0.7f, 0.0f, 0.05f, false,
              "Dynamiczny superkardioidalny",
              "Gładka góra jak na dynamiczny i mocno obcięty dół poniżej ok. 100 Hz - instrument i głos same siadają w miksie. Błyszczy na gitarze elektrycznej.",
              "Gitara elektryczna, tomy, wokal" },

            { "M-409N", catDynamic, Pattern::Super, Capsule::Dynamic,
              { HP (90, 0.6f), PK (200, 1.0f, 1.5f), PK (800, 1.5f, 1.0f), PK (3000, 1.3f, 3.0f), HS (10000, 0.7f, -4.0f), LP (14000) },
              { lowA (150), lowB (250), lowSoft (150, 8000.0f) },
              10.0f, 210.0f, 0.15f, 0.7f, 0.0f, 0.10f, false,
              "Dynamiczny, najwcześniejsza wersja 409",
              "Najwcześniejsza wersja serii 409: więcej koloru i środka niż nowsze. Dobrze radzi sobie z gitarą elektryczną i wokalem.",
              "Wokal, gitara elektryczna, tomy" },

            { "M-421B", catDynamic, Pattern::Cardioid, Capsule::Dynamic,
              { HP (35), PK (120, 0.8f, 1.0f), PK (2500, 0.8f, 2.0f), PK (5000, 1.2f, 2.0f), PK (9000, 2.0f, 1.0f), HS (13000, 0.7f, -3.0f), LP (17000) },
              { { "S1", { LS (400, 0.5f, -4.0f) } }, { "S2", { LS (400, 0.5f, -7.0f) } }, { "S3", { LS (400, 0.5f, -11.0f) } } },
              9.0f, 190.0f, 0.20f, 0.8f, 0.0f, 0.05f, false,
              "Dynamiczny wielkomembranowy",
              "Obecna, czarna wersja klasyka 421 - nieco jaśniejsza i nowocześniejsza. Prawie liniowy dół do 1 kHz i gładko rosnący wyższy środek.",
              "Tomy, wzmacniacz gitarowy, wzmacniacz basowy" },

            { "M-421S", catDynamic, Pattern::Cardioid, Capsule::Dynamic,
              { HP (40), PK (150, 0.8f, 1.5f), PK (700, 1.5f, 1.0f), PK (3000, 1.0f, 3.0f), PK (6000, 2.0f, -1.0f), HS (10000, 0.7f, -3.5f), LP (15000) },
              { { "S1", { LS (100, 0.6f, -6.0f) } }, { "S2", { LS (140, 0.6f, -8.0f) } }, { "S3", { LS (200, 0.6f, -11.0f) } } },
              9.0f, 190.0f, 0.20f, 0.8f, 0.0f, 0.10f, false,
              "Dynamiczny wielkomembranowy, wczesny",
              "Jedna z pierwszych wersji 421 z logo pisanym odręcznie - brzmienie nieco bardziej kolorowe niż w innych 421.",
              "Tomy, wzmacniacz gitarowy, wzmacniacz basowy" },

            // ===================== WSTĘGOWE =====================
            { "M-77DX", catRibbon, Pattern::Fig8, Capsule::Ribbon,
              { HP (30), LS (150, 0.6f, 1.5f), PK (400, 1.0f, 0.5f), PK (3000, 1.0f, -0.5f), HS (7000, 0.6f, -4.0f), LP (14000, 0.6f) },
              { { "100", { LS (100, 0.6f, -6.0f) } }, { "V1", { LS (140, 0.6f, -7.0f) } }, { "V2", { LS (180, 0.6f, -8.0f) } } },
              13.0f, 220.0f, 0.0f, 0.6f, 0.0f, 0.35f, false,
              "Wstęgowy, wielokierunkowy, lata 50.",
              "Kultowy wstęgowy z radia i telewizji: ciemny, jedwabisty, z bogatym dołem. Ósemka - tył zbiera równie dobrze (z odwróconą fazą).",
              "Lektor, wokal crooner, instrumenty dęte" },

            { "M-160", catRibbon, Pattern::Hyper, Capsule::Ribbon,
              { HP (35), PK (80, 1.0f, 2.0f), LS (400, 0.6f, 1.5f), PK (3500, 1.0f, 1.0f), HS (9000, 0.6f, -3.5f), LP (16000) },
              { lowA (120), lowB (200), { "Bright", { HS (6000, 0.7f, 3.0f) } } },
              11.0f, 200.0f, 0.10f, 0.6f, 0.0f, 0.30f, false,
              "Wstęgowy hiperkardioidalny, lata 60.",
              "Podwójna wstęga w hiperkardioidzie: ciepły dolny środek, delikatne podbicie ok. 80 Hz i łagodnie opadająca góra od 10 kHz.",
              "Wzmacniacz gitarowy, overheady, stopa" },

            { "M-121", catRibbon, Pattern::Fig8, Capsule::Ribbon,
              { HP (30), PK (200, 0.8f, 1.0f), HS (10000, 0.6f, -3.0f), LP (16000) },
              { lowA (120), lowB (200), { "Bright", { HS (6000, 0.7f, 3.0f) } } },
              13.0f, 220.0f, 0.0f, 0.5f, 0.0f, 0.35f, false,
              "Wstęgowy ósemkowy, nowoczesny",
              "Nowoczesny wstęgowy: naturalny i płaski do ok. 12 kHz, z lekko pełniejszym dołem. Uwielbiany na wzmacniaczach gitarowych.",
              "Wzmacniacz gitarowy, dęte, overheady" },

            { "M-4038", catRibbon, Pattern::Fig8, Capsule::Ribbon,
              { HP (40), PK (150, 0.9f, 1.0f), PK (2500, 1.0f, -1.0f), HS (8000, 0.6f, -4.5f), LP (14000) },
              { { "Bass Cut 1", { LS (100, 0.6f, -5.0f) } }, { "Bass Cut 2", { LS (180, 0.6f, -8.0f) } }, { "Bright", { HS (6000, 0.7f, 3.0f) } } },
              13.0f, 220.0f, 0.0f, 0.6f, 0.0f, 0.35f, false,
              "Wstęgowy ósemkowy, brytyjski klasyk",
              "Brytyjski klasyk wstęgowy z korzeniami w radiu: gładki, ciemny i pełny. Wybitny na overheadach i dęciakach.",
              "Overheady, dęte, wokal vintage" },

            // ===================== MAŁOMEMBRANOWE =====================
            { "M-K54", catSDC, Pattern::Cardioid, Capsule::SDC,
              { HP (35), PK (4000, 1.0f, 0.5f), PK (10000, 1.4f, 3.0f), HS (15000, 0.7f, -1.0f) },
              { lowA (80), lowB (150), lowSoft (150, 10000.0f) },
              7.0f, 150.0f, 0.10f, 0.45f, 0.30f, 0.20f, false,
              "Lampowy małomembranowy",
              "Rzadki lampowy małomembranowy z cienką niklową membraną - doskonała odpowiedź na transjenty i lekka prezencja ok. 10 kHz.",
              "Gitara akustyczna, smyczki, overheady" },

            { "M-56", catSDC, Pattern::Cardioid, Capsule::SDC,
              { HP (35), PK (200, 0.8f, 0.5f), PK (7000, 1.2f, 1.5f), PK (11000, 1.6f, 1.5f), HS (15000, 0.7f, -1.5f) },
              { lowA (80), lowB (150), lowSoft (150, 10000.0f) },
              7.0f, 150.0f, 0.10f, 0.45f, 0.30f, 0.20f, false,
              "Lampowy małomembranowy, wielowzorowy",
              "Klasyczny lampowy małomembranowy z podwójną niklową membraną: gładki i wyrazisty, świetny także pod werblem.",
              "Gitara akustyczna, smyczki, werbel od spodu" },

            { "M-84", catSDC, Pattern::Cardioid, Capsule::SDC,
              { HP (30), PK (9000, 1.3f, 0.8f), HS (14000, 0.7f, -1.5f) },
              { lowA (80), lowB (150), lowSoft (150, 10000.0f) },
              7.0f, 150.0f, 0.05f, 0.40f, 0.0f, 0.20f, false,
              "Tranzystorowy małomembranowy",
              "Ceniony za szczegółową, ale kontrolowaną, nieprzesadzoną górę i bardzo równą kardioidę.",
              "Fortepian, gitara akustyczna, overheady, werbel" },

            { "M-86", catSDC, Pattern::Cardioid, Capsule::SDC,
              { HP (35), PK (5000, 1.0f, 1.0f), PK (10000, 1.4f, 2.0f), HS (15000, 0.7f, -1.0f) },
              { lowA (80), lowB (150), lowSoft (150, 10000.0f) },
              7.0f, 150.0f, 0.10f, 0.45f, 0.0f, 0.20f, false,
              "Małomembranowy z kapsułami plecami do siebie",
              "Dwie kapsuły typu 84 ustawione plecami do siebie - rześki realizm i wszechstronność.",
              "Werbel z góry i od spodu, gitara akustyczna, wzmacniacz" },

            { "M-451", catSDC, Pattern::Cardioid, Capsule::SDC,
              { HP (30), PK (3000, 1.4f, -0.5f), PK (8000, 1.0f, 2.5f), PK (12000, 1.5f, 2.5f), HS (17000, 0.7f, -1.0f) },
              { { "75 Hz", { HP (75) } }, { "150 Hz", { HP (150) } }, { "150+Pad", { HP (150), HS (8000, 0.7f, -1.0f) } } },
              7.0f, 150.0f, 0.05f, 0.40f, 0.0f, 0.0f, false,
              "Tranzystorowy małomembranowy, modułowy",
              "Branżowy standard małomembranowy: jasny i szybki, z filtrami 75 i 150 Hz zamodelowanymi z oryginału.",
              "Overheady, fortepian, werbel od spodu, hi-hat" },

            // ===================== PERKUSYJNE =====================
            { "M-604", catDrum, Pattern::Cardioid, Capsule::Dynamic,
              { HP (60, 0.7f), PK (120, 1.0f, 1.0f), PK (600, 1.0f, -1.5f), PK (4500, 1.2f, 3.0f), HS (12000, 0.7f, -2.0f), LP (18000) },
              { { "Low", { LS (200, 0.6f, -5.0f) } }, { "Attack", { PK (5000, 1.0f, 3.0f) } }, { "Low+Attack", { LS (200, 0.6f, -5.0f), PK (5000, 1.0f, 3.0f) } } },
              8.0f, 200.0f, 0.15f, 0.7f, 0.0f, 0.0f, false,
              "Dynamiczny perkusyjny, kompaktowy",
              "Kompaktowy standard scen i studiów: lekkie podbicie 4-5 kHz pozwala tomom i werblowi przebić się przez miks.",
              "Werbel z góry, tomy" },

            { "M-4", catDrum, Pattern::Hyper, Capsule::Dynamic,
              { HP (45), PK (100, 1.0f, 2.0f), PK (400, 1.0f, -2.5f), PK (5000, 1.0f, 3.0f), HS (12000, 0.7f, -3.0f) },
              { { "F1", { LS (250, 0.6f, -5.0f), HS (1500, 0.6f, 3.0f) } }, { "F2", { LS (250, 0.6f, -6.0f), HS (1500, 0.6f, 6.0f) } }, { "F3", { LS (250, 0.6f, -7.0f), HS (1500, 0.6f, 8.0f) } } },
              10.0f, 170.0f, 0.15f, 0.7f, 0.0f, 0.0f, false,
              "Dynamiczny instrumentalny, kompaktowy",
              "Kompaktowy mikrofon instrumentalny: głęboki dół, przycięty dolny środek i atak 4-7 kHz. Świetny na tomy, dobrze radzi sobie z gitarą i werblem.",
              "Werbel, tomy, wzmacniacz gitarowy" },

            { "M-12A", catDrum, Pattern::Cardioid, Capsule::Dynamic,
              { HP (30), PK (80, 1.2f, 4.0f), PK (500, 1.0f, -2.0f), PK (1500, 1.0f, 1.0f), PK (3500, 1.5f, 2.0f), HS (8000, 0.7f, -4.0f), LP (13000) },
              { { "F1", { LS (50, 0.7f, 3.0f), HS (1500, 0.6f, 4.0f) } }, { "F2", { LS (50, 0.7f, 4.5f), HS (1500, 0.6f, 6.0f) } }, { "F3", { LS (50, 0.7f, 6.0f), HS (1500, 0.6f, 8.0f) } } },
              9.0f, 150.0f, 0.20f, 0.8f, 0.0f, 0.15f, false,
              "Dynamiczny wielkomembranowy, lata 50.",
              "Dynamiczny z lat 50. z rezonansem w dole - klasyczna stopa z mięsem i naturalnym środkiem. Bywa łączony z M-421.",
              "Stopa, wzmacniacz basowy, wokal vintage" },

            { "M-112", catDrum, Pattern::Cardioid, Capsule::Dynamic,
              { HP (25), PK (100, 1.3f, 5.0f), PK (450, 1.0f, -1.5f), PK (4000, 2.5f, 6.0f), HS (9000, 0.7f, -3.0f), LP (15000) },
              { { "F1", { LS (50, 0.7f, 3.0f), HS (1500, 0.6f, 4.0f) } }, { "F2", { LS (50, 0.7f, 4.5f), HS (1500, 0.6f, 6.0f) } }, { "F3", { LS (50, 0.7f, 6.0f), HS (1500, 0.6f, 8.0f) } } },
              9.0f, 140.0f, 0.20f, 0.8f, 0.0f, 0.0f, false,
              "Dynamiczny do stopy",
              "Mikrofon do stopy w kształcie jajka: szczyt ok. 100 Hz, płaski środek i wąska prezencja ok. 4 kHz na klik bijaka.",
              "Stopa, wzmacniacz basowy" },

            { "M-6", catDrum, Pattern::Cardioid, Capsule::Dynamic,
              { HP (30), PK (60, 0.9f, 5.0f), PK (400, 0.8f, -7.0f), PK (3500, 1.0f, 4.0f), PK (8000, 1.5f, 2.0f), HS (12000, 0.7f, -3.0f) },
              { { "F1", { LS (50, 0.7f, 3.0f), HS (1500, 0.6f, 4.0f) } }, { "F2", { LS (50, 0.7f, 4.5f), HS (1500, 0.6f, 6.0f) } }, { "F3", { LS (50, 0.7f, 6.0f), HS (1500, 0.6f, 8.0f) } } },
              9.0f, 140.0f, 0.15f, 0.8f, 0.0f, 0.0f, false,
              "Dynamiczny do stopy, wyprofilowany",
              "Mocno wyprofilowany 'gotowy do miksu': głęboki dół, wycięty dolny środek ok. 400 Hz i wyraźny klik bijaka.",
              "Stopa, floor tom, wzmacniacz basowy" },

            { "M-52", catDrum, Pattern::Super, Capsule::Dynamic,
              { HP (25), PK (80, 0.9f, 3.0f), PK (500, 0.9f, -2.0f), PK (4000, 1.5f, 7.0f), HS (10000, 0.7f, -5.0f), LP (14000) },
              { { "F1", { LS (50, 0.7f, 3.0f), HS (1500, 0.6f, 4.0f) } }, { "F2", { LS (50, 0.7f, 4.5f), HS (1500, 0.6f, 6.0f) } }, { "F3", { LS (50, 0.7f, 6.0f), HS (1500, 0.6f, 8.0f) } } },
              10.0f, 140.0f, 0.15f, 0.8f, 0.0f, 0.0f, false,
              "Dynamiczny superkardioidalny do stopy",
              "Bardzo głęboki dół przy zrównoważonym brzmieniu i wyraźny szczyt ok. 4 kHz.",
              "Stopa, wzmacniacz basowy" },

            { "M-SUB", catDrum, Pattern::Wide, Capsule::Speaker,
              { HP (22), PK (50, 1.2f, 8.0f), LP (160, 0.8f), LP (260, 0.7f) },
              { { "Sub+", { PK (40, 1.0f, 3.0f) } }, { "Tight", { PK (40, 1.0f, -3.0f), PK (100, 1.0f, 2.0f) } }, { "Deep", { PK (35, 1.0f, 6.0f) } } },
              4.0f, 120.0f, 0.0f, 0.3f, 0.0f, 0.25f, false,
              "Głośnik jako mikrofon (sub)",
              "Membrana głośnika użyta jako mikrofon - zbiera głównie najniższe częstotliwości. Zduplikuj ślad i dodaj równolegle, aby stopa i bas dostały 'uderzenia'.",
              "Stopa (równolegle), floor tom, wzmacniacz basowy" },
        };
        return m;
    }

    int numMics() { return (int) micModels().size(); }

    int micIndex (const juce::String& name)
    {
        for (int i = 0; i < numMics(); ++i) if (name == micModels()[(size_t) i].name) return i;
        return -1;
    }

    float patternA (Pattern p)
    {
        switch (p)
        {
            case Pattern::Omni:     return 1.0f;
            case Pattern::Wide:     return 0.7f;
            case Pattern::Cardioid: return 0.5f;
            case Pattern::Super:    return 0.37f;
            case Pattern::Hyper:    return 0.25f;
            case Pattern::Fig8:     return 0.0f;
        }
        return 0.5f;
    }

    juce::String patternName (Pattern p)
    {
        switch (p)
        {
            case Pattern::Omni:     return PL ("dookólna");
            case Pattern::Wide:     return PL ("szeroka kardioida");
            case Pattern::Cardioid: return PL ("kardioida");
            case Pattern::Super:    return PL ("superkardioida");
            case Pattern::Hyper:    return PL ("hiperkardioida");
            case Pattern::Fig8:     return PL ("ósemka");
        }
        return {};
    }

    juce::String categoryName (int c)
    {
        static const char* n[] = { "Pojemnościowe", "Dynamiczne", "Wstęgowe", "Małomembranowe", "Perkusyjne" };
        return juce::isPositiveAndBelow (c, (int) kNumCategories) ? PL (n[c]) : PL ("Wszystkie");
    }

    juce::String categoryNameUpper (int c)
    {
        static const char* n[] = { "POJEMNOŚCIOWE", "DYNAMICZNE", "WSTĘGOWE", "MAŁOMEMBRANOWE", "PERKUSYJNE" };
        return juce::isPositiveAndBelow (c, (int) kNumCategories) ? PL (n[c]) : PL ("WSZYSTKIE");
    }

    juce::String filterLabel (int mic, int pos)
    {
        if (pos <= 0 || ! juce::isPositiveAndBelow (mic, numMics())) return "Off";
        return micModels()[(size_t) mic].filters[juce::jlimit (0, 2, pos - 1)].label;
    }

    float impedanceSensitivity (const MicModel& m)
    {
        switch (m.capsule)
        {
            case Capsule::Ribbon:  return 1.0f;
            case Capsule::Dynamic: return 0.6f;
            case Capsule::Speaker: return 0.5f;
            case Capsule::LDC:
            case Capsule::SDC:     return 0.12f;
        }
        return 0.2f;
    }

    // ---- źródła: korekta = odwrotność typowej charakterystyki danej klasy mikrofonów --------------
    const std::vector<SourceMic>& sourceMics()
    {
        static const std::vector<SourceMic> s = {
            { "Neutralny (liniowy)", "Bez korekty - zakłada, że nagranie ma płaską charakterystykę (np. mikrofon pomiarowy lub DI).", {}, 100 },
            { "Pojemnościowy wielkomembranowy", "Typowy współczesny pojemnościowy z podbiciem ok. 10 kHz.", { PK (10000, 1.2f, -3.0f), PK (200, 0.8f, -0.5f) }, 101 },
            { "Dynamiczny wokalowy (typ 58)", "Dynamiczny wokalowy z prezencją ok. 5 kHz i opadającą górą.", { LS (150, 0.7f, 2.0f), PK (5000, 1.0f, -4.5f), PK (9000, 2.0f, -2.0f), HS (11000, 0.7f, 4.0f) }, 102 },
            { "Dynamiczny instrumentalny (typ 57)", "Dynamiczny instrumentalny z mocną prezencją 5-6 kHz.", { LS (200, 0.7f, 2.5f), PK (400, 1.5f, 1.5f), PK (5500, 1.2f, -5.0f), HS (11000, 0.7f, 4.5f) }, 103 },
            { "Dynamiczny lektorski (typ 7 / 20)", "Ciemniejszy dynamiczny broadcastowy.", { PK (200, 0.8f, -1.0f), HS (9000, 0.7f, 3.0f) }, 104 },
            { "Małomembranowy pojemnościowy", "Ołówkowy pojemnościowy z lekką górą.", { PK (9000, 1.3f, -1.5f) }, 105 },
            { "Wstęgowy", "Wstęgowy z naturalnie opadającą górą.", { LS (150, 0.6f, -1.5f), HS (7000, 0.6f, 4.0f) }, 106 },
            { "USB / podcastowy", "Mikrofon USB z ostrą prezencją i cienkim dołem.", { LS (150, 0.7f, 1.5f), PK (3000, 1.0f, -1.5f), PK (6000, 1.0f, -3.0f) }, 107 },
            { "Smartfon / laptop", "Wbudowany mikrofon: brak dołu, nosowy środek.", { LS (200, 0.6f, 5.0f), PK (3000, 1.0f, -2.0f), HS (9000, 0.7f, 2.0f) }, 108 },
            { "Krawatowy (lavalier)", "Mikrofon krawatowy: dudniący środek, cień klatki piersiowej w prezencji.", { PK (700, 1.0f, -3.0f), PK (4000, 1.0f, 3.0f), HS (10000, 0.7f, 2.0f) }, 109 },
        };
        return s;
    }

    // ---- preampy (własne nazwy, charaktery inspirowane klasykami) ---------------------------------------
    const std::vector<PreampModel>& preampModels()
    {
        static const std::vector<PreampModel> p = {
            { "M-73 Brit", "Brytyjska klasa A z transformatorami: gęsty, ciepły dolny środek, bogate harmoniczne przy mocniejszym wzmocnieniu.",
              Stage::ClassA, 0.25f, 1.0f, 0.55f, 0.55f, 0.35f, { LS (120, 0.7f, 0.8f), PK (3000, 0.8f, 0.4f) }, 0.0f,
              0xff5d7385, 0xff3c4c59, 0xffc0262d, 0xfff2b33d, 0xffeef2f5, "niebiesko-szary" },
            { "M-73 Red", "Budżetowy brat brytyjskiej klasy A: bardziej zadziorny, z przełącznikiem AIR.",
              Stage::ClassA, 0.30f, 1.3f, 0.60f, 0.50f, 0.30f, { LS (100, 0.7f, 0.6f), PK (2000, 0.8f, 0.6f) }, 0.0f,
              0xffc3242b, 0xff8d1419, 0xff1c1c1e, 0xffffffff, 0xfffff1e6, "czerwony" },
            { "M-312 US", "Amerykański dyskretny wzmacniacz operacyjny: punch, transjenty do przodu, lekko twardszy przester.",
              Stage::OpAmp, 0.08f, 1.6f, 0.50f, 0.35f, 0.35f, { PK (200, 0.8f, 0.6f), PK (2500, 0.8f, 0.8f), HS (12000, 0.7f, -0.3f) }, 0.0f,
              0xff17181c, 0xff08090b, 0xff2f7fd4, 0xff58b4ff, 0xffd8dde5, "czarny / niebieski" },
            { "M-28 Blue", "Dyskretny op-amp z mocniejszym transformatorem: gruby i punchowy.",
              Stage::OpAmp, 0.12f, 1.4f, 0.55f, 0.60f, 0.45f, { PK (100, 0.8f, 1.0f), PK (3000, 0.9f, 0.5f) }, 0.0f,
              0xff1b1d22, 0xff0c0d10, 0xff3db3e8, 0xff3db3e8, 0xffbde9ff, "czarny / błękitny" },
            { "M-737 Tube", "Czysta lampa z dużym zapasem: powietrzna góra, gładki, szlachetny charakter.",
              Stage::Tube, 0.15f, 0.8f, 0.35f, 0.20f, 0.20f, { LS (60, 0.7f, 0.5f), HS (12000, 0.7f, 1.0f) }, 0.0f,
              0xffc9ccd1, 0xff8e9298, 0xff1e3a6e, 0xff2f6fd0, 0xff1d2027, "srebrny" },
            { "M-Power Tube", "Lampa 12AX7: ciepła, środek do przodu, dużo drugiej harmonicznej.",
              Stage::Tube, 0.35f, 0.9f, 0.60f, 0.30f, 0.30f, { PK (1000, 0.8f, 0.6f), HS (10000, 0.7f, -0.8f) }, 0.0f,
              0xff1f1f22, 0xff0e0e10, 0xffd8312f, 0xffff4a3d, 0xfff3d6d2, "czarno-czerwony" },
            { "M-GE Germanium", "Germanowe tranzystory: miękki, ziarnisty przester; CHARAKTER = 'feedback' (gruby / czysty).",
              Stage::Germanium, 0.22f, 0.9f, 0.70f, 0.50f, 0.40f, { PK (800, 0.8f, 1.0f), PK (3000, 0.9f, 0.5f), HS (12000, 0.7f, -0.8f) }, 0.0f,
              0xff1d2b4c, 0xff111a30, 0xfff1c40f, 0xfff1c40f, 0xfff7e7b0, "granatowy / żółty" },
            { "M-69 Desk", "Brytyjski stół z lat 60.: zadziorny, agresywny środek i charakterystyczny dół.",
              Stage::Helios, 0.20f, 1.4f, 0.60f, 0.60f, 0.45f, { PK (120, 0.7f, 1.0f), PK (2500, 0.9f, 1.0f) }, 0.0f,
              0xff2b2c30, 0xff151518, 0xff101012, 0xffd9d9d9, 0xffe6e6e6, "grafitowy" },
            { "M-60 Valve", "Lampowy stół z lat 60.: ciemniejsza góra, gęstość i lekka kompresja.",
              Stage::Valve60s, 0.30f, 0.8f, 0.55f, 0.50f, 0.50f, { LS (150, 0.7f, 0.8f), HS (9000, 0.7f, -1.5f) }, 16000.0f,
              0xff2e3f3a, 0xff1b2723, 0xffb3242a, 0xffe8c26a, 0xffe9efe9, "butelkowa zieleń" },
            { "M-HV Clean", "Ultra-przezroczysty: prawie zero koloru, rozciągnięta góra - do nagrań klasycznych i akustycznych.",
              Stage::Clean, 0.02f, 0.7f, 0.25f, 0.0f, 0.0f, { HS (16000, 0.7f, 0.2f) }, 0.0f,
              0xff111214, 0xff050506, 0xff9aa1ab, 0xff38e27b, 0xffc9ced6, "czarny" },
            { "M-Sculpt", "Nowoczesna klasa A z kształtowaniem: CHARAKTER < 50 = Shape 1 (masa, łagodna góra), > 50 = Shape 2 (wokal, jasność, miękkie obcinanie).",
              Stage::Sculpt, 0.10f, 1.0f, 0.45f, 0.15f, 0.15f, {}, 0.0f,
              0xff3b4352, 0xff222833, 0xff2f3a4d, 0xff4fb3ff, 0xffdce6f2, "stalowo-niebieski" },
            { "M-B1 Green", "Dyskretna klasa A z dużymi transformatorami: tłusty dół i 'taśmowy' nadruk.",
              Stage::ClassA, 0.20f, 1.1f, 0.55f, 0.70f, 0.55f, { LS (80, 0.7f, 1.0f), PK (5000, 0.9f, 0.3f) }, 0.0f,
              0xff3f6e3a, 0xff274624, 0xff17191a, 0xffe7f0d0, 0xffeaf4e2, "zielony" },
            { "M-88 Modern", "Współczesna brytyjska klasa A: czystsza, rozciągnięta, z wagą w dole.",
              Stage::ClassA, 0.15f, 0.9f, 0.40f, 0.30f, 0.25f, { LS (60, 0.7f, 0.5f), HS (15000, 0.7f, 0.4f) }, 0.0f,
              0xff1f3252, 0xff121e33, 0xffe0458a, 0xffff6fae, 0xffe3ebf7, "granatowy / różowy" },
        };
        return p;
    }

    int numPreamps() { return (int) preampModels().size(); }
}
