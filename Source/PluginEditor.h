#pragma once
#include "PluginProcessor.h"
#include "Look.h"

// Draws the graph tiles (when given a curve), the lengths (toggleable, text only) and the arrows.
struct FlatButton final : juce::Button
{
    explicit FlatButton (const juce::String& text, const ducker::Curve* c = nullptr) : Button (text), curve (c)
    {
        setMouseClickGrabsKeyboardFocus (false);
    }
    void paintButton (juce::Graphics&, bool over, bool down) override;
    const ducker::Curve* curve;
};

struct Display final : juce::Component, private juce::Timer
{
    explicit Display (KickstopProcessor&);
    void paint (juce::Graphics&) override;
    void timerCallback() override { repaint(); }
    KickstopProcessor& processor;
};

class KickstopEditor final : public juce::AudioProcessorEditor
{
public:
    explicit KickstopEditor (KickstopProcessor&);
    ~KickstopEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void moveGraph (int direction);

    ui::KnobLook look;
    Display display;
    juce::Slider mix { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox };
    juce::OwnedArray<FlatButton> lengths, tiles;
    juce::Path logo;
    FlatButton previous { "<" }, next { ">" };
    int currentCurve = 0, currentShift = 0;
    juce::AudioProcessorValueTreeState::SliderAttachment mixAttachment;
    juce::ParameterAttachment lengthAttachment, curveAttachment, shiftAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KickstopEditor)
};
