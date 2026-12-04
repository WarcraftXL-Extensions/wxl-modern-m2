// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Scene::Animate: particles at their model's stride, a newer model's batches of effect 0 drawn, its fade effects left out while HideFadeEffects is on.

// baseline: gen/CM2Scene_Animate.gen.cpp 0x5123a9e6d0fb4546

#include "render/InstanceLights.hpp"
#include "physics/Physics.hpp"
#include "wind/Wind.hpp"
#include "character/FaceBones.hpp"
#include "character/SkinnedModels.hpp"
#include "gen/Types.gen.hpp"
#include "native/Records.hpp"
#include "lod/Config.hpp"
#include "lod/Effects.hpp"
#include "lod/FadeAlpha.hpp"
#include "lod/FadeSource.hpp"
#include "render/LateFog.hpp"
#include "lod/Levels.hpp"
#include "lod/Models.hpp"
#include "render/SceneStats.hpp"

#include <new>
#include <typeinfo>
#include <cfloat>
#include <vector>
#include "wxl/offsets/C44Matrix.hpp"
#include "wxl/offsets/CM2Cache.hpp"
#include "wxl/offsets/CM2Model.hpp"
#include "wxl/offsets/CM2Scene.hpp"
#include "wxl/offsets/CM2Shared.hpp"
#include "wxl/offsets/CRibbonEmitter.hpp"
#include "wxl/offsets/TSFixedArray.hpp"
#include "wxl/offsets/TSGrowableArray.hpp"
#include "wxl/offsets/World.hpp"
#include "wxl/offsets/free/G.hpp"
#include "wxl/offsets/free/H.hpp"
#include "wxl/offsets/free/O.hpp"
#include "wxl/offsets/free/S.hpp"

namespace wxl_modern_m2::native
{
    using namespace wxl_modern_m2::gen;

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
            // An array through a pointer: MSVC binds a reference to an array at a fixed address wrongly. Its size is then
            // not sizeof's: the pointer's own gave one slot, every combinable batch its own key and no instanced run at all
            // (the log then read "0.0 instanced runs a frame", "doodad groups a frame 0.0").
            inline uint32_t* const s_doodadHash = reinterpret_cast<uint32_t*>(::wxl::offsets::s_doodadHash);
            inline constexpr uint32_t kDoodadHashSlots = 251;   // static uint32_t s_doodadHash[251], Wow.exe 0x00D40DA0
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
        return ParticleAt(self, index); // at the model's stride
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
        namespace ss = ::wxl_modern_m2::render::scenestats;
        const CM2Scene* worldScene = *reinterpret_cast<CM2Scene* const*>(::wxl::offsets::World::s_m2Scene);
        ss::Begin(worldScene == self);
        // Once a frame: the world's scene, or any scene while there is no world (the selection and creation screens).
        if (worldScene == self || !worldScene) {
            character::face::Frame();
            character::skinned::Frame();
            physics::Frame();
            wind::ClientSeen();
        }
        // Every scene's animation: the physics budget counts afresh (the selection screen's model scene is animated
        // while the world's scene exists unanimated: the per-frame call above never comes there).
        physics::SceneAnimated();
        lod::BeginFrame(self);
        ss::Mark(ss::kLevelsFrame);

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

        ss::Mark(ss::kAnimateMT);

        for (CM2Model* model = self->m_animateList; model; model = model->m_animateNext) {
            if (!model->m_attachParent) {
                // Propagate on every root after all worker threads have finished AnimateMT (the MT loop above steps by two).
                if (g_switches.unitAlphaBlend)
                    lod::fadesource::Propagate(model);
                stock::CM2Model_AnimateST(model, nullptr);
            }
        }

        ss::Mark(ss::kAnimateST);

        while (self->m_animateList) {
            CM2Model* model = self->m_animateList;
            self->m_animateList = model->m_animateNext;
            model->m_animatePrev = nullptr;
            model->m_animateNext = nullptr;
            stock::CM2Model_SetupLighting(model, nullptr);
        }

