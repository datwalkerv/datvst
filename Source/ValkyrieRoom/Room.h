#pragma once
#include <juce_dsp/juce_dsp.h>

// The reverb: a finite burst of early echoes and a feedback network for the late tail.
namespace room
{
enum Id { mix, predelay, decay, highCut, depth,
          earlySize, earlyCross, earlyRate, earlyMod, earlySend,
          lateSize, lateCross, lateRate, lateMod, bassMult, bassXover, highMult, highXover,
          numKnobs };

struct Knob
{
    const char* id;
    const char* name;
    const char* unit;
    float low, high, centre, start; // centre is the value halfway round the knob
    int decimals;
};

inline constexpr std::array<Knob, numKnobs> knobs {{
    { "mix",        "Mix",              " %",     0.0f,   100.0f,   50.0f,   30.0f, 0 },
    { "predelay",   "Predelay",         " ms",    0.0f,   500.0f,   80.0f,   10.0f, 1 },
    { "decay",      "Decay",            " s",     0.1f,    70.0f,    4.0f,    2.0f, 2 },
    { "highCut",    "High Cut",         " Hz",  200.0f, 20000.0f, 5000.0f, 8000.0f, 0 },
    { "depth",      "Depth",            " %",     0.0f,   100.0f,   50.0f,   50.0f, 0 },
    { "earlySize",  "Early Size",       " ms",    5.0f,   500.0f,   80.0f,   30.0f, 1 },
    { "earlyCross", "Early Cross",      "",       0.0f,     1.0f,    0.5f,    0.2f, 2 },
    { "earlyRate",  "Early Mod Rate",   " Hz",   0.01f,     5.0f,    0.7f,    0.5f, 2 },
    { "earlyMod",   "Early Mod Depth",  "",       0.0f,     1.0f,    0.5f,    0.0f, 2 },
    { "earlySend",  "Early Send",       "",       0.0f,     1.0f,    0.5f,    0.5f, 2 },
    { "lateSize",   "Late Size",        "",       0.0f,     1.0f,    0.5f,    0.5f, 2 },
    { "lateCross",  "Late Cross",       "",       0.0f,     1.0f,    0.5f,    0.5f, 2 },
    { "lateRate",   "Late Mod Rate",    " Hz",   0.01f,     5.0f,    0.7f,    0.5f, 2 },
    { "lateMod",    "Late Mod Depth",   "",       0.0f,     1.0f,    0.5f,    0.2f, 2 },
    { "bassMult",   "Bass Mult",        " x",    0.25f,     4.0f,    1.0f,    1.0f, 2 },
    { "bassXover",  "Bass Xover",       " Hz",   50.0f,  2000.0f,  400.0f,  300.0f, 0 },
    // Must not go above 1: the bass and high gains multiply, and together could pass unity in the feedback loop.
    { "highMult",   "High Mult",        " x",     0.1f,     1.0f,    0.5f,    0.5f, 2 },
    { "highXover",  "High Xover",       " Hz",  500.0f, 16000.0f, 4000.0f, 5000.0f, 0 },
}};

struct Mode
{
    const char* name;
    float longestMs;   // longest late delay at full size
    float spread;      // shortest delay as a share of the longest
    float brightestHz; // the wet signal never gets brighter than this
    float modMs;       // late modulation at full depth
};

inline constexpr std::array<Mode, 6> modes {{
    { "Longhouse",   110.0f, 0.35f, 14000.0f, 0.8f },
    { "Mead Hall",   160.0f, 0.50f, 12000.0f, 1.4f },
    { "Shield Wall",  70.0f, 0.40f, 20000.0f, 1.0f },
    { "Stone Crypt", 120.0f, 0.35f,  5000.0f, 0.6f },
    { "Fjord",       320.0f, 0.20f, 11000.0f, 1.8f },
    { "Ragnarok",    260.0f, 0.50f,  4000.0f, 4.0f },
}};

using Values = std::array<float, numKnobs>;

struct Preset
{
    const char* name;
    int mode;
    Values values;
};

// Values in the order of Id: the faders, then early, then late.
inline constexpr std::array<Preset, 9> presets {{
    { "Open Room",      0, { 30, 10, 2.0f, 8000, 50,    30, 0.2f, 0.5f, 0.0f, 0.5f,   0.50f, 0.5f, 0.50f, 0.20f, 1.0f,  300, 0.50f, 5000 } },
    { "Drum Room",      2, { 25,  0, 0.6f, 9000, 35,    18, 0.1f, 0.5f, 0.0f, 0.6f,   0.25f, 0.4f, 0.50f, 0.05f, 0.7f,  250, 0.60f, 6000 } },
    { "Vocal Plate",    2, { 25, 25, 1.8f, 12000, 85,   12, 0.5f, 0.8f, 0.1f, 1.0f,   0.45f, 0.9f, 0.90f, 0.30f, 0.6f,  400, 0.70f, 7000 } },
    { "Small Chamber",  0, { 30,  5, 1.1f, 7000, 60,    22, 0.3f, 0.5f, 0.0f, 0.8f,   0.30f, 0.7f, 0.50f, 0.15f, 0.9f,  300, 0.55f, 4500 } },
    { "Concert Hall",   1, { 35, 28, 2.8f, 7000, 65,    60, 0.3f, 0.4f, 0.0f, 0.7f,   0.65f, 0.6f, 0.40f, 0.25f, 1.3f,  350, 0.45f, 4000 } },
    { "Gated Snare",    2, { 40,  0, 0.3f, 10000, 0,   200, 0.4f, 0.5f, 0.0f, 0.0f,   0.30f, 0.5f, 0.50f, 0.00f, 1.0f,  300, 0.50f, 5000 } },
    { "Slow Bloom",     1, { 45,  0, 9.0f, 6500, 100,  400, 0.6f, 0.3f, 0.3f, 1.0f,   0.80f, 0.8f, 0.30f, 0.45f, 1.0f,  300, 0.45f, 4000 } },
    { "Dark Drone",     5, { 60, 40, 24.0f, 3000, 100, 120, 0.8f, 0.2f, 0.4f, 1.0f,   0.85f, 1.0f, 0.15f, 0.50f, 1.4f,  250, 0.30f, 2500 } },
    { "Endless Winter", 4, { 50, 60, 55.0f, 9000, 90,  250, 0.7f, 0.2f, 0.3f, 0.9f,   0.75f, 1.0f, 0.25f, 0.40f, 0.6f,  400, 0.60f, 6000 } },
}};

inline constexpr size_t lines = 8; // per side

// Lossless mix of one side's lines.
inline void hadamard (float* x)
{
    for (size_t half = 1; half < lines; half *= 2)
        for (size_t i = 0; i < lines; i += half * 2)
            for (size_t j = i; j < i + half; ++j)
            {
                const auto a = x[j], b = x[j + half];
                x[j] = a + b;
                x[j + half] = a - b;
            }
    for (size_t i = 0; i < lines; ++i) x[i] *= 0.35355339f;
}

using Delay = juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Lagrange3rd>;
using Lines = std::array<float, lines * 2>; // left side first

// Uneven offsets keep the echoes from lining up; the two sides differ, which makes the reverb wide.
inline constexpr Lines jitter { 0.13f, 0.71f, 0.38f, 0.92f, 0.27f, 0.58f, 0.81f, 0.46f,
                                0.44f, 0.19f, 0.87f, 0.33f, 0.76f, 0.08f, 0.62f, 0.95f };
inline constexpr std::array<float, lines> signs { 1, -1, 1, 1, -1, 1, -1, -1 };

// Delay times that glide in a straight line between control updates.
struct Times
{
    void aim (size_t i, float target, bool jump, int samples)
    {
        if (jump) now[i] = target;
        step[i] = (target - now[i]) / (float) samples;
    }
    float next (size_t i) { return now[i] += step[i]; }
    Lines now {}, step {};
};

class Engine
{
public:
    void prepare (double newRate)
    {
        rate = (float) newRate;
        const juce::dsp::ProcessSpec stereo { newRate, 1, 2 }, wide { newRate, 1, (juce::uint32) (lines * 2) };
        pre.setMaximumDelayInSamples ((int) (0.5f * rate) + 4);
        pre.prepare (stereo);
        for (size_t s = 0; s < steps.size(); ++s)
        {
            steps[s].setMaximumDelayInSamples ((int) ((0.5f * stepShare[s] + 0.002f) * rate) + 8);
            steps[s].prepare (wide);
        }
        auto longest = 0.0f;
        for (auto& m : modes) longest = juce::jmax (longest, m.longestMs + m.modMs);
        late.setMaximumDelayInSamples ((int) (longest * 0.001f * rate) + 8);
        late.prepare (wide);
        cut.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
        cut.prepare (stereo);

        bassState.fill (0.0f);
        highState.fill (0.0f);
        for (size_t i = 0; i < phases.size(); ++i) phases[i] = earlyPhases[i] = (float) i * 0.618f - std::floor ((float) i * 0.618f);
        quick = 1.0f - std::exp (-(float) controlInterval / (0.02f * rate));
        slow = 1.0f - std::exp (-(float) controlInterval / (0.1f * rate));
        gainStep = 1.0f - std::exp (-1.0f / (0.005f * rate));
        tick = 0;
        fade = 1.0f;
        fresh = true;
    }

