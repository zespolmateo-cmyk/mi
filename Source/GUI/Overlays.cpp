#include "Overlays.h"
#include "PluginProcessor.h"

namespace mmm
{
    using namespace juce;

    // =============================================================================================
    MicBrowser::MicBrowser (UIContext& c, MicImageLoader& l) : ctx (c), loader (l)
    {
        for (int i = -1; i < (int) kNumCategories; ++i)
        {
            auto* b = tabs.add (new TextButton (categoryNameUpper (i)));
            b->setClickingTogglesState (true);
            b->setRadioGroupId (77);
            b->getProperties().set ("noLed", true);
            b->onClick = [this, i] { category = i; rebuild(); };
            addAndMakeVisible (b);
        }
        tabs[0]->setToggleState (true, dontSendNotification);
        closeB.onClick = [this] { close(); };
        okB.setButtonText (PL ("WYBIERZ"));
        okB.onClick = [this] { close(); };
        addAndMakeVisible (closeB);
        addAndMakeVisible (okB);
        view.setViewedComponent (&tiles, false);
        view.setScrollBarsShown (true, false);
        view.setScrollBarThickness (10);
        addAndMakeVisible (view);
        setWantsKeyboardFocus (true);
        ctx.addAnimated (this);
    }

    MicBrowser::~MicBrowser() { ctx.removeAnimated (this); }

    int MicBrowser::current() const
    {
        return slot < 0 ? (int) ctx.proc.getValue (pSource) : (int) ctx.proc.getValue (sp (slot, sModel));
    }

    String MicBrowser::titleText() const
    {
        return slot < 0 ? PL ("MIKROFON ŹRÓDŁOWY - czym nagrano ślad?") : PL ("WYBIERZ MIKROFON  ·  MIC ") + String (slot + 1);
    }

    void MicBrowser::open (int s)
    {
        slot = s;
        for (auto* t : tabs) t->setVisible (slot >= 0);
        if (slot >= 0)
        {
            // zakładka kategorii bieżącego mikrofonu
            category = -1;
            tabs[0]->setToggleState (true, dontSendNotification);
        }
        rebuild();
        closing = false;
        setVisible (true);
        toFront (true);
        grabKeyboardFocus();
        // przewiń do bieżącego
        const int cur = current();
        for (size_t i = 0; i < items.size(); ++i)
            if (items[i] == cur) view.setViewPosition (0, jmax (0, tiles.tileBounds ((int) i).getY() - 20));
    }

    void MicBrowser::close() { closing = true; }

    void MicBrowser::rebuild()
    {
        items.clear();
        if (slot < 0) for (int i = 0; i < (int) sourceMics().size(); ++i) items.push_back (i);
        else for (int i = 0; i < numMics(); ++i) if (category < 0 || micModels()[(size_t) i].cat == category) items.push_back (i);
        const int rows = ((int) items.size() + cols - 1) / cols;
        tiles.setSize (cols * tileW, rows * tileH + 8);
        hovered = -1;
        repaint();
        tiles.repaint();
    }

    void MicBrowser::choose (int item, bool closeAfter)
    {
        if (item < 0) return;
        if (slot < 0) ctx.proc.setValue (pSource, (float) item);
        else ctx.proc.setValue (sp (slot, sModel), (float) item);
        tiles.repaint(); repaint();
        if (closeAfter) close();
    }

    void MicBrowser::resized()
    {
        panel = getLocalBounds().reduced (70, 56);
        auto r = panel.reduced (16, 12);
        auto top = r.removeFromTop (34);
        closeB.setBounds (top.removeFromRight (34));
        r.removeFromTop (6);
        auto tabRow = r.removeFromTop (30);
        const int tw = tabRow.getWidth() * 62 / 100 / jmax (1, tabs.size());
        for (auto* t : tabs) t->setBounds (tabRow.removeFromLeft (tw).reduced (2, 0));
        r.removeFromTop (10);
        info = r.removeFromRight (r.getWidth() - cols * tileW - 22);
        view.setBounds (r.withWidth (cols * tileW + 14));
        okB.setBounds (info.removeFromBottom (40).reduced (40, 2));
    }

    void MicBrowser::tick (float dt)
    {
        if (! isVisible()) return;
        const float t = closing ? 0.0f : 1.0f;
        fade += (t - fade) * jmin (1.0f, dt * 12.0f);
        if (closing && fade < 0.02f) { setVisible (false); fade = 0.0f; closing = false; return; }
        setAlpha (jlimit (0.0f, 1.0f, fade));
        repaint (info);
    }

