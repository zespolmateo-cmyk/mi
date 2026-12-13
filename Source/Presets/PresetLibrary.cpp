#include "PresetLibrary.h"

namespace mmm
{
    namespace
    {
        // budowniczy presetu fabrycznego
        struct FP
        {
            Preset p;
            int mics = 0;
            FP (const char* cat, const char* name, const char* note = "")
            {
                p.category = PL (cat); p.name = PL (name); p.note = PL (note);
                p.values["pre_on"] = 0.0f;
            }
            FP& mic (const char* model, float level = 0, float pan = 0, int filter = 0, float prox = 0, float axis = 0, float dist = 0, bool phase = false)
            {
                const juce::String s = "s" + juce::String (mics + 1) + "_";
                const int m = micIndex (model);
                jassert (m >= 0);
                p.values[s + "model"] = (float) juce::jmax (0, m);
                p.values[s + "level"] = level; p.values[s + "pan"] = pan; p.values[s + "filter"] = (float) filter;
                p.values[s + "prox"] = prox; p.values[s + "axis"] = axis; p.values[s + "dist"] = dist;
                p.values[s + "phase"] = phase ? 1.0f : 0.0f; p.values[s + "on"] = 1.0f; p.values[s + "solo"] = 0.0f;
                ++mics;
                p.values["mic_count"] = (float) (mics - 1);
                return *this;
            }
            FP& pre (const char* model, float gain = 45, float color = 50, float comp = 0, int hpf = 0, int air = 0, int imp = 0)
            {
                int idx = 0;
                for (int i = 0; i < numPreamps(); ++i) if (juce::String (preampModels()[(size_t) i].name) == model) idx = i;
                p.values["pre_on"] = 1.0f; p.values["pre_model"] = (float) idx; p.values["pre_gain"] = gain;
                p.values["pre_color"] = color; p.values["pre_comp"] = comp; p.values["pre_hpf"] = (float) hpf;
                p.values["pre_air"] = (float) air; p.values["pre_imp"] = (float) imp;
                return *this;
            }
            FP& eq (float sub, float b40, float b160, float b650, float b2k5, int airFreq, float airGain)
            {
                p.values["eq_on"] = 1.0f; p.values["eq_sub"] = sub; p.values["eq_40"] = b40; p.values["eq_160"] = b160;
                p.values["eq_650"] = b650; p.values["eq_2k5"] = b2k5; p.values["eq_air_freq"] = (float) airFreq; p.values["eq_air_gain"] = airGain;
                return *this;
            }
            FP& width (float w) { p.values["width"] = w; return *this; }
            FP& mix (float m) { p.values["mix"] = m; return *this; }
        };
    }

    PresetLibrary::PresetLibrary()
    {
        buildFactory();
        rescanUser();
    }