        ss::Mark(ss::kLighting);

        self->m_doodadElements.m_count = 0;

        for (uint32_t i = 0; i < 3; i++) {
            self->m_passElements[i].m_count = 0;
        }

        self->m_elements.m_count = 0;

        uint32_t elementIndex = 0;
        uint32_t listedModels = 0;

        while (self->m_drawList) {
            CM2Model* model = self->m_drawList;
            self->m_drawList = model->m_drawNext;
            model->m_fFlags &= ~0x10008u;
            model->m_drawPrev = nullptr;
            model->m_drawNext = nullptr;

            const uint64_t drawableSince = ss::InnerBegin();
            const int32_t drawable = stock::CM2Model_IsDrawable(model, nullptr, 0, 0);
            ss::InnerEnd(ss::kDrawable, drawableSince);

            if (!drawable || (model->m_fFlags & 0x4000)) {
                continue;
            }

            listedModels++;

            // Debug (HideModels): a model left out by name lists no batch, as one the client does not draw.
            if (g_switches.hideModels && HiddenModel(model->m_shared->m_fileName)) {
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

            // Its level of detail (lod/Models.hpp): the batches of one level, or of two during a cross-fade, each tagged for
            // the draw (lod/Draw.cpp); the occlusion hook's hidden models list none.
            const uint64_t choiceSince = ss::InnerBegin();
            const lod::Choice choice = lod::Choose(self, model);
            ss::InnerEnd(ss::kChoice, choiceSince);

            for (uint32_t pass = 0; pass < (choice.hidden ? 0u : choice.passes); pass++)
            for (uint32_t i = 0; i < batchCount; i++) {
                M2Batch* batch;
                M2SkinSection* section;
                const uint32_t levelIndex = choice.level[pass];
                lod::fade::Role role = choice.role[pass];
                const lod::Level* level = levelIndex ? &choice.levels->level[levelIndex] : nullptr;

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

                const uint32_t baseTriangles = section->m_indexCount / 3u;
                M2Batch* const profileBatch = batch;
                // A newer model's projected decal (Newer.hpp, ProjectedDecal) as ProjectedDecals says: left out, its quad, or
                // projected as the client projects its own batches of flag 0x4 (in a scene that projects; else its quad).
                const bool decal = ProjectedDecal(*model->m_shared->m_data, *batch);
                if (decal) {
                    NoteDecal(model->m_shared, model->m_shared->m_fileName, g_switches.projectedDecals);
                    if (g_switches.projectedDecals == 0) {
                        continue;
                    }
                }

                const bool projectedBatch =
                    ((batch->m_flags & 4) || (decal && g_switches.projectedDecals == 2)) && self->m_projectTextureCallback;

                // A projected batch lights the world under it (CM2SceneRender::DrawBatchProj, its region from the profile's
                // section): listed once, from the profile, untagged.
                if (projectedBatch && pass) {
                    continue;
                }

                if (level && !projectedBatch) {
                    // The level's batch i is the profile's (format/Lod.hpp, Match): its own triangles, its section whole (the
                    // parts a split appends to the profile are the profile's alone).
                    if (i >= level->Skin()->m_batches.m_count) {
                        continue;
                    }

                    batch = &M2Array_M2Batch_operator(&(level->Skin()->m_batches), i);
                    section = &level->sections[batch->m_skinSectionIndex];
                }

                if (projectedBatch) {
                    role = lod::fade::Role::kNone;
                }

                if (MergedLayer(*model->m_shared->m_data, batch->m_shader)) {
                    continue;
                }

                if (HiddenFade(*model->m_shared->m_data, batch->m_shader)) {
                    continue;
                }

                float alpha = model->m_alpha;
                float ownAlpha = 1.0f;   // the batch's own (colour and texture weight), without the model's

                if (batch->m_colorIndex < data->m_colors.m_count) {
                    alpha *= model->m_colors[batch->m_colorIndex].m_alphaTrack.m_currentValue;
                    ownAlpha *= model->m_colors[batch->m_colorIndex].m_alphaTrack.m_currentValue;
                }

                if (batch->m_textureCount) {
                    alpha *= model->m_textureWeights[M2Array_unsigned_short_operator(&(data->m_textureWeightCombos), batch->m_textureWeightComboIndex)].m_currentValue;
                    ownAlpha *= model->m_textureWeights[M2Array_unsigned_short_operator(&(data->m_textureWeightCombos), batch->m_textureWeightComboIndex)].m_currentValue;
                }

                if (alpha < 0.000099999997f) {
                    continue;
                }

                M2Material* material = &M2Array_M2Material_operator(&(data->m_materials), batch->m_materialIndex);
                int32_t projected = projectedBatch;
                M2Material* baseMaterial = batch->m_materialLayer ? &M2Array_M2Material_operator(&(data->m_materials), batch->m_materialIndex - batch->m_materialLayer) : material;
                int32_t transparent = baseMaterial->m_blendMode > 1 || alpha < 0.99998999f;
                CShaderEffect* effect = optimized ? model->m_optGeo->m_effects[i] : model->m_shared->m_effects[i];

                if (!effect) {
                    continue;
                }

                // In a cross-fade: our twin of the effect keeps the pixels of its level (lod/Effects.hpp); a batch without one
                // is drawn whole by the entering level from half the fade on, by the leaving one before.
                bool dithered = false;

                // DitherFade: an opaque batch (blend 0 or 1) under 1 by its model's alpha alone (the doodads' fade by size and
                // distance, CMapDoodadDef; a unit's fade) is listed transparent by the client, so drawn in CM2Scene::Draw(1)
                // after wxl-modern-adt's fog passes, which fog by the depth: neither the height fog nor the volumes reach it.
                // Drawn opaque instead, in Draw(0), with our twin keeping the share of its pixels its alpha gives (the cross-
                // fade's screen door, the entering level's role at mix = alpha): it writes its depth and is fogged by the passes.
                float ditherMix = -1.0f;
                // In a cross-fade too (the levels' band, where a model may rest): both screen doors on one threshold, the
                // model's alpha riding in the tag (lod/FadeAlpha.hpp); without it such a model went on blended after the
                // passes until a step took it out of the band.
                float fadeAlpha = 1.0f;

                const uint32_t traceRole = static_cast<uint32_t>(role);
                const float traceAlpha = alpha;
                bool traceScreen = false;
                if (g_switches.ditherFade && transparent && !projectedBatch && baseMaterial->m_blendMode <= 1 &&
                    ownAlpha >= 0.99998999f && lod::Current().enabled) {
                    if (role == lod::fade::Role::kNone) {
                        // A unit's alpha (an invisibility aura, its fade in/out) is not the doodads' distance fade the
                        // screen door was made for: keep the client's blended pass so it fades as a whole.
                        if (lod::fadesource::ScreenDoor(lod::fadesource::UnitFaded(model), g_switches.unitAlphaBlend)) {
                            traceScreen = true;
                            if (!lod::fade::Draws(lod::fade::Role::kEnter, alpha)) {
                                continue;   // under the first threshold: no pixel kept
                            }

                            if (lod::FadeTwin(effect)) {
                                ditherMix = alpha;
                                role = lod::fade::Role::kEnter;
                                transparent = 0;
                                alpha = 1.0f;
                                ::wxl_modern_m2::render::latefog::NoteDitherFade(true);
                            } else {
                                ::wxl_modern_m2::render::latefog::NoteDitherFade(false);
                            }
                        } else {
                            lod::fadesource::NoteBlended();
                            ::wxl_modern_m2::render::latefog::NoteDitherFade(false);
                        }
                    } else if (lod::FadeTwin(effect)) {
                        if (g_switches.unitAlphaBlend && lod::fadesource::UnitFaded(model)) {
                            // A piece of armour sits in a level band while the body does not: its Bayer door, whether
                            // the mix's or the alpha's, is the dots left on a helmet or shoulders.
                            // Draw one level from half the band on, as an effect without a twin is drawn, and leave the
                            // unit's alpha to the client's blend: no screen door on a transparent unit at all.
                            if ((role == lod::fade::Role::kEnter) != (choice.mix >= 0.5f)) {
                                continue;
                            }
                            role = lod::fade::Role::kNone;
                            lod::fadesource::NoteBlended();
                            ::wxl_modern_m2::render::latefog::NoteDitherFade(false);
                        } else {
                            if (!lod::fade::DrawsAlpha(role, choice.mix, alpha)) {
                                continue;   // this level keeps no pixel of the model's share
                            }
                            traceScreen = true;

                            fadeAlpha = alpha;
                            transparent = 0;
                            alpha = 1.0f;
                            ::wxl_modern_m2::render::latefog::NoteDitherFade(true);
                        }
                    } else {
                        ::wxl_modern_m2::render::latefog::NoteDitherFade(false);
                    }
                }
                lod::fadesource::NoteDecision(model, traceAlpha, traceRole, choice.mix, traceScreen);

                if (role != lod::fade::Role::kNone) {
                    // A semi-transparent batch (a faded unit/creature/item, a batch with ownAlpha < 1, or a blended material)
                    // must never get a 4x4 Bayer screen door in a LOD cross-fade: draw the active level whole from the midpoint on.
                    if (!(g_switches.unitAlphaBlend && transparent)) {
                        if (CShaderEffect* twin = lod::FadeTwin(effect)) {
                            effect = twin;
                            dithered = true;
                        }
                    }
                    if (!dithered) {
                        if ((role == lod::fade::Role::kEnter) != (choice.mix >= 0.5f)) {
                            continue;
                        }
                        role = lod::fade::Role::kNone;
                    }
                }

                if (choice.levels) {
                    lod::NoteBatch(levelIndex, section->m_indexCount / 3u, baseTriangles, choice.role[pass], dithered);
                }

                M2Element* element = TSGrowableArray_M2Element_New(&(self->m_elements));

                if (!element) {
                    return 0;
                }

                // A batch of a level combines with the same model's at the same level: the level rides in m_index
                // (lod/Track.hpp, LevelIndex), which the client's doodad key reads. A batch of a fade is drawn alone, its
                // role and mix in m_doodadKey (which only the combined batches use).
                const bool fadingBatch = !projected && role != lod::fade::Role::kNone;
                const uint32_t tag = !fadingBatch ? 0u
                                     : ditherMix >= 0.0f ? lod::Tag(levelIndex, role, ditherMix, false)
                                                         : lod::Tag(levelIndex, role, choice.mix, choice.mirrored, fadeAlpha);
                const bool combinable = !projected && stock::CM2Model_IsBatchDoodadCompatible(model, nullptr, batch) && !transparent;

                if (projected) {
                    element->m_type = 1;
                } else if (fadingBatch || !combinable) {
                    element->m_type = 0;
                } else {
                    element->m_type = 2;
                }

                element->m_doodadKey = tag;

                element->m_model = model;
                element->m_flags = 0;

                if (transparent == 1 && above && below && !projected) {
                    element->m_flags = 2;
                }

                if (optimized) {
                    element->m_flags |= 4;
                }

                element->m_alpha = alpha;
                element->m_index = projected ? i : lod::LevelIndex(i, levelIndex);
                element->m_priorityPlane = batch->m_priorityPlane;
                element->m_batch = batch;
                element->m_skinSection = section;
                element->m_effect = effect;
                stock::CM2Scene_ComputeElementShaders(element);

                // The draw counts (lod/Models.hpp): this batch as listed, and the profile's it stands for (the leaving level
                // of a fade stands for none: the profile alone draws one batch).
                if (choice.levels) {
                    const uint32_t levelInstances = level && !projectedBatch ? level->maxInstances : model->m_shared->m_maxInstances;
                    const bool profileCombinable = !projected && stock::CM2Model_IsBatchDoodadCompatible(model, nullptr, profileBatch) &&
                                                   !transparent;
                    lod::NoteElement(self, *element, combinable && !fadingBatch, levelIndex ? levelInstances : model->m_shared->m_maxInstances,
                                     choice.role[pass] == lod::fade::Role::kLeave ? nullptr : profileBatch, profileCombinable,
                                     model->m_shared->m_maxInstances);
                } else if (!projected) {
                    lod::NoteElement(self, *element, combinable, model->m_shared->m_maxInstances, profileBatch, combinable,
                                     model->m_shared->m_maxInstances);
                }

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

        ss::Mark(ss::kList);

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
            const lod::Particles particleLevels = lod::ParticleLevels(self, model);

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

                if (!emitter && g_switches.emitterGuard) {
                    continue; // left out by AnimateParticlesMT (EmitterGuard)
                }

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

                // An emitter LDV1 leaves out at the model's levels (its bone's flag): drawn at the share of the levels that
                // keep it (the element's alpha, as the client's own distance fade of a doodad), none at a level without it.
                if (particleLevels.Any() && particle->m_boneIndex < data->m_bones.m_count) {
                    const float share = particleLevels.Share(
                        reinterpret_cast<const M2CompBone*>(static_cast<uintptr_t>(data->m_bones.m_offset))[particle->m_boneIndex].m_flags);
                    alpha *= share;
                    if (alpha < 0.000099999997f) {
                        continue;
                    }
                }
                C3Vector position = [&] { C3Vector wxl_r; stock::op_mul_004C21B0(&wxl_r, particle->m_position, model->m_boneMatrices[particle->m_boneIndex]); return wxl_r; }();
                float depth = position.z * position.z + position.y * position.y + position.x * position.x;

                stock::CM2Scene_AddParticleElement(self, nullptr, emitter, model, depth, alpha, split, elementIndex, additiveCount);

                for (uint32_t j = 0; j < emitter->m_childEmitterCount; j++) {
                    stock::CM2Scene_AddParticleElement(self, nullptr, emitter->m_childEmitters[j], model, depth, alpha, split, elementIndex, additiveCount);
                }
            }
        }

        ss::Mark(ss::kParticles);

        uint32_t doodadCount = self->m_doodadElements.m_count;
        // InstancedRuns (render/InstanceLights.hpp): 0 no run, 1 the client's table, 2 every key met.
        namespace il = ::wxl_modern_m2::render::instancelights;
        const int runsMode = il::Runs();

        if (doodadCount > 1 && runsMode == 0) {
            // Every combinable batch its own key: each drawn alone (what one slot gave).
            for (uint32_t i = 0; i < doodadCount; i++) {
                uint32_t index = self->m_doodadElements.m_data[i];
                self->m_elements.m_data[index].m_doodadKey = index;
            }
        } else if (doodadCount > 1) {
            // MapLightInstances: a key shared only by models lit by the same point lights and the same sun and shadow
            // state, so a run's single lighting is each of its models' own.
            const bool byLights = il::On();
            const auto sameKey = [&](uint32_t index, uint32_t other, const CM2Lighting* lights) {
                return !stock::CM2Scene_SortDoodad(index, other, self) &&
                       (!byLights || (il::SameLights(lights, self->m_elements.m_data[other].m_model->m_currentLighting) &&
                                      il::SameZone(lights, self->m_elements.m_data[other].m_model->m_currentLighting)));
            };

            if (runsMode == 1) {
                // The client's own table (Wow.exe 0x00821A20): 251 slots, a key past them takes its start slot over.
                memset(stock::s_doodadHash, 0xFF, sizeof(uint32_t) * stock::kDoodadHashSlots);

                for (uint32_t i = 0; i < doodadCount; i++) {
                    uint32_t index = self->m_doodadElements.m_data[i];
                    M2Element* element = &self->m_elements.m_data[index];
                    const CM2Lighting* lights = element->m_model ? element->m_model->m_currentLighting : nullptr;
                    uint32_t start = (stock::HashDoodadElement(element) ^ (byLights ? il::LightsHash(lights) : 0u)) % stock::kDoodadHashSlots;
                    uint32_t slot = start;

                    while (true) {
                        if (++slot >= stock::kDoodadHashSlots) {
                            slot = 0;
                        }

                        uint32_t other = stock::s_doodadHash[slot];

                        if (other == 0xFFFFFFFF || slot == start) {
                            stock::s_doodadHash[slot] = index;
                            break;
                        }

                        if (sameKey(index, other, lights)) {
                            break;
                        }
                    }

                    self->m_elements.m_data[index].m_doodadKey = stock::s_doodadHash[slot];
                }
            } else {
                // A table of our own, at least twice the batches: every key keeps its slot, so every batch finds the
                // batches of its key (the client's 251 slots fill in a city, each batch then walking them all), and the
                // same runs form wherever its table has room.
                static std::vector<uint32_t> table;
                uint32_t bits = 9;

                while ((1u << bits) < doodadCount * 2) {
                    bits++;
                }

                table.assign(size_t{1} << bits, 0xFFFFFFFFu);
                const uint32_t mask = (1u << bits) - 1;

                for (uint32_t i = 0; i < doodadCount; i++) {
                    uint32_t index = self->m_doodadElements.m_data[i];
                    M2Element* element = &self->m_elements.m_data[index];
                    const CM2Lighting* lights = element->m_model ? element->m_model->m_currentLighting : nullptr;
                    uint32_t slot = ((stock::HashDoodadElement(element) ^ (byLights ? il::LightsHash(lights) : 0u)) * 0x9E3779B1u) >> (32 - bits);
                    uint32_t key = index;

                    while (true) {
                        uint32_t other = table[slot];

                        if (other == 0xFFFFFFFF) {
                            table[slot] = index;
                            break;
                        }

                        if (sameKey(index, other, lights)) {
                            key = other;
                            break;
                        }

                        slot = (slot + 1) & mask;
                    }

                    element->m_doodadKey = key;
                }
            }
        }

        stock::M2HeapSort(stock::CM2Scene_SortDoodadProxy, self->m_doodadElements.m_data, doodadCount, self);

        uint32_t out = 0;
        uint32_t batchesInRuns = 0;
        uint32_t runCount = 0;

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
                batchesInRuns += j - i;
                runCount++;
                i = j;
            }
        }

        TSGrowableArray_unsigned_int_SetCount(&(self->m_doodadElements), out);
        lod::NoteGroups(self, self->m_elements.m_data, self->m_doodadElements.m_data, out);
        ss::Mark(ss::kRuns);

        stock::M2HeapSort(stock::CM2Scene_SortOpaque, self->m_passElements[0].m_data, self->m_passElements[0].m_count, self);
        stock::M2HeapSort(stock::CM2Scene_SortTransparent, self->m_passElements[1].m_data, self->m_passElements[1].m_count, self);
        stock::M2HeapSort(stock::CM2Scene_SortTransparent, self->m_passElements[2].m_data, self->m_passElements[2].m_count, self);

        if ((self->m_cache->m_flags & 0x80) && additiveCount > 1) {
            stock::CM2Scene_SortAdditiveParticleElements(self, nullptr, 1);
            stock::CM2Scene_SortAdditiveParticleElements(self, nullptr, 2);
        }

        ss::Mark(ss::kSorts);
        ss::End(listedModels, self->m_elements.m_count, doodadCount, runCount, batchesInRuns);

        return 1;
    }
}
