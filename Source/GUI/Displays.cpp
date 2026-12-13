#include "Displays.h"
#include "PluginProcessor.h"
#include "DSP/MicChain.h"
#include "DSP/Preamp.h"
#include "DSP/AirEQ.h"

namespace mmm
{
    using namespace juce;

    namespace
    {
        bool slotAudible (const MateoMicModelerAudioProcessor& p, int s)
        {
            const int count = (int) p.getValue (pMicCount) + 1;
            if (s >= count || p.getValue (sp (s, sOn)) < 0.5f) return false;
            bool anySolo = false;
            for (int i = 0; i < count; ++i) if (p.getValue (sp (i, sOn)) > 0.5f && p.getValue (sp (i, sSolo)) > 0.5f) anySolo = true;
            return ! anySolo || p.getValue (sp (s, sSolo)) > 0.5f;
        }
    }

    // =============================================================================================
    LedMeter::LedMeter (UIContext& c, std::function<float (int)> g, int ch, String l) : ctx (c), get (std::move (g)), channels (ch), label (std::move (l))
    {
        ctx.addAnimated (this);
        setInterceptsMouseClicks (false, false);
    }
    LedMeter::~LedMeter() { ctx.removeAnimated (this); }

    void LedMeter::tick (float dt)
    {
        bool changed = false;
        for (int c = 0; c < channels; ++c)
        {
            const float db = Decibels::gainToDecibels (get (c), -60.0f);
            const float nl = db > level[c] ? db : jmax (db, level[c] - 26.0f * dt);
            if (std::abs (nl - level[c]) > 0.05f) changed = true;
            level[c] = nl;
            if (db >= peak[c]) { peak[c] = db; hold[c] = 1.2f; changed = true; }
            else if ((hold[c] -= dt) < 0.0f) { peak[c] = jmax (-60.0f, peak[c] - 20.0f * dt); changed = true; }
        }
        if (changed) repaint();
    }

    void LedMeter::paint (Graphics& g)
    {
        auto r = getLocalBounds().toFloat();
        if (label.isNotEmpty()) drawEngraved (g, label, r.removeFromBottom (13.0f), 9.5f, Justification::centred, true, Pal::textDim);
        drawScreen (g, r, 4.0f);
        r = r.reduced (3.0f, 4.0f);
        const int segs = jmax (8, (int) (r.getHeight() / 5.0f));
        const float bw = (r.getWidth() - (float) (channels - 1) * 2.0f) / (float) channels;
        for (int c = 0; c < channels; ++c)
        {
            auto col = r.withX (r.getX() + (float) c * (bw + 2.0f)).withWidth (bw);
            const float sh = col.getHeight() / (float) segs;
            for (int i = 0; i < segs; ++i)
            {
                const float t = (float) i / (float) (segs - 1);
                const float db = -48.0f + t * 51.0f;
                const bool lit = level[c] >= db;
                const bool pk = std::abs (peak[c] - db) < 51.0f / (float) segs * 0.6f;
                auto seg = Rectangle<float> (col.getX(), col.getBottom() - (float) (i + 1) * sh + 0.8f, col.getWidth(), sh - 1.4f);
                const auto cc = Pal::scale (0.08f + t * 0.8f);
                g.setColour (lit || pk ? cc : cc.withAlpha (0.12f));
                g.fillRoundedRectangle (seg, 1.0f);
                if (lit) { g.setColour (Colours::white.withAlpha (0.18f)); g.fillRect (seg.withHeight (1.0f)); }
            }
        }
    }

    // =============================================================================================
    VuMeter::VuMeter (UIContext& c, std::function<float()> r) : ctx (c), rms (std::move (r)) { ctx.addAnimated (this); setInterceptsMouseClicks (false, false); }
    VuMeter::~VuMeter() { ctx.removeAnimated (this); }

    namespace
    {
        float vuPos (float db)
        {
            const float lo = std::pow (10.0f, -20.0f / 20.0f), hi = std::pow (10.0f, 3.0f / 20.0f);
            return jlimit (-0.04f, 1.06f, (std::pow (10.0f, db / 20.0f) - lo) / (hi - lo));
        }
    }

