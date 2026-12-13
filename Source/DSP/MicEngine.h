#pragma once

#include <juce_dsp/juce_dsp.h>
#include "Common/Params.h"
#include "MicChain.h"
#include "Preamp.h"
#include "AirEQ.h"

namespace mmm
{
    // Ułamkowa linia opóźniająca (interpolacja Hermite'a) - odległość mikrofonu
    struct FracDelay
    {
        static constexpr int kSize = 4096, kMask = kSize - 1;
        std::array<float, kSize> buf {};
        int w = 0;
        void reset() { buf.fill (0.0f); w = 0; }
        inline float process (float x, float d) noexcept
        {
            buf[(size_t) w] = x;
            const float pos = (float) w - d;
            const int i = (int) std::floor (pos);
            const float t = pos - (float) i;
            const float y1 = buf[(size_t) (i & kMask)], y2 = buf[(size_t) ((i + 1) & kMask)];
            w = (w + 1) & kMask;
            if (d < 2.0f) return y1 + t * (y2 - y1);      // przyszłe próbki jeszcze niezapisane
            const float y0 = buf[(size_t) ((i - 1) & kMask)], y3 = buf[(size_t) ((i + 2) & kMask)];
            const float c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3, c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
            return ((c3 * t + c2) * t + c1) * t + y1;
        }
    };

    class MicEngine
    {
    public:
        void prepare (double sampleRate, int maxBlock, int numIn, int numOut);
        void process (const float* const* in, int numIn, float* const* out, int numOut, int n, const Values& v) noexcept;

        int  getLatencySamples() const noexcept { return latencyInt[hqCur ? 1 : 0]; }
        bool takeLatencyChange() noexcept       { return latencyChanged.exchange (false); }
        double getSampleRate() const noexcept   { return fs; }

        // mierniki dla GUI
        std::atomic<float> inPeak[2], outPeak[2], slotLevel[kNumSlots], vuRms { 0.0f }, preGr { 0.0f }, autoGainDb { 0.0f };
        std::atomic<float> preOnAmount { 1.0f }, eqOnAmount { 0.0f };

        // podgląd sygnału (mono, po korekcie źródła) dla AI
        const float* getMonoInput() const noexcept { return monoIn.data(); }

    private:
        struct Slot
        {
            MicChain chain[2];
            float chainGain[2] { 1.0f, 1.0f };
            int active = 0;
            float xfade = 1.0f;
            bool running = false;
            float prox = 0, axis = 0;
            float gain = 0, panL = 0.7071f, panR = 0.7071f;
            float delay = 0;
            FracDelay dl[2];
            float env = 0;
        };

        void processChunk (const float* const* in, int numIn, float* const* out, int numOut, int n, const Values& v) noexcept;
        void startSlot (Slot& s, int model, int filter, float prox, float axis);
        void setupSource (int source, float amount);

        double fs = 48000.0;
        int maxBlock = 512;
        Slot slots[kNumSlots];
        float xfadeStep = 0.001f, paramCoef = 0.2f;

        Biquad srcEq[2][4]; int numSrc = 0; int curSource = -1; float curAmt = -1.0f;
        Biquad rumbleA[2], rumbleB[2]; int curRumble = -1;
        float inGain = 1.0f, outGain = 1.0f, mixAmt = 1.0f, width = 1.0f;

        juce::dsp::Oversampling<float> os2 { 2, 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true };
        juce::dsp::Oversampling<float> os4 { 2, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true };
        bool hqCur = false;
        float switchGain = 1.0f; int switchState = 0;    // 0 = normalnie, 1 = wyciszanie przed zmianą HQ
        std::atomic<bool> latencyChanged { false };
        int latencyInt[2] { 0, 0 };

        Preamp preamp;
        float preW = 1.0f;
        AirEQ eq;
        float eqW = 0.0f;

        float agIn = 0.0f, agOut = 0.0f, agGain = 1.0f, agCoef = 0.0001f;
        float bypassW = 0.0f;
        FracDelay bypassDelay[2];

        std::vector<float> wet[2], dry[2], tmp[2], monoIn;
        juce::AudioBuffer<float> osCopy;
        float vuAcc = 0.0f;
        bool first = true;
    };
}
