// SPDX-License-Identifier: GPL-3.0-or-later
// The model LOD settings as the selection reads them, checked once at start.

#pragma once

#include "lod/Select.hpp"

#include <cstdint>

struct ModernM2LodSettings;

namespace wxl_modern_m2::lod
{
    struct Config
    {
        bool enabled = false;
        Thresholds thresholds;
        float fadeSeconds = 0.6f;   ///< a level's pace at most (0: swap at once, no band)
        float bandYards = 3.0f, bandShare = 0.15f;   ///< the band below each start a level comes in across (wxl/lod/Blend.hpp)
        bool orbit = true;          ///< the distance from the player less the camera's held orbit
        float orbitFall = 8.33f, orbitRise = 8.33f, orbitMax = 50.0f;
        bool positionFromView = true;   ///< a model's place read where it is drawn (right for attached models), followed live
        float preloadYards = 10.0f;   ///< a level asked for this far before its band
        float openBudgetMs = 1.0f;    ///< the distance skins' opens a frame, in milliseconds (0: no limit)
        float snapUnseen = 0.3f;    ///< unseen this long: the level taken at once
        bool particleFade = true;   ///< emitters between two levels at their levels' share
        bool fileScale = false;     ///< the starts scaled by each model's LDV1 factor
        bool particles = true;      ///< emitters on the bones LDV1 marks for a level not drawn there
        int32_t forceLevel = -1;    ///< debug: every model at this level (-1: by distance)
        uint32_t logSeconds = 120;  ///< the summary's period (0: only when the last model with levels goes)
    };

    /// The settings read into the config (values out of their sense corrected, logged once; LOD on only with its draw
    /// hook installed); the config in use.
    void Configure(const ModernM2LodSettings& s, bool drawHook);
    const Config& Current();
    /// The world scene's frame begins (main thread, before its models are animated and their levels chosen):
    /// LodDistanceMode and the shares read from the live settings, where the view's fog starts from the scene's fog state
    /// or the client's far clip (lod/ViewFog.hpp).
    void Refresh();
}
