#include "MicChain.h"

namespace mmm
{
    namespace
    {
        constexpr float kPi = 3.14159265358979f;

        std::complex<double> biquadResponse (const Biquad& bq, double f, double fs)
        {
            const double w = 2.0 * 3.141592653589793 * f / fs;
            const std::complex<double> z1 = std::polar (1.0, -w), z2 = z1 * z1;
            return (bq.b0 + bq.b1 * z1 + bq.b2 * z2) / (1.0 + bq.a1 * z1 + bq.a2 * z2);
        }

        float dB (float lin) { return 20.0f * std::log10 (std::max (1.0e-6f, lin)); }
    }

    // ------------------------------------------------------------------------------------------------
    // Bliskość: efekt zbliżeniowy mikrofonów gradientowych (półka basowa + lekkie podbicie dolnego środka).
    // Oś: charakterystyka kierunkowa zależna od częstotliwości - w basie szersza (zwłaszcza LDC),
    // w górze węższa; poziom ze znakiem (tylny listek ósemki / hiperkardioidy ma odwróconą fazę).
    // ------------------------------------------------------------------------------------------------
    DynamicBands computeDynamic (const MicModel& m, float prox, float axisDeg)
    {
        // stały układ 6 pasm (0 dB = neutralne), aby stany filtrów nigdy nie przeskakiwały
        DynamicBands r;
        r.bands.reserve (6);

        // ---- bliskość
        const float p = juce::jlimit (-100.0f, 100.0f, prox) / 100.0f;
        const float gp = p >= 0.0f ? p * m.proxMax : p * m.proxMax * 0.75f;
        const float f0 = m.proxFreq * (p >= 0.0f ? 1.0f : 0.85f);
        r.bands.push_back ({ BT::LS, f0, 0.6f, gp });
        r.bands.push_back ({ BT::PK, f0 * 2.2f, 0.8f, gp * 0.2f });

        // ---- oś
        float axis = juce::jlimit (0.0f, 180.0f, axisDeg);
        float bright = 0.0f;
        if (m.windscreen180 && axis > 170.0f)
        {
            // 170..180°: model bez osłony przeciwwietrznej (na osi, jaśniejszy)
            bright = (axis - 170.0f) / 10.0f;
            axis = 170.0f * (1.0f - bright);
        }
        const float th = axis * kPi / 180.0f, c = std::cos (th);
        const float a = patternA (m.pattern);
        const float aLF = a + (1.0f - a) * m.lfWiden;
        const float gM = a + (1.0f - a) * c;
        const float gLF = aLF + (1.0f - aLF) * c;
        const float floorG = 0.12f;
        const float mM = std::max (std::abs (gM), floorG), mLF = std::max (std::abs (gLF), floorG);
        const float narrow = (1.0f - c) * 0.5f;                 // 0..1
        const float relLF = juce::jlimit (-12.0f, 12.0f, dB (mLF / mM));
        const float exH  = -6.0f  * m.axisHF * narrow;          // ok. 5 kHz
        const float exVH = -12.0f * m.axisHF * narrow;          // ok. 12 kHz
        const float dip  = -1.5f * m.axisHF * std::sin (th);    // dyfrakcja obudowy kapsuły

        r.bands.push_back ({ BT::LS, 250.0f, 0.6f, relLF });
        r.bands.push_back ({ BT::HS, 3000.0f, 0.6f, exH + 2.5f * bright });
        r.bands.push_back ({ BT::HS, 9000.0f, 0.7f, (exVH - exH) + 1.5f * bright });
        r.bands.push_back ({ BT::PK, 3500.0f, 2.0f, dip });

        // poziom: ok. połowa (w dB) tłumienia w środku pasma; kardioida z tyłu ok. -15 dB.
        // Charakterystyki z tylnym listkiem (super/hiper/ósemka) przechodzą płynnie przez zero
        // i odwracają fazę (bez trzasków przy automatyce).
        const float lvl = std::sqrt (std::abs (gM) + 0.03f);
        const float sgn = a >= 0.5f ? 1.0f : std::tanh (gM / 0.05f);
        r.gain = lvl * sgn / std::sqrt (1.03f);
        return r;
    }

    std::complex<double> micResponse (int model, int filter, float prox, float axisDeg, double f, double fs)
    {
        if (! juce::isPositiveAndBelow (model, numMics())) return 1.0;
        const auto& m = micModels()[(size_t) model];
        std::complex<double> h = 1.0;
        Biquad bq;
        for (const auto& b : m.bands) { setBand (bq, b, fs); h *= biquadResponse (bq, f, fs); }
        if (filter > 0)
            for (const auto& b : m.filters[juce::jlimit (0, 2, filter - 1)].bands) { setBand (bq, b, fs); h *= biquadResponse (bq, f, fs); }
        const auto d = computeDynamic (m, prox, axisDeg);
        for (const auto& b : d.bands) { setBand (bq, b, fs); h *= biquadResponse (bq, f, fs); }
        return h * (double) d.gain;
    }

    // ------------------------------------------------------------------------------------------------
    void MicChain::configure (int newModel, int newFilter)
    {
        model = juce::jlimit (0, numMics() - 1, newModel);
        filter = juce::jlimit (0, 3, newFilter);
        const auto& m = micModels()[(size_t) model];
        numStatic = 0;
        auto add = [this] (const Band& b)
        {
            if (numStatic >= kMaxStatic) return;
            setBand (st[0][numStatic], b, fs);
            auto& d = st[1][numStatic];
            d.b0 = st[0][numStatic].b0; d.b1 = st[0][numStatic].b1; d.b2 = st[0][numStatic].b2;
            d.a1 = st[0][numStatic].a1; d.a2 = st[0][numStatic].a2; d.active = true;
            ++numStatic;
        };
        for (const auto& b : m.bands) add (b);
        if (filter > 0) for (const auto& b : m.filters[filter - 1].bands) add (b);

        tube = m.tube; xfmr = m.xfmr;
        h2 = 0.08f * tube;
        h3 = 0.06f * xfmr;
        lfCoef = (float) (1.0 - std::exp (-2.0 * 3.141592653589793 * 120.0 / fs));
        setBand (dcBlock[0], { BT::HP, 8.0f, 0.0f, 0.0f }, fs);
        dcBlock[1].b0 = dcBlock[0].b0; dcBlock[1].b1 = dcBlock[0].b1; dcBlock[1].b2 = dcBlock[0].b2;
        dcBlock[1].a1 = dcBlock[0].a1; dcBlock[1].a2 = dcBlock[0].a2; dcBlock[1].active = true;
        numDyn = 0;
    }

    void MicChain::updateDynamic (float prox, float axisDeg)
    {
        const auto d = computeDynamic (micModels()[(size_t) model], prox, axisDeg);
        const int n = std::min ((int) d.bands.size(), kMaxDyn);
        for (int i = 0; i < n; ++i)
        {
            setBand (dyn[0][i], d.bands[(size_t) i], fs);
            auto& o = dyn[1][i];
            o.b0 = dyn[0][i].b0; o.b1 = dyn[0][i].b1; o.b2 = dyn[0][i].b2; o.a1 = dyn[0][i].a1; o.a2 = dyn[0][i].a2;
            o.active = true;
        }
        numDyn = n;
        dynGain = d.gain;
    }

    void MicChain::reset()
    {
        for (int c = 0; c < 2; ++c)
        {
            for (auto& b : st[c]) b.reset();
            for (auto& b : dyn[c]) b.reset();
            dcBlock[c].reset();
            lfState[c] = 0.0f;
        }
    }
}
