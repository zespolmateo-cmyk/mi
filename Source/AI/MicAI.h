#pragma once

#include "Common/Params.h"
#include "AIAnalyzer.h"

namespace mmm
{
    // AI dobór mikrofonu: dopasowuje widmo nagrania do docelowego balansu dla materiału i charakteru,
    // przeszukując modele, bliskość, oś i filtry; dobiera preamp, kompresję i pasmo AIR.
    struct MicAI
    {
        struct Suggestion
        {
            Values values {};
            juce::String name, explanation;
            bool ok = false;
        };

        static juce::StringArray targets();
        static juce::StringArray characters();
        static Suggestion suggest (const AnalysisResult& r, int target, int character, const Values& current, std::atomic<float>* progress);
    };
}