    void VuMeter::tick (float dt)
    {
        const float db = Decibels::gainToDecibels (rms(), -60.0f) + 18.0f;
        const float target = vuPos (jlimit (-25.0f, 5.0f, db));
        const float w = 9.0f, z = 0.82f;
        // sprężyna tłumiona krytycznie (balistyka VU ~300 ms)
        const int steps = 4;
        for (int i = 0; i < steps; ++i)
        {
            const float h = dt / (float) steps;
            vel += (w * w * (target - needle) - 2.0f * z * w * vel) * h;
            needle += vel * h;
        }
        peakLed = db > 2.0f ? 1.0f : jmax (0.0f, peakLed - dt * 3.0f);
        repaint();
    }

    void VuMeter::paint (Graphics& g)
    {
        auto r = getLocalBounds().toFloat().reduced (1.0f);
        // obudowa
        g.setColour (Colours::black.withAlpha (0.5f));
        g.fillRoundedRectangle (r.translated (0.0f, 2.0f), 6.0f);
        ColourGradient bez (Colour (0xff3b3d44), r.getX(), r.getY(), Colour (0xff0e0f12), r.getX(), r.getBottom(), false);
        g.setGradientFill (bez);
        g.fillRoundedRectangle (r, 6.0f);
        auto f = r.reduced (4.0f);
        ColourGradient bg (face.brighter (0.15f), f.getCentreX(), f.getY() + f.getHeight() * 0.2f, face.darker (0.35f), f.getX(), f.getBottom(), true);
        g.setGradientFill (bg);
        g.fillRoundedRectangle (f, 4.0f);
        // podświetlenie żarówką
        ColourGradient lamp (Colour (0x66ffd27a), f.getCentreX(), f.getBottom(), Colour (0x00ffd27a), f.getCentreX(), f.getY(), false);
        g.setGradientFill (lamp);
        g.fillRoundedRectangle (f, 4.0f);

        const Point<float> pivot (f.getCentreX(), f.getBottom() + f.getHeight() * 0.32f);
        const float Rn = f.getHeight() * 1.02f;
        const float aMin = -0.78f, aMax = 0.78f;
        auto posAngle = [&] (float p) { return aMin + p * (aMax - aMin); };
        // łuk skali
        Path arc; arc.addCentredArc (pivot.x, pivot.y, Rn * 0.88f, Rn * 0.88f, 0.0f, aMin, aMax, true);
        g.setColour (Colour (0xff2a2117));
        g.strokePath (arc, PathStrokeType (1.2f));
        Path red; red.addCentredArc (pivot.x, pivot.y, Rn * 0.9f, Rn * 0.9f, 0.0f, posAngle (vuPos (0.0f)), aMax, true);
        g.setColour (Colour (0xffd4271f));
        g.strokePath (red, PathStrokeType (3.0f));
        const float marks[] = { -20, -10, -7, -5, -3, -2, -1, 0, 1, 2, 3 };
        g.setFont (uiFont (jmax (7.0f, f.getHeight() * 0.13f), true));
        for (float m : marks)
        {
            const float a = posAngle (vuPos (m));
            const auto d = angleDir (a);
            g.setColour (m > 0 ? Colour (0xffd4271f) : Colour (0xff2a2117));
            g.drawLine ({ pivot + d * (Rn * 0.84f), pivot + d * (Rn * 0.94f) }, 1.2f);
            const auto tp = pivot + d * (Rn * 1.02f);
            const int mi = roundToInt (m);
            if (mi <= -10 || mi == -5 || mi == -3 || mi == 0 || mi == 3)
                g.drawText (m > 0 ? "+" + String ((int) m) : String ((int) m), Rectangle<float> (tp.x - 12.0f, tp.y - 6.0f, 24.0f, 12.0f), Justification::centred, false);
        }
        g.setColour (Colour (0xff2a2117));
        g.setFont (uiFont (jmax (8.0f, f.getHeight() * 0.18f), true));
        g.drawText ("VU", f.withTrimmedTop (f.getHeight() * 0.52f).withHeight (f.getHeight() * 0.22f), Justification::centred, false);
        // wskazówka
        {
            Graphics::ScopedSaveState ss (g);
            g.reduceClipRegion (f.toNearestInt());
            const auto d = angleDir (posAngle (needle));
            g.setColour (Colours::black.withAlpha (0.25f));
            g.drawLine ({ pivot.translated (2.0f, 1.0f), (pivot + d * (Rn * 0.97f)).translated (2.0f, 1.0f) }, 1.6f);
            g.setColour (Colour (0xff141010));
            g.drawLine ({ pivot, pivot + d * (Rn * 0.97f) }, 1.4f);
        }
        drawLed (g, { f.getRight() - 8.0f, f.getY() + 8.0f }, 3.2f, Pal::ledRed, peakLed);
        // szkło
        ColourGradient glass (Colours::white.withAlpha (0.28f), f.getX(), f.getY(), Colours::white.withAlpha (0.0f), f.getX() + f.getWidth() * 0.5f, f.getY() + f.getHeight() * 0.6f, false);
        g.setGradientFill (glass);
        g.fillRoundedRectangle (f, 4.0f);
    }

