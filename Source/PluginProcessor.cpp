#include "PluginProcessor.h"
#include "PluginEditor.h"

static juce::AudioProcessorValueTreeState::ParameterLayout makeLayout()
{
    juce::StringArray curveNames;
    for (auto& c : ducker::curves) curveNames.add (c.name);

    return {
        std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "mix", 1 }, "Mix",
            juce::NormalisableRange<float> (0.0f, 100.0f), 100.0f,
            juce::AudioParameterFloatAttributes().withLabel ("%").withStringFromValueFunction (
                [] (float v, int) { return juce::String (juce::roundToInt (v)); })),
        std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "length", 1 }, "Length",
            juce::StringArray { "1/8", "1/4", "1/2", "1/1" }, 1),
        std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "curve", 1 }, "Curve", curveNames, 2),
        std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "shift", 1 }, "Shift", 0, ducker::shiftSteps - 1, 0)
    };
}

KickstopProcessor::KickstopProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo())
                                       .withOutput ("Output", juce::AudioChannelSet::stereo())),
      params (*this, nullptr, "Undertow", makeLayout()), // the old name: saved projects are matched on it
      mix (*params.getRawParameterValue ("mix")),
      length (*params.getRawParameterValue ("length")),
      curve (*params.getRawParameterValue ("curve")),
      shift (*params.getRawParameterValue ("shift"))
{
}

void KickstopProcessor::prepareToPlay (double rate, int)
{
    sampleRate = rate;
    smoother.prepare (rate);
    bin = -1;
    binPeak = 0.0f;
}

bool KickstopProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == layouts.getMainInputChannelSet()
        && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

void KickstopProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    double quarters = 0.0, quartersPerSample = 0.0;
    bool running = false;

    if (auto* host = getPlayHead())
        if (auto position = host->getPosition(); position && position->getIsPlaying())
            if (auto ppq = position->getPpqPosition())
                if (auto bpm = position->getBpm(); bpm && *bpm > 0.0)
                {
                    quarters = *ppq;
                    quartersPerSample = *bpm / (60.0 * sampleRate);
                    running = true;
                }

    const auto& shape = ducker::curves[(size_t) juce::roundToInt (curve.load())];
    const auto cycle = ducker::lengthsInQuarters[(size_t) juce::roundToInt (length.load())];
    const auto depth = (double) mix.load() / 100.0;
    const auto offset = (double) shift.load() / ducker::shiftSteps;
    const auto numChannels = buffer.getNumChannels();
    auto* const* channels = buffer.getArrayOfWritePointers();
    double phase = 0.0;

    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        auto target = 1.0;
        if (running)
        {
            phase = ducker::phaseAt (quarters + i * quartersPerSample, cycle);
            target = ducker::targetGain (shape, phase, depth, offset);
        }

        const auto gain = (float) smoother.next (target);
        auto peak = 0.0f;
        for (int ch = 0; ch < numChannels; ++ch)
        {
            channels[ch][i] *= gain;
            peak = juce::jmax (peak, std::abs (channels[ch][i]));
        }

        if (running)
        {
            const auto newBin = juce::jmin (numBins - 1, (int) (phase * numBins));
            if (newBin != bin)
            {
                if (bin >= 0) peaks[(size_t) bin].store (binPeak, std::memory_order_relaxed);
                bin = newBin;
                binPeak = 0.0f;
            }
            binPeak = juce::jmax (binPeak, peak);
        }
    }

    playhead.store (running ? (float) phase : -1.0f, std::memory_order_relaxed);
}

void KickstopProcessor::getStateInformation (juce::MemoryBlock& data)
{
    if (auto xml = params.copyState().createXml())
        copyXmlToBinary (*xml, data);
}

void KickstopProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size); xml != nullptr && xml->hasTagName (params.state.getType()))
        params.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* KickstopProcessor::createEditor() { return new KickstopEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new KickstopProcessor(); }