    // Processes one stereo sample. At 0% mix the input passes through untouched.
    void process (float& left, float& right, const Values& target, int targetMode)
    {
        if (fresh) mode = targetMode;
        if (tick == 0) updateControls (target);
        tick = (tick + 1) % controlInterval;
        for (auto* g : { &dryGain, &wetGain, &earlyGain, &lateGain, &sendGain }) g->next (gainStep);

        // A new mode moves every late delay, so the wet signal dips while the old tail is cleared.
        const auto fadeStep = 1.0f / (0.02f * rate);
        if (mode != targetMode)
        {
            fade -= fadeStep;
            if (fade <= 0.0f)
            {
                fade = 0.0f;
                mode = targetMode;
                late.reset();
                bassState.fill (0.0f);
                highState.fill (0.0f);
                aimLate (true);
            }
        }
        else fade = juce::jmin (1.0f, fade + fadeStep);

        const std::array<float, 2> dry { left, right };
        std::array<float, 2> in, early {}, tail {};
        preTime += preStep;
        for (size_t side = 0; side < 2; ++side)
        {
            pre.pushSample ((int) side, dry[side]);
            in[side] = pre.popSample ((int) side, preTime);
        }

        // Early: each step multiplies the number of echoes by eight. There is no feedback, so the burst ends.
        for (size_t side = 0; side < 2; ++side)
        {
            std::array<float, lines> x;
            x.fill (in[side] * 0.35355339f);
            for (size_t s = 0; s < steps.size(); ++s)
            {
                for (size_t i = 0; i < lines; ++i)
                {
                    const auto line = side * lines + i;
                    steps[s].pushSample ((int) line, x[i] * signs[(i + s) % lines]);
                    x[i] = steps[s].popSample ((int) line, stepTimes[s].next (line));
                }
                if (s + 1 < steps.size()) hadamard (x.data());
            }
            for (size_t i = 0; i < lines; ++i) early[side] += signs[i] * x[i];
        }
        rotate (early[0], early[1], earlyCos, earlySin);

        // Late: read every line, lose some energy, mix, write back.
        Lines y;
        for (size_t line = 0; line < y.size(); ++line)
        {
            auto x = late.popSample ((int) line, lateTimes.next (line));
            highState[line] += highCoefficient * (x - highState[line]);
            x = highGain[line] * x + (1.0f - highGain[line]) * highState[line];
            bassState[line] += bassCoefficient * (x - bassState[line]);
            x = midGain[line] * (x + (bassGain[line] - 1.0f) * bassState[line]);
            y[line] = x;
            tail[line / lines] += signs[line % lines] * x;
        }
        hadamard (y.data());
        hadamard (y.data() + lines);
        for (size_t i = 0; i < lines; ++i) rotate (y[i], y[i + lines], lateCos, lateSin);
        for (size_t line = 0; line < y.size(); ++line)
        {
            const auto side = line / lines;
            const auto feed = in[side] + sendGain.now * (early[side] - in[side]);
            late.pushSample ((int) line, y[line] + feed * inputGain);
        }

        std::array<float*, 2> out { &left, &right };
        for (size_t side = 0; side < 2; ++side)
        {
            const auto wet = fade * cut.processSample ((int) side, earlyGain.now * early[side] + lateGain.now * tail[side]);
            *out[side] = dry[side] * dryGain.now + wet * wetGain.now;
        }
    }

private:
    static constexpr int controlInterval = 16;
    static constexpr std::array<float, 3> stepShare { 4.0f / 7.0f, 2.0f / 7.0f, 1.0f / 7.0f };
    static constexpr float pi = juce::MathConstants<float>::pi;

