#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace mrp;

MateoReverbProAudioProcessor::MateoReverbProAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",     juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output",    juce::AudioChannelSet::stereo(), true)
                          .withInput  ("Sidechain", juce::AudioChannelSet::stereo(), false)),
      apvts (*this, &undoManager, "MateoReverbPro", createLayout())
{
    for (int i = 0; i < kNumParams; ++i)
    {
        params.push_back (apvts.getParameter (paramDefs()[(size_t) i].id));
        raw.push_back (apvts.getRawParameterValue (paramDefs()[(size_t) i].id));
    }
    for (auto& c : ccMap) c.store (-1);
    addListener (this);
    setPresetName ("Default");
    startTimerHz (30);
}

MateoReverbProAudioProcessor::~MateoReverbProAudioProcessor()
{
    stopTimer();
    removeListener (this);
    aiPool.removeAllJobs (true, 20000);
}

bool MateoReverbProAudioProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    if (! supportedOutputSets().contains (out)) return false;
    const auto in = l.getMainInputChannelSet();
    if (in != juce::AudioChannelSet::mono() && in != juce::AudioChannelSet::stereo() && in != out) return false;
    if (l.inputBuses.size() > 1)
    {
        const auto sc = l.getChannelSet (true, 1);
        if (! sc.isDisabled() && sc != juce::AudioChannelSet::mono() && sc != juce::AudioChannelSet::stereo()) return false;
    }
    return true;
}

void MateoReverbProAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    prepared = false;
    engine.prepare (sampleRate, samplesPerBlock, getChannelLayoutOfBus (true, 0), getChannelLayoutOfBus (false, 0));
    analyzer.prepare (sampleRate);
    anL.assign ((size_t) std::max (512, samplesPerBlock), 0.0f);
    anR.assign ((size_t) std::max (512, samplesPerBlock), 0.0f);
    prepared = true;
}

SpeakerLayout MateoReverbProAudioProcessor::getOutputLayout() const
{
    return SpeakerLayout::fromChannelSet (getChannelLayoutOfBus (false, 0));
}

void MateoReverbProAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    if (! prepared.load (std::memory_order_relaxed)) { buffer.clear(); return; }

    // MIDI learn / kontrolery sprzętowe
    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
        if (! m.isController()) continue;
        const int cc = m.getControllerNumber(), t = learnTarget.load();
        int idx = -1; float val = 0.0f;
        if (midiLearnMode.load() && t >= 0) { idx = -2 - cc; val = (float) t; }
        else if (ccMap[cc].load() >= 0)     { idx = ccMap[cc].load(); val = (float) m.getControllerValue() / 127.0f; }
        if (idx != -1)
        {
            int s1, n1, s2, n2;
            ccFifo.prepareToWrite (1, s1, n1, s2, n2);
            if (n1 > 0) ccEvents[(size_t) s1] = { idx, val }; else if (n2 > 0) ccEvents[(size_t) s2] = { idx, val };
            ccFifo.finishedWrite (n1 + n2);
        }
    }

    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto bpm = pos->getBpm()) hostBpm.store (*bpm);

    for (int i = 0; i < kNumParams; ++i) blockValues[(size_t) i] = raw[(size_t) i]->load (std::memory_order_relaxed);

    auto inBus = getBusBuffer (buffer, true, 0);
    auto outBus = getBusBuffer (buffer, false, 0);
    const int numIn = inBus.getNumChannels(), numOut = outBus.getNumChannels();

    // AI: nasłuch wejścia (downmix stereo)
    if (analyzer.isRunning() && numIn > 0 && n <= (int) anL.size())
    {
        for (int i = 0; i < n; ++i)
        {
            float l = 0.0f, r = 0.0f;
            for (int c = 0; c < numIn; ++c)
            {
                const float x = inBus.getSample (c, i);
                if (numIn == 1) { l += x; r += x; }
                else if (c % 2 == 0) l += x; else r += x;
            }
            anL[(size_t) i] = l; anR[(size_t) i] = r;
        }
        analyzer.process (anL.data(), anR.data(), n);
    }

    const float* sc[2] = { nullptr, nullptr };
    int numSc = 0;
    if (getBusCount (true) > 1 && getBus (true, 1)->isEnabled())
    {
        auto scBuf = getBusBuffer (buffer, true, 1);
        numSc = std::min (2, scBuf.getNumChannels());
        for (int c = 0; c < numSc; ++c) sc[c] = scBuf.getReadPointer (c);
    }
    sidechainActive.store (numSc > 0, std::memory_order_relaxed);

    const float* in[kMaxChannels] {};
    float* out[kMaxChannels] {};
    for (int c = 0; c < std::min (numIn, kMaxChannels); ++c) in[c] = inBus.getReadPointer (c);
    for (int c = 0; c < std::min (numOut, kMaxChannels); ++c) out[c] = outBus.getWritePointer (c);
    engine.process (in, std::min (numIn, kMaxChannels), out, std::min (numOut, kMaxChannels), n, sc, numSc, blockValues, hostBpm.load());
}

