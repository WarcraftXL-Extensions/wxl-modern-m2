// SPDX-License-Identifier: GPL-3.0-or-later
// Particle z source: 255, the source content's "no point source", read as the 0 the client expects
// (render/particles/Particles.hpp).

#include "render/particles/Particles.hpp"

#include "wxl/Hook.hpp"
#include "wxl/offsets/CParticleEmitter2.hpp"

namespace wxl_modern_m2::render::particles
{
    namespace
    {
        namespace off = ::wxl::offsets;

        constexpr float kSourceNoPointSource = 255.0f;
        constexpr float kTargetNoPointSource = 0.0f;

        wxl::Hook<off::CParticleEmitter2::SetZsourceFn> g_setZsource;

        void __fastcall hkSetZsource(void* emitter, void* edx, float zSource)
        {
            if (zSource == kSourceNoPointSource)
                zSource = kTargetNoPointSource;
            g_setZsource(emitter, edx, zSource);
        }
    }

    bool InstallZSource()
    {
        return g_setZsource.Attach("CParticleEmitter2::SetZsource (z source)", off::CParticleEmitter2::SetZsource, &hkSetZsource);
    }
}
