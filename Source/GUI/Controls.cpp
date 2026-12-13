#include "Controls.h"
#include "PluginProcessor.h"

namespace mmm
{
    using namespace juce;
    static constexpr float kA0 = -2.4f, kA1 = 2.4f;

    // =========================================================================================
    ScaleKnob::ScaleKnob (UIContext& c, int p, const String& l, Style s, Colour capCol)
        : ctx (c), param (p), label (l), style (s), cap (capCol)
    {
        setSliderStyle (Slider::RotaryVerticalDrag);
        setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
        setRotaryParameters (kA0, kA1, true);
        setMouseDragSensitivity (220);
        setVelocityModeParameters (0.6, 1, 0.0, true, ModifierKeys::shiftModifier);
        att = std::make_unique<SliderParameterAttachment> (*ctx.proc.param (param), *this, &ctx.proc.undoManager);
        setDoubleClickReturnValue (true, paramDefs()[(size_t) param].def);
        const auto& d = paramDefs()[(size_t) param];
        if (d.unit == Unit::Choice) { ticks = d.choices.size(); setMouseDragSensitivity (120); }
        setHelp (*this, d.name + PL ("  ·  przeciągnij, Shift = precyzyjnie, dwuklik = domyślna, prawy klik = MIDI Learn"));
        ctx.addAnimated (this);
    }

    ScaleKnob::~ScaleKnob() { ctx.removeAnimated (this); }

    void ScaleKnob::tick (float)
    {
        const bool learn = ctx.proc.midiLearnMode.load();
        if (learn || learn != lastLearn) repaint();
        lastLearn = learn;
        const float target = (float) valueToProportionOfLength (getValue());
        if (shownValue < 0.0f) shownValue = target;
        if (std::abs (target - shownValue) > 0.0005f)
        {
            shownValue += (target - shownValue) * 0.35f;
            repaint();
        }
    }

