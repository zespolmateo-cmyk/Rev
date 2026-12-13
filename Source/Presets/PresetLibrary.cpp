#include "PresetLibrary.h"

namespace mrp
{
    namespace
    {
        struct Space
        {
            const char* name; const char* category; int type;
            float time, size, pd, attack, erLevel, erSize, diffusion, density, lowMult, highMult, highCut, lowCut, mod;
            const char* tags;        // tagi rozdzielone przecinkami (PL)
        };

        //   nazwa                 kategoria        typ          czas  rozm  pd  atak  ER   ERroz dyf  gęst  bas   góra  HC     LC   mod
        const Space spaces[] = {
            { "Concert Hall",     "Sale",          rtHall,      2.4f, 75, 25, 35,  -4, 60, 75, 75, 1.3f, 0.55f, 14000, 60, 20, "hall,koncert,orkiestra,naturalny" },
            { "Grand Hall",       "Sale",          rtHall,      3.2f, 90, 35, 40,  -5, 70, 80, 80, 1.35f,0.5f,  12000, 60, 25, "hall,orkiestra,szeroki,epicki" },
            { "Wooden Hall",      "Sale",          rtHall,      1.9f, 60, 22, 30,  -3, 55, 70, 70, 1.4f, 0.45f, 11000, 70, 15, "hall,drewno,ciepły,akustyczny" },
            { "Bright Hall",      "Sale",          rtHall,      2.2f, 70, 24, 30,  -4, 60, 75, 75, 1.1f, 0.85f, 18000, 80, 20, "hall,jasny,pop,wokal" },
            { "Scoring Stage",    "Film i post",   rtHall,      1.6f, 70, 15, 25,  -3, 50, 70, 70, 1.2f, 0.65f, 15000, 50, 15, "hall,film,orkiestra,naturalny" },
            { "Opera House",      "Sale",          rtHall,      2.0f, 80, 28, 35,  -4, 65, 72, 72, 1.25f,0.6f,  13000, 60, 18, "hall,opera,wokal,klasyka" },
            { "Chamber",          "Komory",        rtChamber,   1.4f, 50, 15, 25,  -3, 50, 70, 70, 1.1f, 0.7f,  14000, 80, 15, "chamber,klasyczny,wokal" },
            { "Echo Chamber",     "Komory",        rtChamber,   2.0f, 45, 20, 20,  -2, 45, 60, 65, 1.0f, 0.75f, 12000, 100,20, "chamber,vintage,lata 60,wokal" },
            { "Stone Chamber",    "Komory",        rtChamber,   1.8f, 55, 18, 25,  -3, 55, 65, 70, 0.9f, 0.8f,  15000, 90, 12, "chamber,kamień,jasny" },
            { "Small Room",       "Pokoje",        rtRoom,      0.5f, 25, 4,  15,  -1, 35, 60, 65, 1.0f, 0.7f,  15000, 80, 8,  "room,mały,akustyczny" },
            { "Live Room",        "Pokoje",        rtRoom,      0.8f, 40, 6,  20,  -1, 45, 65, 70, 1.05f,0.7f,  16000, 70, 10, "room,live,perkusja,gitara" },
            { "Drum Room",        "Pokoje",        rtRoom,      0.7f, 45, 3,  10,   0, 50, 55, 65, 1.1f, 0.75f, 16000, 90, 6,  "room,perkusja,punch" },
            { "Wood Room",        "Pokoje",        rtRoom,      0.6f, 35, 5,  20,  -2, 40, 65, 70, 1.3f, 0.5f,  12000, 80, 8,  "room,drewno,ciepły,akustyczny" },
            { "Vocal Booth",      "Pokoje",        rtRoom,      0.3f, 15, 2,  10,  -4, 25, 55, 60, 1.0f, 0.6f,  12000, 120,5,  "room,wokal,mały,suchy,dialog" },
            { "Studio A",         "Studio",        rtStudio,    1.0f, 50, 10, 25,  -2, 45, 70, 70, 1.1f, 0.7f,  15000, 80, 12, "studio,naturalny,miks" },
            { "Studio Live",      "Studio",        rtStudio,    1.3f, 55, 12, 25,  -2, 50, 70, 72, 1.15f,0.7f,  15000, 70, 12, "studio,live,gitara,pianino" },
            { "Vocal Plate",      "Płyty",         rtPlate,     2.0f, 45, 30, 15, -12, 20, 85, 85, 0.9f, 0.85f, 16000, 150,20, "plate,wokal,jasny,pop" },
            { "Gold Plate",       "Płyty",         rtPlate,     2.6f, 55, 25, 20, -12, 25, 85, 85, 1.0f, 0.75f, 15000, 120,35, "plate,bujny,wokal,ciepły" },
            { "Steel Plate",      "Płyty",         rtPlate,     1.5f, 40, 15, 10, -12, 20, 85, 85, 0.8f, 0.95f, 18000, 150,15, "plate,jasny,perkusja,werbel" },
            { "Vintage Plate",    "Płyty",         rtPlate,     2.2f, 50, 20, 20, -12, 25, 80, 80, 1.1f, 0.5f,  9000,  120,45, "plate,vintage,ciemny,lata 70" },
            { "Cathedral",        "Kościoły",      rtChurch,    6.0f, 95, 40, 50,  -6, 85, 80, 80, 1.4f, 0.45f, 10000, 50, 25, "kościół,ogromny,chór,ambient" },
            { "Stone Church",     "Kościoły",      rtChurch,    4.0f, 85, 32, 45,  -5, 75, 75, 78, 1.3f, 0.55f, 12000, 60, 20, "kościół,kamień,chór,organy" },
            { "Chapel",           "Kościoły",      rtChurch,    2.6f, 60, 20, 35,  -4, 55, 72, 75, 1.2f, 0.6f,  12000, 70, 18, "kościół,mały,wokal,akustyczny" },
            { "Ambience",         "Ambience",      rtAmbience,  0.4f, 20, 0,  10,   0, 30, 70, 70, 1.0f, 0.75f, 16000, 100,10, "ambience,subtelny,miks,przestrzeń" },
            { "Dialog Room",      "Film i post",   rtAmbience,  0.35f,25, 0,  10,  -1, 30, 65, 65, 0.9f, 0.7f,  12000, 150,6,  "dialog,film,post,pokój" },
            { "Car Interior",     "Film i post",   rtAmbience,  0.15f,10, 0,  5,    0, 15, 50, 55, 0.8f, 0.6f,  9000,  150,4,  "film,post,samochód,mały,dialog" },
            { "Arena",            "Areny",         rtArena,     3.5f, 95, 60, 45,  -6, 85, 75, 75, 1.2f, 0.5f,  11000, 60, 20, "arena,koncert,live,ogromny" },
            { "Stadium",          "Areny",         rtArena,     5.0f, 100,90, 55,  -7, 95, 70, 70, 1.1f, 0.45f, 9000,  60, 18, "arena,stadion,ogromny,echo" },
            { "Warehouse",        "Areny",         rtStudio,    2.8f, 90, 30, 30,  -3, 80, 55, 60, 1.3f, 0.7f,  13000, 60, 12, "industrialny,beton,duży" },
            { "Tunnel",           "Film i post",   rtChamber,   3.0f, 70, 70, 30,  -2, 80, 50, 55, 1.4f, 0.55f, 8000,  60, 10, "film,tunel,echo,sound design" },
            { "Tiled Bathroom",   "Pokoje",        rtRoom,      0.9f, 20, 2,  10,   0, 30, 60, 70, 0.8f, 1.0f,  18000, 150,8,  "room,łazienka,jasny,mały" },
            { "Stairwell",        "Komory",        rtChamber,   2.4f, 55, 15, 25,  -2, 60, 60, 70, 0.9f, 0.9f,  16000, 100,10, "klatka schodowa,jasny,echo" },
        };

