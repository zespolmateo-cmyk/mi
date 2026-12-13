#include "Rack.h"
#include "PluginProcessor.h"
#include "MicRenderer.h"
#include "DSP/Preamp.h"

namespace mmm
{
    using namespace juce;

    namespace
    {
        void drawFaceplate (Graphics& g, Rectangle<float> r, Colour face, Colour dark)
        {
            g.setColour (Colours::black.withAlpha (0.55f));
            g.fillRoundedRectangle (r.translated (2.0f, 3.0f), 4.0f);
            ColourGradient bg (face.brighter (0.12f), r.getX(), r.getY(), dark, r.getRight(), r.getBottom(), false);
            bg.addColour (0.5, face);
            g.setGradientFill (bg);
            g.fillRoundedRectangle (r, 4.0f);
            // szczotkowanie
            Random rng (5);
            for (int i = 0; i < 180; ++i)
            {
                const float y = r.getY() + rng.nextFloat() * r.getHeight();
                g.setColour ((rng.nextBool() ? Colours::white : Colours::black).withAlpha (0.02f + rng.nextFloat() * 0.03f));
                g.drawHorizontalLine ((int) y, r.getX(), r.getRight());
            }
            ColourGradient sheen (Colours::white.withAlpha (0.14f), r.getX(), r.getY(), Colours::white.withAlpha (0.0f), r.getX() + r.getWidth() * 0.7f, r.getY() + r.getHeight() * 0.3f, false);
            g.setGradientFill (sheen);
            g.fillRoundedRectangle (r, 4.0f);
            g.setColour (Colours::white.withAlpha (0.2f));
            g.drawLine (r.getX() + 3.0f, r.getY() + 1.0f, r.getRight() - 3.0f, r.getY() + 1.0f, 1.0f);
            g.setColour (Colours::black.withAlpha (0.7f));
            g.drawRoundedRectangle (r.reduced (0.5f), 4.0f, 1.0f);
            // śruby montażowe
            for (float yy : { r.getY() + 9.0f, r.getBottom() - 9.0f })
            {
                drawScrew (g, { r.getCentreX(), yy }, 4.2f, 0.4f + yy * 0.01f);
            }
        }
    }

    // =============================================================================================
    PreampModule::PreampModule (UIContext& c)
        : ctx (c), prevB (PL ("◀")), nextB (PL ("▶")),
          vu (c, [this] { return ctx.proc.engine.vuRms.load (std::memory_order_relaxed) * ctx.proc.engine.preOnAmount.load(); }),
          gain (c, pPreGain, "GAIN", ScaleKnob::ColourCap, Colour (0xffc0262d)),
          trim (c, pPreTrim, "TRIM"), color (c, pPreColor, "CHARAKTER"), comp (c, pPreComp, "KOMP"),
          hpf (c, pPreHpf, { "Off", "50", "80", "160" }, Pal::ledAmber),
          phase (c, pPrePhase, PL ("Ø"), Pal::ledAmber), pad (c, pPrePad, "PAD", Pal::ledRed),
          connect (c, pPreOn, PL ("PODŁĄCZ"), Pal::ledGreen),
          imp (c, pPreImp, "", Pal::ledAmber), air (c, pPreAir, "AIR", Pal::ledAmber)
    {
        for (auto* b : { &prevB, &nextB }) { b->getProperties().set ("noLed", true); addAndMakeVisible (b); }
        prevB.onClick = [this] { ctx.proc.setValue (pPreModel, (float) (((int) ctx.proc.getValue (pPreModel) + numPreamps() - 1) % numPreamps())); };
        nextB.onClick = [this] { ctx.proc.setValue (pPreModel, (float) (((int) ctx.proc.getValue (pPreModel) + 1) % numPreamps())); };
        addAndMakeVisible (vu);
        for (auto* k : { &gain, &trim, &color, &comp }) addAndMakeVisible (k);
        gain.setScaleNumbers ({ "20", "30", "40", "50", "60", "70" });
        gain.setTicks (11);
        gain.setValueOverride ([this] { return preampGainLabel (ctx.proc.getValue (pPreGain)); });
        trim.setBipolar (true);
        for (auto* b : std::initializer_list<Component*> { &hpf, &phase, &pad, &connect, &imp, &air }) addAndMakeVisible (b);
        setHelp (gain, PL ("GAIN preampu (skala 20-70 dB): im wyżej, tym więcej koloru i harmonicznych; poziom jest kompensowany automatycznie."));
        setHelp (trim, PL ("TRIM: korekta poziomu wyjściowego preampu (±12 dB)."));
        setHelp (color, PL ("CHARAKTER: ilość barwy i transformatorów modelu. W M-GE = 'feedback' (gruby <-> czysty), w M-Sculpt = Shape 1 / Shape 2."));
        setHelp (comp, PL ("KOMP: jednogałkowy kompresor za preampem (próg, ratio i make-up jednocześnie)."));
        setHelp (hpf, PL ("HPF: filtr dolnozaporowy preampu (18 dB/okt)."));
        setHelp (pad, PL ("PAD -20 dB: mniej wysterowania - czystszy dźwięk przy tym samym GAIN."));
        setHelp (imp, PL ("Impedancja wejścia: Lo-Z przyciemnia i pogrubia mikrofony dynamiczne i wstęgowe, Hi-Z otwiera górę."));
        setHelp (air, PL ("AIR: półka powietrza (Air 1 = 8 kHz, Air 2 = 12 kHz)."));
        setHelp (connect, PL ("PODŁĄCZ / ODŁĄCZ preamp z toru (płynnie, bez trzasków)."));
        setHelp (*this, PL ("Preamp: kliknij nazwę, aby wybrać model z listy."));
        ctx.addAnimated (this);
    }