    void MicBrowser::mouseDown (const MouseEvent& e)
    {
        if (! panel.contains (e.getPosition())) close();
    }

    bool MicBrowser::keyPressed (const KeyPress& k)
    {
        if (k == KeyPress::escapeKey || k == KeyPress::returnKey) { close(); return true; }
        int pos = -1;
        const int cur = current();
        for (size_t i = 0; i < items.size(); ++i) if (items[i] == cur) pos = (int) i;
        int np = pos;
        if (k == KeyPress::leftKey) np = pos - 1;
        else if (k == KeyPress::rightKey) np = pos + 1;
        else if (k == KeyPress::upKey) np = pos - cols;
        else if (k == KeyPress::downKey) np = pos + cols;
        else return false;
        np = jlimit (0, (int) items.size() - 1, np);
        choose (items[(size_t) np], false);
        return true;
    }

    void MicBrowser::paint (Graphics& g)
    {
        g.fillAll (Colours::black.withAlpha (0.72f));
        auto p = panel.toFloat();
        g.setColour (Colours::black.withAlpha (0.6f));
        g.fillRoundedRectangle (p.translated (0.0f, 6.0f), 14.0f);
        ColourGradient bg (Colour (0xff23201f), p.getX(), p.getY(), Colour (0xff0e0d0f), p.getX(), p.getBottom(), false);
        g.setGradientFill (bg);
        g.fillRoundedRectangle (p, 14.0f);
        // ciepła poświata studia
        ColourGradient warm (Colour (0x33ff9d3c), p.getCentreX(), p.getY(), Colour (0x00ff9d3c), p.getCentreX(), p.getCentreY(), false);
        g.setGradientFill (warm);
        g.fillRoundedRectangle (p, 14.0f);
        g.setColour (Pal::gold.withAlpha (0.5f));
        g.drawRoundedRectangle (p.reduced (0.5f), 14.0f, 1.2f);
        drawMBadge (g, { p.getX() + 34.0f, p.getY() + 29.0f }, 30.0f, true);
        drawEngraved (g, titleText(), Rectangle<float> (p.getX() + 58.0f, p.getY() + 12.0f, p.getWidth() - 140.0f, 34.0f), 17.0f, Justification::centredLeft, true, Pal::text);

        // panel informacji
        auto ir = info.toFloat();
        drawScreen (g, ir, 10.0f);
        const int item = hovered >= 0 ? hovered : current();
        const auto col = slot >= 0 ? slotColour (slot) : Pal::gold;
        if (item >= 0)
        {
            auto r = ir.reduced (12.0f);
            const bool src = slot < 0;
            const int shape = src ? sourceMics()[(size_t) item].shape : item;
            auto imgArea = r.removeFromTop (r.getHeight() * 0.5f);
            const float sc = Component::getApproximateScaleFactorForComponent (this);
            auto img = loader.get (shape, roundToInt (imgArea.getHeight() * sc), imgArea.getWidth() * 0.9f * sc, this);
            ColourGradient spot (col.withAlpha (0.22f), imgArea.getCentreX(), imgArea.getY(), col.withAlpha (0.0f), imgArea.getCentreX(), imgArea.getBottom(), false);
            g.setGradientFill (spot);
            g.fillRect (imgArea.withSizeKeepingCentre (imgArea.getWidth() * 0.7f, imgArea.getHeight()));
            if (img.isValid())
            {
                const float w = (float) img.getWidth() / sc, h = (float) img.getHeight() / sc;
                g.drawImage (img, Rectangle<float> (imgArea.getCentreX() - w * 0.5f, imgArea.getBottom() - h, w, h));
            }
            r.removeFromTop (8.0f);
            if (src)
            {
                const auto& s = sourceMics()[(size_t) item];
                drawLcd (g, r.removeFromTop (30.0f).reduced (10.0f, 0.0f), PL (s.name), Pal::lcd, 14.0f);
                r.removeFromTop (8.0f);
                AttributedString as;
                as.append (PL (s.desc) + "\n\n", uiFont (13.0f), Pal::text);
                as.append (PL ("Wtyczka kompensuje typową barwę tego typu mikrofonu, zanim nałoży charakterystykę wybranych modeli. Siłę korekty ustawisz pokrętłem KOREKTA."), uiFont (12.0f), Pal::textDim);
                TextLayout tl; tl.createLayout (as, r.getWidth());
                tl.draw (g, r);
            }
            else
            {
                const auto& m = micModels()[(size_t) item];
                drawLcd (g, r.removeFromTop (30.0f).reduced (10.0f, 0.0f), m.name, col.interpolatedWith (Pal::lcd, 0.35f), 17.0f);
                r.removeFromTop (6.0f);
                AttributedString as;
                as.append (PL (m.type) + PL ("  ·  ") + patternName (m.pattern) + "\n\n", uiFont (14.0f, true), col.interpolatedWith (Pal::goldHi, 0.5f));
                as.append (PL (m.desc) + "\n\n", uiFont (14.5f), Pal::text);
                as.append (PL ("Zastosowanie: ") + PL (m.useFor) + "\n\n", uiFont (14.0f, true), Pal::goldHi);
                as.append (PL ("Filtr: Off / ") + String (m.filters[0].label) + " / " + m.filters[1].label + " / " + m.filters[2].label, uiFont (13.0f), Pal::textDim);
                as.setWordWrap (AttributedString::byWord);
                TextLayout tl; tl.createLayout (as, r.getWidth());
                tl.draw (g, r);
            }
        }
    }