    // =============================================================================================
    PolarView::PolarView (UIContext& c) : ctx (c) { ctx.addAnimated (this); setInterceptsMouseClicks (false, false); }
    PolarView::~PolarView() { ctx.removeAnimated (this); }

    void PolarView::tick (float dt)
    {
        const auto& p = ctx.proc;
        for (int s = 0; s < kNumSlots; ++s)
        {
            const auto& m = micModels()[(size_t) jlimit (0, numMics() - 1, (int) p.getValue (sp (s, sModel)))];
            const float a = patternA (m.pattern);
            S t;
            t.a = a; t.aLF = a + (1.0f - a) * m.lfWiden; t.aHF = jmax (0.0f, a - 0.18f * m.axisHF);
            t.axis = p.getValue (sp (s, sAxis));
            t.alpha = slotAudible (p, s) ? 1.0f : ((int) p.getValue (pMicCount) >= s ? 0.25f : 0.0f);
            auto& sh = shown[s];
            const float k = 1.0f - std::exp (-dt * 10.0f);
            sh.a += (t.a - sh.a) * k; sh.aLF += (t.aLF - sh.aLF) * k; sh.aHF += (t.aHF - sh.aHF) * k;
            sh.axis += (t.axis - sh.axis) * k; sh.alpha += (t.alpha - sh.alpha) * k;
        }
        repaint();
    }

