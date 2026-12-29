#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Cry.h"

class EndlessCryProcessor final : public juce::AudioProcessor
{
public:
    EndlessCryProcessor();

    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    using AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 5.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState params;

    // The last few seconds, as a ring. Written by the audio thread, read by the editor.
    static constexpr int numBins = 512;
    static constexpr double historySeconds = 8.0;
    std::array<std::atomic<float>, numBins> peaks {}, intensities {};
    std::atomic<int> newestBin { 0 };

private:
    std::atomic<float>& intensity;
    std::atomic<float>& style;
    cry::Engine engine;
    int samplesPerBin = 1, binSamples = 0;
    float binPeak = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EndlessCryProcessor)
};
