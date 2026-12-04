// SPDX-License-Identifier: GPL-3.0-or-later
// CM2SceneRender::DrawBatchProj. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#include "gen/Types.gen.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/C44Matrix.hpp"
#include "wxl/offsets/CM2Model.hpp"
#include "wxl/offsets/CM2SceneRender.hpp"
#include "wxl/offsets/CShaderEffect.hpp"
#include "wxl/offsets/free/G.hpp"
#include "wxl/offsets/free/S.hpp"

namespace wxl_modern_m2::gen
{
    namespace
    {
        namespace stock
        {
            inline const auto CM2Model_GetRegionBounds = reinterpret_cast<int32_t(__fastcall*)(CM2Model*, void*, M2SkinSection *, CAaBox &, C44Matrix &)>(::wxl::offsets::CM2Model::GetRegionBounds);
            inline const auto CM2SceneRender_SetupTextures = reinterpret_cast<void(__fastcall*)(CM2SceneRender*, void*)>(::wxl::offsets::CM2SceneRender::SetupTextures);
            inline const auto CM2SceneRender_SetupLighting = reinterpret_cast<void(__fastcall*)(CM2SceneRender*, void*)>(::wxl::offsets::CM2SceneRender::SetupLighting);
            inline const auto CM2SceneRender_SetupMaterial = reinterpret_cast<void(__fastcall*)(CM2SceneRender*, void*)>(::wxl::offsets::CM2SceneRender::SetupMaterial);
            inline const auto CShaderEffect_SetCurrent = reinterpret_cast<void(__fastcall*)(CShaderEffect*, void*)>(::wxl::offsets::CShaderEffect::SetCurrent);
            inline const auto CM2SceneRender_SetupBillboardView = reinterpret_cast<void(__fastcall*)(CM2SceneRender*, void*, const C3Vector &)>(::wxl::offsets::CM2SceneRender::SetupBillboardView);
            inline const auto CShaderEffect_SetTexMtx_TexGen = reinterpret_cast<void(__cdecl*)(EGxTexGen, const C44Matrix &, uint32_t)>(::wxl::offsets::CShaderEffect::SetTexMtx_TexGen);
            inline const auto C44Matrix_op_set = reinterpret_cast<C44Matrix &(__fastcall*)(C44Matrix*, void*, const C44Matrix &)>(::wxl::offsets::C44Matrix::operator_assign);
            inline auto& g_theGxDevicePtr = *reinterpret_cast<CGxDevice **>(::wxl::offsets::g_theGxDevicePtr);
            inline auto& s_identity = *reinterpret_cast<C44Matrix*>(::wxl::offsets::s_identity);
        }
    }

    // CImVector::CImVector, inlined in Wow.exe: a function of its own here.
    static void __cdecl CImVector_ctor(CImVector* self)
    {
        self->b = 0;
        self->g = 0;
        self->r = 0;
        self->a = 0;
    }

