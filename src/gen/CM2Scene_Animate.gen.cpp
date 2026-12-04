// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Scene::Animate. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#include "gen/Types.gen.hpp"

#include <new>
#include <typeinfo>
#include <cfloat>
#include "wxl/offsets/C44Matrix.hpp"
#include "wxl/offsets/CM2Cache.hpp"
#include "wxl/offsets/CM2Model.hpp"
#include "wxl/offsets/CM2Scene.hpp"
#include "wxl/offsets/CM2Shared.hpp"
#include "wxl/offsets/CRibbonEmitter.hpp"
#include "wxl/offsets/TSFixedArray.hpp"
#include "wxl/offsets/TSGrowableArray.hpp"
#include "wxl/offsets/free/G.hpp"
#include "wxl/offsets/free/H.hpp"
#include "wxl/offsets/free/O.hpp"
#include "wxl/offsets/free/S.hpp"

namespace wxl_modern_m2::gen
{
    namespace
    {
        namespace stock
        {
            inline const auto TSFixedArray_M2Element_ReallocData = reinterpret_cast<void(__fastcall*)(TSFixedArray_M2Element*, void*, uint32_t)>(::wxl::offsets::TSFixedArray_M2Element::ReallocData);
            inline const auto TSFixedArray_unsigned_int_ReallocData = reinterpret_cast<void(__fastcall*)(TSFixedArray_unsignedint*, void*, uint32_t)>(::wxl::offsets::TSFixedArray_unsigned_int::ReallocData);
            inline const auto TSGrowableArray_unsigned_int_CalcChunkSize = reinterpret_cast<uint32_t(__fastcall*)(TSGrowableArray_unsignedint*, void*, uint32_t)>(::wxl::offsets::TSGrowableArray_CGxVertexPCT0T1::CalcChunkSize);
            inline const auto C44Matrix_op_set = reinterpret_cast<C44Matrix &(__fastcall*)(C44Matrix*, void*, const C44Matrix &)>(::wxl::offsets::C44Matrix::operator_assign);
            inline const auto C44Matrix_Translate = reinterpret_cast<void(__fastcall*)(C44Matrix*, void*, const C3Vector &)>(::wxl::offsets::C44Matrix::Translate);
            inline const auto C44Matrix_Inverse = reinterpret_cast<C44Matrix*(__fastcall*)(C44Matrix*, void*, C44Matrix*, float)>(::wxl::offsets::C44Matrix::Inverse);
            inline const auto C44Matrix_Determinant = reinterpret_cast<float(__fastcall*)(C44Matrix*, void*)>(::wxl::offsets::C44Matrix::Determinant);
            inline const auto CM2Cache_BeginThread = reinterpret_cast<void(__fastcall*)(CM2Cache*, void*, void*, void *)>(::wxl::offsets::CM2Cache::BeginThread);
            inline const auto CM2Model_AnimateMTSimple = reinterpret_cast<void(__fastcall*)(CM2Model*, void*, const C44Matrix *, const C3Vector &, const C3Vector &, float, float)>(::wxl::offsets::CM2Model::AnimateMTSimple);
            inline const auto CM2Model_AnimateMT = reinterpret_cast<void(__fastcall*)(CM2Model*, void*, const C44Matrix *, const C3Vector &, const C3Vector &, float, float)>(::wxl::offsets::CM2Model::AnimateMT);
            inline const auto CM2Cache_WaitThread = reinterpret_cast<void(__fastcall*)(CM2Cache*, void*)>(::wxl::offsets::CM2Cache::WaitThread);
            inline const auto CM2Model_AnimateST = reinterpret_cast<void(__fastcall*)(CM2Model*, void*)>(::wxl::offsets::CM2Model::AnimateST);
            inline const auto CM2Model_SetupLighting = reinterpret_cast<void(__fastcall*)(CM2Model*, void*)>(::wxl::offsets::CM2Model::SetupLighting);
            inline const auto CM2Model_IsDrawable = reinterpret_cast<int32_t(__fastcall*)(CM2Model*, void*, int32_t, int32_t)>(::wxl::offsets::CM2Model::IsDrawable);
            inline const auto op_mul_004C21B0 = reinterpret_cast<C3Vector*(__cdecl*)(C3Vector*, const C3Vector &, const C44Matrix &)>(::wxl::offsets::operator_mul_4C21B0);
            inline const auto CM2Model_IsBatchDoodadCompatible = reinterpret_cast<int32_t(__fastcall*)(CM2Model*, void*, M2Batch *)>(::wxl::offsets::CM2Model::IsBatchDoodadCompatible);
            inline const auto CM2Scene_ComputeElementShaders = reinterpret_cast<void(__stdcall*)(M2Element *)>(::wxl::offsets::CM2Scene::ComputeElementShaders);
            inline const auto TSGrowableArray_unsigned_int_New = reinterpret_cast<unsigned int *(__fastcall*)(TSGrowableArray_unsignedint*, void*, const unsigned int &)>(::wxl::offsets::TSGrowableArray_unsigned_int::New);
            inline const auto CRibbonEmitter_IsDead = reinterpret_cast<int32_t(__fastcall*)(CRibbonEmitter*, void*)>(::wxl::offsets::CRibbonEmitter::IsDead);
            inline const auto CM2Scene_AddParticleElement = reinterpret_cast<M2Element *(__fastcall*)(CM2Scene*, void*, CParticleEmitter2 *, CM2Model *, float, float, int32_t, uint32_t &, uint32_t &)>(::wxl::offsets::CM2Scene::AddParticleElement);
            inline const auto HashDoodadElement = reinterpret_cast<uint32_t(__stdcall*)(const M2Element *)>(::wxl::offsets::HashDoodadElement);
            inline const auto CM2Scene_SortDoodad = reinterpret_cast<int32_t(__cdecl*)(uint32_t, uint32_t, const void *)>(::wxl::offsets::CM2Scene::SortDoodad);
            inline const auto M2HeapSort = reinterpret_cast<void(__cdecl*)(void*, uint32_t *, uint32_t, const void *)>(::wxl::offsets::CM2Shared::CancelAllDeferredSequences::M2HeapSort);
            inline const auto CM2Scene_SortAdditiveParticleElements = reinterpret_cast<void(__fastcall*)(CM2Scene*, void*, uint32_t)>(::wxl::offsets::CM2Scene::SortAdditiveParticleElements);
            inline const auto CM2Scene_AnimateThread = reinterpret_cast<void*>(::wxl::offsets::CM2Scene::AnimateThread);
            inline const auto CM2Scene_SortDoodadProxy = reinterpret_cast<void*>(::wxl::offsets::CM2Scene::SortDoodadProxy);
            inline const auto CM2Scene_SortOpaque = reinterpret_cast<void*>(::wxl::offsets::CM2Scene::SortOpaque);
            inline const auto CM2Scene_SortTransparent = reinterpret_cast<void*>(::wxl::offsets::CM2Scene::SortTransparent);
            inline auto& CM2Scene_s_optFlags = *reinterpret_cast<uint32_t*>(::wxl::offsets::CM2Scene::s_optFlags);
            inline auto& g_theGxDevicePtr = *reinterpret_cast<CGxDevice **>(::wxl::offsets::g_theGxDevicePtr);
            inline auto& s_doodadHash = *reinterpret_cast<uint32_t(*)[251]>(::wxl::offsets::s_doodadHash);
        }
    }

