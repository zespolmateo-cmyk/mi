#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "MicLibrary.h"
#include <map>

namespace mmm
{
    enum class Unit { Percent, Db, Ms, Hz, Deg, Cm, Pan, Bool, Choice, Plain };

    constexpr int kNumSlots = 4;

    // parametry jednego slotu mikrofonu
    enum SlotParam { sModel = 0, sFilter, sProx, sAxis, sLevel, sPan, sPhase, sOn, sSolo, sDist, kSlotParams };

    enum P
    {
        pSource = 0, pSourceAmt, pInTrim, pRumble, pMicCount,
        kSlotBase,
        pPreOn = kSlotBase + kNumSlots * kSlotParams,
        pPreModel, pPreGain, pPreTrim, pPreHpf, pPreImp, pPrePad, pPreAir, pPreColor, pPreComp, pPrePhase,
        pEqOn, pEqSub, pEq40, pEq160, pEq650, pEq2k5, pEqAirFreq, pEqAirGain,
        pWidth, pMix, pOutput, pAutoGain, pHQ, pBypass,
        kNumParams
    };

    constexpr int sp (int slot, int k) { return kSlotBase + slot * kSlotParams + k; }

    struct ParamDef
    {
        juce::String id, name;
        float min, max, def, centre;
        Unit unit;
        juce::StringArray choices;
    };

    const std::vector<ParamDef>& paramDefs();
    int paramIndex (const juce::String& id);
    juce::NormalisableRange<float> rangeFor (const ParamDef& d);
    juce::String valueText (int index, float real);
    juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    juce::StringArray rumbleNames();
    double rumbleHz (int i);
    juce::StringArray airFreqNames();
    double airFreqHz (int i);
    juce::StringArray hpfNames();
    double hpfHz (int i);

    using Values = std::array<float, kNumParams>;
    Values defaultValues();
    std::map<juce::String, float> valuesToMap (const Values& v);
    void mapToValues (const std::map<juce::String, float>& m, Values& v);

    juce::Colour slotColour (int slot);
}
