// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Model::AnimateMT: newer cameras in the client's layout.

// baseline: gen/CM2Model_AnimateMT.gen.cpp 0x636070e7c19ebaf3

#include "character/FaceBones.hpp"
#include "character/ItemCollections.hpp"
#include "character/SpawnFade.hpp"
#include "character/SkinnedModels.hpp"
#include "gen/Types.gen.hpp"
#include "native/Newer.hpp"
#include "native/Records.hpp"
#include "physics/Physics.hpp"
#include "render/LightAttenuation.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/C3Vector.hpp"
#include "wxl/offsets/C44Matrix.hpp"
#include "wxl/offsets/CM2Model.hpp"
#include "wxl/offsets/free/M.hpp"
#include "wxl/offsets/free/O.hpp"

namespace wxl_modern_m2::native
{
    using namespace wxl_modern_m2::gen;

    namespace
    {
        namespace stock
        {
            inline const auto op_mul_004C1F00 = reinterpret_cast<C44Matrix*(__cdecl*)(C44Matrix*, const C44Matrix &, const C44Matrix &)>(::wxl::offsets::operator_mul_4C1F00);
            inline const auto C44Matrix_op_set = reinterpret_cast<C44Matrix &(__fastcall*)(C44Matrix*, void*, const C44Matrix &)>(::wxl::offsets::C44Matrix::operator_assign);
            inline const auto op_mul_004C21B0 = reinterpret_cast<C3Vector*(__cdecl*)(C3Vector*, const C3Vector &, const C44Matrix &)>(::wxl::offsets::operator_mul_4C21B0);
            inline const auto C3Vector_NormalizeSafe = reinterpret_cast<void(__fastcall*)(C3Vector*, void*)>(::wxl::offsets::C3Vector::NormalizeSafe);
            inline const auto M2AnimateTrack_00828680 = reinterpret_cast<void(__cdecl*)(CM2Model *, M2ModelBone *, const M2Track_M2CompQuat &, M2ModelTrack_C4Quaternion &, const C4Quaternion &)>(::wxl::offsets::M2AnimateTrack_M2CompQuat_C4Quaternion);
            inline const auto C44Matrix_ctor = reinterpret_cast<void(__fastcall*)(C44Matrix*, void*, const C4Quaternion &)>(::wxl::offsets::C44Matrix::ctor_4C1DE0);
            inline const auto M2AnimateTrack_0082B0A0 = reinterpret_cast<void(__cdecl*)(CM2Model *, M2ModelBone *, const M2Track_C3Vector &, M2ModelTrack_C3Vector &, const C3Vector &)>(::wxl::offsets::M2AnimateTrack_C3Vector_C3Vector);
            inline const auto C44Matrix_Scale = reinterpret_cast<void(__fastcall*)(C44Matrix*, void*, const C3Vector &)>(::wxl::offsets::C44Matrix::Scale);
            inline const auto C44Matrix_op_mul_set = reinterpret_cast<C44Matrix &(__fastcall*)(C44Matrix*, void*, const C44Matrix &)>(::wxl::offsets::C44Matrix::operator_mul_assign);
            inline const auto C44Matrix_Translate = reinterpret_cast<void(__fastcall*)(C44Matrix*, void*, const C3Vector &)>(::wxl::offsets::C44Matrix::Translate);
            inline const auto M2AnimateTrack_0082AF40 = reinterpret_cast<void(__cdecl*)(CM2Model *, M2ModelBone *, const M2Track_fixed16 &, M2ModelTrack_float &, const float &)>(::wxl::offsets::M2AnimateTrack_fixed16_float);
            inline const auto CM2Model_AnimateTextureTransformsMT = reinterpret_cast<void(__fastcall*)(CM2Model*, void*)>(::wxl::offsets::CM2Model::AnimateTextureTransformsMT);
            inline const auto M2AnimateTrack_0082B270 = reinterpret_cast<void(__cdecl*)(CM2Model *, M2ModelBone *, const M2Track_unsignedchar &, M2ModelTrack_unsignedchar &, const uint8_t &)>(::wxl::offsets::M2AnimateTrack_uint8_t_uint8_t);
            inline const auto M2AnimateTrack_0082B340 = reinterpret_cast<void(__cdecl*)(CM2Model *, M2ModelBone *, const M2Track_float &, M2ModelTrack_float &, const float &)>(::wxl::offsets::M2AnimateTrack_float_float);
            inline const auto M2AnimateSplineTrack_0082B460 = reinterpret_cast<void(__cdecl*)(CM2Model *, M2ModelBone *, const M2Track_M2SplineKey_C3Vector &, M2ModelTrack_C3Vector &, const C3Vector &)>(::wxl::offsets::M2AnimateSplineTrack_M2SplineKey_C3Vector_C3Vector);
            inline const auto M2AnimateSplineTrack_0082B8A0 = reinterpret_cast<void(__cdecl*)(CM2Model *, M2ModelBone *, const M2Track_M2SplineKey_float &, M2ModelTrack_float &, const float &)>(::wxl::offsets::M2AnimateSplineTrack_M2SplineKey_float_float);
            inline const auto M2AnimateTrack_0082BB50 = reinterpret_cast<void(__cdecl*)(CM2Model *, M2ModelBone *, const M2Track_unsignedshort &, M2ModelTrack_unsignedshort &, const uint16_t &)>(::wxl::offsets::M2AnimateTrack_uint16_t_uint16_t);
            inline const auto CM2Model_AnimateParticlesMT = reinterpret_cast<void(__fastcall*)(CM2Model*, void*)>(::wxl::offsets::CM2Model::AnimateParticlesMT);
            inline const auto CM2Model_AnimateAttachmentsMT = reinterpret_cast<void(__fastcall*)(CM2Model*, void*)>(::wxl::offsets::CM2Model::AnimateAttachmentsMT);
        }
    }

