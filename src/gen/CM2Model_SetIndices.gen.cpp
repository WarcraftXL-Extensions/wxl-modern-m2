// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Model::SetIndices. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#include "gen/Types.gen.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/CGxDevice.hpp"
#include "wxl/offsets/free/G.hpp"

namespace wxl_modern_m2::gen
{
    namespace
    {
        namespace stock
        {
            inline const auto CGxDevice_PrimIndexPtr = reinterpret_cast<void(__fastcall*)(CGxDevice*, void*, CGxBuf *)>(::wxl::offsets::CGxDevice::PrimIndexPtr);
            inline auto& g_theGxDevicePtr = *reinterpret_cast<CGxDevice **>(::wxl::offsets::g_theGxDevicePtr);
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

    // M2Array<M2SkinSection>::Data, inlined in Wow.exe: a function of its own here.
    static M2SkinSection * __cdecl M2Array_M2SkinSection_Data(M2Array_M2SkinSection* self)
    {
        using T [[maybe_unused]] = M2SkinSection;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2SkinSection>::operator[], inlined in Wow.exe: a function of its own here.
    static M2SkinSection & __cdecl M2Array_M2SkinSection_operator(M2Array_M2SkinSection* self, uint32_t index)
    {
        using T [[maybe_unused]] = M2SkinSection;
        return M2Array_M2SkinSection_Data(const_cast<M2Array_M2SkinSection*>(self))[index];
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

    // CM2Model::SetIndices, Wow.exe 0x00828F90 (thiscall).
    int32_t __fastcall CM2Model_SetIndices(CM2Model* self, void* /* edx */)
    {
        CGxBuf* buf = self->m_optGeo->m_indexBuf;

        if (!buf->m_hasData || !buf->m_valid) {
            uint16_t* indices = reinterpret_cast<uint16_t*>([&](void* wxl_o) { return reinterpret_cast<char *(__fastcall*)(void*, void*, CGxBuf *)>((*reinterpret_cast<void* const* const*>(wxl_o))[54])(wxl_o, nullptr, buf); }(stock::g_theGxDevicePtr));

            if (!indices) {
                return 0;
            }

            CM2Shared* shared = self->m_shared;
            M2SkinProfile* skin = shared->m_skinData;
            uint32_t copyIndices = shared->m_cache->m_flags & 8;
            int32_t singleBone;

            if (shared->m_data->m_bones.m_count != 1 || (singleBone = 1, !(self->m_shared->m_cache->m_flags & 0x40))) {
                singleBone = 0;
            }

            for (uint32_t i = 0; i < self->m_optGeo->m_skinSectionCount; i++) {
                M2BatchRange* range = &self->m_optGeo->m_batchRanges[self->m_optGeo->m_skinSections[i].m_skinSectionId];
                uint16_t vertexBase = 0;

                for (uint32_t b = range->m_first; b <= range->m_last; b++) {
                    uint16_t sectionIndex = M2Array_M2Batch_operator(&(skin->m_batches), b).m_skinSectionIndex;

                    if (!self->m_skinSections[sectionIndex]) {
                        continue;
                    }

                    M2SkinSection* section = &M2Array_M2SkinSection_operator(&(skin->m_skinSections), sectionIndex);

                    if (copyIndices || singleBone) {
                        memcpy(indices, &M2Array_unsigned_short_operator(&(skin->m_indices), section->m_indexStart), section->m_indexCount * sizeof(uint16_t));
                    } else {
                        for (uint32_t j = 0; j < section->m_indexCount; j++) {
                            indices[j] = vertexBase + M2Array_unsigned_short_operator(&(skin->m_indices), j + section->m_indexStart) - section->m_vertexStart;
                        }
                    }

                    vertexBase += section->m_vertexCount;
                    indices += section->m_indexCount;
                }
            }

            buf = self->m_optGeo->m_indexBuf;
            [&](void* wxl_o) { return reinterpret_cast<int32_t(__fastcall*)(void*, void*, CGxBuf *, uint32_t)>((*reinterpret_cast<void* const* const*>(wxl_o))[55])(wxl_o, nullptr, buf, 0); }(stock::g_theGxDevicePtr);
            buf->m_hasData = 1;
        }

        stock::CGxDevice_PrimIndexPtr(stock::g_theGxDevicePtr, nullptr, self->m_optGeo->m_indexBuf);
        return 1;
    }
}
