#include "ReverbAI.h"
#include "DSP/ReverbEngine.h"
#include <cmath>
#include <algorithm>

namespace mrp
{
    namespace
    {
        struct Base { int type, engine; float time, pd, size, lowCut, unmask, presence, refLow, refHigh; };

        //                      typ          silnik   czas  pd   rozm  LC   odm  obecność  dół  góra
        const Base bases[ReverbAI::numTargets] = {
            /* Lead Vocal     */ { rtPlate,    engPrism, 1.9f, 40, 50, 170, 55, -12.0f, 0.03f, 0.10f },
            /* Backing Vocals */ { rtHall,     engAura,  2.4f, 25, 65, 200, 20,  -8.0f, 0.03f, 0.12f },
            /* Dialog         */ { rtAmbience, engPrism, 0.45f, 0, 25, 180, 75, -18.0f, 0.04f, 0.08f },
            /* Drums          */ { rtRoom,     engPrism, 0.9f,  5, 45, 120, 0,  -10.0f, 0.30f, 0.15f },
            /* Guitar / Piano */ { rtStudio,   engPrism, 1.4f, 15, 55, 100, 15, -11.0f, 0.12f, 0.08f },
            /* Orchestra      */ { rtHall,     engAura,  2.6f, 20, 85,  50, 15,  -6.0f, 0.15f, 0.08f },
            /* Synth / Pad    */ { rtHall,     engAura,  3.5f, 20, 80,  80,  0,  -5.0f, 0.12f, 0.10f },
            /* Full Mix       */ { rtAmbience, engPrism, 0.9f, 10, 40, 180, 30, -16.0f, 0.28f, 0.08f },
            /* Sound Design   */ { rtArena,    engAura,  4.5f, 40, 95,  60,  0,  -4.0f, 0.15f, 0.10f },
        };

        juce::String f1 (float v) { return juce::String (v, 1); }

        void loudSection (const AnalysisResult& r, std::vector<float>& L, std::vector<float>& R)
        {
            const size_t n = std::min (r.left.size(), r.right.size());
            const size_t want = std::min (n, (size_t) (r.sampleRate * 4.0));
            size_t best = 0; double bestE = -1.0;
            const size_t step = (size_t) std::max (1.0, r.sampleRate * 0.25);
            for (size_t s = 0; s + want <= n; s += step)
            {
                double e = 0.0;
                for (size_t i = s; i < s + want; i += 8) e += (double) r.left[i] * r.left[i] + (double) r.right[i] * r.right[i];
                if (e > bestE) { bestE = e; best = s; }
            }
            L.assign (r.left.begin() + (std::ptrdiff_t) best, r.left.begin() + (std::ptrdiff_t) (best + want));
            R.assign (r.right.begin() + (std::ptrdiff_t) best, r.right.begin() + (std::ptrdiff_t) (best + want));
        }

        // stosunek RMS pogłosu (100% wet) do suchego sygnału w głośnych oknach (dB)
        float wetToDryDb (const AnalysisResult& r, Values v, double bpm)
        {
            std::vector<float> L, R;
            loudSection (r, L, R);
            if (L.size() < 8192) return 0.0f;
            v[pMix] = 100.0f; v[pBypass] = 0.0f; v[pFreeze] = 0.0f;
            ReverbEngine e;
            e.prepare (r.sampleRate, 512, juce::AudioChannelSet::stereo(), juce::AudioChannelSet::stereo());
            std::vector<float> wl (L.size()), wr (R.size());
            juce::AudioBuffer<float> buf (2, 512);
            for (size_t pos = 0; pos < L.size(); pos += 512)
            {
                const int n = (int) std::min ((size_t) 512, L.size() - pos);
                buf.copyFrom (0, 0, L.data() + pos, n);
                buf.copyFrom (1, 0, R.data() + pos, n);
                float* io[2] = { buf.getWritePointer (0), buf.getWritePointer (1) };
                e.process (io, 2, io, 2, n, nullptr, 0, v, bpm);
                std::copy (buf.getReadPointer (0), buf.getReadPointer (0) + n, wl.begin() + (std::ptrdiff_t) pos);
                std::copy (buf.getReadPointer (1), buf.getReadPointer (1) + n, wr.begin() + (std::ptrdiff_t) pos);
            }
            // okna 300 ms, tylko głośne fragmenty suchego sygnału, pomijamy pierwszą sekundę (narastanie ogona)
            const size_t w = (size_t) (r.sampleRate * 0.3), skip = (size_t) r.sampleRate;
            double sd = 0.0, sw = 0.0;
            std::vector<std::pair<double, double>> win;
            for (size_t s = skip; s + w <= L.size(); s += w)
            {
                double d = 0.0, x = 0.0;
                for (size_t i = s; i < s + w; ++i) { d += (double) L[i] * L[i] + (double) R[i] * R[i]; x += (double) wl[i] * wl[i] + (double) wr[i] * wr[i]; }
                win.push_back ({ d, x });
            }
            if (win.empty()) return 0.0f;
            double maxD = 0.0; for (auto& p : win) maxD = std::max (maxD, p.first);
            for (auto& p : win) if (p.first > maxD * 0.1) { sd += p.first; sw += p.second; }
            return (float) (10.0 * std::log10 ((sw + 1e-12) / (sd + 1e-12)));
        }
    }