    void PolarView::paint (Graphics& g)
    {
        auto r = getLocalBounds().toFloat();
        drawScreen (g, r, 8.0f);
        auto sq = r.reduced (8.0f);
        const float D = jmin (sq.getWidth(), sq.getHeight() - 14.0f);
        const auto c = Point<float> (sq.getCentreX(), sq.getY() + 12.0f + D * 0.5f);
        const float R = D * 0.5f - 12.0f;

        // siatka
        for (int i = 0; i <= 4; ++i)
        {
            const float rr = R * (1.0f - (float) i * 6.0f / 30.0f);
            g.setColour (Colours::white.withAlpha (i == 0 ? 0.22f : 0.09f));
            g.drawEllipse (c.x - rr, c.y - rr, 2 * rr, 2 * rr, i == 0 ? 1.2f : 0.8f);
            if (i > 0)
            {
                g.setColour (Pal::textDim.withAlpha (0.6f));
                g.setFont (uiFont (8.5f));
                g.drawText ("-" + String (i * 6), Rectangle<float> (c.x + 2.0f, c.y - rr - 10.0f, 30.0f, 10.0f), Justification::left, false);
            }
        }
        for (int k = 0; k < 12; ++k)
        {
            const auto d = angleDir ((float) k * MathConstants<float>::pi / 6.0f);
            g.setColour (Colours::white.withAlpha (k % 3 == 0 ? 0.12f : 0.05f));
            g.drawLine ({ c, c + d * R }, 0.8f);
        }
        g.setFont (uiFont (9.0f, true));
        g.setColour (Pal::textDim);
        for (int k : { 0, 90, 180, 270 })
        {
            const auto p = c + angleDir ((float) k * MathConstants<float>::pi / 180.0f) * (R + 9.0f);
            g.drawText (String (k > 180 ? 360 - k : k) + PL ("°"), Rectangle<float> (p.x - 15.0f, p.y - 6.0f, 30.0f, 12.0f), Justification::centred, false);
        }

        // obracający się promień radaru
        {
            const float a = ctx.time * 0.6f;
            ColourGradient sweep (Pal::gold.withAlpha (0.16f), c.x, c.y, Pal::gold.withAlpha (0.0f), c.x + R, c.y, true);
            Path wedge; wedge.addPieSegment (c.x - R, c.y - R, 2 * R, 2 * R, a - 0.5f, a, 0.0f);
            g.setGradientFill (sweep);
            g.fillPath (wedge);
        }

        // źródło dźwięku (u góry)
        drawLed (g, { c.x, c.y - R - 2.0f }, 4.0f, Pal::gold, 0.6f + 0.4f * std::sin (ctx.time * 3.0f));

        auto curve = [&] (float a, float axis, bool fill, Colour col, float width, float alpha)
        {
            Path front, rear;
            bool fStarted = false, rStarted = false;
            for (int i = 0; i <= 180; ++i)
            {
                const float th = (float) i / 180.0f * MathConstants<float>::twoPi;
                const float gg = a + (1.0f - a) * std::cos (th);
                const float db = 20.0f * std::log10 (jmax (0.003f, std::abs (gg)));
                const float rr = R * jlimit (0.0f, 1.0f, 1.0f + db / 30.0f);
                const auto p = c + angleDir (th + axis * MathConstants<float>::pi / 180.0f) * rr;
                auto& path = gg >= 0.0f ? front : rear;
                bool& st = gg >= 0.0f ? fStarted : rStarted;
                if (! st) { path.startNewSubPath (p); st = true; } else path.lineTo (p);
            }
            if (fill) { g.setColour (col.withAlpha (0.14f * alpha)); g.fillPath (front); }
            g.setColour (col.withAlpha (0.9f * alpha));
            g.strokePath (front, PathStrokeType (width, PathStrokeType::curved, PathStrokeType::rounded));
            if (! rear.isEmpty())
            {
                Path dashed; const float dl[] = { 4.0f, 3.0f };
                PathStrokeType (width * 0.9f).createDashedStroke (dashed, rear, dl, 2);
                g.setColour (col.withAlpha (0.6f * alpha));
                g.fillPath (dashed);
            }
        };

        for (int s = kNumSlots - 1; s >= 0; --s)
        {
            const auto& sh = shown[s];
            if (sh.alpha < 0.02f) continue;
            const auto col = slotColour (s);
            curve (sh.aLF, sh.axis, false, col.withMultipliedBrightness (0.7f), 1.0f, sh.alpha * 0.45f);
            curve (sh.aHF, sh.axis, false, col.brighter (0.4f), 1.0f, sh.alpha * 0.55f);
            curve (sh.a, sh.axis, true, col, 2.0f, sh.alpha);
            // kierunek mikrofonu
            const auto d = angleDir (sh.axis * MathConstants<float>::pi / 180.0f);
            g.setColour (col.withAlpha (sh.alpha));
            g.drawArrow ({ c, c + d * (R * 0.32f) }, 2.0f, 7.0f, 7.0f);
        }
        g.setColour (Pal::text.withAlpha (0.8f));
        g.fillEllipse (c.x - 3.0f, c.y - 3.0f, 6.0f, 6.0f);

        // legenda
        g.setFont (uiFont (9.0f));
        g.setColour (Pal::textDim);
        g.drawText (PL ("— 1 kHz   ·· 125 Hz / 8 kHz   - - tył (faza odwrócona)"), r.removeFromBottom (14.0f).reduced (6.0f, 0.0f), Justification::centred, true);
    }

    // =============================================================================================
    ResponseView::ResponseView (UIContext& c) : ctx (c)
    {
        ctx.addAnimated (this);
        for (auto& a : shown) a.fill (0.0f);
        setInterceptsMouseClicks (false, false);
    }
    ResponseView::~ResponseView() { ctx.removeAnimated (this); }