    void PresetLibrary::buildFactory()
    {
        std::vector<FP> f;
        auto add = [&f] (FP x) { f.push_back (std::move (x)); };

        // ---------------- WOKAL ----------------
        add (FP ("Wokal", "Wokal - Lampowy klasyk 47", "Gęsty, ciepły wokal z prezencją").mic ("M-47K").pre ("M-73 Brit", 52));
        add (FP ("Wokal", "Wokal - Pop jasny 800", "Błyszczący, nowoczesny pop").mic ("M-800", 0, 0, 0, 10).pre ("M-737 Tube", 45, 55, 20, 1, 1));
        add (FP ("Wokal", "Wokal - R&B gładki 251", "Powietrzna góra i gładki środek").mic ("M-251").pre ("M-88 Modern", 48, 50, 15));
        add (FP ("Wokal", "Wokal - Oddech i powietrze 12", "Oddechowy, intymny wokal").mic ("M-12").pre ("M-737 Tube", 44).eq (0, 0, 0, 0, 0, 4, 5));
        add (FP ("Wokal", "Wokal - Nowoczesny czysty 103", "Bezpośredni, czysty, prezencja").mic ("M-103").pre ("M-HV Clean", 45, 50, 25));
        add (FP ("Wokal", "Wokal - Studyjny standard 87", "Uniwersalny, łatwo siada w miksie").mic ("M-87 Vintage").pre ("M-73 Brit", 48));
        add (FP ("Wokal", "Wokal - Rock 7 + 47 FET", "Mięsisty rockowy wokal").mic ("M-7").mic ("M-47 FET", -4).pre ("M-312 US", 60, 55, 25));
        add (FP ("Wokal", "Wokal - Ciepły duet 67 + 7", "Lampowe ciepło z dynamiczną gęstością").mic ("M-67 NOS").mic ("M-7", -6).pre ("M-B1 Green", 50));
        add (FP ("Wokal", "Wokal - Gruby i jasny 47 + 800", "Dół z 47, powietrze z 800").mic ("M-47K").mic ("M-800", -5).pre ("M-73 Brit", 50, 45, 15));
        add (FP ("Wokal", "Wokal - Crooner 77DX", "Ciemny, jedwabisty, blisko").mic ("M-77DX", 0, 0, 0, 30).pre ("M-60 Valve", 52));
        add (FP ("Wokal", "Wokal - Vintage lata 60.", "Rocznikowy dynamiczny przez stary stół").mic ("M-545").pre ("M-69 Desk", 60));
        add (FP ("Wokal", "Wokal - Szept / ASMR", "Bardzo blisko, czysto i miękko").mic ("M-103", 0, 0, 0, 60).pre ("M-HV Clean", 45, 50, 30));
        add (FP ("Wokal", "Wokal - Chórki szerokie", "Dwa mikrofony rozłożone w stereo").mic ("M-87 Vintage", 0, -45).mic ("M-12", -1, 45, 0, 0, 0, 3).pre ("M-737 Tube", 45));
        add (FP ("Wokal", "Wokal - Na żywo 58", "Klasyczny wokal sceniczny").mic ("M-58").pre ("M-312 US", 50, 50, 20));

        // ---------------- RAP / HIP-HOP ----------------
        add (FP ("Rap / Hip-hop", "Rap - Klasyka 7 Presence", "Ciepły dynamiczny z prezencją").mic ("M-7", 0, 0, 2).pre ("M-73 Red", 55, 50, 35));
        add (FP ("Rap / Hip-hop", "Rap - Jasny przód 800 + 58", "Przebija każdy bit").mic ("M-800").mic ("M-58", -8).pre ("M-Sculpt", 48, 75, 30));
        add (FP ("Rap / Hip-hop", "Rap - Ciemny i mocny 47 FET", "Zwarty dół, twardy przód").mic ("M-47 FET", 0, 0, 0, 20).pre ("M-28 Blue", 60, 55, 30));
        add (FP ("Rap / Hip-hop", "Rap - Trap błysk 103", "Nowoczesny, jasny, kompresja").mic ("M-103", 0, 0, 0, 15).pre ("M-737 Tube", 48, 50, 40, 1, 1));

        // ---------------- LEKTOR / PODCAST ----------------
        add (FP ("Lektor / Podcast", "Lektor - Radio FM 20", "Głos radiowy, bez efektu zbliżeniowego").mic ("M-20").pre ("M-Sculpt", 50, 70, 40));
        add (FP ("Lektor / Podcast", "Lektor - Podcast 7", "Klasyczny podcast, obcięty bas").mic ("M-7", 0, 0, 1).pre ("M-73 Brit", 50, 50, 35));
        add (FP ("Lektor / Podcast", "Lektor - Ciepły narrator 77DX", "Głęboki, aksamitny głos").mic ("M-77DX", 0, 0, 1, 10).pre ("M-737 Tube", 46));
        add (FP ("Lektor / Podcast", "Lektor - Audiobook 103", "Czysty i naturalny").mic ("M-103", 0, 0, 1).pre ("M-HV Clean", 45, 50, 20));
        add (FP ("Lektor / Podcast", "Lektor - Reklama jasna", "Przebojowy głos reklamowy").mic ("M-414 US").pre ("M-88 Modern", 48, 50, 35, 0, 1));

        // ---------------- GITARA AKUSTYCZNA ----------------
        add (FP ("Gitara akustyczna", "Akustyk - Para 84 + 47", "Szczegół i ciało w stereo").mic ("M-84", 0, -40).mic ("M-47K", -2, 40, 0, 0, 0, 4).pre ("M-73 Brit", 46));
        add (FP ("Gitara akustyczna", "Akustyk - Błysk 451", "Jasny strum").mic ("M-451", 0, 0, 1).pre ("M-312 US", 45));
        add (FP ("Gitara akustyczna", "Akustyk - Ciepły K54", "Lampowy, szybki atak").mic ("M-K54").pre ("M-73 Brit", 48));
        add (FP ("Gitara akustyczna", "Akustyk - Wstęga + 56", "Miękko i szczegółowo").mic ("M-121", 0, -30).mic ("M-56", -1, 30).pre ("M-737 Tube", 45));
        add (FP ("Gitara akustyczna", "Akustyk - Pop 800", "Błyszcząca gitara do popu").mic ("M-800", 0, 0, 0, 0, 15).pre ("M-737 Tube", 45));

        // ---------------- GITARA ELEKTRYCZNA ----------------
        add (FP ("Gitara elektryczna", "Gitara el. - Klasyk 57", "Najbardziej znane brzmienie gitary").mic ("M-57").pre ("M-312 US", 60));
        add (FP ("Gitara elektryczna", "Gitara el. - Duet 57 + 121", "Atak 57 i ciało wstęgi").mic ("M-57").mic ("M-121", -3).pre ("M-73 Brit", 55));
        add (FP ("Gitara elektryczna", "Gitara el. - Gładka 409", "Gładka góra, czysty dół").mic ("M-409U").pre ("M-69 Desk", 55));
        add (FP ("Gitara elektryczna", "Gitara el. - Gruba 421S + 160", "Ciężkie przestery").mic ("M-421S").mic ("M-160", -2).pre ("M-28 Blue", 58));
        add (FP ("Gitara elektryczna", "Gitara el. - Vintage crunch", "Germanowy brud lat 60.").mic ("M-545").pre ("M-GE Germanium", 75, 70));
        add (FP ("Gitara elektryczna", "Gitara el. - Szeroka stereo", "57 w lewo, wstęga w prawo").mic ("M-57", 0, -60).mic ("M-121", -2, 60, 0, 0, 0, 5).pre ("M-312 US", 55).width (120));

        // ---------------- BAS ----------------
        add (FP ("Bas", "Bas - Wzmacniacz 47 FET", "Pełny, zwarty bas").mic ("M-47 FET").pre ("M-B1 Green", 52));
        add (FP ("Bas", "Bas - 20 + 421", "Klasyczne combo na wzmacniacz basowy").mic ("M-20").mic ("M-421B", -3).pre ("M-73 Brit", 52));
        add (FP ("Bas", "Bas - Mięsisty 88", "Bogaty dolny środek").mic ("M-88", 0, 0, 0, 20).pre ("M-73 Brit", 55));

        // ---------------- PERKUSJA ----------------
        add (FP ("Perkusja", "Stopa - Nowoczesna 6", "Gotowa do miksu, klik i dół").mic ("M-6").pre ("M-312 US", 55).eq (2, 0, 0, 0, 0, 0, 0));
        add (FP ("Perkusja", "Stopa - Klasyczna 112", "Dół i klik").mic ("M-112").pre ("M-73 Brit", 50));
        add (FP ("Perkusja", "Stopa - Rock 52 + SUB", "Głęboko i mocno").mic ("M-52").mic ("M-SUB", -6).pre ("M-28 Blue", 55));
        add (FP ("Perkusja", "Stopa - Vintage 12A", "Okrągła stopa z lat 60.").mic ("M-12A").pre ("M-60 Valve", 55));
        add (FP ("Perkusja", "Stopa - 47 FET Kick", "Lampowy klasyk na stopę").mic ("M-47 FET", 0, 0, 2).pre ("M-B1 Green", 55));
        add (FP ("Perkusja", "Werbel - Klasyk 57", "Trzask i ciało").mic ("M-57").pre ("M-312 US", 55));
        add (FP ("Perkusja", "Werbel - 57 + 84", "Atak i sprężyny").mic ("M-57").mic ("M-84", -8).pre ("M-312 US", 55));
        add (FP ("Perkusja", "Werbel - Jasny 604", "Werbel przebijający miks").mic ("M-604", 0, 0, 2).pre ("M-69 Desk", 52));
        add (FP ("Perkusja", "Tomy - 421", "Pełne tomy").mic ("M-421B", 0, 0, 1).pre ("M-312 US", 55));
        add (FP ("Perkusja", "Tomy - Kompaktowy 4", "Głębokie tomy z atakiem").mic ("M-4").pre ("M-28 Blue", 52));
        add (FP ("Perkusja", "Overheady - Para 414", "Klasyczna para stereo").mic ("M-414 US", 0, -70).mic ("M-414 US", 0, 70, 0, 0, 0, 3).pre ("M-73 Brit", 46));
        add (FP ("Perkusja", "Overheady - Wstęgi 4038", "Gładkie talerze").mic ("M-4038").pre ("M-73 Brit", 50));
        add (FP ("Perkusja", "Overheady - Jasne 451", "Błysk talerzy").mic ("M-451", 0, 0, 2).pre ("M-312 US", 45));
        add (FP ("Perkusja", "Room - Wstęga 160", "Pomieszczenie z charakterem").mic ("M-160").pre ("M-GE Germanium", 60, 60, 40));

        // ---------------- FORTEPIAN / SMYCZKI / DĘTE ----------------
        add (FP ("Fortepian", "Fortepian - Para 414", "Klasyczna para").mic ("M-414 US", 0, -60).mic ("M-414 US", 0, 60, 0, 0, 0, 4).pre ("M-HV Clean", 45));
        add (FP ("Fortepian", "Fortepian - Ciepły 67 + 84", "Ciepło i szczegół").mic ("M-67 NOS", 0, -50).mic ("M-84", -2, 50).pre ("M-737 Tube", 45));
        add (FP ("Fortepian", "Fortepian - Lśniący 12 + 251", "Lampowy połysk").mic ("M-12", 0, -50).mic ("M-251", 0, 50, 0, 0, 0, 3).pre ("M-737 Tube", 45));
        add (FP ("Smyczki / Dęte", "Smyczki - K54 + 103", "Szybki atak i prezencja").mic ("M-K54", 0, -40).mic ("M-103", -2, 40).pre ("M-737 Tube", 45));
        add (FP ("Smyczki / Dęte", "Dęte - Wstęga 77DX", "Okrągłe, ciepłe blachy").mic ("M-77DX").pre ("M-73 Brit", 50));
        add (FP ("Smyczki / Dęte", "Dęte - Nowoczesna wstęga 121", "Naturalne saksofony i trąbki").mic ("M-121").pre ("M-88 Modern", 48));

        // ---------------- KREATYWNE ----------------
        add (FP ("Kreatywne", "Kreatywne - Telefon / krótkofalówka", "Wąskie pasmo i brud").mic ("M-409N", 0, 0, 3, -60).pre ("M-GE Germanium", 85, 80).eq (0, -6, -4, 6, 3, 0, 0));
        add (FP ("Kreatywne", "Kreatywne - Tył mikrofonu 180", "Ciemny, odległy charakter").mic ("M-47K", 0, 0, 0, 0, 180).pre ("M-73 Brit", 50));
        add (FP ("Kreatywne", "Kreatywne - Ściana dźwięku 4 mikrofony", "Cztery mikrofony szeroko").mic ("M-47K", 0, -30).mic ("M-7", -3, 30).mic ("M-121", -4, -70).mic ("M-800", -5, 70).pre ("M-73 Brit", 55).width (130));
        add (FP ("Kreatywne", "Kreatywne - Grzebień fazowy", "Ten sam model w dwóch odległościach").mic ("M-47K").mic ("M-47K", 0, 0, 0, 0, 0, 12));
        add (FP ("Kreatywne", "Kreatywne - Radio lat 50.", "Wstęga przez przesterowaną lampę").mic ("M-77DX", 0, 0, 3).pre ("M-60 Valve", 80, 70));
        add (FP ("Kreatywne", "Kreatywne - Ósemka odwrócona", "Ciemniejszy tylny listek ósemki, faza skorygowana Ø").mic ("M-121", 0, 0, 0, 0, 180, 0, true).mic ("M-87 Vintage", -3));

        add (FP ("Start", "Neutralny start", "Jeden mikrofon, bez kolorów").mic ("M-4050").pre ("M-HV Clean", 45));

        presets.clear();
        for (auto& x : f) presets.push_back (std::move (x.p));
        numFactory = (int) presets.size();
    }

