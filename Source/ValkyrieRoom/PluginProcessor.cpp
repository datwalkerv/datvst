#include "PluginProcessor.h"
#include "PluginEditor.h"

static juce::AudioProcessorValueTreeState::ParameterLayout makeLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (auto& k : room::knobs)
    {
        juce::NormalisableRange<float> range (k.low, k.high);
        range.setSkewForCentre (k.centre);
        layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { k.id, 1 }, k.name, range, k.start,
            juce::AudioParameterFloatAttributes().withLabel (juce::String (k.unit).trim()).withStringFromValueFunction (
                [decimals = k.decimals] (float v, int) { return decimals > 0 ? juce::String (v, decimals) : juce::String (juce::roundToInt (v)); })));
    }
    juce::StringArray modeNames;
    for (auto& m : room::modes) modeNames.add (m.name);
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "mode", 1 }, "Mode", modeNames, 0));
    return layout;
}

ValkyrieRoomProcessor::ValkyrieRoomProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo())
                                       .withOutput ("Output", juce::AudioChannelSet::stereo())),
      params (*this, nullptr, "ValkyrieRoom", makeLayout()),
      mode (*params.getRawParameterValue ("mode"))
{
    for (size_t i = 0; i < knobs.size(); ++i) knobs[i] = params.getRawParameterValue (room::knobs[i].id);
}

void ValkyrieRoomProcessor::prepareToPlay (double rate, int)
{
    engine.prepare (rate);
}

double ValkyrieRoomProcessor::getTailLengthSeconds() const
{
    return (knobs[room::predelay]->load() + knobs[room::earlySize]->load()) * 0.001
         + knobs[room::decay]->load() * juce::jmax (1.0f, knobs[room::bassMult]->load());
}

bool ValkyrieRoomProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == layouts.getMainInputChannelSet()
        && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

void ValkyrieRoomProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    if (buffer.getNumChannels() == 0) return;

    room::Values values;
    for (size_t i = 0; i < values.size(); ++i) values[i] = knobs[i]->load();
    const auto chosen = juce::roundToInt (mode.load());
    auto* left = buffer.getWritePointer (0);
    auto* right = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;

    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        auto mono = left[i]; // stands in for the right channel on mono tracks
        engine.process (left[i], right != nullptr ? right[i] : mono, values, chosen);
    }
}

void ValkyrieRoomProcessor::getStateInformation (juce::MemoryBlock& data)
{
    if (auto xml = params.copyState().createXml())
        copyXmlToBinary (*xml, data);
}

void ValkyrieRoomProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size); xml != nullptr && xml->hasTagName (params.state.getType()))
        params.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* ValkyrieRoomProcessor::createEditor() { return new ValkyrieRoomEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ValkyrieRoomProcessor(); }
