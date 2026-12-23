#include "../src/engine/rdx/misc.h"
#include <cmath>
#include <cstdio>

static bool near(float a, float b, float eps) { return std::fabs(a-b) <= eps; }
int main() {
    if (!near(semitonesToRatio(0.0f), 1.0f, 1e-6f)) return 1;
    if (!near(semitonesToRatio(12.0f), 2.0f, 1e-5f)) return 2;
    if (!near(semitonesToRatio(-12.0f), 0.5f, 1e-5f)) return 3;
    if (!near(semitonesToRatio(7.0f), 1.498307f, 2e-5f)) return 4;
    if (!near(wrap01(3.25f), 0.25f, 1e-6f)) return 5;
    if (!near(wrap01(-0.25f), 0.75f, 1e-6f)) return 6;
    if (!near(wrap01(100.25f), 0.25f, 1e-5f)) return 7;
    if (!std::isfinite(semitonesToRatio(100000.0f)) || !std::isfinite(semitonesToRatio(-100000.0f))) return 8;
    std::puts("PASS: semitone ratio interpolation and positive/negative multi-cycle phase wrapping");
    return 0;
}
