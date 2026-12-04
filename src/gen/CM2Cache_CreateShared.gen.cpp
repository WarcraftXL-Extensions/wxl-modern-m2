// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Cache::CreateShared. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#include "gen/Types.gen.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/CM2Shared.hpp"
#include "wxl/offsets/SFile.hpp"
#include "wxl/offsets/free/M.hpp"
#include "wxl/offsets/free/S.hpp"

namespace wxl_modern_m2::gen
{
    namespace
    {
        namespace stock
        {
            inline const auto SStrCopy = reinterpret_cast<size_t(__stdcall*)(char *, const char *, size_t)>(::wxl::offsets::SStrCopy);
            inline const auto SStrLower = reinterpret_cast<void(__stdcall*)(char *)>(::wxl::offsets::SStrLower);
            inline const auto ModelBlobQuery = reinterpret_cast<int32_t(__cdecl*)(const char *, C3Vector &, C3Vector &)>(::wxl::offsets::ModelBlobQuery);
            inline const auto CM2Shared_AddRef = reinterpret_cast<uint32_t(__fastcall*)(CM2Shared*, void*)>(::wxl::offsets::CM2Shared::AddRef);
            inline const auto SFile_OpenEx = reinterpret_cast<int32_t(__stdcall*)(SArchive *, const char *, uint32_t, SFileImpl **)>(::wxl::offsets::SFile::OpenEx);
            inline const auto CM2Shared_ctor = reinterpret_cast<void(__fastcall*)(CM2Shared*, void*, CM2Cache *)>(::wxl::offsets::CM2Shared::ctor);
            inline const auto SMemAlloc = reinterpret_cast<void *(__stdcall*)(size_t, const char *, int32_t, uint32_t)>(::wxl::offsets::SMemAlloc);
            inline const auto SFileCloseFile = reinterpret_cast<int32_t(__stdcall*)(SFileImpl *)>(::wxl::offsets::SFileCloseFile);
            inline const auto CM2Shared_Load = reinterpret_cast<int32_t(__fastcall*)(CM2Shared*, void*, SFileImpl *, int32_t, CAaBox *)>(::wxl::offsets::CM2Shared::Load);
            inline const auto CM2Shared_dtor = reinterpret_cast<void(__fastcall*)(CM2Shared*, void*)>(::wxl::offsets::CM2Shared::CancelAllDeferredSequences::CM2Shared::dtor);
            inline const auto SMemFree = reinterpret_cast<int32_t(__stdcall*)(void *, const char *, int32_t, uint32_t)>(::wxl::offsets::SMemFree);
        }
    }

    // CM2Cache::CreateShared, Wow.exe 0x0081C390 (thiscall).
    CM2Shared * __fastcall CM2Cache_CreateShared(CM2Cache* self, void* /* edx */, const char * name, uint32_t flags)
    {
        char path[260];
        stock::SStrCopy(path, name, sizeof(path));
        stock::SStrLower(path);

        char* ext = strrchr(path, '.');

        if (!(flags & 0x1000)) {
            if (!ext) {
                (void)0;
                return nullptr;
            }

            if (!strcmp(ext, ".mdl") || !strcmp(ext, ".mdx")) {
                strcpy(ext, ".m2");
            } else if (strcmp(ext, ".m2")) {
                (void)0;
                return nullptr;
            }
        }

        if (ext) {
            *ext = '\0';
        }

        CAaBox boundingBox;
        boundingBox.b = C3Vector();
        boundingBox.t = C3Vector();
        stock::ModelBlobQuery(path, boundingBox.b, boundingBox.t);

        if (ext) {
            *ext = '.';
        }

        uint32_t fullPath = flags & 0x10;
        char* key;

        if (fullPath) {
            key = path;
        } else {
            key = ext;

            if (ext > path) {
                while (true) {
                    if (*key == '\\' || *key == '/') {
                        key++;
                        break;
                    }

                    if (--key <= path) {
                        break;
                    }
                }
            }
        }

        uint32_t hash = 0;

        for (const char* c = key; *c; c++) {
            hash = *c + 19 * hash;
        }

        CM2Shared** link = &self->m_shared[hash % (sizeof(self->m_shared) / sizeof(self->m_shared[0]))];
        int32_t cmp = 1;

        for (CM2Shared* shared = *link; shared; link = &shared->m_next, shared = shared->m_next) {
            if (shared->m_fileNameHash < hash) {
                continue;
            }

            if (shared->m_fileNameHash > hash) {
                break;
            }

            cmp = strcmp(fullPath ? shared->m_fileName : shared->m_fileNameWithoutPath, key);

            if (cmp >= 0) {
                break;
            }
        }

        if (*link && cmp == 0) {
            stock::CM2Shared_AddRef((*link), nullptr);
            return *link;
        }

        SFileImpl* file;

        if (!stock::SFile_OpenEx(nullptr, path, (flags >> 2) & 1, &file)) {
            (void)0;
            return nullptr;
        }

        CM2Shared* shared = [&]() -> CM2Shared* { CM2Shared* wxl_p = static_cast<CM2Shared*>(stock::SMemAlloc(sizeof(CM2Shared), ".\\M2Cache.cpp", 0, 0)); if (wxl_p) stock::CM2Shared_ctor(wxl_p, nullptr, self); return wxl_p; }();

        if (!shared) {
            stock::SFileCloseFile(file);
            return nullptr;
        }

        if (!stock::CM2Shared_Load(shared, nullptr, file, flags & 4, &boundingBox)) {
            stock::SFileCloseFile(file);
            [&](auto* wxl_d) { if (wxl_d) { stock::CM2Shared_dtor(wxl_d, nullptr); stock::SMemFree(wxl_d, "delete", -1, 0); } }(shared);
            return nullptr;
        }

        strcpy(shared->m_fileName, path);
        shared->m_fileNameHash = hash;
        shared->m_fileNameWithoutPath = strrchr(shared->m_fileName, '.');

        if (shared->m_fileNameWithoutPath > shared->m_fileName) {
            while (true) {
                if (*shared->m_fileNameWithoutPath == '\\' || *shared->m_fileNameWithoutPath == '/') {
                    shared->m_fileNameWithoutPath++;
                    break;
                }

                if (--shared->m_fileNameWithoutPath <= shared->m_fileName) {
                    break;
                }
            }
        }

        if (!(flags & 8)) {
            shared->m_previous = link;
            shared->m_next = *link;

            if (*link) {
                (*link)->m_previous = &shared->m_next;
            }

            *link = shared;
        }

        if (flags & 0x40) {
            shared->m_flags |= 0x40;
        }

        return shared;
    }
}
