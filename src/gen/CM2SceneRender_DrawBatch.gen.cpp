// SPDX-License-Identifier: GPL-3.0-or-later
// CM2SceneRender::DrawBatch. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#include "gen/Types.gen.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/C44Matrix.hpp"
#include "wxl/offsets/CGxDevice.hpp"
#include "wxl/offsets/CM2Model.hpp"
#include "wxl/offsets/CM2SceneRender.hpp"
#include "wxl/offsets/CM2Shared.hpp"
#include "wxl/offsets/CShaderEffect.hpp"
#include "wxl/offsets/free/G.hpp"
#include "wxl/offsets/free/S.hpp"

namespace wxl_modern_m2::gen
{
    namespace
    {
        namespace stock
        {
            inline const auto CShaderEffect_SetCurrent = reinterpret_cast<void(__fastcall*)(CShaderEffect*, void*)>(::wxl::offsets::CShaderEffect::SetCurrent);
            inline const auto CM2SceneRender_SetupLighting = reinterpret_cast<void(__fastcall*)(CM2SceneRender*, void*)>(::wxl::offsets::CM2SceneRender::SetupLighting);
            inline const auto CM2SceneRender_SetupMaterial = reinterpret_cast<void(__fastcall*)(CM2SceneRender*, void*)>(::wxl::offsets::CM2SceneRender::SetupMaterial);
            inline const auto CM2SceneRender_SetupTextures = reinterpret_cast<void(__fastcall*)(CM2SceneRender*, void*)>(::wxl::offsets::CM2SceneRender::SetupTextures);
            inline const auto CGxDevice_ShaderConstantsLock = reinterpret_cast<float *(__fastcall*)(CGxDevice*, void*, EGxShTarget)>(::wxl::offsets::CGxDevice::ShaderConstantsLock);
            inline const auto CGxDevice_ShaderConstantsUnlock = reinterpret_cast<void(__stdcall*)(EGxShTarget, uint32_t, uint32_t)>(::wxl::offsets::CGxDevice::ShaderConstantsUnlock);
            inline const auto CM2Model_SetIndices = reinterpret_cast<int32_t(__fastcall*)(CM2Model*, void*)>(::wxl::offsets::CM2Model::SetIndices);
            inline const auto CM2Shared_SetIndices = reinterpret_cast<int32_t(__fastcall*)(CM2Shared*, void*)>(::wxl::offsets::CM2Shared::SetIndices);
            inline const auto CM2SceneRender_SetBatchVertices = reinterpret_cast<void(__fastcall*)(CM2SceneRender*, void*, int32_t)>(::wxl::offsets::CM2SceneRender::SetBatchVertices);
            inline const auto CShaderEffect_SetShaders = reinterpret_cast<void(__cdecl*)(uint32_t, uint32_t)>(::wxl::offsets::CShaderEffect::SetShaders);
            inline const auto C44Matrix_op_set = reinterpret_cast<C44Matrix &(__fastcall*)(C44Matrix*, void*, const C44Matrix &)>(::wxl::offsets::C44Matrix::operator_assign);
            inline auto& CShaderEffect_s_enableShaders = *reinterpret_cast<int32_t*>(::wxl::offsets::CShaderEffect::s_enableShaders);
            inline auto& g_theGxDevicePtr = *reinterpret_cast<CGxDevice **>(::wxl::offsets::g_theGxDevicePtr);
            inline auto& s_identity = *reinterpret_cast<C44Matrix*>(::wxl::offsets::s_identity);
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

    // CM2SceneRender::DrawBatch, Wow.exe 0x008203B0 (thiscall).
    void __fastcall CM2SceneRender_DrawBatch(CM2SceneRender* self, void* /* edx */)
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

