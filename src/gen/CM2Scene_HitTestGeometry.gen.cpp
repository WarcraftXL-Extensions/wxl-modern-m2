// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Scene::HitTestGeometry. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#include "gen/Types.gen.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/CM2Cache.hpp"
#include "wxl/offsets/CM2Scene.hpp"
#include "wxl/offsets/free/S.hpp"

namespace wxl_modern_m2::gen
{
    namespace
    {
        namespace stock
        {
            inline const auto SMemAlloc = reinterpret_cast<void *(__stdcall*)(size_t, const char *, int32_t, uint32_t)>(::wxl::offsets::SMemAlloc);
            inline const auto SMemFree = reinterpret_cast<int32_t(__stdcall*)(void *, const char *, int32_t, uint32_t)>(::wxl::offsets::SMemFree);
            inline const auto CM2Scene_TransformHitTestVertices = reinterpret_cast<void(__fastcall*)(CM2Scene*, void*, const CM2Model *, const M2SkinProfile *, const M2SkinSection *, int32_t, const C3Vector &, float)>(::wxl::offsets::CM2Scene::TransformHitTestVertices);
            inline const auto CM2Scene_TransformHitTestVerticesBlendSSE = reinterpret_cast<void(__fastcall*)(CM2Scene*, void*, const CM2Model *, const M2SkinProfile *, const M2SkinSection *, int32_t, const C3Vector &, float)>(::wxl::offsets::CM2Scene::TransformHitTestVerticesBlendSSE);
            inline const auto CM2Scene_TransformHitTestVerticesBlend = reinterpret_cast<void(__fastcall*)(CM2Scene*, void*, const CM2Model *, const M2SkinProfile *, const M2SkinSection *, int32_t, const C3Vector &, float)>(::wxl::offsets::CM2Scene::TransformHitTestVerticesBlend);
            inline const auto CM2Scene_IntersectHitTestTriangles = reinterpret_cast<M2HitRec *(__fastcall*)(CM2Scene*, void*, const uint16_t *, const uint16_t *, uint32_t, const C3Vector &, uint32_t, M2HitRec *, float &, M2HitRec *)>(::wxl::offsets::CM2Scene::IntersectHitTestTriangles);
            inline auto& CM2Cache_s_processorFeatures = *reinterpret_cast<uint32_t*>(::wxl::offsets::CM2Cache::s_processorFeatures);
        }
    }

    // operator new[], inlined in Wow.exe: a function of its own here.
    static void * __cdecl operator_new(size_t bytes, const char * filename, int32_t linenumber)
    {
        return stock::SMemAlloc(bytes, filename, linenumber, 0);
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

    // CM2Scene::HitTestGeometry, Wow.exe 0x0081DAF0 (thiscall).
    M2HitRec * __fastcall CM2Scene_HitTestGeometry(CM2Scene* self, void* /* edx */, const CM2Model * model, uint32_t pass, const C3Vector & dir, float d, const C3Vector & start, M2HitRec * rec, float & t, M2HitRec * best)
    {
        M2SkinProfile* skinData = model->m_shared->m_skinData;
        M2Data* data = model->m_shared->m_data;

        for (uint32_t i = 0; i < skinData->m_batches.m_count; i++) {
            M2Batch* batch = &M2Array_M2Batch_operator(&(skinData->m_batches), i);

            if (batch->m_materialLayer || (batch->m_flags & 8)) {
                continue;
            }

            M2Material* material = &M2Array_M2Material_operator(&(data->m_materials), batch->m_materialIndex);

            if (model->m_hitTestMode == 2 && !material->m_blendMode) {
                continue;
            }

            if (model->m_hitTestMode == 1 && material->m_blendMode && !(material->m_flags & 0x20)) {
                continue;
            }

            if (!model->m_skinSections[batch->m_skinSectionIndex]) {
                continue;
            }

            float alpha = model->m_alpha;

            if (batch->m_colorIndex < data->m_colors.m_count) {
                alpha *= model->m_colors[batch->m_colorIndex].m_alphaTrack.m_currentValue;
            }

            if (batch->m_textureCount) {
                alpha *= model->m_textureWeights[M2Array_unsigned_short_operator(&(data->m_textureWeightCombos), batch->m_textureWeightComboIndex)].m_currentValue;
            }

            if (alpha <= 0.0f) {
                continue;
            }

            M2SkinSection* section = &M2Array_M2SkinSection_operator(&(skinData->m_skinSections), batch->m_skinSectionIndex);

            if (section->m_vertexCount > self->m_hitVertCapacity) {
                [&](void* wxl_d) { if (wxl_d) stock::SMemFree(wxl_d, "delete[]", -1, 0); }(self->m_hitVerts);

                if (!self->m_hitVertCapacity) {
                    self->m_hitVertCapacity = 1;
                }

                while (self->m_hitVertCapacity < section->m_vertexCount) {
                    self->m_hitVertCapacity *= 2;
                }

                self->m_hitVerts = [&]() -> C3Vector* { C3Vector* wxl_a = static_cast<C3Vector*>(operator_new(sizeof(C3Vector) * (self->m_hitVertCapacity), ".\\M2Scene.cpp", 0)); return wxl_a; }();
            }

            if (section->m_boneInfluences == 1) {
                stock::CM2Scene_TransformHitTestVertices(self, nullptr, model, skinData, section, pass, dir, d);
            } else if (stock::CM2Cache_s_processorFeatures & 4) {
                stock::CM2Scene_TransformHitTestVerticesBlendSSE(self, nullptr, model, skinData, section, pass, dir, d);
            } else {
                stock::CM2Scene_TransformHitTestVerticesBlend(self, nullptr, model, skinData, section, pass, dir, d);
            }

            const uint16_t* indices = &M2Array_unsigned_short_operator(&(skinData->m_indices), section->m_indexStart);
            best = stock::CM2Scene_IntersectHitTestTriangles(self, nullptr, indices, indices + section->m_indexCount, section->m_vertexStart, start, pass, rec, t, best);
        }

        return best;
    }
}
