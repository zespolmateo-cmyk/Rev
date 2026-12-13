#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Common/Params.h"
#include "Common/Speakers.h"
#include "DSP/ReverbEngine.h"
#include "AI/AIAnalyzer.h"
#include "AI/ReverbAI.h"
#include "Presets/PresetLibrary.h"

class MateoReverbProAudioProcessor : public juce::AudioProcessor,
                                     private juce::AudioProcessorListener,
                                     private juce::Timer
{
public:
    MateoReverbProAudioProcessor();
    ~MateoReverbProAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override  { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 30.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    juce::AudioProcessorParameter* getBypassParameter() const override { return params[mrp::pBypass]; }

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // ---- dla GUI ----
    juce::UndoManager undoManager { 30000, 60 };
    juce::AudioProcessorValueTreeState apvts;
    mrp::PresetLibrary library;
    mrp::ReverbEngine engine;
    mrp::AIAnalyzer analyzer;

    juce::RangedAudioParameter* param (int i) const { return params[(size_t) i]; }
    float getValue (int i) const { return raw[(size_t) i]->load(); }
    void  setValue (int i, float real);
    mrp::Values currentValues() const;
    void  applyValues (const mrp::Values& v, const juce::String& undoName);

    void loadPreset (int index);
    void stepPreset (int delta, const juce::Array<int>& order);
    juce::String getPresetName() const { return apvts.state.getProperty ("presetName", "Default").toString(); }
    void setPresetName (const juce::String& n) { apvts.state.setProperty ("presetName", n, nullptr); }

    mrp::SpeakerLayout getOutputLayout() const;
    double getHostBpm() const { return hostBpm.load(); }
    bool isSidechainActive() const { return sidechainActive.load(); }

    // AI
    void launchAI (mrp::AnalysisResult r, int target, int character);
    bool isAIThinking() const { return aiThinking.load(); }
    float getAIProgress() const { return aiProgress.load(); }
    bool takeAISuggestion (mrp::ReverbAI::Suggestion& out);
    void applyAI (const mrp::ReverbAI::Suggestion& s);
    void undoAI();
    bool canUndoAI() const { return aiBackupValid; }

    // A/B
    void selectAB (int slot);
    void copyAB();
    int getABSlot() const { return abSlot; }

    // MIDI learn
    std::atomic<bool> midiLearnMode { false };
    void setLearnTarget (int p) { learnTarget.store (p); }
    int  getLearnTarget() const { return learnTarget.load(); }
    int  getCCFor (int p) const;
    void clearLearn (int p);

    // UI
    int getUiSize() const;
    void setUiSize (int s);
    bool getGpu() const;
    void setGpu (bool on);
    static bool defaultGpu();

private:
    void timerCallback() override;
    void audioProcessorParameterChanged (juce::AudioProcessor*, int, float) override {}
    void audioProcessorChanged (juce::AudioProcessor*, const juce::AudioProcessorListener::ChangeDetails&) override {}
    void audioProcessorParameterChangeGestureBegin (juce::AudioProcessor*, int) override { undoManager.beginNewTransaction(); }
    void writeLearn();
    void readLearn();
    juce::ValueTree ui();

    std::vector<juce::RangedAudioParameter*> params;
    std::vector<std::atomic<float>*> raw;
    mrp::Values blockValues {};
    std::atomic<double> hostBpm { 120.0 };
    std::atomic<bool> prepared { false }, sidechainActive { false };
    std::vector<float> anL, anR;

    std::atomic<int> ccMap[128];
    std::atomic<int> learnTarget { -1 };
    juce::AbstractFifo ccFifo { 256 };
    std::array<std::pair<int, float>, 256> ccEvents {};

    juce::ThreadPool aiPool { juce::ThreadPoolOptions{}.withNumberOfThreads (1).withThreadName ("Mateo Reverb AI") };
    juce::CriticalSection aiLock;
    mrp::ReverbAI::Suggestion aiResult;
    std::atomic<bool> aiThinking { false }, aiReady { false };
    std::atomic<float> aiProgress { 0.0f };
    mrp::Values aiBackup {};
    juce::String aiBackupName;
    bool aiBackupValid = false;

    mrp::Values abValues[2] {};
    juce::String abNames[2];
    bool abValid[2] { false, false };
    int abSlot = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MateoReverbProAudioProcessor)
};
