#include "Unmasker.h"
#include <cmath>
#include <algorithm>

namespace mrp
{
    void Unmasker::prepare (double sampleRate)
    {
        fs = sampleRate;
        for (int b = 0; b < kBands; ++b)
        {
            const double f = std::min ((double) kFreqs[b], fs * 0.42);
            keyBp[b].setBandPass (fs, f, 1.4);
            wetBp[b].setBandPass (fs, f, 1.4);
            for (auto& c : cls) c[b].setIdentity();
        }
        reset();
    }

    void Unmasker::reset()
    {
        for (int b = 0; b < kBands; ++b)
        {
            keyBp[b].reset(); wetBp[b].reset();
            keyEnv[b] = wetEnv[b] = attDb[b] = shown[b] = 0.0f;
        }
        for (auto& ch : eq) for (auto& q : ch) { q.setIdentity(); q.reset(); }
        anyActive = false;
    }

    int Unmasker::classForGroup (int group)
    {
        switch (group)
        {
            case gFront: case gCenter: return 0;
            case gWide:  case gSide:   return 1;
            default:                   return 2;
        }
    }

    void Unmasker::analyze (const float* key, const float* wet, int n, bool on, float amount, float sens, float speed, float spread)
    {
        // czasy obwiedni: szybko (5 / 60 ms) ... wolno (40 / 500 ms)
        const float attMs = 5.0f + 35.0f * (1.0f - speed);
        const float relMs = 60.0f + 440.0f * (1.0f - speed);
        const float aA = 1.0f - std::exp (-1.0f / (attMs * 0.001f * (float) fs));
        const float aR = 1.0f - std::exp (-1.0f / (relMs * 0.001f * (float) fs));

        for (int b = 0; b < kBands; ++b)
        {
            float ke = keyEnv[b], we = wetEnv[b];
            for (int i = 0; i < n; ++i)
            {
                const float k = std::abs (keyBp[b].process (key[i]));
                const float w = std::abs (wetBp[b].process (wet[i]));
                ke += (k > ke ? aA : aR) * (k - ke);
                we += (w > we ? aA : aR) * (w - we);
            }
            keyEnv[b] = ke; wetEnv[b] = we;

            float target = 0.0f;
            if (on && ke > 3.0e-5f)
            {
                // adaptacyjnie: porównanie klucza z bieżącym poziomem pogłosu w paśmie
                const float ratioDb = 20.0f * std::log10 ((ke + 1.0e-9f) / (we + 1.0e-9f));
                const float thrDb = 6.0f - 24.0f * sens;          // czułość 50% -> działa, gdy klucz zbliża się na 6 dB do pogłosu
                const float excess = ratioDb - thrDb;
                const float maxCut = 3.0f + 15.0f * amount;
                if (excess > 0.0f) target = -std::min (maxCut, excess * (0.3f + 0.7f * amount));
            }
            const float a = target < attDb[b] ? 0.5f : 0.12f;      // szybkie tłumienie, łagodny powrót
            attDb[b] += a * (target - attDb[b]);
            shown[b] = attDb[b];
        }

        // współczynniki korekcji dla 3 klas głośników
        const float w[3] = { 1.0f, 0.35f + 0.65f * spread, spread };
        anyActive = false;
        for (int c = 0; c < 3; ++c)
            for (int b = 0; b < kBands; ++b)
            {
                const float g = attDb[b] * w[c];
                if (g < -0.05f) { cls[c][b].setPeak (fs, std::min ((double) kFreqs[b], fs * 0.42), 1.0, g); anyActive = true; }
                else cls[c][b].setIdentity();
            }
    }

    void Unmasker::apply (float* x, int n, int channel, int weightClass) noexcept
    {
        auto* q = eq[juce::jlimit (0, kMaxChannels - 1, channel)];
        const auto* c = cls[juce::jlimit (0, 2, weightClass)];
        for (int b = 0; b < kBands; ++b)
        {
            if (c[b].active)
            {
                if (! q[b].active) q[b].activate();
                q[b].b0 = c[b].b0; q[b].b1 = c[b].b1; q[b].b2 = c[b].b2; q[b].a1 = c[b].a1; q[b].a2 = c[b].a2;
                for (int i = 0; i < n; ++i) x[i] = q[b].process (x[i]);
            }
            else if (q[b].active)
            {
                // płynne wyjście z korekcji: ostatni blok jako identyczność ze stanem
                q[b].b0 = 1.0; q[b].b1 = q[b].a1; q[b].b2 = q[b].a2;
                for (int i = 0; i < n; ++i) x[i] = q[b].process (x[i]);
                q[b].setIdentity();
            }
        }
    }
}
