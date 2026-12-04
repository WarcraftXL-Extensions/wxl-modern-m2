// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Shared::Load. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#include "gen/Types.gen.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/CM2Shared.hpp"
#include "wxl/offsets/SIMD.hpp"
#include "wxl/offsets/free/A.hpp"
#include "wxl/offsets/free/S.hpp"

namespace wxl_modern_m2::gen
{
    namespace
    {
        namespace stock
        {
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
        self->m_data = static_cast<M2Data*>(stock::SIMD_AllocA16(self->m_fileSize, ".\\M2Shared.cpp", 0));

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
        self->m_asyncObject->m_size = self->m_fileSize;
        self->m_asyncObject->m_userArg = self;
        self->m_asyncObject->m_userPostloadCallback = reinterpret_cast<void*>(stock::CM2Shared_LoadSucceededCallback);
        self->m_asyncObject->m_userPostUnloadCallback = reinterpret_cast<void*>(stock::CM2Shared_LoadFailedCallback);
        self->m_asyncObject->m_isRead = 0;
        self->m_asyncObject->m_isProcessed = 0;
        stock::AsyncFileReadObject(self->m_asyncObject, 0);

        return 1;
    }
}
