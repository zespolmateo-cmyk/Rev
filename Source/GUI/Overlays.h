#pragma once

#include "Controls.h"
#include "AI/ReverbAI.h"

namespace mrp
{
    // ---- przeglądarka presetów ----------------------------------------------------------------------
    class PresetBrowser : public juce::Component, private juce::ListBoxModel
    {
    public:
        explicit PresetBrowser (UIContext& ctx);
        void paint (juce::Graphics&) override;
        void resized() override;
        void open();
        void refresh();
        const juce::Array<int>& getOrder() const { return results; }
        std::function<void()> onClose;

    private:
        int getNumRows() override { return results.size(); }
        void paintListBoxItem (int row, juce::Graphics&, int w, int h, bool selected) override;
        void listBoxItemClicked (int row, const juce::MouseEvent&) override;
        void listBoxItemDoubleClicked (int row, const juce::MouseEvent&) override;
        void rebuildTags();
        int selectedPreset() const;
        void askText (const juce::String& title, const juce::String& init, std::function<void (const juce::String&)> done);

        UIContext& ctx;
        juce::TextEditor search;
        juce::OwnedArray<juce::TextButton> tagButtons;
        juce::StringArray selectedTags;
        juce::ListBox list { "presets", this };
        juce::TextButton load { "Wczytaj" }, fav { "Ulubione" }, addTag { "+ Tag" }, delTag { "- Tag" }, save { "Zapisz jako..." },
                         import { "Import Stratus / Symphony..." }, close { "Zamknij" }, clearTags { juce::String::fromUTF8 ("Wyczyść filtry") };
        juce::Array<int> results;
        std::unique_ptr<juce::FileChooser> chooser;
        juce::String status;
    };

    // ---- AI -----------------------------------------------------------------------------------------
    class AIPanel : public juce::Component, public Animated
    {
    public:
        explicit AIPanel (UIContext& ctx);
        ~AIPanel() override;
        void paint (juce::Graphics&) override;
        void resized() override;
        void tick (float dt) override;
        void open();
        void start();
        std::function<void()> onClose;

    private:
        enum class Stage { Choose, Listening, Thinking, Done, NoSignal };
        void setStage (Stage s);
        UIContext& ctx;
        Stage stage = Stage::Choose;
        int target = 0, character = 0;
        juce::OwnedArray<juce::TextButton> targetButtons, charButtons;
        juce::TextButton listen, undo, close { "Zamknij" };
        juce::TextEditor explanation;
        float stageTime = 0.0f, appear = 0.0f;
        juce::String resultName;
    };
}
