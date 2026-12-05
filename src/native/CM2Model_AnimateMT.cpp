// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Model_AnimateMT: one frame of a model's animation, the part the animation workers run. Once a frame (a model
// already stamped with its scene's frame is left alone): the drawn and particle bits and the frame of reference its
// attach parent gives it, its colours and alphas from its parent's (or its own tint alone), its global loops' times,
// its model-view matrix and squared scale, the time it was frozen; then its bones, its tracks, its particles and its
// attached models, which the client's own functions animate (they call this one back for each child).
//
// Beside that, a character's model fades in after it is composed (character::spawnfade), a 3D cloak of a skeleton of
// its own follows its character's animation (character::items::collections), a character's skinned models take its
// bone matrices (character::skinned), bones of flag 0x400 are driven by the physics, the face's procedural bone
// products are counted, and the bones another extension poses (wxl.m2.bone-pose) take its poses.
//
// Values written from two operations or more are computed in double from the floats read and rounded once to single
// on the write, as the client's x87 code does at 53 bits.
//
// Runs on two workers at once and again from its children: nothing here outlives the call.

#include "native/CM2Model_AnimateMT.hpp"
#include "native/Natives.hpp"

#include "character/items/ItemCollections.hpp"
#include "character/looks/FaceBones.hpp"
#include "character/looks/SkinnedModels.hpp"
#include "character/sheet/SpawnFade.hpp"
#include "physics/Physics.hpp"

#include <cstdint>

#if defined(__clang__)
#pragma STDC FP_CONTRACT OFF
#endif

namespace wxl_modern_m2::native
{
    namespace
    {
        using namespace client;
        namespace off = ::wxl::offsets;
        namespace animate = detail::model_animate;
        namespace collections = character::items::collections;

        // CM2Model::m_fFlags.
        constexpr uint32_t kInitialized = 0x1;
        constexpr uint32_t kDrawn = 0x8;                 ///< drawn this frame
        constexpr uint32_t kDrawnUnderParent = 0x80;     ///< drawn when its parent is
        constexpr uint32_t kHasActiveParticles = 0x400;  ///< set again by the particles below
        constexpr uint32_t kParticles = 0x10000;         ///< its particles shown
        constexpr uint32_t kParticlesUnderParent = 0x20000;
        constexpr uint32_t kOwnEmissive = 0x80000;       ///< the parent's emissive colour not added
        constexpr uint32_t kOwnAlpha = 0x100000;         ///< the parent's effective alpha not taken
        // M2Data::m_flags: the model's own tint alone.
        constexpr uint32_t kLocalTint = 0x4;
        // CM2Model::m_flags of a parent whose children measure their own squared scale.
        constexpr uint32_t kChildScale = 0x1;

        /// The drawn and particle bits a child takes from its attach parent, and its frame of reference.
        void FollowParent(CM2Model* self, const CM2Model* parent)
        {
            uint32_t flags = self->m_fFlags;
            const bool drawn = (parent->m_fFlags & kDrawn) && (flags & kDrawnUnderParent);
            flags = drawn ? flags | kDrawn : flags & ~kDrawn;
            const bool particles = (parent->m_fFlags & kParticles) && (flags & kParticlesUnderParent);
            flags = particles ? flags | kParticles : flags & ~kParticles;
            self->m_fFlags = flags;
            self->m_frameOfReference = parent->m_frameOfReference;
        }

