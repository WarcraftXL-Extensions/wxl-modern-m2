// SPDX-License-Identifier: GPL-3.0-or-later
// A newer model's skeleton files read with it, and its streamed sequences' key files parsed from their chunks
// (native/Skeletons.hpp; their names in native/FileNames.cpp).

// (and gen/CM2Shared_FinishLoadingLowPrioritySequence_0083C6E0.gen.cpp for the sequence parse)

#include "native/Skeletons.hpp"

#include "bind/FileNames.hpp"
#include "bind/SkeletonParent.hpp"
#include "bind/ModelExtras.hpp"
#include "bind/Newer.hpp"
#include "format/Newer.hpp"

#include "wxl/Log.hpp"

#include <new>
#include "wxl/offsets/SFile.hpp"
#include "wxl/offsets/SIMD.hpp"
#include "wxl/offsets/free/M.hpp"
#include "wxl/offsets/free/S.hpp"

namespace wxl_modern_m2::native
{
    using namespace wxl_modern_m2::client;

    namespace
    {
        namespace stock
        {
            inline const auto SFile_OpenEx = reinterpret_cast<int32_t(__stdcall*)(SArchive *, const char *, uint32_t, SFileImpl **)>(::wxl::offsets::SFile::OpenEx);
            inline const auto SFileReadFile = reinterpret_cast<int32_t(__stdcall*)(SFileImpl *, void *, uint32_t, uint32_t *, void *, uint32_t)>(::wxl::offsets::SFileReadFile);
            inline const auto SFileGetFileSize = reinterpret_cast<uint32_t(__stdcall*)(SFileImpl *, uint32_t *)>(::wxl::offsets::SFileGetFileSize);
            inline const auto SIMD_AllocA16 = reinterpret_cast<void *(__cdecl*)(uint32_t, const char *, int32_t)>(::wxl::offsets::SIMD::AllocA16);
            inline const auto SFileCloseFile = reinterpret_cast<int32_t(__stdcall*)(SFileImpl *)>(::wxl::offsets::SFileCloseFile);
            inline const auto SIMD_FreeA16 = reinterpret_cast<void(__cdecl*)(void *)>(::wxl::offsets::SIMD::FreeA16);
            inline const auto M2Init_00835B80 = reinterpret_cast<int32_t(__cdecl*)(uint8_t *, uint32_t, const M2Data &, M2Array_char &)>(::wxl::offsets::M2Init_char);
            inline auto& s_sequenceIndex = *reinterpret_cast<uint32_t*>(::wxl::offsets::s_sequenceIndex);
            inline auto& s_sequenceData = *reinterpret_cast<uint8_t **>(::wxl::offsets::s_sequenceData);
            inline auto& s_sequenceSize = *reinterpret_cast<uint32_t*>(::wxl::offsets::s_sequenceSize);
        }
    }

    void __cdecl FreeA16(void* p) { stock::SIMD_FreeA16(p); }

