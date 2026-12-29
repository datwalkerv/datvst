#pragma once
#include <juce_dsp/juce_dsp.h>

// The build-up effect: everything here scales with one intensity value.
namespace cry
{
// Amounts at 100% intensity.
struct Style
{
    const char* level;
    const char* name;
    bool sweeps;       // a steep high-pass climbs to the top; otherwise only the bass goes
    float bassStart;   // intensity at which everything under bassSplit starts to fade out
    float bassSplit;   // Hz
    float driveDb;
    float rising;      // level of the climbing resonances
    float beats, delay, feedback;
    float reverb, room;
    float hiss, outputDb;
    bool followsKnob;  // the resonances climb with the knob instead of with time
};

inline constexpr std::array<Style, 7> styles {{
    { "Soft",    "Tears in the Air",   false, 0.46f, 360.0f,  0.0f, 0.0f, 0.5f, 0.00f, 0.00f, 0.44f, 0.8f, 0.06f, -2.3f, false },
    { "Soft",    "Helium Sobbing",     false, 0.40f, 390.0f,  0.0f, 0.0f, 0.5f, 0.11f, 0.20f, 0.11f, 0.7f, 0.02f,  1.8f, false },
    { "Medium",  "No Tissues",         true,  0.05f, 275.0f,  9.5f, 0.0f, 0.5f, 0.14f, 0.60f, 0.24f, 0.5f, 0.00f,  0.2f, false },
    { "Medium",  "Face Melting Grief", true,  0.01f, 285.0f,  0.0f, 0.0f, 0.5f, 0.47f, 0.70f, 0.14f, 0.5f, 0.03f,  2.4f, false },
    { "Hard",    "Slap in the Feels",  true,  1.00f, 250.0f,  0.0f, 0.9f, 0.5f, 0.50f, 0.50f, 0.68f, 0.5f, 0.04f, -1.4f, false },
    { "Hard",    "Broken Heart",       true,  1.00f, 250.0f, 12.5f, 0.9f, 0.5f, 0.95f, 0.75f, 0.17f, 0.6f, 0.11f, -8.0f, false },
    { "Extreme", "Drama Dynamite",     true,  1.00f, 250.0f, 13.3f, 0.9f, 0.5f, 1.00f, 0.60f, 0.38f, 0.5f, 0.08f, -4.8f, true },
}};

// Cutoff of the sweeping high-pass in Hz, at equal steps of intensity from 0 to 1.
inline constexpr std::array<float, 9> sweepHz { 20.0f, 25.0f, 40.0f, 70.0f, 105.0f, 250.0f, 880.0f, 3500.0f, 11000.0f };

inline float sweepAt (float amount)
{
    const auto position = juce::jlimit (0.0f, 1.0f, amount) * (float) (sweepHz.size() - 1);
    const auto i = juce::jmin ((size_t) position, sweepHz.size() - 2);
    return sweepHz[i] * std::pow (sweepHz[i + 1] / sweepHz[i], position - (float) i);
}

// Resonances that climb forever: two feedback combs an octave apart, each fading in at the bottom and out at the top.
struct RisingComb
{
    void prepare (const juce::dsp::ProcessSpec& spec)
    {
        rate = (float) spec.sampleRate;
        for (auto& d : delays)
        {
            d.setMaximumDelayInSamples ((int) (rate / lowestHz) + 2);
            d.prepare (spec);
        }
    }

    void reset()
    {
        for (auto& d : delays) d.reset();
        height = 0.125f;
    }

    // Call once per sample, before next().
    void rise (float octaves)
    {
        height += octaves / (float) delays.size();
        height -= std::floor (height);
    }

    float next (int channel, float x)
    {
        auto sum = 0.0f;
        for (size_t i = 0; i < delays.size(); ++i)
        {
            const auto h = std::fmod (height + (float) i / (float) delays.size(), 1.0f);
            const auto level = std::sin (juce::MathConstants<float>::pi * h);
            const auto y = x + 0.85f * delays[i].popSample (channel, rate / (lowestHz * std::exp2 (h * (float) delays.size())));
            delays[i].pushSample (channel, y);
            sum += level * level * y;
        }
        return sum;
    }

