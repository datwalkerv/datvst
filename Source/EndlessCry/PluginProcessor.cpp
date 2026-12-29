#include "PluginProcessor.h"
#include "PluginEditor.h"

static juce::AudioProcessorValueTreeState::ParameterLayout makeLayout()
{
    juce::StringArray styleNames;
    for (auto& s : cry::styles) styleNames.add (s.name);

    return {
        std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "intensity", 1 }, "Intensity",
            juce::NormalisableRange<float> (0.0f, 100.0f), 0.0f,
            juce::AudioParameterFloatAttributes().withLabel ("%").withStringFromValueFunction (
                [] (float v, int) { return juce::String (juce::roundToInt (v)); })),
        std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "style", 1 }, "Style", styleNames, 0)
    };
}

EndlessCryProcessor::EndlessCryProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo())
                                       .withOutput ("Output", juce::AudioChannelSet::stereo())),
      params (*this, nullptr, "EndlessCry", makeLayout()),
      intensity (*params.getRawParameterValue ("intensity")),
      style (*params.getRawParameterValue ("style"))
{
}

void EndlessCryProcessor::prepareToPlay (double rate, int)
{
    engine.prepare (rate);
}

bool EndlessCryProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == layouts.getMainInputChannelSet()
        && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

void EndlessCryProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    if (buffer.getNumChannels() == 0) return;

    auto bpm = 120.0;
    if (auto* host = getPlayHead())
        if (auto position = host->getPosition())
            if (auto hostBpm = position->getBpm(); hostBpm && *hostBpm > 0.0)
                bpm = *hostBpm;

    const auto amount = intensity.load() / 100.0f;
    const auto& chosen = cry::styles[(size_t) juce::roundToInt (style.load())];
    auto* left = buffer.getWritePointer (0);
    auto* right = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;

    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        auto mono = left[i]; // stands in for the right channel on mono tracks
        engine.process (left[i], right != nullptr ? right[i] : mono, amount, chosen, (float) bpm);
    }
}

void EndlessCryProcessor::getStateInformation (juce::MemoryBlock& data)
{
    if (auto xml = params.copyState().createXml())
        copyXmlToBinary (*xml, data);
}

void EndlessCryProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size); xml != nullptr && xml->hasTagName (params.state.getType()))
        params.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* EndlessCryProcessor::createEditor() { return new EndlessCryEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new EndlessCryProcessor(); }
