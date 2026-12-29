#undef NDEBUG
#include "../Source/Ducker.h"
#include <cassert>
#include <cstdio>

int main()
{
    using namespace ducker;

    for (auto& c : curves)
    {
        double lowest = 1.0;
        for (int i = 0; i < 20000; ++i)
        {
            const auto p = i / 20000.0, v = evaluate (c, p);
            assert (v >= 0.0 && v <= 1.0);
            assert (targetGain (c, p, 0.0, 0.3) == 1.0);
            assert (targetGain (c, p, 1.0, 0.0) == 1.0 - (1.0 - v));
            assert (std::abs (targetGain (c, p, 1.0, 0.25) - evaluate (c, phaseAt (p + 0.75, 1.0))) < 1e-6);
            assert (std::abs (targetGain (c, p, 1.0, 1.0) - targetGain (c, p, 1.0, 0.0)) < 1e-9); // a full turn
            const auto half = targetGain (c, p, 0.5, 0.0);
            assert (half >= 0.5 && half <= 1.0);
            lowest = std::min (lowest, v);
        }
        assert (lowest < 0.02);
    }

    // Reference values for the shape with a known picture.
    assert (std::abs (evaluate (curves[4], 0.0) - 0.244) < 0.002);
    assert (evaluate (curves[4], 0.312) < 0.5 && evaluate (curves[4], 0.322) > 0.5);

    for (auto len : lengthsInQuarters)
    {
        assert (phaseAt (0.0, len) == 0.0);
        assert (phaseAt (len * 37, len) == 0.0);
        assert (std::abs (phaseAt (len * 5.25, len) - 0.25) < 1e-9);
        assert (std::abs (phaseAt (-len * 0.25, len) - 0.75) < 1e-9);
        assert (phaseAt (-1e-18, len) < 1.0);
    }

    for (double rate : { 44100.0, 48000.0, 192000.0 })
    {
        Smoother s;
        s.prepare (rate);
        for (int i = 0; i < 1000; ++i) assert (s.next (1.0) == 1.0);
        for (double target : { 0.0, 1.0 })
        {
            for (int i = 0; i < int (rate * 0.05); ++i)
            {
                const auto before = s.value;
                assert (std::abs (s.next (target) - before) <= s.coeff + 1e-6);
            }
            assert (s.value == target);
        }
    }
    std::puts ("DuckerTest passed");
}
