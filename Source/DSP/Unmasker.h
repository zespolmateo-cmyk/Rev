#pragma once

#include "Biquad.h"
#include "Common/Speakers.h"

namespace mrp
{
    // Dynamiczne, adaptacyjne odmaskowywanie: w pasmach, w których sygnał kluczowy (wokal, dialog,
    // instrument prowadzący) jest silny względem pogłosu, pogłos jest chwilowo przyciszany.
    // W surround: centrum/przód pełne działanie, boki/tył/góra wg parametru "surround".
    class Unmasker
    {
    public:
        static constexpr int kBands = 8;
        static constexpr float kFreqs[kBands] = { 125.0f, 250.0f, 500.0f, 1000.0f, 2000.0f, 4000.0f, 7000.0f, 11000.0f };

        void prepare (double fs);
        void reset();

        // analiza bloku: klucz (mono) i pogłos (mono); oblicza tłumienie pasm
        void analyze (const float* key, const float* wet, int n, bool on, float amount01, float sens01, float speed01, float spread01);
        // zastosowanie tłumienia na kanale (klasa: 0 = przód/centrum, 1 = boki, 2 = tył/góra)
        void apply (float* x, int n, int channel, int weightClass) noexcept;

        float getReductionDb (int band) const noexcept { return shown[band]; }
        static int classForGroup (int group);

    private:
        double fs = 48000.0;
        Biquad keyBp[kBands], wetBp[kBands];
        float keyEnv[kBands] {}, wetEnv[kBands] {}, attDb[kBands] {}, shown[kBands] {};
        Biquad cls[3][kBands];
        Biquad eq[kMaxChannels][kBands];
        bool anyActive = false;
    };
}
