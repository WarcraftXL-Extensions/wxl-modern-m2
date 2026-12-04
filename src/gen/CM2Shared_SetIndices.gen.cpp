// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Shared::SetIndices. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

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
            inline const auto CGxDevice_PoolCreate = reinterpret_cast<CGxPool *(__fastcall*)(CGxDevice*, void*, EGxPoolTarget, EGxPoolUsage, int32_t, EGxPoolHintBits, const char *)>(::wxl::offsets::CGxDevice::PoolCreate);
            inline const auto CGxDevice_BufCreate = reinterpret_cast<CGxBuf *(__stdcall*)(CGxPool *, uint32_t, uint32_t, uint32_t)>(::wxl::offsets::CGxDevice::BufCreate);
            inline const auto CGxDevice_PrimIndexPtr = reinterpret_cast<void(__fastcall*)(CGxDevice*, void*, CGxBuf *)>(::wxl::offsets::CGxDevice::PrimIndexPtr);
            inline auto& g_theGxDevicePtr = *reinterpret_cast<CGxDevice **>(::wxl::offsets::g_theGxDevicePtr);
        }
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

    // CM2Shared::SetIndices, Wow.exe 0x008360A0 (thiscall).
    int32_t __fastcall CM2Shared_SetIndices(CM2Shared* self, void* /* edx */)
    {
        if (!self->m_indexPool) {
            self->m_indexPool = stock::CGxDevice_PoolCreate(stock::g_theGxDevicePtr, nullptr, GxPoolTarget_Index, GxPoolUsage_Dynamic, sizeof(uint16_t) * self->m_instances * self->m_skinData->m_indices.m_count, GxPoolHintBit_Unk1, self->m_fileNameWithoutPath);
            self->m_indexBuf = stock::CGxDevice_BufCreate(self->m_indexPool, sizeof(uint16_t), self->m_instances * self->m_skinData->m_indices.m_count, 0);

            if (!self->m_indexPool || !self->m_indexBuf) {
                return 0;
            }
        }

        if (!self->m_indexBuf->m_hasData || !self->m_indexBuf->m_valid) {
            uint16_t* indices = reinterpret_cast<uint16_t*>([&](void* wxl_o) { return reinterpret_cast<char *(__fastcall*)(void*, void*, CGxBuf *)>((*reinterpret_cast<void* const* const*>(wxl_o))[54])(wxl_o, nullptr, self->m_indexBuf); }(stock::g_theGxDevicePtr));

            if (!indices) {
                return 0;
            }

            int32_t sharedVertices = (self->m_cache->m_flags & 8) || (self->m_data->m_bones.m_count == 1 && (self->m_cache->m_flags & 0x40));
            uint32_t indexStart = 0;

            for (uint32_t i = 0; i < self->m_skinData->m_skinSections.m_count; i++) {
                M2SkinSection* section = &self->m_skinSections[i];
                uint32_t start = M2Array_M2SkinSection_operator(&(self->m_skinData->m_skinSections), i).m_indexStart;
                uint16_t offset = sharedVertices ? 0 : static_cast<uint16_t>(-section->m_vertexStart);

                for (uint32_t instance = 0; instance < self->m_instances; instance++) {
                    for (uint32_t j = 0; j < section->m_indexCount; j++) {
                        indices[j] = offset + M2Array_unsigned_short_operator(&(self->m_skinData->m_indices), start + j);
                    }

                    indices += section->m_indexCount;
                    offset += sharedVertices ? static_cast<uint16_t>(self->m_skinData->m_vertices.m_count) : section->m_vertexCount;
                }

                section->m_indexStart = static_cast<uint16_t>(indexStart);
                indexStart += self->m_instances * section->m_indexCount;
            }

            CGxBuf* buf = self->m_indexBuf;
            [&](void* wxl_o) { return reinterpret_cast<int32_t(__fastcall*)(void*, void*, CGxBuf *, uint32_t)>((*reinterpret_cast<void* const* const*>(wxl_o))[55])(wxl_o, nullptr, buf, 0); }(stock::g_theGxDevicePtr);
            buf->m_hasData = 1;
        }

        stock::CGxDevice_PrimIndexPtr(stock::g_theGxDevicePtr, nullptr, self->m_indexBuf);

        return 1;
    }
}