    PreampModule::~PreampModule() { ctx.removeAnimated (this); }

    void PreampModule::tick (float dt)
    {
        const bool on = ctx.proc.getValue (pPreOn) > 0.5f;
        if (on != lastOn) { lastOn = on; repaint(); }
        const int m = (int) ctx.proc.getValue (pPreModel);
        const auto& pm = preampModels()[(size_t) jlimit (0, numPreamps() - 1, m)];
        const float k = model < 0 ? 1.0f : jmin (1.0f, dt * 6.0f);
        auto lerp = [k] (Colour& c, uint32 t) { c = c.interpolatedWith (Colour (t), k); };
        if (model < 0) { face = Colour (pm.face); faceDark = Colour (pm.faceDark); text = Colour (pm.text); accent = Colour (pm.accent); }
        const auto oldFace = face;
        lerp (face, pm.face); lerp (faceDark, pm.faceDark); lerp (text, pm.text); lerp (accent, pm.accent);
        if (m != model) { model = m; gain.setCap (Colour (pm.knob)); vu.setFace (Colour (0xfff3e7c4)); }
        for (auto* kn : { &gain, &trim, &color, &comp }) { kn->setLabelColour (text); kn->setAccent (accent); }
        const float gr = ctx.proc.engine.preGr.load();
        if (std::abs (gr - grShown) > 0.05f) { grShown += (gr - grShown) * 0.3f; repaint(); }
        if (oldFace != face) repaint();
    }

    void PreampModule::resized()
    {
        auto r = getLocalBounds().reduced (8, 0);
        r.removeFromTop (34);
        auto lcd = r.removeFromTop (26);
        prevB.setBounds (lcd.removeFromLeft (22));
        nextB.setBounds (lcd.removeFromRight (22));
        lcdArea = lcd.toFloat().reduced (2.0f, 0.0f);
        r.removeFromTop (8);
        vu.setBounds (r.removeFromTop (84));
        r.removeFromTop (6);
        gain.setBounds (r.removeFromTop (128).reduced (4, 0));
        auto row = r.removeFromTop (84);
        trim.setBounds (row.removeFromLeft (row.getWidth() / 2));
        color.setBounds (row);
        row = r.removeFromTop (84);
        comp.setBounds (row.removeFromLeft (row.getWidth() / 2));
        r.removeFromTop (16);
        hpf.setBounds (r.removeFromTop (24));
        r.removeFromTop (8);
        auto b1 = r.removeFromTop (28);
        phase.setBounds (b1.removeFromLeft (b1.getWidth() / 2).reduced (2, 1));
        pad.setBounds (b1.reduced (2, 1));
        auto b2 = r.removeFromTop (28);
        imp.setBounds (b2.removeFromLeft (b2.getWidth() / 2).reduced (2, 1));
        air.setBounds (b2.reduced (2, 1));
        r.removeFromTop (10);
        connect.setBounds (r.removeFromTop (34).reduced (2, 0));
    }

