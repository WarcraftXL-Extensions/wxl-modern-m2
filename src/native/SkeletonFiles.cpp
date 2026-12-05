// SPDX-License-Identifier: GPL-3.0-or-later
// A newer model's skeleton files (.skel by FileDataID), each read whole at once through the client's file layer onto
// the end of the model's chain (bind::Skeleton), and the client's 16-aligned free the chain is released with.

#include "native/Skeletons.hpp"

#include "bind/FileNames.hpp"
#include "bind/ModelSide.hpp"
#include "bind/Newer.hpp"
#include "bind/Skeleton.hpp"
#include "client/Types.hpp"

#include "wxl/offsets/SFile.hpp"
#include "wxl/offsets/SIMD.hpp"
#include "wxl/offsets/free/S.hpp"

#include <cstdint>
#include <cstdio>
#include <new>

namespace wxl_modern_m2::native
{
    using namespace wxl_modern_m2::client;

    namespace
    {
        namespace off = ::wxl::offsets;
        namespace stock
        {
            inline const auto SFile_OpenEx = reinterpret_cast<int32_t(__stdcall*)(SArchive*, const char*, uint32_t, SFileImpl**)>(off::SFile::OpenEx);
            inline const auto SFileGetFileSize = reinterpret_cast<uint32_t(__stdcall*)(SFileImpl*, uint32_t*)>(off::SFileGetFileSize);
            inline const auto SFileReadFile =
                reinterpret_cast<int32_t(__stdcall*)(SFileImpl*, void*, uint32_t, uint32_t*, void*, uint32_t)>(off::SFileReadFile);
            inline const auto SFileCloseFile = reinterpret_cast<int32_t(__stdcall*)(SFileImpl*)>(off::SFileCloseFile);
            inline const auto SIMD_AllocA16 = reinterpret_cast<void*(__cdecl*)(uint32_t, const char*, int32_t)>(off::SIMD::AllocA16);
            inline const auto SIMD_FreeA16 = reinterpret_cast<void(__cdecl*)(void*)>(off::SIMD::FreeA16);
        }

        /// The source file name the client's allocations of a shared model are tagged with.
        constexpr const char* kAllocFile = ".\\M2Shared.cpp";

        /// The smallest file read: one chunk's head.
        constexpr uint32_t kSmallestFile = 8;

        /// The shared model's high-priority load flag, handed to the file layer as its bit 0.
        constexpr uint32_t kFlagPriority = 0x4;

        /// Room for a reason that names the file (the parse runs on the main thread).
        char g_why[bind::kNameSize + 96];

        /// A file read whole, or why not (its buffer then given back). The file is closed by the caller.
        const char* ReadWhole(SFileImpl* file, uint8_t*& bytes, uint32_t& size)
        {
            size = stock::SFileGetFileSize(file, nullptr);
            if (size < kSmallestFile)
                return "the skeleton file is shorter than a chunk's head";
            bytes = static_cast<uint8_t*>(stock::SIMD_AllocA16(size, kAllocFile, 0));
            if (!bytes)
                return "no memory for the skeleton file";
            uint32_t got = 0;
            if (!stock::SFileReadFile(file, bytes, size, &got, nullptr, 0) || got != size)
            {
                stock::SIMD_FreeA16(bytes);
                bytes = nullptr;
                return "the skeleton file could not be read whole";
            }
            return nullptr;
        }
    }

    void __cdecl FreeA16(void* p) { stock::SIMD_FreeA16(p); }

    const char* ReadSkeletonFile(const CM2Shared* self, bind::ModelSide& side, uint32_t fileDataId)
    {
        if (!fileDataId)
            return "the skeleton file's FileDataID is 0";
        if (!side.skeleton)
            side.skeleton = new (std::nothrow) bind::Skeleton{};
        if (!side.skeleton)
            return "no memory for the model's skeleton";
        bind::Skeleton& skeleton = *side.skeleton;
        if (skeleton.count >= bind::kMaxSkeletons)
            return "the chain of skeleton files is at its longest";

        char name[bind::kNameSize];
        if (!bind::NameOf(fileDataId, "skel", name))
            bind::NoteOnce(side, bind::kNoteNames, self->m_fileName, "a skeleton file no pack names, opened by its fallback name");
        SFileImpl* file = nullptr;
        if (!stock::SFile_OpenEx(nullptr, name, (self->m_flags & kFlagPriority) >> 2, &file) || !file)
        {
            std::snprintf(g_why, sizeof g_why, "the skeleton file %s (FileDataID %u) could not be opened", name, fileDataId);
            return g_why;
        }
        uint8_t* bytes = nullptr;
        uint32_t size = 0;
        const char* why = ReadWhole(file, bytes, size);
        stock::SFileCloseFile(file);
        if (why)
            return why;
        if (bind::SkeletonChunk({bytes, size}, "SKL1").empty())
        {
            stock::SIMD_FreeA16(bytes);
            return "the skeleton file holds no SKL1 chunk";
        }

        skeleton.files[skeleton.count] = bind::SkeletonFile{bytes, size, fileDataId};
        ++skeleton.count;
        skeleton.bytes += size;
        return nullptr;
    }
}
