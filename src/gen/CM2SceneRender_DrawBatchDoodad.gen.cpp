// SPDX-License-Identifier: GPL-3.0-or-later
// CM2SceneRender::DrawBatchDoodad. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#include "gen/Types.gen.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/CGxDevice.hpp"
#include "wxl/offsets/CM2Model.hpp"
#include "wxl/offsets/CM2SceneRender.hpp"
#include "wxl/offsets/CM2Shared.hpp"
#include "wxl/offsets/CShaderEffect.hpp"
#include "wxl/offsets/free/G.hpp"

namespace wxl_modern_m2::gen
{
    namespace
    {
        namespace stock
        {
            inline const auto CGxDevice_IRsDirty = reinterpret_cast<void(__fastcall*)(CGxDevice*, void*, EGxRenderState)>(::wxl::offsets::CGxDevice::IRsDirty);
            inline auto& g_theGxDevicePtr = *reinterpret_cast<CGxDevice **>(::wxl::offsets::g_theGxDevicePtr);
            inline const auto CShaderEffect_SetCurrent = reinterpret_cast<void(__fastcall*)(CShaderEffect*, void*)>(::wxl::offsets::CShaderEffect::SetCurrent);
            inline const auto CM2SceneRender_SetupLighting = reinterpret_cast<void(__fastcall*)(CM2SceneRender*, void*)>(::wxl::offsets::CM2SceneRender::SetupLighting);
            inline const auto CM2SceneRender_SetupMaterial = reinterpret_cast<void(__fastcall*)(CM2SceneRender*, void*)>(::wxl::offsets::CM2SceneRender::SetupMaterial);
            inline const auto CM2SceneRender_SetupTextures = reinterpret_cast<void(__fastcall*)(CM2SceneRender*, void*)>(::wxl::offsets::CM2SceneRender::SetupTextures);
            inline const auto CM2Shared_AllocInstances = reinterpret_cast<uint32_t(__fastcall*)(CM2Shared*, void*, uint32_t)>(::wxl::offsets::CM2Shared::AllocInstances);
            inline const auto CM2Shared_SetIndices = reinterpret_cast<int32_t(__fastcall*)(CM2Shared*, void*)>(::wxl::offsets::CM2Shared::SetIndices);
            inline const auto CM2Shared_SetVertices = reinterpret_cast<int32_t(__fastcall*)(CM2Shared*, void*, uint32_t)>(::wxl::offsets::CM2Shared::SetVertices);
            inline const auto CGxDevice_ShaderConstantsLock = reinterpret_cast<float *(__fastcall*)(CGxDevice*, void*, EGxShTarget)>(::wxl::offsets::CGxDevice::ShaderConstantsLock);
            inline const auto CGxDevice_ShaderConstantsUnlock = reinterpret_cast<void(__stdcall*)(EGxShTarget, uint32_t, uint32_t)>(::wxl::offsets::CGxDevice::ShaderConstantsUnlock);
            inline const auto CShaderEffect_SetShaders = reinterpret_cast<void(__cdecl*)(uint32_t, uint32_t)>(::wxl::offsets::CShaderEffect::SetShaders);
            inline const auto CGxDevice_BufStream = reinterpret_cast<CGxBuf *(__fastcall*)(CGxDevice*, void*, EGxPoolTarget, uint32_t, uint32_t)>(::wxl::offsets::CGxDevice::BufStream);
            inline const auto GxPrimVertexPtr = reinterpret_cast<void(__cdecl*)(CGxBuf *, EGxVertexBufferFormat)>(::wxl::offsets::GxPrimVertexPtr);
            inline auto& CShaderEffect_s_enableShaders = *reinterpret_cast<int32_t*>(::wxl::offsets::CShaderEffect::s_enableShaders);
            inline auto& CM2Model_s_transformVertices = *reinterpret_cast<void*(*)[5]>(::wxl::offsets::CM2Model::s_transformVertices);
        }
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

    // TSBaseArray<CGxAppRenderState>::operator[], inlined in Wow.exe: a function of its own here.
    static CGxAppRenderState & __cdecl TSBaseArray_CGxAppRenderState_operator(TSBaseArray_CGxAppRenderState* self, uint32_t index)
    {
        using T [[maybe_unused]] = CGxAppRenderState;
        return self->m_data[index];
    }

    // GxRsSet, inlined in Wow.exe: a function of its own here.
    static void __cdecl GxRsSet(EGxRenderState which, int32_t value)
    {
        if (!stock::g_theGxDevicePtr->m_context) {
            return;
        }

        CGxAppRenderState& state = TSBaseArray_CGxAppRenderState_operator(&(stock::g_theGxDevicePtr->m_appRenderStates), which);

        if (state.m_value.m_data.p != reinterpret_cast<void*>(static_cast<intptr_t>(value))) {
            stock::CGxDevice_IRsDirty(stock::g_theGxDevicePtr, nullptr, which);
            state.m_value.m_data.p = reinterpret_cast<void*>(static_cast<intptr_t>(value));
        }
    }

