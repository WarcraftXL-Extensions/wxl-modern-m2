// SPDX-License-Identifier: GPL-3.0-or-later
// A newer model's skeleton files read with it, and its streamed sequences' key files named by AFID and parsed from
// their chunks (native/Skeletons.hpp).

// baseline: gen/CM2Shared_LoadLowPrioritySequence.gen.cpp 0x3cd8104ffd8a5ae7
// (and gen/CM2Shared_FinishLoadingLowPrioritySequence_0083C6E0.gen.cpp for the sequence parse)

#include "native/Skeletons.hpp"

#include "bind/FileNames.hpp"
#include "bind/SkeletonParent.hpp"
#include "bind/ModelExtras.hpp"
#include "bind/Newer.hpp"
#include "format/Newer.hpp"

#include "wxl/Log.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/CM2Shared.hpp"
#include "wxl/offsets/SFile.hpp"
#include "wxl/offsets/SIMD.hpp"
#include "wxl/offsets/TSList.hpp"
#include "wxl/offsets/free/A.hpp"
#include "wxl/offsets/free/M.hpp"
#include "wxl/offsets/free/S.hpp"

#ifndef SLOG_OBJECT
#define SLOG_OBJECT (-2)
#endif
#ifndef SMEM_FLAG_ZEROMEMORY
#define SMEM_FLAG_ZEROMEMORY 0x8
#endif

namespace wxl_modern_m2::native
{
    using namespace wxl_modern_m2::gen;

    namespace
    {
        namespace stock
        {
            inline const auto SMemAlloc = reinterpret_cast<void *(__stdcall*)(size_t, const char *, int32_t, uint32_t)>(::wxl::offsets::SMemAlloc);
            inline const auto MakeAnimFileName = reinterpret_cast<void(__cdecl*)(const char *, uint32_t, uint32_t, char *)>(::wxl::offsets::MakeAnimFileName);
            inline const auto SFile_OpenEx = reinterpret_cast<int32_t(__stdcall*)(SArchive *, const char *, uint32_t, SFileImpl **)>(::wxl::offsets::SFile::OpenEx);
            inline const auto SFileReadFile = reinterpret_cast<int32_t(__stdcall*)(SFileImpl *, void *, uint32_t, uint32_t *, void *, uint32_t)>(::wxl::offsets::SFileReadFile);
            inline const auto TSList_CM2SequenceLoad_TSGetLink_CM2SequenceLoad_DeleteNode = reinterpret_cast<CM2SequenceLoad *(__fastcall*)(TSList_CM2SequenceLoad_TSGetLink_CM2SequenceLoad*, void*, CM2SequenceLoad *)>(::wxl::offsets::TSList_CM2SequenceLoad_TSGetLink_CM2SequenceLoad::DeleteNode);
            inline const auto SFileGetFileSize = reinterpret_cast<uint32_t(__stdcall*)(SFileImpl *, uint32_t *)>(::wxl::offsets::SFileGetFileSize);
            inline const auto SIMD_AllocA16 = reinterpret_cast<void *(__cdecl*)(uint32_t, const char *, int32_t)>(::wxl::offsets::SIMD::AllocA16);
            inline const auto SFileCloseFile = reinterpret_cast<int32_t(__stdcall*)(SFileImpl *)>(::wxl::offsets::SFileCloseFile);
            inline const auto AsyncFileReadAllocObject = reinterpret_cast<CAsyncObject *(__cdecl*)()>(::wxl::offsets::AsyncFileReadAllocObject);
            inline const auto SIMD_FreeA16 = reinterpret_cast<void(__cdecl*)(void *)>(::wxl::offsets::SIMD::FreeA16);
            inline const auto AsyncFileReadObject = reinterpret_cast<void(__cdecl*)(CAsyncObject *, int32_t)>(::wxl::offsets::AsyncFileReadObject);
            inline const auto CM2Shared_LowPrioritySequenceLoadedCallback = reinterpret_cast<void*>(::wxl::offsets::CM2Shared::LowPrioritySequenceLoadedCallback);
            inline const auto CM2Shared_LowPrioritySequenceFailedCallback = reinterpret_cast<void*>(::wxl::offsets::CM2Shared::CancelAllDeferredSequences::CM2Shared::LowPrioritySequenceFailedCallback);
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