    void ResponseView::recompute()
    {
        const auto& p = ctx.proc;
        const auto v = p.currentValues();
        if (! first && v == last) return;
        last = v; first = false;
        const double fs = 48000.0;
        std::array<std::complex<double>, kPts> sum {};
        bool any = false;
        for (int s = 0; s < kNumSlots; ++s)
        {
            const bool on = slotAudible (p, s);
            alphaT[(size_t) s] = on ? 1.0f : 0.0f;
            const int model = (int) v[(size_t) sp (s, sModel)], filter = (int) v[(size_t) sp (s, sFilter)];
            const float prox = v[(size_t) sp (s, sProx)], axis = v[(size_t) sp (s, sAxis)];
            const double lvl = Decibels::decibelsToGain ((double) v[(size_t) sp (s, sLevel)]) * (v[(size_t) sp (s, sPhase)] > 0.5f ? -1.0 : 1.0);
            const double tau = v[(size_t) sp (s, sDist)] / 100.0 / 343.0;
            for (int i = 0; i < kPts; ++i)
            {
                const double f = 20.0 * std::pow (1000.0, (double) i / (kPts - 1));
                const auto h = micResponse (model, filter, prox, axis, f, fs) * lvl * std::polar (1.0, -2.0 * MathConstants<double>::pi * f * tau);
                target[(size_t) s][(size_t) i] = (float) (20.0 * std::log10 (jmax (1.0e-6, std::abs (h))));
                if (on) sum[(size_t) i] += h;
            }
            any = any || on;
        }
        // tor: korekta źródła, preamp, EQ
        const auto& src = sourceMics()[(size_t) jlimit (0, (int) sourceMics().size() - 1, (int) v[pSource])];
        PreampSettings ps;
        ps.model = (int) v[pPreModel]; ps.hpf = (int) v[pPreHpf]; ps.imp = (int) v[pPreImp]; ps.air = (int) v[pPreAir]; ps.color = v[pPreColor];
        const auto preB = Preamp::displayBands (ps);
        AirEQSettings es;
        es.sub = v[pEqSub]; es.b40 = v[pEq40]; es.b160 = v[pEq160]; es.b650 = v[pEq650]; es.b2k5 = v[pEq2k5]; es.airFreq = (int) v[pEqAirFreq]; es.airGain = v[pEqAirGain];
        const auto eqB = AirEQ::bandsFor (es, fs);
        for (int i = 0; i < kPts; ++i)
        {
            const double f = 20.0 * std::pow (1000.0, (double) i / (kPts - 1));
            double db = 20.0 * std::log10 (jmax (1.0e-6, std::abs (sum[(size_t) i])));
            db += bandsDb (src.correction, f, fs, v[pSourceAmt] / 100.0f);
            if (v[pPreOn] > 0.5f) db += bandsDb (preB, f, fs);
            if (v[pEqOn] > 0.5f) db += bandsDb (eqB, f, fs);
            target[kNumSlots][(size_t) i] = (float) db;
        }
        alphaT[kNumSlots] = any ? 1.0f : 0.0f;
    }

    void ResponseView::tick (float dt)
    {
        recompute();
        const float k = 1.0f - std::exp (-dt * 12.0f);
        bool changed = false;
        for (size_t s = 0; s < shown.size(); ++s)
        {
            for (int i = 0; i < kPts; ++i)
            {
                const float d = target[s][(size_t) i] - shown[s][(size_t) i];
                if (std::abs (d) > 0.01f) { shown[s][(size_t) i] += d * k; changed = true; }
            }
            const float da = alphaT[s] - alpha[s];
            if (std::abs (da) > 0.005f) { alpha[s] += da * k; changed = true; }
        }
        if (changed) repaint();
    }

    void ResponseView::paint (Graphics& g)
    {
        auto all = getLocalBounds().toFloat();
        drawScreen (g, all, 8.0f);
        auto r = all.reduced (10.0f, 8.0f);
        auto helpR = r.removeFromBottom (16.0f);
        r.removeFromLeft (22.0f);
        const float dbTop = 18.0f, dbBot = -24.0f;
        auto xOf = [&] (double f) { return r.getX() + (float) (std::log (f / 20.0) / std::log (1000.0)) * r.getWidth(); };
        auto yOf = [&] (float db) { return r.getY() + (dbTop - jlimit (dbBot, dbTop, db)) / (dbTop - dbBot) * r.getHeight(); };

        g.setFont (uiFont (8.5f));
        for (double f : { 50.0, 100.0, 200.0, 500.0, 1000.0, 2000.0, 5000.0, 10000.0 })
        {
            const float x = xOf (f);
            g.setColour (Colours::white.withAlpha (0.07f));
            g.drawVerticalLine ((int) x, r.getY(), r.getBottom());
            g.setColour (Pal::textDim.withAlpha (0.7f));
            g.drawText (f >= 1000 ? String ((int) (f / 1000)) + "k" : String ((int) f), Rectangle<float> (x - 15.0f, r.getBottom() - 11.0f, 30.0f, 10.0f), Justification::centred, false);
        }
        for (int db = -18; db <= 12; db += 6)
        {
            const float y = yOf ((float) db);
            g.setColour (Colours::white.withAlpha (db == 0 ? 0.16f : 0.06f));
            g.drawHorizontalLine ((int) y, r.getX(), r.getRight());
            g.setColour (Pal::textDim.withAlpha (0.7f));
            g.drawText ((db > 0 ? "+" : "") + String (db), Rectangle<float> (r.getX() - 24.0f, y - 6.0f, 20.0f, 12.0f), Justification::right, false);
        }

        auto pathFor = [&] (const std::array<float, kPts>& a)
        {
            Path p;
            for (int i = 0; i < kPts; ++i)
            {
                const double f = 20.0 * std::pow (1000.0, (double) i / (kPts - 1));
                const Point<float> pt (xOf (f), yOf (a[(size_t) i]));
                if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt);
            }
            return p;
        };