    // CM2SceneRender::DrawBatchDoodad, Wow.exe 0x00820AE0 (thiscall).
    void __fastcall CM2SceneRender_DrawBatchDoodad(CM2SceneRender* self, void* /* edx */, M2Element * elements, uint32_t * indices)
    {
        (void)0;

        M2Element* element = self->m_curElement;
        self->m_curBatch = element->m_batch;
        self->m_curSkinSection = element->m_skinSection;
        self->m_curMaterial = &M2Array_M2Material_operator(&(self->m_data->m_materials), self->m_curBatch->m_materialIndex);
        stock::CShaderEffect_SetCurrent(element->m_effect, nullptr);

        stock::CM2SceneRender_SetupLighting(self, nullptr);
        stock::CM2SceneRender_SetupMaterial(self, nullptr);
        stock::CM2SceneRender_SetupTextures(self, nullptr);

        uint32_t total = self->m_curElement->m_count;
        uint32_t instances = stock::CM2Shared_AllocInstances(self->m_curShared, nullptr, total);

        if (instances > total) {
            instances = total;
        }

        stock::CM2Shared_SetIndices(self->m_curShared, nullptr);

        CGxBatch batch;
        batch.m_primType = GxPrim_Triangles;
        batch.m_start = self->m_curSkinSection->m_indexStart;
        batch.m_count = 0;
        batch.m_minIndex = 0;
        batch.m_maxIndex = 0;

        if (stock::CShaderEffect_s_enableShaders) {
            stock::CM2Shared_SetVertices(self->m_curShared, nullptr, 0);

            for (uint32_t done = 0; done < total; done += instances) {
                if (done + instances > total) {
                    instances = total - done;
                }

                float* constants = stock::CGxDevice_ShaderConstantsLock(stock::g_theGxDevicePtr, nullptr, GxSh_Vertex) + 31 * 4;
                uint32_t registers = 0;

                for (uint32_t n = 0; n < instances; n++) {
                    CM2Model* model = elements[indices[done + n]].m_model;

                    for (uint32_t i = 0; i < self->m_curSkinSection->m_boneCount; i++) {
                        const C44Matrix& bone = model->m_boneMatrices[M2Array_unsigned_short_operator(&(self->m_data->m_boneCombos), i + self->m_curSkinSection->m_boneComboIndex)];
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
                stock::CShaderEffect_SetShaders(self->m_curElement->m_vertexPermute, self->m_curElement->m_pixelPermute);

                batch.m_count = instances * self->m_curSkinSection->m_indexCount;
                batch.m_maxIndex = static_cast<uint16_t>(instances * self->m_curShared->m_skinData->m_vertices.m_count - 1);
                [&](void* wxl_o) { return reinterpret_cast<void(__fastcall*)(void*, void*, CGxBatch *, int32_t)>((*reinterpret_cast<void* const* const*>(wxl_o))[42])(wxl_o, nullptr, &batch, 1); }(stock::g_theGxDevicePtr);
            }
        } else {
            for (uint32_t done = 0; done < total; done += instances) {
                if (done + instances > total) {
                    instances = total - done;
                }

                CGxBuf* buf = stock::CGxDevice_BufStream(stock::g_theGxDevicePtr, nullptr, GxPoolTarget_Vertex, 32, instances * self->m_curSkinSection->m_vertexCount);
                uint8_t* vertices = reinterpret_cast<uint8_t*>([&](void* wxl_o) { return reinterpret_cast<char *(__fastcall*)(void*, void*, CGxBuf *)>((*reinterpret_cast<void* const* const*>(wxl_o))[54])(wxl_o, nullptr, buf); }(stock::g_theGxDevicePtr));

                if (!vertices) {
                    return;
                }

                M2SkinSection* section = self->m_curSkinSection;
                int32_t normalize = section->m_boneCount != 1;

                for (uint32_t n = 0; n < instances; n++) {
                    CM2Model* model = elements[indices[done + n]].m_model;
                    reinterpret_cast<std::add_pointer_t<void(CM2Model *, M2SkinSection *, uint8_t *, int32_t)>>(stock::CM2Model_s_transformVertices[section->m_boneInfluences])(model, section, vertices, 0);
                    section = self->m_curSkinSection;
                    vertices += 32 * section->m_vertexCount;

                    if (!normalize) {
                        const C44Matrix& bone = model->m_boneMatrices[M2Array_unsigned_short_operator(&(self->m_data->m_boneCombos), section->m_boneComboIndex)];
                        normalize = fabsf(bone.a2 * bone.a2 + bone.a1 * bone.a1 + bone.a0 * bone.a0 - 1.0f) > 0.001f;
                    }
                }

                [&](void* wxl_o) { return reinterpret_cast<int32_t(__fastcall*)(void*, void*, CGxBuf *, uint32_t)>((*reinterpret_cast<void* const* const*>(wxl_o))[55])(wxl_o, nullptr, buf, 0); }(stock::g_theGxDevicePtr);
                buf->m_hasData = 1;
                stock::GxPrimVertexPtr(buf, GxVBF_PNT);
                GxRsSet(GxRs_NormalizeNormals, normalize);

                batch.m_count = instances * self->m_curSkinSection->m_indexCount;
                batch.m_maxIndex = static_cast<uint16_t>(instances * self->m_curSkinSection->m_vertexCount - 1);
                [&](void* wxl_o) { return reinterpret_cast<void(__fastcall*)(void*, void*, CGxBatch *, int32_t)>((*reinterpret_cast<void* const* const*>(wxl_o))[42])(wxl_o, nullptr, &batch, 1); }(stock::g_theGxDevicePtr);
            }
        }
    }
}
