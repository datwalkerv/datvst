// Runs the real processor. ValkyrieRoomCheck 48000 checks the sound at that rate (slow, so CTest runs one per rate);
// otherwise it checks levels, state and the editor, and optionally renders it: ValkyrieRoomCheck [out.png [early|late [preset]]]
#undef NDEBUG
#include "../Source/ValkyrieRoom/PluginEditor.h"
#include <cassert>
#include <iostream>

static void set (ValkyrieRoomProcessor& p, const char* id, float v)
{
    auto* param = p.params.getParameter (id);
    param->setValueNotifyingHost (param->convertTo0to1 (v));
}

static float get (ValkyrieRoomProcessor& p, const char* id) { return p.params.getRawParameterValue (id)->load(); }

using Signal = std::vector<float>;
struct Stereo { Signal left, right; };

static Signal noise (double rate, double seconds, float level)
{
    juce::Random random (7);
    Signal s ((size_t) (rate * seconds));
    for (auto& v : s) v = level * (random.nextFloat() * 2.0f - 1.0f);
    return s;
}

static Signal sine (double frequency, double rate, double seconds)
{
    Signal s ((size_t) (rate * seconds));
    for (size_t i = 0; i < s.size(); ++i) s[i] = 0.5f * (float) std::sin (juce::MathConstants<double>::twoPi * frequency * (double) i / rate);
    return s;
}

static Signal then (Signal s, double rate, double silence)
{
    s.resize (s.size() + (size_t) (rate * silence), 0.0f);
    return s;
}

static Stereo render (ValkyrieRoomProcessor& p, const Signal& left, const Signal& right, int block = 512)
{
    Stereo out;
    juce::MidiBuffer midi;
    while (out.left.size() < left.size())
    {
        const auto at = out.left.size();
        const auto n = juce::jmin (block, (int) (left.size() - at));
        juce::AudioBuffer<float> b (2, n);
        b.copyFrom (0, 0, left.data() + at, n);
        b.copyFrom (1, 0, right.data() + at, n);
        p.processBlock (b, midi);
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < n; ++i) assert (std::isfinite (b.getSample (ch, i)));
        out.left.insert (out.left.end(), b.getReadPointer (0), b.getReadPointer (0) + n);
        out.right.insert (out.right.end(), b.getReadPointer (1), b.getReadPointer (1) + n);
    }
    return out;
}

static double rms (const Signal& s, size_t from, size_t to)
{
    double sum = 0.0;
    for (size_t i = from; i < to; ++i) sum += (double) s[i] * s[i];
    return std::sqrt (sum / (double) (to - from));
}

static float peak (const Signal& s, size_t from = 0)
{
    auto top = 0.0f;
    for (size_t i = from; i < s.size(); ++i) top = juce::jmax (top, std::abs (s[i]));
    return top;
}

// Only the late reverb, still, with the same decay at every frequency.
static void plainLate (ValkyrieRoomProcessor& p)
{
    for (auto& k : room::knobs) set (p, k.id, k.start);
    set (p, "mix", 100.0f);
    set (p, "depth", 100.0f);
    set (p, "predelay", 0.0f);
    set (p, "highCut", 20000.0f);
    set (p, "earlySend", 0.0f);
    set (p, "lateMod", 0.0f);
    set (p, "highMult", 1.0f);
}

// Seconds to fall 60 dB, from the energy left after the input stops (-5 to -35 dB).
static double decayTime (ValkyrieRoomProcessor& p, const Signal& burst, double rate, double listen)
{
    p.prepareToPlay (rate, 512);
    const auto in = then (burst, rate, listen);
    const auto out = render (p, in, in).left;
    std::vector<double> left (out.size() + 1, 0.0);
    for (auto i = out.size(); i-- > burst.size();) left[i] = left[i + 1] + (double) out[i] * out[i];
    const auto total = left[burst.size()];
    const auto when = [&] (double db)
    {
        auto i = burst.size();
        while (left[i] > total * std::pow (10.0, db / 10.0)) ++i;
        return (double) i / rate;
    };
    return 2.0 * (when (-35.0) - when (-5.0));
}