        const char* sizeNames[4]  = { "S", "M", "L", "XL" };
        const char* sizeTags[4]   = { "mały", "średni", "duży", "ogromny" };
        const float timeMul[4]    = { 0.6f, 0.85f, 1.15f, 1.5f };
        const float sizeAdd[4]    = { -25.0f, -10.0f, 8.0f, 22.0f };
        const float pdMul[4]      = { 0.6f, 0.85f, 1.2f, 1.6f };
        const char* colourNames[3] = { "Dark", "Natural", "Bright" };
        const char* colourTags[3]  = { "ciemny", "naturalny", "jasny" };

        juce::StringArray tagList (const char* csv)
        {
            auto t = juce::StringArray::fromTokens (PL (csv), ",", "");
            t.trim(); t.removeEmptyStrings();
            return t;
        }

        // synonimy angielskie -> polskie tagi (wyszukiwanie)
        const std::map<juce::String, juce::String>& synonyms()
        {
            static const std::map<juce::String, juce::String> s = {
                { "vocal", "wokal" }, { "vox", "wokal" }, { "voice", "wokal" }, { "drum", "perkusja" }, { "drums", "perkusja" },
                { "snare", "werbel" }, { "dark", "ciemny" }, { "bright", "jasny" }, { "warm", "ciepły" }, { "small", "mały" },
                { "large", "duży" }, { "big", "duży" }, { "huge", "ogromny" }, { "church", "kościół" }, { "choir", "chór" },
                { "orchestra", "orkiestra" }, { "strings", "orkiestra" }, { "lush", "bujny" }, { "wide", "szeroki" },
                { "creative", "kreatywny" }, { "guitar", "gitara" }, { "piano", "pianino" }, { "synth", "syntezator" },
                { "pad", "pad" }, { "movie", "film" }, { "favourite", "ulubione" }, { "favorite", "ulubione" }, { "wood", "drewno" },
                { "stone", "kamień" }, { "natural", "naturalny" }, { "subtle", "subtelny" }, { "imported", "import" }
            };
            return s;
        }

        juce::String norm (juce::String s)
        {
            s = s.toLowerCase();
            const juce::String from = PL ("ąćęłńóśźż"), to = "acelnoszz";
            for (int i = 0; i < from.length(); ++i) s = s.replaceCharacter (from[i], to[i]);
            return s;
        }
    }

    PresetLibrary::PresetLibrary()
    {
        buildFactory();
        factoryCount = presets.size();
        loadUserTags();
        rescanUser();
    }