    const char* ReadSkeletonFile(const CM2Shared* self, bind::ModelSide& side, uint32_t fileDataId)
    {
        if (!fileDataId) {
            return "its skeleton file's FileDataID is 0";
        }

        if (!side.skeleton) {
            side.skeleton = new (std::nothrow) bind::Skeleton{};

            if (!side.skeleton) {
                return "no memory for its skeleton";
            }
        }

        bind::Skeleton& chain = *side.skeleton;

        if (chain.count >= bind::kMaxSkeletons) {
            return "its skeleton chain is longer than this load follows";
        }

        char name[bind::kNameSize];

        if (!bind::NameOf(fileDataId, "skel", name)) {
            bind::NoteOnce(side, bind::kNoteNames, self->m_fileName, "a skeleton FileDataID no pack names takes its fallback name");
        }

        SFileImpl* file = nullptr;

        if (!stock::SFile_OpenEx(nullptr, name, (self->m_flags & 4) >> 2, &file) || !file) {
            static thread_local char why[bind::kNameSize + 64];
            std::snprintf(why, sizeof why, "its skeleton file %s (FileDataID %u) is not found", name, fileDataId);
            return why;
        }

        const uint32_t size = stock::SFileGetFileSize(file, nullptr);
        uint8_t* bytes = size >= 8 ? static_cast<uint8_t*>(stock::SIMD_AllocA16(size, ".\\M2Shared.cpp", 0)) : nullptr;
        uint32_t got = 0;
        const bool read = bytes && stock::SFileReadFile(file, bytes, size, &got, nullptr, 0) && got == size;
        stock::SFileCloseFile(file);

        if (!read) {
            if (bytes) {
                stock::SIMD_FreeA16(bytes);
            }
            return "its skeleton file could not be read whole";
        }

        // A skeleton file is chunks, the first its SKL1 header (the documented skeleton layout).
        if (bind::SkeletonChunk({bytes, size}, "SKL1").empty()) {
            stock::SIMD_FreeA16(bytes);
            return "its skeleton file has no SKL1 chunk";
        }

        chain.files[chain.count++] = {bytes, size, fileDataId};
        chain.bytes += size;
        return nullptr;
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

    // CM2Shared::FinishLoadingLowPrioritySequence, Wow.exe 0x0083C6E0 (thiscall). The client's whole parse again with
    // s_sequenceIndex set: each reader relocates only that sequence's arrays, onto s_sequenceData. A newer model's file
    // is chunked (the documented .anim layout: AFM2 the model's tracks, AFSB its skeleton's bones, AFSA its
    // attachments; their offsets from each chunk's data, the arrays of goblinmale0060-00.anim's AFSB starting at 0):
    // each reader is given its chunk, after every array of that sequence is found within it. The client's own model as
    // the client.
    int32_t __fastcall CM2Shared_FinishLoadingLowPrioritySequence(CM2Shared* self, void* /* edx */, uint32_t sequenceIndex, uint8_t * buffer, uint32_t size)
    {
        bind::ModelSide* side = bind::Newer(self);
        const bind::AnimChunks chunks = bind::SplitAnim({buffer, size});
        // A sequence its skeleton's parent gave it: the file is the parent's, its bones' and attachments' keys alone
        // are this model's to read (the sequences past its own, bind/SkeletonParent.hpp).
        const bool parents = side && bind::PlaysParents(*self->m_data, side->skeleton, sequenceIndex);

        if (side) {
            if (chunks.model.empty() && chunks.bones.empty()) {
                wxl::Log::Warn("models: {}: sequence {}: its key file has no AFM2 nor AFSB chunk: it does not play", self->m_fileName, sequenceIndex);
                return 0;
            }

            if (const char* why = bind::AnimProblem(*self->m_data, sequenceIndex, chunks, bind::g_switches.records ? format::kCameraStride : 0, parents)) {
                wxl::Log::Warn("models: {}: sequence {}: {}: it does not play", self->m_fileName, sequenceIndex, why);
                return 0;
            }
        }

        stock::s_sequenceIndex = sequenceIndex;
        stock::s_sequenceData = buffer;

        const bind::ArraySources none{};
        int32_t result = M2InitNewer(reinterpret_cast<uint8_t*>(self->m_data), self->m_fileSize, *self->m_data, side != nullptr, none,
                                     side ? &chunks : nullptr, parents);
        M2Sequence* sequence = &M2Array_M2Sequence_operator(&(self->m_data->m_sequences), sequenceIndex);

        stock::s_sequenceIndex = 0xFFFFFFFF;
        stock::s_sequenceData = nullptr;
        stock::s_sequenceSize = 0;

        if (!result) {
            (void)0;
            return 0;
        }

        sequence->m_flags = (sequence->m_flags & ~0x30u) | 0x20;

        // Its particles' compressed gravity keys, read as the client's into the room kept at the load.
        if (side && side->extras && !parents) {
            bind::FillStreamedGravity(side->extras, *self->m_data, format::kParticleStride, sequenceIndex);
        }

        return 1;
    }
}
