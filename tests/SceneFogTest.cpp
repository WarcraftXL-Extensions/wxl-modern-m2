// SPDX-License-Identifier: GPL-3.0-or-later
// The scene's fog state read without the client, on a made-up wxl.scene.fog: where the view's fog starts for the levels
// (lod/ViewFog.hpp) and what a late batch is given (render/LateFogRule.hpp), with the service present, absent, giving a
// neutral state, and as a table older than the state's members.

#include "Check.hpp"

#include "lod/ViewFog.hpp"
#include "render/LateFogRule.hpp"

#include "wxl/SceneFog.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstring>

using namespace wxl_modern_m2;

namespace
{
    /// The made-up service: it hands back `g_given`, up to `g_written` bytes of it (a provider older than the state's
    /// members writes fewer).
    WXL_SceneFogState g_given;
    uint32_t g_written = sizeof(WXL_SceneFogState);
    uint32_t g_calls = 0;

    uint32_t __cdecl GetState(WXL_SceneFogState* out)
    {
        ++g_calls;
        if (!out)
            return 0;
        const uint32_t size = std::min(out->structSize, g_written);
        std::memcpy(out, &g_given, size);
        out->structSize = size;
        return out->active;
    }

    WXL_SceneFogApi g_api;

    /// A neutral state given (every member 0: not active, nothing valid), written whole.
    void Neutral()
    {
        std::memset(&g_given, 0, sizeof g_given);
        g_given.structSize = sizeof g_given;
        g_written = sizeof g_given;
        g_api = WXL_SceneFogApi{};
        g_api.structSize = sizeof g_api;
        g_api.apiVersion = WXL_SCENE_FOG_API_VERSION;
        g_api.GetState = &GetState;
    }

    /// A retail fog that is the world's: 300 yards opaque, a ramp of order 64, a view fog from 490 to 700 yards.
    void Active()
    {
        Neutral();
        g_given.active = 1;
        g_given.frame = 42;
        g_given.paramsId = 7;
        g_given.opaqueDistance = 300.0f;
        g_given.density = std::log(20.0f) / 300.0f;
        g_given.farClip = 700.0f;
        g_given.viewDistance = 700.0f;
        g_given.viewFogStart = 490.0f;
        g_given.viewFogEnd = 700.0f;
        g_given.colourValid = 1;
        g_given.colour[0] = 0.25f, g_given.colour[1] = 0.5f, g_given.colour[2] = 1.0f;
        g_given.rampValid = 1;
        g_given.rampRow[0] = -g_given.density / 64.0f, g_given.rampRow[1] = 1.0f, g_given.rampRow[2] = 64.0f, g_given.rampRow[3] = 0.0f;
    }

    void ViewFog()
    {
        const wxl::SceneFog fog(&g_api);

        // Absent: the far clip x 0.7, none without a far clip.
        lod::viewfog::Reading r = lod::viewfog::ReadFrom(nullptr, 1000.0f);
        CHECK(!r.fromScene && r.farClip == 1000.0f && std::fabs(r.start - 1000.0f * lod::viewfog::kFallbackShare) < 1e-3f);
        r = lod::viewfog::ReadFrom(nullptr, 0.0f);
        CHECK(!r.fromScene && r.farClip == 0.0f && r.start == 0.0f);

        // Present: the scene's view distance and fog start, whatever the client's far clip.
        Active();
        g_calls = 0;
        r = lod::viewfog::ReadFrom(&fog, 1000.0f);
        CHECK(g_calls == 1);
        CHECK(r.fromScene && r.farClip == 700.0f && r.start == 490.0f);
        // The view fog is valid with a view distance, whether or not the fog is active.
        g_given.active = 0, g_given.rampValid = 0, g_given.colourValid = 0;
        r = lod::viewfog::ReadFrom(&fog, 1000.0f);
        CHECK(r.fromScene && r.start == 490.0f);

        // Neutral: nothing from the scene, the far clip x 0.7.
        Neutral();
        r = lod::viewfog::ReadFrom(&fog, 800.0f);
        CHECK(!r.fromScene && r.farClip == 800.0f && std::fabs(r.start - 560.0f) < 1e-3f);

        // A start past the distance, a start of 0, a number that is none: refused.
        Active();
        g_given.viewFogStart = 701.0f;
        CHECK(!lod::viewfog::ReadFrom(&fog, 800.0f).fromScene);
        g_given.viewFogStart = 0.0f;
        CHECK(!lod::viewfog::ReadFrom(&fog, 800.0f).fromScene);
        g_given.viewFogStart = std::nanf("");
        CHECK(!lod::viewfog::ReadFrom(&fog, 800.0f).fromScene);
        g_given.viewFogStart = 490.0f, g_given.viewDistance = INFINITY;
        CHECK(!lod::viewfog::ReadFrom(&fog, 800.0f).fromScene);
    }