    void ScaleKnob::paint (Graphics& g)
    {
        auto r = getLocalBounds().toFloat();
        const bool hover = isMouseOverOrDragging();
        if (label.isNotEmpty())
        {
            auto lr = r.removeFromTop (14.0f).reduced (getWidth() < 80 ? 3.0f : 1.0f, 0.0f);
            g.setFont (uiFont (getWidth() < 80 ? 9.5f : 10.5f, true).withExtraKerningFactor (getWidth() < 80 ? 0.0f : 0.04f));
            g.setColour (Colours::black.withAlpha (0.65f));
            g.drawFittedText (label, lr.translated (0.0f, 1.0f).toNearestInt(), Justification::centred, 1, 0.65f);
            g.setColour (labelCol);
            g.drawFittedText (label, lr.toNearestInt(), Justification::centred, 1, 0.65f);
        }
        auto vr = showValue ? r.removeFromBottom (15.0f) : Rectangle<float>();
        const float s = jmin (r.getWidth(), r.getHeight());
        auto ka = r.withSizeKeepingCentre (s, s);
        const auto c = ka.getCentre();
        const bool showSteps = ! stepLabels.isEmpty() && getWidth() >= 92;
        const bool showNumbers = ! scaleNumbers.isEmpty() && getWidth() >= 70;
        const bool hasNumbers = showSteps || showNumbers;
        const float R = s * 0.5f * (hasNumbers ? 0.52f : 0.64f);
        const float norm = shownValue >= 0.0f ? shownValue : (float) valueToProportionOfLength (getValue());
        const float ang = kA0 + norm * (kA1 - kA0);
        const auto& d = paramDefs()[(size_t) param];
        const bool bipolar = bipolarForced >= 0 ? bipolarForced == 1 : (d.min < 0.0f && d.max > 0.0f);
        const float zeroN = bipolar ? rangeFor (d).convertTo0to1 (0.0f) : 0.0f;

        // tor
        const float tr = R * 1.28f;
        Path ring;
        ring.addCentredArc (c.x, c.y, tr, tr, 0.0f, kA0, kA1, true);
        g.setColour (Colours::black.withAlpha (0.75f));
        g.strokePath (ring, PathStrokeType (R * 0.2f, PathStrokeType::curved, PathStrokeType::rounded));

        // kolorowy łuk wartości
        const float a0 = kA0 + zeroN * (kA1 - kA0);
        const int segs = 40;
        for (int i = 0; i < segs; ++i)
        {
            const float t0 = (float) i / (float) segs, t1 = (float) (i + 1) / (float) segs;
            const float sa = kA0 + t0 * (kA1 - kA0), sb = kA0 + t1 * (kA1 - kA0);
            const float lo = jmin (a0, ang), hi = jmax (a0, ang);
            if (sb < lo || sa > hi) continue;
            Path seg;
            seg.addCentredArc (c.x, c.y, tr, tr, 0.0f, jmax (sa, lo), jmin (sb, hi), true);
            g.setColour (Pal::scale (0.5f * (t0 + t1)));
            g.strokePath (seg, PathStrokeType (R * 0.12f, PathStrokeType::curved, PathStrokeType::butt));
        }

        // znaczniki
        const int nt = jmax (2, ticks);
        for (int i = 0; i < nt; ++i)
        {
            const float t = (float) i / (float) (nt - 1);
            const float a = kA0 + t * (kA1 - kA0);
            const auto dd = angleDir (a);
            const bool major = nt <= 13 || i % 5 == 0;
            const float r1 = tr + R * 0.2f, r2 = tr + R * (major ? 0.40f : 0.30f);
            g.setColour (Colours::black.withAlpha (0.5f));
            g.drawLine ({ c + dd * r1 + Point<float> (0.0f, 0.8f), c + dd * r2 + Point<float> (0.0f, 0.8f) }, major ? 2.2f : 1.5f);
            g.setColour (Pal::scale (t).withAlpha (t <= norm + 0.001f ? 1.0f : 0.5f));
            g.drawLine ({ c + dd * r1, c + dd * r2 }, major ? 1.8f : 1.2f);
        }

        // opisy pozycji / liczby skali
        auto drawAround = [&] (const StringArray& texts, bool highlightCurrent)
        {
            const int n = texts.size();
            const int cur = roundToInt (norm * (float) (n - 1));
            g.setFont (uiFont (jlimit (8.0f, 11.0f, R * 0.42f), true));
            for (int i = 0; i < n; ++i)
            {
                const float t = n > 1 ? (float) i / (float) (n - 1) : 0.0f;
                const auto dd = angleDir (kA0 + t * (kA1 - kA0));
                const auto p = c + dd * (tr + R * 0.78f);
                if (p.y - 6.0f < ka.getY() - 1.0f && ! highlightCurrent) continue; // nie nachodź na nazwę pokrętła
                const bool on = highlightCurrent && i == cur;
                g.setColour (on ? accent : labelCol.withAlpha (0.75f));
                g.drawText (texts[i], Rectangle<float> (p.x - 22.0f, p.y - 7.0f, 44.0f, 14.0f), Justification::centred, false);
            }
        };
        if (showSteps) drawAround (stepLabels, true);
        else if (showNumbers) drawAround (scaleNumbers, false);

        if (style == ColourCap) drawColourKnob (g, c, R, ang, cap, hover);
        else drawSilverKnob (g, c, R, ang, hover, Pal::scale (norm));

        if (ctx.proc.midiLearnMode.load())
        {
            const int cc = ctx.proc.getCCFor (param);
            const bool target = ctx.proc.getLearnTarget() == param;
            const float blink = 0.5f + 0.5f * std::sin (ctx.time * 10.0f);
            g.setColour (Pal::ledGreen.withAlpha (target ? 0.25f + 0.35f * blink : 0.15f));
            g.fillEllipse (ka.reduced (2.0f));
            if (cc >= 0)
            {
                auto b = Rectangle<float> (c.x - 20.0f, c.y - 8.0f, 40.0f, 16.0f);
                g.setColour (Colours::black.withAlpha (0.75f));
                g.fillRoundedRectangle (b, 4.0f);
                g.setColour (Pal::ledGreen);
                g.setFont (uiFont (11.0f, true));
                g.drawText ("CC " + String (cc), b, Justification::centred, false);
            }
        }

        if (showValue)
        {
            const String txt = valueOverride ? valueOverride() : valueText (param, (float) getValue());
            const float tw = jmin (vr.getWidth(), GlyphArrangement::getStringWidth (uiFont (11.0f, true), txt) + 12.0f);
            auto box = vr.withSizeKeepingCentre (tw, 14.0f);
            g.setColour (Colour (0xff0b0c10).withAlpha (hover ? 0.95f : 0.8f));
            g.fillRoundedRectangle (box, 4.0f);
            g.setColour (hover ? accent.brighter (0.3f) : accent);
            g.setFont (uiFont (11.0f, true));
            g.drawText (txt, box, Justification::centred, false);
        }
    }

    void ScaleKnob::mouseDown (const MouseEvent& e)
    {
        if (e.mods.isPopupMenu()) { showMenu(); return; }
        if (ctx.proc.midiLearnMode.load()) { ctx.proc.setLearnTarget (param); repaint(); return; }
        Slider::mouseDown (e);
    }

