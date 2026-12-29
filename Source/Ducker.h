#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <initializer_list>
#include <vector>

// Tempo-synced volume shaping. No JUCE here, so Tests/DuckerTest.cpp can build on its own.
namespace ducker
{
// Control point of a cubic B-spline. x is in 1/8192 of a cycle; weight 1 is smooth, 3 is a sharp corner.
struct Point { double x, gain; int weight; };

struct Curve
{
    static constexpr int size = 8192;

    Curve (const char* n, std::initializer_list<Point> points) : name (n)
    {
        std::vector<Point> p;
        for (auto& pt : points) p.insert (p.end(), (size_t) pt.weight, { pt.x / size, pt.gain, 1 });

        // Repeat three points on each side, so the shape continues across the cycle boundary.
        const auto count = p.size();
        const std::vector<Point> head (p.begin(), p.begin() + 3), tail (p.end() - 3, p.end());
        for (auto& pt : head) p.push_back ({ pt.x + 1.0, pt.gain, 1 });
        p.insert (p.begin(), tail.begin(), tail.end());
        for (size_t i = 0; i < 3; ++i) p[i].x -= 1.0;

        constexpr int steps = 1024;
        size_t next = 0;
        double x0 = 0.0, y0 = 0.0;
        for (size_t i = 0; i < count + 3; ++i)
            for (int k = 0; k <= steps; ++k)
            {
                const auto t = (double) k / steps, u = 1.0 - t;
                const double b[] { u * u * u / 6.0, (3.0 * t * t * t - 6.0 * t * t + 4.0) / 6.0,
                                   (3.0 * u * u * u - 6.0 * u * u + 4.0) / 6.0, t * t * t / 6.0 };
                double x = 0.0, y = 0.0;
                for (size_t j = 0; j < 4; ++j) { x += b[j] * p[i + j].x; y += b[j] * p[i + j].gain; }

                for (; next < table.size() && (double) next / size <= x; ++next)
                {
                    const auto f = x > x0 ? ((double) next / size - x0) / (x - x0) : 1.0;
                    table[next] = (float) std::clamp (y0 + f * (y - y0), 0.0, 1.0);
                }
                x0 = x;
                y0 = y;
            }
    }

    const char* name;
    std::array<float, size> table {};
};

inline const std::array<Curve, 16> curves {{
    { "Free Punch",           { { 0, 0.0873, 2 }, { 573, 0.01587, 1 }, { 1003, 0, 1 }, { 2600, 1, 1 }, { 4096, 1, 3 }, { 8110, 1, 3 } } },
    { "Quick Chain",          { { 0, 0.0873, 2 }, { 471, 0, 1 }, { 655, 0.01587, 1 }, { 2457, 1, 1 }, { 4096, 1, 3 }, { 8151, 1, 3 } } },
    { "Classic Chain",        { { 40, 0, 2 }, { 573, 0, 1 }, { 1986, 0, 1 }, { 3072, 0.96825, 1 }, { 4096, 1, 3 }, { 8130, 1, 3 } } },
    { "Mids Chain",           { { 40, 0, 2 }, { 2580, 0, 1 }, { 3194, 1, 1 }, { 5611, 1, 3 }, { 8130, 1, 3 } } },
    { "Nice & Tight",         { { 20, 0, 2 }, { 2580, 0, 1 }, { 2580, 1, 1 }, { 6144, 1, 3 }, { 8130, 1, 3 } } },
    { "Tighter",              { { 0, 0, 2 }, { 1044, 0, 1 }, { 2478, 0, 1 }, { 2621, 1, 1 }, { 4096, 1, 1 }, { 6164, 1, 3 }, { 8130, 1, 3 } } },
    { "High Chain",           { { 0, 0, 2 }, { 1085, 0, 1 }, { 1781, 1, 1 }, { 3932, 1, 3 }, { 8151, 1, 3 } } },
    { "Extreme Short",        { { 0, 0, 2 }, { 860, 0.07143, 1 }, { 860, 1, 1 }, { 2580, 1, 1 }, { 6164, 1, 3 }, { 8151, 1, 3 } } },
    { "Subbass Chain",        { { 0, 0, 2 }, { 3952, 0, 1 }, { 4096, 1, 3 }, { 7249, 1, 3 }, { 7700, 1, 1 }, { 7802, 0, 1 } } },
    { "Subbass Tight",        { { 0, 0, 2 }, { 3850, 0, 2 }, { 4096, 1, 3 }, { 6246, 1, 3 }, { 7188, 1, 1 }, { 7454, 0, 1 } } },
    { "Short Kick",           { { 0, 1, 3 }, { 1536, 1, 2 }, { 2048, 0, 2 }, { 4096, 0, 3 }, { 8191, 0, 3 } } },
    { "Long Kick",            { { 0, 1, 3 }, { 1536, 1, 2 }, { 3928, 0, 1 }, { 7168, 0, 1 }, { 8191, 0, 3 } } },
    { "Reverse Chain",        { { 0, 1, 2 }, { 1556, 1, 2 }, { 5181, 0.98413, 1 }, { 5632, 0, 3 }, { 7925, 0, 1 } } },
    { "Reverse Long Chain",   { { 0, 1, 2 }, { 1556, 1, 2 }, { 3112, 1, 1 }, { 3584, 0, 3 }, { 7925, 0, 1 } } },
    { "Hardstyle Rhythm FX",  { { 0, 0, 3 }, { 2355, 0, 2 }, { 5386, 0, 1 }, { 6164, 1, 3 }, { 7946, 0, 1 } } },
    { "Weird Rhythm FX",      { { 0, 0, 2 }, { 2273, 1, 1 }, { 2375, 0, 2 }, { 5263, 0, 1 }, { 7086, 1, 1 }, { 7700, 1, 1 }, { 8110, 1, 2 } } },
}};

inline constexpr std::array<double, 4> lengthsInQuarters { 0.5, 1.0, 2.0, 4.0 };

inline constexpr int shiftSteps = 256; // graph positions per cycle

// phase must be in [0, 1), as returned by phaseAt.
inline double evaluate (const Curve& c, double phase)
{
    const auto position = phase * Curve::size;
    const auto i = (size_t) position;
    const double a = c.table[i], b = c.table[(i + 1) % Curve::size];
    return a + (position - (double) i) * (b - a);
}

inline double phaseAt (double quarters, double length)
{
    const auto cycles = quarters / length;
    const auto phase = cycles - std::floor (cycles);
    return phase < 1.0 ? phase : 0.0; // tiny negative positions round up to 1
}

inline double targetGain (const Curve& c, double phase, double mix, double shift)
{
    return 1.0 - mix * (1.0 - evaluate (c, phaseAt (phase - shift, 1.0)));
}

struct Smoother
{
    void prepare (double sampleRate) { coeff = 1.0 - std::exp (-1.0 / (0.002 * sampleRate)); value = 1.0; }

    double next (double target)
    {
        value += coeff * (target - value);
        if (std::abs (target - value) < 1.0e-6) value = target; // settle exactly, so 0% mix is bit-transparent
        return value;
    }

    double coeff = 1.0, value = 1.0;
};
}
