#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

// Lowballer From Ulaniv - tempo-synced "chopped & screwed" beat-lag effect.
// Reproduces the Gross Beat setup: inside a bar, from a chosen point on the
// output is the input delayed by N beats (default 1 beat).
//   Mode "First"  : live for the 1st beat, lagged from beat 2 to end of bar
//   Mode "Second" : live until 3/4 of the bar, lagged only on the last beat
class LowballerProcessor : public juce::AudioProcessor
{
public:
    static constexpr int maxBars = 8;
    enum BarMode { Off = 0, First = 1, Second = 2 };

    LowballerProcessor();
    ~LowballerProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Lowballer From Ulaniv"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;

    // 0..1 position inside current bar (for UI), -1 when stopped
    std::atomic<float> uiBarPos { -1.0f };
    std::atomic<int>   uiBarIndex { 0 };
    std::atomic<bool>  uiActive { false };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    juce::AudioBuffer<float> ring;
    int writePos = 0;
    double sr = 44100.0;
    float gate = 0.0f; // smoothed 0 = live, 1 = lagged

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LowballerProcessor)
};
