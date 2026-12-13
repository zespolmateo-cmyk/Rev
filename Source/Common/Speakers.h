#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include "Params.h"

namespace mrp
{
    constexpr int kMaxChannels = 16;

    struct Speaker
    {
        float az = 0.0f, el = 0.0f;   // stopnie: azymut (+ = prawo), elewacja
        int group = gFront;
        bool lfe = false;
        juce::String label;
    };

    struct SpeakerLayout
    {
        int num = 2;
        Speaker s[kMaxChannels];
        juce::String name = "Stereo";

        static SpeakerLayout fromChannelSet (const juce::AudioChannelSet& set);
        static SpeakerLayout stereo();
        bool hasGroup (int g) const;
        int  numMains() const;
    };

    // Formaty obsługiwane przez wtyczkę (wyjście)
    juce::Array<juce::AudioChannelSet> supportedOutputSets();
}
