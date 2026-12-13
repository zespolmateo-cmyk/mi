#pragma once

#include "BandFilter.h"
#include "FastMath.h"
#include <atomic>

namespace mmm
{
    struct PreampSettings
    {
        int model = 0;
        float gain = 45.0f;     // 0..100 (skala sprzętowa 20..70 dB)
        float trimDb = 0.0f;
        int hpf = 0;            // 0 off, 1 50, 2 80, 3 160 Hz
        int imp = 0;            // 0 Hi-Z, 1 Lo-Z
        bool pad = false;
        int air = 0;            // 0 off, 1, 2
        float color = 50.0f;    // CHARAKTER
        float comp = 0.0f;      // KOMP
        bool phase = false;
        float impSens = 0.2f;   // wrażliwość aktywnych mikrofonów na impedancję

        bool sameFilters (const PreampSettings& o) const
        {
            return model == o.model && hpf == o.hpf && imp == o.imp && air == o.air
                && std::abs (color - o.color) < 0.01f && std::abs (impSens - o.impSens) < 0.005f;
        }
    };

    double preampDriveDb (float gainPercent, bool pad);
    juce::String preampGainLabel (float gainPercent);   // "45 dB"

    // Preamp mikrofonowy - pracuje na częstotliwości z nadpróbkowaniem
    class Preamp
    {
    public:
        void prepare (double oversampledRate);
        void reset();
        void set (const PreampSettings& s);
        void process (float* const* ch, int numChannels, int numSamples) noexcept;

        float getGainReductionDb() const noexcept { return grDb.load (std::memory_order_relaxed); }

        static Bands toneBands (const PreampSettings& s);      // barwa + impedancja + AIR
        static Bands displayBands (const PreampSettings& s);   // j.w. + HPF + roll-off (dla wykresu)

    private:
        static constexpr int kMaxTone = 6;
        float shape (float u, int c) noexcept;
        void updateFilters();

        double fs = 96000.0;
        PreampSettings cur;
        bool filtersValid = false;
        const PreampModel* pm = nullptr;

        Biquad hpfA[2], hpfB[2];
        Biquad tone[2][kMaxTone]; int numTone = 0;
        Biquad lpRoll[2];
        float lfIn[2] {}, lfOut[2] {}, lfCoefIn = 0.0f, lfCoefOut = 0.0f;
        float env[2] {}, envCoef = 0.0f;
        Biquad dc[2];

        // płynne wartości
        float drive = 1.0f, driveTarget = 1.0f, makeup = 1.0f, makeupTarget = 1.0f;
        float trim = 1.0f, trimTarget = 1.0f, pol = 1.0f, polTarget = 1.0f;
        float smoothCoef = 0.001f;

        // kompresor
        float compEnv = 0.0f, compGain = 1.0f, compAtt = 0.0f, compRel = 0.0f, detAtt = 0.0f, detRel = 0.0f;
        std::atomic<float> grDb { 0.0f };
    };
}
