// Runs the real processor with a fake host, then optionally renders the editor: EndlessCryCheck [out.png]
#undef NDEBUG
#include "../Source/EndlessCry/PluginEditor.h"
#include <cassert>
#include <iostream>

struct FakeHost final : juce::AudioPlayHead
{
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p;
        p.setBpm (bpm);
        return p;
    }
    double bpm = 128.0;
};

static void set (EndlessCryProcessor& p, const char* id, float v)
{
    auto* param = p.params.getParameter (id);
    param->setValueNotifyingHost (param->convertTo0to1 (v));
}

static float get (EndlessCryProcessor& p, const char* id) { return p.params.getRawParameterValue (id)->load(); }

using Signal = std::vector<float>;

static Signal sine (double frequency, double rate, double seconds, float level)
{
    Signal s ((size_t) (rate * seconds));
    for (size_t i = 0; i < s.size(); ++i) s[i] = level * (float) std::sin (juce::MathConstants<double>::twoPi * frequency * (double) i / rate);
    return s;
}

static Signal noise (double rate, double seconds, float level)
{
    juce::Random random (7);
    Signal s ((size_t) (rate * seconds));
    for (auto& v : s) v = level * (random.nextFloat() * 2.0f - 1.0f);
    return s;
}

static Signal render (EndlessCryProcessor& p, const Signal& in, int block = 512, int channels = 2)
{
    Signal out;
    juce::MidiBuffer midi;
    while (out.size() < in.size())
    {
        const auto n = juce::jmin (block, (int) (in.size() - out.size()));
        juce::AudioBuffer<float> b (channels, n);
        for (int ch = 0; ch < channels; ++ch) b.copyFrom (ch, 0, in.data() + out.size(), n);
        p.processBlock (b, midi);
        for (int ch = 0; ch < channels; ++ch)
            for (int i = 0; i < n; ++i) assert (std::isfinite (b.getSample (ch, i)));
        out.insert (out.end(), b.getReadPointer (0), b.getReadPointer (0) + n);
    }
    return out;
}

static float peak (const Signal& s)
{
    auto top = 0.0f;
    for (auto v : s) top = juce::jmax (top, std::abs (v));
    return top;
}

static double rms (const Signal& s, size_t from = 0)
{
    double sum = 0.0;
    for (size_t i = from; i < s.size(); ++i) sum += (double) s[i] * s[i];
    return std::sqrt (sum / (double) (s.size() - from));
}

