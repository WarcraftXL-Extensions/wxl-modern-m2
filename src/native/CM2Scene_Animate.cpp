// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Scene_Animate: one frame of a model scene. The frame's hooks run first (the scene statistics; for the world's
// scene, or for any scene while there is none, the face bones, skinned models, physics and wind; then, for every scene,
// the physics' per-scene count and the levels of detail's frame). The scene's view is the view stack's current matrix
// moved by the opposite of the camera's position, and its inverse is taken with the client's matrix functions. The root
// models of the animation list are animated (AnimateMT or AnimateMTSimple; when the cache asks for threads, spread over
// the animation pool with this thread, or shared with the client's worker thread without the pool), then AnimateST'd in
// list order; the list is emptied, each model lit as it leaves. The
// element and index arrays are emptied (their storage kept), and the draw list, the particle list, the instanced runs
// and the sorts follow (CM2Scene_AnimateDraw.cpp, CM2Scene_AnimatePost.cpp). Returns 1, or 0 when an element could not
// be added.

#include "native/CM2Scene_Animate.hpp"

#include "animate/AnimateThreads.hpp"
#include "bind/Newer.hpp"
#include "character/looks/FaceBones.hpp"
#include "character/looks/SkinnedModels.hpp"
#include "lod/FadeSource.hpp"
#include "lod/Models.hpp"
#include "physics/Physics.hpp"
#include "render/SceneStats.hpp"
#include "wind/Wind.hpp"

#include <cstdint>
#include <vector>

namespace wxl_modern_m2::native
{
    namespace
    {
        using namespace client;
        using namespace scene;
        namespace stats = render::scenestats;

        inline constexpr uint32_t kSimpleAnimation = 0x1000;   ///< CM2Model::m_fFlags: animated by AnimateMTSimple

        /// The frame's hooks, before anything of the scene is touched.
        void FrameHooks(CM2Scene* self)
        {
            const CM2Scene* world = WorldScene();
            stats::Begin(world == self);
            if (world == self || !world)
            {
                character::face::Frame();
                character::skinned::Frame();
                physics::Frame();
                wind::ClientSeen();
            }
            physics::SceneAnimated();
            lod::BeginFrame(self);
            stats::Mark(stats::kLevelsFrame);
        }

        /// m_view: the view stack's current matrix moved by -cameraPos; m_viewInv: its inverse.
        void MakeView(CM2Scene* self, const C3Vector& cameraPos)
        {
            CGxDevice* device = *reinterpret_cast<CGxDevice* const*>(off::g_theGxDevicePtr);
            const CGxMatrixStack& stack = device->m_xforms[GxXform_View];
            At<AssignFn>(off::C44Matrix::operator_assign)(&self->m_view, nullptr, &stack.m_mtx[stack.m_level]);
            const C3Vector move{-cameraPos.x, -cameraPos.y, -cameraPos.z};
            At<TranslateFn>(off::C44Matrix::Translate)(&self->m_view, nullptr, &move);
            const float determinant = At<DeterminantFn>(off::C44Matrix::Determinant)(&self->m_view, nullptr);
            alignas(16) C44Matrix inverse{};
            At<InverseFn>(off::C44Matrix::Inverse)(&self->m_view, nullptr, &inverse, determinant);
            At<AssignFn>(off::C44Matrix::operator_assign)(&self->m_viewInv, nullptr, &inverse);
        }

        /// The multi-threaded part of a root's animation, in the scene's view, unscaled, untinted, whole.
        void AnimateRoot(CM2Scene* self, CM2Model* model)
        {
            if (model->m_attachParent)
                return;
            const C3Vector one{1.0f, 1.0f, 1.0f};
            const C3Vector zero{0.0f, 0.0f, 0.0f};
            const uintptr_t at = (model->m_fFlags & kSimpleAnimation) ? off::CM2Model::AnimateMTSimple : off::CM2Model::AnimateMT;
            At<AnimateMTFn>(at)(model, nullptr, &self->m_view, one, zero, 1.0f, 1.0f);
        }

