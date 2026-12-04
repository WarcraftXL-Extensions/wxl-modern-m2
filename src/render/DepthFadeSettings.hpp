// SPDX-License-Identifier: GPL-3.0-or-later
// The settings of the depth fade on the world's blended model batches (render/DepthFade.hpp).

#pragma once

#include <wxl/Annotate.hpp>

struct WXL_SETTINGS("ModernM2") ModernM2DepthFadeSettings
{
    /// Retail's depth fade on the world's blended model batches that write no depth (spell effects, glows, smoke): a
    /// batch fades where it nears what is drawn behind it (terrain, map objects, opaque models) instead of being cut along
    /// a hard line where it enters them, as retail's model programs fade it. Reads the world's depth from
    /// wxl-modern-scene (wxl.scene; nothing without it, or with multisampling). Off: cut as the client draws it. Followed
    /// live; the log's "depth fade" line counts the batches and the processor time each minute.
    WXL_SETTING() bool DepthFade = true;
    /// The depth fade's steepness, per yard: the batch is whole from 1 / DepthFadeScale yards in front of what is
    /// behind it (1: one yard). Retail's value is chosen by its processor code and is not confirmed. Followed live.
    WXL_SETTING(range(0.1, 10), step = 0.1) float DepthFadeScale = 1.0f;
    /// The depth fade's curve: 1 a straight ramp, above 1 a fade that stays faint longer, under 1 one that comes back
    /// sooner (retail's exponent, not confirmed, as DepthFadeScale). Followed live.
    WXL_SETTING(range(0.25, 4), step = 0.05) float DepthFadeExponent = 1.0f;
    /// The models whose blended batches DepthFade fades, by the first folder of their file: 0 every world model (worn
    /// items too: a glowing blade then fades in front of the body or a wall behind it); 1 spell effects (spells\),
    /// particle models (particles\) and the world's doodads (world\); 2 spell effects and particle models only. No
    /// field of the data tells apart the batches retail fades: the batch and material flags of worn items and spell
    /// effects are the same, so this choice of models is an approximation. Followed live.
    WXL_SETTING(range(0, 2), step = 1) int DepthFadeModels = 1;
    /// DepthFade on models attached to another too (a unit's spell auras and hand glows, of the kinds DepthFadeModels
    /// keeps). Off: only the models standing on their own (ground effects, doodads). Followed live.
    WXL_SETTING() bool DepthFadeAttached = true;
};
