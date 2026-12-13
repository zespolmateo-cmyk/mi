#include "Params.h"

namespace mmm
{
    namespace
    {
        juce::StringArray micNames()
        {
            juce::StringArray s;
            for (const auto& m : micModels()) s.add (m.name);
            return s;
        }
        juce::StringArray sourceNames()
        {
            juce::StringArray s;
            for (const auto& m : sourceMics()) s.add (PL (m.name));
            return s;
        }
        juce::StringArray preNames()
        {
            juce::StringArray s;
            for (const auto& m : preampModels()) s.add (m.name);
            return s;
        }
    }

    juce::StringArray rumbleNames() { return { "Off", "40 Hz", "60 Hz", "80 Hz", "120 Hz", "160 Hz" }; }
    double rumbleHz (int i)         { static const double f[] = { 0, 40, 60, 80, 120, 160 }; return f[juce::jlimit (0, 5, i)]; }
    juce::StringArray airFreqNames(){ return { "Off", "2.5k", "5k", "10k", "20k", "40k" }; }
    double airFreqHz (int i)        { static const double f[] = { 0, 2500, 5000, 10000, 20000, 40000 }; return f[juce::jlimit (0, 5, i)]; }
    juce::StringArray hpfNames()    { return { "Off", "50 Hz", "80 Hz", "160 Hz" }; }
    double hpfHz (int i)            { static const double f[] = { 0, 50, 80, 160 }; return f[juce::jlimit (0, 3, i)]; }

    juce::Colour slotColour (int slot)
    {
        static const juce::Colour c[kNumSlots] = { juce::Colour (0xffffb020), juce::Colour (0xff22d3ee), juce::Colour (0xffe04cff), juce::Colour (0xff9be22d) };
        return c[juce::jlimit (0, kNumSlots - 1, slot)];
    }

    const std::vector<ParamDef>& paramDefs()
    {
        static const std::vector<ParamDef> d = []
        {
            std::vector<ParamDef> v;
            auto add = [&v] (const char* id, const char* name, float mn, float mx, float def, float centre, Unit u, juce::StringArray ch = {})
            {
                v.push_back ({ id, PL (name), mn, mx, def, centre, u, ch });
            };
            add ("source",      "Mikrofon źródłowy",     0, (float) sourceMics().size() - 1, 0, 0, Unit::Choice, sourceNames());
            add ("source_amt",  "Korekta źródła",        0, 100, 100, 0, Unit::Percent);
            add ("in_trim",     "Wejście",               -24, 24, 0, 0, Unit::Db);
            add ("rumble",      "Filtr dudnienia",       0, 5, 0, 0, Unit::Choice, rumbleNames());
            add ("mic_count",   "Liczba mikrofonów",     0, 3, 0, 0, Unit::Choice, { "1", "2", "3", "4" });

            static const int defModel[kNumSlots] = { 0, 10, 23, 8 };
            for (int s = 0; s < kNumSlots; ++s)
            {
                const juce::String p = "s" + juce::String (s + 1) + "_";
                const juce::String n = "Mikrofon " + juce::String (s + 1) + ": ";
                auto addS = [&] (const char* id, const char* name, float mn, float mx, float def, float centre, Unit u, juce::StringArray ch = {})
                {
                    v.push_back ({ p + id, n + PL (name), mn, mx, def, centre, u, ch });
                };
                addS ("model",  "model",       0, (float) numMics() - 1, (float) defModel[s], 0, Unit::Choice, micNames());
                addS ("filter", "filtr",       0, 3, 0, 0, Unit::Choice, { "Off", "Low", "Med", "High" });
                addS ("prox",   "bliskość",    -100, 100, 0, 0, Unit::Plain);
                addS ("axis",   "oś",          0, 180, 0, 0, Unit::Deg);
                addS ("level",  "poziom",      -40, 6, 0, 0, Unit::Db);
                addS ("pan",    "panorama",    -100, 100, 0, 0, Unit::Pan);
                addS ("phase",  "faza 180°",   0, 1, 0, 0, Unit::Bool);
                addS ("on",     "włączony",    0, 1, 1, 0, Unit::Bool);
                addS ("solo",   "solo",        0, 1, 0, 0, Unit::Bool);
                addS ("dist",   "odległość",   0, 100, 0, 0, Unit::Cm);
            }

            add ("pre_on",      "Preamp podłączony",     0, 1, 1, 0, Unit::Bool);
            add ("pre_model",   "Preamp model",          0, (float) numPreamps() - 1, 0, 0, Unit::Choice, preNames());
            add ("pre_gain",    "Preamp gain",           0, 100, 45, 0, Unit::Percent);
            add ("pre_trim",    "Preamp trim",           -12, 12, 0, 0, Unit::Db);
            add ("pre_hpf",     "Preamp HPF",            0, 3, 0, 0, Unit::Choice, hpfNames());
            add ("pre_imp",     "Preamp impedancja",     0, 1, 0, 0, Unit::Choice, { "Hi-Z", "Lo-Z" });
            add ("pre_pad",     "Preamp PAD -20 dB",     0, 1, 0, 0, Unit::Bool);
            add ("pre_air",     "Preamp AIR",            0, 2, 0, 0, Unit::Choice, { "Off", "Air 1", "Air 2" });
            add ("pre_color",   "Preamp charakter",      0, 100, 50, 0, Unit::Percent);
            add ("pre_comp",    "Preamp kompresja",      0, 100, 0, 0, Unit::Percent);
            add ("pre_phase",   "Preamp faza",           0, 1, 0, 0, Unit::Bool);

            add ("eq_on",       "EQ Air podłączony",     0, 1, 0, 0, Unit::Bool);
            add ("eq_sub",      "EQ Sub 10 Hz",          -10, 10, 0, 0, Unit::Db);
            add ("eq_40",       "EQ 40 Hz",              -10, 10, 0, 0, Unit::Db);
            add ("eq_160",      "EQ 160 Hz",             -10, 10, 0, 0, Unit::Db);
            add ("eq_650",      "EQ 650 Hz",             -10, 10, 0, 0, Unit::Db);
            add ("eq_2k5",      "EQ 2.5 kHz",            -10, 10, 0, 0, Unit::Db);
            add ("eq_air_freq", "EQ Air częstotliwość",  0, 5, 0, 0, Unit::Choice, airFreqNames());
            add ("eq_air_gain", "EQ Air wzmocnienie",    0, 15, 0, 0, Unit::Db);

            add ("width",       "Szerokość stereo",      0, 200, 100, 0, Unit::Percent);
            add ("mix",         "Mix (równolegle)",      0, 100, 100, 0, Unit::Percent);
            add ("output",      "Wyjście",               -24, 12, 0, 0, Unit::Db);
            add ("auto_gain",   "Auto gain",             0, 1, 1, 0, Unit::Bool);
            add ("hq",          "Jakość HQ (4x)",        0, 1, 0, 0, Unit::Bool);
            add ("bypass",      "Bypass",                0, 1, 0, 0, Unit::Bool);
            jassert ((int) v.size() == kNumParams);
            return v;
        }();
        return d;
    }