static void checkAudio (double rate)
{
    ValkyrieRoomProcessor p;
    const auto hiss = noise (rate, 1.0, 0.5f);
    const Signal silence (hiss.size(), 0.0f);

    for (int mode = 0; mode < (int) room::modes.size(); ++mode)
    {
        plainLate (p);
        set (p, "mode", (float) mode);

        for (auto decay : { 0.8f, 3.0f })
        {
            set (p, "decay", decay);
            const auto measured = decayTime (p, noise (rate, 0.3, 0.5f), rate, decay * 1.5);
            std::cout << "  " << room::modes[(size_t) mode].name << " " << decay << " s: " << juce::String (measured, 2) << " s\n";
            assert (std::abs (measured / decay - 1.0) < 0.15);
        }

        // At 0% mix nothing changes, and block size never matters.
        set (p, "mix", 0.0f);
        set (p, "lateMod", 1.0f);
        p.prepareToPlay (rate, 512);
        assert (render (p, hiss, hiss).left == hiss);
        set (p, "mix", 60.0f);
        set (p, "depth", 50.0f);
        p.prepareToPlay (rate, 512);
        const auto big = render (p, hiss, hiss, 441);
        p.prepareToPlay (rate, 512);
        assert (render (p, hiss, hiss, 37).left == big.left && big.left != hiss && big.left != big.right);

        // Worst case for the feedback loop: it must still only ever get quieter.
        for (auto cross : { 0.0f, 0.5f, 1.0f })
        {
            plainLate (p);
            set (p, "decay", 70.0f);
            set (p, "bassMult", 4.0f);
            set (p, "bassXover", 2000.0f);
            set (p, "highXover", 500.0f);
            set (p, "lateMod", 1.0f);
            set (p, "lateRate", 5.0f);
            set (p, "lateCross", cross);
            p.prepareToPlay (rate, 512);
            const auto tail = render (p, then (hiss, rate, 12.0), then (hiss, rate, 12.0)).left;
            const auto second = (size_t) rate;
            assert (peak (tail) < 4.0f && rms (tail, second * 10, second * 13) < rms (tail, second, second * 4));
        }
    }

    // Bass and high decay times move on their own.
    plainLate (p);
    set (p, "mode", 0.0f);
    set (p, "bassXover", 500.0f);
    set (p, "highXover", 2000.0f);
    const auto low = sine (60.0, rate, 0.5), high = sine (9000.0, rate, 0.5);
    const auto lowNormal = decayTime (p, low, rate, 4.0), highNormal = decayTime (p, high, rate, 4.0);
    set (p, "bassMult", 2.0f);
    assert (decayTime (p, low, rate, 7.0) > 1.6 * lowNormal);
    assert (std::abs (decayTime (p, high, rate, 4.0) / highNormal - 1.0) < 0.1);
    set (p, "bassMult", 0.5f);
    assert (decayTime (p, low, rate, 4.0) < 0.65 * lowNormal);
    set (p, "bassMult", 1.0f);
    set (p, "highMult", 0.4f);
    assert (decayTime (p, high, rate, 4.0) < 0.6 * highNormal);

    // Early alone ends after its size. With no cross, a left-only input stays on the left.
    plainLate (p);
    set (p, "earlySize", 200.0f);
    set (p, "earlyCross", 0.0f);
    set (p, "lateCross", 0.0f);
    set (p, "earlySend", 0.5f);
    set (p, "depth", 50.0f);
    p.prepareToPlay (rate, 512);
    assert (peak (render (p, hiss, silence).right) == 0.0f);
    set (p, "lateCross", 1.0f);
    p.prepareToPlay (rate, 512);
    assert (peak (render (p, hiss, silence).right) > 0.01f);
    set (p, "depth", 0.0f);
    p.prepareToPlay (rate, 512);
    const auto gated = render (p, then (hiss, rate, 0.5), then (hiss, rate, 0.5)).left;
    assert (rms (gated, hiss.size(), hiss.size() + (size_t) (0.1 * rate)) > 0.01);
    assert (peak (gated, hiss.size() + (size_t) (0.23 * rate)) < 1.0e-4f);

    // Wild moves on every control stay finite and in range.
    juce::Random random (3);
    p.prepareToPlay (rate, 64);
    const auto loud = noise (rate, 64.0 / rate, 1.0f);
    for (int i = 0; i < 4000; ++i)
    {
        for (auto* param : p.getParameters())
            if (i % 8 == 0) param->setValueNotifyingHost (random.nextFloat());
        assert (peak (render (p, loud, loud, 64).left) < 12.0f);
    }

    // Mono tracks work too.
    set (p, "mix", 50.0f);
    juce::AudioBuffer<float> mono (1, (int) hiss.size());
    mono.copyFrom (0, 0, hiss.data(), (int) hiss.size());
    juce::MidiBuffer midi;
    p.processBlock (mono, midi);
    assert (std::isfinite (mono.getMagnitude (0, mono.getNumSamples())) && std::abs (mono.getSample (0, 20000) - hiss[20000]) > 1.0e-6f);
}

static juce::Component* find (juce::Component& parent, const juce::String& title)
{
    for (auto* child : parent.getChildren())
        if (child->getTitle() == title) return child;
    assert (false);
    return nullptr;
}

static void click (juce::Component& parent, const char* title) { dynamic_cast<juce::Button*> (find (parent, title))->onClick(); }