    // C3Vector::C3Vector, inlined in Wow.exe: a function of its own here.
    static void __cdecl C3Vector_ctor(C3Vector* self, float x, float y, float z)
    {
        self->x = x;
        self->y = y;
        self->z = z;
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

    // TSGrowableArray<M2Element>::CalcChunkSize, inlined in Wow.exe: a function of its own here.
    static uint32_t __cdecl TSGrowableArray_M2Element_CalcChunkSize(TSGrowableArray_M2Element* self, uint32_t count)
    {
        using T [[maybe_unused]] = M2Element;
        uint32_t maxchunk = 256 / sizeof(T) > 8 ? 256 / sizeof(T) : 8;

        if (count >= maxchunk) {
            self->m_chunk = maxchunk;
            return maxchunk;
        }

        uint32_t result = count;

        for (uint32_t bits = count & (count - 1); bits; bits &= bits - 1) {
            result = bits;
        }

        return result ? result : 1;
    }

    // TSGrowableArray<M2Element>::New, inlined in Wow.exe: a function of its own here.
    static M2Element * __cdecl TSGrowableArray_M2Element_New(TSGrowableArray_M2Element* self)
    {
        using T [[maybe_unused]] = M2Element;
        uint32_t newcount = self->m_count + 1;

        if (newcount > self->m_alloc) {
            uint32_t chunk = self->m_chunk ? self->m_chunk : TSGrowableArray_M2Element_CalcChunkSize(self, newcount);

            if (newcount % chunk) {
                newcount += chunk - newcount % chunk;
            }

            stock::TSFixedArray_M2Element_ReallocData(self, nullptr, newcount);
        }

        T* element = &self->m_data[self->m_count++];

        return new (element) T;
    }

    // TSGrowableArray<unsigned int>::CalcChunkSize, inlined in Wow.exe: a function of its own here.
    static uint32_t __cdecl TSGrowableArray_unsigned_int_CalcChunkSize(TSGrowableArray_unsignedint* self, uint32_t count)
    {
        using T [[maybe_unused]] = unsigned int;
        uint32_t maxchunk = 256 / sizeof(T) > 8 ? 256 / sizeof(T) : 8;

        if (count >= maxchunk) {
            self->m_chunk = maxchunk;
            return maxchunk;
        }

        uint32_t result = count;

        for (uint32_t bits = count & (count - 1); bits; bits &= bits - 1) {
            result = bits;
        }

        return result ? result : 1;
    }

    // TSGrowableArray<unsigned int>::New, inlined in Wow.exe: a function of its own here.
    static unsigned int * __cdecl TSGrowableArray_unsigned_int_New(TSGrowableArray_unsignedint* self, const unsigned int & source)
    {
        using T [[maybe_unused]] = unsigned int;
        uint32_t newcount = self->m_count + 1;

        if (newcount > self->m_alloc) {
            uint32_t chunk = self->m_chunk ? self->m_chunk : TSGrowableArray_unsigned_int_CalcChunkSize(self, newcount);

            if (newcount % chunk) {
                newcount += chunk - newcount % chunk;
            }

            stock::TSFixedArray_unsigned_int_ReallocData(self, nullptr, newcount);
        }

        T* element = &self->m_data[self->m_count++];

        return new (element) T(source);
    }

    // M2Array<M2Ribbon>::Data, inlined in Wow.exe: a function of its own here.
    static M2Ribbon * __cdecl M2Array_M2Ribbon_Data(M2Array_M2Ribbon* self)
    {
        using T [[maybe_unused]] = M2Ribbon;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2Ribbon>::operator[], inlined in Wow.exe: a function of its own here.
    static M2Ribbon & __cdecl M2Array_M2Ribbon_operator(M2Array_M2Ribbon* self, uint32_t index)
    {
        using T [[maybe_unused]] = M2Ribbon;
        return M2Array_M2Ribbon_Data(const_cast<M2Array_M2Ribbon*>(self))[index];
    }

    // M2Array<M2Particle>::Data, inlined in Wow.exe: a function of its own here.
    static M2Particle * __cdecl M2Array_M2Particle_Data(M2Array_M2Particle* self)
    {
        using T [[maybe_unused]] = M2Particle;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2Particle>::operator[], inlined in Wow.exe: a function of its own here.
    static M2Particle & __cdecl M2Array_M2Particle_operator(M2Array_M2Particle* self, uint32_t index)
    {
        using T [[maybe_unused]] = M2Particle;
        return M2Array_M2Particle_Data(const_cast<M2Array_M2Particle*>(self))[index];
    }

    // TSGrowableArray<unsigned int>::SetCount, inlined in Wow.exe: a function of its own here.
    static void __cdecl TSGrowableArray_unsigned_int_SetCount(TSGrowableArray_unsignedint* self, uint32_t count)
    {
        using T [[maybe_unused]] = unsigned int;
        if (count > self->m_count) {
            if (count > self->m_alloc) {
                uint32_t chunk = self->m_chunk ? self->m_chunk : stock::TSGrowableArray_unsigned_int_CalcChunkSize(self, nullptr, count);
                uint32_t alloc = count;

                if (count % chunk) {
                    alloc = count + chunk - count % chunk;
                }

                stock::TSFixedArray_unsigned_int_ReallocData(self, nullptr, alloc);
            }

            for (uint32_t i = self->m_count; i < count; i++) {
                new (&self->m_data[i]) T;
            }
        } else if (count < self->m_count) {
            for (uint32_t i = count; i < self->m_count; i++) {
                self->m_data[i].~T();
            }
        }

        self->m_count = count;
    }

    // CM2Scene::Animate, Wow.exe 0x00821A20 (thiscall).
    int32_t __fastcall CM2Scene_Animate(CM2Scene* self, void* /* edx */, const C3Vector & cameraPos)
    {
        self->m_frameStamp++;

        uint32_t optFlags = self->m_cache->m_flags & 0xE000;

        if (stock::CM2Scene_s_optFlags != optFlags) {
            stock::CM2Scene_s_optFlags = optFlags;
        }

        CGxMatrixStack& viewStack = stock::g_theGxDevicePtr->m_xforms[GxXform_View];
        stock::C44Matrix_op_set(&(self->m_view), nullptr, viewStack.m_mtx[viewStack.m_level]);
        C3Vector move = [&] { C3Vector wxl_t; C3Vector_ctor(&wxl_t, -cameraPos.x, -cameraPos.y, -cameraPos.z); return wxl_t; }();
        stock::C44Matrix_Translate(&(self->m_view), nullptr, move);
        stock::C44Matrix_op_set(&(self->m_viewInv), nullptr, [&] { C44Matrix wxl_r; stock::C44Matrix_Inverse((C44Matrix*)(&(self->m_view)), nullptr, &wxl_r, stock::C44Matrix_Determinant((C44Matrix*)(&(self->m_view)), nullptr)); return wxl_r; }());

        if (self->m_cache->m_flags & 4) {
            stock::CM2Cache_BeginThread(self->m_cache, nullptr, stock::CM2Scene_AnimateThread, self);

            for (CM2Model* model = self->m_animateList; model; ) {
                if (!model->m_attachParent) {
                    if (model->m_fFlags & 0x1000) {
                        stock::CM2Model_AnimateMTSimple(model, nullptr, &self->m_view, C3Vector(1.0f, 1.0f, 1.0f), C3Vector(0.0f, 0.0f, 0.0f), 1.0f, 1.0f);
                    } else {
                        stock::CM2Model_AnimateMT(model, nullptr, &self->m_view, C3Vector(1.0f, 1.0f, 1.0f), C3Vector(0.0f, 0.0f, 0.0f), 1.0f, 1.0f);
                    }
                }

                CM2Model* next = model->m_animateNext;

                if (!next) {
                    break;
                }

                model = next->m_animateNext;
            }

            stock::CM2Cache_WaitThread(self->m_cache, nullptr);
        } else {
            for (CM2Model* model = self->m_animateList; model; model = model->m_animateNext) {
                if (model->m_attachParent) {
                    continue;
                }

                if (model->m_fFlags & 0x1000) {
                    stock::CM2Model_AnimateMTSimple(model, nullptr, &self->m_view, C3Vector(1.0f, 1.0f, 1.0f), C3Vector(0.0f, 0.0f, 0.0f), 1.0f, 1.0f);
                } else {
                    stock::CM2Model_AnimateMT(model, nullptr, &self->m_view, C3Vector(1.0f, 1.0f, 1.0f), C3Vector(0.0f, 0.0f, 0.0f), 1.0f, 1.0f);
                }
            }
        }

        for (CM2Model* model = self->m_animateList; model; model = model->m_animateNext) {
            if (!model->m_attachParent) {
                stock::CM2Model_AnimateST(model, nullptr);
            }
        }

        while (self->m_animateList) {
            CM2Model* model = self->m_animateList;
            self->m_animateList = model->m_animateNext;
            model->m_animatePrev = nullptr;
            model->m_animateNext = nullptr;
            stock::CM2Model_SetupLighting(model, nullptr);
        }

        self->m_doodadElements.m_count = 0;

        for (uint32_t i = 0; i < 3; i++) {
            self->m_passElements[i].m_count = 0;
        }

        self->m_elements.m_count = 0;

        uint32_t elementIndex = 0;

        while (self->m_drawList) {
            CM2Model* model = self->m_drawList;
            self->m_drawList = model->m_drawNext;
            model->m_fFlags &= ~0x10008u;
            model->m_drawPrev = nullptr;
            model->m_drawNext = nullptr;

            if (!stock::CM2Model_IsDrawable(model, nullptr, 0, 0) || (model->m_fFlags & 0x4000)) {
                continue;
            }

            CM2Lighting* lighting = model->m_currentLighting;
            M2Data* data = model->m_shared->m_data;
            int32_t above = lighting->m_flags & 0x20;
            int32_t below = lighting->m_flags & 0x40;

            if (above && below) {
                C3Vector center = [&] { C3Vector wxl_t; C3Vector_ctor(&wxl_t, (data->m_bounds.m_extent.b.x + data->m_bounds.m_extent.t.x) * 0.5f, (data->m_bounds.m_extent.t.y + data->m_bounds.m_extent.b.y) * 0.5f, 0.5f * (data->m_bounds.m_extent.t.z + data->m_bounds.m_extent.b.z)); return wxl_t; }();
                const C44Matrix& matrix = model->m_matrixF4;
                float radius = sqrtf(matrix.a2 * matrix.a2 + matrix.a1 * matrix.a1 + matrix.a0 * matrix.a0) * data->m_bounds.m_radius;
                C3Vector position = [&] { C3Vector wxl_r; stock::op_mul_004C21B0(&wxl_r, center, matrix); return wxl_r; }();
                const C4Plane& plane = lighting->m_liquidPlane;
                float dist = plane.n.y * position.y + plane.n.z * position.z + position.x * plane.n.x + plane.d;

                above = 1;

                if (-radius > dist) {
                    above = 0;
                }

                below = radius >= dist;

                if (!(self->m_cache->m_flags & 2) && above && radius >= dist) {
                    below = self->m_liquidTypeId != 0;
                    above = self->m_liquidTypeId == 0;
                }
            }

            M2ModelOptGeo* optGeo = model->m_optGeo;
            M2SkinProfile* skinData = model->m_shared->m_skinData;
            int32_t optimized = optGeo != nullptr;
            int32_t depthSort = (self->m_cache->m_flags & 1) && !(model->m_flags & 1) && (model->m_fFlags & 0x40);
            uint32_t batchCount = optGeo ? optGeo->m_batchCount : skinData->m_batches.m_count;

            for (uint32_t i = 0; i < batchCount; i++) {
                M2Batch* batch;
                M2SkinSection* section;

                if (optimized) {
                    batch = &optGeo->m_batches[i];
                    section = &optGeo->m_skinSections[batch->m_skinSectionIndex];
                } else {
                    batch = &M2Array_M2Batch_operator(&(skinData->m_batches), i);
                    section = &model->m_shared->m_skinSections[batch->m_skinSectionIndex];

                    if (!model->m_skinSections[batch->m_skinSectionIndex]) {
                        continue;
                    }
                }

                if (batch->m_shader == 0x8000) {
                    continue;
                }

                float alpha = model->m_alpha;

                if (batch->m_colorIndex < data->m_colors.m_count) {
                    alpha *= model->m_colors[batch->m_colorIndex].m_alphaTrack.m_currentValue;
                }

                if (batch->m_textureCount) {
                    alpha *= model->m_textureWeights[M2Array_unsigned_short_operator(&(data->m_textureWeightCombos), batch->m_textureWeightComboIndex)].m_currentValue;
                }

                if (alpha < 0.000099999997f) {
                    continue;
                }

                M2Material* material = &M2Array_M2Material_operator(&(data->m_materials), batch->m_materialIndex);
                int32_t projected = (batch->m_flags & 4) && self->m_projectTextureCallback;
                M2Material* baseMaterial = batch->m_materialLayer ? &M2Array_M2Material_operator(&(data->m_materials), batch->m_materialIndex - batch->m_materialLayer) : material;
                int32_t transparent = baseMaterial->m_blendMode > 1 || alpha < 0.99998999f;
                CShaderEffect* effect = optimized ? model->m_optGeo->m_effects[i] : model->m_shared->m_effects[i];

                if (!effect) {
                    continue;
                }

                M2Element* element = TSGrowableArray_M2Element_New(&(self->m_elements));

                if (!element) {
                    return 0;
                }

                if (projected) {
                    element->m_type = 1;
                } else if (!stock::CM2Model_IsBatchDoodadCompatible(model, nullptr, batch) || transparent) {
                    element->m_type = 0;
                } else {
                    element->m_type = 2;
                }

                element->m_model = model;
                element->m_flags = 0;

                if (transparent == 1 && above && below && !projected) {
                    element->m_flags = 2;
                }

                if (optimized) {
                    element->m_flags |= 4;
                }

                element->m_alpha = alpha;
                element->m_index = i;
                element->m_priorityPlane = batch->m_priorityPlane;
                element->m_batch = batch;
                element->m_skinSection = section;
                element->m_effect = effect;
                stock::CM2Scene_ComputeElementShaders(element);

                float sortDepth;

                if (transparent < 1) {
                    element->m_depth = model->m_scaleSq;
                    sortDepth = model->m_scaleSq;
                } else if (data->m_flags & 0x10) {
                    C3Vector position = [&] { C3Vector wxl_r; stock::op_mul_004C21B0(&wxl_r, section->m_sortCenterPosition, model->m_boneMatrices[section->m_centerBoneIndex]); return wxl_r; }();
                    element->m_depth = position.z * position.z + position.y * position.y + position.x * position.x;
                    sortDepth = model->m_scaleSq;
                } else {
                    const C44Matrix& bone = model->m_boneMatrices[section->m_centerBoneIndex];
                    float depth;

                    if (batch->m_flags & 3) {
                        C3Vector position = [&] { C3Vector wxl_r; stock::op_mul_004C21B0(&wxl_r, section->m_sortCenterPosition, bone); return wxl_r; }();
                        C3Vector normal = position;
                        float lengthSq = position.x * position.x + position.z * position.z + position.y * position.y;

                        if (lengthSq > 0.00000023841858f) {
                            float inv = 1.0f / sqrtf(lengthSq);
                            normal.x = position.x * inv;
                            normal.y = inv * position.y;
                            normal.z = inv * position.z;
                        }

                        float radius = sqrtf(bone.a2 * bone.a2 + bone.a1 * bone.a1 + bone.a0 * bone.a0) * section->m_sortRadius;

                        if (batch->m_flags & 1) {
                            position.x = position.x - normal.x * radius;
                            position.y = position.y - normal.y * radius;
                            position.z = position.z - normal.z * radius;
                        } else {
                            position.x = normal.x * radius + position.x;
                            position.y = normal.y * radius + position.y;
                            position.z = normal.z * radius + position.z;
                        }

                        depth = position.y * position.y + position.x * position.x + position.z * position.z;

                        if (position.z < 0.0f) {
                            depth = -depth;
                        }
                    } else {
                        C3Vector position = [&] { C3Vector wxl_r; stock::op_mul_004C21B0(&wxl_r, section->m_sortCenterPosition, bone); return wxl_r; }();
                        depth = position.z * position.z + position.y * position.y + position.x * position.x;
                    }

                    element->m_depth = depth;

                    if (!depthSort || projected || (material->m_flags & 0x10)) {
                        sortDepth = element->m_depth;
                    } else {
                        sortDepth = model->m_scaleSq;
                    }
                }

                element->m_sortDepth = sortDepth;

                if (element->m_type == 2) {
                    TSGrowableArray_unsigned_int_New(&(self->m_doodadElements), elementIndex);
                } else if (transparent == 1) {
                    if (projected) {
                        if (!below) {
                            stock::TSGrowableArray_unsigned_int_New(&(self->m_passElements[1]), nullptr, elementIndex);
                        } else {
                            stock::TSGrowableArray_unsigned_int_New(&(self->m_passElements[2]), nullptr, elementIndex);
                        }
                    } else {
                        if (above) {
                            stock::TSGrowableArray_unsigned_int_New(&(self->m_passElements[1]), nullptr, elementIndex);
                        }

                        if (below) {
                            stock::TSGrowableArray_unsigned_int_New(&(self->m_passElements[2]), nullptr, elementIndex);
                        }
                    }
                } else {
                    TSGrowableArray_unsigned_int_New(&(self->m_passElements[transparent]), elementIndex);
                }

                elementIndex++;

                if (depthSort && !projected && transparent >= 1 && !(material->m_flags & 0x10)) {
                    element->m_depth = FLT_MAX;

                    M2Element* copy = TSGrowableArray_M2Element_New(&(self->m_elements));

                    if (!copy) {
                        return 0;
                    }

                    *copy = self->m_elements.m_data[elementIndex - 1];
                    copy->m_flags |= 1;

                    if (above) {
                        stock::TSGrowableArray_unsigned_int_New(&(self->m_passElements[1]), nullptr, elementIndex);
                    }

                    if (below) {
                        stock::TSGrowableArray_unsigned_int_New(&(self->m_passElements[2]), nullptr, elementIndex);
                    }

                    elementIndex++;
                }
            }

            for (uint32_t i = 0; i < data->m_ribbons.m_count; i++) {
                if (stock::CRibbonEmitter_IsDead(model->m_ribbonEmitters[i], nullptr)) {
                    continue;
                }

                float alpha = model->m_effectiveAlpha;
                M2Ribbon* ribbon = &M2Array_M2Ribbon_operator(&(data->m_ribbons), i);

                if (ribbon->m_alphaTrack.m_sequenceTimes.m_count) {
                    alpha *= model->m_ribbons[i].m_alphaTrack.m_currentValue;
                }

                M2Material* material = &M2Array_M2Material_operator(&(data->m_materials), M2Array_unsigned_short_operator(&(ribbon->m_materialIndices), 0));
                M2Element* element = TSGrowableArray_M2Element_New(&(self->m_elements));

                if (!element) {
                    continue;
                }

                element->m_alpha = alpha;
                element->m_index = i;
                element->m_type = 3;
                element->m_model = model;
                element->m_flags = 0;
                element->m_priorityPlane = ribbon->m_priorityPlane;
                element->m_sortDepth = model->m_scaleSq;
                element->m_effect = nullptr;
                element->m_depth = model->m_scaleSq;
                element->m_vertexPermute = 0xFFFFFFFF;
                element->m_pixelPermute = 0xFFFFFFFF;
                element->m_shadowValue = 0;

                if (material->m_blendMode > 1 || alpha < 0.99998999f) {
                    if (above) {
                        TSGrowableArray_unsigned_int_New(&(self->m_passElements[1]), elementIndex);
                    } else {
                        TSGrowableArray_unsigned_int_New(&(self->m_passElements[2]), elementIndex);
                    }
                } else {
                    TSGrowableArray_unsigned_int_New(&(self->m_passElements[0]), elementIndex);
                }

                elementIndex++;
            }

            if (model->m_drawCallback) {
                M2Element* element = TSGrowableArray_M2Element_New(&(self->m_elements));

                if (element) {
                    element->m_type = 5;
                    element->m_alpha = 1.0f;
                    element->m_model = model;
                    element->m_flags = 0;
                    element->m_index = 0;
                    element->m_priorityPlane = 0;
                    element->m_sortDepth = model->m_scaleSq;
                    element->m_effect = nullptr;
                    element->m_depth = model->m_scaleSq;
                    element->m_vertexPermute = 0xFFFFFFFF;
                    element->m_pixelPermute = 0xFFFFFFFF;
                    element->m_shadowValue = 0;

                    if (model->m_fFlags & 0x20) {
                        TSGrowableArray_unsigned_int_New(&(self->m_passElements[0]), elementIndex);
                    } else if (above) {
                        TSGrowableArray_unsigned_int_New(&(self->m_passElements[1]), elementIndex);
                    } else {
                        TSGrowableArray_unsigned_int_New(&(self->m_passElements[2]), elementIndex);
                    }

                    elementIndex++;
                }
            }
        }

        uint32_t additiveCount = 0;

        while (self->m_particleList) {
            CM2Model* model = self->m_particleList;
            self->m_particleList = model->m_particleNext;
            model->m_particlePrev = nullptr;
            model->m_particleNext = nullptr;

            if (!stock::CM2Model_IsDrawable(model, nullptr, 0, 0)) {
                continue;
            }

            CM2Lighting* lighting = model->m_currentLighting;
            M2Data* data = model->m_shared->m_data;
            int32_t split = lighting->m_flags & 0x20;

            if ((lighting->m_flags & 0x20) && (lighting->m_flags & 0x40)) {
                C3Vector center = [&] { C3Vector wxl_t; C3Vector_ctor(&wxl_t, (data->m_bounds.m_extent.t.x + data->m_bounds.m_extent.b.x) * 0.5f, (data->m_bounds.m_extent.t.y + data->m_bounds.m_extent.b.y) * 0.5f, 0.5f * (data->m_bounds.m_extent.t.z + data->m_bounds.m_extent.b.z)); return wxl_t; }();
                const C44Matrix& matrix = model->m_matrixF4;
                float radius = sqrtf(matrix.a2 * matrix.a2 + matrix.a1 * matrix.a1 + matrix.a0 * matrix.a0) * data->m_bounds.m_radius;
                C3Vector position = [&] { C3Vector wxl_r; stock::op_mul_004C21B0(&wxl_r, center, matrix); return wxl_r; }();
                const C4Plane& plane = lighting->m_liquidPlane;
                split = -radius <= plane.n.y * position.y + plane.n.z * position.z + plane.n.x * position.x + plane.d;
            }

            for (uint32_t i = 0; i < data->m_particles.m_count; i++) {
                CParticleEmitter2* emitter = model->m_particleEmitters[i];

                if ((model->m_fFlags & 0x2000) && (emitter->m_flags & 0x200)) {
                    continue;
                }

                if (emitter->m_flags & 0x2000000) {
                    continue;
                }

                if (!model->m_particles[i].m_active) {
                    continue;
                }

                float alpha = model->m_effectiveAlpha;

                if (alpha < 0.000099999997f) {
                    continue;
                }

                M2Particle* particle = &M2Array_M2Particle_operator(&(data->m_particles), i);
                C3Vector position = [&] { C3Vector wxl_r; stock::op_mul_004C21B0(&wxl_r, particle->m_position, model->m_boneMatrices[particle->m_boneIndex]); return wxl_r; }();
                float depth = position.z * position.z + position.y * position.y + position.x * position.x;

                stock::CM2Scene_AddParticleElement(self, nullptr, emitter, model, depth, alpha, split, elementIndex, additiveCount);

                for (uint32_t j = 0; j < emitter->m_childEmitterCount; j++) {
                    stock::CM2Scene_AddParticleElement(self, nullptr, emitter->m_childEmitters[j], model, depth, alpha, split, elementIndex, additiveCount);
                }
            }
        }

        uint32_t doodadCount = self->m_doodadElements.m_count;

        if (doodadCount > 1) {
            memset(stock::s_doodadHash, 0xFF, sizeof(stock::s_doodadHash));

            for (uint32_t i = 0; i < doodadCount; i++) {
                uint32_t index = self->m_doodadElements.m_data[i];
                M2Element* element = &self->m_elements.m_data[index];
                uint32_t start = stock::HashDoodadElement(element) % (sizeof(stock::s_doodadHash) / sizeof(stock::s_doodadHash[0]));
                uint32_t slot = start;

                while (true) {
                    if (++slot >= sizeof(stock::s_doodadHash) / sizeof(stock::s_doodadHash[0])) {
                        slot = 0;
                    }

                    uint32_t other = stock::s_doodadHash[slot];

                    if (other == 0xFFFFFFFF || slot == start) {
                        stock::s_doodadHash[slot] = index;
                        break;
                    }

                    if (!stock::CM2Scene_SortDoodad(index, other, self)) {
                        break;
                    }
                }

                self->m_elements.m_data[index].m_doodadKey = stock::s_doodadHash[slot];
            }
        }

        stock::M2HeapSort(stock::CM2Scene_SortDoodadProxy, self->m_doodadElements.m_data, doodadCount, self);

        uint32_t out = 0;

        for (uint32_t i = 0; i < doodadCount; ) {
            uint32_t index = self->m_doodadElements.m_data[i];
            self->m_doodadElements.m_data[out++] = index;

            uint32_t j = i + 1;

            if (j < doodadCount) {
                uint32_t key = self->m_elements.m_data[index].m_doodadKey;

                do {
                    uint32_t other = self->m_doodadElements.m_data[j];

                    if (key != self->m_elements.m_data[other].m_doodadKey) {
                        break;
                    }

                    self->m_doodadElements.m_data[out++] = other;
                    j++;
                } while (j < doodadCount);
            }

            if (j - i <= 1) {
                self->m_elements.m_data[index].m_type = 0;
                stock::CM2Scene_ComputeElementShaders(&self->m_elements.m_data[index]);
                TSGrowableArray_unsigned_int_New(&(self->m_passElements[0]), index);
                out--;
                i++;
            } else {
                self->m_elements.m_data[index].m_count = j - i;
                i = j;
            }
        }

        TSGrowableArray_unsigned_int_SetCount(&(self->m_doodadElements), out);

        stock::M2HeapSort(stock::CM2Scene_SortOpaque, self->m_passElements[0].m_data, self->m_passElements[0].m_count, self);
        stock::M2HeapSort(stock::CM2Scene_SortTransparent, self->m_passElements[1].m_data, self->m_passElements[1].m_count, self);
        stock::M2HeapSort(stock::CM2Scene_SortTransparent, self->m_passElements[2].m_data, self->m_passElements[2].m_count, self);

        if ((self->m_cache->m_flags & 0x80) && additiveCount > 1) {
            stock::CM2Scene_SortAdditiveParticleElements(self, nullptr, 1);
            stock::CM2Scene_SortAdditiveParticleElements(self, nullptr, 2);
        }

        return 1;
    }
}