    Rectangle<int> MicBrowser::Tiles::tileBounds (int pos) const
    {
        return { (pos % cols) * tileW, 4 + (pos / cols) * tileH, tileW, tileH };
    }

    int MicBrowser::Tiles::itemAt (Point<int> p) const
    {
        for (size_t i = 0; i < owner.items.size(); ++i)
            if (tileBounds ((int) i).contains (p)) return (int) i;
        return -1;
    }

    void MicBrowser::Tiles::mouseMove (const MouseEvent& e)
    {
        const int pos = itemAt (e.getPosition());
        const int it = pos >= 0 ? owner.items[(size_t) pos] : -1;
        if (it != owner.hovered) { owner.hovered = it; repaint(); owner.repaint (owner.info); }
    }

    void MicBrowser::Tiles::mouseDown (const MouseEvent& e)
    {
        const int pos = itemAt (e.getPosition());
        if (pos >= 0) owner.choose (owner.items[(size_t) pos], false);
    }

    void MicBrowser::Tiles::mouseDoubleClick (const MouseEvent& e)
    {
        const int pos = itemAt (e.getPosition());
        if (pos >= 0) owner.choose (owner.items[(size_t) pos], true);
    }

    void MicBrowser::Tiles::paint (Graphics& g)
    {
        const int cur = owner.current();
        const auto col = owner.slot >= 0 ? slotColour (owner.slot) : Pal::gold;
        const float sc = Component::getApproximateScaleFactorForComponent (this);
        const auto clip = g.getClipBounds();
        for (size_t i = 0; i < owner.items.size(); ++i)
        {
            const auto tb = tileBounds ((int) i);
            if (! tb.intersects (clip)) continue;
            const int it = owner.items[i];
            const bool sel = it == cur, hov = it == owner.hovered;
            auto r = tb.toFloat().reduced (6.0f);
            if (sel || hov)
            {
                g.setColour ((sel ? col : Colours::white).withAlpha (sel ? 0.16f : 0.07f));
                g.fillRoundedRectangle (r, 10.0f);
                g.setColour ((sel ? col : Colours::white).withAlpha (sel ? 0.9f : 0.25f));
                g.drawRoundedRectangle (r, 10.0f, sel ? 2.0f : 1.0f);
            }
            auto label = r.removeFromBottom (34.0f);
            auto ia = r.reduced (6.0f, 6.0f).translated (0.0f, hov ? -3.0f : 0.0f);
            const int shape = owner.slot < 0 ? sourceMics()[(size_t) it].shape : it;
            auto img = owner.loader.get (shape, roundToInt (ia.getHeight() * sc), ia.getWidth() * sc, this);
            if (img.isValid())
            {
                const float w = (float) img.getWidth() / sc, h = (float) img.getHeight() / sc;
                g.drawImage (img, Rectangle<float> (ia.getCentreX() - w * 0.5f, ia.getBottom() - h, w, h));
            }
            else
            {
                g.setColour (Colours::white.withAlpha (0.05f));
                g.fillRoundedRectangle (ia.withSizeKeepingCentre (ia.getWidth() * 0.3f, ia.getHeight() * 0.8f), 8.0f);
            }
            const String name = owner.slot < 0 ? PL (sourceMics()[(size_t) it].name) : String (micModels()[(size_t) it].name);
            g.setFont (uiFont (owner.slot < 0 ? 11.0f : 14.0f, true));
            g.setColour (sel ? col.interpolatedWith (Colours::white, 0.3f) : Pal::text);
            g.drawFittedText (name, label.toNearestInt(), Justification::centred, 2, 0.8f);
        }
    }

