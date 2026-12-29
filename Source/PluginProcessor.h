#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Ducker.h"

class KickstopProcessor final : public juce::AudioProcessor
{
public:
    KickstopProcessor();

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
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState params;

    // Written by the audio thread, read by the editor.
    static constexpr int numBins = 512;
    std::array<std::atomic<float>, numBins> peaks {};
    std::atomic<float> playhead { -1.0f }; // phase, or -1 when stopped

private:
    std::atomic<float>& mix;
    std::atomic<float>& length;
    std::atomic<float>& curve;
    std::atomic<float>& shift;
    ducker::Smoother smoother;
    double sampleRate = 44100.0;
    int bin = -1;
    float binPeak = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KickstopProcessor)
};