        // mikrofony
        for (int s = kNumSlots - 1; s >= 0; --s)
        {
            if (alpha[(size_t) s] < 0.02f) continue;
            const auto col = slotColour (s);
            auto p = pathFor (shown[(size_t) s]);
            g.setColour (col.withAlpha (0.18f * alpha[(size_t) s]));
            g.strokePath (p, PathStrokeType (5.0f, PathStrokeType::curved, PathStrokeType::rounded));
            g.setColour (col.withAlpha (0.85f * alpha[(size_t) s]));
            g.strokePath (p, PathStrokeType (1.6f, PathStrokeType::curved, PathStrokeType::rounded));
        }
        // suma całego toru (gradient tęczowy pod krzywą)
        if (alpha[kNumSlots] > 0.02f)
        {
            auto p = pathFor (shown[kNumSlots]);
            Path fill (p);
            fill.lineTo (r.getRight(), yOf (dbBot)); fill.lineTo (r.getX(), yOf (dbBot)); fill.closeSubPath();
            ColourGradient cg (Pal::scale (0.05f).withAlpha (0.22f * alpha[kNumSlots]), r.getX(), 0.0f, Pal::scale (0.95f).withAlpha (0.22f * alpha[kNumSlots]), r.getRight(), 0.0f, false);
            cg.addColour (0.5, Pal::scale (0.5f).withAlpha (0.22f * alpha[kNumSlots]));
            g.setGradientFill (cg);
            g.fillPath (fill);
            g.setColour (Colours::white.withAlpha (0.25f * alpha[kNumSlots]));
            g.strokePath (p, PathStrokeType (6.0f, PathStrokeType::curved, PathStrokeType::rounded));
            g.setColour (Pal::goldHi.withAlpha (alpha[kNumSlots]));
            g.strokePath (p, PathStrokeType (2.4f, PathStrokeType::curved, PathStrokeType::rounded));
        }

        // legenda
        {
            auto lg = r.withHeight (14.0f).translated (0.0f, 2.0f);
            g.setFont (uiFont (10.0f, true));
            float x = lg.getRight();
            auto item = [&] (const String& t, Colour c)
            {
                const float w = GlyphArrangement::getStringWidth (uiFont (10.0f, true), t) + 18.0f;
                x -= w;
                g.setColour (c); g.fillEllipse (x, lg.getCentreY() - 3.5f, 7.0f, 7.0f);
                g.setColour (Pal::text.withAlpha (0.9f)); g.drawText (t, Rectangle<float> (x + 10.0f, lg.getY(), w - 10.0f, lg.getHeight()), Justification::left, false);
            };
            item (PL ("cały tor"), Pal::goldHi);
            for (int s = kNumSlots - 1; s >= 0; --s)
                if (alpha[(size_t) s] > 0.5f)
                    item (micModels()[(size_t) jlimit (0, numMics() - 1, (int) ctx.proc.getValue (sp (s, sModel)))].name, slotColour (s));
        }

        // linia pomocy
        g.setColour (Colours::black.withAlpha (0.55f));
        g.fillRoundedRectangle (helpR, 4.0f);
        g.setFont (uiFont (10.5f));
        g.setColour (Pal::gold);
        g.drawText (help, helpR.reduced (8.0f, 0.0f), Justification::centredLeft, true);
    }
}