    // CM2SequenceLoad::CM2SequenceLoad, inlined in Wow.exe: a function of its own here. Its playbacks' list made empty
    // as Wow.exe makes it (0x0083DA5D-0x0083DA6B: link offset 0, the terminator's previous link itself, its next
    // itself | 1). The generated baseline left the list out: zeroed, the first playback CM2Model::SetBoneSequenceDeferred
    // queued on a streamed sequence read its terminator as null (Wow.exe 0x00831DBE reading 0x4).
    static void __cdecl CM2SequenceLoad_ctor(CM2SequenceLoad* self)
    {
        self->m_asyncObject = nullptr;
        self->m_shared = nullptr;
        self->m_sequenceIndex = 0;
        self->m_sequenceBufferIndex = 0;
        TSLink_CM2SequencePlayBack* terminator = &self->m_playbacks.m_terminator;
        self->m_playbacks.m_linkoffset = 0;
        terminator->m_prevLink = terminator;
        terminator->m_next = reinterpret_cast<CM2SequencePlayBack*>(reinterpret_cast<uintptr_t>(terminator) | 1);
    }

    // TSGetLink<CM2SequenceLoad>::Link, inlined in Wow.exe: a function of its own here.
    static TSLink_CM2SequenceLoad * __cdecl TSGetLink_CM2SequenceLoad_Link(CM2SequenceLoad * nodeptr, ptrdiff_t linkoffset)
    {
        using T [[maybe_unused]] = CM2SequenceLoad;
        return &static_cast<TSLinkedNode_CM2SequenceLoad*>(nodeptr)->m_link;
    }

    // TSList<CM2SequenceLoad, TSGetLink<CM2SequenceLoad>>::Link, inlined in Wow.exe: a function of its own here.
    static TSLink_CM2SequenceLoad * __cdecl TSList_CM2SequenceLoad_TSGetLink_Link(TSList_CM2SequenceLoad_TSGetLink_CM2SequenceLoad* self, CM2SequenceLoad * ptr)
    {
        using T [[maybe_unused]] = CM2SequenceLoad;
        using TGetLink [[maybe_unused]] = TSGetLink_CM2SequenceLoad;
        return ptr ? TSGetLink_CM2SequenceLoad_Link(ptr, self->m_linkoffset) : &self->m_terminator;
    }

    // TSLink<CM2SequenceLoad>::NextLink, inlined in Wow.exe: a function of its own here.
    static TSLink_CM2SequenceLoad * __cdecl TSLink_CM2SequenceLoad_NextLink(TSLink_CM2SequenceLoad* self, ptrdiff_t linkoffset)
    {
        using T [[maybe_unused]] = CM2SequenceLoad;
        uintptr_t next = reinterpret_cast<uintptr_t>(self->m_next);

        if ((next & 1) || !next) {
            return reinterpret_cast<TSLink_CM2SequenceLoad*>(next & ~static_cast<uintptr_t>(1));
        }

        if (linkoffset < 0) {
            linkoffset = reinterpret_cast<uint8_t*>(self) - reinterpret_cast<uint8_t*>(self->m_prevLink->m_next);
        }

        return reinterpret_cast<TSLink_CM2SequenceLoad*>(reinterpret_cast<uint8_t*>(self->m_next) + linkoffset);
    }

    // TSLink<CM2SequenceLoad>::Unlink, inlined in Wow.exe: a function of its own here.
    static void __cdecl TSLink_CM2SequenceLoad_Unlink(TSLink_CM2SequenceLoad* self)
    {
        using T [[maybe_unused]] = CM2SequenceLoad;
        if (self->m_prevLink) {
            TSLink_CM2SequenceLoad_NextLink(self, -1)->m_prevLink = self->m_prevLink;
            self->m_prevLink->m_next = self->m_next;
            self->m_prevLink = nullptr;
            self->m_next = nullptr;
        }
    }

