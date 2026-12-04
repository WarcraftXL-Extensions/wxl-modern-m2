// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Model::SetPrimaryBoneSequence: newer sequences' blend-in and blend-out.

// baseline: gen/CM2Model_SetPrimaryBoneSequence.gen.cpp 0xcb31e6a0a026fb9f

#include "gen/Types.gen.hpp"
#include "native/Records.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/CM2Model.hpp"

namespace wxl_modern_m2::native
{
    using namespace wxl_modern_m2::gen;

    namespace
    {
        namespace stock
        {
            inline const auto CM2Model_SetupBoneSequence = reinterpret_cast<void(__fastcall*)(CM2Model*, void*, uint16_t, M2SequenceFallback, uint32_t, float, M2ModelBoneSeq *)>(::wxl::offsets::CM2Model::SetupBoneSequence);
        }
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

    // CM2Model::SetPrimaryBoneSequence, Wow.exe 0x00826C40 (thiscall).
    void __fastcall CM2Model_SetPrimaryBoneSequence(CM2Model* self, void* /* edx */, uint16_t sequenceIndex, uint16_t boneIndex, M2SequenceFallback fallback, uint32_t time, float speed, int32_t blend)
    {
        M2ModelBone* bone = &self->m_bones[boneIndex];
        M2Sequence* sequence = &M2Array_M2Sequence_operator(&(self->m_shared->m_data->m_sequences), sequenceIndex);

        if (blend) {
            if (!bone->m_sequence.m_finished || sequenceIndex != bone->m_sequence.m_sequenceIndex) {
                float weight = 0.0f;

                if (bone->m_secondarySequence.m_sequenceIndex != 0xFFFF) {
                    float t = (bone->m_blendEndTime - self->m_scene->m_time) * bone->m_invBlendDuration;

                    if (t >= 0.0f) {
                        weight = t <= 1.0f ? t * ((3.0f - (t + t)) * t) : 1.0f;
                    }
                }

                if (bone->m_secondarySequence.m_sequenceIndex == 0xFFFF || weight * bone->m_blendWeightMax <= 0.5f) {
                    const uint32_t blendTime = BlendTime(*self->m_shared->m_data, *sequence, bone->m_sequence.m_sequenceIndex);
                    bone->m_secondarySequence = bone->m_sequence;
                    bone->m_blendEndTime = blendTime + self->m_scene->m_time;
                    bone->m_invBlendDuration = blendTime ? 1.0f / blendTime : 1.0f;
                    bone->m_blendWeightMax = 1.0f;
                }
            }
        } else {
            bone->m_secondarySequence.m_sequenceIndex = 0xFFFF;
        }

        stock::CM2Model_SetupBoneSequence(self, nullptr, sequenceIndex, fallback, time, speed, &bone->m_sequence);

        if (bone->m_sequence.m_startTime == bone->m_sequence.m_endTime || ((sequence->m_flags & 1) && static_cast<int32_t>(bone->m_sequence.m_endTime - self->m_scene->m_time) <= 0)) {
            bone->m_sequence.m_finished = 1;
        }

        if (!bone->m_animListPrev) {
            bone->m_animListPrev = &self->m_animListHead;
            bone->m_animListNext = self->m_animListHead;

            if (self->m_animListHead != 0xFFFF) {
                self->m_bones[self->m_animListHead].m_animListPrev = &bone->m_animListNext;
            }

            self->m_animListHead = boneIndex;
        }
    }
}