    void PreampModule::paint (Graphics& g)
    {
        auto r = getLocalBounds().toFloat().reduced (1.0f);
        drawFaceplate (g, r, face, faceDark);
        const auto& pm = preampModels()[(size_t) jlimit (0, numPreamps() - 1, model)];
        drawMBadge (g, { r.getX() + 20.0f, r.getY() + 24.0f }, 20.0f, true);
        drawEngraved (g, "PREAMP", Rectangle<float> (r.getX() + 34.0f, r.getY() + 16.0f, r.getWidth() - 40.0f, 16.0f), 12.0f, Justification::centredLeft, true, text);
        drawLcd (g, lcdArea, pm.name, accent.interpolatedWith (Pal::lcd, 0.4f), 13.0f);
        // etykiety
        drawEngraved (g, "HPF Hz", Rectangle<float> ((float) hpf.getX(), (float) hpf.getY() - 15.0f, (float) hpf.getWidth(), 13.0f), 9.5f, Justification::centred, true, text);
        // miernik redukcji kompresora
        {
            auto gr = Rectangle<float> ((float) comp.getRight() + 6.0f, (float) comp.getY() + 16.0f, r.getRight() - (float) comp.getRight() - 16.0f, (float) comp.getHeight() - 22.0f);
            drawEngraved (g, "GR", gr.removeFromTop (12.0f), 9.0f, Justification::centred, true, text);
            drawScreen (g, gr, 3.0f);
            const int leds = 8;
            for (int i = 0; i < leds; ++i)
            {
                const float db = (float) (i + 1) * 1.5f;
                const auto seg = Rectangle<float> (gr.getX() + 3.0f, gr.getY() + 3.0f + (float) i * (gr.getHeight() - 6.0f) / (float) leds, gr.getWidth() - 6.0f, (gr.getHeight() - 6.0f) / (float) leds - 1.5f);
                g.setColour (Pal::ledAmber.withAlpha (grShown >= db ? 1.0f : 0.12f));
                g.fillRoundedRectangle (seg, 1.0f);
            }
        }
        // opis modelu
        auto desc = Rectangle<float> (r.getX() + 8.0f, (float) connect.getBottom() + 8.0f, r.getWidth() - 16.0f, r.getBottom() - (float) connect.getBottom() - 26.0f);
        if (desc.getHeight() > 20.0f)
        {
            AttributedString as;
            as.append (PL (pm.desc), uiFont (9.5f), text.withAlpha (0.85f));
            as.setJustification (Justification::centredTop);
            TextLayout tl; tl.createLayout (as, desc.getWidth());
            tl.draw (g, desc);
        }
    }

    namespace
    {
        void drawUnplugged (Graphics& g, Rectangle<float> r, float off)
        {
            if (off < 0.02f) return;
            g.setColour (Colours::black.withAlpha (0.38f * off));
            g.fillRoundedRectangle (r, 4.0f);
            Graphics::ScopedSaveState ss (g);
            g.addTransform (AffineTransform::rotation (-0.5f, r.getCentreX(), r.getCentreY()));
            auto band = Rectangle<float> (r.getCentreX() - r.getWidth(), r.getCentreY() - 16.0f, r.getWidth() * 2.0f, 32.0f);
            g.setColour (Colour (0xffd8322c).withAlpha (0.88f * off));
            g.fillRect (band);
            g.setColour (Colours::white.withAlpha (off));
            g.setFont (uiFont (14.0f, true).withExtraKerningFactor (0.1f));
            g.drawText (PL ("ODŁĄCZONY"), band, Justification::centred, false);
        }
    }

