// SPDX-License-Identifier: GPL-3.0-or-later
// Particle budget: an emitter of one particle at a time keeps a spare slot and is never thinned by distance
// (render/particles/Particles.hpp).

#include "render/particles/Budget.hpp"
#include "render/particles/Particles.hpp"

#include "wxl/Hook.hpp"
#include "wxl/offsets/CParticleEmitter2.hpp"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace wxl_modern_m2::render::particles
{
    namespace
    {
        namespace off = ::wxl::offsets;
        namespace fields = off::CParticleEmitter2::fields;

        /// CParticleEmitter2's flag that skips the emission rate's distance scaling.
        constexpr uint32_t kIgnoreDistance = 0x400000;

        wxl::Hook<off::CParticleEmitter2::SyncFn> g_sync;

        template <class T>
        T Field(const void* emitter, size_t at)
        {
            T value;
            std::memcpy(&value, static_cast<const uint8_t*>(emitter) + at, sizeof value);
            return value;
        }

        /// Particles the emitter expects alive at once: emission rate times lifetime, variations included.
        float ExpectedLive(const void* emitter)
        {
            return (Field<float>(emitter, fields::m_params_m_emissionRate) + Field<float>(emitter, fields::m_params_m_emissionRateVariation)) *
                   (Field<float>(emitter, fields::m_params_m_life) + Field<float>(emitter, fields::m_params_m_lifeVariation));
        }

        /// Raises the emitter's pool to `pool` (the client never shrinks one) and lifts the falloff off it when its
        /// deepest cut would leave it under one particle.
        void ApplyBudget(void* emitter, uint32_t pool)
        {
            reinterpret_cast<off::CParticleEmitter2::SyncAllocationFn>(off::CParticleEmitter2::SyncAllocation)(emitter, nullptr, pool);
            if (!budget::LiftsFalloff(ExpectedLive(emitter)))
                return;
            auto* flags = reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(emitter) + fields::m_flags);
            *flags |= kIgnoreDistance;
        }

        void __fastcall hkSync(void* emitter, void* edx)
        {
            g_sync(emitter, edx);

            const uint32_t pool = budget::WantedPool(ExpectedLive(emitter));
            ApplyBudget(emitter, pool);

            const auto children = Field<uint32_t>(emitter, fields::m_childEmitterCount);
            for (uint32_t i = 0; i < children; ++i)
            {
                void* child = Field<void*>(emitter, fields::m_childEmitters + i * sizeof(void*));
                if (child)
                    ApplyBudget(child, budget::ChildPool(budget::WantedPool(ExpectedLive(child)), pool));
            }
        }
    }

    bool InstallEmitterBudget() { return g_sync.Attach("CParticleEmitter2::Sync (budget)", off::CParticleEmitter2::Sync, &hkSync); }
}
