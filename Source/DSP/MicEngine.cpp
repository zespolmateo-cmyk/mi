#include "MicEngine.h"

namespace mmm
{
    namespace
    {
        constexpr int kSub = 32;
        inline float dbToGain (float db) { return std::pow (10.0f, db * 0.05f); }
    }

    void MicEngine::prepare (double sampleRate, int maxBlk, int numIn, int numOut)
    {
        juce::ignoreUnused (numIn, numOut);
        fs = sampleRate;
        maxBlock = std::max (32, maxBlk);
        xfadeStep = (float) (1.0 / (0.04 * fs));
        paramCoef = (float) (1.0 - std::exp (-(double) kSub / (0.03 * fs)));

        for (auto& s : slots)
        {
            for (auto& c : s.chain) { c.prepare (fs); c.configure (0, 0); c.updateDynamic (0, 0); c.reset(); }
            s.running = false; s.gain = 0.0f; s.xfade = 1.0f; s.env = 0.0f;
            for (auto& d : s.dl) d.reset();
        }

        os2.initProcessing ((size_t) maxBlock);
        os4.initProcessing ((size_t) maxBlock);
        os2.reset(); os4.reset();
        latencyInt[0] = juce::roundToInt (os2.getLatencyInSamples());
        latencyInt[1] = juce::roundToInt (os4.getLatencyInSamples());

        preamp.prepare (fs * (hqCur ? 4.0 : 2.0));
        eq.prepare (fs);

        for (int c = 0; c < 2; ++c)
        {
            wet[c].assign ((size_t) maxBlock, 0.0f);
            dry[c].assign ((size_t) maxBlock, 0.0f);
            tmp[c].assign ((size_t) maxBlock, 0.0f);
            bypassDelay[c].reset();
            for (auto& b : srcEq[c]) b.reset();
            rumbleA[c].reset(); rumbleB[c].reset();
        }
        monoIn.assign ((size_t) maxBlock, 0.0f);
        osCopy.setSize (2, maxBlock * 4, false, true, false);
        curSource = -1; curAmt = -1.0f; curRumble = -1;
        agIn = agOut = 0.0f; agGain = 1.0f;
        agCoef = (float) (1.0 / (1.5 * fs));
        switchGain = 1.0f; switchState = 0;
        for (auto& a : inPeak) a.store (0.0f);
        for (auto& a : outPeak) a.store (0.0f);
        for (auto& a : slotLevel) a.store (0.0f);
        first = true;
    }

    void MicEngine::setupSource (int source, float amount)
    {
        curSource = source; curAmt = amount;
        const auto& sm = sourceMics()[(size_t) juce::jlimit (0, (int) sourceMics().size() - 1, source)];
        numSrc = std::min (4, (int) sm.correction.size());
        for (int i = 0; i < numSrc; ++i)
        {
            setBand (srcEq[0][i], sm.correction[(size_t) i], fs, amount);
            auto& d = srcEq[1][i]; const auto& o = srcEq[0][i];
            d.b0 = o.b0; d.b1 = o.b1; d.b2 = o.b2; d.a1 = o.a1; d.a2 = o.a2; d.active = true;
        }
    }

    void MicEngine::startSlot (Slot& s, int model, int filter, float prox, float axis)
    {
        s.active = 0;
        s.chain[0].configure (model, filter);
        s.chain[0].reset();
        s.prox = prox; s.axis = axis;
        s.chain[0].updateDynamic (prox, axis);
        s.chainGain[0] = s.chain[0].getGain();
        s.xfade = 1.0f;
        s.gain = 0.0f;
        for (auto& d : s.dl) d.reset();
        s.running = true;
    }

    void MicEngine::process (const float* const* in, int numIn, float* const* out, int numOut, int n, const Values& v) noexcept
    {
        for (int start = 0; start < n; start += maxBlock)
        {
            const int len = std::min (maxBlock, n - start);
            const float* inP[2] { nullptr, nullptr };
            float* outP[2] { nullptr, nullptr };
            for (int c = 0; c < std::min (numIn, 2); ++c) inP[c] = in[c] + start;
            for (int c = 0; c < std::min (numOut, 2); ++c) outP[c] = out[c] + start;
            processChunk (inP, std::min (numIn, 2), outP, std::min (numOut, 2), len, v);
        }
    }

