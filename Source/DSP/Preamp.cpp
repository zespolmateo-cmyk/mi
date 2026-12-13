#include "Preamp.h"
#include "Common/Params.h"

namespace mmm
{
    double preampDriveDb (float gainPercent, bool pad)
    {
        // skala 20..70 dB; 45 % (~42 dB) = nominalne wysterowanie
        return (gainPercent - 45.0) * 0.5 - (pad ? 20.0 : 0.0);
    }

    juce::String preampGainLabel (float gainPercent)
    {
        return juce::String (juce::roundToInt (20.0f + gainPercent * 0.5f)) + " dB";
    }

    namespace
    {
        inline float softHard (float u) noexcept   // twarde kolano, ale ciągłe
        {
            const float u2 = u * u;
            return u / std::sqrt (std::sqrt (1.0f + u2 * u2));
        }

        inline float tubeCurve (float u) noexcept
        {
            return u >= 0.0f ? fastTanh (u) : fastTanh (1.4f * u) * (1.0f / 1.4f);
        }

        void copyCoeffs (Biquad& d, const Biquad& s)
        {
            d.b0 = s.b0; d.b1 = s.b1; d.b2 = s.b2; d.a1 = s.a1; d.a2 = s.a2;
            if (! d.active) { d.reset(); d.active = true; }
            if (! s.active) d.active = false;
        }
    }

    Bands Preamp::toneBands (const PreampSettings& st)
    {
        const auto& m = preampModels()[(size_t) juce::jlimit (0, numPreamps() - 1, st.model)];
        Bands b;
        const float colorScale = st.color / 50.0f;     // 0..2
        if (m.stage == Stage::Sculpt)
        {
            const float s1 = juce::jmax (0.0f, (50.0f - st.color) / 50.0f), s2 = juce::jmax (0.0f, (st.color - 50.0f) / 50.0f);
            b.push_back ({ BT::LS, 100.0f, 0.7f, 2.0f * s1 });
            b.push_back ({ BT::HS, 4000.0f, 0.6f, -4.0f * s1 + 3.0f * s2 });
            b.push_back ({ BT::PK, 3000.0f, 1.0f, 1.5f * s2 });
        }
        else
            for (const auto& t : m.tone) b.push_back ({ t.type, t.f, t.q, t.g * colorScale });

        // impedancja wejścia (dynamiczne i wstęgowe reagują najmocniej)
        const float sens = st.impSens;
        if (st.imp == 1) { b.push_back ({ BT::HS, 6000.0f, 0.6f, -1.5f * sens }); b.push_back ({ BT::LS, 150.0f, 0.7f, 0.6f * sens }); }
        else             { b.push_back ({ BT::HS, 8000.0f, 0.6f, 0.8f * sens });  b.push_back ({ BT::LS, 150.0f, 0.7f, -0.3f * sens }); }

        if (st.air == 1) b.push_back ({ BT::HS, 8000.0f, 0.6f, 2.5f });
        if (st.air == 2) b.push_back ({ BT::HS, 12000.0f, 0.6f, 4.0f });
        return b;
    }

    Bands Preamp::displayBands (const PreampSettings& st)
    {
        auto b = toneBands (st);
        const auto& m = preampModels()[(size_t) juce::jlimit (0, numPreamps() - 1, st.model)];
        if (const double hz = hpfHz (st.hpf); hz > 0.0) { b.push_back ({ BT::HP, (float) hz, 0.707f, 0.0f }); b.push_back ({ BT::HP, (float) hz, 0.0f, 0.0f }); }
        if (m.hfRoll > 0.0f) b.push_back ({ BT::LP, m.hfRoll, 0.6f, 0.0f });
        return b;
    }