    void PresetLibrary::buildFactory()
    {
        auto add = [this] (const juce::String& name, const juce::String& cat, const juce::StringArray& tags, std::map<juce::String, float> v)
        {
            auto* p = presets.add (new PresetInfo());
            p->name = name; p->category = cat; p->tags = tags; p->values = std::move (v); p->factory = true;
        };

        auto base = [] (const Space& s, int sz, int col, int eng)
        {
            std::map<juce::String, float> v;
            const float t = s.time * timeMul[sz];
            v["engine"] = (float) eng;
            v["type"] = (float) s.type;
            v["time"] = juce::jlimit (0.1f, 30.0f, t);
            v["size"] = juce::jlimit (10.0f, 100.0f, s.size + sizeAdd[sz]);
            v["predelay"] = juce::jlimit (0.0f, 500.0f, s.pd * pdMul[sz]);
            v["attack"] = s.attack;
            v["er_level"] = s.erLevel;
            v["er_size"] = juce::jlimit (0.0f, 100.0f, s.erSize + sizeAdd[sz] * 0.6f);
            v["diffusion"] = juce::jlimit (0.0f, 100.0f, s.diffusion + (eng == engAura ? 5.0f : 0.0f));
            v["density"] = juce::jlimit (0.0f, 100.0f, s.density + (eng == engAura ? 10.0f : 0.0f));
            v["low_mult"] = s.lowMult;
            v["high_mult"] = s.highMult;
            v["high_cut"] = s.highCut;
            v["low_cut"] = s.lowCut;
            v["mod_depth"] = juce::jlimit (0.0f, 100.0f, s.mod + (eng == engAura ? 15.0f : 0.0f));
            v["mix"] = s.type == rtRoom || s.type == rtAmbience ? 25.0f : 30.0f;
            if (col == 0) { v["high_mult"] = s.highMult * 0.7f; v["tilt"] = -2.0f; v["high_cut"] = std::max (3000.0f, s.highCut * 0.6f); }
            if (col == 2) { v["high_mult"] = std::min (2.0f, s.highMult * 1.3f); v["tilt"] = 1.5f; v["high_cut"] = std::min (18000.0f, s.highCut * 1.25f); }
            return v;
        };

        const int numSpaces = (int) (sizeof (spaces) / sizeof (spaces[0]));
        const auto engNames = engineNames();

        // 1) przestrzenie x rozmiary x barwy x silniki
        for (int e = 0; e < 2; ++e)
            for (int si = 0; si < numSpaces; ++si)
                for (int sz = 0; sz < 4; ++sz)
                    for (int col = 0; col < 3; ++col)
                    {
                        const auto& s = spaces[si];
                        auto tags = tagList (s.tags);
                        tags.add (PL (sizeTags[sz])); tags.add (PL (colourTags[col])); tags.add (engNames[e].toLowerCase());
                        tags.removeDuplicates (true);
                        add (juce::String (s.name) + " " + sizeNames[sz] + " " + colourNames[col] + " (" + engNames[e] + ")", PL (s.category), tags, base (s, sz, col, e));
                    }

        // 2) warianty surround (szeroka obwiednia, więcej tyłu i góry)
        for (int e = 0; e < 2; ++e)
            for (int si = 0; si < numSpaces; ++si)
                for (int sz = 0; sz < 4; ++sz)
                {
                    const auto& s = spaces[si];
                    auto v = base (s, sz, 1, e);
                    v["width"] = 140.0f; v["bal_rear"] = 1.5f; v["bal_side"] = 1.0f; v["bal_topf"] = 1.0f; v["bal_topm"] = 1.5f; v["bal_topr"] = 1.0f;
                    v["bal_center"] = -3.0f; v["bal_lfe"] = -18.0f;
                    auto tags = tagList (s.tags);
                    tags.addArray ({ "surround", "3d", "immersive", PL (sizeTags[sz]), engNames[e].toLowerCase() });
                    tags.removeDuplicates (true);
                    add (juce::String (s.name) + " " + sizeNames[sz] + " Wide 3D (" + engNames[e] + ")", PL ("Surround 3D"), tags, v);
                }

        // 3) warianty wokalne (odmaskowywanie, low cut, predelay)
        for (int si = 0; si < numSpaces; ++si)
            for (int sz = 0; sz < 4; ++sz)
            {
                const auto& s = spaces[si];
                auto v = base (s, sz, 1, engPrism);
                v["unmask_on"] = 1.0f; v["unmask_amount"] = 55.0f; v["unmask_sens"] = 55.0f;
                v["low_cut"] = std::max (150.0f, s.lowCut); v["predelay"] = std::max (25.0f, s.pd * pdMul[sz]); v["mix"] = 22.0f;
                auto tags = tagList (s.tags);
                tags.addArray ({ "wokal", "odmaskowanie", PL (sizeTags[sz]) });
                tags.removeDuplicates (true);
                add (juce::String (s.name) + " " + sizeNames[sz] + " Vocal", "Wokale", tags, v);
            }

        // 4) warianty perkusyjne (pokoje, płyty, studio, komory)
        for (int si = 0; si < numSpaces; ++si)
        {
            const auto& s = spaces[si];
            if (s.type != rtRoom && s.type != rtPlate && s.type != rtStudio && s.type != rtChamber) continue;
            for (int sz = 0; sz < 4; ++sz)
            {
                auto v = base (s, sz, 2, engPrism);
                v["low_cut"] = std::max (120.0f, s.lowCut); v["attack"] = 10.0f; v["tail_sup"] = 20.0f; v["comp_amount"] = 25.0f; v["mix"] = 20.0f;
                v["unmask_on"] = 0.0f;
                auto tags = tagList (s.tags);
                tags.addArray ({ "perkusja", "punch", PL (sizeTags[sz]) });
                tags.removeDuplicates (true);
                add (juce::String (s.name) + " " + sizeNames[sz] + " Drums", "Perkusja", tags, v);
            }
        }

        // 5) presety kuratorskie: efekty kreatywne, tempo, post
        auto cur = [&add] (const char* name, const char* cat, const char* tags, std::map<juce::String, float> v) { add (PL (name), PL (cat), tagList (tags), std::move (v)); };
        cur ("Frozen Pad Cloud",        "Kreatywne", "freeze,pad,ambient,kreatywny,syntezator", { { "engine", 1 }, { "type", rtHall }, { "time", 12 }, { "size", 95 }, { "freeze", 1 }, { "mod_depth", 60 }, { "mix", 60 }, { "chorus_on", 1 }, { "chorus_depth", 50 } });
        cur ("Infinite Choir Hold",     "Kreatywne", "freeze,chór,kościół,kreatywny", { { "engine", 1 }, { "type", rtChurch }, { "time", 20 }, { "size", 100 }, { "freeze", 1 }, { "mix", 50 } });
        cur ("Eighties Gated Snare",    "Kreatywne", "gate,perkusja,werbel,lata 80,kreatywny", { { "type", rtPlate }, { "time", 2.5f }, { "size", 60 }, { "gate_on", 1 }, { "gate_thresh", -35 }, { "gate_hold", 180 }, { "gate_release", 40 }, { "mix", 35 }, { "attack", 5 } });
        cur ("Gated Tom Explosion",     "Kreatywne", "gate,perkusja,tom,lata 80,kreatywny", { { "type", rtArena }, { "time", 3.0f }, { "size", 80 }, { "gate_on", 1 }, { "gate_thresh", -30 }, { "gate_hold", 300 }, { "gate_release", 60 }, { "mix", 40 }, { "drive", 25 } });
        cur ("Ducked Vocal Hall",       "Wokale",    "wokal,tłumienie,hall,czysty", { { "type", rtHall }, { "time", 2.6f }, { "size", 70 }, { "tail_sup", 70 }, { "tail_sup_rel", 600 }, { "mix", 30 }, { "unmask_amount", 50 } });
        cur ("Ducked Rap Plate",        "Wokale",    "wokal,rap,plate,tłumienie", { { "type", rtPlate }, { "time", 1.6f }, { "tail_sup", 80 }, { "tail_sup_rel", 300 }, { "mix", 25 }, { "low_cut", 200 } });
        cur ("Chorus Dream Plate",      "Kreatywne", "chorus,plate,wokal,bujny,kreatywny", { { "engine", 1 }, { "type", rtPlate }, { "time", 3.0f }, { "chorus_on", 1 }, { "chorus_rate", 0.6f }, { "chorus_depth", 70 }, { "chorus_mix", 60 }, { "mix", 35 } });
        cur ("Shimmering Strings Hall", "Kreatywne", "chorus,orkiestra,hall,bujny", { { "engine", 1 }, { "type", rtHall }, { "time", 4.0f }, { "size", 90 }, { "chorus_on", 1 }, { "chorus_depth", 45 }, { "mod_depth", 50 }, { "mix", 35 } });
        cur ("Lo-Fi Dirty Room",        "Kreatywne", "lo-fi,przester,room,kreatywny,vintage", { { "type", rtRoom }, { "time", 0.9f }, { "drive", 60 }, { "high_cut", 5000 }, { "low_cut", 250 }, { "tilt", -3 }, { "mix", 35 } });
        cur ("Broken Radio Space",      "Kreatywne", "lo-fi,przester,radio,sound design", { { "type", rtAmbience }, { "time", 1.2f }, { "drive", 80 }, { "high_cut", 3500 }, { "low_cut", 500 }, { "mix", 40 } });
        cur ("Squashed Drum Room",      "Perkusja",  "perkusja,kompresor,room,punch", { { "type", rtRoom }, { "time", 0.8f }, { "size", 45 }, { "comp_amount", 75 }, { "comp_attack", 3 }, { "comp_release", 80 }, { "mix", 25 } });
        cur ("Pumping Ambience",        "Kreatywne", "kompresor,ambience,pompowanie,edm", { { "type", rtAmbience }, { "time", 1.0f }, { "comp_amount", 85 }, { "comp_release", 250 }, { "tail_sup", 50 }, { "mix", 35 } });
        cur ("Tempo Hall 1/4",          "Tempo",     "tempo,sync,hall,pop", { { "type", rtHall }, { "time_sync", 1 }, { "time_note", 3 }, { "pd_sync", 1 }, { "pd_note", 4 }, { "mix", 30 } });
        cur ("Tempo Plate 1/8",         "Tempo",     "tempo,sync,plate,wokal", { { "type", rtPlate }, { "time_sync", 1 }, { "time_note", 1 }, { "pd_sync", 1 }, { "pd_note", 2 }, { "mix", 28 } });
        cur ("Tempo Room 1/16",         "Tempo",     "tempo,sync,room,perkusja", { { "type", rtRoom }, { "time_sync", 1 }, { "time_note", 0 }, { "pd_sync", 1 }, { "pd_note", 0 }, { "mix", 22 } });
        cur ("Tempo Cathedral 2 Bars",  "Tempo",     "tempo,sync,kościół,ambient", { { "engine", 1 }, { "type", rtChurch }, { "time_sync", 1 }, { "time_note", 5 }, { "pd_sync", 1 }, { "pd_note", 7 }, { "mix", 35 } });
        cur ("Dialog Clean Space",      "Film i post", "dialog,film,post,odmaskowanie,czysty", { { "type", rtAmbience }, { "time", 0.45f }, { "unmask_amount", 75 }, { "unmask_key", ukInputFront }, { "low_cut", 180 }, { "mix", 20 } });
        cur ("ADR Room Match",          "Film i post", "dialog,adr,film,post,pokój", { { "type", rtRoom }, { "time", 0.4f }, { "size", 30 }, { "er_level", 2 }, { "tail_level", -6 }, { "mix", 25 } });
        cur ("Atmos Forest Air",        "Surround 3D", "surround,3d,ambient,film,natura", { { "engine", 1 }, { "type", rtAmbience }, { "time", 1.5f }, { "width", 150 }, { "bal_topm", 3 }, { "bal_topf", 2 }, { "bal_topr", 2 }, { "bal_center", -6 }, { "mix", 40 } });
        cur ("Atmos Cathedral Dome",    "Surround 3D", "surround,3d,kościół,ogromny,chór", { { "engine", 1 }, { "type", rtChurch }, { "time", 7 }, { "size", 100 }, { "width", 150 }, { "bal_topm", 4 }, { "bal_topf", 3 }, { "bal_topr", 3 }, { "mix", 40 } });
        cur ("Atmos Stadium Crowd",     "Surround 3D", "surround,3d,arena,stadion,live", { { "type", rtArena }, { "time", 4.5f }, { "width", 140 }, { "bal_rear", 3 }, { "bal_side", 2 }, { "bal_center", -9 }, { "mix", 35 } });
        cur ("Immersive Music Hall",    "Surround 3D", "surround,3d,hall,muzyka,orkiestra", { { "engine", 1 }, { "type", rtHall }, { "time", 2.8f }, { "size", 85 }, { "width", 130 }, { "bal_topf", 1 }, { "bal_rear", 1 }, { "mix", 35 } });
        cur ("Lead Vocal Pop Plate",    "Wokale",    "wokal,pop,plate,jasny", { { "type", rtPlate }, { "time", 1.8f }, { "predelay", 45 }, { "low_cut", 180 }, { "high_mult", 0.8f }, { "unmask_amount", 60 }, { "mix", 22 } });
        cur ("Backing Vocals Wide Hall","Wokale",    "wokal,chórki,hall,szeroki,bujny", { { "engine", 1 }, { "type", rtHall }, { "time", 2.6f }, { "width", 140 }, { "low_cut", 200 }, { "mix", 35 }, { "unmask_on", 0 } });
        cur ("Ballad Vocal Cathedral",  "Wokale",    "wokal,ballada,kościół,bujny", { { "engine", 1 }, { "type", rtChurch }, { "time", 3.5f }, { "predelay", 60 }, { "low_cut", 160 }, { "unmask_amount", 60 }, { "mix", 25 } });
        cur ("Acoustic Guitar Room",    "Instrumenty", "gitara,akustyczny,room,naturalny", { { "type", rtStudio }, { "time", 1.1f }, { "size", 45 }, { "mix", 22 } });
        cur ("Grand Piano Hall",        "Instrumenty", "pianino,hall,klasyka,naturalny", { { "engine", 1 }, { "type", rtHall }, { "time", 2.2f }, { "size", 75 }, { "mix", 25 } });
        cur ("Synth Lead Space",        "Instrumenty", "syntezator,lead,plate,tempo", { { "type", rtPlate }, { "time_sync", 1 }, { "time_note", 2 }, { "chorus_on", 1 }, { "chorus_depth", 30 }, { "mix", 30 } });
        cur ("Strings Section Hall",    "Instrumenty", "orkiestra,smyczki,hall,bujny", { { "engine", 1 }, { "type", rtHall }, { "time", 2.9f }, { "size", 85 }, { "attack", 45 }, { "mix", 30 } });
        cur ("Brass Stage",             "Instrumenty", "dęte,orkiestra,film,hall", { { "type", rtHall }, { "time", 1.9f }, { "size", 70 }, { "er_level", -1 }, { "mix", 25 } });
        cur ("Kick Short Room",         "Perkusja",  "perkusja,stopa,room,krótki", { { "type", rtRoom }, { "time", 0.35f }, { "size", 30 }, { "low_cut", 60 }, { "high_cut", 6000 }, { "mix", 18 } });
        cur ("Snare Bright Plate",      "Perkusja",  "perkusja,werbel,plate,jasny", { { "type", rtPlate }, { "time", 1.4f }, { "high_mult", 1.0f }, { "low_cut", 200 }, { "mix", 25 } });
        cur ("Overhead Air",            "Perkusja",  "perkusja,overhead,ambience,jasny", { { "type", rtAmbience }, { "time", 0.6f }, { "tilt", 2 }, { "low_cut", 300 }, { "mix", 20 } });
        cur ("Mix Bus Glue Space",      "Miks",      "miks,subtelny,ambience,klej", { { "type", rtAmbience }, { "time", 0.7f }, { "mix", 10 }, { "low_cut", 150 } });
        cur ("Master Subtle Depth",     "Miks",      "mastering,subtelny,hall", { { "type", rtHall }, { "time", 1.5f }, { "mix", 6 }, { "low_cut", 200 }, { "high_cut", 12000 } });
        cur ("Reverse-Like Swell",      "Kreatywne", "narastanie,kreatywny,ambient,sound design", { { "engine", 1 }, { "type", rtHall }, { "time", 4 }, { "attack", 100 }, { "predelay", 120 }, { "er_level", -48 }, { "mix", 40 } });
        cur ("Endless Space Drone",     "Kreatywne", "ambient,drone,kreatywny,ogromny", { { "engine", 1 }, { "type", rtChurch }, { "time", 30 }, { "size", 100 }, { "mod_depth", 80 }, { "mix", 50 } });
        cur ("Metallic Tunnel FX",      "Kreatywne", "sound design,tunel,metal,kreatywny", { { "type", rtChamber }, { "time", 3 }, { "size", 20 }, { "diffusion", 10 }, { "density", 20 }, { "high_mult", 1.5f }, { "mix", 40 } });
        cur ("Haunted Corridor",        "Kreatywne", "sound design,film,horror,ciemny", { { "engine", 1 }, { "type", rtChamber }, { "time", 4.5f }, { "tilt", -4 }, { "chorus_on", 1 }, { "chorus_depth", 60 }, { "mix", 45 } });
        cur ("Space Station",           "Kreatywne", "sound design,sci-fi,kreatywny,chorus", { { "engine", 1 }, { "type", rtArena }, { "time", 6 }, { "chorus_on", 1 }, { "chorus_rate", 0.2f }, { "drive", 20 }, { "mix", 45 } });
    }

