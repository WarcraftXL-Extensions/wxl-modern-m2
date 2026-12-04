// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Model::GetNumPrimitives: a newer model's batches of effect 0 counted.

// baseline: gen/CM2Model_GetNumPrimitives.gen.cpp 0x45e4cb8c36c06f49

#include "format/Newer.hpp"
#include "gen/Types.gen.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/CM2Model.hpp"
#include "wxl/offsets/CParticleEmitter2.hpp"
#include "wxl/offsets/CRibbonEmitter.hpp"
#include "wxl/offsets/free/A.hpp"

namespace wxl_modern_m2::native
{
    using namespace wxl_modern_m2::gen;

    namespace
    {
        namespace stock
        {
            inline const auto AsyncFileReadWait = reinterpret_cast<void(__cdecl*)(CAsyncObject *)>(::wxl::offsets::AsyncFileReadWait_);
            inline const auto CM2Model_InitializeLoaded = reinterpret_cast<int32_t(__fastcall*)(CM2Model*, void*)>(::wxl::offsets::CM2Model::InitializeLoaded);
            inline const auto CRibbonEmitter_GetNumPrimitives = reinterpret_cast<uint32_t(__fastcall*)(CRibbonEmitter*, void*)>(::wxl::offsets::CRibbonEmitter::GetNumPrimitives);
            inline const auto CParticleEmitter2_GetNumPrimitives = reinterpret_cast<uint32_t(__fastcall*)(CParticleEmitter2*, void*)>(::wxl::offsets::CParticleEmitter2::GetNumPrimitives);
        }
    }

    // CM2Model::WaitForLoad, inlined in Wow.exe: a function of its own here.
    static void __cdecl CM2Model_WaitForLoad(CM2Model* self, const char * reason)
    {
        if (self->m_shared->m_asyncObject) {
            stock::AsyncFileReadWait(self->m_shared->m_asyncObject);
        }

        if (self->m_shared->m_asyncObject) {
            stock::AsyncFileReadWait(self->m_shared->m_asyncObject);
        }

        if (self->m_flags & 0x20) {
            stock::CM2Model_InitializeLoaded(self, nullptr);
        }
    }

    // M2Array<M2Batch>::Data, inlined in Wow.exe: a function of its own here.
    static M2Batch * __cdecl M2Array_M2Batch_Data(M2Array_M2Batch* self)
    {
        using T [[maybe_unused]] = M2Batch;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2Batch>::operator[], inlined in Wow.exe: a function of its own here.
    static M2Batch & __cdecl M2Array_M2Batch_operator(M2Array_M2Batch* self, uint32_t index)
    {
        using T [[maybe_unused]] = M2Batch;
        return M2Array_M2Batch_Data(const_cast<M2Array_M2Batch*>(self))[index];
    }

    // M2Array<unsigned short>::Data, inlined in Wow.exe: a function of its own here.
    static unsigned short * __cdecl M2Array_unsigned_short_Data(M2Array_unsignedshort* self)
    {
        using T [[maybe_unused]] = unsigned short;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<unsigned short>::operator[], inlined in Wow.exe: a function of its own here.
    static unsigned short & __cdecl M2Array_unsigned_short_operator(M2Array_unsignedshort* self, uint32_t index)
    {
        using T [[maybe_unused]] = unsigned short;
        return M2Array_unsigned_short_Data(const_cast<M2Array_unsignedshort*>(self))[index];
    }

    // CM2Model::GetNumPrimitives, Wow.exe 0x00827F70 (thiscall).
    uint32_t __fastcall CM2Model_GetNumPrimitives(CM2Model* self, void* /* edx */)
    {
        if (!(self->m_fFlags & 1)) {
            CM2Model_WaitForLoad(self, nullptr);
        }

        M2ModelOptGeo* optGeo = self->m_optGeo;
        M2SkinProfile* skin = self->m_shared->m_skinData;
        uint32_t primitives = 0;
        bool optimized = optGeo != nullptr;
        uint32_t count = optimized ? optGeo->m_batchCount : skin->m_batches.m_count;

        for (uint32_t i = 0; i < count; i++) {
            M2Batch* batch;
            M2SkinSection* section;

            if (optimized) {
                batch = &self->m_optGeo->m_batches[i];
                section = &self->m_optGeo->m_skinSections[batch->m_skinSectionIndex];
            } else {
                batch = &M2Array_M2Batch_operator(&(skin->m_batches), i);
                section = &self->m_shared->m_skinSections[batch->m_skinSectionIndex];

                if (!self->m_skinSections[batch->m_skinSectionIndex]) {
                    continue;
                }
            }

            if (format::MergedLayer(*self->m_shared->m_data, batch->m_shader)) {
                continue;
            }

            float alpha = self->m_alpha;
            M2Data* data = self->m_shared->m_data;

            if (batch->m_colorIndex < data->m_colors.m_count) {
                alpha *= self->m_colors[batch->m_colorIndex].m_alphaTrack.m_currentValue;
            }

            if (batch->m_textureCount) {
                alpha *= self->m_textureWeights[M2Array_unsigned_short_operator(&(self->m_shared->m_data->m_textureWeightCombos), batch->m_textureWeightComboIndex)].m_currentValue;
            }

            if (alpha >= 0.000099999997f) {
                primitives += section->m_indexCount / 3;
            }
        }

        for (uint32_t i = 0; i < self->m_shared->m_data->m_ribbons.m_count; i++) {
            if (self->m_ribbons[i].m_visibilityTrack.m_currentValue) {
                primitives += stock::CRibbonEmitter_GetNumPrimitives(self->m_ribbonEmitters[i], nullptr);
            }
        }

        for (uint32_t i = 0; i < self->m_shared->m_data->m_particles.m_count; i++) {
            if (self->m_particles[i].m_active && self->m_effectiveAlpha >= 0.000099999997f) {
                primitives += stock::CParticleEmitter2_GetNumPrimitives(self->m_particleEmitters[i], nullptr);
            }
        }

        return primitives;
    }
}