    // TSList<CM2SequenceLoad, TSGetLink<CM2SequenceLoad>>::LinkNode, inlined in Wow.exe: a function of its own here.
    static void __cdecl TSList_CM2SequenceLoad_TSGetLink_LinkNode(TSList_CM2SequenceLoad_TSGetLink_CM2SequenceLoad* self, CM2SequenceLoad * ptr, uint32_t linktype, CM2SequenceLoad * existingptr)
    {
        using T [[maybe_unused]] = CM2SequenceLoad;
        using TGetLink [[maybe_unused]] = TSGetLink_CM2SequenceLoad;
        TSLink_CM2SequenceLoad* link = TSList_CM2SequenceLoad_TSGetLink_Link(self, ptr);
        TSLink_CM2SequenceLoad_Unlink(link);

        TSLink_CM2SequenceLoad* existinglink = TSList_CM2SequenceLoad_TSGetLink_Link(self, existingptr);

        if (linktype == 1) {
            link->m_prevLink = existinglink;
            link->m_next = existinglink->m_next;
            TSLink_CM2SequenceLoad_NextLink(existinglink, self->m_linkoffset)->m_prevLink = link;
            existinglink->m_next = ptr;
        } else {
            link->m_prevLink = existinglink->m_prevLink;
            link->m_next = existinglink->m_prevLink->m_next;
            existinglink->m_prevLink->m_next = ptr;
            existinglink->m_prevLink = link;
        }
    }

