#pragma once
#include "PluginProcessor.h"

class LowballerEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit LowballerEditor (LowballerProcessor&);
    ~LowballerEditor() override = default;
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    void timerCallback() override;
    void drawReel (juce::Graphics&, juce::Point<float> c, float r, float angle);

    LowballerProcessor& proc;
    juce::Image logo, star;

    struct Knob : juce::Slider
    {
        Knob() { setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
                 setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 16); }
    };
    Knob lag, fade, mix, length, offset;
    juce::Label lagL, fadeL, mixL, lengthL, offsetL;
    juce::ToggleButton bypass { "BYPASS" };
    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::unique_ptr<SA> aLag, aFade, aMix, aLength, aOffset;
    std::unique_ptr<BA> aBypass;

    juce::Rectangle<int> barCells[LowballerProcessor::maxBars];
    juce::Rectangle<float> windowArea;
    float reelAngle = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LowballerEditor)
};
