// SPDX-License-Identifier: GPL-3.0-or-later
// The doodads' fade distances against the far clip (lod/DoodadFadeScale.hpp), device-free, on the client's own values at
// environmentDetail 1 (ends 30, 100, 200, 750, 1250; ranges 5, 10, 15, 20, 50): the client's ends without a reference or
// with the far clip past it, brought down by the exponent, the band widened by its share, the end kept past the band, the
// settings held to their ranges.

#include "lod/DoodadFadeScale.hpp"

#include <cmath>
#include <cstdio>
#include <limits>

using namespace wxl_modern_m2::lod::doodadfade;

namespace
{
    int g_failures = 0;

    void Check(bool ok, const char* what)
    {
        std::printf("%s %s\n", ok ? "ok  " : "FAIL", what);
        if (!ok) ++g_failures;
    }

    bool Near(float a, float b) { return std::fabs(a - b) < 0.01f; }

    const float kEnd[kLevels] = { 30.0f, 100.0f, 200.0f, 750.0f, 1250.0f };
    const float kRange[kLevels] = { 5.0f, 10.0f, 15.0f, 20.0f, 50.0f };

    /// Levels 1 to 4 at the client's ends times `factor`, over the client's ranges.
    bool Client(const Fade& fade, float factor)
    {
        for (int k = 1; k < kLevels; ++k)
            if (!Near(fade.end[k], kEnd[k] * factor) || !Near(fade.band[k], kRange[k])) return false;
        return true;
    }
}

int main()
{
    Check(Client(Scale(kEnd, kRange, 700.0f, 0.0f, 0.5f, 0.0f), 1.0f), "reference 0: the client's ends and ranges");
    Check(Client(Scale(kEnd, kRange, 1600.0f, 1277.0f, 0.5f, 0.0f), 1.0f), "a far clip past the reference: the client's");
    const float nan = std::numeric_limits<float>::quiet_NaN();
    Check(Client(Scale(kEnd, kRange, nan, 1277.0f, 1.0f, 0.0f), 1.0f) && Client(Scale(kEnd, kRange, 0.0f, 1277.0f, 1.0f, 0.0f), 1.0f),
          "a far clip that is not a positive number: the client's");

    const Fade linear = Scale(kEnd, kRange, 700.0f, 1277.0f, 1.0f, 0.0f);
    Check(Near(linear.factor, 700.0f / 1277.0f) && Client(linear, 700.0f / 1277.0f), "exponent 1: in proportion (700 of 1277: 0.55)");
    const Fade root = Scale(kEnd, kRange, 700.0f, 1277.0f, 0.5f, 0.0f);
    Check(Near(root.factor, std::sqrt(700.0f / 1277.0f)) && Client(root, std::sqrt(700.0f / 1277.0f)), "exponent 0.5: its square root (0.74)");

    const Fade band = Scale(kEnd, kRange, 1277.0f, 1277.0f, 0.5f, 0.25f);
    Check(Near(band.band[1], 25.0f) && Near(band.band[2], 50.0f) && Near(band.band[3], 187.5f) && Near(band.band[4], 312.5f),
          "band 0.25: a quarter of each end, wider than the client's ranges");
    Check(Near(band.end[1], 100.0f) && Near(band.end[4], 1250.0f), "  the ends kept");
    const float narrow[kLevels] = { 5.0f, 60.0f, 60.0f, 60.0f, 60.0f };
    const Fade wide = Scale(kEnd, narrow, 1277.0f, 1277.0f, 0.5f, 0.0f);
    Check(Near(wide.band[1], 60.0f) && Near(wide.end[1], 100.0f) && Near(wide.band[3], 60.0f), "a client range wider than the share: kept");

    const float close[kLevels] = { 1.0f, 8.0f, 8.0f, 8.0f, 8.0f };
    const Fade margin = Scale(close, kRange, 1277.0f, 1277.0f, 0.5f, 0.0f);
    Check(Near(margin.end[1], kRange[1] + kNearMargin) && Near(margin.end[4], kRange[4] + kNearMargin),
          "an end inside its band: moved past it by the margin, so the fade starts ahead of the camera");

    const Fade clamped = Scale(kEnd, kRange, 700.0f, 1277.0f, 2.0f, 0.9f);
    Check(Near(clamped.exponent, 1.0f) && Near(clamped.share, 0.5f), "exponent past 1 and band past 0.5: held to 1 and 0.5");
    const Fade low = Scale(kEnd, kRange, 700.0f, 1277.0f, -1.0f, -1.0f);
    Check(Near(low.factor, 1.0f) && Near(low.share, 0.0f), "below 0: held to 0 (the client's)");

    std::printf("%s (%d failure%s)\n", g_failures ? "FAILED" : "PASSED", g_failures, g_failures == 1 ? "" : "s");
    return g_failures ? 1 : 0;
}
