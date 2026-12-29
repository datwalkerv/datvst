#pragma once
#include <juce_dsp/juce_dsp.h>

// The build-up effect: everything here scales with one intensity value.
namespace cry
{
// Values at 100% intensity. beats is the delay time; followsKnob ties the riser's pitch to intensity instead of time.
struct Style
{
    const char* name;
    float highPass, q, driveDb, barberPole, beats, delay, feedback, reverb, riser;
    bool followsKnob;
};

inline constexpr std::array<Style, 7> styles {{
    { "Sniffle",   350.0f, 0.7f,  0.0f, 0.00f, 0.50f,  0.15f, 0.30f, 0.35f, 0.00f, false },
    { "Tear Up",   600.0f, 0.9f,  3.0f, 0.15f, 0.50f,  0.20f, 0.35f, 0.40f, 0.00f, false },
    { "Weep",      900.0f, 1.2f,  6.0f, 0.20f, 0.75f,  0.25f, 0.45f, 0.45f, 0.00f, false },
    { "Sob",      1300.0f, 1.5f,  9.0f, 0.30f, 0.75f,  0.30f, 0.50f, 0.50f, 0.10f, false },
    { "Bawl",     1800.0f, 2.5f, 12.0f, 0.35f, 0.25f,  0.35f, 0.55f, 0.50f, 0.25f, false },
    { "Wail",     2500.0f, 3.5f, 16.0f, 0.45f, 0.25f,  0.40f, 0.60f, 0.55f, 0.35f, false },
    { "Meltdown", 3500.0f, 4.5f, 20.0f, 0.60f, 0.125f, 0.45f, 0.70f, 0.65f, 0.45f, true },
}};

// Shifts every frequency up by the same few hertz. Mixed with the original, that makes notches that rise forever.
struct FrequencyShifter
{
    // Two all-pass chains whose outputs stay 90 degrees apart (Olli Niemitalo's coefficients).
    struct Chain
    {
        std::array<float, 4> a;
        std::array<std::array<float, 4>, 4> z {}; // per stage: x[n-1], x[n-2], y[n-1], y[n-2]

        float next (float x)
        {
            for (size_t i = 0; i < 4; ++i)
            {
                auto& s = z[i];
                const auto y = a[i] * a[i] * (x + s[3]) - s[1];
                s = { x, s[0], y, s[2] };
                x = y;
            }
            return x;
        }
    };

    float next (float x, float cosine, float sine)
    {
        const auto real = std::exchange (delayed, first.next (x));
        return real * cosine + second.next (x) * sine;
    }

    void reset() { first.z = {}; second.z = {}; delayed = 0.0f; }

    Chain first { { 0.6923878f, 0.9360654322959f, 0.9882295226860f, 0.9987488452737f } };
    Chain second { { 0.4021921162426f, 0.8561710882420f, 0.9722909545651f, 0.9952884791278f } };
    float delayed = 0.0f;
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
        highPass.setType (juce::dsp::StateVariableTPTFilterType::highpass);
        noiseBand.setType (juce::dsp::StateVariableTPTFilterType::bandpass);
        noiseBand.setResonance (1.5f);
        highPass.prepare (spec);
        noiseBand.prepare (spec);
        echo.setMaximumDelayInSamples ((int) (maxDelaySeconds * rate) + 1);
        echo.prepare (spec);
        barber.setMaximumDelayInSamples ((int) (0.01f * rate) + 1);
        barber.prepare (spec);
        barber.setDelay (0.002f * rate);
        reverb.setParameters ({ 0.8f, 0.3f, 0.8f, 0.0f, 1.0f, 0.0f });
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

        if (active == 0.0f) now = style; // starting from silence: nothing to glide from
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
        for (auto value : { &Style::highPass, &Style::q, &Style::driveDb, &Style::barberPole,
                            &Style::delay, &Style::feedback, &Style::reverb, &Style::riser })
            now.*value += smoothing * (style.*value - now.*value);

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

