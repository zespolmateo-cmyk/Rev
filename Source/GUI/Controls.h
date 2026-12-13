#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Theme.h"

class MateoReverbProAudioProcessor;

namespace mrp
{
    struct Animated
    {
        virtual ~Animated() = default;
        virtual void tick (float dt) = 0;
    };

    struct UIContext
    {
        explicit UIContext (MateoReverbProAudioProcessor& p) : proc (p) {}
        MateoReverbProAudioProcessor& proc;
        float time = 0.0f;
        int selectedGroup = gFront;
        std::vector<Animated*> animated;
        void addAnimated (Animated* a)    { animated.push_back (a); }
        void removeAnimated (Animated* a) { animated.erase (std::remove (animated.begin(), animated.end(), a), animated.end()); }
        juce::ChangeBroadcaster groupChanged;
    };

    // Srebrne pokrętło z kolorową skalą
    class ScaleKnob : public juce::Slider, public Animated
    {
    public:
        ScaleKnob (UIContext& ctx, int param, const juce::String& label, bool big = false);
        ~ScaleKnob() override;
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        juce::String getTooltip() override;
        void setHelp (const juce::String& h) { help = h; }
        void tick (float) override;
        int getParam() const { return param; }
        void setValueOverride (std::function<juce::String()> f) { valueOverride = std::move (f); }

    private:
        void showMenu();
        UIContext& ctx;
        int param;
        juce::String label, help;
        bool big;
        std::unique_ptr<juce::SliderParameterAttachment> att;
        std::function<juce::String()> valueOverride;
        bool lastLearn = false;
    };

    // Przycisk z diodą przypięty do parametru bool
    class ParamButton : public juce::TextButton
    {
    public:
        ParamButton (UIContext& ctx, int param, const juce::String& text, juce::Colour led = Pal::ledGreen);
        juce::String getTooltip() override { return help; }
        void setHelp (const juce::String& h) { help = h; }
    private:
        std::unique_ptr<juce::ButtonParameterAttachment> att;
        juce::String help;
    };

    // Rząd/siatka przycisków dla parametru wyboru (silnik, typ)
    class ChoiceButtons : public juce::Component, private juce::AudioProcessorParameter::Listener, private juce::AsyncUpdater
    {
    public:
        ChoiceButtons (UIContext& ctx, int param, int columns, const juce::StringArray& helpTexts = {});
        ~ChoiceButtons() override;
        void resized() override;
    private:
        void parameterValueChanged (int, float) override { triggerAsyncUpdate(); }
        void parameterGestureChanged (int, bool) override {}
        void handleAsyncUpdate() override;
        UIContext& ctx;
        int param, columns;
        juce::OwnedArray<juce::TextButton> buttons;
    };

    // Lista rozwijana przypięta do parametru wyboru
    class ParamCombo : public juce::ComboBox
    {
    public:
        ParamCombo (UIContext& ctx, int param);
    private:
        std::unique_ptr<juce::ComboBoxParameterAttachment> att;
    };
}
