#pragma once

#include "BandFilter.h"
#include <array>

namespace mmm
{
    struct AirEQSettings
    {
        float sub = 0, b40 = 0, b160 = 0, b650 = 0, b2k5 = 0;
        int airFreq = 0;
        float airGain = 0;
        bool operator== (const AirEQSettings& o) const
        {
            return std::abs (sub - o.sub) < 0.005f && std::abs (b40 - o.b40) < 0.005f && std::abs (b160 - o.b160) < 0.005f
                && std::abs (b650 - o.b650) < 0.005f && std::abs (b2k5 - o.b2k5) < 0.005f && airFreq == o.airFreq
                && std::abs (airGain - o.airGain) < 0.005f;
        }
    };

    // Kolorowy moduł EQ z pasmem AIR (szerokie dzwony + półka powietrza z łagodnym zboczem)
    class AirEQ
    {
    public:
        void prepare (double sampleRate);
        void reset();
        void set (const AirEQSettings& s);
        void process (float* const* ch, int numChannels, int numSamples) noexcept;

        static Bands bandsFor (const AirEQSettings& s, double fs);
        static double responseDb (const AirEQSettings& s, double f, double fs = 48000.0);

    private:
        static constexpr int kBands = 6;
        double fs = 48000.0;
        AirEQSettings cur;
        bool valid = false;
        Biquad bq[2][kBands];
    };
}