    // TSList<CM2SequenceLoad, TSGetLink<CM2SequenceLoad>>::NewNode, inlined in Wow.exe: a function of its own here.
    static CM2SequenceLoad * __cdecl TSList_CM2SequenceLoad_TSGetLink_NewNode(TSList_CM2SequenceLoad_TSGetLink_CM2SequenceLoad* self, uint32_t location, size_t extrabytes, uint32_t flags)
    {
        using T [[maybe_unused]] = CM2SequenceLoad;
        using TGetLink [[maybe_unused]] = TSGetLink_CM2SequenceLoad;
        T* node = [&]() -> CM2SequenceLoad* { CM2SequenceLoad* wxl_p = static_cast<CM2SequenceLoad*>(stock::SMemAlloc(sizeof(T) + extrabytes, typeid(T).name(), SLOG_OBJECT, flags | SMEM_FLAG_ZEROMEMORY)); if (wxl_p) CM2SequenceLoad_ctor(wxl_p); return wxl_p; }();

        if (location) {
            TSList_CM2SequenceLoad_TSGetLink_LinkNode(self, node, location, nullptr);
        }

        return node;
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

    // CM2Shared::LoadLowPrioritySequence, Wow.exe 0x0083DA10 (thiscall). A newer model's file is named by the
    // FileDataID its AFID (or its skeleton's) gives the sequence; the client's own model by its name, as the client.
    CM2SequenceLoad * __fastcall CM2Shared_LoadLowPrioritySequence(CM2Shared* self, void* /* edx */, uint16_t sequenceIndex)
    {
        M2Sequence* sequence = &M2Array_M2Sequence_operator(&(self->m_data->m_sequences), sequenceIndex);
        bind::ModelSide* side = bind::Newer(self);
        M2Sequence* source = sequence;

        while (source->m_flags & 0x40) {
            source = &M2Array_M2Sequence_operator(&(self->m_data->m_sequences), source->m_aliasNext);
        }

        char fileName[260];

        if (side) {
            // A sequence its skeleton's parent gave it is named by the parent's AFID.
            const bool parents = bind::PlaysParents(*self->m_data, side->skeleton, sequenceIndex);
            const uint32_t fileDataId = bind::AnimFileId(bind::ChunkOf(*side, "AFID"), side->skeleton, source->m_id, source->m_variationIndex, parents);

            // Named by none: no file to read (logged at the load), as when the client finds no file.
            if (!fileDataId) {
                return nullptr;
            }

            if (!bind::NameOf(fileDataId, "anim", fileName)) {
                bind::NoteOnce(*side, bind::kNoteNames, self->m_fileName, "a sequence key file's FileDataID no pack names takes its fallback name");
            }
        } else {
            stock::MakeAnimFileName(self->m_fileName, source->m_id, source->m_variationIndex, fileName);
        }

        CM2SequenceLoad* load = TSList_CM2SequenceLoad_TSGetLink_NewNode(&(self->m_sequenceLoads), 2, 0, 0);

        if (!load) {
            return nullptr;
        }

        load->m_sequenceIndex = sequenceIndex;
        load->m_shared = self;

        SFileImpl* file;

        if (!stock::SFile_OpenEx(nullptr, fileName, (self->m_flags & 4) >> 2, &file)) {
            if (side) {
                wxl::Log::Warn("models: {}: sequence {} (id {}, variation {}): its key file {} is not found", self->m_fileName, sequenceIndex,
                               source->m_id, source->m_variationIndex, fileName);
            }
            stock::TSList_CM2SequenceLoad_TSGetLink_CM2SequenceLoad_DeleteNode((TSList_CM2SequenceLoad_TSGetLink_CM2SequenceLoad*)(&(self->m_sequenceLoads)), nullptr, load);
            return nullptr;
        }

        uint32_t size = stock::SFileGetFileSize(file, nullptr);
        uint8_t* buffer = static_cast<uint8_t*>(stock::SIMD_AllocA16(size, ".\\M2Shared.cpp", 0));

        if (!buffer) {
            stock::TSList_CM2SequenceLoad_TSGetLink_CM2SequenceLoad_DeleteNode((TSList_CM2SequenceLoad_TSGetLink_CM2SequenceLoad*)(&(self->m_sequenceLoads)), nullptr, load);
            stock::SFileCloseFile(file);
            return nullptr;
        }

        load->m_asyncObject = stock::AsyncFileReadAllocObject();

        if (!load->m_asyncObject) {
            stock::SFileCloseFile(file);
            stock::SIMD_FreeA16(buffer);
            stock::TSList_CM2SequenceLoad_TSGetLink_CM2SequenceLoad_DeleteNode((TSList_CM2SequenceLoad_TSGetLink_CM2SequenceLoad*)(&(self->m_sequenceLoads)), nullptr, load);
            return nullptr;
        }

        load->m_sequenceBufferIndex = static_cast<uint16_t>(self->m_lowPrioritySequenceCount);
        self->m_lowPrioritySequenceBuffers[self->m_lowPrioritySequenceCount++] = buffer;

        sequence->m_flags |= 0x10;

        for (uint16_t i = sequence->m_aliasNext; i != sequenceIndex; i = M2Array_M2Sequence_operator(&(self->m_data->m_sequences), i).m_aliasNext) {
            M2Array_M2Sequence_operator(&(self->m_data->m_sequences), i).m_flags |= 0x10;
        }

        load->m_asyncObject->m_file = file;
        load->m_asyncObject->m_buffer = buffer;
        load->m_asyncObject->m_size = size;
        load->m_asyncObject->m_userArg = load;
        load->m_asyncObject->m_userPostloadCallback = reinterpret_cast<void*>(stock::CM2Shared_LowPrioritySequenceLoadedCallback);
        load->m_asyncObject->m_userPostUnloadCallback = reinterpret_cast<void*>(stock::CM2Shared_LowPrioritySequenceFailedCallback);
        load->m_asyncObject->m_isRead = 0;
        load->m_asyncObject->m_isProcessed = 0;
        load->m_asyncObject->m_priority = 125;
        stock::AsyncFileReadObject(load->m_asyncObject, 0);

        return load;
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