// ---- parametry i presety ----------------------------------------------------------------------
void MateoReverbProAudioProcessor::setValue (int i, float real)
{
    auto* p = params[(size_t) i];
    const float nrm = p->convertTo0to1 (real);
    if (std::abs (p->getValue() - nrm) < 1.0e-7f) return;
    p->beginChangeGesture();
    p->setValueNotifyingHost (nrm);
    p->endChangeGesture();
}

Values MateoReverbProAudioProcessor::currentValues() const
{
    Values v {};
    for (int i = 0; i < kNumParams; ++i) v[(size_t) i] = raw[(size_t) i]->load();
    return v;
}

void MateoReverbProAudioProcessor::applyValues (const Values& v, const juce::String& undoName)
{
    undoManager.beginNewTransaction (undoName);
    for (int i = 0; i < kNumParams; ++i) setValue (i, v[(size_t) i]);
}

void MateoReverbProAudioProcessor::loadPreset (int index)
{
    if (! juce::isPositiveAndBelow (index, library.size())) return;
    applyValues (library.valuesFor (index, currentValues()), "Preset");
    setPresetName (library[index].name);
}

void MateoReverbProAudioProcessor::stepPreset (int delta, const juce::Array<int>& order)
{
    if (order.isEmpty()) return;
    const int cur = library.indexOf (getPresetName());
    int pos = order.indexOf (cur);
    pos = pos < 0 ? (delta > 0 ? 0 : order.size() - 1) : (pos + delta + order.size()) % order.size();
    loadPreset (order[pos]);
}

// ---- timer: MIDI learn --------------------------------------------------------------------------
void MateoReverbProAudioProcessor::timerCallback()
{
    int s1, n1, s2, n2;
    ccFifo.prepareToRead (ccFifo.getNumReady(), s1, n1, s2, n2);
    auto handle = [this] (const std::pair<int, float>& e)
    {
        if (e.first <= -2)
        {
            const int cc = -2 - e.first, t = (int) e.second;
            for (auto& c : ccMap) if (c.load() == t) c.store (-1);
            ccMap[cc].store (t);
            learnTarget.store (-1);
            writeLearn();
        }
        else if (juce::isPositiveAndBelow (e.first, kNumParams)) params[(size_t) e.first]->setValueNotifyingHost (e.second);
    };
    for (int i = 0; i < n1; ++i) handle (ccEvents[(size_t) (s1 + i)]);
    for (int i = 0; i < n2; ++i) handle (ccEvents[(size_t) (s2 + i)]);
    ccFifo.finishedRead (n1 + n2);
}

int MateoReverbProAudioProcessor::getCCFor (int p) const
{
    for (int cc = 0; cc < 128; ++cc) if (ccMap[cc].load() == p) return cc;
    return -1;
}

void MateoReverbProAudioProcessor::clearLearn (int p)
{
    for (auto& c : ccMap) if (c.load() == p) c.store (-1);
    writeLearn();
}

void MateoReverbProAudioProcessor::writeLearn()
{
    auto ml = apvts.state.getChildWithName ("MIDILEARN");
    if (! ml.isValid()) { ml = juce::ValueTree ("MIDILEARN"); apvts.state.appendChild (ml, nullptr); }
    ml.removeAllProperties (nullptr);
    for (int cc = 0; cc < 128; ++cc)
        if (const int p = ccMap[cc].load(); p >= 0) ml.setProperty ("cc" + juce::String (cc), paramDefs()[(size_t) p].id, nullptr);
}