    struct Gain
    {
        void next (float amount)
        {
            now += amount * (target - now);
            if (std::abs (target - now) < 1.0e-5f) now = target; // so that 0% really is 0
        }
        float now = 0.0f, target = 0.0f;
    };

    // Turning a left/right pair keeps its energy, so the feedback loop stays stable at any Cross.
    static void rotate (float& l, float& r, float c, float s)
    {
        const auto a = l;
        l = c * a - s * r;
        r = s * a + c * r;
    }

    void updateControls (const Values& target)
    {
        for (size_t i = 0; i < now.size(); ++i)
        {
            const auto isTime = i == predelay || i == earlySize || i == lateSize;
            now[i] += (fresh ? 1.0f : isTime ? slow : quick) * (target[i] - now[i]);
        }

        dryGain.target = std::cos (target[mix] * 0.005f * pi);
        wetGain.target = std::sin (target[mix] * 0.005f * pi);
        sendGain.target = target[earlySend];
        earlyGain.target = std::cos (target[depth] * 0.005f * pi);
        lateGain.target = std::sin (target[depth] * 0.005f * pi);
        if (fresh)
            for (auto* g : { &dryGain, &wetGain, &earlyGain, &lateGain, &sendGain }) g->now = g->target;

        const auto preTarget = now[predelay] * 0.001f * rate;
        if (fresh) preTime = preTarget;
        preStep = (preTarget - preTime) / (float) controlInterval;

        const auto turn = (float) controlInterval / rate;
        for (size_t line = 0; line < phases.size(); ++line)
        {
            // Each line drifts at its own speed, so the movement never sounds like one vibrato.
            const auto speed = 0.7f + 0.6f * jitter[line];
            const auto advance = [] (float& phase, float by) { phase += by; phase -= std::floor (phase); };
            advance (phases[line], now[lateRate] * speed * turn);
            advance (earlyPhases[line], now[earlyRate] * speed * turn);
        }

        for (size_t s = 0; s < steps.size(); ++s)
            for (size_t line = 0; line < lines * 2; ++line)
            {
                const auto place = ((float) (line % lines) + jitter[(line + s * 3) % lines + line / lines * lines]) / (float) lines;
                const auto sway = std::sin (2.0f * pi * (earlyPhases[line] + (float) s * 0.37f));
                const auto ms = now[earlySize] * stepShare[s] * place + now[earlyMod] * sway;
                stepTimes[s].aim (line, juce::jmax (2.0f, ms * 0.001f * rate), fresh, controlInterval);
            }
        aimLate (fresh);

        earlyCos = std::cos (now[earlyCross] * 0.25f * pi);
        earlySin = std::sin (now[earlyCross] * 0.25f * pi);
        lateCos = std::cos (now[lateCross] * 0.25f * pi);
        lateSin = std::sin (now[lateCross] * 0.25f * pi);
        cut.setCutoffFrequency (juce::jmin (now[highCut], modes[(size_t) mode].brightestHz, 0.45f * rate));
        fresh = false;
    }

