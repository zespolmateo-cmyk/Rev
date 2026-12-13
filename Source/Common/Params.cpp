#include "Params.h"

namespace mrp
{
    const std::array<ParamDef, kNumParams>& paramDefs()
    {
        static const std::array<ParamDef, kNumParams> d = { {
            { "engine",        "Silnik",                 0, 1, 0, 0, Unit::Choice, "PRISM|AURA" },
            { "type",          "Typ przestrzeni",        0, 7, 0, 0, Unit::Choice, "Hall|Chamber|Room|Plate|Church|Ambience|Studio|Arena" },
            { "mix",           "Mix",                    0, 100, 30, 0, Unit::Percent, "" },
            { "output",        "Wyjście",                -24, 12, 0, 0, Unit::Db, "" },
            { "predelay",      "Predelay",               0, 500, 20, 60, Unit::Ms, "" },
            { "pd_sync",       "Predelay sync",          0, 1, 0, 0, Unit::Bool, "" },
            { "pd_note",       "Predelay nuta",          0, 14, 4, 0, Unit::Choice, "1/64|1/32T|1/32|1/16T|1/16|1/16D|1/8T|1/8|1/8D|1/4T|1/4|1/4D|1/2|1/2D|1 takt" },
            { "time",          "Czas pogłosu",           0.1f, 30, 2.2f, 2.5f, Unit::Sec, "" },
            { "time_sync",     "Czas sync",              0, 1, 0, 0, Unit::Bool, "" },
            { "time_note",     "Czas nuta",              0, 9, 3, 0, Unit::Choice, "1/4|1/2|1/2D|1 takt|1.5 taktu|2 takty|3 takty|4 takty|6 taktów|8 taktów" },
            { "size",          "Rozmiar",                10, 100, 60, 0, Unit::Percent, "" },
            { "attack",        "Atak",                   0, 100, 30, 0, Unit::Percent, "" },
            { "er_level",      "Wczesne odbicia",        -48, 6, -3, 0, Unit::Db, "" },
            { "er_size",       "Rozstaw odbić",          0, 100, 50, 0, Unit::Percent, "" },
            { "diffusion",     "Dyfuzja",                0, 100, 70, 0, Unit::Percent, "" },
            { "tail_level",    "Poziom ogona",           -48, 6, 0, 0, Unit::Db, "" },
            { "density",       "Gęstość",                0, 100, 70, 0, Unit::Percent, "" },
            { "low_mult",      "Mnożnik basu",           0.25f, 4, 1.2f, 1, Unit::Mult, "" },
            { "low_xover",     "Zwrotnica basu",         50, 1000, 250, 250, Unit::Hz, "" },
            { "high_mult",     "Mnożnik góry",           0.1f, 2, 0.6f, 0.6f, Unit::Mult, "" },
            { "high_xover",    "Zwrotnica góry",         1000, 16000, 5000, 4500, Unit::Hz, "" },
            { "low_cut",       "Low cut",                20, 1000, 80, 150, Unit::Hz, "" },
            { "high_cut",      "High cut",               1000, 20000, 14000, 6000, Unit::Hz, "" },
            { "mod_depth",     "Modulacja ogona",        0, 100, 25, 0, Unit::Percent, "" },
            { "mod_rate",      "Szybkość modulacji",     0.05f, 5, 0.6f, 0.8f, Unit::Hz, "" },
            { "width",         "Szerokość / obwiednia",  0, 150, 100, 0, Unit::Percent, "" },
            { "tilt",          "Tilt EQ",                -6, 6, 0, 0, Unit::Db, "" },
            { "freeze",        "Freeze",                 0, 1, 0, 0, Unit::Bool, "" },
            { "chorus_on",     "Chorus",                 0, 1, 0, 0, Unit::Bool, "" },
            { "chorus_rate",   "Chorus szybkość",        0.05f, 5, 0.8f, 0.8f, Unit::Hz, "" },
            { "chorus_depth",  "Chorus głębokość",       0, 100, 40, 0, Unit::Percent, "" },
            { "chorus_mix",    "Chorus mix",             0, 100, 50, 0, Unit::Percent, "" },
            { "gate_on",       "Gate",                   0, 1, 0, 0, Unit::Bool, "" },
            { "gate_thresh",   "Gate próg",              -80, 0, -40, 0, Unit::Db, "" },
            { "gate_hold",     "Gate hold",              0, 1000, 150, 200, Unit::Ms, "" },
            { "gate_release",  "Gate release",           5, 1000, 80, 120, Unit::Ms, "" },
            { "tail_sup",      "Tłumienie ogona",        0, 100, 0, 0, Unit::Percent, "" },
            { "tail_sup_rel",  "Tłumienie - powrót",     50, 2000, 400, 400, Unit::Ms, "" },
            { "unmask_on",     "Odmaskowywanie",         0, 1, 1, 0, Unit::Bool, "" },
            { "unmask_amount", "Odmaskowanie - ilość",   0, 100, 40, 0, Unit::Percent, "" },
            { "unmask_sens",   "Odmaskowanie - czułość", 0, 100, 50, 0, Unit::Percent, "" },
            { "unmask_speed",  "Odmaskowanie - szybkość",0, 100, 50, 0, Unit::Percent, "" },
            { "unmask_key",    "Odmaskowanie - klucz",   0, 2, 0, 0, Unit::Choice, "Wejście|Wejście: przód/centrum|Sidechain" },
            { "unmask_spread", "Odmaskowanie - surround",0, 100, 60, 0, Unit::Percent, "" },
            { "drive",         "Przester",               0, 100, 0, 0, Unit::Percent, "" },
            { "comp_amount",   "Kompresor",              0, 100, 0, 0, Unit::Percent, "" },
            { "comp_attack",   "Kompresor atak",         0.1f, 100, 10, 10, Unit::Ms, "" },
            { "comp_release",  "Kompresor powrót",       10, 1000, 150, 150, Unit::Ms, "" },
            { "bal_front",     "Balans: przód L/R",      -60, 6, 0, 0, Unit::Db, "" },
            { "bal_center",    "Balans: centrum",        -60, 6, 0, 0, Unit::Db, "" },
            { "bal_lfe",       "Balans: LFE",            -60, 6, -60, 0, Unit::Db, "" },
            { "bal_wide",      "Balans: szerokie",       -60, 6, 0, 0, Unit::Db, "" },
            { "bal_side",      "Balans: surround",       -60, 6, 0, 0, Unit::Db, "" },
            { "bal_rear",      "Balans: tył",            -60, 6, 0, 0, Unit::Db, "" },
            { "bal_topf",      "Balans: góra przód",     -60, 6, 0, 0, Unit::Db, "" },
            { "bal_topm",      "Balans: góra środek",    -60, 6, 0, 0, Unit::Db, "" },
            { "bal_topr",      "Balans: góra tył",       -60, 6, 0, 0, Unit::Db, "" },
            { "bypass",        "Bypass",                 0, 1, 0, 0, Unit::Bool, "" },
        } };
        return d;
    }