    // =============================================================================================
    AIPanel::AIPanel (UIContext& c) : ctx (c)
    {
        const auto tn = MicAI::targets(), cn = MicAI::characters();
        for (int i = 0; i < tn.size(); ++i)
        {
            auto* b = targetB.add (new TextButton (tn[i]));
            b->setClickingTogglesState (true); b->setRadioGroupId (501); b->getProperties().set ("noLed", true);
            b->onClick = [this, i] { target = i; };
            addAndMakeVisible (b);
        }
        for (int i = 0; i < cn.size(); ++i)
        {
            auto* b = charB.add (new TextButton (cn[i]));
            b->setClickingTogglesState (true); b->setRadioGroupId (502); b->getProperties().set ("noLed", true);
            b->onClick = [this, i] { character = i; };
            addAndMakeVisible (b);
        }
        targetB[0]->setToggleState (true, dontSendNotification);
        charB[0]->setToggleState (true, dontSendNotification);
        listenB.setButtonText (PL ("SŁUCHAJ I DOBIERZ"));
        listenB.onClick = [this] { start(); };
        undoB.setButtonText (PL ("COFNIJ AI"));
        undoB.onClick = [this] { ctx.proc.undoAI(); undoB.setEnabled (false); };
        closeB.setButtonText (PL ("ZAMKNIJ"));
        closeB.onClick = [this] { setVisible (false); if (state == listening) ctx.proc.analyzer.cancel(); state = idle; };
        for (auto* b : { &listenB, &undoB, &closeB }) addAndMakeVisible (b);
        result.setMultiLine (true);
        result.setReadOnly (true);
        result.setCaretVisible (false);
        result.setFont (uiFont (15.0f));
        addAndMakeVisible (result);
        ctx.addAnimated (this);
    }

    AIPanel::~AIPanel() { ctx.removeAnimated (this); }

    void AIPanel::open()
    {
        state = idle;
        result.setText (PL ("1. Wybierz, co nagrywasz, i jaki charakter chcesz uzyskać.\n2. Uruchom odtwarzanie śladu i kliknij SŁUCHAJ I DOBIERZ.\n3. AI posłucha ok. 6 s, przeanalizuje widmo i dynamikę, przeszuka wszystkie modele, bliskość, oś i filtry, a potem dobierze mikrofon (lub dwa do zmieszania), preamp, kompresję i pasmo AIR."), false);
        undoB.setEnabled (ctx.proc.canUndoAI());
        setVisible (true);
        toFront (true);
    }

    void AIPanel::start()
    {
        if (state == listening || state == thinking) return;
        ctx.proc.analyzer.start();
        state = listening;
        result.setText (PL ("Słucham... odtwórz ślad w DAW."), false);
    }

    void AIPanel::resized()
    {
        panel = getLocalBounds().withSizeKeepingCentre (760, 560);
        auto r = panel.reduced (20, 16);
        r.removeFromTop (44);
        auto tg = r.removeFromTop (86);
        const int cw = tg.getWidth() / 4, rh = tg.getHeight() / 3;
        for (int i = 0; i < targetB.size(); ++i) targetB[i]->setBounds (Rectangle<int> (tg.getX() + (i % 4) * cw, tg.getY() + (i / 4) * rh, cw, rh).reduced (2));
        r.removeFromTop (26);
        auto cg = r.removeFromTop (30);
        const int ccw = cg.getWidth() / jmax (1, charB.size());
        for (int i = 0; i < charB.size(); ++i) charB[i]->setBounds (cg.getX() + i * ccw + 2, cg.getY(), ccw - 4, cg.getHeight());
        r.removeFromTop (10);
        auto br = r.removeFromBottom (36);
        closeB.setBounds (br.removeFromRight (120).reduced (2));
        undoB.setBounds (br.removeFromRight (120).reduced (2));
        listenB.setBounds (br.removeFromLeft (220).reduced (2));
        r.removeFromBottom (8);
        vis = r.removeFromTop (56);
        r.removeFromTop (8);
        result.setBounds (r);
    }