        /// The model's colours and alphas: its own tints, the parent's colours and alphas received.
        void Colors(CM2Model* self, const M2Data* data, const C3Vector& diffuse, const C3Vector& emissive, float alpha, float alpha2)
        {
            const float fade = self->m_fadeAlpha * character::spawnfade::Factor(self);
            if (data->m_flags & kLocalTint)
            {
                self->m_effectiveAlpha = fade;
                self->m_diffuseColor = {self->m_diffuseTintR, self->m_diffuseTintG, self->m_diffuseTintB};
                self->m_alpha = self->m_baseAlpha * fade;
                self->m_emissiveColor = {self->m_emissiveTintR, self->m_emissiveTintG, self->m_emissiveTintB};
                return;
            }
            self->m_diffuseColor = {diffuse.x * self->m_diffuseTintR, diffuse.y * self->m_diffuseTintG, diffuse.z * self->m_diffuseTintB};
            self->m_emissiveColor = {self->m_emissiveTintR, self->m_emissiveTintG, self->m_emissiveTintB};
            self->m_effectiveAlpha = (self->m_fFlags & kOwnAlpha) ? fade : alpha * fade;
            self->m_alpha = static_cast<float>(static_cast<double>(self->m_baseAlpha) * alpha2 * fade);
            if (!(self->m_fFlags & kOwnEmissive))
            {
                self->m_emissiveColor.x = self->m_emissiveColor.x + emissive.x;
                self->m_emissiveColor.y = self->m_emissiveColor.y + emissive.y;
                self->m_emissiveColor.z = self->m_emissiveColor.z + emissive.z;
            }
        }

        /// Each global loop's time: the scene's time since the model's loop origin, modulo the loop's length.
        void Loops(CM2Model* self, const M2Data* data)
        {
            const uint32_t elapsed = self->m_scene->m_time - self->m_loopOrigin;
            for (uint32_t i = 0; i < data->m_loops.m_count; ++i)
            {
                const uint32_t length = animate::RecordAt<const M2Loop>(data->m_loops, i).m_length;
                self->m_loops[i] = static_cast<int32_t>(length ? elapsed % length : 0u);
            }
        }

        /// The model-view matrix and the squared scale (its translation's squared length, or its parent's).
        void ModelView(CM2Model* self, const C44Matrix& view, const CM2Model* parent)
        {
            animate::Multiply(self->m_matrixF4, self->m_worldTransform, view);
            if (parent && !(parent->m_flags & kChildScale))
            {
                self->m_scaleSq = parent->m_scaleSq;
                return;
            }
            const C44Matrix& m = self->m_matrixF4;
            const double x = m.d0, y = m.d1, z = m.d2;
            self->m_scaleSq = static_cast<float>((x * x + y * y) + z * z);
        }

        /// The time the model was frozen since its last animation (0 for the first or with the scene's clock at 0);
        /// its last animation time moved to now.
        uint32_t Freeze(CM2Model* self)
        {
            const uint32_t now = self->m_scene->m_time;
            if (!self->m_lastAnimTime || !now)
                return 0;
            const uint32_t frozen = now - self->m_lastAnimTime;
            self->m_lastAnimTime = now;
            return frozen;
        }
    }

    void __fastcall CM2Model_AnimateMT(CM2Model* self, void* /*edx*/, const C44Matrix* view, const C3Vector& diffuse,
                                       const C3Vector& emissive, float alpha, float alpha2)
    {
        if (!(self->m_fFlags & kInitialized) || self->m_frameStamp == self->m_scene->m_frameStamp)
            return;
        M2Data* data = self->m_shared->m_data;
        CM2Model* parent = self->m_attachParent;
        if (parent)
        {
            FollowParent(self, parent);
            if (self->m_attachmentId == collections::kBackAttachment)
                collections::FollowAnimation(self, parent);
        }

        Colors(self, data, diffuse, emissive, alpha, alpha2);
        Loops(self, data);
        ModelView(self, *view, parent);
        const uint32_t frozen = Freeze(self);

        const animate::BonePass bones = animate::AnimateBones(self, data, frozen);
        if (bones.products)
            character::face::CountProducts(bones.products);
        if (parent && character::skinned::IsLink(self->m_attachmentId))
            character::skinned::Follow(self, parent);
        if (bones.physicsBone && physics::On())
            physics::Animate(self);
        if (parent && self->m_attachmentId == collections::kBackAttachment)
            collections::TraceAnimation(self);

        animate::AnimateTracks(self, data);
        self->m_fFlags &= ~kHasActiveParticles;

        if (data->m_particles.m_count)
            animate::ModelStep(off::CM2Model::AnimateParticlesMT, self);
        if (self->m_attachments || self->m_attachList)
            animate::ModelStep(off::CM2Model::AnimateAttachmentsMT, self);
        // Last: the particles and the children above still see the model's former frame.
        self->m_frameStamp = self->m_scene->m_frameStamp;
    }
}
