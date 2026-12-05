// SPDX-License-Identifier: GPL-3.0-or-later
// The settings of the doodad occlusion (occlusion/Doodads.hpp).

#pragma once

#include <wxl/Annotate.hpp>

struct WXL_SETTINGS("ModernM2") ModernM2OcclusionSettings
{
    /// Doodads whose bounds are surely hidden behind the terrain and the map objects drawn in the frames before are left
    /// out of the frame (wxl-modern-scene's wxl.scene.occlusion: the scene takes the depth of those frames itself while
    /// doodads are asked about; without it nothing changes): 0 off, 1 counted only (every doodad drawn, the log says what
    /// would be left out), 2 left out. A model with particles, ribbons or lights, or one found seen by the scene's check
    /// not long ago, is always drawn. At 0 nothing is asked, timed or remembered. Followed at once.
    WXL_SETTING(range(0, 2), step = 1) int Occlusion = 0;
    /// To see it in game: 2 draws the box of every doodad left out (orange) over the world. 0 nothing. Followed at once.
    WXL_SETTING(range(0, 2), step = 1) int OcclusionDebug = 0;
};