    void AIPanel::tick (float dt)
    {
        if (! isVisible()) return;
        fade = jmin (1.0f, fade + dt * 6.0f);
        auto& an = ctx.proc.analyzer;
        if (state == listening)
        {
            prog = an.getProgress() * 0.5f;
            if (an.hasResult())
            {
                ctx.proc.launchAI (an.takeResult(), target, character);
                state = thinking;
                result.setText (PL ("Analizuję widmo i przeszukuję mikrofony..."), false);
            }
        }
        else if (state == thinking)
        {
            prog = 0.5f + 0.5f * ctx.proc.getAIProgress();
            MicAI::Suggestion s;
            if (ctx.proc.takeAISuggestion (s))
            {
                state = done;
                prog = 1.0f;
                if (s.ok) { ctx.proc.applyAI (s); undoB.setEnabled (true); }
                result.setText (s.explanation, false);
            }
        }
        // słupki widma (animacja słuchania)
        const float lvl = jmax (ctx.proc.engine.inPeak[0].load(), ctx.proc.engine.inPeak[1].load());
        for (size_t i = 0; i < bars.size(); ++i)
        {
            const float tgt = state == listening ? jlimit (0.05f, 1.0f, (Decibels::gainToDecibels (lvl, -60.0f) + 60.0f) / 60.0f * (0.4f + 0.6f * std::abs (std::sin (ctx.time * (2.0f + (float) i * 0.37f) + (float) i)))) : 0.08f + 0.05f * std::sin (ctx.time * 2.0f + (float) i * 0.5f);
            bars[i] += (tgt - bars[i]) * jmin (1.0f, dt * 10.0f);
        }
        repaint (vis);
        if (state == thinking || state == listening) repaint (panel);
    }

    void AIPanel::paint (Graphics& g)
    {
        g.fillAll (Colours::black.withAlpha (0.7f));
        auto p = panel.toFloat();
        g.setColour (Colours::black.withAlpha (0.6f));
        g.fillRoundedRectangle (p.translated (0.0f, 6.0f), 14.0f);
        ColourGradient bg (Colour (0xff272d3a), p.getX(), p.getY(), Colour (0xff10131a), p.getX(), p.getBottom(), false);
        g.setGradientFill (bg);
        g.fillRoundedRectangle (p, 14.0f);
        g.setColour (Pal::scale (0.15f).withAlpha (0.6f));
        g.drawRoundedRectangle (p.reduced (0.5f), 14.0f, 1.5f);
        drawMLogo (g, Rectangle<float> (p.getX() + 16.0f, p.getY() + 10.0f, 36.0f, 36.0f), std::fmod (ctx.time * 0.3f, 1.0f));
        drawEngraved (g, PL ("AI DOBÓR MIKROFONU  ·  sztuczna inteligencja"), Rectangle<float> (p.getX() + 62.0f, p.getY() + 14.0f, p.getWidth() - 80.0f, 28.0f), 16.0f, Justification::centredLeft, true, Pal::text);
        drawEngraved (g, PL ("CO NAGRYWASZ?"), Rectangle<float> ((float) panel.getX() + 22.0f, (float) targetB[0]->getY() - 16.0f, 300.0f, 14.0f), 11.0f, Justification::centredLeft, true, Pal::gold);
        drawEngraved (g, PL ("CHARAKTER"), Rectangle<float> ((float) panel.getX() + 22.0f, (float) charB[0]->getY() - 16.0f, 300.0f, 14.0f), 11.0f, Justification::centredLeft, true, Pal::gold);

        auto v = vis.toFloat();
        drawScreen (g, v, 8.0f);
        auto bars2 = v.reduced (10.0f, 8.0f);
        const float bw = bars2.getWidth() / (float) bars.size();
        for (size_t i = 0; i < bars.size(); ++i)
        {
            const float h = bars2.getHeight() * bars[i];
            g.setColour (Pal::scale ((float) i / (float) bars.size()).withAlpha (0.85f));
            g.fillRoundedRectangle (bars2.getX() + (float) i * bw + 1.0f, bars2.getBottom() - h, bw - 2.0f, h, 2.0f);
        }
        // pasek postępu
        auto pr = v.removeFromBottom (4.0f).reduced (10.0f, 0.0f);
        g.setColour (Colours::white.withAlpha (0.1f)); g.fillRect (pr);
        g.setColour (Pal::gold); g.fillRect (pr.withWidth (pr.getWidth() * prog));
        const String st = state == listening ? PL ("SŁUCHAM") : state == thinking ? PL ("MYŚLĘ") : state == done ? PL ("GOTOWE") : PL ("GOTOWY");
        drawEngraved (g, st, v.reduced (12.0f, 4.0f), 11.0f, Justification::topRight, true, Pal::goldHi);
    }
}
