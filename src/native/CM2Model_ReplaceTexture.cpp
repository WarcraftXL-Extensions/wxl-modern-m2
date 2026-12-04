// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Model::ReplaceTexture: particles at their model's stride.

// baseline: gen/CM2Model_ReplaceTexture.gen.cpp 0x3e4dd4a590ccb1fa

#include "format/Records.hpp"
#include "gen/Types.gen.hpp"
#include "native/Records.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/CParticleEmitter2.hpp"
#include "wxl/offsets/CRibbonEmitter.hpp"
#include "wxl/offsets/free/H.hpp"
#include "wxl/offsets/free/S.hpp"
#include "wxl/offsets/free/T.hpp"

namespace wxl_modern_m2::native
{
    using namespace wxl_modern_m2::gen;

    namespace
    {
        namespace stock
        {
            inline const auto SMemAlloc = reinterpret_cast<void *(__stdcall*)(size_t, const char *, int32_t, uint32_t)>(::wxl::offsets::SMemAlloc);
            inline const auto HandleDuplicate = reinterpret_cast<HOBJECT__ *(__cdecl*)(HOBJECT__ *)>(::wxl::offsets::HandleDuplicate);
            inline const auto HandleClose = reinterpret_cast<void(__cdecl*)(HOBJECT__ *)>(::wxl::offsets::HandleClose);
            inline const auto TextureGetGxTex = reinterpret_cast<CGxTex *(__cdecl*)(CTexture *, int32_t, CStatus *)>(::wxl::offsets::TextureGetGxTex);
            inline const auto CRibbonEmitter_ReplaceTexture = reinterpret_cast<int32_t(__fastcall*)(CRibbonEmitter*, void*, uint32_t, CTexture *)>(::wxl::offsets::CRibbonEmitter::ReplaceTexture);
            inline const auto CParticleEmitter2_SetTexture = reinterpret_cast<void(__fastcall*)(CParticleEmitter2*, void*, CTexture *)>(::wxl::offsets::CParticleEmitter2::SetTexture);
        }
    }

    // operator new, inlined in Wow.exe: a function of its own here.
    static void * __cdecl operator_new(size_t bytes, const char * filename, int32_t linenumber)
    {
        return stock::SMemAlloc(bytes, filename, linenumber, 0);
    }

    // CM2ModelCall::CM2ModelCall, inlined in Wow.exe: a function of its own here.
    static void __cdecl CM2ModelCall_ctor(CM2ModelCall* self)
    {
        self->m_type = 0xFFFFFFFF;
    }

    // M2Array<M2Texture>::Data, inlined in Wow.exe: a function of its own here.
    static M2Texture * __cdecl M2Array_M2Texture_Data(M2Array_M2Texture* self)
    {
        using T [[maybe_unused]] = M2Texture;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2Texture>::operator[], inlined in Wow.exe: a function of its own here.
    static M2Texture & __cdecl M2Array_M2Texture_operator(M2Array_M2Texture* self, uint32_t index)
    {
        using T [[maybe_unused]] = M2Texture;
        return M2Array_M2Texture_Data(const_cast<M2Array_M2Texture*>(self))[index];
    }

    // M2Array<M2Particle>::Data, inlined in Wow.exe: a function of its own here.
    static M2Particle * __cdecl M2Array_M2Particle_Data(M2Array_M2Particle* self)
    {
        using T [[maybe_unused]] = M2Particle;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2Particle>::operator[], inlined in Wow.exe: a function of its own here.
    static M2Particle & __cdecl M2Array_M2Particle_operator(M2Array_M2Particle* self, uint32_t index)
    {
        return format::ParticleAt(self, index); // at the model's stride
    }

    // CM2Model::ReplaceTexture, Wow.exe 0x00825260 (thiscall).
    void __fastcall CM2Model_ReplaceTexture(CM2Model* self, void* /* edx */, uint32_t type, CTexture * texture)
    {
        if (!(self->m_fFlags & 1)) {
            CM2ModelCall* call = [&]() -> CM2ModelCall* { void* wxl_m = operator_new(sizeof(CM2ModelCall), ".\\M2Model.cpp", 0); return wxl_m ? (CM2ModelCall_ctor(static_cast<CM2ModelCall*>(wxl_m)), static_cast<CM2ModelCall*>(wxl_m)) : nullptr; }();

            if (call) {
                call->m_type = 0;
                call->m_next = nullptr;
                call->m_time = self->m_scene->m_time;
                call->m_args[0] = type;
                call->m_args[1] = texture ? reinterpret_cast<uintptr_t>(stock::HandleDuplicate(reinterpret_cast<HOBJECT__ *>(texture))) : 0;
                *self->m_modelCallTail = call;
                self->m_modelCallTail = &call->m_next;
            }

            return;
        }

        M2Data* data = self->m_shared->m_data;

        for (uint32_t i = 0; i < data->m_textures.m_count; i++) {
            if (M2Array_M2Texture_operator(&(data->m_textures), i).m_type != type) {
                continue;
            }

            if (self->m_textures[i]) {
                stock::HandleClose(reinterpret_cast<HOBJECT__ *>(self->m_textures[i]));
            }

            if (texture) {
                self->m_textures[i] = reinterpret_cast<CTexture*>(stock::HandleDuplicate(reinterpret_cast<HOBJECT__ *>(texture)));

                if (!stock::TextureGetGxTex(self->m_textures[i], 0, nullptr)) {
                    self->m_fFlags &= ~2u;
                }
            } else {
                self->m_textures[i] = nullptr;
            }
        }

        for (uint32_t i = 0; i < data->m_ribbons.m_count; i++) {
            stock::CRibbonEmitter_ReplaceTexture(self->m_ribbonEmitters[i], nullptr, type, texture);
        }

        for (uint32_t i = 0; i < data->m_particles.m_count; i++) {
            if (M2Array_M2Texture_operator(&(data->m_textures), ParticleTexture(self->m_shared, M2Array_M2Particle_operator(&(data->m_particles), i))).m_type == type) {
                stock::CParticleEmitter2_SetTexture(self->m_particleEmitters[i], nullptr, texture);
            }
        }

        self->m_fFlags &= ~0x10u;
    }
}