    // ---- wyszukiwanie i tagi ---------------------------------------------------------------------
    juce::StringArray PresetLibrary::tagsOf (int index) const
    {
        auto t = presets[index]->tags;
        auto it = userTags.find (presets[index]->name);
        if (it != userTags.end()) t.addArray (it->second);
        t.removeDuplicates (true);
        return t;
    }

    juce::Array<int> PresetLibrary::search (const juce::String& query, const juce::StringArray& required) const
    {
        juce::StringArray words;
        words.addTokens (norm (query), " ,;", "\"");
        words.removeEmptyStrings();
        for (auto& w : words) { auto it = synonyms().find (w); if (it != synonyms().end()) w = norm (it->second); }

        juce::Array<int> result;
        for (int i = 0; i < presets.size(); ++i)
        {
            const auto tags = tagsOf (i);
            bool ok = true;
            for (auto& r : required) if (! tags.contains (r, true)) { ok = false; break; }
            if (! ok) continue;
            if (! words.isEmpty())
            {
                juce::String hay = norm (presets[i]->name + " " + presets[i]->category + " " + tags.joinIntoString (" "));
                for (auto& w : words) if (! hay.contains (w)) { ok = false; break; }
            }
            if (ok) result.add (i);
        }
        return result;
    }

    juce::StringArray PresetLibrary::allTags (int maxCount) const
    {
        std::map<juce::String, int> count;
        for (int i = 0; i < presets.size(); ++i) for (auto& t : tagsOf (i)) ++count[t];
        std::vector<std::pair<int, juce::String>> v;
        for (auto& kv : count) v.push_back ({ -kv.second, kv.first });
        std::sort (v.begin(), v.end());
        juce::StringArray out;
        // ulubione zawsze na początku
        out.add (PL ("ulubione"));
        for (auto& p : v) if (out.size() < maxCount) out.addIfNotAlreadyThere (p.second);
        return out;
    }

