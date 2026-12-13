#include "MicAI.h"
#include "DSP/MicChain.h"

namespace mmm
{
    namespace
    {
        constexpr int kBands = 5;
        using Prof = std::array<float, kBands>;
        const float bandFreqs[kBands][3] = { { 50, 80, 120 }, { 200, 350, 600 }, { 1000, 1800, 3000 }, { 5000, 7000, 9000 }, { 11000, 14000, 17000 } };
        const float bandWeight[kBands] = { 0.8f, 1.0f, 1.2f, 1.0f, 0.6f };

        Prof normalise (Prof p)
        {
            float s = 0; for (float x : p) s += x;
            if (s > 0) for (auto& x : p) x /= s;
            return p;
        }

        const Prof& targetProfile (int t)
        {
            static const Prof p[] = {
                { 0.06f, 0.34f, 0.40f, 0.15f, 0.05f },   // wokal
                { 0.07f, 0.33f, 0.40f, 0.15f, 0.05f },   // rap
                { 0.08f, 0.38f, 0.38f, 0.12f, 0.04f },   // lektor
                { 0.10f, 0.35f, 0.33f, 0.15f, 0.07f },   // akustyk
                { 0.08f, 0.37f, 0.42f, 0.11f, 0.02f },   // gitara el.
                { 0.40f, 0.38f, 0.17f, 0.04f, 0.01f },   // bas
                { 0.55f, 0.20f, 0.12f, 0.10f, 0.03f },   // stopa
                { 0.08f, 0.40f, 0.32f, 0.15f, 0.05f },   // werbel
                { 0.25f, 0.40f, 0.22f, 0.10f, 0.03f },   // tomy
                { 0.05f, 0.22f, 0.33f, 0.25f, 0.15f },   // overheady
                { 0.12f, 0.38f, 0.32f, 0.13f, 0.05f },   // fortepian
                { 0.08f, 0.36f, 0.36f, 0.15f, 0.05f },   // smyczki / dęte
            };
            return p[juce::jlimit (0, 11, t)];
        }

        const Prof& characterMod (int c)
        {
            static const Prof m[] = {
                { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f },
                { 1.5f, 1.3f, 0.9f, 0.65f, 0.55f },
                { 0.75f, 0.8f, 1.0f, 1.6f, 2.2f },
                { 0.8f, 1.25f, 1.25f, 0.65f, 0.35f },
                { 1.7f, 1.2f, 0.9f, 0.9f, 0.8f },
                { 0.8f, 0.85f, 1.5f, 1.35f, 0.8f },
            };
            return m[juce::jlimit (0, 5, c)];
        }

        juce::StringArray candidates (int t)
        {
            switch (t)
            {
                case 0:  return { "M-47K", "M-67 NOS", "M-87 Vintage", "M-103", "M-12", "M-251", "M-800", "M-414 US", "M-4050", "M-7", "M-58", "M-77DX", "M-47 FET", "M-88" };
                case 1:  return { "M-7", "M-800", "M-103", "M-47 FET", "M-58", "M-87 Vintage", "M-251", "M-47K" };
                case 2:  return { "M-7", "M-20", "M-77DX", "M-103", "M-87 Vintage", "M-414 US", "M-67 NOS" };
                case 3:  return { "M-84", "M-451", "M-K54", "M-56", "M-414 US", "M-47K", "M-67 NOS", "M-121", "M-800", "M-103", "M-86" };
                case 4:  return { "M-57", "M-121", "M-409U", "M-409N", "M-421B", "M-421S", "M-160", "M-545", "M-604", "M-7", "M-4" };
                case 5:  return { "M-47 FET", "M-20", "M-421B", "M-88", "M-12A", "M-112", "M-7" };
                case 6:  return { "M-112", "M-6", "M-52", "M-12A", "M-47 FET", "M-20", "M-88" };
                case 7:  return { "M-57", "M-604", "M-441", "M-84", "M-86", "M-545", "M-4" };
                case 8:  return { "M-421B", "M-421S", "M-604", "M-4", "M-88", "M-409U" };
                case 9:  return { "M-414 US", "M-451", "M-4038", "M-84", "M-12", "M-160", "M-121" };
                case 10: return { "M-414 US", "M-67 NOS", "M-12", "M-251", "M-84", "M-47K", "M-4050" };
                default: return { "M-K54", "M-56", "M-103", "M-77DX", "M-121", "M-4038", "M-84", "M-414 US" };
            }
        }