    int paramIndex (const juce::String& id)
    {
        static std::map<juce::String, int> lookup = []
        {
            std::map<juce::String, int> m;
            for (int i = 0; i < kNumParams; ++i) m[paramDefs()[(size_t) i].id] = i;
            return m;
        }();
        auto it = lookup.find (id);
        return it != lookup.end() ? it->second : -1;
    }

    juce::String groupName (int g)
    {
        static const char* n[kNumGroups] = { "Przód L/R", "Centrum", "LFE", "Szerokie", "Surround", "Tył", "Góra przód", "Góra środek", "Góra tył" };
        return PL (n[juce::jlimit (0, kNumGroups - 1, g)]);
    }

    juce::StringArray typeNames()   { return juce::StringArray::fromTokens (paramDefs()[pType].choices, "|", ""); }
    juce::StringArray engineNames() { return juce::StringArray::fromTokens (paramDefs()[pEngine].choices, "|", ""); }
    juce::StringArray pdNoteNames() { return juce::StringArray::fromTokens (PL (paramDefs()[pPdNote].choices), "|", ""); }
    juce::StringArray timeNoteNames() { return juce::StringArray::fromTokens (PL (paramDefs()[pTimeNote].choices), "|", ""); }

    double pdNoteBeats (int i)
    {
        static const double b[] = { 1.0 / 16, 1.0 / 12, 1.0 / 8, 1.0 / 6, 1.0 / 4, 3.0 / 8, 1.0 / 3, 1.0 / 2, 3.0 / 4, 2.0 / 3, 1.0, 1.5, 2.0, 3.0, 4.0 };
        return b[juce::jlimit (0, 14, i)];
    }

