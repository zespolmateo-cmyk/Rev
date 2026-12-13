#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <map>

#ifndef PL
 #define PL(x) juce::String::fromUTF8 (x)
#endif

namespace mrp
{
    enum class Unit { Percent, Db, Ms, Sec, Hz, Mult, Bool, Choice, Plain };

    // Kolejność = indeksy parametrów w silniku (P::...)
    enum P
    {
        pEngine = 0, pType,
        pMix, pOutput,
        pPredelay, pPdSync, pPdNote,
        pTime, pTimeSync, pTimeNote,
        pSize, pAttack,
        pErLevel, pErSize, pDiffusion,
        pTailLevel, pDensity, pLowMult, pLowXover, pHighMult, pHighXover,
        pLowCut, pHighCut,
        pModDepth, pModRate, pWidth,
        pTilt,
        pFreeze,
        pChorusOn, pChorusRate, pChorusDepth, pChorusMix,
        pGateOn, pGateThresh, pGateHold, pGateRelease,
        pTailSup, pTailSupRelease,
        pUnmaskOn, pUnmaskAmount, pUnmaskSens, pUnmaskSpeed, pUnmaskKey, pUnmaskSpread,
        pDrive, pCompAmount, pCompAttack, pCompRelease,
        pBalFront, pBalCenter, pBalLfe, pBalWide, pBalSide, pBalRear, pBalTopF, pBalTopM, pBalTopR,
        pBypass,
        kNumParams
    };

    constexpr int kNumGroups = 9;
    enum Group { gFront = 0, gCenter, gLfe, gWide, gSide, gRear, gTopFront, gTopMid, gTopRear };

    enum Engine { engPrism = 0, engAura };
    enum RoomType { rtHall = 0, rtChamber, rtRoom, rtPlate, rtChurch, rtAmbience, rtStudio, rtArena, kNumTypes };
    enum UnmaskKey { ukInput = 0, ukInputFront, ukSidechain };

    struct ParamDef
    {
        const char* id;
        const char* name;          // UTF-8
        float min, max, def, centre;   // centre > 0 -> skos wokół tej wartości
        Unit unit;
        const char* choices;       // "a|b|c"
    };

    const std::array<ParamDef, kNumParams>& paramDefs();
    int paramIndex (const juce::String& id);
    juce::String groupName (int g);
    juce::StringArray typeNames();
    juce::StringArray engineNames();
    juce::StringArray pdNoteNames();
    juce::StringArray timeNoteNames();
    double pdNoteBeats (int i);      // długość w ćwierćnutach
    double timeNoteBeats (int i);

    juce::NormalisableRange<float> rangeFor (const ParamDef& d);
    juce::String valueText (int index, float real);
    juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    using Values = std::array<float, kNumParams>;
    Values defaultValues();
    std::map<juce::String, float> valuesToMap (const Values& v);
    void mapToValues (const std::map<juce::String, float>& m, Values& v);
}
