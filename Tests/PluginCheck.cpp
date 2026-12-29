// Runs the real processor with a fake host, then optionally renders the editor: PluginCheck [out.png [shift]]
#undef NDEBUG
#include "../Source/PluginEditor.h"
#include <cassert>
#include <iostream>

struct FakeHost final : juce::AudioPlayHead
{
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p;
        p.setIsPlaying (playing);
        p.setBpm (120.0);
        p.setPpqPosition (ppq);
        return p;
    }
    bool playing = true;
    double ppq = 0.0;
};

static void set (KickstopProcessor& p, const char* id, float v)
{
    auto* param = p.params.getParameter (id);
    param->setValueNotifyingHost (param->convertTo0to1 (v));
}

// Renders constant input at 48 kHz / 120 BPM: one quarter note is 24000 samples.
static std::vector<float> render (KickstopProcessor& p, FakeHost& host, int samples, int block)
{
    std::vector<float> out;
    juce::MidiBuffer midi;
    p.prepareToPlay (48000.0, block);
    const auto start = host.ppq;
    while ((int) out.size() < samples)
    {
        const auto n = juce::jmin (block, samples - (int) out.size());
        juce::AudioBuffer<float> b (2, n);
        for (int ch = 0; ch < 2; ++ch) juce::FloatVectorOperations::fill (b.getWritePointer (ch), 0.8f, n);
        host.ppq = start + (double) out.size() / 24000.0;
        p.processBlock (b, midi);
        for (int i = 0; i < n; ++i)
        {
            assert (b.getSample (0, i) == b.getSample (1, i));
            out.push_back (b.getSample (0, i));
        }
    }
    host.ppq = start;
    return out;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    KickstopProcessor p;
    FakeHost host;
    p.setPlayHead (&host);

    assert (p.params.state.getType() == juce::Identifier ("Undertow")); // saved projects depend on it

    set (p, "mix", 0.0f);
    for (auto v : render (p, host, 48000, 512)) assert (v == 0.8f);

    set (p, "mix", 100.0f);
    host.playing = false;
    for (auto v : render (p, host, 48000, 512)) assert (v == 0.8f);
    host.playing = true;

    // Curve "Short Kick" is open at the start of the cycle and silent from 0.3 on.
    set (p, "curve", 10.0f);
    for (int len = 0; len < 4; ++len)
    {
        set (p, "length", (float) len);
        const auto cycle = (int) (24000 * ducker::lengthsInQuarters[(size_t) len]);
        const auto out = render (p, host, cycle * 2, 441);
        for (int c = 0; c < 2; ++c)
        {
            assert (out[(size_t) (c * cycle + cycle * 0.5)] < 1.0e-3f);
            assert (out[(size_t) (c * cycle + cycle * 0.1)] > 0.799f);
        }
        // Block size must not change the audio.
        const auto other = render (p, host, cycle * 2, 37);
        for (size_t i = 0; i < out.size(); ++i) assert (std::abs (out[i] - other[i]) < 1.0e-5f);
    }

    // Half a cycle of shift swaps the open and silent parts.
    set (p, "length", 1.0f);
    set (p, "shift", 128.0f);
    const auto shifted = render (p, host, 24000, 512);
    assert (shifted[2400] < 1.0e-3f && shifted[14400] > 0.799f);

    set (p, "mix", 42.0f);
    set (p, "length", 3.0f);
    juce::MemoryBlock state;
    p.getStateInformation (state);
    KickstopProcessor restored;
    restored.setStateInformation (state.getData(), (int) state.getSize());
    assert (std::abs (restored.params.getRawParameterValue ("mix")->load() - 42.0f) < 0.01f);
    assert (restored.params.getRawParameterValue ("length")->load() == 3.0f);
    assert (restored.params.getRawParameterValue ("curve")->load() == 10.0f);
    assert (restored.params.getRawParameterValue ("shift")->load() == 128.0f);

    // Projects saved before the shift existed load with the graph unmoved.
    auto old = p.params.copyState();
    old.removeChild (old.getChildWithProperty ("id", "shift"), nullptr);
    juce::MemoryBlock oldState;
    juce::AudioProcessor::copyXmlToBinary (*old.createXml(), oldState);
    KickstopProcessor upgraded;
    upgraded.setStateInformation (oldState.getData(), (int) oldState.getSize());
    assert (upgraded.params.getRawParameterValue ("shift")->load() == 0.0f);
    assert (upgraded.params.getRawParameterValue ("length")->load() == 3.0f);
    restored.setStateInformation ("junk", 4); // must not crash or change anything
    assert (restored.params.getRawParameterValue ("length")->load() == 3.0f);

    // The arrows move the graph, wrap round, and leave the curve alone.
    {
        set (p, "shift", 0.0f);
        std::unique_ptr<juce::AudioProcessorEditor> editor (p.createEditorAndMakeActive());
        const auto click = [&] (const char* title)
        {
            for (auto* child : editor->getChildren())
                if (auto* b = dynamic_cast<juce::Button*> (child); b != nullptr && b->getTitle() == title)
                    return b->onClick();
            assert (false);
        };
        const auto value = [&] (const char* id) { return juce::roundToInt (p.params.getRawParameterValue (id)->load()); };
        click ("Move graph left");
        assert (value ("shift") == 240);
        click ("Move graph right");
        click ("Move graph right");
        assert (value ("shift") == 16 && value ("curve") == 10);
        juce::ModifierKeys::currentModifiers = juce::ModifierKeys::shiftModifier;
        click ("Move graph right");
        juce::ModifierKeys::currentModifiers = {};
        assert (value ("shift") == 17);
        click ("Curve Reverse Long Chain");
        assert (value ("shift") == 17 && value ("curve") == 13);
        p.editorBeingDeleted (editor.get());
    }

    if (argc > 1)
    {
        set (p, "mix", 85.0f);
        set (p, "length", 1.0f);
        set (p, "curve", 4.0f);
        set (p, "shift", argc > 2 ? (float) std::atoi (argv[2]) : 0.0f);
        juce::MidiBuffer midi;
        for (int i = 0; i < 100; ++i) // a decaying saw, for something to look at
        {
            juce::AudioBuffer<float> b (2, 480);
            for (int s = 0; s < 480; ++s)
                for (int ch = 0; ch < 2; ++ch)
                    b.setSample (ch, s, 0.75f * (float) std::sin ((i * 480 + s) * 0.0021) * (0.6f + 0.4f * (float) std::sin ((i * 480 + s) * 0.031)));
            host.ppq = i * 480 / 24000.0;
            if (i < 85) p.processBlock (b, midi);
        }
        std::unique_ptr<juce::AudioProcessorEditor> editor (p.createEditorAndMakeActive());
        const auto image = editor->createComponentSnapshot (editor->getLocalBounds(), true, 2.0f);
        const auto file = juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]);
        file.deleteFile();
        juce::FileOutputStream stream (file);
        assert (juce::PNGImageFormat().writeImageToStream (image, stream));
        p.editorBeingDeleted (editor.get());
    }
    std::cout << "PluginCheck passed\n";
}
