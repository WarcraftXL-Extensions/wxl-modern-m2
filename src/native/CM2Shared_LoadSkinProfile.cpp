// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Shared::LoadSkinProfile: a newer model's skins by FileDataID, its distance skins never opened.

// baseline: gen/CM2Shared_LoadSkinProfile.gen.cpp 0x263ecfd04012c8de

#include "gen/Types.gen.hpp"
#include "bind/FileNames.hpp"
#include "bind/Newer.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/CM2Shared.hpp"
#include "wxl/offsets/SFile.hpp"
#include "wxl/offsets/SIMD.hpp"
#include "wxl/offsets/free/A.hpp"
#include "wxl/offsets/free/M.hpp"
#include "wxl/offsets/free/S.hpp"

namespace wxl_modern_m2::native
{
    using namespace wxl_modern_m2::gen;

    namespace
    {
        namespace stock
        {
            inline const auto MakeSkinFileName = reinterpret_cast<void(__cdecl*)(const char *, uint32_t, char *)>(::wxl::offsets::MakeSkinFileName);
            inline const auto SFile_OpenEx = reinterpret_cast<int32_t(__stdcall*)(SArchive *, const char *, uint32_t, SFileImpl **)>(::wxl::offsets::SFile::OpenEx);
            inline const auto SFileGetFileSize = reinterpret_cast<uint32_t(__stdcall*)(SFileImpl *, uint32_t *)>(::wxl::offsets::SFileGetFileSize);
            inline const auto SIMD_AllocA16 = reinterpret_cast<void *(__cdecl*)(uint32_t, const char *, int32_t)>(::wxl::offsets::SIMD::AllocA16);
            inline const auto SFileCloseFile = reinterpret_cast<int32_t(__stdcall*)(SFileImpl *)>(::wxl::offsets::SFileCloseFile);
            inline const auto AsyncFileReadAllocObject = reinterpret_cast<CAsyncObject *(__cdecl*)()>(::wxl::offsets::AsyncFileReadAllocObject);
            inline const auto SIMD_FreeA16 = reinterpret_cast<void(__cdecl*)(void *)>(::wxl::offsets::SIMD::FreeA16);
            inline const auto AsyncFileReadObject = reinterpret_cast<void(__cdecl*)(CAsyncObject *, int32_t)>(::wxl::offsets::AsyncFileReadObject);
            inline const auto CM2Shared_SkinProfileLoadedCallback = reinterpret_cast<void*>(::wxl::offsets::CM2Shared::SkinProfileLoadedCallback);
            inline const auto CM2Shared_LoadFailedCallback = reinterpret_cast<void*>(::wxl::offsets::CM2Shared::LoadFailedCallback);
        }
    }

    // CM2Shared::LoadSkinProfile, Wow.exe 0x0083CB40 (thiscall).
    int32_t __fastcall CM2Shared_LoadSkinProfile(CM2Shared* self, void* /* edx */, uint32_t profile)
    {
        char fileName[260];

        if (bind::ModelSide* side = bind::Newer(self)) {
            const uint32_t id = bind::IdAt(bind::ChunkOf(*side, "SFID"), profile);

            if (!id) {
                bind::Refuse(self->m_fileName, "no skin FileDataID for its profile");
                return 0;
            }

            if (!bind::NameOf(id, "skin", fileName)) {
                bind::NoteOnce(*side, bind::kNoteNames, self->m_fileName, "a skin FileDataID no pack names takes its fallback name");
            }
        } else {
            stock::MakeSkinFileName(self->m_fileName, profile, fileName);
        }

        SFileImpl* file;

        if (!stock::SFile_OpenEx(nullptr, fileName, (self->m_flags & 4) >> 2, &file)) {
            (void)0;
            return 0;
        }

        uint32_t size = stock::SFileGetFileSize(file, nullptr);
        self->m_skinData = static_cast<M2SkinProfile*>(stock::SIMD_AllocA16(size, ".\\M2Shared.cpp", 0));

        if (!self->m_skinData) {
            stock::SFileCloseFile(file);
            return 0;
        }

        self->m_asyncObject = stock::AsyncFileReadAllocObject();

        if (!self->m_asyncObject) {
            stock::SFileCloseFile(file);
            stock::SIMD_FreeA16(self->m_skinData);
            self->m_skinData = nullptr;
            return 0;
        }

        self->m_asyncObject->m_file = file;
        self->m_asyncObject->m_buffer = self->m_skinData;
        self->m_asyncObject->m_size = size;
        self->m_asyncObject->m_userArg = self;
        self->m_asyncObject->m_userPostloadCallback = reinterpret_cast<void*>(stock::CM2Shared_SkinProfileLoadedCallback);
        self->m_asyncObject->m_userPostUnloadCallback = reinterpret_cast<void*>(stock::CM2Shared_LoadFailedCallback);
        self->m_asyncObject->m_isRead = 0;
        self->m_asyncObject->m_isProcessed = 0;
        self->m_asyncObject->m_priority = 125;
        stock::AsyncFileReadObject(self->m_asyncObject, 1);

        return 1;
    }
}
