#include "MicLookAndFeel.h"

namespace mmm
{
    using namespace juce;

    MicLookAndFeel::MicLookAndFeel()
    {
        setColour (PopupMenu::backgroundColourId, Colour (0xff17181e));
        setColour (PopupMenu::textColourId, Pal::text);
        setColour (PopupMenu::headerTextColourId, Pal::gold);
        setColour (PopupMenu::highlightedBackgroundColourId, Pal::goldDeep);
        setColour (PopupMenu::highlightedTextColourId, Colours::black);
        setColour (ComboBox::textColourId, Pal::ink);
        setColour (ComboBox::arrowColourId, Pal::ink);
        setColour (TextButton::textColourOffId, Pal::ink);
        setColour (TextButton::textColourOnId, Pal::ink);
        setColour (TextButton::buttonOnColourId, Pal::ledGreen);
        setColour (Label::textColourId, Pal::ink);
        setColour (TooltipWindow::textColourId, Pal::text);
        setColour (TextEditor::textColourId, Pal::text);
        setColour (TextEditor::highlightColourId, Pal::goldDeep);
        setColour (TextEditor::highlightedTextColourId, Colours::black);
        setColour (CaretComponent::caretColourId, Pal::gold);
        setColour (ListBox::backgroundColourId, Colours::transparentBlack);
        setColour (AlertWindow::backgroundColourId, Colour (0xff17181e));
        setColour (AlertWindow::textColourId, Pal::text);
        setColour (AlertWindow::outlineColourId, Pal::gold);
        setColour (ScrollBar::thumbColourId, Pal::gold);
        setColour (Slider::textBoxTextColourId, Pal::text);
        setColour (BubbleComponent::backgroundColourId, Colour (0xff17181e));
        setColour (BubbleComponent::outlineColourId, Pal::gold);
    }

