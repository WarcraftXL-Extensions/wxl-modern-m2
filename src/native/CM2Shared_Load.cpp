// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Shared::Load: a chunked model read with its MD20 block 16-aligned, the client's own as it reads it.

// baseline: gen/CM2Shared_Load.gen.cpp 0x9af1dff8e7fb0b11

#include "bind/Newer.hpp"
#include "format/Newer.hpp"
#include "gen/Types.gen.hpp"

#include <cstring>
#include <new>
#include <typeinfo>
#include "wxl/offsets/CM2Shared.hpp"
#include "wxl/offsets/SFile.hpp"
#include "wxl/offsets/SIMD.hpp"
#include "wxl/offsets/free/A.hpp"
#include "wxl/offsets/free/S.hpp"

namespace wxl_modern_m2::native
{
    using namespace wxl_modern_m2::gen;

    namespace
    {
        namespace stock
        {
            inline const auto SFileReadFile = reinterpret_cast<int32_t(__stdcall*)(SFileImpl *, void *, uint32_t, uint32_t *, void *, uint32_t)>(::wxl::offsets::SFileReadFile);
            inline const auto SFile_SetFilePointer = reinterpret_cast<uint32_t(__stdcall*)(SFileImpl *, int32_t, uint32_t *, uint32_t)>(::wxl::offsets::SFile::SetFilePointer);
            inline const auto SIMD_FreeA16 = reinterpret_cast<void(__cdecl*)(void *)>(::wxl::offsets::SIMD::FreeA16);
            inline const auto SFileGetFileSize = reinterpret_cast<uint32_t(__stdcall*)(SFileImpl *, uint32_t *)>(::wxl::offsets::SFileGetFileSize);
            inline const auto SIMD_AllocA16 = reinterpret_cast<void *(__cdecl*)(uint32_t, const char *, int32_t)>(::wxl::offsets::SIMD::AllocA16);
            inline const auto AsyncFileReadAllocObject = reinterpret_cast<CAsyncObject *(__cdecl*)()>(::wxl::offsets::AsyncFileReadAllocObject);
            inline const auto AsyncFileReadObject = reinterpret_cast<void(__cdecl*)(CAsyncObject *, int32_t)>(::wxl::offsets::AsyncFileReadObject);
            inline const auto CM2Shared_LoadSucceededCallback = reinterpret_cast<void*>(::wxl::offsets::CM2Shared::LoadSucceededCallback);
            inline const auto CM2Shared_LoadFailedCallback = reinterpret_cast<void*>(::wxl::offsets::CM2Shared::LoadFailedCallback);
        }
    }

    // CM2Shared::Load, Wow.exe 0x0083D410 (thiscall).
    int32_t __fastcall CM2Shared_Load(CM2Shared* self, void* /* edx */, SFileImpl * file, int32_t flags, CAaBox * boundingBox)
    {
        self->m_flags = (self->m_flags & ~4u) | (flags ? 4 : 0);
        self->m_fileSize = stock::SFileGetFileSize(file, nullptr);

        // The first chunk header says the layout. The client's own model is then read whole from its start, as
        // the client reads it; a chunked one goes on after these 8 bytes into a buffer 8 bytes longer than the
        // file, its first chunk's data (the MD20 block) 16 bytes in: 16-aligned, as the client aligns a model.
        uint32_t head[2] = {};
        uint32_t got = 0;
        const bool newer = self->m_fileSize >= 16 && stock::SFileReadFile(file, head, 8, &got, nullptr, 0) && got == 8 &&
                           head[0] == format::kTagMD21;
        uint8_t* base = nullptr;

        if (newer) {
            if (head[1] < 0x130 || head[1] > self->m_fileSize - 8) {
                bind::Refuse("a chunked model", "its MD20 block does not fit the file");
                return 0;
            }

            base = static_cast<uint8_t*>(stock::SIMD_AllocA16(self->m_fileSize + 8, ".\\M2Shared.cpp", 0));

            if (!base) {
                return 0;
            }

            if (!bind::AddModel(self, base, self->m_fileSize)) {
                stock::SIMD_FreeA16(base);
                bind::Refuse("a chunked model", "no room left in the newer models' table");
                return 0;
            }

            std::memcpy(base + 8, head, 8);
            self->m_data = reinterpret_cast<M2Data*>(base + 16);
        } else {
            if (got) {
                stock::SFile_SetFilePointer(file, 0, nullptr, 0);
            }

            self->m_data = static_cast<M2Data*>(stock::SIMD_AllocA16(self->m_fileSize, ".\\M2Shared.cpp", 0));
        }

        if (!self->m_data) {
            return 0;
        }

        if (boundingBox) {
            self->m_boundingBox = *boundingBox;
        }

        self->m_asyncObject = stock::AsyncFileReadAllocObject();

        if (!self->m_asyncObject) {
            return 0;
        }

        self->m_asyncObject->m_file = file;
        self->m_asyncObject->m_buffer = self->m_data;
        self->m_asyncObject->m_size = newer ? self->m_fileSize - 8 : self->m_fileSize;

        if (newer) {
            self->m_fileSize = head[1]; // the client's parse holds itself to the MD20 block
        }
        self->m_asyncObject->m_userArg = self;
        self->m_asyncObject->m_userPostloadCallback = reinterpret_cast<void*>(stock::CM2Shared_LoadSucceededCallback);
        self->m_asyncObject->m_userPostUnloadCallback = reinterpret_cast<void*>(stock::CM2Shared_LoadFailedCallback);
        self->m_asyncObject->m_isRead = 0;
        self->m_asyncObject->m_isProcessed = 0;
        stock::AsyncFileReadObject(self->m_asyncObject, 0);

        return 1;
    }
}
