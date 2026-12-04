// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Model::AnimateMT: newer cameras in the client's layout.

// baseline: gen/CM2Model_AnimateMT.gen.cpp 0x636070e7c19ebaf3

#include "native/CM2Model_AnimateMT.hpp"
#include "character/looks/FaceBones.hpp"
#include "character/items/ItemCollections.hpp"
#include "character/looks/SkinnedModels.hpp"
#include "character/sheet/SpawnFade.hpp"
#include "physics/Physics.hpp"

namespace wxl_modern_m2::native
{
    using namespace wxl_modern_m2::gen;
    using namespace detail::model_animate;

    // CM2Model::AnimateMT, Wow.exe 0x0082F0F0 (thiscall).
    void __fastcall CM2Model_AnimateMT(CM2Model* self, void* /* edx */, const C44Matrix * view, const C3Vector & diffuse, const C3Vector & emissive, float alpha, float alpha2)
    {
        uint32_t flags = self->m_fFlags;

        if (!(flags & 1) || self->m_frameStamp == self->m_scene->m_frameStamp) {
            return;
        }

        M2Data* data = self->m_shared->m_data;
        CM2Model* parent = self->m_attachParent;

        if (parent) {
            uint32_t drawn = (parent->m_fFlags & 8) && (flags & 0x80);
            self->m_fFlags = (self->m_fFlags & ~8u) | (drawn << 3);
            uint32_t particles = (parent->m_fFlags & 0x10000) && (self->m_fFlags & 0x20000);
            self->m_fFlags = (self->m_fFlags & ~0x10000u) | (particles << 16);
            self->m_frameOfReference = parent->m_frameOfReference;

            // A 3D cloak of a skeleton of its own at the back: its character's animation, asked before its bones
            // (character/items/ItemCollections.hpp).
            if (self->m_attachmentId == character::items::collections::kBackAttachment) {
                character::items::collections::FollowAnimation(self, parent);
            }
        }

        const float fadeAlpha = self->m_fadeAlpha * character::spawnfade::Factor(self);

        if (data->m_flags & 4) {
            self->m_effectiveAlpha = fadeAlpha;
            self->m_diffuseColor.x = self->m_diffuseTintR;
            self->m_diffuseColor.y = self->m_diffuseTintG;
            self->m_diffuseColor.z = self->m_diffuseTintB;
            self->m_alpha = self->m_baseAlpha * fadeAlpha;
            self->m_emissiveColor.x = self->m_emissiveTintR;
            self->m_emissiveColor.y = self->m_emissiveTintG;
            self->m_emissiveColor.z = self->m_emissiveTintB;
        } else {
            self->m_diffuseColor.x = diffuse.x * self->m_diffuseTintR;
            self->m_diffuseColor.y = self->m_diffuseTintG * diffuse.y;
            self->m_diffuseColor.z = self->m_diffuseTintB * diffuse.z;
            self->m_emissiveColor.x = self->m_emissiveTintR;
            self->m_emissiveColor.y = self->m_emissiveTintG;
            self->m_emissiveColor.z = self->m_emissiveTintB;

            uint32_t current = self->m_fFlags;

            if (current & 0x100000) {
                self->m_effectiveAlpha = fadeAlpha;
            } else {
                self->m_effectiveAlpha = alpha * fadeAlpha;
            }

            self->m_alpha = self->m_baseAlpha * alpha2 * fadeAlpha;

            if (!(current & 0x80000)) {
                self->m_emissiveColor.x = emissive.x + self->m_emissiveColor.x;
                self->m_emissiveColor.y = emissive.y + self->m_emissiveColor.y;
                self->m_emissiveColor.z = emissive.z + self->m_emissiveColor.z;
            }
        }

        for (uint32_t i = 0; i < data->m_loops.m_count; i++) {
            uint32_t length = M2Array_M2Loop_operator(&(data->m_loops), i).m_length;
            uint32_t time = 0;

            if (length) {
                time = (self->m_scene->m_time - self->m_loopOrigin) % length;
            }

            self->m_loops[i] = time;
        }

        C44Matrix_op_set(&(self->m_matrixF4), [&] { C44Matrix wxl_r; stock::op_mul_004C1F00(&wxl_r, self->m_worldTransform, *view); return wxl_r; }());

        CM2Model* attachParent = self->m_attachParent;

        if (!attachParent || (attachParent->m_flags & 1)) {
            self->m_scaleSq = self->m_matrixF4.d2 * self->m_matrixF4.d2 + self->m_matrixF4.d1 * self->m_matrixF4.d1 + self->m_matrixF4.d0 * self->m_matrixF4.d0;
        } else {
            self->m_scaleSq = attachParent->m_scaleSq;
        }

        uint32_t delta = 0;

        if (self->m_lastAnimTime && self->m_scene->m_time) {
            uint32_t time = self->m_scene->m_time;
            delta = time - self->m_lastAnimTime;
            self->m_lastAnimTime = time;
        }

        // The bones' procedural transforms applied below (a retail face's bones), for the log.
        uint32_t proceduralProducts = 0;
        // A bone physics drives (flag 0x400, kinematic_bone): the model's rig is simulated once its bones
        // are done (physics/Physics.hpp).
        uint32_t physicsBones = 0;

        AnimateBones(self, data, delta, proceduralProducts, physicsBones);

        if (proceduralProducts) {
            character::face::CountProducts(proceduralProducts);
        }

        // A character's skinned model (character/looks/SkinnedModels.hpp), animated here from its character's
        // AnimateAttachmentsMT: its bones, done above as the file has them, are its character's of this frame.
        if (parent && character::skinned::IsLink(self->m_attachmentId)) {
            character::skinned::Follow(self, parent);
        }

        // Its rig's moving bodies, simulated in the world and written back to their bones (only this model's: a
        // collection's are its copies of its character's, made just above, so that its bodies hang from the
        // character's pose of this frame).
        if (physicsBones && physics::On()) {
            physics::Animate(self);
        }

        // What a 3D cloak of a skeleton of its own plays after its character's animation was asked.
        if (parent && self->m_attachmentId == character::items::collections::kBackAttachment) {
            character::items::collections::TraceAnimation(self);
        }

        AnimateTracks(self, data);

        self->m_fFlags &= ~0x400u;

        if (data->m_particles.m_count) {
            stock::CM2Model_AnimateParticlesMT(self, nullptr);
        }

        if (self->m_attachments || self->m_attachList) {
            stock::CM2Model_AnimateAttachmentsMT(self, nullptr);
        }

        self->m_frameStamp = self->m_scene->m_frameStamp;
    }
}
