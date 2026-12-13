#include "ReverbEngine.h"
#include "FastMath.h"
#include <cmath>
#include <algorithm>

namespace mrp
{
    namespace
    {
        constexpr float kPi = 3.14159265358979f;
        inline float dbToLin (float db) { return db <= -59.9f ? 0.0f : std::pow (10.0f, db / 20.0f); }
        inline float hsign (int r, int c) { int x = r & c, n = 0; while (x) { n += x & 1; x >>= 1; } return (n & 1) ? -1.0f : 1.0f; }

        // szybka transformata Walsha-Hadamarda (16), znormalizowana
        inline void fwht16 (float* v) noexcept
        {
            for (int h = 1; h < 16; h <<= 1)
                for (int i = 0; i < 16; i += h << 1)
                    for (int j = i; j < i + h; ++j)
                    {
                        const float a = v[j], b = v[j + h];
                        v[j] = a + b; v[j + h] = a - b;
                    }
            for (int i = 0; i < 16; ++i) v[i] *= 0.25f;
        }

        struct Rng
        {
            juce::uint32 s;
            explicit Rng (juce::uint32 seed) : s (seed * 2654435761u + 12345u) {}
            float next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (s & 0xffffff) / 16777216.0f; }
        };

        // długości linii FDN (ms) - wzajemnie niewspółmierne
        constexpr float kLineMs[16] = { 29.7f, 37.1f, 41.1f, 43.7f, 47.3f, 53.1f, 59.3f, 61.7f,
                                        67.1f, 71.3f, 73.9f, 79.7f, 83.3f, 89.1f, 97.3f, 101.9f };
        constexpr float kTypeLen[kNumTypes] = { 1.0f, 0.72f, 0.48f, 0.58f, 1.38f, 0.38f, 0.6f, 1.62f };
        constexpr float kTypeEr[kNumTypes]  = { 90.0f, 55.0f, 30.0f, 12.0f, 140.0f, 22.0f, 38.0f, 180.0f };
        constexpr float kLateScale = 4.2f;
    }

    // =================================================================================================
    DerivedParams DerivedParams::from (const Values& v, double fs, double bpm)
    {
        DerivedParams p;
        bpm = juce::jlimit (30.0, 300.0, bpm);
        auto b = [&v] (int i) { return v[(size_t) i] > 0.5f; };
        p.engine = juce::roundToInt (v[pEngine]);
        p.type = juce::jlimit (0, kNumTypes - 1, juce::roundToInt (v[pType]));
        p.mix = v[pMix] * 0.01f;
        p.outGain = dbToLin (v[pOutput]);
        float pdMs = v[pPredelay];
        if (b (pPdSync)) pdMs = (float) (pdNoteBeats (juce::roundToInt (v[pPdNote])) * 60000.0 / bpm);
        p.predelaySamples = (float) (juce::jlimit (0.0f, 1000.0f, pdMs) * 0.001 * fs);
        p.timeSec = v[pTime];
        if (b (pTimeSync)) p.timeSec = (float) juce::jlimit (0.1, 30.0, timeNoteBeats (juce::roundToInt (v[pTimeNote])) * 60.0 / bpm);
        p.size01 = (v[pSize] - 10.0f) / 90.0f;
        p.attack01 = v[pAttack] * 0.01f;
        p.erGain = v[pErLevel] <= -47.9f ? 0.0f : std::pow (10.0f, v[pErLevel] / 20.0f);
        p.erSize01 = v[pErSize] * 0.01f;
        p.diffusion01 = v[pDiffusion] * 0.01f;
        p.tailGain = v[pTailLevel] <= -47.9f ? 0.0f : std::pow (10.0f, v[pTailLevel] / 20.0f);
        p.density01 = v[pDensity] * 0.01f;
        p.lowMult = v[pLowMult]; p.lowX = v[pLowXover]; p.highMult = v[pHighMult]; p.highX = v[pHighXover];
        p.lowCut = v[pLowCut]; p.highCut = v[pHighCut];
        p.modDepth01 = v[pModDepth] * 0.01f; p.modRate = v[pModRate]; p.width01 = v[pWidth] / 150.0f;
        p.tilt = v[pTilt];
        p.freeze = b (pFreeze);
        p.chorusOn = b (pChorusOn); p.chorusRate = v[pChorusRate]; p.chorusDepth01 = v[pChorusDepth] * 0.01f; p.chorusMix01 = v[pChorusMix] * 0.01f;
        p.gateOn = b (pGateOn); p.gateThreshDb = v[pGateThresh]; p.gateHoldMs = v[pGateHold]; p.gateReleaseMs = v[pGateRelease];
        p.tailSup01 = v[pTailSup] * 0.01f; p.tailSupRelMs = v[pTailSupRelease];
        p.unmaskOn = b (pUnmaskOn); p.unmaskAmount01 = v[pUnmaskAmount] * 0.01f; p.unmaskSens01 = v[pUnmaskSens] * 0.01f;
        p.unmaskSpeed01 = v[pUnmaskSpeed] * 0.01f; p.unmaskKey = juce::roundToInt (v[pUnmaskKey]); p.unmaskSpread01 = v[pUnmaskSpread] * 0.01f;
        p.drive01 = v[pDrive] * 0.01f; p.comp01 = v[pCompAmount] * 0.01f; p.compAttackMs = v[pCompAttack]; p.compReleaseMs = v[pCompRelease];
        for (int g = 0; g < kNumGroups; ++g) p.groupGain[g] = dbToLin (v[(size_t) (pBalFront + g)]);
        p.bypass = b (pBypass);
        return p;
    }

    // =================================================================================================
    void ReverbEngine::prepare (double sampleRate, int maxBlock, const juce::AudioChannelSet& inSet, const juce::AudioChannelSet& outSet)
    {
        fs = sampleRate;
        inLayout = SpeakerLayout::fromChannelSet (inSet);
        outLayout = SpeakerLayout::fromChannelSet (outSet);

        // wejście -> 4 strefy kierunkowe
        for (int c = 0; c < kMaxChannels; ++c) for (int z = 0; z < kZones; ++z) zoneW[c][z] = 0.0f;
        for (int c = 0; c < inLayout.num; ++c)
        {
            const auto& s = inLayout.s[c];
            if (s.lfe) continue;
            if (inLayout.num == 1) { zoneW[c][0] = zoneW[c][1] = 0.7071f; continue; }
            float e = 0.0f;
            for (int z = 0; z < kZones; ++z)
            {
                const float d = std::cos ((s.az - zoneAz[z]) * kPi / 180.0f);
                zoneW[c][z] = d > 0.0f ? d * d : 0.0f;
                e += zoneW[c][z] * zoneW[c][z];
            }
            const float k = e > 0.0f ? 1.0f / std::sqrt (e) : 0.0f;
            for (int z = 0; z < kZones; ++z) zoneW[c][z] *= k;
        }

        for (int z = 0; z < kZones; ++z)
        {
            zoneBuf[z].allocate ((int) (fs * 1.8));
            for (auto& a : diff[z]) a.allocate ((int) (fs * 0.05));
        }
        for (int s = 0; s < kMaxChannels; ++s)
        {
            erAp[s][0].allocate ((int) (fs * 0.012));
            erAp[s][1].allocate ((int) (fs * 0.016));
            chorusBuf[s].allocate ((int) (fs * 0.06));
        }
        const int maxLine = (int) (fs * 0.001 * kLineMs[15] * 2.05f * 1.62f * 1.1f) + (int) (fs * 0.004) + 8;
        for (auto& l : line) l.allocate (maxLine);

        // kierunki linii: 12 w poziomie co 30°, 4 uniesione
        for (int l = 0; l < kLines; ++l)
        {
            if (l < 12) { lineDirAz[l] = (float) l * 30.0f - 180.0f; lineDirEl[l] = 0.0f; }
            else        { lineDirAz[l] = -135.0f + (float) (l - 12) * 90.0f; lineDirEl[l] = 50.0f; }
            lfoRate[l] = 0.62f + 0.76f * (float) ((l * 7) % 16) / 15.0f;
            lfoPhase[l] = (double) l * 0.71;
        }
        for (int z = 0; z < kZones; ++z)
            for (int l = 0; l < kLines; ++l)
                inj[z][l] = hsign (z + 1, l) * 0.35f;

        unmasker.prepare (fs);
        for (auto& f : lfeLp) f.setLowPass (fs, 120.0, 0.707);

        const int nb = std::max (maxBlock, kSub);
        dryCopy.setSize (kMaxChannels, nb);
        wetBuf.setSize (kMaxChannels, kSub);
        scratch.setSize (2, kSub);
        keyMono.assign (kSub, 0.0f);
        wetMono.assign (kSub, 0.0f);

        lastType = lastEngine = -1;
        lastErSize = lastWidth = lastSize = lastAttack = lastDiff = lastDensity = -1.0f;
        lastTilt = 999.0f;
        for (auto& m : meter) m.store (0.0f);
        for (auto& m : outPeak) m.store (0.0f);
        for (auto& m : unmaskDb) m.store (0.0f);
        reset();
    }

    void ReverbEngine::reset()
    {
        for (int z = 0; z < kZones; ++z)
        {
            zoneBuf[z].clear();
            for (auto& a : diff[z]) a.clear();
            for (auto& b : zoneHp[z]) b.reset();
            for (auto& b : zoneLp[z]) b.reset();
        }
        for (int s = 0; s < kMaxChannels; ++s)
        {
            erAp[s][0].clear(); erAp[s][1].clear(); chorusBuf[s].clear();
            tiltLo[s].reset(); tiltHi[s].reset();
            meterAcc[s] = peakAcc[s] = 0.0f;
        }
        for (int l = 0; l < kLines; ++l) { line[l].clear(); lpL[l] = lpH[l] = 0.0f; }
        for (auto& f : lfeLp) f.reset();
        unmasker.reset();
        keyEnv = 0.0f; gateEnv = 1.0f; gateHoldCount = 0.0f; duckEnv = 0.0f; compEnvDb = -120.0f; compGainDb = 0.0f;
        freezeSmooth = 0.0f; bypassSmooth = 0.0f; pdSmooth = -1.0f;
        meterCount = 0;
    }

    float ReverbEngine::panGain (float az, float el, int spk, float sharp) const
    {
        const auto& s = outLayout.s[spk];
        const float a1 = az * kPi / 180.0f, e1 = el * kPi / 180.0f, a2 = s.az * kPi / 180.0f, e2 = s.el * kPi / 180.0f;
        const float dot = std::cos (e1) * std::cos (e2) * std::cos (a1 - a2) + std::sin (e1) * std::sin (e2);
        return std::pow (0.5f * (dot + 1.0f), sharp);
    }

    void ReverbEngine::computeOutputMatrix (float width01)
    {
        const float spatial = juce::jlimit (0.0f, 1.0f, width01) * 0.85f;
        for (int s = 0; s < outLayout.num; ++s)
        {
            if (outLayout.s[s].lfe) { for (int l = 0; l < kLines; ++l) outW[s][l] = 0.0f; continue; }
            const int row = (s * 7 + 3) % 16;
            float e = 0.0f;
            for (int l = 0; l < kLines; ++l)
            {
                const float dg = panGain (lineDirAz[l], lineDirEl[l], s, 2.0f);
                const float w = hsign (row, l) * ((1.0f - spatial) + spatial * 1.6f * dg);
                outW[s][l] = w;
                e += w * w;
            }
            const float k = e > 0.0f ? 1.0f / std::sqrt (e) : 0.0f;
            for (int l = 0; l < kLines; ++l) outW[s][l] *= k;
        }
    }

    void ReverbEngine::updateTables (const DerivedParams& p)
    {
        const bool aura = p.engine == engAura;
        const float sizeF = 0.35f + 1.7f * std::pow (p.size01, 1.3f);
        const float typeF = kTypeLen[p.type] * (aura ? 1.06f : 1.0f);

        for (int l = 0; l < kLines; ++l)
        {
            float ms = kLineMs[l];
            if (p.type == rtPlate) ms = 18.0f + (ms - 29.7f) * 0.65f;     // płyta: gęstsze, krótsze linie
            lineTarget[l] = std::round (std::max (24.0f, ms * sizeF * typeF * 0.001f * (float) fs));
            if (lineLen[l] <= 0.0f) lineLen[l] = lineTarget[l];
        }

        // wczesne odbicia
        const float win = kTypeEr[p.type] * (0.4f + 1.4f * p.erSize01) * (0.6f + 0.6f * p.size01) * 0.001f * (float) fs;
        const float sharp = 2.0f + 6.0f * (1.0f - juce::jlimit (0.0f, 1.0f, p.width01));
        const bool hasHeight = outLayout.hasGroup (gTopFront) || outLayout.hasGroup (gTopMid) || outLayout.hasGroup (gTopRear);
        for (int z = 0; z < kZones; ++z)
        {
            Rng rng ((juce::uint32) (p.type * 131 + z * 17 + (aura ? 7 : 0)));
            for (int k = 0; k < kTaps; ++k)
            {
                auto& t = taps[z][k];
                const float r1 = rng.next(), r2 = rng.next(), r3 = rng.next(), r4 = rng.next(), r5 = rng.next();
                t.delay = 1.0f + win * std::pow ((float) (k + 1) / (float) kTaps, 1.35f) * (0.85f + 0.3f * r1);
                const float fall = 1.0f - 0.75f * std::min (1.0f, t.delay / std::max (1.0f, win));
                t.gain = fall * (0.6f + 0.4f * r2) * (r3 < 0.22f ? -1.0f : 1.0f) * (aura ? 0.25f : 0.30f) * (p.type == rtPlate ? 0.5f : 1.0f);
                const float az = zoneAz[z] + (r4 * 2.0f - 1.0f) * (40.0f + 100.0f * p.width01);
                const float el = hasHeight ? ((k % 4 == 1) ? 35.0f + 20.0f * r5 : 0.0f) : 0.0f;

                // 3 najbliższe głośniki, normalizacja energii
                float best[3] = { -1.0f, -1.0f, -1.0f }; int bi[3] = { 0, 0, 0 };
                for (int s = 0; s < outLayout.num; ++s)
                {
                    if (outLayout.s[s].lfe) continue;
                    const float g = panGain (az, el, s, sharp);
                    for (int q = 0; q < 3; ++q)
                        if (g > best[q])
                        {
                            for (int m = 2; m > q; --m) { best[m] = best[m - 1]; bi[m] = bi[m - 1]; }
                            best[q] = g; bi[q] = s;
                            break;
                        }
                }
                float e = 0.0f; t.numSpk = 0;
                for (int q = 0; q < 3; ++q) if (best[q] > 0.0f) { t.spk[t.numSpk] = bi[q]; t.g[t.numSpk] = best[q]; e += best[q] * best[q]; ++t.numSpk; }
                const float kn = e > 0.0f ? 1.0f / std::sqrt (e) : 0.0f;
                for (int q = 0; q < t.numSpk; ++q) t.g[q] *= kn;
            }
        }

        // narastanie (atak)
        const float aw = (10.0f + 220.0f * p.attack01) * (0.6f + 0.8f * p.size01) * 0.001f * (float) fs;
        float sum = 0.0f;
        for (int j = 0; j < 6; ++j)
        {
            attackDelay[j] = 1.0f + aw * (float) j / 5.0f;
            attackW[j] = (1.0f - p.attack01) * std::exp (-2.5f * (float) j / 5.0f) + p.attack01 * std::pow ((float) (j + 1) / 6.0f, 2.0f);
            sum += attackW[j];
        }
        for (auto& w : attackW) w /= sum;

        // dyfuzory
        numDiff = aura ? 4 : 2;
        const float dms[2][4] = { { 4.7f, 7.9f, 0.0f, 0.0f }, { 3.1f, 5.3f, 8.3f, 12.7f } };
        const float dg = std::min (0.78f, 0.45f + 0.25f * p.density01 + (aura ? 0.05f : 0.0f) + (p.type == rtPlate ? 0.05f : 0.0f));
        for (int z = 0; z < kZones; ++z)
            for (int a = 0; a < numDiff; ++a)
            {
                diff[z][a].setLength ((int) (dms[aura ? 1 : 0][a] * (0.5f + p.size01) * (1.0f + 0.07f * (float) z) * 0.001f * (float) fs));
                diff[z][a].g = dg;
            }
        for (int s = 0; s < kMaxChannels; ++s)
        {
            erAp[s][0].setLength ((int) ((2.3f + 0.41f * (float) s) * 0.001f * (float) fs));
            erAp[s][1].setLength ((int) ((3.7f + 0.57f * (float) s) * 0.001f * (float) fs));
            erAp[s][0].g = erAp[s][1].g = 0.1f + 0.55f * p.diffusion01;
        }
        computeOutputMatrix (p.width01);

        lastType = p.type; lastEngine = p.engine; lastErSize = p.erSize01; lastWidth = p.width01;
        lastSize = p.size01; lastAttack = p.attack01; lastDiff = p.diffusion01; lastDensity = p.density01;
    }

    // =================================================================================================
    void ReverbEngine::process (const float* const* in, int numIn, float* const* out, int numOut, int n,
                                const float* const* sc, int numSc, const Values& v, double bpm) noexcept
    {
        juce::ScopedNoDenormals noDenormals;
        numIn = std::min (numIn, inLayout.num);
        numOut = std::min (numOut, outLayout.num);
        if (n <= 0 || numOut <= 0) return;
        if (n > dryCopy.getNumSamples()) n = dryCopy.getNumSamples();

        const auto p = DerivedParams::from (v, fs, bpm);
        const bool aura = p.engine == engAura;

        if (p.type != lastType || p.engine != lastEngine || std::abs (p.erSize01 - lastErSize) > 0.004f || std::abs (p.width01 - lastWidth) > 0.004f
            || std::abs (p.size01 - lastSize) > 0.002f || std::abs (p.attack01 - lastAttack) > 0.004f || std::abs (p.diffusion01 - lastDiff) > 0.004f
            || std::abs (p.density01 - lastDensity) > 0.004f)
            updateTables (p);

        for (int c = 0; c < numIn; ++c) dryCopy.copyFrom (c, 0, in[c], n);

        // filtry wejściowe stref
        for (int z = 0; z < kZones; ++z)
        {
            zoneHp[z][0].setHighPass (fs, p.lowCut, 0.707); zoneHp[z][1].setHighPass (fs, p.lowCut, 0.707);
            zoneLp[z][0].setLowPass (fs, p.highCut, 0.707); zoneLp[z][1].setLowPass (fs, p.highCut, 0.707);
        }
        if (std::abs (p.tilt - lastTilt) > 0.01f)
        {
            for (int s = 0; s < kMaxChannels; ++s)
            {
                if (std::abs (p.tilt) < 0.05f) { tiltLo[s].setIdentity(); tiltHi[s].setIdentity(); }
                else { tiltLo[s].setLowShelf (fs, 900.0, 0.5, -0.5 * p.tilt); tiltHi[s].setHighShelf (fs, 900.0, 0.5, 0.5 * p.tilt); }
            }
            lastTilt = p.tilt;
        }

        // współczynniki tłumienia FDN
        cL = 1.0f - std::exp (-2.0f * kPi * p.lowX / (float) fs);
        cH = 1.0f - std::exp (-2.0f * kPi * p.highX / (float) fs);
        const float T = std::max (0.1f, p.timeSec) * 1.08f;     // kalibracja (straty interpolacji modulacji)
        // normalizacja głośności ogona: rozmiar (dłuższe linie = mniej energii na próbkę) i długie czasy
        float avgLen = 0.0f;
        for (int l = 0; l < kLines; ++l) avgLen += lineLen[l];
        avgLen /= (float) kLines;
        const float lateNorm = kLateScale * std::sqrt (avgLen / (0.068f * (float) fs)) * std::pow (2.16f / T, 0.35f);
        const float modDepth0 = p.modDepth01 * (aura ? 0.0013f : 0.0005f) * (float) fs;
        if (pdSmooth < 0.0f)
        {
            pdSmooth = p.predelaySamples;          // pierwszy blok po resecie: bez rampy
            mixSmooth = p.mix; outSmooth = p.outGain; bypassSmooth = p.bypass ? 1.0f : 0.0f;
            for (int g = 0; g < kNumGroups; ++g) groupSmooth[g] = p.groupGain[g];
            freezeSmooth = p.freeze ? 1.0f : 0.0f;
        }
        const float lfoInc = 2.0f * kPi * p.modRate / (float) fs;

        const int dryMode = inLayout.num == outLayout.num ? 0 : (inLayout.num == 1 ? 1 : 2);
        int centreIdx = -1, leftIdx = -1, rightIdx = -1;
        for (int s = 0; s < outLayout.num; ++s)
        {
            if (outLayout.s[s].label == "C") centreIdx = s;
            if (outLayout.s[s].label == "L") leftIdx = s;
            if (outLayout.s[s].label == "R") rightIdx = s;
        }

        // klucz (odmaskowywanie, gate, tłumienie ogona)
        auto keySample = [&] (int i) -> float
        {
            float k = 0.0f; int cnt = 0;
            if (p.unmaskKey == ukSidechain && numSc > 0 && sc != nullptr)
            {
                for (int c = 0; c < numSc; ++c) if (sc[c] != nullptr) { k += sc[c][i]; ++cnt; }
            }
            else
            {
                for (int c = 0; c < numIn; ++c)
                {
                    const auto& s = inLayout.s[c];
                    if (s.lfe) continue;
                    if (p.unmaskKey == ukInputFront && inLayout.num > 2 && s.group != gCenter && s.group != gFront) continue;
                    k += dryCopy.getSample (c, i); ++cnt;
                }
            }
            return cnt > 0 ? k / std::sqrt ((float) cnt) : 0.0f;
        };

        const float aKey = 1.0f - std::exp (-1.0f / (0.001f * (float) fs)), rKey = 1.0f - std::exp (-1.0f / (0.06f * (float) fs));
        const float gateA = 1.0f - std::exp (-1.0f / (0.001f * (float) fs)), gateR = 1.0f - std::exp (-1.0f / (p.gateReleaseMs * 0.001f * (float) fs));
        const float duckA = 1.0f - std::exp (-1.0f / (0.01f * (float) fs)), duckR = 1.0f - std::exp (-1.0f / (p.tailSupRelMs * 0.001f * (float) fs));
        const float compA = 1.0f - std::exp (-1.0f / (p.compAttackMs * 0.001f * (float) fs)), compR = 1.0f - std::exp (-1.0f / (p.compReleaseMs * 0.001f * (float) fs));
        const float compThr = -6.0f - 30.0f * p.comp01, compRatio = 1.5f + 6.0f * p.comp01, compMakeup = 4.0f * p.comp01;
        const float driveG = 1.0f + 15.0f * std::pow (p.drive01, 1.5f);
        const float chorusInc = 2.0f * kPi * p.chorusRate / (float) fs;

        for (int pos = 0; pos < n; pos += kSub)
        {
            const int m = std::min (kSub, n - pos);
            const float freezeTarget = p.freeze ? 1.0f : 0.0f;

            // pasma FDN dla tego bloku (freeze -> płaska, bez strat)
            const float f = freezeSmooth;
            for (int l = 0; l < kLines; ++l)
            {
                const float Ls = lineLen[l] / (float) fs;
                const float gm = std::min (0.9999f, std::pow (10.0f, -3.0f * Ls / T));
                const float gl = std::min (0.9999f, std::pow (10.0f, -3.0f * Ls / (T * p.lowMult)));
                const float gh = std::min (0.9999f, std::pow (10.0f, -3.0f * Ls / (T * p.highMult)));
                gMid[l] = gm + (0.99998f - gm) * f;
                gLow[l] = gl + (0.99998f - gl) * f;
                gHigh[l] = gh + (0.99998f - gh) * f;
            }

            for (int i = 0; i < m; ++i)
            {
                const int si = pos + i;
                freezeSmooth += (freezeTarget - freezeSmooth) * 0.0005f;
                const float inAmt = 1.0f - freezeSmooth;
                pdSmooth += juce::jlimit (-0.25f, 0.25f, p.predelaySamples - pdSmooth);
                const float modDepth = modDepth0 * (1.0f - freezeSmooth);

                // strefy wejściowe
                for (int z = 0; z < kZones; ++z)
                {
                    float x = 0.0f;
                    for (int c = 0; c < numIn; ++c) x += dryCopy.getSample (c, si) * zoneW[c][z];
                    x = zoneLp[z][1].process (zoneLp[z][0].process (zoneHp[z][1].process (zoneHp[z][0].process (x))));
                    zoneBuf[z].write (x * inAmt);
                }

                // wczesne odbicia (kierunkowe)
                float er[kMaxChannels] {};
                if (p.erGain > 0.0f)
                    for (int z = 0; z < kZones; ++z)
                        for (int k = 0; k < kTaps; ++k)
                        {
                            const auto& t = taps[z][k];
                            const float x = zoneBuf[z].read (pdSmooth + t.delay) * t.gain;
                            for (int q = 0; q < t.numSpk; ++q) er[t.spk[q]] += x * t.g[q];
                        }

                // narastanie + dyfuzja -> wejście FDN
                float a[kZones];
                for (int z = 0; z < kZones; ++z)
                {
                    float x = 0.0f;
                    for (int j = 0; j < 6; ++j) x += attackW[j] * zoneBuf[z].read (pdSmooth + attackDelay[j]);
                    for (int d = 0; d < numDiff; ++d) x = diff[z][d].process (x);
                    a[z] = x;
                }

                // FDN
                float y[kLines], h[kLines];
                for (int l = 0; l < kLines; ++l)
                {
                    lineLen[l] += juce::jlimit (-0.25f, 0.25f, lineTarget[l] - lineLen[l]);
                    lfoPhase[l] += lfoInc * lfoRate[l];
                    if (lfoPhase[l] > 6.283185307) lfoPhase[l] -= 6.283185307;
                    const float r = line[l].read (lineLen[l] + modDepth * (1.0f + (float) std::sin (lfoPhase[l])));
                    lpL[l] += cL * (r - lpL[l]);
                    lpH[l] += cH * (r - lpH[l]);
                    y[l] = gLow[l] * lpL[l] + gMid[l] * (lpH[l] - lpL[l]) + gHigh[l] * (r - lpH[l]);
                    h[l] = y[l];
                }
                fwht16 (h);
                for (int l = 0; l < kLines; ++l)
                {
                    float inl = 0.0f;
                    for (int z = 0; z < kZones; ++z) inl += a[z] * inj[z][l];
                    line[l].write (h[l] + inl);
                }

                for (int s = 0; s < outLayout.num; ++s)
                {
                    float w = 0.0f;
                    if (! outLayout.s[s].lfe)
                    {
                        float late = 0.0f;
                        for (int l = 0; l < kLines; ++l) late += y[l] * outW[s][l];
                        const float e = erAp[s][1].process (erAp[s][0].process (er[s]));
                        w = e * p.erGain * inAmt + late * p.tailGain * lateNorm;
                    }
                    wetBuf.setSample (s, i, w);
                }
                keyMono[(size_t) i] = keySample (si);
            }

            // ---- efekty wyjściowe na bloku ------------------------------------------------------------
            const int mains = std::max (1, outLayout.numMains());
            for (int i = 0; i < m; ++i)
            {
                float sum = 0.0f;
                for (int s = 0; s < outLayout.num; ++s) if (! outLayout.s[s].lfe) sum += wetBuf.getSample (s, i);
                wetMono[(size_t) i] = sum / std::sqrt ((float) mains);
            }
            unmasker.analyze (keyMono.data(), wetMono.data(), m, p.unmaskOn, p.unmaskAmount01, p.unmaskSens01, p.unmaskSpeed01, p.unmaskSpread01);

            for (int s = 0; s < outLayout.num; ++s)
            {
                if (outLayout.s[s].lfe) continue;
                float* w = wetBuf.getWritePointer (s);
                if (tiltLo[s].active) for (int i = 0; i < m; ++i) w[i] = tiltHi[s].process (tiltLo[s].process (w[i]));
                unmasker.apply (w, m, s, Unmasker::classForGroup (outLayout.s[s].group));
                if (p.chorusOn)
                {
                    double ph = chorusPhase;
                    for (int i = 0; i < m; ++i)
                    {
                        chorusBuf[s].write (w[i]);
                        const float lfo = (float) std::sin (ph + (double) s * 0.83);
                        const float dms = 7.0f + 6.0f * p.chorusDepth01 * (1.0f + lfo);
                        const float d = chorusBuf[s].read (dms * 0.001f * (float) fs);
                        w[i] = w[i] + p.chorusMix01 * (d - w[i]);
                        ph += chorusInc;
                    }
                }
                if (p.drive01 > 0.001f)
                    for (int i = 0; i < m; ++i) w[i] = fastTanh (w[i] * driveG) / driveG * (1.0f + 0.9f * p.drive01);
            }
            if (p.chorusOn) chorusPhase = std::fmod (chorusPhase + chorusInc * (double) m, 6.283185307);

            // dynamika połączona (kompresor, gate, tłumienie ogona)
            float gr = 0.0f;
            for (int i = 0; i < m; ++i)
            {
                const float k = std::abs (keyMono[(size_t) i]);
                keyEnv += (k > keyEnv ? aKey : rKey) * (k - keyEnv);
                const float keyDb = 20.0f * std::log10 (keyEnv + 1.0e-9f);

                float g = 1.0f;
                if (p.gateOn)
                {
                    float target = 0.0f;
                    if (keyDb > p.gateThreshDb) { target = 1.0f; gateHoldCount = p.gateHoldMs * 0.001f * (float) fs; }
                    else if (gateHoldCount > 0.0f) { target = 1.0f; gateHoldCount -= 1.0f; }
                    gateEnv += (target > gateEnv ? gateA : gateR) * (target - gateEnv);
                    g *= gateEnv;
                }
                else gateEnv = 1.0f;

                if (p.tailSup01 > 0.001f)
                {
                    const float target = p.tailSup01 * juce::jlimit (0.0f, 1.0f, (keyDb + 50.0f) / 35.0f);
                    duckEnv += (target > duckEnv ? duckA : duckR) * (target - duckEnv);
                    g *= 1.0f - 0.95f * duckEnv;
                }
                else duckEnv = 0.0f;

                if (p.comp01 > 0.001f)
                {
                    float pk = 0.0f;
                    for (int s = 0; s < outLayout.num; ++s) pk = std::max (pk, std::abs (wetBuf.getSample (s, i)));
                    const float db = 20.0f * std::log10 (pk + 1.0e-9f);
                    compEnvDb += (db > compEnvDb ? compA : compR) * (db - compEnvDb);
                    const float over = compEnvDb - compThr;
                    compGainDb = (over > 0.0f ? -over * (1.0f - 1.0f / compRatio) : 0.0f);
                    gr = std::min (gr, compGainDb);
                    g *= std::pow (10.0f, (compGainDb + compMakeup) / 20.0f);
                }
                if (std::abs (g - 1.0f) > 1.0e-6f)
                    for (int s = 0; s < outLayout.num; ++s) wetBuf.getWritePointer (s)[i] *= g;
            }

            // LFE z sumy kanałów głównych
            for (int s = 0; s < outLayout.num; ++s)
            {
                if (! outLayout.s[s].lfe) continue;
                for (int i = 0; i < m; ++i)
                {
                    float sum = 0.0f;
                    for (int q = 0; q < outLayout.num; ++q) if (! outLayout.s[q].lfe) sum += wetBuf.getSample (q, i);
                    wetBuf.setSample (s, i, lfeLp[1].process (lfeLp[0].process (sum / (float) mains)));
                }
            }

            // balans grup, mix, wyjście, bypass
            float gs0[kNumGroups];
            for (int g = 0; g < kNumGroups; ++g) gs0[g] = groupSmooth[g];
            const float mix0 = mixSmooth, out0 = outSmooth, by0 = bypassSmooth;
            const float byT = p.bypass ? 1.0f : 0.0f;
            for (int s = 0; s < numOut; ++s)
            {
                const int grp = outLayout.s[s].group;
                const float* w = wetBuf.getReadPointer (s);
                float acc = meterAcc[s], pk = peakAcc[s];
                for (int i = 0; i < m; ++i)
                {
                    const float t = (float) (i + 1) / (float) m;
                    const float gg = gs0[grp] + (p.groupGain[grp] - gs0[grp]) * t;
                    const float mx = mix0 + (p.mix - mix0) * t;
                    const float og = out0 + (p.outGain - out0) * t;
                    const float by = by0 + (byT - by0) * t;
                    const int si = pos + i;
                    float dry = 0.0f;
                    if (dryMode == 0) dry = s < numIn ? dryCopy.getSample (s, si) : 0.0f;
                    else if (dryMode == 1)
                    {
                        if (outLayout.num == 2) dry = dryCopy.getSample (0, si);
                        else if (s == centreIdx) dry = dryCopy.getSample (0, si);
                        else if (centreIdx < 0 && (s == leftIdx || s == rightIdx)) dry = dryCopy.getSample (0, si) * 0.7071f;
                    }
                    else
                    {
                        if (s == leftIdx) dry = dryCopy.getSample (0, si);
                        else if (s == rightIdx && numIn > 1) dry = dryCopy.getSample (1, si);
                    }
                    const float wet = w[i] * gg;
                    acc += wet * wet;
                    float o = (dry * (1.0f - mx) + wet * mx) * og;
                    o += (dry - o) * by;
                    pk = std::max (pk, std::abs (o));
                    out[s][si] = o;
                }
                meterAcc[s] = acc; peakAcc[s] = pk;
            }
            for (int g = 0; g < kNumGroups; ++g) groupSmooth[g] = p.groupGain[g];
            mixSmooth = p.mix; outSmooth = p.outGain; bypassSmooth = byT;

            meterCount += m;
            if (meterCount >= 1024)
            {
                for (int s = 0; s < outLayout.num; ++s)
                {
                    meter[s].store (std::sqrt (meterAcc[s] / (float) meterCount));
                    outPeak[s].store (peakAcc[s]);
                    meterAcc[s] = 0.0f; peakAcc[s] = 0.0f;
                }
                meterCount = 0;
            }
            for (int b = 0; b < Unmasker::kBands; ++b) unmaskDb[b].store (p.unmaskOn ? unmasker.getReductionDb (b) : 0.0f);
            keyLevel.store (keyEnv);
            gateGain.store (gateEnv);
            duckGain.store (1.0f - 0.95f * duckEnv);
            compGr.store (gr);
            freezeAmount.store (freezeSmooth);
        }

    }
}
