// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Shared::SetVertices. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#include "gen/Types.gen.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/CGxDevice.hpp"
#include "wxl/offsets/CShaderEffect.hpp"
#include "wxl/offsets/free/G.hpp"

namespace wxl_modern_m2::gen
{
    namespace
    {
        namespace stock
        {
            inline const auto CGxDevice_PoolCreate = reinterpret_cast<CGxPool *(__fastcall*)(CGxDevice*, void*, EGxPoolTarget, EGxPoolUsage, int32_t, EGxPoolHintBits, const char *)>(::wxl::offsets::CGxDevice::PoolCreate);
            inline const auto CGxDevice_BufCreate = reinterpret_cast<CGxBuf *(__stdcall*)(CGxPool *, uint32_t, uint32_t, uint32_t)>(::wxl::offsets::CGxDevice::BufCreate);
            inline const auto GxPrimVertexPtr = reinterpret_cast<void(__cdecl*)(CGxBuf *, EGxVertexBufferFormat)>(::wxl::offsets::GxPrimVertexPtr);
            inline auto& g_theGxDevicePtr = *reinterpret_cast<CGxDevice **>(::wxl::offsets::g_theGxDevicePtr);
            inline auto& CShaderEffect_s_enableShaders = *reinterpret_cast<int32_t*>(::wxl::offsets::CShaderEffect::s_enableShaders);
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

    // M2Array<M2Vertex>::Data, inlined in Wow.exe: a function of its own here.
    static M2Vertex * __cdecl M2Array_M2Vertex_Data(M2Array_M2Vertex* self)
    {
        using T [[maybe_unused]] = M2Vertex;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2Vertex>::operator[], inlined in Wow.exe: a function of its own here.
    static M2Vertex & __cdecl M2Array_M2Vertex_operator(M2Array_M2Vertex* self, uint32_t index)
    {
        using T [[maybe_unused]] = M2Vertex;
        return M2Array_M2Vertex_Data(const_cast<M2Array_M2Vertex*>(self))[index];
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

    // M2Array<ubyte4>::Data, inlined in Wow.exe: a function of its own here.
    static ubyte4 * __cdecl M2Array_ubyte4_Data(M2Array_ubyte4* self)
    {
        using T [[maybe_unused]] = ubyte4;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<ubyte4>::operator[], inlined in Wow.exe: a function of its own here.
    static ubyte4 & __cdecl M2Array_ubyte4_operator(M2Array_ubyte4* self, uint32_t index)
    {
        using T [[maybe_unused]] = ubyte4;
        return M2Array_ubyte4_Data(const_cast<M2Array_ubyte4*>(self))[index];
    }

    // CM2Shared::SetVertices, Wow.exe 0x008362B0 (thiscall).
    int32_t __fastcall CM2Shared_SetVertices(CM2Shared* self, void* /* edx */, uint32_t texCoordIndex)
    {
        if (!self->m_vertexPool) {
            self->m_vertexPool = stock::CGxDevice_PoolCreate(stock::g_theGxDevicePtr, nullptr, GxPoolTarget_Vertex, GxPoolUsage_Static, sizeof(M2Vertex) * self->m_instances * self->m_skinData->m_vertices.m_count, GxPoolHintBit_Unk1, self->m_fileNameWithoutPath);
            self->m_vertexBuf = stock::CGxDevice_BufCreate(self->m_vertexPool, sizeof(M2Vertex), self->m_instances * self->m_skinData->m_vertices.m_count, 0);

            if (!self->m_vertexPool || !self->m_vertexBuf) {
                return 0;
            }
        }

        if (!stock::CShaderEffect_s_enableShaders) {
            if (!self->m_vertexBuf->m_hasData || !self->m_vertexBuf->m_valid) {
                M2VertexPNT2* vertices = reinterpret_cast<M2VertexPNT2*>([&](void* wxl_o) { return reinterpret_cast<char *(__fastcall*)(void*, void*, CGxBuf *)>((*reinterpret_cast<void* const* const*>(wxl_o))[54])(wxl_o, nullptr, self->m_vertexBuf); }(stock::g_theGxDevicePtr));

                if (!vertices) {
                    return 0;
                }

                for (uint32_t i = 0; i < self->m_skinData->m_skinSections.m_count; i++) {
                    M2SkinSection* section = &M2Array_M2SkinSection_operator(&(self->m_skinData->m_skinSections), i);
                    uint32_t end = section->m_vertexStart + section->m_vertexCount;

                    for (uint32_t j = section->m_vertexStart; j < end; j++) {
                        M2Vertex* source = &M2Array_M2Vertex_operator(&(self->m_data->m_vertices), M2Array_unsigned_short_operator(&(self->m_skinData->m_vertices), j));
                        M2VertexPNT2* vertex = &vertices[j];
                        vertex->m_position = source->m_position;
                        vertex->m_normal = source->m_normal;
                        vertex->m_texcoord[0] = source->m_texcoord[texCoordIndex];
                        vertex->m_texcoord[1] = source->m_texcoord[texCoordIndex == 0];
                    }
                }

                CGxBuf* buf = self->m_vertexBuf;
                [&](void* wxl_o) { return reinterpret_cast<int32_t(__fastcall*)(void*, void*, CGxBuf *, uint32_t)>((*reinterpret_cast<void* const* const*>(wxl_o))[55])(wxl_o, nullptr, buf, 0); }(stock::g_theGxDevicePtr);
                buf->m_hasData = 1;
            }

            stock::GxPrimVertexPtr(self->m_vertexBuf, GxVBF_PNT2);

            return 1;
        }

        if (!self->m_vertexBuf->m_hasData || !self->m_vertexBuf->m_valid) {
            M2Vertex* vertices = reinterpret_cast<M2Vertex*>([&](void* wxl_o) { return reinterpret_cast<char *(__fastcall*)(void*, void*, CGxBuf *)>((*reinterpret_cast<void* const* const*>(wxl_o))[54])(wxl_o, nullptr, self->m_vertexBuf); }(stock::g_theGxDevicePtr));

            if (!vertices) {
                return 0;
            }

            for (uint32_t instance = 0; instance < self->m_instances; instance++) {
                for (uint32_t i = 0; i < self->m_skinData->m_skinSections.m_count; i++) {
                    M2SkinSection* section = &M2Array_M2SkinSection_operator(&(self->m_skinData->m_skinSections), i);
                    uint32_t boneOffset = 0x01010101 * instance * section->m_boneCount;
                    uint32_t end = section->m_vertexStart + section->m_vertexCount;

                    for (uint32_t j = section->m_vertexStart; j < end; j++) {
                        memcpy(&vertices[j], &M2Array_M2Vertex_operator(&(self->m_data->m_vertices), M2Array_unsigned_short_operator(&(self->m_skinData->m_vertices), j)), sizeof(M2Vertex));
                        *reinterpret_cast<uint32_t*>(&vertices[j].m_indices) = boneOffset + *reinterpret_cast<uint32_t*>(&M2Array_ubyte4_operator(&(self->m_skinData->m_bones), j));
                    }
                }

                vertices += self->m_skinData->m_vertices.m_count;
            }

            CGxBuf* buf = self->m_vertexBuf;
            [&](void* wxl_o) { return reinterpret_cast<int32_t(__fastcall*)(void*, void*, CGxBuf *, uint32_t)>((*reinterpret_cast<void* const* const*>(wxl_o))[55])(wxl_o, nullptr, buf, 0); }(stock::g_theGxDevicePtr);
            buf->m_hasData = 1;
        }

        stock::GxPrimVertexPtr(self->m_vertexBuf, GxVBF_PBNT2);

        return 1;
    }
}
