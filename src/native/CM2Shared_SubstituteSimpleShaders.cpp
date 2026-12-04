// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Shared::SubstituteSimpleShaders: a newer skin's shader ids kept as the file gives them.

// baseline: gen/CM2Shared_SubstituteSimpleShaders.gen.cpp 0x3646303504deee80

#include "bind/Newer.hpp"
#include "gen/Types.gen.hpp"

#include <new>
#include <typeinfo>

namespace wxl_modern_m2::native
{
    using namespace wxl_modern_m2::gen;

    namespace
    {
        namespace stock
        {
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

    // CM2Shared::SubstituteSimpleShaders, Wow.exe 0x00836980 (thiscall).
    void __fastcall CM2Shared_SubstituteSimpleShaders(CM2Shared* self, void* /* edx */)
    {
        if (bind::Newer(self)) {
            return; // its coordinate combos are empty: nothing to compute them from
        }

        for (uint32_t i = 0; i < self->m_skinData->m_batches.m_count; i++) {
            M2Batch* batch = &M2Array_M2Batch_operator(&(self->m_skinData->m_batches), i);

            if (batch->m_shader & 0x8000) {
                continue;
            }

            M2Material* material = &M2Array_M2Material_operator(&(self->m_data->m_materials), batch->m_materialIndex);

            if (!(self->m_data->m_flags & 8)) {
                uint16_t coord = M2Array_unsigned_short_operator(&(self->m_data->m_textureCoordCombos), batch->m_textureCoordComboIndex);
                uint16_t op = material->m_blendMode != 0;

                if (coord > 2) {
                    op |= 8;
                }

                batch->m_shader = op << 4;

                if (coord == 1) {
                    batch->m_shader |= 0x4000;
                }
            } else {
                uint16_t combiner = batch->m_shader;
                uint32_t ops[2] = { 0, 0 };
                batch->m_shader = 0;

                for (uint32_t j = 0; j < batch->m_textureCount; j++) {
                    uint32_t op = M2Array_unsigned_short_operator(&(self->m_data->m_textureCombinerCombos), combiner + j);

                    if (j == 0 && !material->m_blendMode) {
                        op = 0;
                    }

                    uint16_t coord = M2Array_unsigned_short_operator(&(self->m_data->m_textureCoordCombos), batch->m_textureCoordComboIndex + j);
                    ops[j] = op;

                    if (coord > 2) {
                        ops[j] = op | 8;
                    }

                    if (coord == 1 && j + 1 == batch->m_textureCount) {
                        batch->m_shader |= 0x4000;
                    }
                }

                batch->m_shader |= ops[1] | (ops[0] << 4);
            }
        }
    }
}