    int paramIndex (const juce::String& id)
    {
        static const std::map<juce::String, int> lookup = []
        {
            std::map<juce::String, int> m;
            for (int i = 0; i < kNumParams; ++i) m[paramDefs()[(size_t) i].id] = i;
            return m;
        }();
        auto it = lookup.find (id);
        return it != lookup.end() ? it->second : -1;
    }

    juce::NormalisableRange<float> rangeFor (const ParamDef& d)
    {
        if (d.unit == Unit::Choice || d.unit == Unit::Bool)
            return { d.min, d.max, 1.0f };
        juce::NormalisableRange<float> r (d.min, d.max);
        if (d.centre > 0.0f) r.setSkewForCentre (d.centre);
        return r;
    }

    juce::String valueText (int index, float v)
    {
        const auto& d = paramDefs()[(size_t) index];
        switch (d.unit)
        {
            case Unit::Percent: return juce::String (juce::roundToInt (v)) + " %";
            case Unit::Db:
                if (v <= d.min + 0.01f && d.min <= -40.0f) return "-inf";
                return (v > 0.04f ? "+" : "") + juce::String (v, 1) + " dB";
            case Unit::Ms:      return juce::String (v, v < 10.0f ? 1 : 0) + " ms";
            case Unit::Hz:      return v >= 1000.0f ? juce::String (v / 1000.0f, 1) + " kHz" : juce::String (juce::roundToInt (v)) + " Hz";
            case Unit::Deg:     return juce::String (juce::roundToInt (v)) + juce::String::fromUTF8 ("°");
            case Unit::Cm:      return juce::String (juce::roundToInt (v)) + " cm";
            case Unit::Pan:
            {
                const int p = juce::roundToInt (v);
                return p == 0 ? "C" : (p < 0 ? "L" + juce::String (-p) : "R" + juce::String (p));
            }
            case Unit::Bool:    return v > 0.5f ? "On" : "Off";
            case Unit::Choice:  return d.choices[juce::jlimit (0, d.choices.size() - 1, juce::roundToInt (v))];
            case Unit::Plain:   return (v > 0.5f ? "+" : "") + juce::String (juce::roundToInt (v));
        }
        return juce::String (v);
    }

    juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
    {
        juce::AudioProcessorValueTreeState::ParameterLayout layout;
        for (int i = 0; i < kNumParams; ++i)
        {
            const auto& d = paramDefs()[(size_t) i];
            const juce::ParameterID pid { d.id, 1 };
            if (d.unit == Unit::Bool)
                layout.add (std::make_unique<juce::AudioParameterBool> (pid, d.name, d.def > 0.5f));
            else if (d.unit == Unit::Choice)
                layout.add (std::make_unique<juce::AudioParameterChoice> (pid, d.name, d.choices, (int) d.def));
            else
            {
                auto attrs = juce::AudioParameterFloatAttributes().withStringFromValueFunction ([i] (float v, int) { return valueText (i, v); });
                layout.add (std::make_unique<juce::AudioParameterFloat> (pid, d.name, rangeFor (d), d.def, attrs));
            }
        }
        return layout;
    }

    Values defaultValues()
    {
        Values v {};
        for (int i = 0; i < kNumParams; ++i) v[(size_t) i] = paramDefs()[(size_t) i].def;
        return v;
    }

    std::map<juce::String, float> valuesToMap (const Values& v)
    {
        std::map<juce::String, float> m;
        for (int i = 0; i < kNumParams; ++i) m[paramDefs()[(size_t) i].id] = v[(size_t) i];
        return m;
    }

    void mapToValues (const std::map<juce::String, float>& m, Values& v)
    {
        for (const auto& [k, val] : m)
            if (const int i = paramIndex (k); i >= 0) v[(size_t) i] = juce::jlimit (paramDefs()[(size_t) i].min, paramDefs()[(size_t) i].max, val);
    }
}