        if (stock::CShaderEffect_s_enableShaders && (self->m_curType != self->m_prevType || self->m_curModel != self->m_prevModel || self->m_curSkinSection->m_boneComboIndex != self->m_prevSkinSection->m_boneComboIndex)) {
            float* constants = stock::CGxDevice_ShaderConstantsLock(stock::g_theGxDevicePtr, nullptr, GxSh_Vertex) + 31 * 4;

            for (uint32_t i = 0; i < self->m_curSkinSection->m_boneCount; i++) {
                const C44Matrix& bone = self->m_curModel->m_boneMatrices[M2Array_unsigned_short_operator(&(self->m_data->m_boneCombos), i + self->m_curSkinSection->m_boneComboIndex)];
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
            }

            stock::CGxDevice_ShaderConstantsUnlock(GxSh_Vertex, 31, 3 * self->m_curSkinSection->m_boneCount);
        }

        if (self->m_curElement->m_flags & 4) {
            if (self->m_curType != self->m_prevType || self->m_curModel != self->m_prevModel) {
                stock::CM2Model_SetIndices(self->m_curModel, nullptr);
            }
        } else if (self->m_curType != self->m_prevType || self->m_curShared != self->m_prevShared || (self->m_prevElement->m_flags & 4)) {
            stock::CM2Shared_SetIndices(self->m_curShared, nullptr);
        }

        int32_t sharedVertices = self->m_curModel->m_shared->m_data->m_bones.m_count == 1 && (self->m_cache->m_flags & 0x40);
        stock::CM2SceneRender_SetBatchVertices(self, nullptr, sharedVertices);
        stock::CShaderEffect_SetShaders(self->m_curElement->m_vertexPermute, self->m_curElement->m_pixelPermute);

        CGxBatch batch;
        batch.m_primType = GxPrim_Triangles;
        batch.m_start = self->m_curSkinSection->m_indexStart;
        batch.m_count = self->m_curSkinSection->m_indexCount;

        if (stock::CShaderEffect_s_enableShaders) {
            batch.m_minIndex = self->m_curSkinSection->m_vertexStart;
            batch.m_maxIndex = self->m_curSkinSection->m_vertexCount + self->m_curSkinSection->m_vertexStart - 1;
            [&](void* wxl_o) { return reinterpret_cast<void(__fastcall*)(void*, void*, CGxBatch *, int32_t)>((*reinterpret_cast<void* const* const*>(wxl_o))[42])(wxl_o, nullptr, &batch, 1); }(stock::g_theGxDevicePtr);
        } else if (sharedVertices) {
            CGxMatrixStack& world = stock::g_theGxDevicePtr->m_xforms[GxXform_World];
            world.m_dirty = 1;
            world.m_flags[world.m_level] &= ~F_Identity;
            stock::C44Matrix_op_set(&(world.m_mtx[world.m_level]), nullptr, self->m_curModel->m_boneMatrices[0]);

            batch.m_minIndex = self->m_curSkinSection->m_vertexStart;
            batch.m_maxIndex = self->m_curSkinSection->m_vertexCount + self->m_curSkinSection->m_vertexStart - 1;
            [&](void* wxl_o) { return reinterpret_cast<void(__fastcall*)(void*, void*, CGxBatch *, int32_t)>((*reinterpret_cast<void* const* const*>(wxl_o))[42])(wxl_o, nullptr, &batch, 1); }(stock::g_theGxDevicePtr);

            CGxMatrixStack& restore = stock::g_theGxDevicePtr->m_xforms[GxXform_World];
            restore.m_dirty = 1;
            restore.m_flags[restore.m_level] &= ~F_Identity;
            stock::C44Matrix_op_set(&(restore.m_mtx[restore.m_level]), nullptr, stock::s_identity);
        } else {
            batch.m_minIndex = 0;
            batch.m_maxIndex = self->m_curSkinSection->m_vertexCount - 1;
            [&](void* wxl_o) { return reinterpret_cast<void(__fastcall*)(void*, void*, CGxBatch *, int32_t)>((*reinterpret_cast<void* const* const*>(wxl_o))[42])(wxl_o, nullptr, &batch, 1); }(stock::g_theGxDevicePtr);
        }
    }
}
