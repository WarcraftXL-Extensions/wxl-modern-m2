// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Shared::SubstituteSpecializedShaders. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#include "gen/Types.gen.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/CM2Shared.hpp"

namespace wxl_modern_m2::gen
{
    namespace
    {
        namespace stock
        {
            inline const auto CM2Shared_ConvertTextureCombosToValues = reinterpret_cast<void(__fastcall*)(CM2Shared*, void*)>(::wxl::offsets::CM2Shared::ConvertTextureCombosToValues);
            inline const auto CM2Shared_ConvertTextureValuesToCombos = reinterpret_cast<void(__fastcall*)(CM2Shared*, void*)>(::wxl::offsets::CM2Shared::ConvertTextureValuesToCombos);
            inline const auto CM2Shared_AssignBatchTextureComboIndices = reinterpret_cast<void(__fastcall*)(CM2Shared*, void*)>(::wxl::offsets::CM2Shared::AssignBatchTextureComboIndices);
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

    // CM2Shared::SubstituteSpecializedShaders, Wow.exe 0x00837680 (thiscall).
    void __fastcall CM2Shared_SubstituteSpecializedShaders(CM2Shared* self, void* /* edx */)
    {
        M2SkinProfile* skinData = self->m_skinData;

        if (!skinData->m_indices.m_count) {
            return;
        }

        uint32_t layered;

        for (layered = 0; layered < skinData->m_batches.m_count; layered++) {
            if (M2Array_M2Batch_operator(&(skinData->m_batches), layered).m_materialLayer) {
                break;
            }
        }

        if (layered >= skinData->m_batches.m_count) {
            return;
        }

        int8_t state0 = 0;
        int8_t state1 = 0;

        stock::CM2Shared_ConvertTextureCombosToValues(self, nullptr);

        M2Batch* base = nullptr;
        uint32_t materialIndex = 0xFFFFFFFF;
        bool sharedMaterials = false;
        bool combined = false;

        for (uint32_t i = 0; i < self->m_skinData->m_batches.m_count; i++) {
            M2Batch* batch = &M2Array_M2Batch_operator(&(self->m_skinData->m_batches), i);

            if (batch->m_materialIndex == materialIndex) {
                sharedMaterials = true;
                continue;
            }

            uint32_t op = batch->m_shader & 7;
            M2Material* material = &M2Array_M2Material_operator(&(self->m_data->m_materials), batch->m_materialIndex);
            materialIndex = batch->m_materialIndex;

            if (!batch->m_materialLayer) {
                state0 = 0;
                state1 = 0;

                if (batch->m_textureCount && !material->m_blendMode) {
                    batch->m_shader &= 0xFF8F;
                }

                base = &M2Array_M2Batch_operator(&(self->m_skinData->m_batches), i);
            }

            switch (state0) {
                case 1:
                    if ((material->m_blendMode == 2 || material->m_blendMode == 1) && batch->m_textureCount == 1 && !((material->m_flags ^ M2Array_M2Material_operator(&(self->m_data->m_materials), base->m_materialIndex).m_flags) & 1) && batch->m_textureComboIndex == (base->m_textureComboIndex & 0xFF) && M2Array_unsigned_short_operator(&(self->m_data->m_textureWeightCombos), base->m_textureWeightComboIndex) == M2Array_unsigned_short_operator(&(self->m_data->m_textureWeightCombos), batch->m_textureWeightComboIndex)) {
                        batch->m_shader = 0x8000;
                        base->m_shader = 0x8001;
                        state0 = 3;
                        continue;
                    }

                    state0 = 0;
                    [[fallthrough]];
                case 0:
                    if (!material->m_blendMode && batch->m_textureCount == 2 && (op == 4 || op == 6)) {
                        uint16_t* coords = &M2Array_unsigned_short_operator(&(self->m_data->m_textureCoordCombos), batch->m_textureCoordComboIndex);

                        if (!coords[0] && coords[1] > 2) {
                            state0 = 1;
                        }
                    }
                    break;
                default:
                    break;
            }

            switch (state1) {
                case 0:
                    break;
                case 1:
                    if ((material->m_blendMode == 4 || material->m_blendMode == 6) && batch->m_textureCount == 1 && M2Array_unsigned_short_operator(&(self->m_data->m_textureCoordCombos), batch->m_textureCoordComboIndex) > 2 && M2Array_unsigned_short_operator(&(self->m_data->m_textureWeightCombos), base->m_textureWeightComboIndex) == M2Array_unsigned_short_operator(&(self->m_data->m_textureWeightCombos), batch->m_textureWeightComboIndex)) {
                        batch->m_shader = 0x8000;
                        combined = true;
                        base->m_shader = material->m_blendMode != 4 ? 0xE : 0x8002;
                        base->m_textureCount = 2;
                        state1 = 2;
                        base->m_textureComboIndex = static_cast<uint16_t>((base->m_textureComboIndex & 0xFF) | (batch->m_textureComboIndex << 8));
                        base->m_textureTransformComboIndex = static_cast<uint16_t>((base->m_textureTransformComboIndex & 0xFF) | (batch->m_textureTransformComboIndex << 8));
                        continue;
                    }

                    state1 = 0;
                    break;
                case 2:
                    if ((material->m_blendMode == 2 || material->m_blendMode == 1) && batch->m_textureCount == 1 && !((material->m_flags ^ M2Array_M2Material_operator(&(self->m_data->m_materials), base->m_materialIndex).m_flags) & 1) && (base->m_textureComboIndex & 0xFF) == (batch->m_textureComboIndex & 0xFF) && M2Array_unsigned_short_operator(&(self->m_data->m_textureWeightCombos), base->m_textureWeightComboIndex) == M2Array_unsigned_short_operator(&(self->m_data->m_textureWeightCombos), batch->m_textureWeightComboIndex)) {
                        batch->m_shader = 0x8000;
                        state1 = 3;
                        base->m_shader = base->m_shader == 0x8002 ? 0x8003 : 0x8001;
                        continue;
                    }

                    state1 = 0;
                    break;
                default:
                    continue;
            }

            if (!material->m_blendMode && batch->m_textureCount == 1 && !M2Array_unsigned_short_operator(&(self->m_data->m_textureCoordCombos), batch->m_textureCoordComboIndex)) {
                state1 = 1;
            }
        }

        if (combined) {
            stock::CM2Shared_ConvertTextureValuesToCombos(self, nullptr);
        }

        stock::CM2Shared_AssignBatchTextureComboIndices(self, nullptr);

        if (sharedMaterials) {
            materialIndex = 0xFFFFFFFF;

            for (uint32_t i = 0; i < self->m_skinData->m_batches.m_count; i++) {
                M2Batch* batch = &M2Array_M2Batch_operator(&(self->m_skinData->m_batches), i);

                if (batch->m_materialIndex == materialIndex) {
                    batch->m_shader = batch[-1].m_shader;
                    batch->m_textureCount = batch[-1].m_textureCount;
                    batch->m_textureComboIndex = batch[-1].m_textureComboIndex;
                    batch->m_textureTransformComboIndex = batch[-1].m_textureTransformComboIndex;
                } else {
                    materialIndex = batch->m_materialIndex;
                }
            }
        }
    }
}