    void PresetLibrary::addUserTag (int index, const juce::String& tag)
    {
        const auto t = tag.trim().toLowerCase();
        if (t.isEmpty() || ! juce::isPositiveAndBelow (index, presets.size())) return;
        userTags[presets[index]->name].addIfNotAlreadyThere (t);
        saveUserTags();
    }

    void PresetLibrary::removeUserTag (int index, const juce::String& tag)
    {
        if (! juce::isPositiveAndBelow (index, presets.size())) return;
        auto it = userTags.find (presets[index]->name);
        if (it != userTags.end()) { it->second.removeString (tag, true); saveUserTags(); }
    }

    void PresetLibrary::setFavourite (int index, bool fav)
    {
        if (fav) addUserTag (index, PL ("ulubione")); else removeUserTag (index, PL ("ulubione"));
    }

    int PresetLibrary::indexOf (const juce::String& name) const
    {
        for (int i = 0; i < presets.size(); ++i) if (presets[i]->name == name) return i;
        return -1;
    }

    Values PresetLibrary::valuesFor (int index, const Values& current) const
    {
        Values v = defaultValues();
        // balans głośników, wyjście i bypass należą do miksu - zostają, chyba że preset je ustawia
        for (int i = pBalFront; i <= pBalTopR; ++i) v[(size_t) i] = current[(size_t) i];
        v[pOutput] = current[pOutput];
        v[pBypass] = current[pBypass];
        mapToValues (presets[index]->values, v);
        return v;
    }