    static constexpr float lowestHz = 200.0f;
    std::array<juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear>, 2> delays;
    float rate = 44100.0f, height = 0.0f;
};

// 24 dB per octave Butterworth high-pass.
struct SteepHighPass
{
    void prepare (const juce::dsp::ProcessSpec& spec)
    {
        for (auto& f : stages)
        {
            f.setType (juce::dsp::StateVariableTPTFilterType::highpass);
            f.prepare (spec);
        }
        stages[0].setResonance (0.5412f);
        stages[1].setResonance (1.3066f);
    }
    void setCutoff (float hz) { for (auto& f : stages) f.setCutoffFrequency (hz); }
    void reset() { for (auto& f : stages) f.reset(); }
    float next (int channel, float x) { return stages[1].processSample (channel, stages[0].processSample (channel, x)); }

    std::array<juce::dsp::StateVariableTPTFilter<float>, 2> stages;
};

inline float softClip (float x)
{
    constexpr auto knee = 0.7f;
    const auto size = std::abs (x);
    return size <= knee ? x : std::copysign (knee + (1.0f - knee) * std::tanh ((size - knee) / (1.0f - knee)), x);
}

class Engine
{
public:
    void prepare (double newRate)
    {
        rate = (float) newRate;
        const juce::dsp::ProcessSpec spec { newRate, 1, 2 };
        sweep.prepare (spec);
        bassCut.prepare (spec);
        hissFilter.setType (juce::dsp::StateVariableTPTFilterType::highpass);
        hissFilter.prepare (spec);
        hissFilter.setCutoffFrequency (9000.0f);
        echo.setMaximumDelayInSamples ((int) (maxDelaySeconds * rate) + 1);
        echo.prepare (spec);
        comb.prepare (spec);
        reverb.setParameters (reverbSettings (now.room));
        reverb.setSampleRate (newRate);
        smoothing = 1.0f - std::exp (-1.0f / (0.02f * rate));
        attack = 1.0f - std::exp (-1.0f / (0.005f * rate));
        release = 1.0f - std::exp (-1.0f / (0.25f * rate));
        active = 0.0f;
        reset();
    }

