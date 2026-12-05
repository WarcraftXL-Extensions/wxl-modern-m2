// SPDX-License-Identifier: GPL-3.0-or-later
// Any model's particle pools (render/particles/Budget.hpp), device-free: the pool rounded up with the client's headroom and
// never under two slots, the ceiling, a child's pool by its parent's, the distance falloff lifted under one particle.

#include "render/particles/Budget.hpp"

#include <cmath>
#include <cstdio>

using namespace wxl_modern_m2::render::particles::budget;

namespace
{
    int g_failures = 0;

    void Check(bool ok, const char* what)
    {
        std::printf("%s %s\n", ok ? "ok  " : "FAIL", what);
        if (!ok) ++g_failures;
    }
}

int main()
{
    // Rounded up: the client's nearest leaves one slot under about 1.3 particles.
    Check(WantedPool(1.0f) == 2, "one particle at a time: two slots (1.15 rounded up)");
    Check(WantedPool(2.0f) == 3, "two at a time: three slots (2.3 rounded up, the client's 2)");
    Check(WantedPool(10.0f) == 12, "ten at a time: twelve slots (11.5 rounded up)");
    Check(WantedPool(0.0f) == kMinPool && WantedPool(-3.0f) == kMinPool && WantedPool(0.1f) == kMinPool,
          "none, fewer than none or a tenth: two slots (a relay needs two)");
    Check(WantedPool(std::nanf("")) == kMinPool, "a NaN: two slots");
    Check(WantedPool(4000.0f) == kPoolCeiling && WantedPool(1.0e9f) == kPoolCeiling, "past the ceiling: the ceiling");

    // A child's pool: its own times its parent's, under the shared ceiling.
    Check(ChildPool(3, 4) == 12, "a child of 3 under a parent of 4: 12");
    Check(ChildPool(100, 100) == kPoolCeiling && ChildPool(0xFFFFFFFFu, 0xFFFFFFFFu) == kPoolCeiling,
          "a product past the ceiling, even past 32 bits: the ceiling");

    // The falloff's deepest cut is a quarter of the rate.
    Check(LiftsFalloff(1.0f) && LiftsFalloff(3.9f), "under four particles a quarter leaves less than one: lifted");
    Check(!LiftsFalloff(4.0f) && !LiftsFalloff(100.0f), "four and more: the client's falloff");
    Check(LiftsFalloff(std::nanf("")), "a NaN: lifted");
    static_assert(ChildPool(2, 3) == 6 && LiftsFalloff(0.5f), "the rules are usable at compile time");

    std::printf("%s (%d failure%s)\n", g_failures ? "FAILED" : "PASSED", g_failures, g_failures == 1 ? "" : "s");
    return g_failures ? 1 : 0;
}
