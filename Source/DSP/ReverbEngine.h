#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include "Common/Params.h"
#include "Common/Speakers.h"
#include "Biquad.h"
#include "Unmasker.h"
#include <vector>
#include <atomic>

namespace mrp
{
    // ---- linia opóźniająca z interpolacją -----------------------------------------------------
    struct DelayLine
    {
        std::vector<float> d;
        int mask = 0, pos = 0;
        void allocate (int minSize)
        {
            int n = 1; while (n < minSize + 4) n <<= 1;
            d.assign ((size_t) n, 0.0f); mask = n - 1; pos = 0;
        }
        void clear() { std::fill (d.begin(), d.end(), 0.0f); }
        inline void write (float x) noexcept { pos = (pos + 1) & mask; d[(size_t) pos] = x; }
        inline float read (float delay) const noexcept           // delay >= 0 (próbki)
        {
            const int i = (int) delay;
            const float f = delay - (float) i;
            const float a = d[(size_t) ((pos - i) & mask)], b = d[(size_t) ((pos - i - 1) & mask)];
            return a + f * (b - a);
        }
        inline float readInt (int delay) const noexcept { return d[(size_t) ((pos - delay) & mask)]; }
    };

    struct Allpass
    {
        std::vector<float> b;
        int len = 1, pos = 0;
        float g = 0.5f;
        void allocate (int maxLen) { b.assign ((size_t) std::max (2, maxLen), 0.0f); pos = 0; }
        void setLength (int l) { len = juce::jlimit (1, (int) b.size(), l); if (pos >= len) pos = 0; }
        void clear() { std::fill (b.begin(), b.end(), 0.0f); }
        inline float process (float x) noexcept
        {
            const float dl = b[(size_t) pos];
            const float y = dl - g * x;
            b[(size_t) pos] = x + g * y;
            if (++pos >= len) pos = 0;
            return y;
        }
    };

    // ---- parametry wyliczone dla bloku ------------------------------------------------------------
    struct DerivedParams
    {
        int engine = engPrism, type = rtHall;
        float mix = 0.3f, outGain = 1.0f;
        float predelaySamples = 0.0f, timeSec = 2.0f;
        float size01 = 0.6f, attack01 = 0.3f;
        float erGain = 0.7f, erSize01 = 0.5f, diffusion01 = 0.7f;
        float tailGain = 1.0f, density01 = 0.7f, lowMult = 1.2f, lowX = 250.0f, highMult = 0.6f, highX = 5000.0f;
        float lowCut = 80.0f, highCut = 14000.0f;
        float modDepth01 = 0.25f, modRate = 0.6f, width01 = 0.66f;
        float tilt = 0.0f;
        bool freeze = false;
        bool chorusOn = false; float chorusRate = 0.8f, chorusDepth01 = 0.4f, chorusMix01 = 0.5f;
        bool gateOn = false; float gateThreshDb = -40.0f, gateHoldMs = 150.0f, gateReleaseMs = 80.0f;
        float tailSup01 = 0.0f, tailSupRelMs = 400.0f;
        bool unmaskOn = true; float unmaskAmount01 = 0.4f, unmaskSens01 = 0.5f, unmaskSpeed01 = 0.5f, unmaskSpread01 = 0.6f; int unmaskKey = ukInput;
        float drive01 = 0.0f, comp01 = 0.0f, compAttackMs = 10.0f, compReleaseMs = 150.0f;
        float groupGain[kNumGroups] { 1, 1, 0, 1, 1, 1, 1, 1, 1 };
        bool bypass = false;

        static DerivedParams from (const Values& v, double fs, double bpm);
    };

    class ReverbEngine
    {
    public:
        static constexpr int kLines = 16, kZones = 4, kTaps = 24, kSub = 32;

        void prepare (double sampleRate, int maxBlock, const juce::AudioChannelSet& inSet, const juce::AudioChannelSet& outSet);
        void reset();

        // in: numIn kanałów (może być ta sama pamięć co out - wejście jest kopiowane), out: numOut kanałów
        void process (const float* const* in, int numIn, float* const* out, int numOut, int n,
                      const float* const* sidechain, int numSc, const Values& v, double bpm) noexcept;

        const SpeakerLayout& getOutputLayout() const { return outLayout; }
        const SpeakerLayout& getInputLayout() const  { return inLayout; }

        // ---- dla GUI (atomowe) ----
        std::atomic<float> meter[kMaxChannels];      // poziom pogłosu (RMS, liniowo)
        std::atomic<float> outPeak[kMaxChannels];
        std::atomic<float> unmaskDb[Unmasker::kBands];
        std::atomic<float> keyLevel { 0.0f }, gateGain { 1.0f }, duckGain { 1.0f }, compGr { 0.0f };
        std::atomic<float> freezeAmount { 0.0f };

    private:
        void updateTables (const DerivedParams& p);
        void computeOutputMatrix (float width01);
        float panGain (float az, float el, int spk, float sharp) const;

        double fs = 48000.0;
        SpeakerLayout inLayout, outLayout;
        float zoneW[kMaxChannels][kZones] {};          // wejście -> strefy
        static constexpr float zoneAz[kZones] = { -45.0f, 45.0f, -135.0f, 135.0f };

        // strefy wejściowe
        DelayLine zoneBuf[kZones];
        Biquad zoneHp[kZones][2], zoneLp[kZones][2];
        Allpass diff[kZones][4];
        int numDiff = 2;

        // wczesne odbicia
        struct Tap { float delay = 0.0f, gain = 0.0f; int spk[3] { 0, 0, 0 }; float g[3] {}; int numSpk = 0; };
        Tap taps[kZones][kTaps];
        Allpass erAp[kMaxChannels][2];

        // atak (narastanie)
        float attackDelay[6] {}, attackW[6] {};

        // FDN
        DelayLine line[kLines];
        float lineLen[kLines] {}, lineTarget[kLines] {};
        float lpL[kLines] {}, lpH[kLines] {};
        float gLow[kLines] {}, gMid[kLines] {}, gHigh[kLines] {};
        float cL = 0.0f, cH = 0.0f;
        double lfoPhase[kLines] {};
        float lfoRate[kLines] {};
        float inj[kZones][kLines] {};
        float outW[kMaxChannels][kLines] {};
        float lineDirAz[kLines] {}, lineDirEl[kLines] {};

        // stan pochodny
        float pdSmooth = 0.0f, freezeSmooth = 0.0f, mixSmooth = 0.3f, outSmooth = 1.0f, bypassSmooth = 0.0f;
        float groupSmooth[kNumGroups] {};
        int lastType = -1, lastEngine = -1;
        float lastErSize = -1.0f, lastWidth = -1.0f, lastSize = -1.0f, lastAttack = -1.0f, lastDiff = -1.0f, lastDensity = -1.0f;

        // efekty wyjściowe
        Biquad tiltLo[kMaxChannels], tiltHi[kMaxChannels];
        float lastTilt = 999.0f;
        Unmasker unmasker;
        DelayLine chorusBuf[kMaxChannels];
        double chorusPhase = 0.0;
        Biquad lfeLp[2];
        float keyEnv = 0.0f, gateEnv = 1.0f, gateHoldCount = 0.0f, duckEnv = 0.0f, compEnvDb = -120.0f, compGainDb = 0.0f;
        float meterAcc[kMaxChannels] {}, peakAcc[kMaxChannels] {};
        int meterCount = 0;

        // bufory robocze
        juce::AudioBuffer<float> dryCopy, wetBuf, scratch;
        std::vector<float> keyMono, wetMono;
    };
}