    void Preamp::prepare (double rate)
    {
        fs = rate;
        smoothCoef = (float) (1.0 - std::exp (-1.0 / (0.02 * fs)));
        lfCoefIn  = (float) (1.0 - std::exp (-2.0 * 3.141592653589793 * 90.0 / fs));
        lfCoefOut = (float) (1.0 - std::exp (-2.0 * 3.141592653589793 * 60.0 / fs));
        envCoef   = (float) (1.0 - std::exp (-1.0 / (0.03 * fs)));
        compAtt   = (float) (1.0 - std::exp (-1.0 / (0.003 * fs)));
        compRel   = (float) (1.0 - std::exp (-1.0 / (0.15 * fs)));
        detAtt    = (float) (1.0 - std::exp (-1.0 / (0.001 * fs)));
        detRel    = (float) (1.0 - std::exp (-1.0 / (0.06 * fs)));
        for (int c = 0; c < 2; ++c) setBand (dc[c], { BT::HP, 5.0f, 0.0f, 0.0f }, fs);
        filtersValid = false;
        set (cur);
        drive = driveTarget; makeup = makeupTarget; trim = trimTarget; pol = polTarget;
        reset();
    }

    void Preamp::reset()
    {
        for (int c = 0; c < 2; ++c)
        {
            hpfA[c].reset(); hpfB[c].reset(); lpRoll[c].reset(); dc[c].reset();
            for (auto& b : tone[c]) b.reset();
            lfIn[c] = lfOut[c] = env[c] = 0.0f;
        }
        compEnv = 0.0f; compGain = 1.0f;
        grDb.store (0.0f);
    }

    void Preamp::set (const PreampSettings& s)
    {
        const bool filtersChanged = ! filtersValid || ! s.sameFilters (cur);
        cur = s;
        pm = &preampModels()[(size_t) juce::jlimit (0, numPreamps() - 1, s.model)];
        float headroom = pm->headroom;
        if (pm->stage == Stage::Germanium) headroom *= 0.6f + 0.8f * s.color / 100.0f;   // feedback: gruby <-> czysty
        if (pm->stage == Stage::Sculpt)    headroom *= 1.0f + 0.6f * std::abs (s.color - 50.0f) / 50.0f;
        driveTarget = (float) juce::Decibels::decibelsToGain (preampDriveDb (s.gain, s.pad)) * headroom;
        // kompensacja poziomu: małe sygnały 1:1, przy mocnym wysterowaniu częściowo oddajemy to, co zabrało nasycenie
        constexpr float ref = 0.2f;
        makeupTarget = ref / fastTanh (ref * driveTarget);
        trimTarget = (float) juce::Decibels::decibelsToGain ((double) s.trimDb);
        polTarget = s.phase ? -1.0f : 1.0f;
        if (filtersChanged) updateFilters();
    }

    void Preamp::updateFilters()
    {
        filtersValid = true;
        const double hz = hpfHz (cur.hpf);
        for (int c = 0; c < 2; ++c)
        {
            if (hz > 0.0) { hpfA[c].setHighPass (fs, hz, 0.707); setBand (hpfB[c], { BT::HP, (float) hz, 0.0f, 0.0f }, fs); }
            else { hpfA[c].setIdentity(); hpfB[c].setIdentity(); }
            if (pm->hfRoll > 0.0f) lpRoll[c].setLowPass (fs, pm->hfRoll, 0.6);
            else lpRoll[c].setIdentity();
        }

        const Bands b = toneBands (cur);

        const int n = std::min ((int) b.size(), kMaxTone);
        for (int i = 0; i < kMaxTone; ++i)
        {
            if (i < n) setBand (tone[0][i], b[(size_t) i], fs);
            else tone[0][i].setIdentity();
            copyCoeffs (tone[1][i], tone[0][i]);
        }
        numTone = n;
    }

