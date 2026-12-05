// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Shared::FinishLoadingLowPrioritySequence: the keys of one streamed sequence parsed once its key file is read.
// A client model goes to the client's own function. A newer model's key file is split into its chunks (AFM2 for the
// model's tracks, AFSB for the bones, AFSA for the attachments), checked to hold the sequence's arrays, then parsed
// with each reader on its own chunk; the sequence is then marked as having its keys.

#include "client/Types.hpp"
#include "bind/ModelExtras.hpp"
#include "bind/Newer.hpp"
#include "bind/Skeleton.hpp"
#include "bind/SkeletonParent.hpp"
#include "format/Newer.hpp"
#include "native/Natives.hpp"
#include "native/Skeletons.hpp"

#include "wxl/Log.hpp"
#include "wxl/offsets/free/S.hpp"

#include <cstdint>
#include <span>

namespace wxl_modern_m2::native
{
    using namespace wxl_modern_m2::client;

    namespace
    {
        namespace off = wxl::offsets;

        /// The client's globals that tell its readers which sequence's keys they parse, and from where.
        uint32_t& SequenceIndex() { return *reinterpret_cast<uint32_t*>(off::s_sequenceIndex); }
        uint8_t*& SequenceData() { return *reinterpret_cast<uint8_t**>(off::s_sequenceData); }
        uint32_t& SequenceSize() { return *reinterpret_cast<uint32_t*>(off::s_sequenceSize); }

        /// The globals back at rest: no sequence parsed.
        void ClearSequenceGlobals()
        {
            SequenceIndex() = 0xFFFFFFFFu;
            SequenceData() = nullptr;
            SequenceSize() = 0;
        }

        /// The sequence marked as having its keys: no longer loading (0x10), keys present (0x20).
        void MarkKeysPresent(M2Data& data, uint32_t sequenceIndex)
        {
            auto* sequences = reinterpret_cast<M2Sequence*>(static_cast<uintptr_t>(data.m_sequences.m_offset));
            M2Sequence& sequence = sequences[sequenceIndex];
            sequence.m_flags = (sequence.m_flags & ~0x10u) | 0x20u;
        }

        /// Logs why a sequence's key file was not parsed: the sequence does not play.
        void RefuseSequence(const CM2Shared* self, uint32_t sequenceIndex, const char* why)
        {
            wxl::Log::Warn("models: {}: streamed sequence {} not parsed: {}: it does not play", self->m_fileName, sequenceIndex, why);
        }

        /// A newer model's sequence keys: split, checked, parsed reader by reader on their chunks.
        int32_t FinishNewerSequence(CM2Shared* self, bind::ModelSide& side, uint32_t sequenceIndex, uint8_t* buffer, uint32_t size)
        {
            M2Data& data = *self->m_data;
            const bind::AnimChunks chunks = bind::SplitAnim(std::span<uint8_t>(buffer, size));
            if (chunks.model.empty() && chunks.bones.empty()) {
                RefuseSequence(self, sequenceIndex, "its key file is empty");
                return 0;
            }
            // A sequence its skeleton's parent plays: only the bones' and the attachments' keys are its own to read.
            const bool parents = bind::PlaysParents(data, side.skeleton, sequenceIndex);
            const uint32_t cameraStride = bind::g_switches.records ? format::kCameraStride : 0;
            if (const char* why = bind::AnimProblem(data, sequenceIndex, chunks, cameraStride, parents)) {
                RefuseSequence(self, sequenceIndex, why);
                return 0;
            }

            SequenceIndex() = sequenceIndex;
            SequenceData() = buffer;
            const bind::ArraySources noSources{};
            const int32_t parsed = M2InitNewer(reinterpret_cast<uint8_t*>(self->m_data), self->m_fileSize, data, true, noSources,
                                               &chunks, parents);
            ClearSequenceGlobals();
            if (!parsed)
                return 0;

            MarkKeysPresent(data, sequenceIndex);
            // The compressed gravity of the model's own sequence, read now that its keys are in.
            if (side.extras && !parents)
                bind::FillStreamedGravity(side.extras, data, format::kParticleStride, sequenceIndex);
            return 1;
        }
    }

    // CM2Shared::FinishLoadingLowPrioritySequence, Wow.exe 0x0083C6E0 (thiscall, three arguments): a client model's
    // sequence keys parsed by the client's own function; a newer model's from the chunks of its key file. 1 when the
    // sequence's keys are parsed, else 0.
    int32_t __fastcall CM2Shared_FinishLoadingLowPrioritySequence(CM2Shared* self, void* /* edx */, uint32_t sequenceIndex,
                                                                  uint8_t* buffer, uint32_t size)
    {
        bind::ModelSide* side = bind::Newer(self);
        if (!side)
            return g_original.finishSequence(self, nullptr, sequenceIndex, buffer, size);
        return FinishNewerSequence(self, *side, sequenceIndex, buffer, size);
    }
}
