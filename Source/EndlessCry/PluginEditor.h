#pragma once
#include "PluginProcessor.h"
#include "../Look.h"

// A style's name under a wave that grows wilder from the first style to the last.
struct StyleTile final : juce::Button
{
    explicit StyleTile (int i) : Button (cry::styles[(size_t) i].name), index (i)
    {
        setMouseClickGrabsKeyboardFocus (false);
    }
    void paintButton (juce::Graphics&, bool over, bool down) override;
    const int index;
};

// Scrolling output waveform with the intensity line on top.
struct History final : juce::Component, private juce::Timer
{
    explicit History (EndlessCryProcessor&);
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
    ui::KnobLook look;
    History history;
    juce::Slider intensity { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox };
    juce::OwnedArray<StyleTile> tiles;
    juce::Path logo;
    juce::AudioProcessorValueTreeState::SliderAttachment intensityAttachment;
    juce::ParameterAttachment styleAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EndlessCryEditor)
};