        shiftPhase = wrap (shiftPhase + (0.2f + 1.3f * amount) / rate);
        const auto cosine = std::cos (juce::MathConstants<float>::twoPi * shiftPhase);
        const auto sine = std::sin (juce::MathConstants<float>::twoPi * shiftPhase);
        const auto barberMix = now.barberPole * amount;

        for (int ch = 0; ch < 2; ++ch)
        {
            auto& x = wet[(size_t) ch];
            x = highPass.processSample (ch, x);
            // shortcut: no oversampling, so heavy drive aliases a little; add juce::dsp::Oversampling if it is audible
            x += amount * (std::tanh (drive * x) * driveMakeup - x);

            const auto shifted = shifters[(size_t) ch].next (barber.popSample (ch), cosine, sine);
            barber.pushSample (ch, x + 0.5f * barberMix * shifted);
            x = (x + barberMix * shifted) / (1.0f + 0.5f * barberMix);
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
        const auto rise = nextRiser (style.followsKnob ? 3.0f * (amount - previous) : bpm / (240.0f * rate))
                        * now.riser * amount * envelope;

        const auto reverbMix = now.reverb * amount;
        for (size_t ch = 0; ch < 2; ++ch)
            wet[ch] = softClip (wet[ch] * (1.0f - 0.5f * reverbMix) + room[ch] * reverbMix + rise);

        left = dry[0] + active * (wet[0] - dry[0]);
        right = dry[1] + active * (wet[1] - dry[1]);
    }

private:
    static constexpr int controlInterval = 16;
    static constexpr float maxDelaySeconds = 3.0f;

    static float wrap (float phase) { return phase - std::floor (phase); }

    void reset()
    {
        highPass.reset();
        noiseBand.reset();
        echo.reset();
        barber.reset();
        reverb.reset();
        for (auto& s : shifters) s.reset();
        amount = envelope = delayTime = nextDelayTime = delayFade = 0.0f;
        tick = 0;
    }

    void updateControls()
    {
        highPass.setCutoffFrequency (20.0f * std::pow (now.highPass / 20.0f, amount));
        highPass.setResonance (0.707f + amount * (now.q - 0.707f));
        noiseBand.setCutoffFrequency (800.0f * std::pow (10.0f, amount));
        drive = juce::Decibels::decibelsToGain (now.driveDb * amount);
        driveMakeup = 1.0f / std::sqrt (drive);
    }

    // Shepard tone: octave-spaced voices that fade in at the bottom and out at the top, plus a band of noise.
    float nextRiser (float octaves)
    {
        risen = wrap (risen + octaves / (float) voices.size());
        auto sum = 0.0f;
        for (size_t i = 0; i < voices.size(); ++i)
        {
            const auto height = wrap (risen + (float) i / (float) voices.size());
            voices[i] = wrap (voices[i] + 110.0f * std::exp2 (height * (float) voices.size()) / rate);
            const auto level = std::sin (juce::MathConstants<float>::pi * height);
            sum += level * level * std::sin (juce::MathConstants<float>::twoPi * voices[i]);
        }
        return 0.4f * sum + noiseBand.processSample (0, random.nextFloat() * 2.0f - 1.0f);
    }

    juce::dsp::StateVariableTPTFilter<float> highPass, noiseBand;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::None> echo;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> barber;
    juce::Reverb reverb;
    juce::Random random { 1 };
    std::array<FrequencyShifter, 2> shifters;
    std::array<float, 6> voices {};
    Style now = styles[0];
    float rate = 44100.0f, smoothing = 1.0f, attack = 1.0f, release = 1.0f;
    float active = 0.0f, amount = 0.0f, envelope = 0.0f, drive = 1.0f, driveMakeup = 1.0f;
    float delayTime = 0.0f, nextDelayTime = 0.0f, delayFade = 0.0f, shiftPhase = 0.0f, risen = 0.0f;
    int tick = 0;
};
}
