// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Model_ReplaceParticleColor: three replacement colours (start, middle, end) for the particle emitters of a model
// whose record carries a given colour index. An initialized model's matching emitters get them at once through
// CParticleEmitter2::SetParticleColors, in particle order (no emitter is checked, as in the client). A model still
// loading gets the request queued as a deferred call (type 11) that CM2Model_InitializeLoaded replays once the model is
// ready; a failed allocation drops it.
//
// Records are read at their model's stride (format::ParticleAt): 0x1DC bytes for the client's models, 0x1EC for a newer
// one, whose colour index lies at 0x2A of each record.

#include "native/Natives.hpp"

#include "client/Types.hpp"
#include "format/Records.hpp"

#include "wxl/offsets/CParticleEmitter2.hpp"
#include "wxl/offsets/free/S.hpp"

#include <cstdint>
#include <cstring>

namespace wxl_modern_m2::native
{
    namespace
    {
        using namespace client;
        namespace off = ::wxl::offsets;

        constexpr uint32_t kInitialized = 0x1;       ///< CM2Model::m_fFlags: M2_INITIALIZED
        constexpr uint32_t kCallParticleColor = 11;  ///< CM2ModelCall::m_type of this request
        constexpr const char* kAllocName = ".\\M2Model.cpp";

        using AllocFn = void*(__stdcall*)(size_t size, const char* fileName, int32_t line, uint32_t flags);
        using SetColorsFn = void(__fastcall*)(CParticleEmitter2*, void*, const CImVector&, const CImVector&, const CImVector&);

        /// A colour's 32-bit image (bytes b, g, r, a).
        uint32_t Bits(const CImVector& color)
        {
            uint32_t bits;
            std::memcpy(&bits, &color, sizeof bits);
            return bits;
        }

        /// The request queued at the end of a loading model's deferred calls.
        void Defer(CM2Model* self, uint32_t id, const CImVector& color0, const CImVector& color1, const CImVector& color2)
        {
            auto* call = static_cast<CM2ModelCall*>(reinterpret_cast<AllocFn>(off::SMemAlloc)(sizeof(CM2ModelCall), kAllocName, 0, 0));
            if (!call)
                return;
            call->m_type = kCallParticleColor;
            call->m_next = nullptr;
            call->m_time = self->m_scene->m_time;
            call->m_args[0] = id;
            call->m_args[1] = Bits(color0);
            call->m_args[2] = Bits(color1);
            call->m_args[3] = Bits(color2);
            *self->m_modelCallTail = call;
            self->m_modelCallTail = &call->m_next;
        }
    }

    void __fastcall CM2Model_ReplaceParticleColor(CM2Model* self, void* /*edx*/, uint32_t id, CImVector color0, CImVector color1,
                                                  CImVector color2)
    {
        if (!(self->m_fFlags & kInitialized))
            return Defer(self, id, color0, color1, color2);
        M2Array_M2Particle& particles = self->m_shared->m_data->m_particles;
        const auto setColors = reinterpret_cast<SetColorsFn>(off::CParticleEmitter2::SetParticleColors);
        for (uint32_t i = 0; i < particles.m_count; ++i)
            if (format::ParticleAt(&particles, i).m_colorIndex == id)
                setColors(self->m_particleEmitters[i], nullptr, color0, color1, color2);
    }
}
