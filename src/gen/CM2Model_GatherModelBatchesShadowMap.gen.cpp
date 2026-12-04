// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Model::GatherModelBatchesShadowMap. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#include "gen/Types.gen.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/CM2Model.hpp"
#include "wxl/offsets/CModelBatchList.hpp"

namespace wxl_modern_m2::gen
{
    namespace
    {
        namespace stock
        {
            inline const auto CM2Model_InitializeLoaded = reinterpret_cast<int32_t(__fastcall*)(CM2Model*, void*)>(::wxl::offsets::CM2Model::InitializeLoaded);
            inline const auto CM2Model_AnimateSM = reinterpret_cast<void(__fastcall*)(CM2Model*, void*)>(::wxl::offsets::CM2Model::AnimateSM);
            inline const auto CModelBatchList_Add = reinterpret_cast<void(__fastcall*)(CModelBatchList*, void*, CM2Model *, uint32_t)>(::wxl::offsets::CModelBatchList::Add);
            inline const auto CM2Model_GatherModelBatchesShadowMap = reinterpret_cast<void(__fastcall*)(CM2Model*, void*, CModelBatchList &, CModelBatchList &)>(::wxl::offsets::CM2Model::GatherModelBatchesShadowMap);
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

    // M2Array<M2Material>::Data, inlined in Wow.exe: a function of its own here.
    static M2Material * __cdecl M2Array_M2Material_Data(M2Array_M2Material* self)
    {
        using T [[maybe_unused]] = M2Material;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2Material>::operator[], inlined in Wow.exe: a function of its own here.
    static M2Material & __cdecl M2Array_M2Material_operator(M2Array_M2Material* self, uint32_t index)
    {
        using T [[maybe_unused]] = M2Material;
        return M2Array_M2Material_Data(const_cast<M2Array_M2Material*>(self))[index];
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

    // CM2Model::GatherModelBatchesShadowMap, Wow.exe 0x00834660 (thiscall).
    void __fastcall CM2Model_GatherModelBatchesShadowMap(CM2Model* self, void* /* edx */, CModelBatchList & untextured, CModelBatchList & textured)
    {
        if (!(self->m_fFlags & 1)) {
            if (!(self->m_flags & 0x20)) {
                return;
            }

            uint32_t sharedFlags = self->m_shared->m_flags;

            if (!(sharedFlags & 1) || !(sharedFlags & 2)) {
                return;
            }

            stock::CM2Model_InitializeLoaded(self, nullptr);
        }

        stock::CM2Model_AnimateSM(self, nullptr);

        M2SkinProfile* skin = self->m_shared->m_skinData;
        bool optimized = self->m_optGeo != nullptr;
        uint32_t count = optimized ? self->m_optGeo->m_batchCount : skin->m_batches.m_count;

        for (uint32_t i = 0; i < count; i++) {
            M2Batch* batch;

            if (optimized) {
                batch = &self->m_optGeo->m_batches[i];
            } else {
                batch = &M2Array_M2Batch_operator(&(skin->m_batches), i);

                if (!self->m_skinSections[batch->m_skinSectionIndex]) {
                    continue;
                }
            }

            if (batch->m_shader == 0x8000 || (batch->m_flags & 4) || batch->m_materialLayer) {
                continue;
            }

            M2Data* data = self->m_shared->m_data;
            M2Material* material = &M2Array_M2Material_operator(&(data->m_materials), batch->m_materialIndex);

            if ((material->m_flags & 0x40) || (!(material->m_flags & 0x80) && material->m_blendMode > 1)) {
                continue;
            }

            float alpha = self->m_alpha;

            if (batch->m_colorIndex < data->m_colors.m_count) {
                alpha *= self->m_colors[batch->m_colorIndex].m_alphaTrack.m_currentValue;
            }

            if (batch->m_textureCount) {
                alpha *= self->m_textureWeights[M2Array_unsigned_short_operator(&(data->m_textureWeightCombos), batch->m_textureWeightComboIndex)].m_currentValue;
            }

            if (alpha >= 0.55000001f) {
                stock::CModelBatchList_Add(&((material->m_blendMode ? textured : untextured)), nullptr, self, i);
            }
        }

        for (CM2Model* child = self->m_attachList; child; child = child->m_attachNext) {
            stock::CM2Model_GatherModelBatchesShadowMap(child, nullptr, untextured, textured);
        }
    }
}