static bool shows (juce::Component& parent, const juce::String& text)
{
    for (auto* child : parent.getChildren())
        if (auto* label = dynamic_cast<juce::Label*> (child); label != nullptr && label->getText() == text) return true;
    return false;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (const auto rate = argc > 1 ? std::atof (argv[1]) : 0.0; rate > 0.0)
    {
        std::cout << rate << " Hz, decay asked and measured:\n";
        checkAudio (rate);
        std::cout << "ValkyrieRoomCheck passed\n";
        return 0;
    }

    // For tuning: how loud the fully wet signal is against the input, for steady noise.
    const auto level = [] (ValkyrieRoomProcessor& p)
    {
        const auto in = noise (48000.0, 6.0, 0.4f);
        set (p, "mix", 100.0f);
        p.prepareToPlay (48000.0, 512);
        const auto change = juce::Decibels::gainToDecibels (rms (render (p, in, in).left, 192000, 288000) / rms (in, 192000, 288000));
        std::cout << "  " << juce::String (change, 1) << " dB\n";
        assert (change < 6.0);
    };
    {
        ValkyrieRoomProcessor p;
        for (int mode = 0; mode < (int) room::modes.size(); ++mode)
        {
            set (p, "mode", (float) mode);
            std::cout << room::modes[(size_t) mode].name << ":";
            level (p);
        }
    }

    {
        ValkyrieRoomProcessor p;
        const auto in = noise (48000.0, 10.0, 0.4f);
        p.prepareToPlay (48000.0, 512);
        const auto start = juce::Time::getMillisecondCounterHiRes();
        render (p, in, in);
        std::cout << "CPU at 48 kHz: " << juce::String ((juce::Time::getMillisecondCounterHiRes() - start) / 100.0, 1) << "% of one core\n";
    }

    ValkyrieRoomProcessor p;
    set (p, "decay", 12.0f);
    set (p, "mode", 5.0f);
    juce::MemoryBlock state;
    p.getStateInformation (state);
    ValkyrieRoomProcessor restored;
    assert (std::abs (get (restored, "decay") - 2.0f) < 0.01f && get (restored, "mode") == 0.0f);
    restored.setStateInformation (state.getData(), (int) state.getSize());
    assert (std::abs (get (restored, "decay") - 12.0f) < 0.01f && get (restored, "mode") == 5.0f);
    restored.setStateInformation ("junk", 4); // must not crash or change anything
    assert (get (restored, "mode") == 5.0f);

    {
        ValkyrieRoomProcessor q;
        std::unique_ptr<juce::AudioProcessorEditor> editor (q.createEditorAndMakeActive());
        const auto count = room::presets.size();
        assert (shows (*editor, room::presets[0].name)); // a new instance starts on the first preset
        click (*editor, "Previous preset"); // wraps round
        assert (shows (*editor, room::presets[count - 1].name));
        for (auto& preset : room::presets)
        {
            click (*editor, "Next preset");
            assert (shows (*editor, preset.name) && juce::roundToInt (get (q, "mode")) == preset.mode);
            for (size_t i = 0; i < room::numKnobs; ++i)
            {
                const auto& k = room::knobs[i];
                assert (preset.values[i] >= k.low && preset.values[i] <= k.high);
                assert (std::abs (get (q, k.id) - preset.values[i]) <= 0.001f * (k.high - k.low));
            }
            std::cout << preset.name << ":";
            const auto mix = get (q, "mix");
            level (q);
            set (q, "mix", mix);
        }
        click (*editor, "Next preset");
        click (*editor, "Next mode");
        assert (shows (*editor, "Custom") && shows (*editor, room::modes[1].name));
        click (*editor, "Previous mode");
        click (*editor, "Previous mode"); // wraps round
        assert (shows (*editor, room::modes.back().name));
        click (*editor, "Early controls");
        assert (find (*editor, "Early Send")->isVisible() && ! find (*editor, "Bass Mult")->isVisible());
        click (*editor, "Late controls");
        assert (! find (*editor, "Early Send")->isVisible() && find (*editor, "Bass Mult")->isVisible());
        q.editorBeingDeleted (editor.get());
    }

    if (argc > 1)
    {
        ValkyrieRoomProcessor q;
        std::unique_ptr<juce::AudioProcessorEditor> editor (q.createEditorAndMakeActive());
        for (int i = argc > 3 ? std::atoi (argv[3]) : 4; i > 0; --i) click (*editor, "Next preset");
        if (argc > 2 && juce::String (argv[2]) == "early") click (*editor, "Early controls");
        const auto image = editor->createComponentSnapshot (editor->getLocalBounds(), true, 2.0f);
        const auto file = juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]);
        file.deleteFile();
        juce::FileOutputStream stream (file);
        assert (juce::PNGImageFormat().writeImageToStream (image, stream));
        q.editorBeingDeleted (editor.get());
    }
    std::cout << "ValkyrieRoomCheck passed\n";
}