    void MicLookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool over, bool down)
    {
        auto r = b.getLocalBounds().toFloat().reduced (1.0f);
        const float corner = jmin (6.0f, r.getHeight() * 0.3f);
        g.setColour (Colours::black.withAlpha (0.45f));
        g.fillRoundedRectangle (r.translated (0.0f, down ? 0.5f : 2.0f), corner);
        auto face = down ? r.translated (0.0f, 1.0f) : r;
        // srebrny przycisk 3D
        ColourGradient bg (Colour (0xfffbfbfd), face.getX(), face.getY(), Colour (0xff8e9099), face.getX(), face.getBottom(), false);
        bg.addColour (0.45, Colour (0xffd9dbe2));
        bg.addColour (0.55, Colour (0xffbfc2ca));
        const bool radioOn = b.getToggleState() && b.getProperties().getWithDefault ("noLed", false) == var (true);
        if (radioOn)
        {
            bg = ColourGradient (Pal::goldHi, face.getX(), face.getY(), Pal::goldDeep, face.getX(), face.getBottom(), false);
            bg.addColour (0.5, Pal::gold);
        }
        if (down) bg = ColourGradient (Colour (0xffb7b9c1), face.getX(), face.getY(), Colour (0xffe6e7ec), face.getX(), face.getBottom(), false);
        g.setGradientFill (bg);
        g.fillRoundedRectangle (face, corner);
        g.setColour (Colours::white.withAlpha (0.9f));
        g.drawLine (face.getX() + corner, face.getY() + 1.0f, face.getRight() - corner, face.getY() + 1.0f, 1.0f);
        g.setColour (Colour (0xff4b4d55));
        g.drawRoundedRectangle (face, corner, 1.0f);
        if (over && ! down)
        {
            g.setColour (Colours::white.withAlpha (0.2f));
            g.fillRoundedRectangle (face, corner);
        }
        if (radioOn)
        {
            g.setColour (Pal::gold.withAlpha (0.35f));
            g.drawRoundedRectangle (face.expanded (1.5f), corner + 1.5f, 2.0f);
        }
        if (! b.isEnabled())
        {
            g.setColour (Colours::black.withAlpha (0.45f));
            g.fillRoundedRectangle (face, corner);
        }
    }

    void MicLookAndFeel::drawButtonText (Graphics& g, TextButton& b, bool, bool down)
    {
        auto r = b.getLocalBounds().toFloat().translated (0.0f, down ? 1.0f : 0.0f);
        const bool toggle = b.getClickingTogglesState() || b.getToggleState();
        if (toggle && b.getProperties().getWithDefault ("noLed", false) == var (false))
        {
            // dioda
            auto led = r.removeFromLeft (jmin (22.0f, r.getHeight())).withSizeKeepingCentre (8.0f, 8.0f).translated (4.0f, 0.0f);
            const auto col = b.findColour (TextButton::buttonOnColourId);
            if (b.getToggleState())
            {
                g.setColour (col.withAlpha (0.4f));
                g.fillEllipse (led.expanded (3.0f));
                g.setColour (col.brighter (0.3f));
            }
            else g.setColour (Colour (0xff3b3d44));
            g.fillEllipse (led);
            g.setColour (Colours::black.withAlpha (0.6f));
            g.drawEllipse (led, 0.8f);
        }
        g.setFont (getTextButtonFont (b, b.getHeight()));
        g.setColour (Pal::ink.withMultipliedAlpha (b.isEnabled() ? 1.0f : 0.45f));
        g.drawFittedText (b.getButtonText(), r.toNearestInt().reduced (3, 1), Justification::centred, 1, 0.75f);
    }

    Font MicLookAndFeel::getTextButtonFont (TextButton&, int h) { return uiFont (jmin (14.0f, (float) h * 0.52f), true); }

    void MicLookAndFeel::drawComboBox (Graphics& g, int w, int h, bool down, int, int, int, int, ComboBox& box)
    {
        auto r = Rectangle<float> (0.0f, 0.0f, (float) w, (float) h).reduced (0.5f);
        ColourGradient bg (Colour (0xfffafafc), 0.0f, 0.0f, Colour (0xffa4a7b0), 0.0f, (float) h, false);
        g.setGradientFill (bg);
        g.fillRoundedRectangle (r, 5.0f);
        g.setColour (box.isMouseOver (true) ? Colour (0xff3a3d46) : Colour (0xff55575f));
        g.drawRoundedRectangle (r, 5.0f, 1.0f);
        Path arrow;
        const float ax = (float) w - 12.0f, ay = (float) h * 0.5f;
        arrow.addTriangle (ax - 4.0f, ay - 2.0f, ax + 4.0f, ay - 2.0f, ax, ay + 3.0f);
        g.setColour (Pal::ink.withAlpha (down ? 1.0f : 0.8f));
        g.fillPath (arrow);
    }

    Font MicLookAndFeel::getComboBoxFont (ComboBox& b) { return uiFont (jmin (14.0f, (float) b.getHeight() * 0.55f), true); }

    void MicLookAndFeel::positionComboBoxText (ComboBox& box, Label& l)
    {
        l.setBounds (6, 1, box.getWidth() - 22, box.getHeight() - 2);
        l.setFont (getComboBoxFont (box));
        l.setJustificationType (Justification::centredLeft);
    }

    Font MicLookAndFeel::getPopupMenuFont() { return uiFont (14.5f); }

    void MicLookAndFeel::drawPopupMenuBackground (Graphics& g, int w, int h)
    {
        g.fillAll (Colour (0xff17181e));
        g.setColour (Pal::gold.withAlpha (0.7f));
        g.drawRect (0, 0, w, h, 1);
    }

    void MicLookAndFeel::drawPopupMenuSectionHeader (Graphics& g, const Rectangle<int>& area, const String& name)
    {
        g.setColour (Pal::gold);
        g.setFont (uiFont (13.0f, true).withExtraKerningFactor (0.08f));
        g.drawText (name, area.reduced (12, 0), Justification::bottomLeft, true);
    }

    void MicLookAndFeel::drawLinearSlider (Graphics& g, int x, int y, int w, int h, float pos, float, float, Slider::SliderStyle style, Slider& s)
    {
        const auto r = Rectangle<float> ((float) x, (float) y, (float) w, (float) h);
        if (style != Slider::LinearVertical)
        {
            LookAndFeel_V4::drawLinearSlider (g, x, y, w, h, pos, 0, 0, style, s);
            return;
        }
        const float cx = r.getCentreX();
        auto slot = Rectangle<float> (cx - 3.0f, r.getY() + 4.0f, 6.0f, r.getHeight() - 8.0f);
        g.setColour (Colour (0xff1b1405));
        g.fillRoundedRectangle (slot, 3.0f);
        // kolorowa skala (diody)
        const int leds = 14;
        for (int i = 0; i < leds; ++i)
        {
            const float t = (float) i / (float) (leds - 1);
            const float ly = slot.getBottom() - 3.0f - t * (slot.getHeight() - 6.0f);
            const bool lit = ly >= pos;
            g.setColour (Pal::scale (t).withAlpha (lit ? 1.0f : 0.22f));
            g.fillRoundedRectangle (Rectangle<float> (cx - 13.0f, ly - 1.5f, 6.0f, 3.0f), 1.0f);
            g.fillRoundedRectangle (Rectangle<float> (cx + 7.0f, ly - 1.5f, 6.0f, 3.0f), 1.0f);
        }
        auto cap = Rectangle<float> (cx - 12.0f, pos - 7.0f, 24.0f, 14.0f);
        g.setColour (Colours::black.withAlpha (0.4f));
        g.fillRoundedRectangle (cap.translated (0.0f, 2.0f), 3.0f);
        ColourGradient cg (Colour (0xfffafafc), cap.getX(), cap.getY(), Colour (0xff7f828b), cap.getX(), cap.getBottom(), false);
        g.setGradientFill (cg);
        g.fillRoundedRectangle (cap, 3.0f);
        g.setColour (Colour (0xff3f4148));
        g.drawRoundedRectangle (cap, 3.0f, 0.8f);
        g.setColour (s.findColour (Slider::thumbColourId));
        g.fillRect (cap.withSizeKeepingCentre (cap.getWidth() - 6.0f, 2.0f));
    }

    void MicLookAndFeel::drawTooltip (Graphics& g, const String& text, int w, int h)
    {
        auto r = Rectangle<float> (0.0f, 0.0f, (float) w, (float) h);
        g.setColour (Colour (0xff17181e));
        g.fillRoundedRectangle (r, 5.0f);
        g.setColour (Pal::gold);
        g.drawRoundedRectangle (r.reduced (0.5f), 5.0f, 1.0f);
        AttributedString s;
        s.append (text, uiFont (14.0f), Pal::text);
        TextLayout tl;
        tl.createLayoutWithBalancedLineLengths (s, (float) w - 16.0f);
        tl.draw (g, r.reduced (8.0f, 5.0f));
    }

    Rectangle<int> MicLookAndFeel::getTooltipBounds (const String& tip, Point<int> p, Rectangle<int> parent)
    {
        AttributedString s; s.append (tip, uiFont (14.0f));
        TextLayout tl; tl.createLayoutWithBalancedLineLengths (s, 340.0f);
        const int w = (int) tl.getWidth() + 20, h = (int) tl.getHeight() + 12;
        return Rectangle<int> (p.x > parent.getCentreX() ? p.x - (w + 12) : p.x + 12, p.y > parent.getCentreY() ? p.y - (h + 8) : p.y + 18, w, h).constrainedWithin (parent);
    }

    void MicLookAndFeel::drawScrollbar (Graphics& g, ScrollBar&, int x, int y, int w, int h, bool vertical, int ts, int tsz, bool over, bool down)
    {
        g.setColour (Colours::black.withAlpha (0.3f));
        g.fillRoundedRectangle (Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (1.0f), 3.0f);
        auto thumb = vertical ? Rectangle<float> ((float) x + 1, (float) ts, (float) w - 2, (float) tsz) : Rectangle<float> ((float) ts, (float) y + 1, (float) tsz, (float) h - 2);
        g.setColour (Pal::gold.withAlpha (down ? 1.0f : over ? 0.85f : 0.65f));
        g.fillRoundedRectangle (thumb.reduced (1.0f), 3.0f);
    }

    void MicLookAndFeel::fillTextEditorBackground (Graphics& g, int w, int h, TextEditor&)
    {
        g.setColour (Colour (0xff0d0e12));
        g.fillRoundedRectangle (0.0f, 0.0f, (float) w, (float) h, 5.0f);
    }

    void MicLookAndFeel::drawTextEditorOutline (Graphics& g, int w, int h, TextEditor& t)
    {
        g.setColour (t.hasKeyboardFocus (true) ? Pal::gold : Colour (0xff3a3d46));
        g.drawRoundedRectangle (0.5f, 0.5f, (float) w - 1.0f, (float) h - 1.0f, 5.0f, 1.0f);
    }
}
