// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Model::AnimateMT: the bones' sequence times, blend factors and matrices.

#include "native/CM2Model_AnimateMT.hpp"

namespace wxl_modern_m2::native::detail::model_animate
{
    void AnimateBones(CM2Model* self, M2Data* data, uint32_t delta, uint32_t& proceduralProducts, uint32_t& physicsBones)
    {
        C44Matrix parentTransform = [&] { C44Matrix wxl_t; C44Matrix_ctor(&wxl_t); return wxl_t; }();
        C44Matrix local = [&] { C44Matrix wxl_t; C44Matrix_ctor(&wxl_t); return wxl_t; }();
        C3Vector scale = [&] { C3Vector wxl_t; C3Vector_ctor(&wxl_t); return wxl_t; }();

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
    }
}