    // C3Vector::C3Vector, inlined in Wow.exe: a function of its own here.
    static void __cdecl C3Vector_ctor(C3Vector* self)
    {
        self->x = 0.0f;
        self->y = 0.0f;
        self->z = 0.0f;
    }

    // C3Vector::C3Vector, inlined in Wow.exe: a function of its own here.
    static void __cdecl C3Vector_ctor(C3Vector* self, float x, float y, float z)
    {
        self->x = x;
        self->y = y;
        self->z = z;
    }

    // M2Array<M2Loop>::Data, inlined in Wow.exe: a function of its own here.
    static M2Loop * __cdecl M2Array_M2Loop_Data(M2Array_M2Loop* self)
    {
        using T [[maybe_unused]] = M2Loop;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2Loop>::operator[], inlined in Wow.exe: a function of its own here.
    static M2Loop & __cdecl M2Array_M2Loop_operator(M2Array_M2Loop* self, uint32_t index)
    {
        using T [[maybe_unused]] = M2Loop;
        return M2Array_M2Loop_Data(const_cast<M2Array_M2Loop*>(self))[index];
    }

    // C44Matrix::operator=, inlined in Wow.exe: a function of its own here.
    static C44Matrix & __cdecl C44Matrix_op_set(C44Matrix* self, const C44Matrix & m)
    {
        self->a0 = m.a0;
        self->a1 = m.a1;
        self->a2 = m.a2;
        self->a3 = m.a3;
        self->b0 = m.b0;
        self->b1 = m.b1;
        self->b2 = m.b2;
        self->b3 = m.b3;
        self->c0 = m.c0;
        self->c1 = m.c1;
        self->c2 = m.c2;
        self->c3 = m.c3;
        self->d0 = m.d0;
        self->d1 = m.d1;
        self->d2 = m.d2;
        self->d3 = m.d3;
        return *self;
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

    // M2Array<M2CompBone>::Data, inlined in Wow.exe: a function of its own here.
    static M2CompBone * __cdecl M2Array_M2CompBone_Data(M2Array_M2CompBone* self)
    {
        using T [[maybe_unused]] = M2CompBone;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2CompBone>::operator[], inlined in Wow.exe: a function of its own here.
    static M2CompBone & __cdecl M2Array_M2CompBone_operator(M2Array_M2CompBone* self, uint32_t index)
    {
        using T [[maybe_unused]] = M2CompBone;
        return M2Array_M2CompBone_Data(const_cast<M2Array_M2CompBone*>(self))[index];
    }

    // M2Array<M2Sequence>::Data, inlined in Wow.exe: a function of its own here.
    static M2Sequence * __cdecl M2Array_M2Sequence_Data(M2Array_M2Sequence* self)
    {
        using T [[maybe_unused]] = M2Sequence;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2Sequence>::operator[], inlined in Wow.exe: a function of its own here.
    static M2Sequence & __cdecl M2Array_M2Sequence_operator(M2Array_M2Sequence* self, uint32_t index)
    {
        using T [[maybe_unused]] = M2Sequence;
        return M2Array_M2Sequence_Data(const_cast<M2Array_M2Sequence*>(self))[index];
    }

    // M2Array<M2Array<unsigned int>>::Data, inlined in Wow.exe: a function of its own here.
    static M2Array_unsignedint * __cdecl M2Array_M2Array_Data(M2Array_M2Array_unsignedint* self)
    {
        using T [[maybe_unused]] = M2Array_unsignedint;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2Array<unsigned int>>::operator[], inlined in Wow.exe: a function of its own here.
    static M2Array_unsignedint & __cdecl M2Array_M2Array_operator(M2Array_M2Array_unsignedint* self, uint32_t index)
    {
        using T [[maybe_unused]] = M2Array_unsignedint;
        return M2Array_M2Array_Data(const_cast<M2Array_M2Array_unsignedint*>(self))[index];
    }

    // M2Array<M2Color>::Data, inlined in Wow.exe: a function of its own here.
    static M2Color * __cdecl M2Array_M2Color_Data(M2Array_M2Color* self)
    {
        using T [[maybe_unused]] = M2Color;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2Color>::operator[], inlined in Wow.exe: a function of its own here.
    static M2Color & __cdecl M2Array_M2Color_operator(M2Array_M2Color* self, uint32_t index)
    {
        using T [[maybe_unused]] = M2Color;
        return M2Array_M2Color_Data(const_cast<M2Array_M2Color*>(self))[index];
    }

    // M2Array<M2TextureWeight>::Data, inlined in Wow.exe: a function of its own here.
    static M2TextureWeight * __cdecl M2Array_M2TextureWeight_Data(M2Array_M2TextureWeight* self)
    {
        using T [[maybe_unused]] = M2TextureWeight;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2TextureWeight>::operator[], inlined in Wow.exe: a function of its own here.
    static M2TextureWeight & __cdecl M2Array_M2TextureWeight_operator(M2Array_M2TextureWeight* self, uint32_t index)
    {
        using T [[maybe_unused]] = M2TextureWeight;
        return M2Array_M2TextureWeight_Data(const_cast<M2Array_M2TextureWeight*>(self))[index];
    }

    // M2Array<M2Light>::Data, inlined in Wow.exe: a function of its own here.
    static M2Light * __cdecl M2Array_M2Light_Data(M2Array_M2Light* self)
    {
        using T [[maybe_unused]] = M2Light;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2Light>::operator[], inlined in Wow.exe: a function of its own here.
    static M2Light & __cdecl M2Array_M2Light_operator(M2Array_M2Light* self, uint32_t index)
    {
        using T [[maybe_unused]] = M2Light;
        return M2Array_M2Light_Data(const_cast<M2Array_M2Light*>(self))[index];
    }

    // M2Array<M2Camera>::Data, inlined in Wow.exe: a function of its own here.
    static M2Camera * __cdecl M2Array_M2Camera_Data(M2Array_M2Camera* self)
    {
        using T [[maybe_unused]] = M2Camera;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2Camera>::operator[], inlined in Wow.exe: a function of its own here.
    static M2Camera & __cdecl M2Array_M2Camera_operator(M2Array_M2Camera* self, uint32_t index)
    {
        using T [[maybe_unused]] = M2Camera;
        return M2Array_M2Camera_Data(const_cast<M2Array_M2Camera*>(self))[index];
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
            // (character/ItemCollections.hpp).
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

        C44Matrix parentTransform = [&] { C44Matrix wxl_t; C44Matrix_ctor(&wxl_t); return wxl_t; }();
        C44Matrix local = [&] { C44Matrix wxl_t; C44Matrix_ctor(&wxl_t); return wxl_t; }();
        C3Vector scale = [&] { C3Vector wxl_t; C3Vector_ctor(&wxl_t); return wxl_t; }();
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

        for (uint32_t i = 0; i < data->m_bones.m_count; i++) {
            M2ModelBone* bone = &self->m_bones[i];
            M2CompBone* boneData = &M2Array_M2CompBone_operator(&(data->m_bones), i);

            if (bone->m_sequence.m_sequenceIndex != 0xFFFF) {
                if (self->m_lastAnimTime) {
                    bone->m_sequence.m_startTime += delta;
                    bone->m_sequence.m_endTime += delta;
                }

                uint32_t now = self->m_scene->m_time;
                M2Sequence* sequence = &M2Array_M2Sequence_operator(&(data->m_sequences), bone->m_sequence.m_sequenceIndex);
                uint32_t time;

                if ((sequence->m_flags & 1) && static_cast<int32_t>(bone->m_sequence.m_endTime - now) <= 0) {
                    int32_t elapsed = bone->m_sequence.m_endTime - bone->m_sequence.m_startTime;
                    int32_t current = static_cast<int32_t>(elapsed * bone->m_sequence.m_speed) + bone->m_sequence.m_startOffset;

                    if (current < 0) {
                        time = 0;
                    } else if (static_cast<uint32_t>(current) > sequence->m_duration) {
                        time = sequence->m_duration;
                    } else {
                        time = current;
                    }
                } else {
                    if ((sequence->m_flags & 1) && static_cast<int32_t>(bone->m_sequence.m_startTime - now) > 0) {
                        now = bone->m_sequence.m_startTime;
                    }

                    uint32_t duration = sequence->m_duration;
                    time = 0;

                    if (duration) {
                        int32_t elapsed = now - bone->m_sequence.m_startTime;
                        time = static_cast<uint32_t>(static_cast<int32_t>(elapsed * bone->m_sequence.m_speed) + bone->m_sequence.m_startOffset) % duration;
                    }
                }

                bone->m_sequence.m_currentTime = time;
                bone->m_sequence.m_animIndex = bone->m_sequence.m_sequenceIndex;
                bone->m_sequence.m_sourceBoneIndex = i;
            } else {
                uint16_t parentIndex = boneData->m_parentIndex;

                if (parentIndex >= data->m_bones.m_count) {
                    if (i) {
                        bone->m_sequence.m_currentTime = self->m_bones->m_sequence.m_currentTime;
                        bone->m_sequence.m_animIndex = self->m_bones->m_sequence.m_animIndex;
                        bone->m_sequence.m_sourceBoneIndex = self->m_bones->m_sequence.m_sourceBoneIndex;
                    }
                } else {
                    M2ModelBone* parentBone = &self->m_bones[parentIndex];
                    bone->m_sequence.m_currentTime = parentBone->m_sequence.m_currentTime;
                    bone->m_sequence.m_animIndex = parentBone->m_sequence.m_animIndex;
                    bone->m_sequence.m_sourceBoneIndex = parentBone->m_sequence.m_sourceBoneIndex;
                }
            }

            if (bone->m_secondarySequence.m_sequenceIndex == 0xFFFF) {
                uint16_t parentIndex = boneData->m_parentIndex;

                if (parentIndex >= data->m_bones.m_count) {
                    if (!i) {
                        bone->m_secondarySequence.m_currentTime = bone->m_sequence.m_currentTime;
                        bone->m_secondarySequence.m_animIndex = bone->m_sequence.m_animIndex;
                    } else {
                        bone->m_secondarySequence.m_currentTime = self->m_bones->m_secondarySequence.m_currentTime;
                        bone->m_secondarySequence.m_animIndex = self->m_bones->m_secondarySequence.m_animIndex;
                    }
                } else {
                    M2ModelBone* parentBone = &self->m_bones[parentIndex];
                    bone->m_secondarySequence.m_currentTime = parentBone->m_secondarySequence.m_currentTime;
                    bone->m_secondarySequence.m_animIndex = parentBone->m_secondarySequence.m_animIndex;
                }
            } else {
                if (self->m_lastAnimTime) {
                    bone->m_secondarySequence.m_startTime += delta;
                    bone->m_secondarySequence.m_endTime += delta;
                }

                M2Sequence* sequence = &M2Array_M2Sequence_operator(&(data->m_sequences), bone->m_secondarySequence.m_sequenceIndex);
                uint32_t now = self->m_scene->m_time;
                uint32_t time;

                if ((sequence->m_flags & 0x80) && static_cast<int32_t>(bone->m_secondarySequence.m_endTime - now) <= 0) {
                    int32_t elapsed = bone->m_secondarySequence.m_endTime - bone->m_secondarySequence.m_startTime;
                    int32_t current = static_cast<int32_t>(elapsed * bone->m_secondarySequence.m_speed) + bone->m_secondarySequence.m_startOffset;

                    if (current < 0) {
                        time = 0;
                    } else if (static_cast<uint32_t>(current) > sequence->m_duration) {
                        time = sequence->m_duration;
                    } else {
                        time = current;
                    }
                } else {
                    if ((sequence->m_flags & 0x80) && static_cast<int32_t>(bone->m_secondarySequence.m_startTime - now) > 0) {
                        now = bone->m_secondarySequence.m_startTime;
                    }

                    uint32_t duration = sequence->m_duration;
                    time = 0;

                    if (duration) {
                        int32_t elapsed = now - bone->m_secondarySequence.m_startTime;
                        time = static_cast<uint32_t>(static_cast<int32_t>(elapsed * bone->m_secondarySequence.m_speed) + bone->m_secondarySequence.m_startOffset) % duration;
                    }
                }

                bone->m_secondarySequence.m_currentTime = time;
                bone->m_secondarySequence.m_animIndex = bone->m_secondarySequence.m_sequenceIndex;

                if (static_cast<int32_t>(self->m_scene->m_time - bone->m_blendEndTime) >= 0) {
                    bone->m_secondarySequence.m_sequenceIndex = 0xFFFF;
                }
            }

            if (bone->m_sequence.m_sequenceIndex == 0xFFFF && bone->m_secondarySequence.m_sequenceIndex == 0xFFFF) {
                uint16_t parentIndex = boneData->m_parentIndex;

                if (parentIndex < data->m_bones.m_count) {
                    bone->m_blendFactor = self->m_bones[parentIndex].m_blendFactor;
                } else if (i) {
                    bone->m_blendFactor = self->m_bones->m_blendFactor;
                } else {
                    bone->m_blendFactor = 0.0f;
                }
            } else {
                int32_t remaining = bone->m_blendEndTime - self->m_scene->m_time;

                if (remaining <= 0 || (bone->m_sequence.m_currentTime == bone->m_secondarySequence.m_currentTime && bone->m_sequence.m_animIndex == bone->m_secondarySequence.m_animIndex)) {
                    bone->m_blendFactor = 0.0f;
                } else {
                    float t = remaining * bone->m_invBlendDuration;

                    if (t < 0.0f) {
                        bone->m_blendFactor = 0.0f * bone->m_blendWeightMax;
                    } else if (t <= 1.0f) {
                        bone->m_blendFactor = t * ((3.0f - (t + t)) * t) * bone->m_blendWeightMax;
                    } else {
                        bone->m_blendFactor = 1.0f * bone->m_blendWeightMax;
                    }
                }
            }

            uint16_t parentIndex = boneData->m_parentIndex;
            uint32_t boneFlags = boneData->m_flags | bone->m_flags;
            physicsBones |= boneData->m_flags & 0x400;
            const C44Matrix* parentMatrix;

            if (parentIndex == 0xFFFF) {
                parentMatrix = &self->m_matrixF4;
            } else {
                parentMatrix = &self->m_boneMatrices[parentIndex];

                if (boneFlags & 7) {
                    stock::C44Matrix_op_set(&(parentTransform), nullptr, self->m_boneMatrices[parentIndex]);
                    parentMatrix = &parentTransform;
                    C3Vector pivot = [&] { C3Vector wxl_r; stock::op_mul_004C21B0(&wxl_r, boneData->m_pivot, parentTransform); return wxl_r; }();
                    C3Vector& rowA = *reinterpret_cast<C3Vector*>(&parentTransform.a0);
                    C3Vector& rowB = *reinterpret_cast<C3Vector*>(&parentTransform.b0);
                    C3Vector& rowC = *reinterpret_cast<C3Vector*>(&parentTransform.c0);
                    const C44Matrix& world = self->m_matrixF4;

                    switch (boneFlags & 6) {
                        case 2: {
                            stock::C3Vector_NormalizeSafe(&(rowA), nullptr);
                            stock::C3Vector_NormalizeSafe(&(rowB), nullptr);
                            stock::C3Vector_NormalizeSafe(&(rowC), nullptr);
                            float lengthA = sqrtf(world.a2 * world.a2 + world.a1 * world.a1 + world.a0 * world.a0);
                            parentTransform.a0 = parentTransform.a0 * lengthA;
                            parentTransform.a1 = parentTransform.a1 * lengthA;
                            parentTransform.a2 = lengthA * parentTransform.a2;
                            float lengthB = sqrtf(world.b2 * world.b2 + world.b1 * world.b1 + world.b0 * world.b0);
                            parentTransform.b0 = parentTransform.b0 * lengthB;
                            parentTransform.b1 = parentTransform.b1 * lengthB;
                            parentTransform.b2 = lengthB * parentTransform.b2;
                            float lengthC = sqrtf(world.c2 * world.c2 + world.c1 * world.c1 + world.c0 * world.c0);
                            parentTransform.c0 = parentTransform.c0 * lengthC;
                            parentTransform.c1 = parentTransform.c1 * lengthC;
                            parentTransform.c2 = lengthC * parentTransform.c2;
                            break;
                        }

                        case 4: {
                            float lengthA = world.a2 * world.a2 + world.a1 * world.a1 + world.a0 * world.a0;
                            float scaleA = lengthA <= 0.0000099999997f ? 1.0f : sqrtf((parentTransform.a0 * parentTransform.a0 + parentTransform.a2 * parentTransform.a2 + parentTransform.a1 * parentTransform.a1) / lengthA);
                            parentTransform.a0 = world.a0 * scaleA;
                            parentTransform.a1 = world.a1 * scaleA;
                            parentTransform.a2 = scaleA * world.a2;
                            float lengthB = world.b2 * world.b2 + world.b1 * world.b1 + world.b0 * world.b0;
                            float scaleB = lengthB <= 0.0000099999997f ? 1.0f : sqrtf((parentTransform.b2 * parentTransform.b2 + parentTransform.b1 * parentTransform.b1 + parentTransform.b0 * parentTransform.b0) / lengthB);
                            parentTransform.b0 = world.b0 * scaleB;
                            parentTransform.b1 = world.b1 * scaleB;
                            parentTransform.b2 = scaleB * world.b2;
                            float lengthC = world.c2 * world.c2 + world.c1 * world.c1 + world.c0 * world.c0;
                            float scaleC = lengthC <= 0.0000099999997f ? 1.0f : sqrtf((parentTransform.c2 * parentTransform.c2 + parentTransform.c1 * parentTransform.c1 + parentTransform.c0 * parentTransform.c0) / lengthC);
                            parentTransform.c0 = world.c0 * scaleC;
                            parentTransform.c1 = world.c1 * scaleC;
                            parentTransform.c2 = scaleC * world.c2;
                            break;
                        }

                        case 6: {
                            parentTransform.a0 = world.a0;
                            parentTransform.a1 = world.a1;
                            parentTransform.a2 = world.a2;
                            parentTransform.b0 = world.b0;
                            parentTransform.b1 = world.b1;
                            parentTransform.b2 = world.b2;
                            parentTransform.c0 = world.c0;
                            parentTransform.c1 = world.c1;
                            parentTransform.c2 = world.c2;
                            break;
                        }
                    }

                    if (boneFlags & 1) {
                        parentTransform.d0 = world.d0;
                        parentTransform.d1 = world.d1;
                        parentTransform.d2 = world.d2;
                    } else {
                        const C3Vector& p = boneData->m_pivot;
                        float y = p.y * parentTransform.b1 + p.x * parentTransform.a1 + p.z * parentTransform.c1;
                        float z = p.y * parentTransform.b2 + p.x * parentTransform.a2 + p.z * parentTransform.c2;
                        parentTransform.d0 = pivot.x - (p.y * parentTransform.b0 + p.z * parentTransform.c0 + parentTransform.a0 * p.x);
                        parentTransform.d1 = pivot.y - y;
                        parentTransform.d2 = pivot.z - z;
                    }
                }
            }

            int32_t animated = boneFlags & 0x280;
            C44Matrix& boneMatrix = self->m_boneMatrices[i];

            if (animated) {
                if (boneData->m_rotationTrack.m_sequenceTimes.m_count) {
                    uint32_t count = boneData->m_rotationTrack.m_sequenceTimes.m_count;

                    if (count > 1 || (count == 1 && M2Array_M2Array_operator(&(boneData->m_rotationTrack.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                        C4Quaternion rotation;
                        rotation.x = 0.0f;
                        rotation.y = 0.0f;
                        rotation.z = 0.0f;
                        rotation.w = 1.0f;
                        stock::M2AnimateTrack_00828680(self, bone, boneData->m_rotationTrack, bone->m_rotation, rotation);
                    }

                    C44Matrix_op_set(&(local), [&] { C44Matrix wxl_t; stock::C44Matrix_ctor(&wxl_t, nullptr, bone->m_rotation.m_currentValue); return wxl_t; }());
                } else {
                    local.d3 = 1.0f;
                    local.c2 = 1.0f;
                    local.b1 = 1.0f;
                    local.a0 = 1.0f;
                    local.d2 = 0.0f;
                    local.d1 = 0.0f;
                    local.d0 = 0.0f;
                    local.c3 = 0.0f;
                    local.c1 = 0.0f;
                    local.c0 = 0.0f;
                    local.b3 = 0.0f;
                    local.b2 = 0.0f;
                    local.b0 = 0.0f;
                    local.a3 = 0.0f;
                    local.a2 = 0.0f;
                    local.a1 = 0.0f;
                }

                if (boneData->m_scaleTrack.m_sequenceTimes.m_count) {
                    uint32_t count = boneData->m_scaleTrack.m_sequenceTimes.m_count;

                    if (count > 1 || (count == 1 && M2Array_M2Array_operator(&(boneData->m_scaleTrack.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                        C3Vector one = [&] { C3Vector wxl_t; C3Vector_ctor(&wxl_t, 1.0f, 1.0f, 1.0f); return wxl_t; }();
                        stock::M2AnimateTrack_0082B0A0(self, bone, boneData->m_scaleTrack, bone->m_scale, one);
                    }

                    stock::C44Matrix_Scale(&(local), nullptr, bone->m_scale.m_currentValue);
                }

                if ((boneFlags & 0x80) && bone->m_proceduralTransform) {
                    stock::C44Matrix_op_mul_set(&(local), nullptr, *bone->m_proceduralTransform);
                    ++proceduralProducts;
                }

                C3Vector offset = boneData->m_pivot;

                if (boneData->m_translationTrack.m_sequenceTimes.m_count) {
                    uint32_t count = boneData->m_translationTrack.m_sequenceTimes.m_count;

                    if (count > 1 || (count == 1 && M2Array_M2Array_operator(&(boneData->m_translationTrack.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                        C3Vector zero = [&] { C3Vector wxl_t; C3Vector_ctor(&wxl_t, 0.0f, 0.0f, 0.0f); return wxl_t; }();
                        stock::M2AnimateTrack_0082B0A0(self, bone, boneData->m_translationTrack, bone->m_translation, zero);
                    }

                    offset.x = offset.x + bone->m_translation.m_currentValue.x;
                    offset.y = bone->m_translation.m_currentValue.y + offset.y;
                    offset.z = bone->m_translation.m_currentValue.z + offset.z;
                }

                local.d0 = offset.x + local.d0;
                local.d1 = offset.y + local.d1;
                local.d2 = offset.z + local.d2;
                stock::C44Matrix_Translate(&(local), nullptr, C3Vector(-boneData->m_pivot.x, -boneData->m_pivot.y, -boneData->m_pivot.z));
                stock::C44Matrix_op_set(&(boneMatrix), nullptr, [&] { C44Matrix wxl_r; stock::op_mul_004C1F00(&wxl_r, local, *parentMatrix); return wxl_r; }());
            } else {
                stock::C44Matrix_op_set(&(boneMatrix), nullptr, *parentMatrix);
            }

            uint32_t billboard = boneFlags & 0x78;

            if (billboard) {
                C3Vector& rowA = *reinterpret_cast<C3Vector*>(&boneMatrix.a0);
                C3Vector& rowB = *reinterpret_cast<C3Vector*>(&boneMatrix.b0);
                C3Vector& rowC = *reinterpret_cast<C3Vector*>(&boneMatrix.c0);
                scale.x = sqrtf(boneMatrix.a0 * boneMatrix.a0 + boneMatrix.a1 * boneMatrix.a1 + boneMatrix.a2 * boneMatrix.a2);
                scale.y = sqrtf(boneMatrix.b2 * boneMatrix.b2 + boneMatrix.b1 * boneMatrix.b1 + boneMatrix.b0 * boneMatrix.b0);
                scale.z = sqrtf(boneMatrix.c2 * boneMatrix.c2 + boneMatrix.c1 * boneMatrix.c1 + boneMatrix.c0 * boneMatrix.c0);
                const C3Vector& p = boneData->m_pivot;
                C3Vector pivot = [&] { C3Vector wxl_r; stock::op_mul_004C21B0(&wxl_r, p, boneMatrix); return wxl_r; }();

                switch (billboard) {
                    case 8: {
                        if (animated) {
                            rowA.x = local.a1;
                            rowA.y = local.a2;
                            rowA.z = -local.a0;
                            stock::C3Vector_NormalizeSafe(&(rowA), nullptr);
                            rowB.x = local.b1;
                            rowB.y = local.b2;
                            rowB.z = -local.b0;
                            stock::C3Vector_NormalizeSafe(&(rowB), nullptr);
                            rowC.x = local.c1;
                            rowC.y = local.c2;
                            rowC.z = -local.c0;
                            stock::C3Vector_NormalizeSafe(&(rowC), nullptr);
                        } else {
                            rowA.x = 0.0f;
                            rowA.y = 0.0f;
                            rowA.z = -1.0f;
                            rowB.x = 1.0f;
                            rowB.y = 0.0f;
                            rowB.z = 0.0f;
                            rowC.x = 0.0f;
                            rowC.y = 1.0f;
                            rowC.z = 0.0f;
                        }

                        break;
                    }

                    case 16: {
                        stock::C3Vector_NormalizeSafe(&(rowA), nullptr);
                        float x = rowA.x;
                        rowB.x = rowA.y;
                        rowB.y = -x;
                        rowB.z = 0.0f;
                        stock::C3Vector_NormalizeSafe(&(rowB), nullptr);
                        float cx = rowA.z * rowB.y - rowB.z * rowA.y;
                        float cy = rowA.x * rowB.z - rowB.x * rowA.z;
                        rowC.x = cx;
                        rowC.y = cy;
                        rowC.z = rowB.x * rowA.y - rowA.x * rowB.y;
                        break;
                    }

                    case 32: {
                        stock::C3Vector_NormalizeSafe(&(rowB), nullptr);
                        float x = rowB.x;
                        rowA.x = -rowB.y;
                        rowA.y = x;
                        rowA.z = 0.0f;
                        stock::C3Vector_NormalizeSafe(&(rowA), nullptr);
                        float cx = rowA.z * rowB.y - rowB.z * rowA.y;
                        float cy = rowA.x * rowB.z - rowB.x * rowA.z;
                        rowC.x = cx;
                        rowC.y = cy;
                        rowC.z = rowB.x * rowA.y - rowA.x * rowB.y;
                        break;
                    }

                    case 64: {
                        stock::C3Vector_NormalizeSafe(&(rowC), nullptr);
                        float x = rowC.x;
                        rowB.x = rowC.y;
                        rowB.y = -x;
                        rowB.z = 0.0f;
                        stock::C3Vector_NormalizeSafe(&(rowB), nullptr);
                        float ax = rowC.y * rowB.z - rowC.z * rowB.y;
                        float ay = rowB.x * rowC.z - rowB.z * rowC.x;
                        rowA.x = ax;
                        rowA.y = ay;
                        rowA.z = rowB.y * rowC.x - rowB.x * rowC.y;
                        break;
                    }
                }

                stock::C44Matrix_Scale(&(boneMatrix), nullptr, scale);
                float y = boneMatrix.c1 * p.z + boneMatrix.b1 * p.y + boneMatrix.a1 * p.x;
                float z = boneMatrix.c2 * p.z + boneMatrix.b2 * p.y + boneMatrix.a2 * p.x;
                boneMatrix.d0 = pivot.x - (boneMatrix.a0 * p.x + boneMatrix.c0 * p.z + p.y * boneMatrix.b0);
                boneMatrix.d1 = pivot.y - y;
                boneMatrix.d2 = pivot.z - z;
                boneMatrix.a3 = 0.0f;
                boneMatrix.b3 = 0.0f;
                boneMatrix.c3 = 0.0f;
                boneMatrix.d3 = 1.0f;
            }
        }

        if (proceduralProducts) {
            character::face::CountProducts(proceduralProducts);
        }

        // A character's skinned model (character/SkinnedModels.hpp), animated here from its character's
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

        for (uint32_t i = 0; i < data->m_colors.m_count; i++) {
            M2Color* colorData = &M2Array_M2Color_operator(&(data->m_colors), i);
            M2ModelColor* color = &self->m_colors[i];
            uint32_t count = colorData->m_color.m_sequenceTimes.m_count;

            if (count > 1 || (count == 1 && M2Array_M2Array_operator(&(colorData->m_color.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                C3Vector zero = [&] { C3Vector wxl_t; C3Vector_ctor(&wxl_t, 0.0f, 0.0f, 0.0f); return wxl_t; }();
                stock::M2AnimateTrack_0082B0A0(self, self->m_bones, colorData->m_color, color->m_colorTrack, zero);
            }

            count = colorData->m_alpha.m_sequenceTimes.m_count;

            if (count > 1 || (count == 1 && M2Array_M2Array_operator(&(colorData->m_alpha.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                float one = 1.0f;
                stock::M2AnimateTrack_0082AF40(self, self->m_bones, colorData->m_alpha, color->m_alphaTrack, one);
            }
        }

        for (uint32_t i = 0; i < data->m_textureWeights.m_count; i++) {
            M2TextureWeight* weight = &M2Array_M2TextureWeight_operator(&(data->m_textureWeights), i);
            uint32_t count = weight->m_weight.m_sequenceTimes.m_count;

            if (count > 1 || (count == 1 && M2Array_M2Array_operator(&(weight->m_weight.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                float one = 1.0f;
                stock::M2AnimateTrack_0082AF40(self, self->m_bones, weight->m_weight, self->m_textureWeights[i], one);
            }
        }

        if (data->m_textureTransforms.m_count) {
            stock::CM2Model_AnimateTextureTransformsMT(self, nullptr);
        }

        for (uint32_t i = 0; i < data->m_lights.m_count; i++) {
            M2ModelLight* light = &self->m_lights[i];
            M2Light* lightData = &M2Array_M2Light_operator(&(data->m_lights), i);

            if (light->m_enabled) {
                if (lightData->m_visibility.m_sequenceTimes.m_count) {
                    uint8_t visible = 1;
                    stock::M2AnimateTrack_0082B270(self, &self->m_bones[lightData->m_bone], lightData->m_visibility, light->m_visibilityTrack, visible);
                }
            }

            if ((!light->m_enabled || !light->m_visibilityTrack.m_currentValue) && self->m_uint90) {
                continue;
            }

            uint32_t count = lightData->m_ambientIntensity.m_sequenceTimes.m_count;

            if (count > 1 || (count == 1 && M2Array_M2Array_operator(&(lightData->m_ambientIntensity.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                float zero = 0.0f;
                stock::M2AnimateTrack_0082B340(self, &self->m_bones[lightData->m_bone], lightData->m_ambientIntensity, light->m_ambientIntensityTrack, zero);
            }

            count = lightData->m_ambientColor.m_sequenceTimes.m_count;

            if (count > 1 || (count == 1 && M2Array_M2Array_operator(&(lightData->m_ambientColor.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                C3Vector zero = [&] { C3Vector wxl_t; C3Vector_ctor(&wxl_t, 0.0f, 0.0f, 0.0f); return wxl_t; }();
                stock::M2AnimateTrack_0082B0A0(self, &self->m_bones[lightData->m_bone], lightData->m_ambientColor, light->m_ambientColorTrack, zero);
                float intensity = light->m_ambientIntensityTrack.m_currentValue * self->m_effectiveAlpha;
                light->m_light.m_ambColor.x = light->m_ambientColorTrack.m_currentValue.x * intensity;
                light->m_light.m_ambColor.y = light->m_ambientColorTrack.m_currentValue.y * intensity;
                light->m_light.m_ambColor.z = intensity * light->m_ambientColorTrack.m_currentValue.z;
            }

            count = lightData->m_diffuseIntensity.m_sequenceTimes.m_count;

            if (count > 1 || (count == 1 && M2Array_M2Array_operator(&(lightData->m_diffuseIntensity.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                float zero = 0.0f;
                stock::M2AnimateTrack_0082B340(self, &self->m_bones[lightData->m_bone], lightData->m_diffuseIntensity, light->m_diffuseIntensityTrack, zero);
            }

            count = lightData->m_diffuseColor.m_sequenceTimes.m_count;

            if (count > 1 || (count == 1 && M2Array_M2Array_operator(&(lightData->m_diffuseColor.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                C3Vector zero = [&] { C3Vector wxl_t; C3Vector_ctor(&wxl_t, 0.0f, 0.0f, 0.0f); return wxl_t; }();
                stock::M2AnimateTrack_0082B0A0(self, &self->m_bones[lightData->m_bone], lightData->m_diffuseColor, light->m_diffuseColorTrack, zero);
                float intensity = light->m_diffuseIntensityTrack.m_currentValue * self->m_effectiveAlpha;
                light->m_light.m_dirColor.x = intensity * light->m_diffuseColorTrack.m_currentValue.x;
                light->m_light.m_dirColor.y = light->m_diffuseColorTrack.m_currentValue.y * intensity;
                light->m_light.m_dirColor.z = intensity * light->m_diffuseColorTrack.m_currentValue.z;
            }

            // A newer model's point light reaches as far as its file says (render/LightAttenuation.hpp): the
            // client keeps every model light at 0, 0.7, 0.03 and never reads these two tracks. Off, or a reach the file
            // does not give: the client's terms.
            if (lightData->m_type == 1 && data->m_version >= kFirstNewer) {
                render::Attenuation terms;
                if (g_switches.newerLightAttenuation) {
                    count = lightData->m_attenuationStart.m_sequenceTimes.m_count;
                    if (count > 1 || (count == 1 && M2Array_M2Array_operator(&(lightData->m_attenuationStart.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                        float zero = 0.0f;
                        stock::M2AnimateTrack_0082B340(self, &self->m_bones[lightData->m_bone], lightData->m_attenuationStart, light->m_attenuationStartTrack, zero);
                    }
                    count = lightData->m_attenuationEnd.m_sequenceTimes.m_count;
                    if (count > 1 || (count == 1 && M2Array_M2Array_operator(&(lightData->m_attenuationEnd.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                        float zero = 0.0f;
                        stock::M2AnimateTrack_0082B340(self, &self->m_bones[lightData->m_bone], lightData->m_attenuationEnd, light->m_attenuationEndTrack, zero);
                    }
                    render::FileAttenuation(light->m_attenuationStartTrack.m_currentValue,
                                            light->m_attenuationEndTrack.m_currentValue, terms);
                }
                light->m_light.m_constantAttenuation = terms.constant;
                light->m_light.m_linearAttenuation = terms.linear;
                light->m_light.m_quadraticAttenuation = terms.quadratic;
            }
        }

        for (uint32_t i = 0; i < data->m_cameras.m_count; i++) {
            M2Camera cameraLocal{};
            M2Camera* cameraData = CameraAt(self->m_shared, data, i, cameraLocal); // the client's layout
            M2ModelCamera* camera = &self->m_cameras[i];
            uint32_t count = cameraData->m_positions.m_sequenceTimes.m_count;

            if (count > 1 || (count == 1 && M2Array_M2Array_operator(&(cameraData->m_positions.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                C3Vector zero = [&] { C3Vector wxl_t; C3Vector_ctor(&wxl_t, 0.0f, 0.0f, 0.0f); return wxl_t; }();
                stock::M2AnimateSplineTrack_0082B460(self, self->m_bones, cameraData->m_positions, camera->m_positionTrack, zero);
            }

            count = cameraData->m_targetPositions.m_sequenceTimes.m_count;

            if (count > 1 || (count == 1 && M2Array_M2Array_operator(&(cameraData->m_targetPositions.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                C3Vector zero = [&] { C3Vector wxl_t; C3Vector_ctor(&wxl_t, 0.0f, 0.0f, 0.0f); return wxl_t; }();
                stock::M2AnimateSplineTrack_0082B460(self, self->m_bones, cameraData->m_targetPositions, camera->m_targetTrack, zero);
            }

            count = cameraData->m_roll.m_sequenceTimes.m_count;

            if (count > 1 || (count == 1 && M2Array_M2Array_operator(&(cameraData->m_roll.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                float zero = 0.0f;
                stock::M2AnimateSplineTrack_0082B8A0(self, self->m_bones, cameraData->m_roll, camera->m_rollTrack, zero);
            }
        }

        for (uint32_t i = 0; i < data->m_ribbons.m_count; i++) {
            M2Ribbon* ribbonData = &M2Array_M2Ribbon_operator(&(data->m_ribbons), i);
            M2ModelRibbon* ribbon = &self->m_ribbons[i];
            uint32_t count = ribbonData->m_visibilityTrack.m_sequenceTimes.m_count;

            if (count > 1 || (count == 1 && M2Array_M2Array_operator(&(ribbonData->m_visibilityTrack.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                uint8_t visible = 1;
                stock::M2AnimateTrack_0082B270(self, &self->m_bones[ribbonData->m_boneIndex], ribbonData->m_visibilityTrack, ribbon->m_visibilityTrack, visible);
            }

            count = ribbonData->m_colorTrack.m_sequenceTimes.m_count;

            if (count > 1 || (count == 1 && M2Array_M2Array_operator(&(ribbonData->m_colorTrack.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                C3Vector zero = [&] { C3Vector wxl_t; C3Vector_ctor(&wxl_t, 0.0f, 0.0f, 0.0f); return wxl_t; }();
                stock::M2AnimateTrack_0082B0A0(self, &self->m_bones[ribbonData->m_boneIndex], ribbonData->m_colorTrack, ribbon->m_colorTrack, zero);
            }

            count = ribbonData->m_alphaTrack.m_sequenceTimes.m_count;

            if (count > 1 || (count == 1 && M2Array_M2Array_operator(&(ribbonData->m_alphaTrack.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                float one = 1.0f;
                stock::M2AnimateTrack_0082AF40(self, &self->m_bones[ribbonData->m_boneIndex], ribbonData->m_alphaTrack, ribbon->m_alphaTrack, one);
            }

            count = ribbonData->m_heightAboveTrack.m_sequenceTimes.m_count;

            if (count > 1 || (count == 1 && M2Array_M2Array_operator(&(ribbonData->m_heightAboveTrack.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                float zero = 0.0f;
                stock::M2AnimateTrack_0082B340(self, &self->m_bones[ribbonData->m_boneIndex], ribbonData->m_heightAboveTrack, ribbon->m_heightAboveTrack, zero);
            }

            count = ribbonData->m_heightBelowTrack.m_sequenceTimes.m_count;

            if (count > 1 || (count == 1 && M2Array_M2Array_operator(&(ribbonData->m_heightBelowTrack.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                float zero = 0.0f;
                stock::M2AnimateTrack_0082B340(self, &self->m_bones[ribbonData->m_boneIndex], ribbonData->m_heightBelowTrack, ribbon->m_heightBelowTrack, zero);
            }

            count = ribbonData->m_textureSlotTrack.m_sequenceTimes.m_count;

            if (count > 1 || (count == 1 && M2Array_M2Array_operator(&(ribbonData->m_textureSlotTrack.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                uint16_t zero = 0;
                stock::M2AnimateTrack_0082BB50(self, &self->m_bones[ribbonData->m_boneIndex], ribbonData->m_textureSlotTrack, ribbon->m_textureSlotTrack, zero);
            }
        }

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
