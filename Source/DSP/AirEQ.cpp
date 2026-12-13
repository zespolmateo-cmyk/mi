#include "AirEQ.h"
#include "Common/Params.h"
#include <map>
#include <mutex>

namespace mmm
{
    namespace
    {
        struct AirFit { float fc = 10000.0f, q = 0.5f, gain = 15.0f; };

        // Półka AIR jest analogową półką 1. rzędu, której punkt środkowy może leżeć nawet ponad pasmem
        // (20/40 kHz) - jej łagodne zbocze podnosi słyszalną górę. Dopasowujemy półkę cyfrową tak,
        // by w paśmie 1 kHz..~20 kHz odwzorować tę krzywą (dla wzmocnienia 15 dB).
        std::array<AirFit, 6> fitAir (double fs)
        {
            std::array<AirFit, 6> out {};
            const double G = std::pow (10.0, 15.0 / 20.0);
            std::vector<double> freqs;
            for (double f = 800.0; f <= std::min (20000.0, fs * 0.45); f *= 1.25) freqs.push_back (f);

            for (int k = 1; k < 6; ++k)
            {
                const double f0 = airFreqHz (k);
                std::vector<double> target;
                for (double f : freqs)
                {
                    const double w = f / f0;   // |H|^2 = (G w^2 + 1) / (w^2 / G + 1)
                    target.push_back (10.0 * std::log10 ((G * w * w + 1.0) / (w * w / G + 1.0)));
                }
                double best = 1.0e30; AirFit bf;
                auto eval = [&] (double fc, double q, double g)
                {
                    Biquad bq; bq.setHighShelf (fs, fc, q, g);
                    double e = 0.0;
                    for (size_t i = 0; i < freqs.size(); ++i)
                    {
                        const double d = biquadMagDb (bq, freqs[i], fs) - target[i];
                        e += d * d;
                    }
                    if (e < best) { best = e; bf = { (float) fc, (float) q, (float) g }; }
                };
                // zgrubnie
                for (double lf = std::log (500.0); lf <= std::log (fs * 0.45); lf += 0.08)
                    for (double q : { 0.3, 0.4, 0.5, 0.6, 0.707 })
                        for (double g = 4.0; g <= 40.0; g += 1.0)
                            eval (std::exp (lf), q, g);
                // dokładnie
                const AirFit c = bf;
                for (double lf = std::log (c.fc) - 0.1; lf <= std::log (c.fc) + 0.1; lf += 0.01)
                    for (double q = c.q - 0.06; q <= c.q + 0.06; q += 0.01)
                        for (double g = c.gain - 1.0; g <= c.gain + 1.0; g += 0.1)
                            if (q > 0.2) eval (std::min (std::exp (lf), fs * 0.45), q, g);
                out[(size_t) k] = bf;
            }
            return out;
        }

        const std::array<AirFit, 6>& airFits (double fs)
        {
            static std::mutex m;
            static std::map<int, std::array<AirFit, 6>> cache;
            const std::lock_guard<std::mutex> lock (m);
            const int key = juce::roundToInt (fs);
            auto it = cache.find (key);
            if (it == cache.end()) it = cache.emplace (key, fitAir (fs)).first;
            return it->second;
        }
    }

    Bands AirEQ::bandsFor (const AirEQSettings& s, double fs)
    {
        Bands b;
        b.push_back ({ BT::PK, 10.0f, 0.4f, s.sub });
        b.push_back ({ BT::PK, 40.0f, 0.4f, s.b40 });
        b.push_back ({ BT::PK, 160.0f, 0.4f, s.b160 });
        b.push_back ({ BT::PK, 650.0f, 0.4f, s.b650 });
        b.push_back ({ BT::HS, 2500.0f, 0.5f, s.b2k5 });
        if (s.airFreq > 0 && s.airGain > 0.001f)
        {
            const auto& f = airFits (fs)[(size_t) juce::jlimit (1, 5, s.airFreq)];
            b.push_back ({ BT::HS, f.fc, f.q, f.gain * s.airGain / 15.0f });
        }
        else b.push_back ({ BT::HS, 10000.0f, 0.5f, 0.0f });
        return b;
    }

    double AirEQ::responseDb (const AirEQSettings& s, double f, double fs) { return bandsDb (bandsFor (s, fs), f, fs); }

    void AirEQ::prepare (double sampleRate)
    {
        fs = sampleRate;
        airFits (fs);      // dopasowanie raz na częstotliwość próbkowania
        valid = false;
        set (cur);
        reset();
    }

    void AirEQ::reset()
    {
        for (auto& c : bq) for (auto& b : c) b.reset();
    }

    void AirEQ::set (const AirEQSettings& s)
    {
        if (valid && s == cur) return;
        cur = s; valid = true;
        const auto b = bandsFor (s, fs);
        for (int i = 0; i < kBands; ++i)
        {
            setBand (bq[0][i], b[(size_t) i], fs);
            auto& d = bq[1][i]; const auto& o = bq[0][i];
            d.b0 = o.b0; d.b1 = o.b1; d.b2 = o.b2; d.a1 = o.a1; d.a2 = o.a2; d.active = true;
        }
    }

    void AirEQ::process (float* const* ch, int numChannels, int n) noexcept
    {
        for (int c = 0; c < std::min (numChannels, 2); ++c)
        {
            float* x = ch[c];
            for (int i = 0; i < n; ++i)
            {
                float v = x[i];
                for (int b = 0; b < kBands; ++b) v = bq[c][b].process (v);
                x[i] = v;
            }
        }
    }
}
