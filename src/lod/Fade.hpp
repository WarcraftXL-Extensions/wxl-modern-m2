// SPDX-License-Identifier: GPL-3.0-or-later
// The cross-fade between two levels of a model: device-free, the rule of wxl-modern-wmo's (src/lod/Fade.hpp) to the
// letter. Both levels are drawn for a while and each pixel is kept by exactly one of them (screen-door: an ordered 4x4
// Bayer threshold against the mix), no sorting and no blending, depth intact.

#pragma once

#include <cstdint>

namespace wxl_modern_m2::lod::fade
{
    /// What a draw is in a cross-fade: not in one, the level coming in, the level going out.
    enum class Role : uint8_t { kNone, kEnter, kLeave };

    /// The 4x4 Bayer threshold of pixel (x, y), in (0, 1): (rank + 0.5) / 16, every rank once per 4x4 block.
    float Bayer(uint32_t x, uint32_t y);

    /// Whether a pixel of threshold `threshold` is kept by a draw in `role` at `mix` (the share of the entering level,
    /// 0 to 1): the entering level keeps the pixels whose threshold is below the mix, the leaving level all the
    /// others, so every pixel is kept by one of the two and none by both. kNone keeps everything.
    /// `mirrored`: the threshold taken as 1 - threshold (a fade turned round, see Reverse).
    bool Keep(Role role, float mix, float threshold, bool mirrored = false);

    /// Whether a draw in `role` at `mix` can keep any pixel (the entering level keeps none at the lowest mixes, the
    /// leaving one none at the highest): a draw that cannot is not made.
    bool Draws(Role role, float mix);

    /// The pixel program's constant row (c15) of a draw (the fade programs of ModelPixel.hlsl): a pixel of threshold t
    /// is kept when x * t + y >= 0, the rule of Keep as one slope and one offset (the entering level strictly below the
    /// mix, by a hair, the leaving level at or above it). kNone: keeps everything.
    struct Row { float x, y, z, w; };
    Row RowOf(Role role, float mix, bool mirrored = false);
    inline bool operator==(const Row& a, const Row& b) { return a.x == b.x && a.y == b.y && a.z == b.z && a.w == b.w; }

    /// The mix after `seconds` of a fade lasting `duration` seconds (instant when the duration is 0 or less).
    float Advance(float mix, float seconds, float duration);

    /// A fade turned round before it ended: the level that was going out comes back in, with the share it has on
    /// screen (1 - mix) and the thresholds mirrored (the pixels it keeps are those the other level did not: a threshold
    /// pattern fixed on the screen keeps the entering level's pixels below the mix, the returning level's are above).
    inline float Reverse(float mix) { return 1.0f - mix; }
}
