// SPDX-License-Identifier: GPL-3.0-or-later
// The native stock test's primary bone sequence: the wrapper laid over Wow.exe's SetPrimaryBoneSequence beside Wow.exe's own, on a client model and on a newer one with blend-in and blend-out times.

#pragma once

    /// SetupBoneSequence without the client's C runtime (its repeat count is drawn by rand): the sequence entered at
    /// the scene's time less `time`, for its duration, once.
    void __fastcall SetupStub(CM2Model* model, void*, uint16_t sequenceIndex, M2SequenceFallback, uint32_t time, float speed,
                              M2ModelBoneSeq* out)
    {
        const auto* sequences = reinterpret_cast<const M2Sequence*>(static_cast<uintptr_t>(model->m_shared->m_data->m_sequences.m_offset));
        out->m_sequenceIndex = sequenceIndex;
        out->m_finished = 0;
        out->m_startTime = model->m_scene->m_time - time;
        out->m_endTime = out->m_startTime + sequences[sequenceIndex].m_duration;
        out->m_speed = speed;
        out->m_repeatCount = 1;
    }

    using PrimarySequenceFn = decltype(&wxl_modern_m2::native::CM2Model_SetPrimaryBoneSequence);

    constexpr uint32_t kBoneSceneTime = 5000;

    /// A model of two bones on a scene, its shared model's three sequences of model version `version` and blend
    /// fields `blendTimes`; each bone in sequence 0, no secondary sequence, out of the animated list.
    struct BoneRig
    {
        std::unique_ptr<uint8_t[]> scene = std::make_unique<uint8_t[]>(sizeof(CM2Scene));
        std::unique_ptr<uint8_t[]> shared = std::make_unique<uint8_t[]>(sizeof(CM2Shared));
        std::unique_ptr<uint8_t[]> data = std::make_unique<uint8_t[]>(sizeof(M2Data));
        std::unique_ptr<uint8_t[]> memory = std::make_unique<uint8_t[]>(sizeof(CM2Model));
        M2Sequence sequences[3]{};
        M2ModelBone bones[2]{};

        BoneRig(uint32_t version, const uint32_t (&blendTimes)[3])
        {
            auto* d = reinterpret_cast<M2Data*>(data.get());
            d->m_version = version;
            d->m_sequences.m_count = 3;
            d->m_sequences.m_offset = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(sequences));
            for (uint32_t i = 0; i < 3; ++i)
            {
                sequences[i].m_duration = 1000 * (i + 1);
                sequences[i].m_blendTime = blendTimes[i];
            }
            reinterpret_cast<CM2Shared*>(shared.get())->m_data = d;
            reinterpret_cast<CM2Scene*>(scene.get())->m_time = kBoneSceneTime;
            CM2Model* m = Model();
            m->m_scene = reinterpret_cast<CM2Scene*>(scene.get());
            m->m_shared = reinterpret_cast<CM2Shared*>(shared.get());
            m->m_bones = bones;
            m->m_animListHead = 0xFFFF;
            for (M2ModelBone& bone : bones)
            {
                bone.m_sequence.m_sequenceIndex = 0;
                bone.m_secondarySequence.m_sequenceIndex = 0xFFFF;
            }
        }
        BoneRig(const BoneRig&) = delete;
        BoneRig& operator=(const BoneRig&) = delete;

        CM2Model* Model() { return reinterpret_cast<CM2Model*>(memory.get()); }

        /// The bones and the animated list's head as bytes, each bone's link back into the list written as where it
        /// points in its own rig (1 the head, 2 and on a byte of the bones), so that two rigs compare.
        std::vector<uint8_t> Bytes()
        {
            M2ModelBone copy[2];
            std::memcpy(copy, bones, sizeof copy);
            const auto head = reinterpret_cast<uintptr_t>(&Model()->m_animListHead);
            const auto first = reinterpret_cast<uintptr_t>(bones);
            for (M2ModelBone& b : copy)
            {
                const auto at = reinterpret_cast<uintptr_t>(b.m_animListPrev);
                b.m_animListPrev = reinterpret_cast<uint16_t*>(!at ? 0 : at == head ? 1 : at - first + 2);
            }
            std::vector<uint8_t> out(sizeof copy + sizeof(uint16_t));
            std::memcpy(out.data(), copy, sizeof copy);
            std::memcpy(out.data() + sizeof copy, &Model()->m_animListHead, sizeof(uint16_t));
            return out;
        }
    };

    /// One call of SetPrimaryBoneSequence beside the client's: the wrapper laid over Wow.exe's entry on rig `a`, Wow.exe's
    /// own on rig `b` after Unstub, both from the state `prime` gives bone `bone`.
    template <class Prime>
    void SideBySide(BoneRig& a, BoneRig& b, uint16_t sequence, uint16_t bone, int32_t blend, Prime&& prime)
    {
        prime(a.bones[bone]);
        prime(b.bones[bone]);
        const auto entry = reinterpret_cast<PrimarySequenceFn>(off::CM2Model::SetPrimaryBoneSequence);
        stock::Stub(off::CM2Model::SetupBoneSequence, reinterpret_cast<const void*>(&SetupStub));
        stock::Stub(off::CM2Model::SetPrimaryBoneSequence, reinterpret_cast<const void*>(&PrimarySequenceRelay));
        entry(a.Model(), nullptr, sequence, bone, M2SequenceFallback{}, 0, 1.0f, blend);
        stock::Unstub(off::CM2Model::SetPrimaryBoneSequence);
        entry(b.Model(), nullptr, sequence, bone, M2SequenceFallback{}, 0, 1.0f, blend);
        stock::Unstub(off::CM2Model::SetupBoneSequence);
    }

    /// A case of SetPrimaryBoneSequence: the sequence entered, the bone, the blend flag, the bone's state before.
    struct BoneCase
    {
        const char* what;
        uint16_t sequence, bone;
        int32_t blend;
        void (*prime)(M2ModelBone&);
        bool fades;           ///< whether the client starts a crossfade
        uint32_t newerBlend;  ///< the crossfade's time on the newer model: the longer of the blend-out left and the blend-in entered
    };

    void PrimaryBoneSequences()
    {
        const BoneCase cases[] = {
            {"a crossfade from no secondary sequence", 1, 0, 1, [](M2ModelBone&) {}, true, 700},
            {"no blend", 1, 0, 0, [](M2ModelBone&) {}, false, 0},
            {"a crossfade under way, its weight above half", 1, 0, 1,
             [](M2ModelBone& b) {
                 b.m_secondarySequence.m_sequenceIndex = 2;
                 b.m_blendEndTime = kBoneSceneTime + 1000;
                 b.m_invBlendDuration = 1.0f / 1000;
                 b.m_blendWeightMax = 1.0f;
             },
             false, 0},
            {"a crossfade at its end, from sequence 2 on the second bone", 1, 1, 1,
             [](M2ModelBone& b) {
                 b.m_sequence.m_sequenceIndex = 2;
                 b.m_secondarySequence.m_sequenceIndex = 0;
                 b.m_blendEndTime = kBoneSceneTime;
                 b.m_invBlendDuration = 1.0f / 1000;
                 b.m_blendWeightMax = 1.0f;
             },
             true, 300},
            {"the same sequence, finished", 1, 0, 1,
             [](M2ModelBone& b) {
                 b.m_sequence.m_sequenceIndex = 1;
                 b.m_sequence.m_finished = 1;
             },
             false, 0},
            {"into a sequence of no blend-in, out of one of a blend-out", 2, 0, 1, [](M2ModelBone&) {}, true, 700},
        };
        // The client's model: one blend time a sequence. The newer one: blend-in in the low 16 bits, blend-out in the high.
        const uint32_t clientTimes[3] = {150, 250, 0};
        const uint32_t newerTimes[3] = {(700u << 16) | 100, (50u << 16) | 300, 0};
        uint32_t clientSame = 0, newerSame = 0, newerTimed = 0, clientRead = 0;
        for (const BoneCase& c : cases)
        {
            {
                BoneRig a(264, clientTimes), b(264, clientTimes);
                SideBySide(a, b, c.sequence, c.bone, c.blend, c.prime);
                const bool same = a.Bytes() == b.Bytes();
                clientSame += same;
                if (!same)
                    std::printf("  client model, %s: not Wow.exe's own\n", c.what);
            }
            BoneRig a(wxl_modern_m2::format::kFirstNewer, newerTimes), b(wxl_modern_m2::format::kFirstNewer, newerTimes);
            SideBySide(a, b, c.sequence, c.bone, c.blend, c.prime);
            M2ModelBone& ours = a.bones[c.bone];
            const M2ModelBone& theirs = b.bones[c.bone];
            const uint32_t raw = newerTimes[c.sequence];
            clientRead += !c.fades || theirs.m_blendEndTime == kBoneSceneTime + raw;
            const bool timed = !c.fades || (ours.m_blendEndTime == kBoneSceneTime + c.newerBlend &&
                                            ours.m_invBlendDuration == 1.0f / c.newerBlend);
            newerTimed += timed;
            // Everything else as the client left it (a crossfade's two fields set alike before comparing).
            if (c.fades)
            {
                ours.m_blendEndTime = theirs.m_blendEndTime;
                ours.m_invBlendDuration = theirs.m_invBlendDuration;
            }
            const bool same = a.Bytes() == b.Bytes();
            newerSame += same;
            if (!same || !timed)
                std::printf("  newer model, %s: %s\n", c.what, same ? "not timed by its blend times" : "not Wow.exe's own");
        }
        const uint32_t n = static_cast<uint32_t>(std::size(cases));
        std::printf("primary bone sequences: client model %u / %u the same, newer model %u / %u the same, %u / %u timed by "
                    "blend-in and blend-out (the client's own by the whole field %u / %u)\n",
                    clientSame, n, newerSame, n, newerTimed, n, clientRead, n);
        Check(clientSame == n, "SetPrimaryBoneSequence's wrapper on a client model: Wow.exe's own, byte for byte");
        Check(newerSame == n, "SetPrimaryBoneSequence's wrapper on a newer model: Wow.exe's own but for a crossfade's end and duration");
        Check(newerTimed == n && clientRead == n,
              "a newer model's crossfade timed by the longer of the blend-out left and the blend-in entered");
    }
