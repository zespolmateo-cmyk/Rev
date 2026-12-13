#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Common/Params.h"
#include <map>

namespace mrp
{
    struct PresetInfo
    {
        juce::String name, category;
        juce::StringArray tags;                 // tagi fabryczne / zapisane w pliku
        std::map<juce::String, float> values;   // nadpisania względem wartości domyślnych
        bool factory = true;
        juce::File file;
    };

    // Biblioteka presetów: fabryczne (generowane), użytkownika, importowane; wyszukiwanie i tagi
    class PresetLibrary
    {
    public:
        PresetLibrary();

        int size() const { return presets.size(); }
        const PresetInfo& operator[] (int i) const { return *presets[i]; }
        int numFactory() const { return factoryCount; }

        // wyszukiwanie: wszystkie słowa muszą pasować (nazwa, kategoria, tagi + synonimy), wszystkie wybrane tagi wymagane
        juce::Array<int> search (const juce::String& query, const juce::StringArray& requiredTags) const;
        juce::StringArray allTags (int maxCount = 40) const;            // najczęstsze tagi
        juce::StringArray tagsOf (int index) const;                     // fabryczne + użytkownika

        // tagi użytkownika (wielokrotne tagowanie) i ulubione
        void addUserTag (int index, const juce::String& tag);
        void removeUserTag (int index, const juce::String& tag);
        bool isFavourite (int index) const { return tagsOf (index).contains (PL ("ulubione")); }
        void setFavourite (int index, bool fav);

        int indexOf (const juce::String& name) const;
        Values valuesFor (int index, const Values& current) const;     // pełny zestaw wartości do zastosowania

        // presety użytkownika
        static juce::File rootFolder();
        static juce::File userFolder();
        bool saveUser (const juce::String& name, const Values& v, const juce::StringArray& tags);
        void rescanUser();

        // import presetów Stratus / Symphony (XML) - heurystyczne mapowanie nazw parametrów
        struct ImportResult { int imported = 0, skipped = 0; juce::StringArray messages; };
        ImportResult importFiles (const juce::Array<juce::File>& files);
        static bool parseForeignPreset (const juce::File& f, std::map<juce::String, float>& out, juce::String& name, juce::StringArray& tags);

        static constexpr const char* fileExtension = ".mrpreset";

    private:
        void buildFactory();
        void loadUserTags();
        void saveUserTags() const;

        juce::OwnedArray<PresetInfo> presets;
        int factoryCount = 0;
        std::map<juce::String, juce::StringArray> userTags;   // nazwa presetu -> tagi dodane przez użytkownika
    };
}