    // TSBaseArray<CGxAppRenderState>::operator[], inlined in Wow.exe: a function of its own here.
    static CGxAppRenderState & __cdecl TSBaseArray_CGxAppRenderState_operator(TSBaseArray_CGxAppRenderState* self, uint32_t index)
    {
        using T [[maybe_unused]] = CGxAppRenderState;
        return self->m_data[index];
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

    // C44Matrix::C44Matrix, inlined in Wow.exe: a function of its own here.
    static void __cdecl C44Matrix_ctor(C44Matrix* self)
    {
        self->a0 = 1.0f;
        self->a1 = 0.0f;
        self->a2 = 0.0f;
        self->a3 = 0.0f;
        self->b0 = 0.0f;
        self->b2 = 0.0f;
        self->b3 = 0.0f;
        self->c0 = 0.0f;
        self->c1 = 0.0f;
        self->c3 = 0.0f;
        self->d0 = 0.0f;
        self->d1 = 0.0f;
        self->d2 = 0.0f;
        self->b1 = 1.0f;
        self->c2 = 1.0f;
        self->d3 = 1.0f;
    }

    // CM2SceneRender::DrawBatchProj, Wow.exe 0x00820720 (thiscall).
    void __fastcall CM2SceneRender_DrawBatchProj(CM2SceneRender* self, void* /* edx */)
    {
        (void)0;

        M2Element* element = self->m_curElement;
        self->m_curBatch = element->m_batch;
        self->m_curSkinSection = element->m_skinSection;

        CAaBox box;
        box.b.x = 0.0f;
        box.b.y = 0.0f;
        box.b.z = 0.0f;
        box.t.x = 0.0f;
        box.t.y = 0.0f;
        box.t.z = 0.0f;
        self->m_curMaterial = &M2Array_M2Material_operator(&(self->m_data->m_materials), self->m_curBatch->m_materialIndex);

        C44Matrix texMatrix = [&] { C44Matrix wxl_t; C44Matrix_ctor(&wxl_t); return wxl_t; }();

        if (!stock::CM2Model_GetRegionBounds(self->m_curModel, nullptr, self->m_curSkinSection, box, texMatrix)) {
            return;
        }

        box.b.z = box.b.z - 2.0f;
        box.t.z = box.t.z + 2.0f;

        C44Matrix depthMatrix = [&] { C44Matrix wxl_t; C44Matrix_ctor(&wxl_t); return wxl_t; }();
        depthMatrix.a0 = 0.0f;
        depthMatrix.a1 = 0.0f;
        depthMatrix.a2 = 0.0f;
        depthMatrix.a3 = 0.0f;
        depthMatrix.b0 = 0.0f;
        depthMatrix.b1 = 0.0f;
        depthMatrix.b2 = 0.0f;
        depthMatrix.b3 = 0.0f;
        depthMatrix.c1 = 0.0f;
        depthMatrix.c2 = 0.0f;
        depthMatrix.c3 = 0.0f;
        depthMatrix.d2 = 0.0f;
        depthMatrix.c0 = 1.0f / (box.t.z - box.b.z);
        depthMatrix.d0 = (self->m_scene->m_viewInv.d2 - box.b.z) * depthMatrix.c0;
        depthMatrix.d1 = 0.5f;
        depthMatrix.d3 = 1.0f;

        C3Vector color = self->m_curModel->m_diffuseColor;
        uint32_t colorIndex = self->m_curBatch->m_colorIndex;

        if (colorIndex < self->m_data->m_colors.m_count) {
            const C3Vector& modelColor = self->m_curModel->m_colors[colorIndex].m_colorTrack.m_currentValue;
            color.x = modelColor.x * color.x;
            color.y = modelColor.y * color.y;
            color.z = modelColor.z * color.z;
        }

        color.x = color.x + self->m_curModel->m_emissiveColor.x;
        color.y = color.y + self->m_curModel->m_emissiveColor.y;
        color.z = color.z + self->m_curModel->m_emissiveColor.z;

        CImVector imColor = [&] { CImVector wxl_t; CImVector_ctor(&wxl_t); return wxl_t; }();
        imColor.r = static_cast<uint8_t>(static_cast<int32_t>((color.x >= 0.0f ? (color.x >= 1.0f ? 1.0f : color.x) : 0.0f) * 255.0f));
        imColor.g = static_cast<uint8_t>(static_cast<int32_t>((color.y >= 0.0f ? (color.y >= 1.0f ? 1.0f : color.y) : 0.0f) * 255.0f));
        imColor.b = static_cast<uint8_t>(static_cast<int32_t>((color.z >= 0.0f ? (color.z >= 1.0f ? 1.0f : color.z) : 0.0f) * 255.0f));

        float alpha = self->m_curElement->m_alpha;
        imColor.a = static_cast<uint8_t>(static_cast<int32_t>((alpha < 0.0f ? 0.0f : (alpha >= 1.0f ? 1.0f : alpha)) * 255.0f));

        stock::CM2SceneRender_SetupTextures(self, nullptr);
        stock::CM2SceneRender_SetupLighting(self, nullptr);
        stock::CM2SceneRender_SetupMaterial(self, nullptr);

        CShaderEffect* effect;

        if (TSBaseArray_CGxAppRenderState_operator(&(stock::g_theGxDevicePtr->m_appRenderStates), GxRs_BlendingMode).m_value.m_data.i[0] == 4) {
            effect = self->m_curLocalLighting ? self->m_projectedModAddEffect : self->m_projectedModAddUnlitEffect;
        } else {
            effect = self->m_curLocalLighting ? self->m_projectedModModEffect : self->m_projectedModModUnlitEffect;
        }

        stock::CShaderEffect_SetCurrent(effect, nullptr);
        stock::CM2SceneRender_SetupBillboardView(self, nullptr, *reinterpret_cast<const C3Vector*>(&self->m_scene->m_viewInv.d0));
        stock::CShaderEffect_SetTexMtx_TexGen(GxTexGen_EyeLinear, texMatrix, 0);
        stock::CShaderEffect_SetTexMtx_TexGen(GxTexGen_EyeLinear, depthMatrix, 1);
        reinterpret_cast<std::add_pointer_t<void(const CAaBox &, const CImVector &, int32_t, void *, int32_t)>>(self->m_scene->m_projectTextureCallback)(box, imColor, self->m_curLocalLighting, self->m_scene->m_projectTextureParam, (self->m_curModel->m_fFlags >> 2) & 1);
        [&](void* wxl_o) { return reinterpret_cast<void(__fastcall*)(void*, void*, const C44Matrix &)>((*reinterpret_cast<void* const* const*>(wxl_o))[41])(wxl_o, nullptr, stock::s_identity); }(stock::g_theGxDevicePtr);

        CGxMatrixStack& world = stock::g_theGxDevicePtr->m_xforms[GxXform_World];
        world.m_dirty = 1;
        world.m_flags[world.m_level] &= ~F_Identity;
        stock::C44Matrix_op_set(&(world.m_mtx[world.m_level]), nullptr, stock::s_identity);
    }
}
