// SPDX-License-Identifier: GPL-3.0-or-later
// A cross-fade between two levels of a model that is itself fading by its alpha (the doodads' fade by size and
// distance): both screen doors on one Bayer threshold. Of the pixels a model of alpha `a` keeps (threshold below a, or
// above 1 - a mirrored), the entering level keeps the share `mix`, the leaving level the rest: every pixel kept by at most
// one of them, a share a of them kept in all. At a = 1 it is lod/Fade.hpp's rule (wxl-modern-wmo's, left as is).
// Device-free; the rows are the fade programs' c15 (programs/ModelPixel.hlsl tests x * t + y >= 0 and z * t + w >= 0).

#pragma once

#include "lod/Fade.hpp"

#include <algorithm>
#include <cstdint>

namespace wxl_modern_m2::lod::fade
{
    /// Whether a pixel of threshold `threshold` is kept by a draw in `role` at `mix`, its model at alpha `alpha`.
    inline bool KeepAlpha(render::drawtag::Role role, float mix, float threshold, bool mirrored, float alpha)
    {
        threshold = mirrored ? 1.0f - threshold : threshold;
        const float split = alpha * mix;
        switch (role) {
        case render::drawtag::Role::kEnter: return threshold < split;
        case render::drawtag::Role::kLeave: return !(threshold < split) && threshold < alpha;
        default: return threshold < alpha;
        }
    }

    /// The pixel row of KeepAlpha: x * t + y >= 0 and z * t + w >= 0 (the second test 0 * t + 0 when it is not needed).
    /// The entering level strictly below the split by a hair, as RowOf; the leaving level from the split to the alpha.
    inline Row RowOfAlpha(render::drawtag::Role role, float mix, bool mirrored, float alpha)
    {
        constexpr float kHair = 1e-6f;
        mix = std::clamp(mix, 0.0f, 1.0f);
        alpha = std::clamp(alpha, 0.0f, 1.0f);
        const float split = alpha * mix;
        switch (role) {
        case render::drawtag::Role::kEnter:
            return mirrored ? Row{1.0f, split - 1.0f - kHair, 0.0f, 0.0f} : Row{-1.0f, split - kHair, 0.0f, 0.0f};
        case render::drawtag::Role::kLeave:
            return mirrored ? Row{-1.0f, 1.0f - split, 1.0f, alpha - 1.0f - kHair} : Row{1.0f, -split, -1.0f, alpha - kHair};
        default:
            return mirrored ? Row{1.0f, alpha - 1.0f - kHair, 0.0f, 0.0f} : Row{-1.0f, alpha - kHair, 0.0f, 0.0f};
        }
    }

    /// Whether a draw keeps any pixel (the Bayer thresholds are (k + 0.5) / 16): one that keeps none is not made.
    inline bool DrawsAlpha(render::drawtag::Role role, float mix, float alpha)
    {
        for (uint32_t k = 0; k < 16; ++k)
            if (KeepAlpha(role, mix, (static_cast<float>(k) + 0.5f) / 16.0f, false, alpha))
                return true;
        return false;
    }
}
