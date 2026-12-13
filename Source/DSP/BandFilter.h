#pragma once

#include "Biquad.h"
#include "Common/MicLibrary.h"
#include <complex>

namespace mmm
{
    // Ustawia biquad według opisu pasma (q <= 0 dla HP/LP = filtr 1. rzędu)
    inline void setBand (Biquad& bq, const Band& b, double fs, float gainScale = 1.0f)
    {
        const double g = (double) b.g * (double) gainScale;
        switch (b.type)
        {
            case BT::HP:
                if (b.q <= 0.0f)
                {
                    const double f = Biquad::clampF (fs, b.f), wc = std::tan (3.141592653589793 * f / fs);
                    // 1. rząd górnoprzepustowy
                    bq.b0 = 1.0 / (1.0 + wc); bq.b1 = -bq.b0; bq.b2 = 0.0; bq.a1 = (wc - 1.0) / (wc + 1.0); bq.a2 = 0.0;
                    bq.activate();
                }
                else bq.setHighPass (fs, b.f, b.q);
                break;
            case BT::LP:
                if (b.q <= 0.0f) bq.setLowPass1 (fs, b.f);
                else bq.setLowPass (fs, b.f, b.q);
                break;
            case BT::LS: bq.setLowShelf (fs, b.f, b.q, g); break;
            case BT::HS: bq.setHighShelf (fs, b.f, b.q, g); break;
            case BT::PK: bq.setPeak (fs, b.f, b.q, g); break;
        }
    }

    inline double biquadMagDb (const Biquad& bq, double f, double fs)
    {
        const double w = 2.0 * 3.141592653589793 * f / fs;
        const std::complex<double> z1 = std::polar (1.0, -w), z2 = z1 * z1;
        const auto num = bq.b0 + bq.b1 * z1 + bq.b2 * z2;
        const auto den = 1.0 + bq.a1 * z1 + bq.a2 * z2;
        return 20.0 * std::log10 (std::max (1.0e-12, std::abs (num / den)));
    }
}