    // ---- pliki ----------------------------------------------------------------------------------------
    juce::File PresetLibrary::rootFolder()
    {
        return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Mateo").getChildFile ("Mateo Reverb Pro");
    }

    juce::File PresetLibrary::userFolder() { return rootFolder().getChildFile ("Presets"); }

    void PresetLibrary::loadUserTags()
    {
        userTags.clear();
        if (auto xml = juce::XmlDocument::parse (rootFolder().getChildFile ("tags.xml")))
            for (auto* e : xml->getChildIterator())
                userTags[e->getStringAttribute ("name")] = juce::StringArray::fromTokens (e->getStringAttribute ("tags"), ",", "");
    }

    void PresetLibrary::saveUserTags() const
    {
        juce::XmlElement root ("TAGS");
        for (auto& kv : userTags)
        {
            if (kv.second.isEmpty()) continue;
            auto* e = root.createNewChildElement ("P");
            e->setAttribute ("name", kv.first);
            e->setAttribute ("tags", kv.second.joinIntoString (","));
        }
        rootFolder().createDirectory();
        root.writeTo (rootFolder().getChildFile ("tags.xml"));
    }

    void PresetLibrary::rescanUser()
    {
        presets.removeRange (factoryCount, presets.size() - factoryCount);
        for (auto folder : { userFolder(), rootFolder().getChildFile ("Imported") })
        {
            if (! folder.isDirectory()) continue;
            for (auto& f : folder.findChildFiles (juce::File::findFiles, true, juce::String ("*") + fileExtension))
                if (auto xml = juce::XmlDocument::parse (f))
                {
                    auto* p = presets.add (new PresetInfo());
                    p->factory = false;
                    p->file = f;
                    p->name = xml->getStringAttribute ("name", f.getFileNameWithoutExtension());
                    p->category = xml->getStringAttribute ("category", PL ("Użytkownika"));
                    p->tags = juce::StringArray::fromTokens (xml->getStringAttribute ("tags"), ",", "");
                    p->tags.add (PL ("użytkownika"));
                    for (auto* e : xml->getChildWithTagNameIterator ("V"))
                        p->values[e->getStringAttribute ("id")] = (float) e->getDoubleAttribute ("value");
                }
        }
    }