    int PresetLibrary::indexOf (const juce::String& name) const
    {
        for (int i = 0; i < size(); ++i) if (presets[(size_t) i].name == name) return i;
        return -1;
    }

    juce::StringArray PresetLibrary::categories() const
    {
        juce::StringArray c;
        for (const auto& p : presets) c.addIfNotAlreadyThere (p.category);
        return c;
    }

    Values PresetLibrary::valuesFor (int index, const Values& current) const
    {
        auto v = defaultValues();
        for (int s = 0; s < kNumSlots; ++s) v[(size_t) sp (s, sOn)] = 1.0f;
        mapToValues (presets[(size_t) index].values, v);
        for (int k : { (int) pSource, (int) pSourceAmt, (int) pInTrim, (int) pOutput, (int) pHQ, (int) pAutoGain, (int) pBypass })
            v[(size_t) k] = current[(size_t) k];
        return v;
    }

    juce::File PresetLibrary::userDir()
    {
        return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Mateo").getChildFile ("Mateo Mic Modeler").getChildFile ("Presets");
    }

    void PresetLibrary::saveUser (const juce::String& name, const Values& v)
    {
        auto dir = userDir();
        dir.createDirectory();
        juce::XmlElement x ("MMPRESET");
        x.setAttribute ("name", name);
        for (const auto& [k, val] : valuesToMap (v))
        {
            auto* e = x.createNewChildElement ("P");
            e->setAttribute ("id", k);
            e->setAttribute ("v", val);
        }
        x.writeTo (dir.getChildFile (juce::File::createLegalFileName (name) + ".mmpreset"));
        rescanUser();
    }

    void PresetLibrary::rescanUser()
    {
        presets.resize ((size_t) numFactory);
        for (const auto& f : userDir().findChildFiles (juce::File::findFiles, false, "*.mmpreset"))
            if (auto x = juce::XmlDocument::parse (f))
            {
                Preset p;
                p.name = x->getStringAttribute ("name", f.getFileNameWithoutExtension());
                p.category = PL ("Użytkownika");
                p.user = true; p.file = f;
                for (auto* e : x->getChildWithTagNameIterator ("P"))
                    p.values[e->getStringAttribute ("id")] = (float) e->getDoubleAttribute ("v");
                presets.push_back (std::move (p));
            }
    }
}
