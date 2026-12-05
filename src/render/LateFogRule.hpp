// SPDX-License-Identifier: GPL-3.0-or-later
// The late fog's rule, device-free (render/LateFog.hpp): what a model batch drawn after the newer fog's pass is given from
// the scene's fog state (wxl.scene.fog) in place of the client's fog. The row and the colour are the state's own; no
// constant of the retail fog is held here.

#pragma once

#include "wxl/SceneFog.hpp"

#include <cmath>
#include <cstdint>
#include <cstring>

namespace wxl_modern_m2::render::latefog
{
    /// The client's fog mode that fogs toward the lighting's colour (CM2SceneRender::SetupLighting, Wow.exe 0x0081FB10:
    /// the mode s_fogModes gives the opaque and alpha blends); the others fog toward black, white or grey, and 0 not at all.
    inline constexpr uint32_t kFogLightingColour = 1;

    /// What a batch is given from the state.
    struct Late
    {
        bool row = false;     ///< `ramp` is the fog row the batch's vertex program reads (c30) in place of the client's
        float ramp[4] = {};
        bool colour = false;  ///< `rgb` is the colour the batch fogs toward in place of the lighting's
        float rgb[3] = {};
    };

    /// The state of the current frame from `fog` (null: the service is absent); without the service, a neutral state: every
    /// member 0 but structSize (not active, nothing valid).
    inline WXL_SceneFogState StateOf(const wxl::SceneFog* fog)
    {
        if (fog && fog->Table() && fog->Table()->GetState)
            return fog->State();
        WXL_SceneFogState none;
        std::memset(&none, 0, sizeof none);
        none.structSize = sizeof none;
        return none;
    }

    /// A batch the client fogs with `fogMode` (0: unfogged) given `state`: the state's ramp row when it is valid (the fog
    /// active, rampValid) and its numbers are finite with a positive exponent; the state's colour as well when the batch
    /// fogs toward the lighting's colour and colourValid, each channel clamped to 0..1. Nothing for an unfogged batch: the
    /// client's choice not to fog it stands.
    inline Late LateOf(const WXL_SceneFogState& state, uint32_t fogMode)
    {
        Late late;
        if (!fogMode || !state.active || !state.rampValid)
            return late;
        for (const float v : state.rampRow)
            if (!std::isfinite(v))
                return late;
        if (!(state.rampRow[2] > 0.0f))
            return late;
        for (uint32_t k = 0; k < 4; ++k)
            late.ramp[k] = state.rampRow[k];
        late.row = true;
        if (fogMode != kFogLightingColour || !state.colourValid)
            return late;
        for (uint32_t k = 0; k < 3; ++k) {
            const float v = state.colour[k];
            if (!std::isfinite(v))
                return late;
            late.rgb[k] = v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v;
        }
        late.colour = true;
        return late;
    }

    /// A colour (0..1 each, r g b) as the client hands a fog colour to CShaderEffect::SetFogParams: a CImVector, bytes b,
    /// g, r, a in memory (0xAARRGGBB as a number), each channel rounded to the nearest of 255 steps, alpha 255.
    inline uint32_t PackColour(const float (&rgb)[3])
    {
        uint32_t packed = 0xFF000000u;
        for (uint32_t k = 0; k < 3; ++k) {
            const float v = rgb[k] < 0.0f ? 0.0f : rgb[k] > 1.0f ? 1.0f : rgb[k];
            packed |= static_cast<uint32_t>(v * 255.0f + 0.5f) << (16 - 8 * k);
        }
        return packed;
    }
}