static void checkAudio (double rate)
{
    EndlessCryProcessor p;
    FakeHost host;
    p.setPlayHead (&host);
    const auto hiss = noise (rate, 1.0, 0.5f);

    for (int style = 0; style < (int) cry::styles.size(); ++style)
    {
        set (p, "style", (float) style);
        set (p, "intensity", 0.0f);
        p.prepareToPlay (rate, 512);
        assert (render (p, hiss) == hiss);

        // Up to full and back: after the short fade the input is untouched again, with no leftover tail.
        set (p, "intensity", 100.0f);
        const auto loud = render (p, noise (rate, 2.0, 1.0f));
        assert (peak (loud) <= 1.0f && loud != hiss);
        set (p, "intensity", 0.0f);
        const auto after = render (p, hiss);
        const auto fade = (int) (0.006 * rate);
        assert (std::equal (after.begin() + fade, after.end(), hiss.begin() + fade));
        set (p, "intensity", 100.0f);
        assert (peak (render (p, Signal ((size_t) rate, 0.0f))) == 0.0f);

        // Block size must not change the audio.
        Signal byBlock[2];
        for (int i = 0; i < 2; ++i)
        {
            EndlessCryProcessor fresh;
            fresh.setPlayHead (&host);
            set (fresh, "style", (float) style);
            set (fresh, "intensity", 100.0f);
            fresh.prepareToPlay (rate, 512);
            byBlock[i] = render (fresh, hiss, i == 0 ? 441 : 37);
        }
        assert (byBlock[0] == byBlock[1]);

        // The bass goes away as the knob rises. Styles with a riser add sound of their own, so they are left out.
        if (cry::styles[(size_t) style].riser == 0.0f)
        {
            const auto bass = sine (60.0, rate, 2.0, 0.5f);
            auto last = rms (bass);
            for (auto amount : { 50.0f, 75.0f, 100.0f })
            {
                set (p, "intensity", amount);
                p.prepareToPlay (rate, 512);
                const auto level = rms (render (p, bass), (size_t) rate);
                assert (level < last);
                last = level;
            }
            assert (last < 0.1 * rms (bass));
        }
    }

    // Wild knob, style and tempo moves stay finite and in range.
    juce::Random random (3);
    p.prepareToPlay (rate, 64);
    for (int i = 0; i < 2000; ++i)
    {
        set (p, "intensity", 1.0f + 99.0f * random.nextFloat());
        set (p, "style", (float) random.nextInt ((int) cry::styles.size()));
        host.bpm = 10.0 + 400.0 * random.nextDouble();
        const auto out = render (p, noise (rate, 64.0 / rate, 1.0f), 64);
        assert (i < 10 || peak (out) <= 1.0f); // the first blocks still fade in from the loud input
    }

    // Mono tracks work too.
    assert (peak (render (p, hiss, 512, 1)) > 0.0f);
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;

    // The shifter moves tones up, not down: count the cycles.
    {
        cry::FrequencyShifter shifter;
        int crossings = 0;
        auto last = 0.0f;
        const auto tone = sine (1000.0, 48000.0, 2.0, 1.0f);
        for (size_t i = 0; i < tone.size(); ++i)
        {
            const auto angle = juce::MathConstants<double>::twoPi * std::fmod (100.0 * (double) i / 48000.0, 1.0);
            const auto v = shifter.next (tone[i], (float) std::cos (angle), (float) std::sin (angle));
            crossings += i >= 48000 && last < 0.0f && v >= 0.0f;
            last = v;
        }
        std::cout << "1000 Hz shifted by 100: " << crossings << " Hz\n";
        assert (std::abs (crossings - 1100) <= 1);
    }

    for (auto rate : { 44100.0, 48000.0, 96000.0 }) checkAudio (rate);

    // Levels, for tuning: broadband noise at -12 dB RMS or so, per style.
    {
        EndlessCryProcessor p;
        const auto in = noise (48000.0, 4.0, 0.4f);
        for (int style = 0; style < (int) cry::styles.size(); ++style)
        {
            set (p, "style", (float) style);
            std::cout << cry::styles[(size_t) style].name << ":";
            for (auto amount : { 25.0f, 50.0f, 75.0f, 100.0f })
            {
                set (p, "intensity", amount);
                p.prepareToPlay (48000.0, 512);
                const auto change = juce::Decibels::gainToDecibels (rms (render (p, in), 96000) / rms (in, 96000));
                std::cout << "  " << juce::String (change, 1) << " dB";
                assert (std::abs (change) < 6.0); // a build-up, not a volume jump
            }
            std::cout << "\n";
        }
    }

    EndlessCryProcessor p;
    set (p, "intensity", 42.0f);
    set (p, "style", 5.0f);
    juce::MemoryBlock state;
    p.getStateInformation (state);
    EndlessCryProcessor restored;
    assert (get (restored, "intensity") == 0.0f && get (restored, "style") == 2.0f);
    restored.setStateInformation (state.getData(), (int) state.getSize());
    assert (std::abs (get (restored, "intensity") - 42.0f) < 0.01f && get (restored, "style") == 5.0f);
    restored.setStateInformation ("junk", 4); // must not crash or change anything
    assert (get (restored, "style") == 5.0f);

    {
        std::unique_ptr<juce::AudioProcessorEditor> editor (p.createEditorAndMakeActive());
        for (auto* child : editor->getChildren())
            if (auto* b = dynamic_cast<juce::Button*> (child); b != nullptr && b->getTitle() == "Style Meltdown")
                b->onClick();
        assert (get (p, "style") == 6.0f);
        p.editorBeingDeleted (editor.get());
    }

    if (argc > 1)
    {
        set (p, "style", 4.0f);
        p.prepareToPlay (48000.0, 480);
        for (int i = 0; i < 800; ++i) // two build-ups over a kick-like pulse, for something to look at
        {
            const auto ramp = i < 330 ? (float) i / 330.0f : i < 420 ? 0.0f : (float) (i - 420) / 420.0f;
            set (p, "intensity", 100.0f * ramp * ramp);
            const auto beat = (float) (i % 47) / 47.0f;
            render (p, sine (200.0, 48000.0, 0.01, 0.8f * std::exp (-3.0f * beat)), 480);
        }
        std::unique_ptr<juce::AudioProcessorEditor> editor (p.createEditorAndMakeActive());
        const auto image = editor->createComponentSnapshot (editor->getLocalBounds(), true, 2.0f);
        const auto file = juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]);
        file.deleteFile();
        juce::FileOutputStream stream (file);
        assert (juce::PNGImageFormat().writeImageToStream (image, stream));
        p.editorBeingDeleted (editor.get());
    }
    std::cout << "EndlessCryCheck passed\n";
}
