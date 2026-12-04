// SPDX-License-Identifier: GPL-3.0-or-later
// The effects a model fading between two levels draws with: each of the client's effects (CShaderEffect: its fixed
// function pass, 90 vertex and 16 pixel programs) twinned once with the same vertex programs and pass and our pixel
// programs of the same combiner with the fade's test (render/Programs.hpp, programs/ModelPixel.hlsl).

#pragma once

#include "client/Types.hpp"

#include <cstdint>
#include <string>

namespace wxl_modern_m2::lod
{
    /// The fade twin of an effect, or null: an effect whose pixel program is not one of the client's combiners (or none),
    /// a device without shader model 3, or the client drawing without programs. A batch without a twin is drawn whole by
    /// one level during a fade: the entering level from half the fade on, the leaving one before.
    client::CShaderEffect* FadeTwin(client::CShaderEffect* effect);

    /// The twins freed and the programs they held given back (the last shared model with levels gone: a world left).
    void ForgetTwins();

    /// Whether fades can be drawn at all (the device runs the client's shader model 3 programs, and the client uses them).
    bool FadesDrawable();

    /// Why an effect has no twin.
    enum class TwinMiss : uint8_t
    {
        NoPixel,       ///< no pixel program (the fixed-function pass only)
        NotCombiner,   ///< its pixel program is not one of the client's combiners
        NotEmbedded,   ///< no program of ours for its combiner
        Refused,       ///< the device made none of ours
        NoEffect,      ///< the effect manager made no effect
        Count,
    };
    struct EffectCounters
    {
        uint64_t twins = 0, without = 0;
        uint64_t miss[static_cast<uint32_t>(TwinMiss::Count)] = {};
    };
    const EffectCounters& EffectCountsNow();

    /// The effects twinned and not, by the family of their pixel program ("Combiners_Opaque 12/0, ..."), for the log.
    std::string EffectsByCombiner();
}
