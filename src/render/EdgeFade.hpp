// SPDX-License-Identifier: GPL-3.0-or-later
// A newer model's edge-fade effects: which programs draw them, and the fade's numbers read from the EDGF chunk.

#pragma once

#include "render/Programs.hpp"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <span>

namespace wxl_modern_m2::render::edgefade
{
    /// The programs of an edge-fade effect (retail 19, 21, 25 and 33): our vertex program, which scales the batch's
    /// alpha by the fade, and the client's own pixel program of the same blend. The depth fade of the retail effects
    /// 19 and 25 (their pixel program reads the scene's depth) is not drawn: the client has no depth texture, so
    /// they fade at the edges alone.
    struct EdgeEffect
    {
        programs::EdgeFade vertex;
        const char*        pixel;
    };
    inline bool EdgeEffectFor(uint32_t effect, EdgeEffect& out)
    {
        switch (effect)
        {
        case 19: out = {programs::EdgeFade::T1, "Combiners_Mod"}; return true;
        case 21: out = {programs::EdgeFade::T1_T2, "Combiners_Mod_Mod"}; return true;
        case 25: out = {programs::EdgeFade::T1_Env, "Combiners_Mod"}; return true;
        case 33: out = {programs::EdgeFade::T1_T2, "Combiners_Mod_Mod2x"}; return true;
        default: return false;
        }
    }

    /// An EDGF record's size: three floats the fade reads (the dot product of full opacity, the one it starts at, the
    /// exponent) and three it does not.
    inline constexpr uint32_t kEdgeFadeRecord = 0x18;

    /// What the vertex program reads (its EdgeFade constant): x the dot product |N.V| the fade starts at, y one over
    /// the span from there to full opacity, z the exponent, w 1 for a fade, 0 for none.
    struct EdgeFadeParams
    {
        float start = 0, span = 0, exponent = 1, enabled = 0;
    };

    /// The fade of an edge-fade batch with no EDGF record of its own (its second flags without 0x8: the models made
    /// before the chunk, fog volumes, smoke and light shafts among them). Retail's vertex program fades every batch
    /// of these effects (vertex/diffuse_edgefade_t1_t2.bls of 12.1.7: pow(saturate((min(|N.V|, 1) - start) /
    /// (full - start)), exponent), no switch), so such a batch fades too: by the older programs' curve
    /// saturate(2.7 d^2 - 0.4) (from an older shader, not read here), written as the record
    /// retail gives most of its EDGF fades (27 of the deployment's records): full 0.72, start 0.385, exponent 1.22.
    /// The curve's ends are those two numbers (2.7 d^2 - 0.4 is 0 at d = sqrt(0.4 / 2.7) = 0.3849 and 1 at
    /// sqrt(1.4 / 2.7) = 0.7201), and the two stay within 0.013 of each other between.
    inline constexpr EdgeFadeParams kLegacyEdgeFade{0.385f, 1.0f / (0.72f - 0.385f), 1.22f, 1.0f};

    /// The record of a chunk a batch takes: the `index`-th, the last when the batch is past them; none (no fade) for an
    /// empty chunk or a record that is not a ramp.
    inline EdgeFadeParams EdgeFadeOf(std::span<const uint8_t> chunk, uint32_t index)
    {
        const uint32_t count = static_cast<uint32_t>(chunk.size() / kEdgeFadeRecord);
        if (!count)
            return {};
        float record[3];
        std::memcpy(record, chunk.data() + kEdgeFadeRecord * (index < count ? index : count - 1), sizeof record);
        const float full = record[0], start = record[1], exponent = record[2];
        if (!std::isfinite(full) || !std::isfinite(start) || !std::isfinite(exponent) || full <= start || exponent <= 0.0f)
            return {};
        return {start, 1.0f / (full - start), exponent, 1.0f};
    }
}
