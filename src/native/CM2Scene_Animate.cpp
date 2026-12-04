// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Scene::Animate: particles at their model's stride, a newer model's batches of effect 0 drawn, its fade effects left out while HideFadeEffects is on.

// baseline: gen/CM2Scene_Animate.gen.cpp 0x5123a9e6d0fb4546

#include "native/CM2Scene_Animate.hpp"
#include "character/looks/FaceBones.hpp"
#include "character/looks/SkinnedModels.hpp"
#include "lod/FadeSource.hpp"
#include "lod/Models.hpp"
#include "bind/Newer.hpp"
#include "format/Newer.hpp"
#include "physics/Physics.hpp"
#include "render/SceneStats.hpp"
#include "wind/Wind.hpp"

namespace wxl_modern_m2::native
{
    using namespace wxl_modern_m2::gen;
    using namespace detail::scene_animate;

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
                if (bind::g_switches.unitAlphaBlend)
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
        if (!BuildElements(self, elementIndex, listedModels)) {
            return 0;
        }

        ss::Mark(ss::kList);

        uint32_t additiveCount = 0;

        BuildParticles(self, elementIndex, additiveCount);

        ss::Mark(ss::kParticles);

        SortElements(self, additiveCount, listedModels);

        return 1;
    }
}