        /// The roots of the animation list handed to the pool, in list order (the main thread's only).
        std::vector<CM2Model*> g_roots;

        /// What each of the pool's items reads: the scene, and its roots.
        struct Roots
        {
            CM2Scene* scene;
            CM2Model* const* models;
        };

        void AnimateRootItem(void* context, uint32_t index)
        {
            const Roots& roots = *static_cast<const Roots*>(context);
            AnimateRoot(roots.scene, roots.models[index]);
        }

        /// Every root over the animation pool and this thread (animate/AnimateThreads.hpp), all animated when it returns.
        void AnimatePooled(CM2Scene* self)
        {
            g_roots.clear();
            for (CM2Model* model = self->m_animateList; model; model = model->m_animateNext)
                if (!model->m_attachParent)
                    g_roots.push_back(model);
            Roots roots{self, g_roots.data()};
            animate::threads::Run(&AnimateRootItem, &roots, static_cast<uint32_t>(g_roots.size()));
        }

        /// The animation list: its roots animated, then each model taken out and lit.
        void AnimateModels(CM2Scene* self)
        {
            CM2Cache* cache = self->m_cache;
            if ((cache->m_flags & kCacheThreads) && animate::threads::On())
            {
                // The pool in place of the client's worker: neither started nor waited for.
                AnimatePooled(self);
            }
            else if (cache->m_flags & kCacheThreads)
            {
                // The worker animates the second link, the fourth...; this thread the first, the third...
                At<BeginThreadFn>(off::CM2Cache::BeginThread)(cache, nullptr, off::CM2Scene::AnimateThread, self);
                bool mine = true;
                for (CM2Model* model = self->m_animateList; model; model = model->m_animateNext, mine = !mine)
                    if (mine)
                        AnimateRoot(self, model);
                At<WaitThreadFn>(off::CM2Cache::WaitThread)(cache, nullptr);
            }
            else
            {
                for (CM2Model* model = self->m_animateList; model; model = model->m_animateNext)
                    AnimateRoot(self, model);
            }
            stats::Mark(stats::kAnimateMT);

            const bool unitAlphaBlend = bind::g_switches.unitAlphaBlend;
            for (CM2Model* model = self->m_animateList; model; model = model->m_animateNext)
            {
                if (model->m_attachParent)
                    continue;
                if (unitAlphaBlend)
                    lod::fadesource::Propagate(model);
                At<AnimateSTFn>(off::CM2Model::AnimateST)(model, nullptr);
            }
            stats::Mark(stats::kAnimateST);

            while (self->m_animateList)
            {
                CM2Model* model = TakeHead(self->m_animateList, &CM2Model::m_animatePrev, &CM2Model::m_animateNext);
                At<ModelFn>(off::CM2Model::SetupLighting)(model, nullptr);
            }
            stats::Mark(stats::kLighting);
        }
    }

    int32_t __fastcall CM2Scene_Animate(CM2Scene* self, void* edx, const C3Vector& cameraPos)
    {
        (void)edx;
        ++self->m_frameStamp;
        FrameHooks(self);

        uint32_t& optFlags = *reinterpret_cast<uint32_t*>(off::CM2Scene::s_optFlags);
        const uint32_t opt = self->m_cache->m_flags & kCacheOptMask;
        if (optFlags != opt)
            optFlags = opt;

        MakeView(self, cameraPos);
        AnimateModels(self);

        self->m_doodadElements.m_count = 0;
        for (TSGrowableArray_unsignedint& pass : self->m_passElements)
            pass.m_count = 0;
        self->m_elements.m_count = 0;

        scene::Frame frame;
        if (!scene::ListDrawModels(self, frame))
            return 0;
        stats::Mark(stats::kList);
        scene::ListParticles(self, frame);
        stats::Mark(stats::kParticles);
        if (!scene::GatherRuns(self, frame))
            return 0;
        stats::Mark(stats::kRuns);
        scene::SortPasses(self, frame);
        stats::Mark(stats::kSorts);
        stats::End(frame.models, self->m_elements.m_count, frame.doodads, frame.runs, frame.inRuns);
        return 1;
    }
}
