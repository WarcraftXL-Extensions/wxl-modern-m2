// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Shared::LoadLowPrioritySequence. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#include "gen/Types.gen.hpp"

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

namespace wxl_modern_m2::gen
{
    namespace
    {
        namespace stock
        {
            inline const auto SMemAlloc = reinterpret_cast<void *(__stdcall*)(size_t, const char *, int32_t, uint32_t)>(::wxl::offsets::SMemAlloc);
            inline const auto MakeAnimFileName = reinterpret_cast<void(__cdecl*)(const char *, uint32_t, uint32_t, char *)>(::wxl::offsets::MakeAnimFileName);
            inline const auto SFile_OpenEx = reinterpret_cast<int32_t(__stdcall*)(SArchive *, const char *, uint32_t, SFileImpl **)>(::wxl::offsets::SFile::OpenEx);
            inline const auto TSList_CM2SequenceLoad_TSGetLink_CM2SequenceLoad_DeleteNode = reinterpret_cast<CM2SequenceLoad *(__fastcall*)(TSList_CM2SequenceLoad_TSGetLink_CM2SequenceLoad*, void*, CM2SequenceLoad *)>(::wxl::offsets::TSList_CM2SequenceLoad_TSGetLink_CM2SequenceLoad::DeleteNode);
            inline const auto SFileGetFileSize = reinterpret_cast<uint32_t(__stdcall*)(SFileImpl *, uint32_t *)>(::wxl::offsets::SFileGetFileSize);
            inline const auto SIMD_AllocA16 = reinterpret_cast<void *(__cdecl*)(uint32_t, const char *, int32_t)>(::wxl::offsets::SIMD::AllocA16);
            inline const auto SFileCloseFile = reinterpret_cast<int32_t(__stdcall*)(SFileImpl *)>(::wxl::offsets::SFileCloseFile);
            inline const auto AsyncFileReadAllocObject = reinterpret_cast<CAsyncObject *(__cdecl*)()>(::wxl::offsets::AsyncFileReadAllocObject);
            inline const auto SIMD_FreeA16 = reinterpret_cast<void(__cdecl*)(void *)>(::wxl::offsets::SIMD::FreeA16);
            inline const auto AsyncFileReadObject = reinterpret_cast<void(__cdecl*)(CAsyncObject *, int32_t)>(::wxl::offsets::AsyncFileReadObject);
            inline const auto CM2Shared_LowPrioritySequenceLoadedCallback = reinterpret_cast<void*>(::wxl::offsets::CM2Shared::LowPrioritySequenceLoadedCallback);
            inline const auto CM2Shared_LowPrioritySequenceFailedCallback = reinterpret_cast<void*>(::wxl::offsets::CM2Shared::CancelAllDeferredSequences::CM2Shared::LowPrioritySequenceFailedCallback);
        }
    }

    // CM2SequenceLoad::CM2SequenceLoad, inlined in Wow.exe: a function of its own here.
    static void __cdecl CM2SequenceLoad_ctor(CM2SequenceLoad* self)
    {
        self->m_asyncObject = nullptr;
        self->m_shared = nullptr;
        self->m_sequenceIndex = 0;
        self->m_sequenceBufferIndex = 0;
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

    // CM2Shared::LoadLowPrioritySequence, Wow.exe 0x0083DA10 (thiscall).
    CM2SequenceLoad * __fastcall CM2Shared_LoadLowPrioritySequence(CM2Shared* self, void* /* edx */, uint16_t sequenceIndex)
    {
        M2Sequence* sequence = &M2Array_M2Sequence_operator(&(self->m_data->m_sequences), sequenceIndex);
        CM2SequenceLoad* load = TSList_CM2SequenceLoad_TSGetLink_NewNode(&(self->m_sequenceLoads), 2, 0, 0);

        if (!load) {
            return nullptr;
        }

        load->m_sequenceIndex = sequenceIndex;
        load->m_shared = self;

        M2Sequence* source = sequence;

        while (source->m_flags & 0x40) {
            source = &M2Array_M2Sequence_operator(&(self->m_data->m_sequences), source->m_aliasNext);
        }

        char fileName[260];
        stock::MakeAnimFileName(self->m_fileName, source->m_id, source->m_variationIndex, fileName);

        SFileImpl* file;

        if (!stock::SFile_OpenEx(nullptr, fileName, (self->m_flags & 4) >> 2, &file)) {
            (void)0;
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
}