void MateoReverbProAudioProcessor::readLearn()
{
    for (auto& c : ccMap) c.store (-1);
    auto ml = apvts.state.getChildWithName ("MIDILEARN");
    for (int i = 0; i < ml.getNumProperties(); ++i)
    {
        const int cc = ml.getPropertyName (i).toString().substring (2).getIntValue();
        const int p = paramIndex (ml.getProperty (ml.getPropertyName (i)).toString());
        if (juce::isPositiveAndBelow (cc, 128) && p >= 0) ccMap[cc].store (p);
    }
}

// ---- AI -----------------------------------------------------------------------------------------
void MateoReverbProAudioProcessor::launchAI (AnalysisResult r, int target, int character)
{
    if (aiThinking.exchange (true)) return;
    aiReady = false;
    aiProgress = 0.05f;
    const auto cur = currentValues();
    const double bpm = hostBpm.load();
    const int numOut = getChannelLayoutOfBus (false, 0).size();
    aiPool.addJob ([this, r = std::move (r), target, character, cur, bpm, numOut]
    {
        auto s = ReverbAI::suggest (r, target, character, cur, bpm, numOut, &aiProgress);
        { const juce::ScopedLock sl (aiLock); aiResult = std::move (s); }
        aiReady = true;
        aiThinking = false;
    });
}

bool MateoReverbProAudioProcessor::takeAISuggestion (ReverbAI::Suggestion& out)
{
    if (! aiReady.exchange (false)) return false;
    const juce::ScopedLock sl (aiLock);
    out = aiResult;
    return true;
}

void MateoReverbProAudioProcessor::applyAI (const ReverbAI::Suggestion& s)
{
    aiBackup = currentValues();
    aiBackupName = getPresetName();
    aiBackupValid = true;
    applyValues (s.values, "AI");
    setPresetName (s.name);
}

void MateoReverbProAudioProcessor::undoAI()
{
    if (! aiBackupValid) return;
    applyValues (aiBackup, "Undo AI");
    setPresetName (aiBackupName);
    aiBackupValid = false;
}

// ---- A/B ------------------------------------------------------------------------------------------
void MateoReverbProAudioProcessor::selectAB (int slot)
{
    slot = juce::jlimit (0, 1, slot);
    if (slot == abSlot) return;
    abValues[abSlot] = currentValues(); abNames[abSlot] = getPresetName(); abValid[abSlot] = true;
    abSlot = slot;
    if (abValid[slot]) { applyValues (abValues[slot], "A/B"); setPresetName (abNames[slot]); }
}

void MateoReverbProAudioProcessor::copyAB()
{
    abValues[1 - abSlot] = currentValues(); abNames[1 - abSlot] = getPresetName(); abValid[1 - abSlot] = true;
}

// ---- UI -------------------------------------------------------------------------------------------
juce::ValueTree MateoReverbProAudioProcessor::ui()
{
    auto u = apvts.state.getChildWithName ("UI");
    if (! u.isValid()) { u = juce::ValueTree ("UI"); apvts.state.appendChild (u, nullptr); }
    return u;
}

int  MateoReverbProAudioProcessor::getUiSize() const { return (int) apvts.state.getChildWithName ("UI").getProperty ("size", 1); }
void MateoReverbProAudioProcessor::setUiSize (int s) { ui().setProperty ("size", s, nullptr); }
bool MateoReverbProAudioProcessor::getGpu() const    { return (bool) apvts.state.getChildWithName ("UI").getProperty ("gpu", defaultGpu()); }
void MateoReverbProAudioProcessor::setGpu (bool on)  { ui().setProperty ("gpu", on, nullptr); }

bool MateoReverbProAudioProcessor::defaultGpu()
{
   #if JUCE_WINDOWS
    return true;
   #else
    return false;
   #endif
}

// ---- stan -------------------------------------------------------------------------------------------
void MateoReverbProAudioProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    writeLearn();
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, dest);
}

void MateoReverbProAudioProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            readLearn();
            undoManager.clearUndoHistory();
        }
}

juce::AudioProcessorEditor* MateoReverbProAudioProcessor::createEditor() { return new MateoReverbProAudioProcessorEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MateoReverbProAudioProcessor(); }
