// SPDX-License-Identifier: GPL-3.0-or-later
// The settings of the model levels of detail and of the fade source.

#pragma once

#include <wxl/Annotate.hpp>

struct WXL_SETTINGS("ModernM2") ModernM2LodSettings
{
    /// A unit's alpha (an invisibility aura, its fade in and out) drawn with the client's own alpha blending instead of
    /// the levels' Bayer screen door: the model fades as a whole rather than turning into small dots. The levels'
    /// cross-fade, and a doodad's fade by size and distance, keep their screen door. Off: the old screen door for every
    /// model alpha (for comparison). Followed live; the log's "fade source" line says what was drawn either way.
    WXL_SETTING() bool InvisibilityFadeBlend = true;
    /// 1: the levels follow the end of the view's fog (wxl-modern-adt's ramp, RetailViewFogStart x the far clip in use,
    /// read from its settings and from World::s_farClip): each level's near term is LodFog1 to LodFog3 x where that fog
    /// starts, in place of LodMin1 to LodMin3 (the radii's term stays), and no level starts past it: the coarsest is
    /// reached at the latest where the fog begins. 0: the fixed yards. The map objects' rule (wxl-modern-wmo). Followed
    /// at once; the log gives the levels' starts each time the fog's start moves by 10 yards. Needs Lod.
    WXL_SETTING(range(0, 1), step = 1) int LodDistanceMode = 1;
    /// Level 1's near term as a share of where the view's fog starts (LodDistanceMode 1). 0.08: 39 yards at 490 (700 x
    /// 0.7), where LodMin1 puts it (40). Followed at once.
    WXL_SETTING(range(0, 1), step = 0.01) float LodFog1 = 0.08f;
    /// Level 2's, the same way (no earlier than level 1): 0.16, 78 yards at 490 (LodMin2 80). Followed at once.
    WXL_SETTING(range(0, 1), step = 0.01) float LodFog2 = 0.16f;
    /// Level 3's, the same way (no earlier than level 2): 0.29, 142 yards at 490 (LodMin3 140); a large model's (its
    /// radii's term) no later than the fog's start. Followed at once.
    WXL_SETTING(range(0, 1), step = 0.01) float LodFog3 = 0.29f;
    /// The processor time a frame may spend opening distance skin files, in milliseconds: a file's open (SFile::OpenEx,
    /// some 0.3 ms, up to 10) is made on the main thread before its read goes to the background, and a frame that met
    /// new models opened tens of them at once (12 to 34 ms in CM2Scene::Animate, "model scene" in the log). Past the
    /// budget the frame's other files wait for the next frames (one a frame at least, the level a model needs first, the
    /// levels ahead after); meanwhile the model draws the nearest level it has, as while a file is read. 0: every file
    /// opened in the frame that asks for it. Followed live.
    WXL_SETTING(range(0, 20), step = 0.25) float LodOpenBudget = 1.0f;
    /// Each model's starts scaled by its LDV1 factor (clamp(740 / factor, 0.5, 5), the documented formula; what retail
    /// does with it is not known). Needs Lod.
    WXL_SETTING() bool LodFileScale = false;
    /// Debug: every model with distance skins drawn at this level (its highest when it has fewer); -1: by distance.
    WXL_SETTING(range(-1, 3), step = 1) int LodForceLevel = -1;
    /// The LOD summary (models by level, fades, the level path's time) logged every this many seconds; 0: only
    /// when the last model with distance skins goes.
    WXL_SETTING(range(0, 3600), step = 10) int LodLogSeconds = 120;
};