    void MicEngine::processChunk (const float* const* in, int numIn, float* const* out, int numOut, int n, const Values& v) noexcept
    {
        const int outCh = numOut >= 2 ? 2 : 1;
        const int procCh = (numIn >= 2 && outCh == 2) ? 2 : 1;      // ile kanałów przechodzi przez mikrofony
        const bool monoToStereo = procCh == 1 && outCh == 2;

        // ---- źródło i filtr dudnienia
        const int source = (int) v[pSource];
        const float amt = v[pSourceAmt] / 100.0f;
        if (source != curSource || std::abs (amt - curAmt) > 0.001f) setupSource (source, amt);
        const int rumble = (int) v[pRumble];
        if (rumble != curRumble)
        {
            curRumble = rumble;
            const double hz = rumbleHz (rumble);
            for (int c = 0; c < 2; ++c)
            {
                if (hz > 0.0) { rumbleA[c].setHighPass (fs, hz, 0.707); setBand (rumbleB[c], { BT::HP, (float) hz, 0.0f, 0.0f }, fs); }
                else { rumbleA[c].setIdentity(); rumbleB[c].setIdentity(); }
            }
        }

        // ---- wejście
        const float inTarget = dbToGain (v[pInTrim]);
        if (first) inGain = inTarget;
        const float smooth = (float) (1.0 / (0.02 * fs));
        float pk[2] {}, inPow = 0.0f;
        for (int i = 0; i < n; ++i)
        {
            inGain += (inTarget - inGain) * smooth;
            float x[2] {};
            if (numIn == 0) {}
            else if (procCh == 2) { x[0] = in[0][i]; x[1] = in[1][i]; }
            else x[0] = numIn >= 2 ? 0.5f * (in[0][i] + in[1][i]) : in[0][i];
            float mono = 0.0f;
            for (int c = 0; c < procCh; ++c)
            {
                float s = x[c] * inGain;
                pk[c] = std::max (pk[c], std::abs (s));
                inPow += s * s;
                s = rumbleB[c].run (rumbleA[c].run (s));
                dry[c][(size_t) i] = s;
                for (int b = 0; b < numSrc; ++b) s = srcEq[c][b].process (s);
                tmp[c][(size_t) i] = s;
                mono += s;
            }
            monoIn[(size_t) i] = mono / (float) procCh;
        }
        inPow /= (float) (n * procCh);
        for (int c = 0; c < 2; ++c) inPeak[c].store (std::max (pk[c], procCh == 1 ? pk[0] : pk[c]), std::memory_order_relaxed);

        // ---- mikrofony
        const int micCount = (int) v[pMicCount] + 1;
        bool anySolo = false;
        for (int s = 0; s < micCount; ++s) if (v[(size_t) sp (s, sOn)] > 0.5f && v[(size_t) sp (s, sSolo)] > 0.5f) anySolo = true;

        for (int c = 0; c < outCh; ++c) std::fill (wet[c].begin(), wet[c].begin() + n, 0.0f);
        float impSum = 0.0f, impW = 0.0f;

        for (int si = 0; si < kNumSlots; ++si)
        {
            auto& s = slots[si];
            const bool want = si < micCount && v[(size_t) sp (si, sOn)] > 0.5f && (! anySolo || v[(size_t) sp (si, sSolo)] > 0.5f);
            const int model = (int) v[(size_t) sp (si, sModel)], filter = (int) v[(size_t) sp (si, sFilter)];
            const float proxT = v[(size_t) sp (si, sProx)], axisT = v[(size_t) sp (si, sAxis)];
            if (! want && ! s.running) { s.env *= 0.5f; slotLevel[si].store (s.env, std::memory_order_relaxed); continue; }
            if (want && ! s.running) startSlot (s, model, filter, proxT, axisT);

            const float gainT = want ? dbToGain (v[(size_t) sp (si, sLevel)]) * (v[(size_t) sp (si, sPhase)] > 0.5f ? -1.0f : 1.0f) : 0.0f;
            if (want)
            {
                const float w = std::abs (gainT);
                impSum += w * impedanceSensitivity (micModels()[(size_t) s.chain[s.active].getModel()]);
                impW += w;
            }
            const float p = v[(size_t) sp (si, sPan)] / 100.0f;
            const float panLT = std::min (1.0f, 1.0f - p), panRT = std::min (1.0f, 1.0f + p);
            if (first) { s.panL = panLT; s.panR = panRT; }
            const float delayT = (float) (v[(size_t) sp (si, sDist)] / 100.0 / 343.0 * fs);

            float env = s.env;
            for (int b0 = 0; b0 < n; b0 += kSub)
            {
                const int m = std::min (kSub, n - b0);

                // nowy model / filtr -> płynne przejście między łańcuchami
                if (s.xfade >= 1.0f && (model != s.chain[s.active].getModel() || filter != s.chain[s.active].getFilter()))
                {
                    s.active ^= 1;
                    auto& nc = s.chain[s.active];
                    nc.configure (model, filter);
                    nc.reset();
                    nc.updateDynamic (s.prox, s.axis);
                    s.chainGain[s.active] = nc.getGain();
                    s.xfade = 0.0f;
                }
                const bool fading = s.xfade < 1.0f;

                // bliskość i oś (wygładzane)
                const float np = std::abs (proxT - s.prox) < 0.05f ? proxT : s.prox + (proxT - s.prox) * paramCoef;
                const float na = std::abs (axisT - s.axis) < 0.05f ? axisT : s.axis + (axisT - s.axis) * paramCoef;
                if (! juce::exactlyEqual (np, s.prox) || ! juce::exactlyEqual (na, s.axis))
                {
                    s.prox = np; s.axis = na;
                    s.chain[s.active].updateDynamic (np, na);
                    if (fading) s.chain[s.active ^ 1].updateDynamic (np, na);
                }

                const int a = s.active, o = a ^ 1;
                const float gA0 = s.chainGain[a], gA1 = s.chain[a].getGain();
                const float gO0 = s.chainGain[o], gO1 = s.chain[o].getGain();
                const float sg0 = s.gain, sg1 = s.gain + (gainT - s.gain) * paramCoef * 2.0f;
                const float pl0 = s.panL, pl1 = s.panL + (panLT - s.panL) * paramCoef;
                const float pr0 = s.panR, pr1 = s.panR + (panRT - s.panR) * paramCoef;
                const float inv = 1.0f / (float) m;

                for (int j = 0; j < m; ++j)
                {
                    const int i = b0 + j;
                    const float t = (float) (j + 1) * inv;
                    const float gA = gA0 + (gA1 - gA0) * t, gO = gO0 + (gO1 - gO0) * t;
                    const float sg = sg0 + (sg1 - sg0) * t;
                    const float pl = pl0 + (pl1 - pl0) * t, pr = pr0 + (pr1 - pr0) * t;
                    float w = 1.0f;
                    if (fading) { s.xfade = std::min (1.0f, s.xfade + xfadeStep); w = s.xfade; }
                    s.delay += juce::jlimit (-0.02f, 0.02f, delayT - s.delay);

                    for (int c = 0; c < procCh; ++c)
                    {
                        const float x = tmp[c][(size_t) i];
                        float y = s.chain[a].process (c, x) * gA;
                        if (fading) y = y * w + s.chain[o].process (c, x) * gO * (1.0f - w);
                        y = s.dl[c].process (y * sg, s.delay);
                        const float ay = std::abs (y);
                        env = ay > env ? ay : env * 0.99995f;
                        if (monoToStereo) { wet[0][(size_t) i] += y * pl; wet[1][(size_t) i] += y * pr; }
                        else if (outCh == 2) wet[c][(size_t) i] += y * (c == 0 ? pl : pr);
                        else wet[0][(size_t) i] += y;
                    }
                }
                s.chainGain[a] = gA1; s.chainGain[o] = gO1;
                s.gain = sg1; s.panL = pl1; s.panR = pr1;
            }
            s.env = env;
            slotLevel[si].store (env, std::memory_order_relaxed);

            if (! want && std::abs (s.gain) < 1.0e-5f)
            {
                s.running = false;
                s.gain = 0.0f;
                for (auto& c : s.chain) c.reset();
                for (auto& d : s.dl) d.reset();
            }
        }

        // ---- MIX (równolegle z sygnałem bez modelowania)
        const float mixT = v[pMix] / 100.0f;
        if (first) mixAmt = mixT;
        for (int i = 0; i < n; ++i)
        {
            mixAmt += (mixT - mixAmt) * smooth;
            for (int c = 0; c < outCh; ++c)
            {
                const float d = dry[procCh == 2 ? c : 0][(size_t) i];
                wet[c][(size_t) i] = wet[c][(size_t) i] * mixAmt + d * (1.0f - mixAmt);
            }
        }

        // ---- PREAMP (z nadpróbkowaniem)
        PreampSettings ps;
        ps.model = (int) v[pPreModel]; ps.gain = v[pPreGain]; ps.trimDb = v[pPreTrim];
        ps.hpf = (int) v[pPreHpf]; ps.imp = (int) v[pPreImp]; ps.pad = v[pPrePad] > 0.5f;
        ps.air = (int) v[pPreAir]; ps.color = v[pPreColor]; ps.comp = v[pPreComp]; ps.phase = v[pPrePhase] > 0.5f;
        ps.impSens = impW > 0.0f ? std::round (impSum / impW * 100.0f) / 100.0f : 0.2f;
        preamp.set (ps);

        const float preT = v[pPreOn] > 0.5f ? 1.0f : 0.0f;
        if (first) preW = preT;
        auto& os = hqCur ? os4 : os2;
        {
            float* chans[2] { wet[0].data(), wet[1].data() };
            juce::dsp::AudioBlock<float> blk (chans, (size_t) outCh, (size_t) n);
            auto up = os.processSamplesUp (blk);
            const int nu = (int) up.getNumSamples();
            if (preW > 0.0f || preT > 0.0f)
            {
                for (int c = 0; c < outCh; ++c) osCopy.copyFrom (c, 0, up.getChannelPointer ((size_t) c), nu);
                float* upCh[2] { up.getChannelPointer (0), outCh > 1 ? up.getChannelPointer (1) : nullptr };
                preamp.process (upCh, outCh, nu);
                const float step = (float) (1.0 / (0.03 * fs * (hqCur ? 4.0 : 2.0)));
                for (int i = 0; i < nu; ++i)
                {
                    preW += juce::jlimit (-step, step, preT - preW);
                    for (int c = 0; c < outCh; ++c)
                    {
                        float* y = upCh[c];
                        y[i] = osCopy.getSample (c, i) + (y[i] - osCopy.getSample (c, i)) * preW;
                    }
                }
                if (preW <= 0.0f && preT <= 0.0f) preamp.reset();
            }
            os.processSamplesDown (blk);
        }
        preOnAmount.store (preW, std::memory_order_relaxed);
        preGr.store (preamp.getGainReductionDb(), std::memory_order_relaxed);
        {
            float acc = 0.0f;
            for (int c = 0; c < outCh; ++c) for (int i = 0; i < n; ++i) acc += wet[c][(size_t) i] * wet[c][(size_t) i];
            vuAcc += (acc / (float) (n * outCh) - vuAcc) * (float) (1.0 - std::exp (-(double) n / (0.3 * fs)));
            vuRms.store (std::sqrt (vuAcc), std::memory_order_relaxed);
        }

        // ---- EQ AIR
        AirEQSettings es;
        es.sub = v[pEqSub]; es.b40 = v[pEq40]; es.b160 = v[pEq160]; es.b650 = v[pEq650]; es.b2k5 = v[pEq2k5];
        es.airFreq = (int) v[pEqAirFreq]; es.airGain = v[pEqAirGain];
        eq.set (es);
        const float eqT = v[pEqOn] > 0.5f ? 1.0f : 0.0f;
        if (first) eqW = eqT;
        if (eqW > 0.0f || eqT > 0.0f)
        {
            for (int c = 0; c < outCh; ++c) std::copy (wet[c].begin(), wet[c].begin() + n, tmp[c].begin());
            float* chans[2] { wet[0].data(), wet[1].data() };
            eq.process (chans, outCh, n);
            const float step = (float) (1.0 / (0.03 * fs));
            for (int i = 0; i < n; ++i)
            {
                eqW += juce::jlimit (-step, step, eqT - eqW);
                for (int c = 0; c < outCh; ++c)
                    wet[c][(size_t) i] = tmp[c][(size_t) i] + (wet[c][(size_t) i] - tmp[c][(size_t) i]) * eqW;
            }
            if (eqW <= 0.0f && eqT <= 0.0f) eq.reset();
        }
        eqOnAmount.store (eqW, std::memory_order_relaxed);

        // ---- szerokość stereo
        const float widthT = v[pWidth] / 100.0f;
        if (first) width = widthT;
        if (outCh == 2)
            for (int i = 0; i < n; ++i)
            {
                width += (widthT - width) * smooth;
                const float mid = 0.5f * (wet[0][(size_t) i] + wet[1][(size_t) i]), side = 0.5f * (wet[0][(size_t) i] - wet[1][(size_t) i]) * width;
                wet[0][(size_t) i] = mid + side; wet[1][(size_t) i] = mid - side;
            }

        // ---- auto gain (porównanie mocy wejścia i wyjścia, wolno)
        float outPow = 0.0f;
        for (int c = 0; c < outCh; ++c) for (int i = 0; i < n; ++i) outPow += wet[c][(size_t) i] * wet[c][(size_t) i];
        outPow /= (float) (n * outCh);
        if (inPow > 1.0e-7f)
        {
            const float a = std::min (1.0f, agCoef * (float) n);
            agIn += (inPow - agIn) * a;
            agOut += (outPow - agOut) * a;
        }
        const bool autoOn = v[pAutoGain] > 0.5f;
        float agT = 1.0f;
        if (autoOn && agIn > 1.0e-9f && agOut > 1.0e-9f)
            agT = juce::jlimit (0.125f, 8.0f, std::sqrt (agIn / agOut));
        autoGainDb.store (20.0f * std::log10 (agGain), std::memory_order_relaxed);

        // ---- wyjście, przełączanie HQ, bypass
        const float outT = dbToGain (v[pOutput]);
        if (first) { outGain = outT; agGain = agT; bypassW = v[pBypass] > 0.5f ? 1.0f : 0.0f; }
        const bool hqT = v[pHQ] > 0.5f;
        if (hqT != hqCur && switchState == 0) switchState = 1;
        const float bypT = v[pBypass] > 0.5f ? 1.0f : 0.0f;
        const float swStep = (float) (1.0 / (0.01 * fs)), agSmooth = (float) (1.0 / (0.25 * fs));
        const float lat = (float) latencyInt[hqCur ? 1 : 0];
        float opk[2] {};
        for (int i = 0; i < n; ++i)
        {
            outGain += (outT - outGain) * smooth;
            agGain += (agT - agGain) * agSmooth;
            bypassW += juce::jlimit (-smooth, smooth, bypT - bypassW);
            switchGain = switchState == 1 ? std::max (0.0f, switchGain - swStep) : std::min (1.0f, switchGain + swStep);
            const float g = outGain * agGain * switchGain;
            for (int c = 0; c < outCh; ++c)
            {
                const float raw = numIn == 0 ? 0.0f : in[std::min (c, numIn - 1)][i];
                const float byp = bypassDelay[c].process (raw, lat);
                const float y = wet[c][(size_t) i] * g * (1.0f - bypassW) + byp * bypassW;
                out[c][i] = y;
                opk[c] = std::max (opk[c], std::abs (y));
            }
        }
        for (int c = 0; c < 2; ++c) outPeak[c].store (outCh == 1 ? opk[0] : opk[c], std::memory_order_relaxed);

        if (switchState == 1 && switchGain <= 0.0f)
        {
            hqCur = hqT;
            preamp.prepare (fs * (hqCur ? 4.0 : 2.0));
            os2.reset(); os4.reset();
            switchState = 0;
            latencyChanged.store (true);
        }
        first = false;
    }
}
