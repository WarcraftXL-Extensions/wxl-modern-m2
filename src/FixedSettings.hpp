// SPDX-License-Identifier: GPL-3.0-or-later
// Values that were settings of [ModernM2] and are now fixed constants. The switch of each such feature is gone: it is
// always on.

#pragma once

namespace wxl_modern_m2::fixed
{
    // Model levels of detail: the distances a level starts at, as max(min yards, k x radius).
    inline constexpr float kLodMin[3] = {40.0f, 80.0f, 140.0f};                  // was LodMin1..3
    inline constexpr float kLodK[3] = {15.0f, 30.0f, 50.0f};                     // was LodK1..3
    inline constexpr float kLodHysteresis = 0.850000024f;                        // was LodHysteresis
    inline constexpr float kLodFadeSeconds = 0.600000024f;                       // was LodFadeSeconds
    inline constexpr float kLodFadeBand = 3.0f;                                  // was LodFadeBand
    inline constexpr float kLodFadeShare = 0.150000006f;                         // was LodFadeShare
    inline constexpr float kLodOrbitFall = 8.32999992f;                          // was LodOrbitFall
    inline constexpr float kLodOrbitRise = 8.32999992f;                          // was LodOrbitRise
    inline constexpr float kLodOrbitMax = 50.0f;                                 // was LodOrbitMax
    inline constexpr float kLodSnapUnseen = 0.300000012f;                        // was LodSnapUnseen
    inline constexpr float kLodPreloadYards = 10.0f;                             // was LodPreloadYards

    // Newer models' projected decals: projected onto the world under them.
    inline constexpr int kProjectedDecals = 2;                                   // was ProjectedDecals
    // Composed slot textures kept.
    inline constexpr int kRetailSlotLayersMax = 64;                              // was RetailSlotLayersMax
    // Flat spell sheets laid over the ground's relief.
    inline constexpr float kGroundConformFlatness = 0.0500000007f;               // was GroundConformFlatness
    inline constexpr float kGroundConformReach = 2.5f;                           // was GroundConformReach
    inline constexpr int kGroundConformResolution = 512;                         // was GroundConformResolution
}
