// SPDX-License-Identifier: GPL-3.0-or-later
// The level a model draws at, from its distance and size: device-free (no client type). The rule of wxl-modern-wmo's
// map object levels (src/lod/Select.hpp) to the letter; only the defaults differ, made for models.

#pragma once

#include <cstdint>

namespace wxl_modern_m2::lod
{
    inline constexpr uint32_t kMaxLevels = 4;   ///< the base and three distance skins (LDV1: 4 at most in the corpus)

    /// When each level starts: past max(minimum[L], factor[L] x the model's bounding radius) for levels 1 to 3, times
    /// `scale` (1, or the model's LDV1 scale with LodFileScale). A level is left for a lower one only below
    /// `hysteresis` x its start.
    ///
    /// The defaults are the map objects' rule brought to the client's model distances (to be tuned in game):
    /// the client fades a doodad out at 30 yards under a radius of 1, at 100 x scale under 4, 200 x scale under 15,
    /// 750 x scale under 100 (CWorldScene::s_fadeDistDefault, s_fadeSizeDefault, Wow.exe 0x00ADF364 / 0x00ADF350), so
    /// a level has to start well inside those: 15 radii keep a model above ~130 pixels on a 1080-line screen at the
    /// client's field of view when level 1 starts, 30 radii ~65 pixels at level 2, 50 radii ~40 pixels at level 3.
    struct Thresholds
    {
        float minimum[3] = {40.0f, 80.0f, 140.0f};
        float factor[3] = {15.0f, 30.0f, 50.0f};
        float hysteresis = 0.85f;
        float lead = 0.0f;   ///< yards a level is chosen earlier on the way out (the cross-fade's band); 0 or more
        // With `fog` set (LodDistanceMode 1), each level's near term is view[L] x fog, a share of where the end of the
        // view's fog starts, in place of minimum[L], and no level starts past `fog`: the coarsest is reached where the
        // fog begins to hide the scene at the latest (the rule of wxl-modern-wmo's src/lod/Select.hpp, to the letter).
        float view[3] = {0.0f, 0.0f, 0.0f};   ///< each level's near term as a share of `fog` (LodDistanceMode 1)
        float fog = 0.0f;    ///< yards where the end of the view's fog starts (its share of the far clip); 0: the fixed rule
    };

    /// Level index `k`'s (0 to 2) near term in the fog's rule: view[k] x fog; -1 in the fixed rule.
    inline float FogNear(const Thresholds& t, uint32_t k) { return t.fog > 0.0f ? t.view[k] * t.fog : -1.0f; }

    /// Where level `level` (1 to 3) starts for a model of bounding radius `radius` at `scale`.
    float Start(const Thresholds& t, uint32_t level, float radius, float scale = 1.0f);

    /// The level to draw at: the highest whose start the distance passes, going up at once and down only below the
    /// hysteresis band. `levels` counts the base.
    uint32_t Select(const Thresholds& t, float distance, float radius, uint32_t levels, uint32_t current, float scale = 1.0f);

    /// The level drawn while `wanted` is not ready: the highest ready level at or below it (bit L of `ready`: level L
    /// can be drawn; the base always can).
    uint32_t Available(uint32_t wanted, uint32_t ready);

    /// Thresholds made safe: negative values to 0, each level starting no earlier than the one below, the hysteresis
    /// in (0, 1]; true when nothing had to change.
    bool Sanitize(Thresholds& t);
}