    void PreampModule::paintOverChildren (Graphics& g)
    {
        // dioda zasilania
        const float on = ctx.proc.engine.preOnAmount.load();
        drawLed (g, { getWidth() - 14.0f, 24.0f }, 3.5f, Pal::ledGreen, on);
        const float off = 1.0f - (ctx.proc.getValue (pPreOn) > 0.5f ? 1.0f : 0.0f) * 1.0f;
        if (off > 0.0f)
        {
            auto r = getLocalBounds().toFloat().reduced (1.0f);
            drawUnplugged (g, r.withTrimmedBottom (r.getBottom() - (float) connect.getY() + 6.0f), off);
        }
    }

    void PreampModule::mouseDown (const MouseEvent& e)
    {
        if (lcdArea.contains (e.position)) showModelMenu();
    }

    void PreampModule::showModelMenu()
    {
        PopupMenu m;
        m.addSectionHeader (PL ("Model preampu"));
        for (int i = 0; i < numPreamps(); ++i)
            m.addItem (i + 1, String (preampModels()[(size_t) i].name) + "  -  " + PL (preampModels()[(size_t) i].colorName), true, i == model);
        SafePointer<PreampModule> safe (this);
        m.showMenuAsync (PopupMenu::Options().withTargetComponent (this), [safe] (int r)
        {
            if (safe != nullptr && r > 0) safe->ctx.proc.setValue (pPreModel, (float) (r - 1));
        });
    }

    // =============================================================================================
    EqModule::EqModule (UIContext& c)
        : ctx (c),
          airFreq (c, pEqAirFreq, "AIR BAND", ScaleKnob::ColourCap, Colour (0xff2b5f6f)),
          airGain (c, pEqAirGain, "AIR GAIN", ScaleKnob::ColourCap, Colour (0xfff3c623)),
          b2k5 (c, pEq2k5, "2.5 kHz", ScaleKnob::ColourCap, Colour (0xfff07a1e)),
          b650 (c, pEq650, "650 Hz", ScaleKnob::ColourCap, Colour (0xffd8323c)),
          b160 (c, pEq160, "160 Hz", ScaleKnob::ColourCap, Colour (0xff2fae4f)),
          b40 (c, pEq40, "40 Hz", ScaleKnob::ColourCap, Colour (0xff2b8a96)),
          sub (c, pEqSub, "SUB 10 Hz", ScaleKnob::ColourCap, Colour (0xff1c1c1e)),
          connect (c, pEqOn, PL ("PODŁĄCZ"), Pal::ledGreen)
    {
        for (auto* k : { &airFreq, &airGain, &b2k5, &b650, &b160, &b40, &sub })
        {
            k->setLabelColour (Colours::white);
            k->setAccent (Colour (0xffffe27a));
            addAndMakeVisible (k);
        }
        airFreq.setStepLabels ({ "Off", "2.5", "5", "10", "20", "40" });
        for (auto* k : { &b2k5, &b650, &b160, &b40, &sub }) k->setBipolar (true);
        addAndMakeVisible (connect);
        setHelp (airFreq, PL ("AIR BAND: częstotliwość półki powietrza (2.5 - 40 kHz). Jej łagodne zbocze podnosi słyszalną górę - wokal zyskuje oddech."));
        setHelp (airGain, PL ("AIR GAIN: wzmocnienie pasma powietrza (0..15 dB)."));
        setHelp (b2k5, PL ("Półka 2.5 kHz: jasność / obecność."));
        setHelp (b650, PL ("650 Hz: szeroki dzwon - nosowość / ciało."));
        setHelp (b160, PL ("160 Hz: szeroki dzwon - ciepło / zamulenie."));
        setHelp (b40, PL ("40 Hz: szeroki dzwon - fundament basu."));
        setHelp (sub, PL ("SUB 10 Hz: bardzo szeroki dzwon - porządkuje najniższy dół."));
        setHelp (connect, PL ("PODŁĄCZ / ODŁĄCZ moduł EQ AIR."));
        ctx.addAnimated (this);
    }

    EqModule::~EqModule() { ctx.removeAnimated (this); }

