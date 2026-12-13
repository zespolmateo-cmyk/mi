#pragma once

#include "Common/Params.h"

namespace mmm
{
    struct Preset
    {
        juce::String name, category, note;
        std::map<juce::String, float> values;   // tylko ustawione parametry (reszta domyślna)
        bool user = false;
        juce::File file;
    };

    class PresetLibrary
    {
    public:
        PresetLibrary();
        int size() const { return (int) presets.size(); }
        const Preset& operator[] (int i) const { return presets[(size_t) i]; }
        int indexOf (const juce::String& name) const;
        juce::StringArray categories() const;

        // wartości presetu; mikrofon źródłowy, wejście, wyjście, jakość i auto gain zostają z bieżących ustawień
        Values valuesFor (int index, const Values& current) const;

        void saveUser (const juce::String& name, const Values& v);
        void rescanUser();
        static juce::File userDir();

    private:
        void buildFactory();
        std::vector<Preset> presets;
        int numFactory = 0;
    };
}
