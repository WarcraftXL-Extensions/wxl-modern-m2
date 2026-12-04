// SPDX-License-Identifier: GPL-3.0-or-later
// Where the end of the view's fog starts, for the levels' fog rule (LodDistanceMode 1): the far clip in use
// (World::s_farClip) times wxl-modern-adt's RetailViewFogStart, the share of the far clip its ramp starts at (the ramp
// is opaque at the far clip). The same file in wxl-modern-m2 and wxl-modern-wmo, to the letter but the namespace.

#pragma once

namespace wxl_modern_m2::lod::viewfog
{
    struct Reading
    {
        float farClip = 0.0f;   ///< World::s_farClip (Wow.exe 0x00CD7748), yards; 0 when it holds nothing sensible
        float share = 0.7f;     ///< where the fog starts, a share of the far clip
        bool fromAdt = false;   ///< `share` read from wxl-modern-adt's settings (else 0.7, assumed to be its default)
        float start = 0.0f;     ///< farClip x share: yards; 0 without a far clip
    };

    /// Main thread: the far clip read at each call, wxl-modern-adt's settings (RetailViewFog, RetailViewFogStart) once in
    /// 64 calls (its ramp off: the fog starts at the far clip).
    Reading Read();
}
