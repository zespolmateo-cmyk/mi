#include "Stage.h"
#include "PluginProcessor.h"

namespace mmm
{
    using namespace juce;

    namespace
    {
        float easeOut (float t) { t = jlimit (0.0f, 1.0f, t); return 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t); }
        float easeIn (float t)  { t = jlimit (0.0f, 1.0f, t); return t * t; }

        bool audible (const MateoMicModelerAudioProcessor& p, int s)
        {
            const int count = (int) p.getValue (pMicCount) + 1;
            if (s >= count || p.getValue (sp (s, sOn)) < 0.5f) return false;
            bool anySolo = false;
            for (int i = 0; i < count; ++i) if (p.getValue (sp (i, sOn)) > 0.5f && p.getValue (sp (i, sSolo)) > 0.5f) anySolo = true;
            return ! anySolo || p.getValue (sp (s, sSolo)) > 0.5f;
        }

        void styleArrow (TextButton& b)
        {
            b.getProperties().set ("noLed", true);
            b.setWantsKeyboardFocus (false);
        }
    }

    // =============================================================================================
    Image MicImageLoader::get (int shape, int h, float w, Component* comp)
    {
        if (MicRenderer::isCached (shape, h, w)) return MicRenderer::cached (shape, h, w);
        const int64 key = ((int64) shape << 40) | ((int64) h << 20) | (int64) roundToInt (w);
        {
            const ScopedLock sl (lock);
            if (pending.count (key) > 0) return {};
            pending.insert (key);
        }
        Component::SafePointer<Component> safe (comp);
        pool.addJob ([this, shape, h, w, key, safe]
        {
            MicRenderer::cached (shape, h, w);
            { const ScopedLock sl (lock); pending.erase (key); }
            MessageManager::callAsync ([safe] { if (safe != nullptr) safe->repaint(); });
        });
        return {};
    }

    // =============================================================================================
    MicSlotView::MicSlotView (UIContext& c, MicImageLoader& l, int s)
        : ctx (c), loader (l), slot (s),
          prevB (PL ("◀")), nextB (PL ("▶")),
          onB (c, sp (s, sOn), "ON"), soloB (c, sp (s, sSolo), "SOLO", Pal::ledAmber)
    {
        for (auto* b : { &prevB, &nextB }) { styleArrow (*b); addAndMakeVisible (b); }
        addAndMakeVisible (onB);
        addAndMakeVisible (soloB);
        prevB.onClick = [this] { step (-1); };
        nextB.onClick = [this] { step (1); };
        setHelp (prevB, PL ("Poprzedni model mikrofonu"));
        setHelp (nextB, PL ("Następny model mikrofonu"));
        setHelp (onB, PL ("Włącz / wyłącz ten mikrofon"));
        setHelp (soloB, PL ("Solo: słuchaj tylko tego mikrofonu"));
        setHelp (*this, PL ("Kliknij mikrofon, aby wybrać model z kolekcji (kółko myszy = następny / poprzedni)."));
        ctx.proc.param (sp (slot, sModel))->addListener (this);
        ctx.addAnimated (this);
    }

    MicSlotView::~MicSlotView()
    {
        ctx.removeAnimated (this);
        ctx.proc.param (sp (slot, sModel))->removeListener (this);
    }

    void MicSlotView::step (int d)
    {
        const int n = numMics();
        const int cur = (int) ctx.proc.getValue (sp (slot, sModel));
        ctx.proc.setValue (sp (slot, sModel), (float) ((cur + d + n) % n));
    }

    Rectangle<float> MicSlotView::micArea() const
    {
        return getLocalBounds().toFloat().withTrimmedTop (30.0f).withTrimmedBottom (64.0f).reduced (6.0f, 0.0f);
    }

    void MicSlotView::resized()
    {
        auto r = getLocalBounds();
        auto head = r.removeFromTop (26).reduced (4, 3);
        soloB.setBounds (head.removeFromRight (50));
        head.removeFromRight (4);
        onB.setBounds (head.removeFromRight (44));
        auto plate = getLocalBounds().removeFromBottom (60).removeFromTop (30).reduced (4, 2);
        prevB.setBounds (plate.removeFromLeft (26));
        nextB.setBounds (plate.removeFromRight (26));
    }

    void MicSlotView::tick (float dt)
    {
        bool rp = false;
        const int model = (int) ctx.proc.getValue (sp (slot, sModel));
        if (model != shownModel)
        {
            if (shownModel >= 0) { oldModel = shownModel; oldImg = lastImg; trans = 0.0f; }
            shownModel = model;
            lastImg = {};
            rp = true;
        }
        if (trans < 1.0f) { trans = jmin (1.0f, trans + dt * 2.8f); rp = true; }
        if (appearT < 1.0f) { appearT = jmin (1.0f, appearT + dt * 2.2f); rp = true; }
        const float lvl = ctx.proc.engine.slotLevel[slot].load (std::memory_order_relaxed);
        const float g = jlimit (0.0f, 1.0f, (Decibels::gainToDecibels (lvl, -60.0f) + 42.0f) / 40.0f);
        const float ng = g > glow ? glow + (g - glow) * 0.5f : glow + (g - glow) * 0.08f;
        if (std::abs (ng - glow) > 0.003f) { glow = ng; rp = true; }
        const float act = audible (ctx.proc, slot) ? 1.0f : 0.0f;
        if (std::abs (act - active) > 0.003f) { active += (act - active) * jmin (1.0f, dt * 8.0f); rp = true; }
        if (isMouseOver (true)) rp = true;
        if (rp) repaint();
    }

    void MicSlotView::paint (Graphics& g)
    {
        auto r = getLocalBounds().toFloat();
        const auto col = slotColour (slot);
        const auto area = micArea();
        const bool hover = isMouseOver (true);
        const float app = easeOut (appearT);

        // reflektor (pulsuje z sygnałem)
        {
            const float inten = (0.10f + 0.30f * glow) * (0.35f + 0.65f * active) * app;
            Path cone;
            const float topW = 18.0f, botW = area.getWidth() * 0.48f;
            cone.startNewSubPath (area.getCentreX() - topW, r.getY());
            cone.lineTo (area.getCentreX() + topW, r.getY());
            cone.lineTo (area.getCentreX() + botW, area.getBottom() + 8.0f);
            cone.lineTo (area.getCentreX() - botW, area.getBottom() + 8.0f);
            cone.closeSubPath();
            const auto warm = col.interpolatedWith (Colour (0xfffff1d6), 0.55f);
            ColourGradient cg (warm.withAlpha (inten), area.getCentreX(), r.getY(), warm.withAlpha (0.0f), area.getCentreX(), area.getBottom() + 8.0f, false);
            cg.addColour (0.75, warm.withAlpha (inten * 0.35f));
            g.setGradientFill (cg);
            g.fillPath (cone);
            // plama światła na podłodze
            const auto fl = Rectangle<float> (area.getCentreX() - botW * 0.9f, area.getBottom() - 10.0f, botW * 1.8f, 26.0f);
            ColourGradient pool (warm.withAlpha (inten * 1.6f), fl.getCentreX(), fl.getCentreY(), warm.withAlpha (0.0f), fl.getRight(), fl.getCentreY(), true);
            g.setGradientFill (pool);
            g.fillEllipse (fl);
        }

        // obraz mikrofonu
        const float sc = Component::getApproximateScaleFactorForComponent (this);
        const int hPx = jmax (40, roundToInt (area.getHeight() * 0.97f * sc));
        const float wPx = area.getWidth() * 0.92f * sc;
        if (shownModel >= 0)
        {
            auto img = loader.get (shownModel, hPx, wPx, this);
            if (img.isValid()) lastImg = img;
        }

        auto drawMic = [&] (const Image& img, float dy, float alpha, bool reflection)
        {
            if (! img.isValid() || alpha <= 0.001f) return;
            const float w = (float) img.getWidth() / sc, h = (float) img.getHeight() / sc;
            const float s = h > area.getHeight() ? area.getHeight() / h : 1.0f;
            const float dw = w * s, dh = h * s;
            const float x = area.getCentreX() - dw * 0.5f, y = area.getBottom() - dh + dy;
            if (reflection)
            {
                Graphics::ScopedSaveState ss (g);
                g.reduceClipRegion (Rectangle<float> (r.getX(), area.getBottom(), r.getWidth(), 60.0f).toNearestInt());
                g.setOpacity (0.16f * alpha);
                g.drawImageTransformed (img, AffineTransform::verticalFlip ((float) img.getHeight())
                                                 .scaled (dw / (float) img.getWidth(), dh / (float) img.getHeight())
                                                 .translated (x, area.getBottom() + dy * 0.2f));
                g.setOpacity (1.0f);
                return;
            }
            g.setOpacity (alpha);
            g.drawImage (img, Rectangle<float> (x, y, dw, dh));
            g.setOpacity (1.0f);
        };

        const float tNew = easeOut (trans), tOld = easeIn (trans);
        const float lift = hover ? -3.0f : 0.0f;
        if (trans < 1.0f && oldImg.isValid())
        {
            drawMic (oldImg, tOld * area.getHeight() * 0.22f, (1.0f - trans) * app, true);
            drawMic (oldImg, tOld * area.getHeight() * 0.22f, (1.0f - trans) * app, false);
        }
        const float dyNew = (1.0f - tNew) * area.getHeight() * 0.22f + (1.0f - app) * 30.0f + lift;
        if (lastImg.isValid())
        {
            drawMic (lastImg, dyNew, tNew * app, true);
            drawMic (lastImg, dyNew, tNew * app, false);
        }
        else
        {
            // zastępczy zarys, zanim render się skończy
            g.setColour (Colours::white.withAlpha (0.06f));
            g.fillRoundedRectangle (area.withSizeKeepingCentre (area.getWidth() * 0.25f, area.getHeight() * 0.8f).withBottomY (area.getBottom()), 12.0f);
        }
        // zanikanie odbicia w podłodze
        {
            const auto fr = Rectangle<float> (r.getX(), area.getBottom(), r.getWidth(), 60.0f);
            ColourGradient fade (Colour (0x00120d0a), fr.getX(), fr.getY(), Colour (0xe0120d0a), fr.getX(), fr.getY() + 34.0f, false);
            g.setGradientFill (fade);
            g.fillRect (fr);
        }

        // nieaktywny
        if (active < 0.99f)
        {
            g.setColour (Colours::black.withAlpha (0.5f * (1.0f - active)));
            g.fillRect (area.expanded (6.0f, 0.0f));
            if (active < 0.5f)
            {
                const bool soloOther = ctx.proc.getValue (sp (slot, sOn)) > 0.5f;
                drawEngraved (g, soloOther ? PL ("WYCISZONY (SOLO)") : PL ("WYŁĄCZONY"), area.withHeight (24.0f).withY (area.getCentreY() - 12.0f), 12.0f, Justification::centred, true, Pal::textDim);
            }
        }

        // nagłówek: numer slotu
        {
            const auto b = Rectangle<float> (6.0f, 4.0f, 20.0f, 20.0f);
            g.setColour (col.withAlpha (0.25f + 0.5f * glow));
            g.fillEllipse (b.expanded (3.0f));
            ColourGradient cg (col.brighter (0.4f), b.getX(), b.getY(), col.darker (0.4f), b.getX(), b.getBottom(), false);
            g.setGradientFill (cg);
            g.fillEllipse (b);
            g.setColour (Pal::ink);
            g.setFont (uiFont (12.0f, true));
            g.drawText (String (slot + 1), b, Justification::centred, false);
            if (shownModel >= 0 && getWidth() > 190)
                drawEngraved (g, categoryNameUpper (micModels()[(size_t) shownModel].cat), Rectangle<float> (b.getRight() + 6.0f, 4.0f, (float) onB.getX() - b.getRight() - 10.0f, 20.0f), 9.5f, Justification::centredLeft, true, Pal::textDim);
        }

        // podpowiedź po najechaniu
        if (hover && active > 0.5f)
        {
            g.setFont (uiFont (10.5f, true));
            g.setColour (Colours::black.withAlpha (0.6f));
            const auto hr = Rectangle<float> (area.getCentreX() - 80.0f, area.getY() + 2.0f, 160.0f, 18.0f);
            g.fillRoundedRectangle (hr, 9.0f);
            g.setColour (Pal::goldHi);
            g.drawText (PL ("kliknij: wybierz mikrofon"), hr, Justification::centred, false);
        }

        // tabliczka z nazwą
        if (shownModel >= 0)
        {
            const auto& m = micModels()[(size_t) shownModel];
            auto plate = r.removeFromBottom (60.0f);
            auto lcd = plate.removeFromTop (30.0f).reduced (32.0f, 3.0f);
            drawLcd (g, lcd, m.name, col.interpolatedWith (Pal::lcd, 0.35f), jmin (17.0f, lcd.getHeight() * 0.75f));
            g.setFont (uiFont (9.5f));
            g.setColour (Pal::textDim);
            g.drawFittedText (PL (m.type) + PL ("  ·  ") + patternName (m.pattern), plate.reduced (4.0f, 0.0f).toNearestInt(), Justification::centredTop, 2, 0.8f);
        }

        // opis (przycisk i w nagłówku)
        if (ctx.proc.getShowInfo() && shownModel >= 0)
        {
            const auto& m = micModels()[(size_t) shownModel];
            auto box = area.reduced (4.0f).removeFromTop (jmin (area.getHeight() * 0.55f, 150.0f));
            g.setColour (Colours::black.withAlpha (0.72f));
            g.fillRoundedRectangle (box, 8.0f);
            g.setColour (col.withAlpha (0.8f));
            g.drawRoundedRectangle (box, 8.0f, 1.0f);
            AttributedString as;
            as.append (PL (m.desc) + "\n", uiFont (11.0f), Pal::text);
            as.append (PL ("Do: ") + PL (m.useFor), uiFont (10.5f, true), col.interpolatedWith (Pal::goldHi, 0.5f));
            as.setWordWrap (AttributedString::byWord);
            TextLayout tl; tl.createLayout (as, box.getWidth() - 14.0f);
            tl.draw (g, box.reduced (7.0f, 6.0f));
        }
    }

    void MicSlotView::mouseDown (const MouseEvent& e)
    {
        if (micArea().contains (e.position) && ctx.openMicBrowser) ctx.openMicBrowser (slot);
    }

    void MicSlotView::mouseWheelMove (const MouseEvent&, const MouseWheelDetails& w)
    {
        static float acc = 0.0f;
        acc += w.deltaY;
        if (std::abs (acc) > 0.18f) { step (acc > 0 ? -1 : 1); acc = 0.0f; }
    }

    // =============================================================================================
    StudioStage::StudioStage (UIContext& c, MicImageLoader& loader) : ctx (c)
    {
        for (int s = 0; s < kNumSlots; ++s) addChildComponent (slots.add (new MicSlotView (c, loader, s)));
        Random rng (7);
        for (int i = 0; i < 22; ++i)
            bokeh.push_back ({ rng.nextFloat(), rng.nextFloat() * 0.75f, 0.02f + rng.nextFloat() * 0.05f,
                               (rng.nextFloat() - 0.5f) * 0.006f, (rng.nextFloat() - 0.5f) * 0.004f, rng.nextFloat() * 6.28f, rng.nextFloat() });
        ctx.addAnimated (this);
    }

    StudioStage::~StudioStage() { ctx.removeAnimated (this); }

    void StudioStage::renderBackground()
    {
        const float sc = Component::getApproximateScaleFactorForComponent (this);
        const int W = jmax (8, roundToInt ((float) getWidth() * sc)), H = jmax (8, roundToInt ((float) getHeight() * sc));
        bgScale = sc;
        // mała wersja -> powiększenie = naturalne rozmycie (głębia ostrości)
        const int w = jmax (8, W / 6), h = jmax (8, H / 6);
        Image small (Image::RGB, w, h, true);
        {
            Graphics g (small);
            ColourGradient wall (Colour (0xff1a120d), 0.0f, 0.0f, Colour (0xff120c09), 0.0f, (float) h, false);
            wall.addColour (0.45, Colour (0xff3b2516));
            wall.addColour (0.72, Colour (0xff24160e));
            g.setGradientFill (wall);
            g.fillAll();
            // drewniane panele akustyczne
            Random rng (11);
            const float slat = (float) w / 26.0f;
            for (int i = 0; i < 27; ++i)
            {
                const float x = (float) i * slat;
                g.setColour (Colour (0xff5a3720).withAlpha (0.25f + rng.nextFloat() * 0.25f));
                g.fillRect (x, (float) h * 0.08f, slat * 0.55f, (float) h * 0.62f);
            }
            // ciepłe lampy i zimny akcent
            auto glow = [&] (float cx, float cy, float rad, Colour c)
            {
                ColourGradient gg (c, cx * (float) w, cy * (float) h, c.withAlpha (0.0f), cx * (float) w + rad * (float) w, cy * (float) h, true);
                g.setGradientFill (gg);
                g.fillEllipse (cx * (float) w - rad * (float) w, cy * (float) h - rad * (float) w, rad * (float) w * 2.0f, rad * (float) w * 2.0f);
            };
            glow (0.12f, 0.28f, 0.16f, Colour (0x90ff9d3c));
            glow (0.5f, 0.15f, 0.22f, Colour (0x60ffbf6a));
            glow (0.86f, 0.32f, 0.14f, Colour (0x8045c8d8));
            glow (0.66f, 0.55f, 0.10f, Colour (0x50ff7a3c));
            // podłoga z desek
            const float fy = (float) h * 0.78f;
            ColourGradient floor (Colour (0xff2b1a10), 0.0f, fy, Colour (0xff0c0806), 0.0f, (float) h, false);
            g.setGradientFill (floor);
            g.fillRect (0.0f, fy, (float) w, (float) h - fy);
            g.setColour (Colour (0x30ffb070));
            g.fillRect (0.0f, fy, (float) w, 1.0f);
            for (int i = 1; i < 5; ++i)
            {
                g.setColour (Colours::black.withAlpha (0.25f));
                g.drawHorizontalLine ((int) (fy + ((float) h - fy) * (float) (i * i) / 25.0f), 0.0f, (float) w);
            }
        }
        bg = Image (Image::RGB, W, H, true);
        {
            Graphics g (bg);
            g.setImageResamplingQuality (Graphics::highResamplingQuality);
            g.drawImage (small, Rectangle<float> (0.0f, 0.0f, (float) W, (float) H));
            // winieta
            ColourGradient vig (Colours::transparentBlack, (float) W * 0.5f, (float) H * 0.45f, Colours::black.withAlpha (0.65f), 0.0f, (float) H, true);
            g.setGradientFill (vig);
            g.fillAll();
        }
    }

    void StudioStage::resized()
    {
        renderBackground();
        const int n = jlimit (1, kNumSlots, (int) ctx.proc.getValue (pMicCount) + 1);
        auto r = getLocalBounds().reduced (6, 4);
        const int w = r.getWidth() / n;
        for (int s = 0; s < kNumSlots; ++s)
        {
            slots[s]->setVisible (s < n);
            if (s < n) slots[s]->setBounds (r.getX() + s * w, r.getY(), w, r.getHeight());
        }
    }

    void StudioStage::tick (float dt)
    {
        const int n = (int) ctx.proc.getValue (pMicCount) + 1;
        if (n != count)
        {
            for (int s = 0; s < kNumSlots; ++s) if (s >= count && s < n && count > 0) slots[s]->appear();
            count = n;
            resized();
        }
        for (auto& b : bokeh)
        {
            b.x += b.vx * dt; b.y += b.vy * dt; b.ph += dt * 0.8f;
            if (b.x < -0.1f) b.x = 1.1f;
            if (b.x > 1.1f) b.x = -0.1f;
            if (b.y < -0.05f) b.y = 0.75f;
            if (b.y > 0.8f) b.y = -0.05f;
        }
        if (std::abs (Component::getApproximateScaleFactorForComponent (this) - bgScale) > 0.01f) renderBackground();
        repaint();
    }

    void StudioStage::paint (Graphics& g)
    {
        auto r = getLocalBounds().toFloat();
        Path clip; clip.addRoundedRectangle (r, 10.0f);
        g.reduceClipRegion (clip);
        if (bg.isValid()) g.drawImage (bg, r);
        for (const auto& b : bokeh)
        {
            const float a = 0.05f + 0.06f * (0.5f + 0.5f * std::sin (b.ph));
            const auto c = b.hue < 0.7f ? Colour (0xffffb25a) : Colour (0xff6fe3f0);
            const float rad = b.r * r.getWidth();
            const Point<float> p (r.getX() + b.x * r.getWidth(), r.getY() + b.y * r.getHeight());
            ColourGradient gg (c.withAlpha (a), p.x, p.y, c.withAlpha (0.0f), p.x + rad, p.y, true);
            gg.addColour (0.7, c.withAlpha (a * 0.8f));
            g.setGradientFill (gg);
            g.fillEllipse (p.x - rad, p.y - rad, rad * 2.0f, rad * 2.0f);
        }
        // ramka sceny
        g.setColour (Colours::black.withAlpha (0.8f));
        g.drawRoundedRectangle (r.reduced (0.5f), 10.0f, 1.5f);
        g.setColour (Colours::white.withAlpha (0.06f));
        g.drawRoundedRectangle (r.reduced (2.0f), 9.0f, 1.0f);
    }

    // =============================================================================================
    SourceMicView::SourceMicView (UIContext& c, MicImageLoader& l) : ctx (c), loader (l), prevB (PL ("◀")), nextB (PL ("▶"))
    {
        for (auto* b : { &prevB, &nextB }) { styleArrow (*b); addAndMakeVisible (b); }
        auto stepSrc = [this] (int d)
        {
            const int n = (int) sourceMics().size();
            ctx.proc.setValue (pSource, (float) (((int) ctx.proc.getValue (pSource) + d + n) % n));
        };
        prevB.onClick = [stepSrc] { stepSrc (-1); };
        nextB.onClick = [stepSrc] { stepSrc (1); };
        setHelp (*this, PL ("Mikrofon źródłowy: wybierz typ mikrofonu, którym nagrano ślad - jego barwa zostanie skompensowana przed modelowaniem."));
        ctx.addAnimated (this);
    }

    SourceMicView::~SourceMicView() { ctx.removeAnimated (this); }

    void SourceMicView::resized()
    {
        auto plate = getLocalBounds().removeFromBottom (28).reduced (2, 2);
        prevB.setBounds (plate.removeFromLeft (24));
        nextB.setBounds (plate.removeFromRight (24));
    }

    void SourceMicView::tick (float dt)
    {
        const int s = (int) ctx.proc.getValue (pSource);
        if (s != shown) { shown = s; flash = 1.0f; repaint(); }
        if (flash > 0.0f) { flash = jmax (0.0f, flash - dt * 2.0f); repaint(); }
    }

    void SourceMicView::paint (Graphics& g)
    {
        auto r = getLocalBounds().toFloat();
        auto plate = r.removeFromBottom (28.0f);
        drawScreen (g, r, 8.0f);
        ColourGradient warm (Colour (0x40ff9d3c), r.getCentreX(), r.getY(), Colour (0x00ff9d3c), r.getCentreX(), r.getBottom(), false);
        g.setGradientFill (warm);
        g.fillRoundedRectangle (r, 8.0f);
        const int idx = jlimit (0, (int) sourceMics().size() - 1, shown);
        const auto& sm = sourceMics()[(size_t) idx];
        auto area = r.reduced (8.0f, 8.0f);
        const float sc = Component::getApproximateScaleFactorForComponent (this);
        auto img = loader.get (sm.shape, roundToInt (area.getHeight() * sc), area.getWidth() * 0.9f * sc, this);
        if (img.isValid())
        {
            const float w = (float) img.getWidth() / sc, h = (float) img.getHeight() / sc;
            g.setOpacity (1.0f - flash * 0.6f);
            g.drawImage (img, Rectangle<float> (area.getCentreX() - w * 0.5f, area.getBottom() - h, w, h));
            g.setOpacity (1.0f);
        }
        if (isMouseOver (true))
        {
            g.setColour (Pal::gold.withAlpha (0.4f));
            g.drawRoundedRectangle (r.reduced (1.0f), 8.0f, 1.5f);
        }
        drawLcd (g, plate.reduced (28.0f, 2.0f), PL (sm.name), Pal::lcd, 11.5f);
    }

    void SourceMicView::mouseDown (const MouseEvent& e)
    {
        if (e.position.y < (float) getHeight() - 28.0f && ctx.openMicBrowser) ctx.openMicBrowser (-1);
    }
}