    // Processes one stereo sample. intensity is 0 to 1; at 0 the input passes through untouched.
    void process (float& left, float& right, float intensity, const Style& style, float bpm)
    {
        const auto on = intensity > 0.0f;
        if (! on && active == 0.0f) return;

        if (active == 0.0f) // starting from rest: nothing to glide from
        {
            now = style;
            sweepShare = style.sweeps ? 1.0f : 0.0f;
        }
        const auto fade = 1.0f / (0.005f * rate);
        active = juce::jlimit (0.0f, 1.0f, active + (on ? fade : -fade));
        if (active == 0.0f)
        {
            reset(); // so that no old tail comes back with the next build-up
            return;
        }

        // While fading out, the sound holds still and only its level drops.
        const auto previous = amount;
        if (on) amount += smoothing * (intensity - amount);
        for (auto value : { &Style::bassStart, &Style::bassSplit, &Style::driveDb, &Style::rising, &Style::delay,
                            &Style::feedback, &Style::reverb, &Style::room, &Style::hiss, &Style::outputDb })
            now.*value += smoothing * (style.*value - now.*value);
        sweepShare += smoothing * ((style.sweeps ? 1.0f : 0.0f) - sweepShare);

        if (tick == 0) updateControls();
        tick = (tick + 1) % controlInterval;

        const auto delayTarget = juce::jlimit (1.0f, maxDelaySeconds * rate, std::round (style.beats * 60.0f / bpm * rate));
        if (delayTime == 0.0f) delayTime = nextDelayTime = delayTarget;
        if (delayFade == 0.0f && ! juce::exactlyEqual (delayTarget, delayTime)) nextDelayTime = delayTarget;
        if (! juce::exactlyEqual (nextDelayTime, delayTime))
        {
            delayFade += 1.0f / (0.03f * rate);
            if (delayFade >= 1.0f)
            {
                delayTime = nextDelayTime;
                delayFade = 0.0f;
            }
        }

        const std::array<float, 2> dry { left, right };
        auto wet = dry;

        const auto rising = now.rising * amount;
        comb.rise (style.followsKnob ? 1.5f * (amount - previous) : 0.094f / rate);

        for (int ch = 0; ch < 2; ++ch)
        {
            auto& x = wet[(size_t) ch];
            // shortcut: no oversampling, so heavy drive aliases a little; add juce::dsp::Oversampling if it is audible
            x += amount * (std::tanh (drive * x) * driveMakeup - x);
        }

        std::array<float, 2> taps;
        for (int ch = 0; ch < 2; ++ch)
        {
            const auto next = echo.popSample (ch, nextDelayTime, false);
            const auto current = echo.popSample (ch, delayTime);
            taps[(size_t) ch] = current + delayFade * (next - current);
        }
        for (int ch = 0; ch < 2; ++ch)
        {
            auto& x = wet[(size_t) ch];
            echo.pushSample (ch, x + now.feedback * amount * taps[(size_t) (1 - ch)]); // repeats swap sides
            x += now.delay * amount * taps[(size_t) ch];
        }

        auto room = wet;
        reverb.processStereo (&room[0], &room[1], 1);

        const auto peak = juce::jmax (std::abs (left), std::abs (right));
        envelope += (peak > envelope ? attack : release) * (peak - envelope);
        const auto hiss = hissFilter.processSample (0, random.nextFloat() * 2.0f - 1.0f) * now.hiss * amount * envelope;

        const auto reverbMix = now.reverb * amount;
        for (int ch = 0; ch < 2; ++ch)
        {
            auto& x = wet[(size_t) ch];
            x += reverbMix * (room[(size_t) ch] - x) + hiss;
            x += rising * (0.6f * comb.next (ch, x) - 0.5f * x);
            const auto cut = bassCut.next (ch, x);
            x = cut + bass * (x - cut);
            x = softClip (sweep.next (ch, x) * output);
        }

        left = dry[0] + active * (wet[0] - dry[0]);
        right = dry[1] + active * (wet[1] - dry[1]);
    }

private:
    static constexpr int controlInterval = 16;
    static constexpr float maxDelaySeconds = 3.0f;

    void reset()
    {
        sweep.reset();
        bassCut.reset();
        hissFilter.reset();
        echo.reset();
        comb.reset();
        reverb.reset();
        amount = envelope = delayTime = nextDelayTime = delayFade = 0.0f;
        tick = 0;
    }

    void updateControls()
    {
        sweep.setCutoff (juce::jmin (20.0f * std::pow (sweepAt (amount) / 20.0f, sweepShare), 0.45f * rate));
        bassCut.setCutoff (now.bassSplit);
        const auto fall = juce::jmax (0.0f, amount - now.bassStart) / juce::jmax (0.01f, 1.0f - now.bassStart);
        bass = juce::Decibels::decibelsToGain (-45.0f * std::pow (fall, 1.7f));
        output = juce::Decibels::decibelsToGain (now.outputDb * amount);
        reverb.setParameters (reverbSettings (now.room));
        drive = juce::Decibels::decibelsToGain (now.driveDb * amount);
        driveMakeup = 1.0f / std::sqrt (drive);
    }

    static juce::Reverb::Parameters reverbSettings (float room) { return { room, 0.1f, 1.0f, 0.0f, 1.0f, 0.0f }; }

    juce::dsp::StateVariableTPTFilter<float> hissFilter;
    SteepHighPass sweep, bassCut;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::None> echo;
    RisingComb comb;
    juce::Reverb reverb;
    juce::Random random { 1 };
    Style now = styles[0];
    float rate = 44100.0f, smoothing = 1.0f, attack = 1.0f, release = 1.0f;
    float active = 0.0f, amount = 0.0f, envelope = 0.0f, drive = 1.0f, driveMakeup = 1.0f, bass = 1.0f, output = 1.0f, sweepShare = 0.0f;
    float delayTime = 0.0f, nextDelayTime = 0.0f, delayFade = 0.0f;
    int tick = 0;
};
}
