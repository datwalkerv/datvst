#pragma once
#include "PluginProcessor.h"
#include "../Look.h"

// Tall faders and small knobs.
struct RoomLook final : juce::LookAndFeel_V4
{
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float pos, float low, float high,
                           juce::Slider::SliderStyle, juce::Slider&) override;
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    int getSliderThumbRadius (juce::Slider&) override { return 2; }
    juce::Label* createSliderTextBox (juce::Slider&) override;
};

struct TabButton final : juce::Button
{
    explicit TabButton (const juce::String& text) : Button (text) { setMouseClickGrabsKeyboardFocus (false); }
    void paintButton (juce::Graphics&, bool over, bool down) override;
};

class ValkyrieRoomEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit ValkyrieRoomEditor (ValkyrieRoomProcessor&);
    ~ValkyrieRoomEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override { findPreset(); }
    void showPage (bool late);
    void changeMode (int direction);
    void changePreset (int direction);
    void findPreset();

    juce::AudioProcessorValueTreeState& params;
    RoomLook look;
    std::array<juce::Slider, room::numKnobs> knobs;
    juce::OwnedArray<juce::AudioProcessorValueTreeState::SliderAttachment> attachments;
    TabButton early { "Early" }, late { "Late" };
    ui::ArrowButton previousMode { "<" }, nextMode { ">" }, previousPreset { "<" }, nextPreset { ">" };
    juce::Label modeName, presetName;
    juce::Path logo;
    int currentMode = 0, lastPreset = 0;
    juce::ParameterAttachment modeAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ValkyrieRoomEditor)
};