    void EqModule::tick (float)
    {
        const bool on = ctx.proc.getValue (pEqOn) > 0.5f;
        if (on != lastOn) { lastOn = on; repaint(); }
        const float o = Decibels::gainToDecibels (jmax (ctx.proc.engine.outPeak[0].load(), ctx.proc.engine.outPeak[1].load()), -60.0f);
        const float s = o > -40.0f ? 1.0f : 0.0f;
        if (std::abs (s - signal) > 0.01f) { signal = s; repaint(); }
    }

    void EqModule::paintOverChildren (Graphics& g)
    {
        if (ctx.proc.getValue (pEqOn) < 0.5f)
        {
            auto r = getLocalBounds().toFloat().reduced (1.0f);
            drawUnplugged (g, r.withTrimmedBottom (r.getBottom() - (float) connect.getY() + 6.0f), 1.0f);
        }
    }

    void EqModule::resized()
    {
        auto r = getLocalBounds().reduced (6, 0);
        r.removeFromTop (52);
        const int rowH = 96;
        auto row = [&] () { return r.removeFromTop (rowH); };
        auto r0 = row(); airFreq.setBounds (r0.removeFromLeft (r0.getWidth() / 2)); airGain.setBounds (r0);
        auto r1 = row(); b2k5.setBounds (r1.removeFromLeft (r1.getWidth() / 2)); b650.setBounds (r1);
        auto r2 = row(); b160.setBounds (r2.removeFromLeft (r2.getWidth() / 2)); b40.setBounds (r2);
        auto r3 = row(); sub.setBounds (r3.withSizeKeepingCentre (r3.getWidth() / 2, r3.getHeight()));
        r.removeFromTop (6);
        connect.setBounds (r.removeFromTop (34).reduced (2, 0));
    }

    void EqModule::paint (Graphics& g)
    {
        auto r = getLocalBounds().toFloat().reduced (1.0f);
        drawFaceplate (g, r, Colour (0xff2f6fd8), Colour (0xff163a86));
        drawMBadge (g, { r.getX() + 20.0f, r.getY() + 26.0f }, 20.0f, true);
        drawEngraved (g, "M-AIR EQ", Rectangle<float> (r.getX() + 34.0f, r.getY() + 18.0f, r.getWidth() - 40.0f, 18.0f), 14.0f, Justification::centredLeft, true, Colours::white);
        drawLed (g, { r.getRight() - 14.0f, r.getY() + 26.0f }, 3.5f, Pal::ledGreen, ctx.proc.engine.eqOnAmount.load());
        auto leds = Rectangle<float> (r.getX() + 10.0f, (float) connect.getBottom() + 18.0f, r.getWidth() - 20.0f, 14.0f);
        drawLed (g, { leds.getX() + 6.0f, leds.getCentreY() }, 3.5f, Pal::ledGreen, signal);
        drawEngraved (g, "SIGNAL", leds.withTrimmedLeft (14.0f), 9.0f, Justification::centredLeft, true, Colours::white);
        auto desc = Rectangle<float> (r.getX() + 8.0f, leds.getBottom() + 10.0f, r.getWidth() - 16.0f, r.getBottom() - leds.getBottom() - 30.0f);
        if (desc.getHeight() > 20.0f)
        {
            AttributedString as;
            as.append (PL ("Szerokie, muzyczne pasma i legendarnie łagodna półka powietrza. Na wokalu spróbuj AIR 20 kHz +4..+6 dB."), uiFont (9.5f), Colours::white.withAlpha (0.85f));
            as.setJustification (Justification::centredTop);
            TextLayout tl; tl.createLayout (as, desc.getWidth());
            tl.draw (g, desc);
        }
    }

    // =============================================================================================
    RackView::RackView (UIContext& c) : ctx (c), pre (c), eq (c)
    {
        addAndMakeVisible (pre);
        addAndMakeVisible (eq);
        setHelp (*this, PL ("Rack 500: preamp i EQ AIR - każdy moduł można podłączyć lub odłączyć."));
        ctx.addAnimated (this);
    }

    RackView::~RackView() { ctx.removeAnimated (this); }

