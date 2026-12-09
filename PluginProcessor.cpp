#include "PluginProcessor.h"
#include "PluginEditor.h"

using APVTS = juce::AudioProcessorValueTreeState;

APVTS::ParameterLayout LowballerProcessor::createLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

    // default pattern = the one from the Gross Beat automation clips
    const int defaults[maxBars] = { 1, 0, 1, 2, 1, 0, 1, 2 };
    for (int i = 0; i < maxBars; ++i)
        p.push_back (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { "bar" + juce::String (i + 1), 1 },
            "Bar " + juce::String (i + 1),
            juce::StringArray { "Off", "First", "Second" }, defaults[i]));

    p.push_back (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "length", 1 }, "Pattern Length", 1, maxBars, 8));
    p.push_back (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "offset", 1 }, "Start Bar", 0, maxBars - 1, 0));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "lag", 1 }, "Lag (beats)",
                                                              juce::NormalisableRange<float> (0.25f, 4.0f, 0.25f), 1.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "fade", 1 }, "Fade (ms)",
                                                              juce::NormalisableRange<float> (0.0f, 50.0f, 0.1f), 2.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "mix", 1 }, "Mix",
                                                              juce::NormalisableRange<float> (0.0f, 1.0f), 1.0f));
    p.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "bypass", 1 }, "Bypass", false));
    return { p.begin(), p.end() };
}

LowballerProcessor::LowballerProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
}

bool LowballerProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainOutputChannelSet() == l.getMainInputChannelSet()
        && (l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
            || l.getMainOutputChannelSet() == juce::AudioChannelSet::mono());
}

void LowballerProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    // 4 beats of lag at 20 BPM = 12 s, +margin
    ring.setSize (2, (int) (sr * 13.0) + 8);
    ring.clear();
    writePos = 0;
    gate = 0.0f;
}

void LowballerProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const int chans = juce::jmin (buffer.getNumChannels(), 2);
    const int ringSize = ring.getNumSamples();

    // --- transport info
    double ppq = 0.0, bpm = 120.0;
    int beatsPerBar = 4;
    bool havePos = false, playing = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm())              bpm = *b;
            if (auto q = pos->getPpqPosition())      { ppq = *q; havePos = true; }
            if (auto ts = pos->getTimeSignature())   beatsPerBar = juce::jmax (1, ts->numerator);
            playing = pos->getIsPlaying();
        }
    bpm = juce::jmax (20.0, bpm);

    const bool bypass  = apvts.getRawParameterValue ("bypass")->load() > 0.5f;
    const int  length  = (int) apvts.getRawParameterValue ("length")->load();
    const int  offset  = (int) apvts.getRawParameterValue ("offset")->load();
    const float lagBt  = apvts.getRawParameterValue ("lag")->load();
    const float fadeMs = apvts.getRawParameterValue ("fade")->load();
    const float mix    = apvts.getRawParameterValue ("mix")->load();

    const double samplesPerBeat = 60.0 * sr / bpm;
    const int delaySamples = juce::jlimit (1, ringSize - 2, (int) std::round (samplesPerBeat * lagBt));
    const double ppqPerSample = bpm / (60.0 * sr);
    const float fadeStep = fadeMs <= 0.01f ? 1.0f : 1.0f / (float) (fadeMs * 0.001 * sr);

    const bool active = havePos && playing && ! bypass;

    // UI info
    if (havePos && playing)
    {
        const double barsPos = ppq / beatsPerBar;
        uiBarPos.store ((float) (barsPos - std::floor (barsPos)));
        uiBarIndex.store ((((int) std::floor (barsPos)) + offset) % juce::jmax (1, length));
    }
    else uiBarPos.store (-1.0f);

    std::atomic<float>* modeParam[maxBars];
    for (int b = 0; b < maxBars; ++b)
        modeParam[b] = apvts.getRawParameterValue ("bar" + juce::String (b + 1));

    float* data[2] = { buffer.getWritePointer (0), chans > 1 ? buffer.getWritePointer (1) : nullptr };
    float* rb[2]   = { ring.getWritePointer (0),   ring.getWritePointer (1) };
    bool anyActive = false;

    for (int i = 0; i < n; ++i)
    {
        float in[2] = { data[0][i], chans > 1 ? data[1][i] : data[0][i] };

        // target gate for this sample
        float target = 0.0f;
        if (active)
        {
            const double p = ppq + i * ppqPerSample;
            const double barsPos = p / beatsPerBar;
            const double barFloor = std::floor (barsPos);
            const double inBar = barsPos - barFloor;                 // 0..1
            const int barIdx = (((int) barFloor) + offset) % juce::jmax (1, length);
            const int mode = (int) modeParam[juce::jlimit (0, maxBars - 1, barIdx)]->load();
            if (mode == First  && inBar >= 1.0 / 4.0) target = 1.0f;   // lag from beat 2 on
            if (mode == Second && inBar >= 3.0 / 4.0) target = 1.0f;   // lag on last quarter only
        }

        gate += juce::jlimit (-fadeStep, fadeStep, target - gate);
        anyActive |= gate > 0.0f;

        // delayed read (before writing current)
        int rp = writePos - delaySamples;
        if (rp < 0) rp += ringSize;
        float dl[2] = { rb[0][rp], rb[1][rp] };

        // write input into ring
        rb[0][writePos] = in[0];
        rb[1][writePos] = in[1];
        if (++writePos >= ringSize) writePos = 0;

        for (int c = 0; c < chans; ++c)
        {
            const float wet = in[c] * (1.0f - gate) + dl[c] * gate;
            data[c][i] = in[c] * (1.0f - mix) + wet * mix;
        }
    }
    uiActive.store (anyActive);
}

void LowballerProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, dest);
}

void LowballerProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType())) apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* LowballerProcessor::createEditor() { return new LowballerEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new LowballerProcessor(); }
