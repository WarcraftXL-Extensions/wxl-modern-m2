// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Model::RenderBatchShadowMap. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#include "gen/Types.gen.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/CGxDevice.hpp"
#include "wxl/offsets/CM2Shared.hpp"
#include "wxl/offsets/CShaderEffect.hpp"
#include "wxl/offsets/free/G.hpp"
#include "wxl/offsets/free/T.hpp"

namespace wxl_modern_m2::gen
{
    namespace
    {
        namespace stock
        {
            inline const auto TextureGetGxTex = reinterpret_cast<CGxTex *(__cdecl*)(CTexture *, int32_t, CStatus *)>(::wxl::offsets::TextureGetGxTex);
            inline const auto CGxDevice_RsSet = reinterpret_cast<void(__fastcall*)(CGxDevice*, void*, EGxRenderState, void *)>(::wxl::offsets::CGxDevice::RsSet);
            inline const auto CM2Shared_AllocInstances = reinterpret_cast<uint32_t(__fastcall*)(CM2Shared*, void*, uint32_t)>(::wxl::offsets::CM2Shared::AllocInstances);
            inline const auto CM2Shared_SetIndices = reinterpret_cast<int32_t(__fastcall*)(CM2Shared*, void*)>(::wxl::offsets::CM2Shared::SetIndices);
            inline const auto CM2Shared_SetVertices = reinterpret_cast<int32_t(__fastcall*)(CM2Shared*, void*, uint32_t)>(::wxl::offsets::CM2Shared::SetVertices);
            inline const auto CGxDevice_ShaderConstantsLock = reinterpret_cast<float *(__fastcall*)(CGxDevice*, void*, EGxShTarget)>(::wxl::offsets::CGxDevice::ShaderConstantsLock);
            inline const auto CGxDevice_ShaderConstantsUnlock = reinterpret_cast<void(__stdcall*)(EGxShTarget, uint32_t, uint32_t)>(::wxl::offsets::CGxDevice::ShaderConstantsUnlock);
            inline const auto CShaderEffect_SetDefaultShaders = reinterpret_cast<void(__cdecl*)(uint32_t)>(::wxl::offsets::CShaderEffect::SetDefaultShaders);
            inline auto& g_theGxDevicePtr = *reinterpret_cast<CGxDevice **>(::wxl::offsets::g_theGxDevicePtr);
        }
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

    // CM2Model::RenderBatchShadowMap, Wow.exe 0x00829BA0 (thiscall).
    void __fastcall CM2Model_RenderBatchShadowMap(CM2Model* self, void* /* edx */, int32_t untextured, M2Batch * batch, const CModelBatchList & list, uint32_t index, M2SkinSection * section, M2SkinSection * prevSection)
    {
        if (!untextured) {
            M2Data* data = self->m_shared->m_data;
            uint16_t textureIndex = M2Array_unsigned_short_operator(&(data->m_textureCombos), batch->m_textureComboIndex);

            if (textureIndex >= data->m_textures.m_count) {
                return;
            }

            CTexture* texture = self->m_textures[textureIndex];

            if (!texture) {
                return;
            }

            CGxTex* gxTex = stock::TextureGetGxTex(texture, 0, nullptr);

            if (!gxTex) {
                return;
            }

            stock::CGxDevice_RsSet(stock::g_theGxDevicePtr, nullptr, GxRs_Texture0, gxTex);
        }

        uint32_t total = list.m_batches[index].m_count;
        uint32_t instances = stock::CM2Shared_AllocInstances(self->m_shared, nullptr, total);

        if (instances > total) {
            instances = total;
        }

        if (total > 1) {
            stock::CM2Shared_SetIndices(self->m_shared, nullptr);
            stock::CM2Shared_SetVertices(self->m_shared, nullptr, 0);
        }

        CGxBatch gxBatch;
        gxBatch.m_primType = GxPrim_Triangles;
        gxBatch.m_start = section->m_indexStart;
        gxBatch.m_count = 0;
        gxBatch.m_minIndex = 0;
        gxBatch.m_maxIndex = 0;

        for (uint32_t done = 0; done < total; done += instances) {
            if (done + instances > total) {
                instances = total - done;
            }

            if (total > 1 || !prevSection || section->m_boneComboIndex != prevSection->m_boneComboIndex) {
                float* constants = stock::CGxDevice_ShaderConstantsLock(stock::g_theGxDevicePtr, nullptr, GxSh_Vertex) + 31 * 4;
                uint32_t registers = 0;

                for (uint32_t n = 0; n < instances; n++) {
                    CM2Model* model = list.m_batches[done + index + n].m_model;

                    for (uint32_t i = 0; i < section->m_boneCount; i++) {
                        const C44Matrix& bone = model->m_boneMatrices[M2Array_unsigned_short_operator(&(self->m_shared->m_data->m_boneCombos), i + section->m_boneComboIndex)];
                        constants[0] = bone.a0;
                        constants[1] = bone.b0;
                        constants[2] = bone.c0;
                        constants[3] = bone.d0;
                        constants[4] = bone.a1;
                        constants[5] = bone.b1;
                        constants[6] = bone.c1;
                        constants[7] = bone.d1;
                        constants[8] = bone.a2;
                        constants[9] = bone.b2;
                        constants[10] = bone.c2;
                        constants[11] = bone.d2;
                        constants += 12;
                        registers++;
                    }
                }

                stock::CGxDevice_ShaderConstantsUnlock(GxSh_Vertex, 31, 3 * registers);
            }

            if (!prevSection || section->m_boneInfluences != prevSection->m_boneInfluences) {
                stock::CShaderEffect_SetDefaultShaders(section->m_boneInfluences);
            }

            gxBatch.m_count = instances * section->m_indexCount;
            gxBatch.m_maxIndex = static_cast<uint16_t>(instances * self->m_shared->m_skinData->m_vertices.m_count - 1);
            [&](void* wxl_o) { return reinterpret_cast<void(__fastcall*)(void*, void*, CGxBatch *, int32_t)>((*reinterpret_cast<void* const* const*>(wxl_o))[42])(wxl_o, nullptr, &gxBatch, 1); }(stock::g_theGxDevicePtr);
        }
    }
}
