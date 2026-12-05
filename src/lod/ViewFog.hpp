// SPDX-License-Identifier: GPL-3.0-or-later
// Where the end of the view's fog starts, for the levels' fog rule (LodDistanceMode 1): the start the scene's fog state
// (wxl.scene.fog) publishes, else the far clip in use (World::s_farClip) times 0.7.

#pragma once

namespace wxl
{
    class SceneFog;
}

namespace wxl_modern_m2::lod::viewfog
{
    /// The share of the far clip the end fog starts at when the scene's fog state gives none.
    inline constexpr float kFallbackShare = 0.7f;

    struct Reading
    {
        float farClip = 0.0f;   ///< the distance the world is drawn to, yards; 0 when nothing sensible is held
        float start = 0.0f;     ///< where the end fog starts, yards; 0 without a far clip
        bool fromScene = false; ///< `start` is the scene's fog state's (else farClip x kFallbackShare)
    };

    /// The reading from `fog` (null: the service is absent) and the client's far clip (`clientFarClip`, 0 when it holds
    /// nothing sensible). The scene's start is taken when its view distance is above 0 and its fog start is a number above
    /// 0 and at most that distance; otherwise the far clip x kFallbackShare. Device-free (tested).
    Reading ReadFrom(const wxl::SceneFog* fog, float clientFarClip);

    /// Main thread, in a world frame: the fog state read at each call (a copy), ReadFrom the published service and the
    /// client's far clip.
    Reading Read();
}