    void ScaleKnob::showMenu()
    {
        PopupMenu m;
        m.addSectionHeader (paramDefs()[(size_t) param].name);
        const int cc = ctx.proc.getCCFor (param);
        m.addItem (1, PL ("MIDI Learn (kontroler sprzętowy)"));
        if (cc >= 0) m.addItem (2, PL ("Usuń przypisanie CC ") + String (cc));
        m.addSeparator();
        m.addItem (3, PL ("Wartość domyślna"));
        SafePointer<ScaleKnob> safe (this);
        m.showMenuAsync (PopupMenu::Options().withTargetComponent (this), [safe] (int r)
        {
            if (safe == nullptr) return;
            if (r == 1) { safe->ctx.proc.midiLearnMode = true; safe->ctx.proc.setLearnTarget (safe->param); }
            if (r == 2) safe->ctx.proc.clearLearn (safe->param);
            if (r == 3) safe->ctx.proc.setValue (safe->param, paramDefs()[(size_t) safe->param].def);
        });
    }

    // =========================================================================================
    ParamButton::ParamButton (UIContext& c, int p, const String& label, Colour led) : TextButton (label)
    {
        setClickingTogglesState (true);
        setColour (TextButton::buttonOnColourId, led);
        att = std::make_unique<ButtonParameterAttachment> (*c.proc.param (p), *this, &c.proc.undoManager);
        setHelp (*this, paramDefs()[(size_t) p].name);
    }

    // =========================================================================================
    CycleButton::CycleButton (UIContext& c, int p, const String& pre, Colour led) : ctx (c), param (p), prefix (pre)
    {
        setColour (TextButton::buttonOnColourId, led);
        onClick = [this]
        {
            const auto& d = paramDefs()[(size_t) param];
            const int n = d.choices.size();
            const int cur = roundToInt (ctx.proc.getValue (param));
            ctx.proc.setValue (param, (float) ((cur + 1) % n));
        };
        ctx.proc.param (param)->addListener (this);
        setHelp (*this, paramDefs()[(size_t) p].name + PL (" (kliknij, aby przełączyć)"));
        handleAsyncUpdate();
    }

    CycleButton::~CycleButton() { ctx.proc.param (param)->removeListener (this); }

    void CycleButton::handleAsyncUpdate()
    {
        const int cur = roundToInt (ctx.proc.getValue (param));
        const auto& d = paramDefs()[(size_t) param];
        setButtonText (prefix.isNotEmpty() && cur == 0 ? prefix : d.choices[cur]);
        setToggleState (cur > 0, dontSendNotification);
    }

    // =========================================================================================
    StepSelector::StepSelector (UIContext& c, int p, StringArray l, Colour a) : ctx (c), param (p), labels (std::move (l)), accent (a)
    {
        if (labels.isEmpty()) labels = paramDefs()[(size_t) p].choices;
        ctx.proc.param (param)->addListener (this);
        setHelp (*this, paramDefs()[(size_t) p].name);
    }

    StepSelector::~StepSelector() { ctx.proc.param (param)->removeListener (this); }

    void StepSelector::paint (Graphics& g)
    {
        auto r = getLocalBounds().toFloat().reduced (1.0f);
        g.setColour (Colours::black.withAlpha (0.55f));
        g.fillRoundedRectangle (r, 6.0f);
        const int n = labels.size();
        const int cur = roundToInt (ctx.proc.getValue (param));
        const float w = r.getWidth() / (float) n;
        const auto mp = getMouseXYRelative();
        for (int i = 0; i < n; ++i)
        {
            auto cell = Rectangle<float> (r.getX() + w * (float) i, r.getY(), w, r.getHeight()).reduced (1.5f);
            const bool on = i == cur;
            const bool hov = isMouseOver() && cell.contains (mp.toFloat());
            if (on)
            {
                ColourGradient bg (accent.brighter (0.35f), cell.getX(), cell.getY(), accent.darker (0.3f), cell.getX(), cell.getBottom(), false);
                g.setGradientFill (bg);
                g.fillRoundedRectangle (cell, 4.5f);
                g.setColour (accent.withAlpha (0.35f));
                g.drawRoundedRectangle (cell.expanded (1.0f), 5.0f, 1.5f);
            }
            else
            {
                ColourGradient bg (Colour (0xff3a404d), cell.getX(), cell.getY(), Colour (0xff22262f), cell.getX(), cell.getBottom(), false);
                g.setGradientFill (bg);
                g.fillRoundedRectangle (cell, 4.5f);
                if (hov) { g.setColour (Colours::white.withAlpha (0.08f)); g.fillRoundedRectangle (cell, 4.5f); }
            }
            g.setColour (on ? Pal::ink : Pal::text.withAlpha (0.85f));
            g.setFont (uiFont (jmin (13.0f, cell.getHeight() * 0.55f), true));
            g.drawFittedText (labels[i], cell.toNearestInt(), Justification::centred, 1, 0.6f);
        }
    }

    void StepSelector::mouseDown (const MouseEvent& e)
    {
        const int n = labels.size();
        const int i = jlimit (0, n - 1, (int) ((float) e.x / (float) getWidth() * (float) n));
        ctx.proc.setValue (param, (float) i);
    }
}
