// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Model::SetPrimaryBoneSequence: newer sequences' blend-in and blend-out.

#include "client/Types.hpp"
#include "format/Newer.hpp"
#include "native/Natives.hpp"
#include "bind/Records.hpp"

#include <cstring>

namespace wxl_modern_m2::native
{
    using namespace wxl_modern_m2::client;

    // CM2Model::SetPrimaryBoneSequence, Wow.exe 0x00826C40 (thiscall): the client's own, then a crossfade it starts on
    // a newer model timed by the two blend times of its sequences (bind::BlendTime) instead of the entered sequence's field
    // read whole.
    void __fastcall CM2Model_SetPrimaryBoneSequence(CM2Model* self, void* /* edx */, uint16_t sequenceIndex, uint16_t boneIndex,
                                                    M2SequenceFallback fallback, uint32_t time, float speed, int32_t blend)
    {
        M2ModelBone& bone = self->m_bones[boneIndex];
        const M2ModelBoneSeq left = bone.m_sequence;
        g_original.setPrimaryBoneSequence(self, nullptr, sequenceIndex, boneIndex, fallback, time, speed, blend);

        const M2Data& data = *self->m_shared->m_data;
        if (!blend || data.m_version < format::kFirstNewer)
            return;
        // A crossfade the client started: the sequence left kept whole as the secondary one, its end the entered
        // sequence's field after the scene's time, the weight's ceiling one.
        const auto* sequences = reinterpret_cast<const M2Sequence*>(static_cast<uintptr_t>(data.m_sequences.m_offset));
        const M2Sequence& entered = sequences[sequenceIndex];
        const uint32_t now = self->m_scene->m_time;
        if (std::memcmp(&bone.m_secondarySequence, &left, sizeof left) != 0 || bone.m_blendEndTime != entered.m_blendTime + now ||
            bone.m_blendWeightMax != 1.0f)
            return;
        const uint32_t blendTime = bind::BlendTime(data, entered, left.m_sequenceIndex);
        bone.m_blendEndTime = blendTime + now;
        bone.m_invBlendDuration = blendTime ? 1.0f / blendTime : 1.0f;
    }
}
