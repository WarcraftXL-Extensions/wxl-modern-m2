// SPDX-License-Identifier: GPL-3.0-or-later
// Which animation ids past the client's 505 are kept at its resolution (animate/RetailAnimIds.hpp), device-free: the
// client's own ids always its walk; past 505, kept only with the setting on, on the ground tier, a loaded model that has
// the sequence; otherwise the client's fallback.

#include "animate/RetailAnimIds.hpp"

#include <cstdio>

using namespace wxl_modern_m2::animate;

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
    // The client's ids: its walk whatever else holds (Stand 0, its last 505).
    Check(Decide(true, 0, 0, true, true) == Verdict::Stock, "Stand: the client's");
    Check(Decide(true, 505, 0, true, true) == Verdict::Stock, "505, the client's last: the client's");
    Check(Decide(false, 69, 2, false, false) == Verdict::Stock, "a dance, setting off, swimming, no model: the client's");

    // Past 505 (a guard at rest, 1240; scrubbing, 1272; the highest retail character sequence, 1826).
    Check(Decide(true, 506, 0, true, true) == Verdict::Kept, "506 (ONESHOT_SNIFF), the model has it: kept on the one-shot path");
    Check(Decide(true, 1240, 0, true, true) == Verdict::Kept, "1240 on the ground, the model has it: kept");
    Check(Decide(true, 1826, 0, true, true) == Verdict::Kept, "1826: kept");
    Check(Decide(true, 1240, 0, true, false) == Verdict::NotInModel, "1240, the model lacks it: the client's fallback");
    Check(Decide(true, 1240, 0, false, true) == Verdict::NotReady, "1240, the model not loaded: the client's walk");
    Check(Decide(true, 1240, 2, true, true) == Verdict::OtherTier, "1240 swimming: the client's tier default");
    Check(Decide(true, 1240, 1, true, true) == Verdict::OtherTier, "1240 on another tier: the client's");
    Check(Decide(false, 1240, 0, true, true) == Verdict::Off, "1240 with the setting off: the client's");

    // The resolver's hook leaves the client's "no animation" alone (ANIM_COUNT 506, OnKeyBoneAnimEnd's answer for none)
    // and the ids no sequence can have.
    Check(!ResolverDecides(505) && !ResolverDecides(0), "the client's ids: not the hook's");
    Check(!ResolverDecides(506), "506, the client's \"no animation\": not the hook's (its tier's default, as the client)");
    Check(ResolverDecides(507) && ResolverDecides(1240) && ResolverDecides(0xFFFF), "507 to 65535: the hook's");
    Check(!ResolverDecides(0x10000) && !ResolverDecides(0xFFFFFFFFu), "past 16 bits, and -1: not the hook's");

    static_assert(Decide(true, 1272, 0, true, true) == Verdict::Kept, "the rule is usable at compile time");

    std::printf("%s (%d failure%s)\n", g_failures ? "FAILED" : "PASSED", g_failures, g_failures == 1 ? "" : "s");
    return g_failures ? 1 : 0;
}
