// SPDX-License-Identifier: GPL-3.0-or-later
// What the composition jobs of the retail skin sheet compositor read (character/sheet/SkinSheetInternal.hpp): the
// recipe's files through the client's asynchronous reads, dropped past the budget, and a ChrModel's sheet layout from
// the appearance service.

#include "character/sheet/SkinSheetInternal.hpp"

#include "wxl/Appearance.hpp"
#include "wxl/Log.hpp"

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace wxl_modern_m2::character::skin
{
    using namespace detail;

    namespace
    {
        /// CAsyncObject: file +0x00, buffer +0x04, size +0x08, user argument +0x0C, the
        /// post-load callback +0x10 (called on the main thread by AsyncFileReadPollHandler 0x004B9B20), priority +0x20.
        struct AsyncObject
        {
            void* file;
            void* buffer;
            uint32_t size;
            void* userArg;
            void* postload;
            void* postUnload;
            void* queue;
            uint32_t queuedFrame;
            uint8_t priority;
        };

        // ---- the recipe's files ----

        std::unordered_map<std::string, std::unique_ptr<File>> g_files; // the main thread's
        uint64_t g_tick = 0;

        void __cdecl FileRead(void* arg)
        {
            // AsyncFileReadPollHandler, the main thread: the object done with as CACHEENTRY's LoadSuccessCallback
            // (0x004F2B70) does, its file closed.
            auto* file = static_cast<File*>(arg);
            if (file->async)
                stock::AsyncFileReadDestroyObject(file->async);
            file->async = nullptr;
            file->ready = true;
        }

        const WXL_AppearanceApi* Api()
        {
            static const wxl::Service<wxl::Appearance> service;
            const wxl::Appearance* a = service.Get();
            return a ? a->Table() : nullptr;
        }
    }

    namespace detail
    {
        /// A recipe file, its read started the first time it is asked (the client's asynchronous reads, at the texture
        /// cache's priority 130); null when no file of that name opens.
        File* Want(const std::string& name)
        {
            auto& slot = g_files[name];
            if (!slot)
            {
                slot = std::make_unique<File>();
                slot->name = name;
                void* handle = nullptr;
                if (!stock::SFileOpenEx(nullptr, name.c_str(), 0, &handle) || !handle)
                {
                    slot->failed = true;
                    wxl::Log::Warn("characters: skin sheet file {} does not open: its layer left out", name.c_str());
                }
                else
                {
                    const uint32_t size = stock::SFileGetFileSize(handle, nullptr);
                    auto* async = static_cast<AsyncObject*>(stock::AsyncFileReadAllocObject());
                    if (!size || size > 64u << 20 || !async)
                    {
                        stock::SFileCloseFile(handle);
                        slot->failed = true;
                    }
                    else
                    {
                        slot->bytes = std::make_shared<std::vector<uint8_t>>(size);
                        async->file = handle;
                        async->buffer = slot->bytes->data();
                        async->size = size;
                        async->userArg = slot.get();
                        async->postload = reinterpret_cast<void*>(&FileRead);
                        async->priority = 130;
                        slot->async = async;
                        ++g_seen.fileReads;
                        stock::AsyncFileReadObject(async, 0);
                    }
                }
            }
            slot->used = ++g_tick;
            return slot.get();
        }

        /// Read files no job holds dropped, the least used first, past the budget (never one being read).
        void Trim()
        {
            const size_t budget = size_t{g_config.fileCacheMb} << 20;
            size_t total = 0;
            for (const auto& [name, file] : g_files)
                if (file->bytes)
                    total += file->bytes->size();
            while (total > budget)
            {
                auto oldest = g_files.end();
                for (auto it = g_files.begin(); it != g_files.end(); ++it)
                    if (it->second->ready && !it->second->async && (oldest == g_files.end() || it->second->used < oldest->second->used))
                        oldest = it;
                if (oldest == g_files.end())
                    break;
                total -= oldest->second->bytes ? oldest->second->bytes->size() : 0;
                g_files.erase(oldest);
            }
        }

        bool LayoutOf(uint32_t chrModel, Layout& out)
        {
            const WXL_AppearanceApi* api = Api();
            const uint32_t id = api ? api->LayoutForModel(chrModel) : 0;
            if (!id || !api->LayoutSize(id, &out.w, &out.h) || !out.w || !out.h)
                return false;
            const uint32_t n = api->SectionCount(id);
            for (uint32_t i = 0; i < n; ++i)
            {
                WXL_TextureSection s{};
                if (api->SectionAt(id, i, &s))
                    out.sections.push_back(s);
            }
            return true;
        }

    }
}
