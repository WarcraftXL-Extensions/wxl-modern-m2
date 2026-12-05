// SPDX-License-Identifier: GPL-3.0-or-later
// The particle budget's arithmetic (render/particles/EmitterBudget.cpp): pools rounded up, and when an emitter escapes
// the distance falloff.

#pragma once

#include <cmath>
#include <cstdint>

namespace wxl_modern_m2::render::particles::budget
{
    /// A relay needs two slots: one fading out while its replacement fades in.
    inline constexpr uint32_t kMinPool = 2;
    /// Below one expected particle there is nothing left to thin.
    inline constexpr float kMinLive = 1.0f;

    // CParticleEmitter2's own constants: the pool headroom and ceiling Sync applies, and the emission rate's distance
    // floor.
    inline constexpr float kPoolHeadroom = 1.15f;
    inline constexpr uint32_t kPoolCeiling = 0x1000;
    inline constexpr float kRateFloor = 0.25f;

    /// The pool for `expectedLive` particles alive at once (rate times lifetime), with the client's headroom rounded up
    /// instead of to nearest, never under kMinPool. A NaN asks for kMinPool.
    inline uint32_t WantedPool(float expectedLive)
    {
        const float wanted = expectedLive * kPoolHeadroom;
        if (!(wanted > 0.0f))
            return kMinPool;
        if (wanted >= static_cast<float>(kPoolCeiling))
            return kPoolCeiling;
        const auto slots = static_cast<uint32_t>(std::ceil(wanted));
        return slots < kMinPool ? kMinPool : slots;
    }

    /// A child emitter's pool: its own size times its parent's, under the shared ceiling.
    constexpr uint32_t ChildPool(uint32_t childWanted, uint32_t parentPool)
    {
        const uint64_t want = static_cast<uint64_t>(childWanted) * parentPool;
        return want > kPoolCeiling ? kPoolCeiling : static_cast<uint32_t>(want);
    }

    /// True when the falloff's deepest cut would leave the emitter under one particle (or for a NaN).
    constexpr bool LiftsFalloff(float expectedLive) { return !(expectedLive * kRateFloor >= kMinLive); }
}