    bool PresetLibrary::saveUser (const juce::String& name, const Values& v, const juce::StringArray& tags)
    {
        juce::XmlElement root ("MATEO_REVERB_PRESET");
        root.setAttribute ("name", name);
        root.setAttribute ("category", PL ("Użytkownika"));
        root.setAttribute ("tags", tags.joinIntoString (","));
        for (int i = 0; i < kNumParams; ++i)
        {
            if (i == pBypass) continue;
            auto* e = root.createNewChildElement ("V");
            e->setAttribute ("id", paramDefs()[(size_t) i].id);
            e->setAttribute ("value", v[(size_t) i]);
        }
        userFolder().createDirectory();
        const bool ok = root.writeTo (userFolder().getChildFile (juce::File::createLegalFileName (name) + fileExtension));
        rescanUser();
        return ok;
    }

    // ---- import (heurystyczny) ----------------------------------------------------------------------
    bool PresetLibrary::parseForeignPreset (const juce::File& f, std::map<juce::String, float>& out, juce::String& name, juce::StringArray& tags)
    {
        auto xml = juce::XmlDocument::parse (f);
        if (xml == nullptr) return false;
        name = f.getFileNameWithoutExtension();
        const auto lowerFile = (f.getFullPathName() + " " + xml->toString().substring (0, 4000)).toLowerCase();
        if (lowerFile.contains ("stratus")) tags.add ("stratus");
        if (lowerFile.contains ("symphony")) tags.add ("symphony");

        // zbierz wszystkie pary nazwa -> wartość (atrybuty i elementy typu <param name=.. value=..>)
        std::vector<std::pair<juce::String, juce::String>> pairs;
        std::function<void (const juce::XmlElement&)> walk = [&] (const juce::XmlElement& e)
        {
            juce::String pname;
            for (auto key : { "name", "id", "param", "parameter", "key", "label" })
                if (e.hasAttribute (key)) { pname = e.getStringAttribute (key); break; }
            juce::String pval;
            for (auto key : { "value", "val", "v", "normalized", "normalised" })
                if (e.hasAttribute (key)) { pval = e.getStringAttribute (key); break; }
            if (pname.isNotEmpty() && pval.isNotEmpty()) pairs.push_back ({ pname, pval });
            else if (pname.isNotEmpty() && e.getAllSubText().trim().containsOnly ("0123456789.-eE+") && e.getAllSubText().trim().isNotEmpty())
                pairs.push_back ({ pname, e.getAllSubText().trim() });
            for (int i = 0; i < e.getNumAttributes(); ++i)
            {
                const auto v = e.getAttributeValue (i).trim();
                if (v.isNotEmpty() && v.containsOnly ("0123456789.-eE+")) pairs.push_back ({ e.getAttributeName (i), v });
            }
            if (e.getNumChildElements() == 0 && e.getAllSubText().trim().containsOnly ("0123456789.-eE+") && e.getAllSubText().trim().isNotEmpty())
                pairs.push_back ({ e.getTagName(), e.getAllSubText().trim() });
            if (e.hasAttribute ("presetName")) name = e.getStringAttribute ("presetName");
            for (auto* c : e.getChildIterator()) walk (*c);
        };
        walk (*xml);

        struct Rule { const char* keys; const char* id; };
        // kolejność ma znaczenie - bardziej szczegółowe najpierw
        const Rule rules[] = {
            { "early level|er level|reflection level|reflections level|early reflections", "er_level" },
            { "tail level|reverb level|late level", "tail_level" },
            { "pre-delay|predelay|pre delay", "predelay" },
            { "reverb time|decay time|rt60|decay|reverb length", "time" },
            { "bass mult|low mult|bass ratio|lf mult|low decay", "low_mult" },
            { "treble mult|high mult|hf mult|treble ratio|high decay|damping", "high_mult" },
            { "hi cut|high cut|lowpass|low pass|hf cut", "high_cut" },
            { "lo cut|low cut|highpass|high pass|lf cut", "low_cut" },
            { "attack|build", "attack" },
            { "diffusion", "diffusion" },
            { "density", "density" },
            { "size|room size", "size" },
            { "modulation|mod depth|chorus depth", "mod_depth" },
            { "width|spread", "width" },
            { "wet/dry|mix|wet", "mix" },
        };

        for (auto& pr : pairs)
        {
            const auto key = pr.first.toLowerCase().replaceCharacter ('_', ' ');
            const float raw = (float) pr.second.getDoubleValue();
            for (auto& r : rules)
            {
                bool match = false;
                for (auto& k : juce::StringArray::fromTokens (r.keys, "|", "")) if (key.contains (k)) { match = true; break; }
                if (! match || out.count (r.id)) continue;
                const int idx = paramIndex (r.id);
                const auto& d = paramDefs()[(size_t) idx];
                float v = raw;
                const juce::String id (r.id);
                // wartości znormalizowane 0..1 -> zakres parametru
                const bool normalised = raw >= 0.0f && raw <= 1.0f && d.max > 2.0f && id != "time";
                if (normalised) v = rangeFor (d).convertFrom0to1 (raw);
                if (id == "time" && raw > 60.0f) v = raw / 1000.0f;            // ms -> s
                if (id == "predelay" && raw > 0.0f && raw < 1.0f) v = raw * 1000.0f;
                if ((id == "er_level" || id == "tail_level") && raw > 0.0f && raw <= 1.0f) v = 20.0f * std::log10 (std::max (raw, 0.004f));
                if ((id == "mix") && raw > 0.0f && raw <= 1.0f) v = raw * 100.0f;
                out[r.id] = juce::jlimit (d.min, d.max, v);
                break;
            }
        }
        return out.size() >= 2;
    }