        juce::StringArray characterFavourites (int c)
        {
            switch (c)
            {
                case 1:  return { "M-47K", "M-67 NOS", "M-77DX", "M-7", "M-121", "M-4038", "M-160", "M-47 FET", "M-12A" };
                case 2:  return { "M-800", "M-103", "M-451", "M-12", "M-251", "M-414 US", "M-604" };
                case 3:  return { "M-47K", "M-67 NOS", "M-77DX", "M-545", "M-12", "M-251", "M-409N", "M-12A", "M-421S", "M-4038", "M-K54", "M-56" };
                case 4:  return { "M-47 FET", "M-7", "M-88", "M-421B", "M-52", "M-6", "M-112" };
                case 5:  return { "M-57", "M-58", "M-409N", "M-604", "M-421S", "M-545" };
                default: return {};
            }
        }

        struct Cfg { int mic = 0, filter = 0; float prox = 0, axis = 0; std::array<std::complex<double>, kBands * 3> h {}; };

        Cfg evalCfg (int mic, int filter, float prox, float axis)
        {
            Cfg c; c.mic = mic; c.filter = filter; c.prox = prox; c.axis = axis;
            for (int b = 0; b < kBands; ++b)
                for (int k = 0; k < 3; ++k)
                    c.h[(size_t) (b * 3 + k)] = micResponse (mic, filter, prox, axis, bandFreqs[b][k]);
            return c;
        }

        Prof applyCfg (const Prof& in, const std::vector<std::pair<const Cfg*, float>>& mix)
        {
            Prof out {};
            for (int b = 0; b < kBands; ++b)
            {
                float g = 0;
                for (int k = 0; k < 3; ++k)
                {
                    std::complex<double> h = 0;
                    for (const auto& [c, lvl] : mix) h += c->h[(size_t) (b * 3 + k)] * (double) lvl;
                    g += (float) std::norm (h);
                }
                out[(size_t) b] = in[(size_t) b] * g / 3.0f;
            }
            return normalise (out);
        }

        float error (const Prof& out, const Prof& target)
        {
            float e = 0;
            for (int b = 0; b < kBands; ++b)
            {
                const float d = std::log ((out[(size_t) b] + 0.004f) / (target[(size_t) b] + 0.004f));
                e += bandWeight[b] * d * d;
            }
            return e;
        }

        juce::String pct (float x) { return juce::String (juce::roundToInt (x * 100.0f)) + " %"; }
    }

    juce::StringArray MicAI::targets()
    {
        return { PL ("Wokal"), PL ("Rap / hip-hop"), PL ("Lektor / podcast"), PL ("Gitara akustyczna"), PL ("Gitara elektryczna"), PL ("Bas"),
                 PL ("Stopa"), PL ("Werbel"), PL ("Tomy"), PL ("Overheady / room"), PL ("Fortepian"), PL ("Smyczki / dęte") };
    }

    juce::StringArray MicAI::characters()
    {
        return { PL ("Naturalny"), PL ("Ciepły"), PL ("Jasny / nowoczesny"), PL ("Vintage"), PL ("Mocny / gruby"), PL ("Agresywny") };
    }