    void LateFog()
    {
        using namespace render::latefog;
        const wxl::SceneFog fog(&g_api);

        // Absent: a neutral state, nothing given to any batch.
        WXL_SceneFogState state = StateOf(nullptr);
        CHECK(state.structSize == sizeof state && !state.active && !state.rampValid && !state.colourValid);
        for (uint32_t mode = 0; mode <= 4; ++mode) {
            const Late late = LateOf(state, mode);
            CHECK(!late.row && !late.colour);
        }

        // Present: the state's row untouched for every fogged batch, its colour for those fogged toward the lighting's.
        Active();
        state = StateOf(&fog);
        CHECK(state.active && state.frame == 42 && state.paramsId == 7);
        Late late = LateOf(state, kFogLightingColour);
        CHECK(late.row && std::equal(late.ramp, late.ramp + 4, g_given.rampRow));
        CHECK(late.colour && late.rgb[0] == 0.25f && late.rgb[1] == 0.5f && late.rgb[2] == 1.0f);
        for (uint32_t mode = 2; mode <= 4; ++mode) {
            late = LateOf(state, mode);
            CHECK(late.row && !late.colour && std::equal(late.ramp, late.ramp + 4, g_given.rampRow));
        }
        late = LateOf(state, 0);
        CHECK(!late.row && !late.colour);

        // The row without the colour when the colour is not this frame's.
        g_given.colourValid = 0;
        late = LateOf(StateOf(&fog), kFogLightingColour);
        CHECK(late.row && !late.colour);

        // Neutral: nothing given.
        Neutral();
        late = LateOf(StateOf(&fog), kFogLightingColour);
        CHECK(!late.row && !late.colour);

        // Not the world's fog, a ramp not valid, a ramp that is no number or has no exponent: the client's fog stays.
        Active();
        g_given.active = 0;
        CHECK(!LateOf(StateOf(&fog), kFogLightingColour).row);
        Active();
        g_given.rampValid = 0;
        CHECK(!LateOf(StateOf(&fog), kFogLightingColour).row);
        Active();
        g_given.rampRow[0] = std::nanf("");
        CHECK(!LateOf(StateOf(&fog), kFogLightingColour).row);
        Active();
        g_given.rampRow[2] = 0.0f;
        CHECK(!LateOf(StateOf(&fog), kFogLightingColour).row);

        // A colour out of 0..1 clamped; one that is no number: the row alone.
        Active();
        g_given.colour[0] = -1.0f, g_given.colour[2] = 3.0f;
        late = LateOf(StateOf(&fog), kFogLightingColour);
        CHECK(late.colour && late.rgb[0] == 0.0f && late.rgb[2] == 1.0f);
        g_given.colour[1] = INFINITY;
        late = LateOf(StateOf(&fog), kFogLightingColour);
        CHECK(late.row && !late.colour);

        // A provider older than the ramp's members writes up to them only: the rest reads 0, nothing given.
        Active();
        g_written = static_cast<uint32_t>(offsetof(WXL_SceneFogState, colourValid));
        state = StateOf(&fog);
        CHECK(state.structSize == g_written && state.active && !state.rampValid && !state.colourValid);
        CHECK(!LateOf(state, kFogLightingColour).row);
        // ... while the view fog, written before them, is read.
        CHECK(lod::viewfog::ReadFrom(&fog, 800.0f).fromScene);
    }

    void Colours()
    {
        using namespace render::latefog;
        // The client's CImVector: 0xAARRGGBB, each channel rounded, alpha 255.
        CHECK(PackColour({1.0f, 0.5f, 0.0f}) == 0xFFFF8000u);
        CHECK(PackColour({0.0f, 0.0f, 0.0f}) == 0xFF000000u);
        CHECK(PackColour({1.0f, 1.0f, 1.0f}) == 0xFFFFFFFFu);
        CHECK(PackColour({0.25f, 0.75f, 0.002f}) == 0xFF40BF01u);
        CHECK(PackColour({-1.0f, 2.0f, 0.5f}) == 0xFF00FF80u);
    }
}

int main()
{
    ViewFog();
    LateFog();
    Colours();
    std::printf("%s\n", g_failures ? "FAILED" : "ok");
    return g_failures ? 1 : 0;
}
