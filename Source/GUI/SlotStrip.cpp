#include "SlotStrip.h"
#include "PluginProcessor.h"

namespace mmm
{
    using namespace juce;

    SlotStrip::SlotStrip (UIContext& c, int s)
        : ctx (c), slot (s),
          filter (c, sp (s, sFilter), "FILTR"), prox (c, sp (s, sProx), PL ("BLISKOŚĆ")), axis (c, sp (s, sAxis), PL ("OŚ")),
          level (c, sp (s, sLevel), "POZIOM"), pan (c, sp (s, sPan), "PANORAMA"), dist (c, sp (s, sDist), PL ("ODLEGŁOŚĆ")),
          phase (c, sp (s, sPhase), PL ("Ø 180°"), Pal::ledAmber)
    {
        for (auto* k : { &filter, &prox, &axis, &level, &pan, &dist })
        {
            k->setAccent (slotColour (s).interpolatedWith (Pal::goldHi, 0.3f));
            addAndMakeVisible (k);
        }
        addAndMakeVisible (phase);
        axis.setTicks (13);   // znaczniki co 15°
        axis.setScaleNumbers ({ "0", "45", "90", "135", "180" });
        prox.setBipolar (true);
        pan.setBipolar (true);
        level.setBipolar (false);

        setHelp (filter, PL ("FILTR: przełącznik mikrofonu (obcięcie basu, pad, brilliance...). Pozycje odpowiadają przełącznikom oryginału, a tam, gdzie ich brak, dodano przydatne ustawienia."));
        setHelp (prox, PL ("BLISKOŚĆ: w prawo = bliżej źródła (więcej basu - efekt zbliżeniowy), w lewo = dalej (mniej basu). Każdy model reaguje inaczej."));
        setHelp (axis, PL ("OŚ: obrót kapsuły poza oś źródła (znaczniki co 15°). Najbardziej przydatne do 45°; wyżej - nietypowe barwy, tył ósemki odwraca fazę."));
        setHelp (level, PL ("POZIOM tego mikrofonu w miksie (do mieszania charakterystyk)."));
        setHelp (pan, PL ("PANORAMA tego mikrofonu (dla wejścia stereo działa jak balans)."));
        setHelp (dist, PL ("ODLEGŁOŚĆ: dodatkowe opóźnienie mikrofonu (cm). Przy mieszaniu daje naturalne przesunięcia fazy i efekt grzebienia."));
        setHelp (phase, PL ("Odwrócenie fazy (polaryzacji) tego mikrofonu o 180°."));
        ctx.addAnimated (this);
    }

    SlotStrip::~SlotStrip() { ctx.removeAnimated (this); }

    void SlotStrip::tick (float)
    {
        const int m = (int) ctx.proc.getValue (sp (slot, sModel));
        if (m != shownModel)
        {
            shownModel = m;
            filter.setStepLabels ({ "Off", filterLabel (m, 1), filterLabel (m, 2), filterLabel (m, 3) });
            filter.setValueOverride ([this] { return filterLabel (shownModel, (int) ctx.proc.getValue (sp (slot, sFilter))); });
            repaint();
        }
    }

    void SlotStrip::resized()
    {
        auto r = getLocalBounds().reduced (4, 2);
        auto head = r.removeFromTop (22);
        phase.setBounds (head.removeFromRight (jmin (72, head.getWidth() / 3)).reduced (0, 1));
        const int rowH = r.getHeight() / 2;
        auto row1 = r.removeFromTop (rowH), row2 = r;
        auto place = [] (Rectangle<int> row, std::initializer_list<Component*> cs)
        {
            const int w = row.getWidth() / (int) cs.size();
            int i = 0;
            for (auto* c : cs) c->setBounds (row.withX (row.getX() + w * i++).withWidth (w));
        };
        place (row1, { &filter, &prox, &axis });
        place (row2, { &level, &pan, &dist });
    }

    void SlotStrip::paint (Graphics& g)
    {
        auto r = getLocalBounds().toFloat().reduced (1.0f);
        const auto col = slotColour (slot);
        g.setColour (Colours::black.withAlpha (0.25f));
        g.fillRoundedRectangle (r, 8.0f);
        g.setColour (col.withAlpha (0.35f));
        g.drawRoundedRectangle (r.reduced (0.5f), 8.0f, 1.0f);
        auto head = r.removeFromTop (24.0f).reduced (6.0f, 3.0f);
        g.setColour (col);
        g.fillRoundedRectangle (head.removeFromLeft (4.0f), 2.0f);
        const String name = shownModel >= 0 ? String (micModels()[(size_t) shownModel].name) : String();
        drawEngraved (g, "MIC " + String (slot + 1) + "  " + name, head.translated (6.0f, 0.0f), 11.5f, Justification::centredLeft, true, col.interpolatedWith (Pal::text, 0.4f));
    }
}
