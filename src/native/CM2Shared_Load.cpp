// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Shared::Load: opens a shared model's read. A chunked file whose first chunk is MD21 is read whole, as shipped,
// into a buffer laid out so that the MD20 block (the MD21 chunk's data) starts 16-aligned, and the model gets its side
// (bind::ModelSide); any other file is handed back, rewound, to the client's own function.

#include "native/Natives.hpp"

#include "bind/ModelSide.hpp"
#include "bind/Newer.hpp"
#include "client/Types.hpp"
#include "format/Newer.hpp"

#include "wxl/offsets/CM2Shared.hpp"
#include "wxl/offsets/SFile.hpp"
#include "wxl/offsets/SIMD.hpp"
#include "wxl/offsets/free/A.hpp"
#include "wxl/offsets/free/S.hpp"

#include <cstdint>
#include <cstring>

namespace wxl_modern_m2::native
{
    using namespace wxl_modern_m2::client;

    namespace
    {
        namespace off = ::wxl::offsets;
        namespace stock
        {
            inline const auto SFileGetFileSize = reinterpret_cast<uint32_t(__stdcall*)(SFileImpl*, uint32_t*)>(off::SFileGetFileSize);
            inline const auto SFileReadFile =
                reinterpret_cast<int32_t(__stdcall*)(SFileImpl*, void*, uint32_t, uint32_t*, void*, uint32_t)>(off::SFileReadFile);
            inline const auto SFile_SetFilePointer =
                reinterpret_cast<uint32_t(__stdcall*)(SFileImpl*, int32_t, uint32_t*, uint32_t)>(off::SFile::SetFilePointer);
            inline const auto SIMD_AllocA16 = reinterpret_cast<void*(__cdecl*)(uint32_t, const char*, int32_t)>(off::SIMD::AllocA16);
            inline const auto SIMD_FreeA16 = reinterpret_cast<void(__cdecl*)(void*)>(off::SIMD::FreeA16);
            inline const auto AsyncFileReadAllocObject = reinterpret_cast<CAsyncObject*(__cdecl*)()>(off::AsyncFileReadAllocObject);
            inline const auto AsyncFileReadObject = reinterpret_cast<void(__cdecl*)(CAsyncObject*, int32_t)>(off::AsyncFileReadObject);
        }

        /// The source file name the client's allocations of a shared model are tagged with.
        constexpr const char* kAllocFile = ".\\M2Shared.cpp";

        /// What a refusal names: the model's name is not set yet when the load runs.
        constexpr const char* kChunkedModel = "a chunked model (MD21)";

        /// The smallest MD21 chunk taken for an MD20 block.
        constexpr uint32_t kSmallestBlock = 0x130;

        /// The 8 bytes read first: a chunk's tag and its size.
        struct ChunkHead
        {
            uint32_t tag = 0;
            uint32_t size = 0;
        };
        static_assert(sizeof(ChunkHead) == 8);

        /// Tells the read's object what to read where (the rest of the file, `readSize` bytes, onto the MD20 block),
        /// and starts it. False when the client gives no object.
        bool StartRead(CM2Shared* self, SFileImpl* file, uint32_t readSize, uint32_t blockSize)
        {
            CAsyncObject* object = stock::AsyncFileReadAllocObject();
            self->m_asyncObject = object;
            if (!object)
                return false;
            object->m_file = file;
            object->m_buffer = self->m_data;
            object->m_size = readSize;
            object->m_userArg = self;
            object->m_userPostloadCallback = reinterpret_cast<void*>(off::CM2Shared::LoadSucceededCallback);
            object->m_userPostUnloadCallback = reinterpret_cast<void*>(off::CM2Shared::LoadFailedCallback);
            object->m_isRead = 0;
            object->m_isProcessed = 0;
            // The parse, which the read's end may start, is bounded by the MD20 block.
            self->m_fileSize = blockSize;
            stock::AsyncFileReadObject(object, 0);
            return true;
        }
    }

    // CM2Shared::Load, Wow.exe 0x0083D410 (thiscall, 3 arguments).
    int32_t __fastcall CM2Shared_Load(CM2Shared* self, void* /* edx */, SFileImpl* file, int32_t flags, CAaBox* boundingBox)
    {
        if (flags)
            self->m_flags |= 0x4u;
        else
            self->m_flags &= ~0x4u;
        const uint32_t fileSize = stock::SFileGetFileSize(file, nullptr);
        self->m_fileSize = fileSize;

        // The first chunk's head, from a file that can hold one and a block after it.
        ChunkHead head;
        uint32_t got = 0;
        bool chunked = false;
        if (fileSize >= 16)
        {
            const int32_t read = stock::SFileReadFile(file, &head, sizeof head, &got, nullptr, 0);
            chunked = read && got == sizeof head && head.tag == format::kTagMD21;
        }
        if (!chunked)
        {
            if (got)
                stock::SFile_SetFilePointer(file, 0, nullptr, 0);
            return g_original.load(self, nullptr, file, flags, boundingBox);
        }

        const uint32_t blockSize = head.size;
        if (blockSize < kSmallestBlock || blockSize > fileSize - 8)
        {
            bind::Refuse(kChunkedModel, "its MD20 block does not fit in its file");
            return 0;
        }
        // The whole file 8 bytes into the buffer: its MD20 block, 8 bytes further, lies 16-aligned.
        if (fileSize > UINT32_MAX - 8)
            return 0;
        auto* buffer = static_cast<uint8_t*>(stock::SIMD_AllocA16(fileSize + 8, kAllocFile, 0));
        if (!buffer)
            return 0;
        if (!bind::AddModel(self, buffer, fileSize))
        {
            stock::SIMD_FreeA16(buffer);
            bind::Refuse(kChunkedModel, "no room left in the table of newer models");
            return 0;
        }
        std::memcpy(buffer + 8, &head, sizeof head);
        self->m_data = reinterpret_cast<M2Data*>(buffer + 16);

        if (boundingBox)
            self->m_boundingBox = *boundingBox;
        // The rest of the file, from where the head's read left it.
        if (!StartRead(self, file, fileSize - 8, blockSize))
            return 0;
        return 1;
    }
}
