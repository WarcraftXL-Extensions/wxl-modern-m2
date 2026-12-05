// SPDX-License-Identifier: GPL-3.0-or-later
// The far clip and the scene's view fog, read for the levels' fog rule.

#include "lod/ViewFog.hpp"

#include "wxl/SceneFog.hpp"
#include "wxl/Service.hpp"
#include "wxl/offsets/World.hpp"

#include <cmath>

namespace wxl_modern_m2::lod::viewfog
{
    namespace
    {
        wxl::Service<wxl::SceneFog> g_fog;

        /// The far clip as the client holds it, 0 when it holds nothing sensible.
        float ClientFarClip()
        {
            const float f = *reinterpret_cast<const float*>(::wxl::offsets::World::s_farClip);
            return f > 1.0f && f < 100000.0f ? f : 0.0f;
        }
    }

    Reading ReadFrom(const wxl::SceneFog* fog, float clientFarClip)
    {
        Reading r;
        if (fog && fog->Table()) {
            const WXL_SceneFogState state = fog->State();
            // viewFogStart is valid when viewDistance is above 0: a number from 0 up to the distance.
            if (state.viewDistance > 0.0f && std::isfinite(state.viewDistance) && std::isfinite(state.viewFogStart) &&
                state.viewFogStart > 0.0f && state.viewFogStart <= state.viewDistance) {
                r.farClip = state.viewDistance;
                r.start = state.viewFogStart;
                r.fromScene = true;
                return r;
            }
        }
        r.farClip = clientFarClip;
        r.start = r.farClip * kFallbackShare;
        return r;
    }

    Reading Read() { return ReadFrom(g_fog.Get(), ClientFarClip()); }
}
