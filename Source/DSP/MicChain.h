#pragma once

#include "BandFilter.h"
#include <complex>

namespace mmm
{
    // Pasma zależne od BLISKOŚCI i OSI (liczone dynamicznie)
    struct DynamicBands
    {
        Bands bands;          // proximity + oś
        float gain = 1.0f;    // poziom poza osią ze znakiem (tył ósemki = odwrócona faza)
    };

    DynamicBands computeDynamic (const MicModel& m, float prox, float axisDeg);

    // Odpowiedź zespolona całego łańcucha mikrofonu (do wyświetlacza)
    std::complex<double> micResponse (int model, int filter, float prox, float axisDeg, double f, double fs = 48000.0);

    // Łańcuch jednego modelu mikrofonu (do 2 kanałów): kapsuła + filtr + bliskość + oś + elektronika
    class MicChain
    {
    public:
        static constexpr int kMaxStatic = 12, kMaxDyn = 7;

        void prepare (double sampleRate) { fs = sampleRate; dcBlock[0].reset(); dcBlock[1].reset(); }
        void configure (int model, int filter);
        void updateDynamic (float prox, float axisDeg);
        void reset();
        int  getModel() const  { return model; }
        int  getFilter() const { return filter; }
        float getGain() const  { return dynGain; }

        inline float process (int ch, float x) noexcept
        {
            auto* s = st[ch];
            for (int i = 0; i < numStatic; ++i) x = s[i].process (x);
            auto* d = dyn[ch];
            for (int i = 0; i < numDyn; ++i) x = d[i].process (x);
            if (tube > 0.0f || xfmr > 0.0f)
            {
                // elektronika mikrofonu: lampa (2. harmoniczna) + transformator (nasycenie basu)
                const float xc = x > 1.6f ? 1.6f : (x < -1.6f ? -1.6f : x);
                float y = x + h2 * xc * xc;
                lfState[ch] += lfCoef * (x - lfState[ch]);
                const float lf = lfState[ch];
                y -= h3 * lf * lf * lf;
                x = dcBlock[ch].process (y);
            }
            return x;
        }

    private:
        double fs = 48000.0;
        int model = 0, filter = 0, numStatic = 0, numDyn = 0;
        Biquad st[2][kMaxStatic], dyn[2][kMaxDyn], dcBlock[2];
        float dynGain = 1.0f, tube = 0.0f, xfmr = 0.0f, h2 = 0.0f, h3 = 0.0f, lfCoef = 0.01f;
        float lfState[2] { 0.0f, 0.0f };
    };
}
