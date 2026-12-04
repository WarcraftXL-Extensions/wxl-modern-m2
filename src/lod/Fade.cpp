// SPDX-License-Identifier: GPL-3.0-or-later
// The cross-fade rule: Bayer thresholds, complementary keeps, the mix over time.

#include "lod/Fade.hpp"

#include <algorithm>

namespace wxl_modern_m2::lod::fade
{
    namespace
    {
        constexpr uint8_t kBayer[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
    }

    float Bayer(uint32_t x, uint32_t y) { return (static_cast<float>(kBayer[y & 3][x & 3]) + 0.5f) / 16.0f; }

    bool Keep(render::drawtag::Role role, float mix, float threshold, bool mirrored)
    {
        threshold = mirrored ? 1.0f - threshold : threshold;
        switch (role) {
        case render::drawtag::Role::kEnter: return threshold < mix;
        case render::drawtag::Role::kLeave: return !(threshold < mix);
        default: return true;
        }
    }

    bool Draws(render::drawtag::Role role, float mix)
    {
        // The thresholds run from 0.5/16 to 15.5/16: the entering level keeps none at or below the first, the leaving
        // level none above the last (mirrored or not).
        switch (role) {
        case render::drawtag::Role::kEnter: return mix > 0.5f / 16.0f;
        case render::drawtag::Role::kLeave: return mix <= 15.5f / 16.0f;
        default: return true;
        }
    }

    Row RowOf(render::drawtag::Role role, float mix, bool mirrored)
    {
        constexpr float kHair = 1e-6f;
        mix = std::clamp(mix, 0.0f, 1.0f);
        switch (role) {
        case render::drawtag::Role::kEnter: return mirrored ? Row{1.0f, mix - 1.0f - kHair, 0.0f, 0.0f} : Row{-1.0f, mix - kHair, 0.0f, 0.0f};
        case render::drawtag::Role::kLeave: return mirrored ? Row{-1.0f, 1.0f - mix, 0.0f, 0.0f} : Row{1.0f, -mix, 0.0f, 0.0f};
        default: return {0.0f, 1.0f, 0.0f, 0.0f};
        }
    }

    float Advance(float mix, float seconds, float duration)
    {
        if (!(duration > 0.0f))
            return 1.0f;
        return std::clamp(mix + std::max(seconds, 0.0f) / duration, 0.0f, 1.0f);
    }
}