    // Late delay times, and the loss each one needs to reach the chosen decay.
    void aimLate (bool jump)
    {
        const auto& m = modes[(size_t) mode];
        const auto coefficient = [this] (float hz) { return 1.0f - std::exp (-2.0f * pi * juce::jmin (hz, 0.45f * rate) / rate); };
        bassCoefficient = coefficient (now[bassXover]);
        highCoefficient = coefficient (now[highXover]);

        auto kept = 0.0f;
        for (size_t line = 0; line < lines * 2; ++line)
        {
            const auto place = ((float) (line % lines) + jitter[line]) / (float) lines;
            const auto ms = m.longestMs * (0.1f + 0.9f * now[lateSize]) * std::pow (m.spread, 1.0f - place);
            const auto sway = std::sin (2.0f * pi * phases[line]) * now[lateMod] * m.modMs;
            lateTimes.aim (line, juce::jmax (2.0f, (ms + sway) * 0.001f * rate), jump, controlInterval);

            const auto loss = -6.9078f * ms * 0.001f / now[decay]; // natural log of the mid gain; -60 dB after one decay
            midGain[line] = std::exp (loss);
            bassGain[line] = std::exp (loss / now[bassMult] - loss);
            highGain[line] = std::exp (loss / now[highMult] - loss);
            kept += midGain[line] * midGain[line] / (float) (lines * 2);
        }
        // Long decays pile up energy; this takes back most of it, so Decay is not also a volume knob.
        inputGain = 0.35355339f * std::pow (1.0f - kept, 0.35f);
    }

    Delay pre { 4 }, late { 4 };
    std::array<Delay, 3> steps;
    std::array<Times, 3> stepTimes;
    Times lateTimes;
    juce::dsp::StateVariableTPTFilter<float> cut;
    Lines phases {}, earlyPhases {}, bassState {}, highState {}, midGain {}, bassGain {}, highGain {};
    Values now {};
    Gain dryGain, wetGain, earlyGain, lateGain, sendGain;
    float rate = 44100.0f, quick = 1.0f, slow = 1.0f, gainStep = 1.0f, fade = 1.0f, inputGain = 0.0f;
    float preTime = 0.0f, preStep = 0.0f, bassCoefficient = 0.0f, highCoefficient = 0.0f;
    float earlyCos = 1.0f, earlySin = 0.0f, lateCos = 1.0f, lateSin = 0.0f;
    int tick = 0, mode = 0;
    bool fresh = true;
};
}
