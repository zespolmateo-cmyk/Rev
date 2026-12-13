#pragma once

#include "AIAnalyzer.h"
#include "Common/Params.h"

namespace mrp
{
    // AI REVERB ASSIST: analiza materiału -> silnik, typ, czas (z tempem), predelay, barwa,
    // odmaskowanie, balans surround, efekty kreatywne; poziom pogłosu z symulacji silnika na nagraniu.
    class ReverbAI
    {
    public:
        enum Target { leadVocal = 0, backingVocals, dialog, drums, guitarPiano, orchestra, synthPad, fullMix, soundDesign, numTargets };
        enum Character { natural = 0, lush, intimate, darkVintage, brightModern, creative, numCharacters };

        static juce::StringArray targetNames();
        static juce::StringArray characterNames();

        struct Suggestion
        {
            Values values {};
            juce::String name, explanation;
            juce::StringArray effects;          // zastosowane efekty AI
            float presenceTargetDb = -12.0f, presenceDb = -100.0f;
        };

        static Suggestion suggest (const AnalysisResult& r, int target, int character, const Values& current,
                                   double bpm, int numOutputChannels, std::atomic<float>* progress = nullptr);

        // poziom pogłosu względem suchego sygnału (dB) dla ustawień - używane też w testach
        static float measurePresence (const AnalysisResult& r, const Values& v, double bpm);
    };
}
