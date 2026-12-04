// SPDX-License-Identifier: GPL-3.0-or-later
// A newer model's skeleton files read with it (bind/Skeleton.hpp), and its streamed sequences' key files read when
// played (native CM2Shared::LoadLowPrioritySequence and CM2Shared::FinishLoadingLowPrioritySequence).

#pragma once

#include "bind/ModelSide.hpp"
#include "bind/Skeleton.hpp"
#include "client/Types.hpp"

#include <cstdint>

namespace wxl_modern_m2::native
{
    /// Reads the skeleton file of `fileDataId` whole, as shipped, onto the end of the model's chain (side.skeleton,
    /// made when it has none). Read at once through the client's file layer (SFile::OpenEx, SFileReadFile), from
    /// CM2Shared::FinishLoading: the model's reads stay the client's two (the model, then its skin), the ones
    /// CM2Model::WaitForLoad (0x00823ED0) waits for. Null, or why it was not read.
    const char* ReadSkeletonFile(const client::CM2Shared* self, bind::ModelSide& side, uint32_t fileDataId);

    /// The client's parse of a model (M2Init, inlined in Wow.exe's CM2Shared::FinishLoading 0x0083CF00 and
    /// FinishLoadingLowPrioritySequence 0x0083C6E0): a newer model's skeleton arrays from `sources`, a streamed
    /// sequence's keys (s_sequenceIndex set) from `anim`'s chunks, each reader with its own. `skeletonOnly`: the
    /// bones' and the attachments' keys alone (a sequence of its skeleton's parent, from the parent's key file).
    int32_t __cdecl M2InitNewer(uint8_t* base, uint32_t size, client::M2Data& data, bool newer, const bind::ArraySources& sources,
                                const bind::AnimChunks* anim, bool skeletonOnly = false);

    /// Why the last skeleton's parent (SKPD) looked at was not used, or null when it was (the log has it; the tests
    /// read it here).
    inline const char* g_parentUnused = nullptr;

    /// The client's SIMD::FreeA16, for bind::FreeSkeleton.
    void __cdecl FreeA16(void* p);

    // CM2Shared::LoadLowPrioritySequence (0x0083DA10): a newer model's sequence keys named by AFID.
    client::CM2SequenceLoad* __fastcall CM2Shared_LoadLowPrioritySequence(client::CM2Shared* self, void* edx, uint16_t sequenceIndex);

    // CM2Shared::FinishLoadingLowPrioritySequence (0x0083C6E0): a newer model's sequence keys parsed from their chunks.
    int32_t __fastcall CM2Shared_FinishLoadingLowPrioritySequence(client::CM2Shared* self, void* edx, uint32_t sequenceIndex,
                                                                  uint8_t* buffer, uint32_t size);
}