    juce::StringArray ReverbAI::targetNames()
    {
        return { "Lead Vocal", PL ("Chórki"), "Dialog / lektor", "Perkusja", "Gitara / pianino", "Orkiestra / smyczki", "Syntezator / pad", PL ("Cały miks"), "Sound design" };
    }

    juce::StringArray ReverbAI::characterNames()
    {
        return { "Naturalny", PL ("Bujny / duży"), "Intymny", "Ciemny / vintage", "Jasny / nowoczesny", "Kreatywne efekty" };
    }

    float ReverbAI::measurePresence (const AnalysisResult& r, const Values& v, double bpm)
    {
        const float wd = wetToDryDb (r, v, bpm);
        const float mix = juce::jlimit (0.001f, 0.999f, v[pMix] * 0.01f);
        return wd + 20.0f * std::log10 (mix) - 20.0f * std::log10 (1.0f - mix);
    }

    ReverbAI::Suggestion ReverbAI::suggest (const AnalysisResult& r, int target, int character, const Values& current,
                                            double bpm, int numOut, std::atomic<float>* progress)
    {
        target = juce::jlimit (0, numTargets - 1, target);
        character = juce::jlimit (0, numCharacters - 1, character);
        auto prog = [progress] (float p) { if (progress) progress->store (p); };
        const auto& b = bases[target];

        Suggestion s;
        Values v = defaultValues();
        v[pOutput] = current[pOutput];
        juce::StringArray why, fx;

        const float total = std::max (1.0e-6f, r.lowRatio + r.lowMidRatio + r.midRatio + r.highRatio);
        const float low = r.lowRatio / total, high = r.highRatio / total;
        why.add (PL ("Analiza: RMS ") + f1 (r.rmsDb) + " dB, crest " + f1 (r.crestDb) + PL (" dB, transjenty ") + f1 (r.onsetsPerSec) + "/s, "
                 + PL ("dół ") + juce::String (juce::roundToInt (low * 100)) + PL ("%, góra ") + juce::String (juce::roundToInt (high * 100)) + "%");

        // ---- 1. silnik, typ, czas ----------------------------------------------------------------
        int type = b.type, engine = b.engine;
        float time = b.time, size = b.size, pd = b.pd, width = 100.0f, mod = engine == engAura ? 35.0f : 20.0f;
        switch (character)
        {
            case lush:
                engine = engAura; time *= 1.4f; size = std::min (100.0f, size + 15.0f); mod += 20.0f; width = 130.0f;
                if (type == rtRoom || type == rtAmbience) type = rtHall;
                break;
            case intimate:
                time *= 0.6f; size = std::max (15.0f, size - 20.0f); pd *= 0.6f;
                if (type == rtHall || type == rtArena) type = rtChamber;
                if (type == rtPlate) type = rtStudio;
                break;
            case darkVintage:  if (target == leadVocal) type = rtPlate; mod += 10.0f; break;
            case brightModern: break;
            case creative:     engine = engAura; time *= 1.3f; break;
            default:           break;
        }

        // gęstość materiału: szybkie frazy -> krótszy pogłos i predelay
        const float busy = juce::jlimit (0.0f, 1.0f, (r.onsetsPerSec - 2.0f) / 6.0f);
        if (target != soundDesign && target != synthPad)
        {
            time *= 1.0f - 0.3f * busy;
            if (busy > 0.4f) why.add (PL ("Gęsty, szybki materiał - krótszy ogon (") + f1 (time) + " s)");
        }

        v[pEngine] = (float) engine; v[pType] = (float) type; v[pSize] = size; v[pModDepth] = std::min (100.0f, mod); v[pWidth] = width;

        // tempo: predelay i czas zsynchronizowane, jeśli pasują
        if (bpm > 30.0)
        {
            int bestPd = 0; double bestErr = 1e9;
            for (int i = 0; i < 9; ++i)
            {
                const double ms = pdNoteBeats (i) * 60000.0 / bpm;
                const double err = std::abs (ms - (double) std::max (5.0f, pd));
                if (err < bestErr) { bestErr = err; bestPd = i; }
            }
            if (pd > 4.0f && bestErr < pd * 0.5)
            {
                v[pPdSync] = 1.0f; v[pPdNote] = (float) bestPd;
                why.add (PL ("Tempo ") + juce::String (juce::roundToInt (bpm)) + " BPM: predelay " + pdNoteNames()[bestPd]);
            }
            else v[pPredelay] = pd;

            int bestT = 0; double errT = 1e9;
            for (int i = 0; i < 10; ++i)
            {
                const double sec = timeNoteBeats (i) * 60.0 / bpm;
                const double err = std::abs (std::log (sec / (double) time));
                if (err < errT) { errT = err; bestT = i; }
            }
            if (errT < 0.25 && target != dialog)
            {
                v[pTimeSync] = 1.0f; v[pTimeNote] = (float) bestT;
                why.add (PL ("Ogon dopasowany do tempa: ") + timeNoteNames()[bestT] + " (" + f1 ((float) (timeNoteBeats (bestT) * 60.0 / bpm)) + " s)");
            }
            else v[pTime] = juce::jlimit (0.1f, 30.0f, time);
        }
        else { v[pPredelay] = pd; v[pTime] = juce::jlimit (0.1f, 30.0f, time); }
        prog (0.2f);

        // ---- 2. barwa ------------------------------------------------------------------------------
        float lowCut = b.lowCut;
        const float lowDiff = 10.0f * std::log10 (std::max (0.002f, low) / b.refLow);
        const float lcMax = (target == leadVocal || target == dialog || target == backingVocals) ? 300.0f : 400.0f;
        if (lowDiff > 2.0f) { lowCut = std::min (lcMax, lowCut * (1.0f + 0.15f * lowDiff)); why.add (PL ("Dużo basu w źródle - low cut pogłosu ") + juce::String (juce::roundToInt (lowCut)) + " Hz (bez zamulenia)"); }
        v[pLowCut] = lowCut;
        float tilt = 0.0f, highMult = engine == engAura ? 0.6f : 0.65f, highCut = 14000.0f;
        const float hiDiff = 10.0f * std::log10 (std::max (0.002f, high) / b.refHigh);
        if (hiDiff > 2.5f) { tilt -= 1.0f; why.add (PL ("Jasne źródło - pogłos lekko przyciemniony")); }
        if (hiDiff < -3.0f) { tilt += 1.0f; why.add (PL ("Ciemne źródło - pogłos lekko rozjaśniony")); }
        if (character == darkVintage)  { tilt -= 2.5f; highMult *= 0.7f; highCut = 8000.0f; }
        if (character == brightModern) { tilt += 1.5f; highMult = std::min (2.0f, highMult * 1.25f); highCut = 18000.0f; }
        v[pTilt] = juce::jlimit (-6.0f, 6.0f, tilt); v[pHighMult] = highMult; v[pHighCut] = highCut;
        v[pLowMult] = target == orchestra || character == lush ? 1.3f : 1.1f;
        if (r.stereoWidth < 0.05f && target != dialog) { v[pWidth] = std::max (v[pWidth], 120.0f); why.add (PL ("Źródło mono - szersza obwiednia pogłosu")); }

        // ---- 3. odmaskowanie i efekty -------------------------------------------------------------
        float unmask = b.unmask + 20.0f * busy;
        v[pUnmaskOn] = unmask > 1.0f ? 1.0f : 0.0f;
        v[pUnmaskAmount] = juce::jlimit (0.0f, 100.0f, unmask);
        v[pUnmaskSens] = 55.0f;
        if (target == dialog) v[pUnmaskKey] = (float) ukInputFront;
        if (v[pUnmaskOn] > 0.5f) why.add (PL ("Odmaskowanie ") + juce::String (juce::roundToInt (unmask)) + PL ("% - wokal/dialog wolny od pogłosu"));

        if ((target == leadVocal || target == dialog) && busy > 0.5f) { v[pTailSup] = 35.0f; fx.add (PL ("Tłumienie ogona 35% - czyste szybkie frazy")); }
        if (target == drums) { v[pAttack] = 10.0f; v[pCompAmount] = 20.0f; fx.add (PL ("Kompresor 20% - zwarty, pompujący room")); }
        if (character == creative)
        {
            switch (target)
            {
                case drums:        v[pGateOn] = 1; v[pGateThresh] = r.rmsDb - 6.0f; v[pGateHold] = 200; v[pGateRelease] = 50; v[pTime] = 2.5f; v[pTimeSync] = 0;
                                   fx.add (PL ("Gate - klasyczny gated reverb lat 80.")); break;
                case leadVocal:
                case backingVocals: v[pChorusOn] = 1; v[pChorusDepth] = 55; v[pChorusMix] = 55; v[pTailSup] = 50; v[pTailSupRelease] = 500;
                                   fx.add (PL ("Chorus na pogłosie + tłumienie ogona - nowoczesny, płynący wokal")); break;
                case synthPad:
                case orchestra:    v[pChorusOn] = 1; v[pChorusDepth] = 40; v[pModDepth] = 70; v[pTime] = std::max (v[pTime], 6.0f); v[pTimeSync] = 0;
                                   fx.add (PL ("Chorus + głęboka modulacja - chmura dźwięku (spróbuj też FREEZE)")); break;
                case soundDesign:  v[pDrive] = 35; v[pChorusOn] = 1; v[pChorusRate] = 0.2f; v[pTilt] = -2.0f;
                                   fx.add (PL ("Przester + wolny chorus - sound design (FREEZE zatrzyma przestrzeń)")); break;
                case guitarPiano:  v[pChorusOn] = 1; v[pChorusDepth] = 35; fx.add (PL ("Chorus - szersza, mieniąca się przestrzeń")); break;
                case fullMix:      v[pCompAmount] = 50; v[pTailSup] = 40; fx.add (PL ("Kompresor + tłumienie - pompujący pogłos (EDM)")); break;
                case dialog:       v[pDrive] = 20; v[pHighCut] = 4000; v[pLowCut] = 400; fx.add (PL ("Filtr + przester - efekt telefonu/radia")); break;
                default: break;
            }
        }

        // ---- 4. surround / 3D ----------------------------------------------------------------------
        if (numOut > 2)
        {
            v[pBalLfe] = target == soundDesign ? -12.0f : -60.0f;
            if (target == dialog)       { v[pBalCenter] = -9.0f; why.add (PL ("Surround: mniej pogłosu w centrum (dialog czytelny)")); }
            if (target == leadVocal)    { v[pBalCenter] = -6.0f; }
            if (target == orchestra || character == lush) { v[pBalRear] = 2.0f; v[pBalTopF] = 1.0f; v[pBalTopM] = 2.0f; v[pBalTopR] = 1.0f; v[pWidth] = 130.0f; why.add (PL ("Surround: więcej przestrzeni z tyłu i z góry (immersja)")); }
            if (target == soundDesign)  { v[pWidth] = 150.0f; v[pBalTopM] = 3.0f; }
        }
        else
            for (int g = pBalFront; g <= pBalTopR; ++g) v[(size_t) g] = current[(size_t) g];
        prog (0.35f);

        // ---- 5. poziom pogłosu: symulacja silnika na nagraniu ----------------------------------------
        float target_ = b.presence;
        if (character == lush) target_ += 4.0f;
        if (character == intimate) target_ -= 4.0f;
        if (character == creative) target_ += 5.0f;
        s.presenceTargetDb = target_;
        const float wd = wetToDryDb (r, v, bpm);
        prog (0.85f);
        const float k = std::pow (10.0f, (target_ - wd) / 20.0f);
        float mix = k / (1.0f + k);
        mix = juce::jlimit (0.03f, 0.95f, mix);
        v[pMix] = mix * 100.0f;
        s.presenceDb = wd + 20.0f * std::log10 (mix) - 20.0f * std::log10 (1.0f - mix);
        prog (1.0f);

        s.values = v;
        s.effects = fx;
        s.name = "AI " + targetNames()[target] + " - " + characterNames()[character];
        juce::String e;
        e << why.joinIntoString ("\n") << "\n\n";
        e << PL ("Silnik: ") << engineNames()[engine] << ", " << typeNames()[type] << PL (", rozmiar ") << juce::roundToInt (v[pSize]) << "%\n";
        e << PL ("Czas: ") << (v[pTimeSync] > 0.5f ? timeNoteNames()[(int) v[pTimeNote]] : f1 (v[pTime]) + " s")
          << ", predelay " << (v[pPdSync] > 0.5f ? pdNoteNames()[(int) v[pPdNote]] : juce::String (juce::roundToInt (v[pPredelay])) + " ms") << "\n";
        e << PL ("Barwa: low cut ") << juce::roundToInt (v[pLowCut]) << " Hz, tilt " << f1 (v[pTilt]) << " dB\n";
        if (! fx.isEmpty()) e << PL ("Efekty AI: ") << fx.joinIntoString ("; ") << "\n";
        e << PL ("Poziom pogłosu: cel ") << f1 (target_) << PL (" dB względem suchego sygnału -> mix ") << juce::roundToInt (v[pMix])
          << PL ("% (symulacja na Twoim nagraniu: ") << f1 (s.presenceDb) << " dB)\n";
        e << PL ("Na szynie efektowej (send): ustaw MIX 100% i wysyłkę ok. ") << f1 (target_ - wd) << " dB.";
        s.explanation = e;
        return s;
    }
}
