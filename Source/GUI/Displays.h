#pragma once

#include "Controls.h"
#include "Common/Speakers.h"

namespace mrp
{
    // Widok 3D: sala, słuchacz, głośniki aktualnego formatu, animowana energia pogłosu
    class SpeakerView : public juce::Component, public Animated, public juce::SettableTooltipClient
    {
    public:
        explicit SpeakerView (UIContext& ctx);
        ~SpeakerView() override;
        void paint (juce::Graphics&) override;
        void tick (float dt) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseDrag (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;
    private:
        juce::Point<float> project (float x, float y, float z, float* depth = nullptr) const;
        int speakerAt (juce::Point<float> p) const;
        UIContext& ctx;
        SpeakerLayout layout;
        float level[kMaxChannels] {}, ripple[kMaxChannels] {};
        float yaw = 0.0f;
        int dragGroup = -1; float dragStart = 0.0f, dragY = 0.0f;
        juce::Point<float> screenPos[kMaxChannels];
    };

    // Obwiednia: predelay, narastanie, wczesne odbicia, ogon, freeze, gate
    class EnvelopeView : public juce::Component, public Animated
    {
    public:
        explicit EnvelopeView (UIContext& ctx);
        ~EnvelopeView() override;
        void paint (juce::Graphics&) override;
        void tick (float dt) override;
    private:
        UIContext& ctx;
        float pulse = 0.0f;
    };

    // Odmaskowywanie: tłumienie w 8 pasmach
    class UnmaskView : public juce::Component, public Animated
    {
    public:
        explicit UnmaskView (UIContext& ctx);
        ~UnmaskView() override;
        void paint (juce::Graphics&) override;
        void tick (float dt) override;
    private:
        UIContext& ctx;
        float shown[8] {}, peak[8] {}, key = 0.0f;
    };

    // Balans grup głośników + mierniki kanałów
    class BalancePanel : public juce::Component, public Animated, private juce::ChangeListener
    {
    public:
        explicit BalancePanel (UIContext& ctx);
        ~BalancePanel() override;
        void paint (juce::Graphics&) override;
        void resized() override;
        void tick (float dt) override;
    private:
        void changeListenerCallback (juce::ChangeBroadcaster*) override { repaint(); }
        UIContext& ctx;
        juce::OwnedArray<juce::Slider> faders;
        juce::OwnedArray<juce::SliderParameterAttachment> atts;
        SpeakerLayout layout;
        float meters[kMaxChannels] {};
        juce::Rectangle<int> meterArea;
    };
}