    double timeNoteBeats (int i)
    {
        static const double b[] = { 1.0, 2.0, 3.0, 4.0, 6.0, 8.0, 12.0, 16.0, 24.0, 32.0 };
        return b[juce::jlimit (0, 9, i)];
    }

    juce::NormalisableRange<float> rangeFor (const ParamDef& d)
    {
        if (d.unit == Unit::Choice) return { d.min, d.max, 1.0f };
        if (d.unit == Unit::Bool)   return { 0.0f, 1.0f, 1.0f };
        juce::NormalisableRange<float> r (d.min, d.max);
        if (d.centre > 0.0f) r.setSkewForCentre (d.centre);
        return r;
    }

    juce::String valueText (int index, float v)
    {
        const auto& d = paramDefs()[(size_t) index];
        switch (d.unit)
        {
            case Unit::Percent: return juce::String (juce::roundToInt (v)) + "%";
            case Unit::Db:      return v <= -59.9f ? juce::String ("-inf") : (v > 0.05f ? "+" : "") + juce::String (v, 1) + " dB";
            case Unit::Ms:      return v < 10.0f ? juce::String (v, 1) + " ms" : juce::String (juce::roundToInt (v)) + " ms";
            case Unit::Sec:     return v < 10.0f ? juce::String (v, 2) + " s" : juce::String (v, 1) + " s";
            case Unit::Hz:      return v >= 1000.0f ? juce::String (v / 1000.0f, v >= 10000.0f ? 1 : 2) + " kHz" : (v < 10.0f ? juce::String (v, 2) : juce::String (juce::roundToInt (v))) + " Hz";
            case Unit::Mult:    return "x" + juce::String (v, 2);
            case Unit::Bool:    return v > 0.5f ? "ON" : "OFF";
            case Unit::Choice:  return juce::StringArray::fromTokens (PL (d.choices), "|", "")[juce::roundToInt (v)];
            case Unit::Plain:   default: return juce::String (v, 2);
        }
    }

    juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
    {
        juce::AudioProcessorValueTreeState::ParameterLayout layout;
        for (int i = 0; i < kNumParams; ++i)
        {
            const auto& d = paramDefs()[(size_t) i];
            const juce::ParameterID pid (d.id, 1);
            if (d.unit == Unit::Bool)
                layout.add (std::make_unique<juce::AudioParameterBool> (pid, PL (d.name), d.def > 0.5f));
            else if (d.unit == Unit::Choice)
                layout.add (std::make_unique<juce::AudioParameterChoice> (pid, PL (d.name), juce::StringArray::fromTokens (PL (d.choices), "|", ""), (int) d.def));
            else
                layout.add (std::make_unique<juce::AudioParameterFloat> (pid, PL (d.name), rangeFor (d), d.def,
                    juce::AudioParameterFloatAttributes().withStringFromValueFunction ([i] (float v, int) { return valueText (i, v); })));
        }
        return layout;
    }

    Values defaultValues()
    {
        Values v {};
        for (int i = 0; i < kNumParams; ++i) v[(size_t) i] = paramDefs()[(size_t) i].def;
        return v;
    }

    std::map<juce::String, float> valuesToMap (const Values& v)
    {
        std::map<juce::String, float> m;
        for (int i = 0; i < kNumParams; ++i) m[paramDefs()[(size_t) i].id] = v[(size_t) i];
        return m;
    }

    void mapToValues (const std::map<juce::String, float>& m, Values& v)
    {
        for (auto& kv : m)
        {
            const int i = paramIndex (kv.first);
            if (i >= 0)
            {
                const auto& d = paramDefs()[(size_t) i];
                v[(size_t) i] = juce::jlimit (d.min, d.max, kv.second);
            }
        }
    }
}