    MicAI::Suggestion MicAI::suggest (const AnalysisResult& r, int target, int character, const Values& current, std::atomic<float>* progress)
    {
        Suggestion s;
        auto setP = [progress] (float p) { if (progress != nullptr) progress->store (p); };
        if (r.seconds < 0.5f || r.rmsDb < -70.0f)
        {
            s.explanation = PL ("Za mało sygnału do analizy - odtwórz nagranie (ok. 6 s) i spróbuj ponownie.");
            return s;
        }

        // ---- widmo wejścia
        Prof in { r.lowRatio, r.lowMidRatio, r.midRatio, std::max (0.0f, r.highRatio - r.airRatio), r.airRatio };
        in = normalise (in);
        Prof tgt = targetProfile (target);
        const auto& cm = characterMod (character);
        for (int b = 0; b < kBands; ++b) tgt[(size_t) b] *= cm[(size_t) b];
        tgt = normalise (tgt);

        const auto cands = candidates (target);
        const auto favs = characterFavourites (character);

        // ---- przeszukiwanie: model x bliskość x filtr x oś
        std::vector<Cfg> cfgs;
        cfgs.reserve ((size_t) cands.size() * 5 * 4 * 3);
        for (int ci = 0; ci < cands.size(); ++ci)
        {
            const int mic = micIndex (cands[ci]);
            if (mic < 0) continue;
            for (float prox : { -30.0f, -15.0f, 0.0f, 15.0f, 30.0f })
                for (int filt = 0; filt <= 3; ++filt)
                    for (float axis : { 0.0f, 15.0f, 30.0f })
                        cfgs.push_back (evalCfg (mic, filt, prox, axis));
            setP (0.1f + 0.5f * (float) (ci + 1) / (float) cands.size());
        }

        auto prior = [&] (const Cfg& c)
        {
            const juce::String nm = micModels()[(size_t) c.mic].name;
            float p = 0;
            if (favs.contains (nm)) p -= 0.2f;
            const int rank = cands.indexOf (nm);
            if (rank >= 0 && rank < 3) p -= 0.06f;
            p += 0.02f * (float) (c.filter > 0) + 0.02f * std::abs (c.prox) / 15.0f + 0.03f * c.axis / 15.0f;
            return p;
        };

        const Cfg* best = nullptr; float bestE = 1e9f;
        for (const auto& c : cfgs)
        {
            const float e = error (applyCfg (in, { { &c, 1.0f } }), tgt) + prior (c);
            if (e < bestE) { bestE = e; best = &c; }
        }
        if (best == nullptr) return s;
        // ---- opcjonalnie drugi mikrofon (mieszanie charakterystyk)
        const Cfg* second = nullptr; float secondLvl = 0.0f, blendE = bestE;
        const bool tryBlend = character == 1 || character == 3 || character == 4 || target == 3 || target == 4 || target == 6;
        if (tryBlend)
        {
            for (const auto& c : cfgs)
            {
                if (c.mic == best->mic || c.axis > 0.0f) continue;
                for (float lvlDb : { -3.0f, -6.0f, -9.0f })
                {
                    const float lvl = std::pow (10.0f, lvlDb / 20.0f);
                    const float e = error (applyCfg (in, { { best, 1.0f }, { &c, lvl } }), tgt) + prior (*best) + prior (c) * 0.5f + 0.03f;
                    if (e < blendE * 0.92f) { blendE = e; second = &c; secondLvl = lvlDb; }
                }
            }
        }
        setP (0.8f);

        // ---- składamy ustawienia
        auto v = defaultValues();
        for (int k : { (int) pSource, (int) pSourceAmt, (int) pInTrim, (int) pOutput, (int) pHQ, (int) pBypass }) v[(size_t) k] = current[(size_t) k];
        auto setSlot = [&v] (int slot, const Cfg& c, float lvl, float pan)
        {
            v[(size_t) sp (slot, sModel)] = (float) c.mic; v[(size_t) sp (slot, sFilter)] = (float) c.filter;
            v[(size_t) sp (slot, sProx)] = c.prox; v[(size_t) sp (slot, sAxis)] = c.axis;
            v[(size_t) sp (slot, sLevel)] = lvl; v[(size_t) sp (slot, sPan)] = pan; v[(size_t) sp (slot, sOn)] = 1.0f;
        };
        const bool stereoSpread = second != nullptr && (target == 3 || target == 9 || target == 10 || target == 11);
        setSlot (0, *best, 0.0f, stereoSpread ? -35.0f : 0.0f);
        v[pMicCount] = 0.0f;
        if (second != nullptr) { setSlot (1, *second, secondLvl, stereoSpread ? 35.0f : 0.0f); v[pMicCount] = 1.0f; }

        // preamp wg charakteru
        static const char* pre[] = { "M-HV Clean", "M-73 Brit", "M-737 Tube", "M-60 Valve", "M-28 Blue", "M-GE Germanium" };
        static const float preGain[] = { 42, 52, 46, 60, 58, 72 };
        int preIdx = 0;
        for (int i = 0; i < numPreamps(); ++i) if (juce::String (preampModels()[(size_t) i].name) == pre[juce::jlimit (0, 5, character)]) preIdx = i;
        float gain = preGain[juce::jlimit (0, 5, character)];
        if (r.peakDb > -3.0f) gain -= 5.0f;
        if (r.loudRmsDb < -30.0f) gain += 5.0f;
        v[pPreOn] = 1.0f; v[pPreModel] = (float) preIdx; v[pPreGain] = juce::jlimit (20.0f, 90.0f, gain);
        v[pPreColor] = character == 2 ? 65.0f : 50.0f;
        const bool voice = target <= 2;
        float comp = 0.0f;
        if (voice) comp = r.crestDb > 16.0f ? 40.0f : (r.crestDb > 12.0f ? 28.0f : 18.0f);
        else if (target == 6 || target == 7 || target == 8) comp = 12.0f;
        else comp = r.crestDb > 18.0f ? 15.0f : 0.0f;
        v[pPreComp] = comp;
        if (target == 5 || target == 6) v[pPreHpf] = 0.0f;
        else if (voice && r.lowRatio > 0.12f) v[pPreHpf] = 2.0f;
        else if (! voice && target != 8) v[pPreHpf] = 1.0f;

        // pasmo AIR, jeśli po mikrofonie brakuje powietrza
        std::vector<std::pair<const Cfg*, float>> mix { { best, 1.0f } };
        if (second != nullptr) mix.push_back ({ second, std::pow (10.0f, secondLvl / 20.0f) });
        const auto out = applyCfg (in, mix);
        float airDb = 0.0f;
        if (out[4] < tgt[4] * 0.7f && target != 5 && target != 6)
        {
            airDb = juce::jlimit (0.0f, 8.0f, 10.0f * std::log10 (tgt[4] / std::max (0.001f, out[4])) * 1.5f);
            if (airDb > 1.0f) { v[pEqOn] = 1.0f; v[pEqAirFreq] = 4.0f; v[pEqAirGain] = std::round (airDb); }
        }
        v[pAutoGain] = 1.0f;
        if (stereoSpread) v[pWidth] = 110.0f;
        setP (0.95f);

        // ---- opis
        const auto& m1 = micModels()[(size_t) best->mic];
        juce::String e;
        e << PL ("Analiza nagrania: dół ") << pct (in[0]) << PL (", dolny środek ") << pct (in[1]) << PL (", środek ") << pct (in[2])
          << PL (", góra ") << pct (in[3]) << PL (", powietrze ") << pct (in[4]) << PL (", dynamika (crest) ")
          << juce::String (r.crestDb, 1) << " dB.\n";
        e << PL ("Cel: ") << targets()[target] << " / " << characters()[character] << ".\n\n";
        e << PL ("Mikrofon: ") << m1.name << " - " << PL (m1.type);
        if (best->filter > 0) e << PL (", filtr ") << filterLabel (best->mic, best->filter);
        if (std::abs (best->prox) > 0.5f) e << PL (", bliskość ") << (best->prox > 0 ? "+" : "") << juce::String ((int) best->prox);
        if (best->axis > 0.5f) e << PL (", oś ") << juce::String ((int) best->axis) << PL ("°");
        e << ".\n";
        if (second != nullptr)
        {
            const auto& m2 = micModels()[(size_t) second->mic];
            e << PL ("Drugi mikrofon do zmieszania: ") << m2.name << " (" << juce::String (secondLvl, 0) << " dB)";
            if (second->filter > 0) e << PL (", filtr ") << filterLabel (second->mic, second->filter);
            e << ".\n";
        }
        e << PL ("Preamp: ") << preampModels()[(size_t) preIdx].name << ", gain " << juce::String (juce::roundToInt (20.0f + v[pPreGain] * 0.5f)) << " dB";
        if (comp > 0.0f) e << PL (", kompresja ") << juce::String ((int) comp) << " %";
        e << ".\n";
        if (v[pEqOn] > 0.5f) e << PL ("EQ AIR: +") << juce::String ((int) v[pEqAirGain]) << PL (" dB na 20 kHz (brakowało powietrza).\n");
        e << PL ("Dopasowanie do celu: ") << juce::String (juce::jlimit (0, 100, juce::roundToInt (100.0f - (second != nullptr ? blendE : bestE) * 40.0f))) << " %.";

        s.values = v;
        s.name = "AI: " + targets()[target] + " - " + characters()[character];
        s.explanation = e;
        s.ok = true;
        setP (1.0f);
        return s;
    }
}
