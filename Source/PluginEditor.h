#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_opengl/juce_opengl.h>
#include "PluginProcessor.h"
#include "GUI/RevLookAndFeel.h"
#include "GUI/Controls.h"
#include "GUI/Displays.h"
#include "GUI/Overlays.h"

class MateoReverbProAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit MateoReverbProAudioProcessorEditor (MateoReverbProAudioProcessor&);
    ~MateoReverbProAudioProcessorEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;

    static constexpr int baseW = 1280, baseH = 860;
    void setScale (float s);

    // testy / zrzuty
    void renderFrames (int n) { for (int i = 0; i < n; ++i) timerCallback(); }
    void openBrowserForScreenshot (const juce::String& query) { browser.open(); browserSearchForTest (query); }
    void openAIForScreenshot() { aiPanel.open(); aiPanel.start(); }
    mrp::UIContext& getContext() { return ctx; }

private:
    struct Root : public juce::Component
    {
        explicit Root (MateoReverbProAudioProcessorEditor& e) : ed (e) {}
        void paint (juce::Graphics& g) override { ed.paintRoot (g); }
        MateoReverbProAudioProcessorEditor& ed;
    };
    struct FreezeButton : public mrp::ParamButton
    {
        FreezeButton (mrp::UIContext& c) : ParamButton (c, mrp::pFreeze, "FREEZE", mrp::Pal::ice), ctx (c) {}
        void paintButton (juce::Graphics&, bool over, bool down) override;
        mrp::UIContext& ctx;
    };

    void paintRoot (juce::Graphics&);
    void timerCallback() override;
    void updateHelp();
    void showSizeMenu();
    void browserSearchForTest (const juce::String& q);

    MateoReverbProAudioProcessor& proc;
    mrp::RevLookAndFeel lnf;
    mrp::UIContext ctx;
    Root root { *this };
    juce::OpenGLContext gl;
    std::unique_ptr<juce::TooltipWindow> tooltips;

    // nagłówek
    juce::TextButton presetName, presetPrev { "<" }, presetNext { ">" }, browse { "PRESETY" }, undoB { "UNDO" }, redoB { "REDO" },
                     abA { "A" }, abB { "B" }, abCopy { "COPY" }, aiB { "AI" }, learnB { "MIDI LEARN" }, helpB { "?" }, sizeB { "SIZE" };

    // silnik i czas
    mrp::ChoiceButtons engineSel, typeSel;
    mrp::ScaleKnob predelay, time, size, attack;
    mrp::ParamButton pdSync, timeSync;
    mrp::ParamCombo pdNote, timeNote;

    // wyświetlacze
    mrp::SpeakerView speakers;
    mrp::EnvelopeView envelope;
    mrp::UnmaskView unmaskView;

    // odmaskowywanie
    mrp::ParamButton unmaskOn;
    mrp::ScaleKnob unmaskAmount, unmaskSens, unmaskSpeed, unmaskSpread;
    mrp::ParamCombo unmaskKey;

    // wczesne / ogon / barwa / ruch
    mrp::ScaleKnob erLevel, erSize, diffusion, tailLevel, density, lowMult, lowX, highMult, highX, tilt, lowCut, highCut, modDepth, modRate, width;

    // kreatywne i dynamika
    FreezeButton freeze;
    mrp::ParamButton chorusOn, gateOn;
    mrp::ScaleKnob chorusRate, chorusDepth, chorusMix, gateThresh, gateHold, gateRelease, tailSup, tailSupRel, drive, comp, compAtt, compRel;

    // wyjście
    mrp::BalancePanel balance;
    mrp::ScaleKnob mix, output;
    mrp::ParamButton bypass;

    mrp::PresetBrowser browser;
    mrp::AIPanel aiPanel;

    juce::String helpText;
    float logoShine = -1.0f, nextShine = 2.0f, aiGlow = 0.0f;
    double lastTime = 0.0;
    juce::Rectangle<int> preFull;
    juce::ComponentBoundsConstrainer constrainer;
};