    float Preamp::shape (float u, int c) noexcept
    {
        const float colorScale = cur.color / 50.0f;
        // transformator wejściowy: nasycenie basu
        lfIn[c] += lfCoefIn * (u - lfIn[c]);
        const float inX = pm->inXfmr * (0.5f + 0.5f * colorScale);
        if (inX > 0.0f)
        {
            const float lf = lfIn[c];
            u += inX * (fastTanh (lf * 1.5f) * (1.0f / 1.5f) - lf);
        }

        float y = u;
        const float b = pm->asym * 0.35f;
        switch (pm->stage)
        {
            case Stage::ClassA:
            case Stage::OpAmp:
            case Stage::Helios:
            {
                const float tb = fastTanh (b);
                const float soft = (fastTanh (u + b) - tb) / (1.0f - tb * tb);
                const float lam = juce::jlimit (0.0f, 1.0f, (pm->hardness - 0.8f)) * (pm->stage == Stage::ClassA ? 0.5f : 0.8f);
                y = soft * (1.0f - lam) + softHard (u) * lam;
                break;
            }
            case Stage::Tube:
            {
                const float tb = tubeCurve (b);
                y = (tubeCurve (u + b) - tb) / (1.0f - tb * tb);
                break;
            }
            case Stage::Germanium:
            {
                env[c] += envCoef * (std::abs (u) - env[c]);
                const float bs = b + 0.35f * juce::jmin (env[c], 2.0f);
                const float tb = fastTanh (bs);
                y = (fastTanh (u + bs) - tb) / (1.0f - tb * tb);
                break;
            }
            case Stage::Valve60s:
            {
                env[c] += envCoef * 0.3f * (std::abs (u) - env[c]);
                const float g = 1.0f / (1.0f + 0.35f * env[c]);
                const float tb = tubeCurve (b);
                y = (tubeCurve (u * g + b) - tb) / (1.0f - tb * tb);
                break;
            }
            case Stage::Clean:
                y = softHard (u);
                break;
            case Stage::Sculpt:
            {
                const float s1 = juce::jmax (0.0f, (50.0f - cur.color) / 50.0f), s2 = juce::jmax (0.0f, (cur.color - 50.0f) / 50.0f);
                const float clean = softHard (u * 0.8f) * 1.25f;
                const float thick = fastTanh (u);
                const float tb = tubeCurve (0.15f);
                const float vocal = (tubeCurve (u + 0.15f) - tb) / (1.0f - tb * tb);
                y = clean * (1.0f - s1 - s2) + thick * s1 + vocal * s2;
                break;
            }
        }

        // transformator wyjściowy
        lfOut[c] += lfCoefOut * (y - lfOut[c]);
        const float outX = pm->outXfmr * (0.5f + 0.5f * colorScale) * 0.6f;
        if (outX > 0.0f)
        {
            const float lf = lfOut[c];
            y += outX * (fastTanh (lf * 1.3f) * (1.0f / 1.3f) - lf);
        }
        return y;
    }

    void Preamp::process (float* const* ch, int numChannels, int n) noexcept
    {
        numChannels = std::min (numChannels, 2);
        const float amt = cur.comp / 100.0f;
        const float thr = -8.0f - 22.0f * amt, ratio = 1.5f + 3.0f * amt, knee = 6.0f;
        const float compMakeup = (float) juce::Decibels::decibelsToGain (amt * 5.0);
        float maxGr = 0.0f;

        for (int i = 0; i < n; ++i)
        {
            drive  += smoothCoef * (driveTarget - drive);
            makeup += smoothCoef * (makeupTarget - makeup);
            trim   += smoothCoef * (trimTarget - trim);
            pol    += smoothCoef * (polTarget - pol);

            float out[2] {};
            float det = 0.0f;
            for (int c = 0; c < numChannels; ++c)
            {
                float x = ch[c][i];
                x = hpfB[c].run (hpfA[c].run (x));
                float y = shape (x * drive, c) * makeup;
                for (int t = 0; t < numTone; ++t) y = tone[c][t].process (y);
                y = lpRoll[c].run (y);
                y = dc[c].process (y);
                out[c] = y;
                det = std::max (det, y * y);
            }

            if (amt > 0.0f)
            {
                compEnv += (det > compEnv ? detAtt : detRel) * (det - compEnv);
                const float lvl = 10.0f * std::log10 (compEnv + 1.0e-12f);
                const float over = lvl - thr;
                float gr = 0.0f;
                if (over > knee * 0.5f) gr = over * (1.0f - 1.0f / ratio);
                else if (over > -knee * 0.5f) { const float t = over + knee * 0.5f; gr = (1.0f - 1.0f / ratio) * t * t / (2.0f * knee); }
                const float target = (float) juce::Decibels::decibelsToGain (-gr);
                compGain += (target < compGain ? compAtt : compRel) * (target - compGain);
                maxGr = std::max (maxGr, -20.0f * std::log10 (std::max (1.0e-6f, compGain)));
            }
            else compGain = 1.0f;

            const float g = compGain * (amt > 0.0f ? compMakeup : 1.0f) * trim * pol;
            for (int c = 0; c < numChannels; ++c) ch[c][i] = out[c] * g;
        }
        grDb.store (maxGr, std::memory_order_relaxed);
    }
}
