#pragma once
#include "PluginProcessor.h"
#include "../Look.h"

// Calm at 0% intensity, wailing into a rising red pool at 100%.
struct Face final : juce::Component, private juce::Timer
{
    explicit Face (EndlessCryProcessor&);
    void paint (juce::Graphics&) override;
    void timerCallback() override { repaint(); }
    EndlessCryProcessor& processor;
};

class EndlessCryEditor final : public juce::AudioProcessorEditor
{
public:
    explicit EndlessCryEditor (EndlessCryProcessor&);
    ~EndlessCryEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void changeStyle (int direction);

    ui::KnobLook look;
    Face face;
    juce::Slider intensity { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox };
    ui::ArrowButton previous { "<" }, next { ">" };
    juce::Label name;
    juce::Path logo;
    int currentStyle = 0;
    juce::AudioProcessorValueTreeState::SliderAttachment intensityAttachment;
    juce::ParameterAttachment styleAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EndlessCryEditor)
};