    void RackView::resized()
    {
        auto r = getLocalBounds().reduced (8, 30);
        const int w = (r.getWidth() - 8) / 2;
        slotA = r.removeFromLeft (w + 4);
        r.removeFromLeft (4);
        slotB = r;
        pre.setBounds (slotA);
        eq.setBounds (slotB);
    }

    void RackView::tick (float dt)
    {
        const float pt = ctx.proc.getValue (pPreOn) > 0.5f ? 1.0f : 0.0f, et = ctx.proc.getValue (pEqOn) > 0.5f ? 1.0f : 0.0f;
        const float k = jmin (1.0f, dt * 7.0f);
        bool ch = false;
        if (std::abs (pt - preOn) > 0.002f) { preOn += (pt - preOn) * k; ch = true; }
        if (std::abs (et - eqOn) > 0.002f) { eqOn += (et - eqOn) * k; ch = true; }
        if (ch)
        {
            // moduł "wysuwa się" z obudowy po odłączeniu
            pre.setTransform (AffineTransform::translation (0.0f, (1.0f - preOn) * 26.0f));
            pre.setAlpha (0.8f + 0.2f * preOn);
            eq.setTransform (AffineTransform::translation (0.0f, (1.0f - eqOn) * 26.0f));
            eq.setAlpha (0.8f + 0.2f * eqOn);
            repaint();
        }
    }

    void RackView::paint (Graphics& g)
    {
        auto r = getLocalBounds().toFloat();
        // obudowa
        g.setColour (Colours::black.withAlpha (0.5f));
        g.fillRoundedRectangle (r.translated (0.0f, 3.0f), 10.0f);
        ColourGradient bg (Colour (0xff3a3e47), r.getX(), r.getY(), Colour (0xff15171c), r.getRight(), r.getBottom(), false);
        g.setGradientFill (bg);
        g.fillRoundedRectangle (r, 10.0f);
        g.setColour (Colours::black.withAlpha (0.8f));
        g.drawRoundedRectangle (r.reduced (0.5f), 10.0f, 1.2f);
        drawEngraved (g, PL ("MATEO 500 RACK"), r.withHeight (26.0f).reduced (24.0f, 4.0f), 12.0f, Justification::centredLeft, true, Pal::gold);
        drawLed (g, { r.getRight() - 16.0f, r.getY() + 14.0f }, 3.5f, Pal::ledGreen, 1.0f);
        drawEngraved (g, "POWER", Rectangle<float> (r.getRight() - 72.0f, r.getY() + 6.0f, 50.0f, 16.0f), 9.0f, Justification::centredRight, true, Pal::textDim);
        // puste gniazda (widoczne po odłączeniu modułu)
        for (auto s : { slotA, slotB })
        {
            auto sr = s.toFloat();
            ColourGradient cav (Colour (0xff070809), sr.getX(), sr.getY(), Colour (0xff181a1f), sr.getRight(), sr.getY(), false);
            g.setGradientFill (cav);
            g.fillRoundedRectangle (sr, 4.0f);
            // szyny
            g.setColour (Colour (0xff4a4e57));
            g.fillRect (sr.getX() - 3.0f, sr.getY() - 6.0f, sr.getWidth() + 6.0f, 3.0f);
            g.fillRect (sr.getX() - 3.0f, sr.getBottom() + 3.0f, sr.getWidth() + 6.0f, 3.0f);
            // złącze krawędziowe
            auto con = Rectangle<float> (sr.getCentreX() - 22.0f, sr.getBottom() - 40.0f, 44.0f, 16.0f);
            g.setColour (Colour (0xff1f6b2e)); g.fillRoundedRectangle (con, 2.0f);
            g.setColour (Colour (0xffd8b04a));
            for (int i = 0; i < 8; ++i) g.fillRect (con.getX() + 3.0f + (float) i * 5.0f, con.getY() + 3.0f, 3.0f, 10.0f);
        }
        for (float x : { r.getX() + 10.0f, r.getRight() - 10.0f })
            for (float y : { r.getY() + 12.0f, r.getBottom() - 12.0f })
                drawScrew (g, { x, y }, 4.5f, x * 0.02f);
    }
}