    PresetLibrary::ImportResult PresetLibrary::importFiles (const juce::Array<juce::File>& files)
    {
        ImportResult res;
        auto folder = rootFolder().getChildFile ("Imported");
        folder.createDirectory();
        juce::Array<juce::File> list;
        for (auto& f : files)
        {
            if (f.isDirectory()) list.addArray (f.findChildFiles (juce::File::findFiles, true, "*.xml;*.preset;*.xmp"));
            else list.add (f);
        }
        for (auto& f : list)
        {
            std::map<juce::String, float> vals;
            juce::String name;
            juce::StringArray tags;
            if (! parseForeignPreset (f, vals, name, tags)) { ++res.skipped; res.messages.add (f.getFileName() + PL (": nie rozpoznano parametrów")); continue; }
            Values v = defaultValues();
            mapToValues (vals, v);
            juce::XmlElement root ("MATEO_REVERB_PRESET");
            root.setAttribute ("name", name);
            root.setAttribute ("category", "Import");
            tags.add ("import");
            root.setAttribute ("tags", tags.joinIntoString (","));
            for (auto& kv : vals)
            {
                auto* e = root.createNewChildElement ("V");
                e->setAttribute ("id", kv.first);
                e->setAttribute ("value", kv.second);
            }
            root.writeTo (folder.getChildFile (juce::File::createLegalFileName (name) + fileExtension));
            ++res.imported;
            res.messages.add (name + ": " + juce::String ((int) vals.size()) + PL (" parametrów"));
        }
        rescanUser();
        return res;
    }
}
