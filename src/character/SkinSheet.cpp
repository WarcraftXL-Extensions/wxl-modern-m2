// SPDX-License-Identifier: GPL-3.0-or-later
// The native compositor of a retail character's skin sheet (character/SkinSheet.hpp).

#include "character/SkinSheet.hpp"

#include "bind/FileNames.hpp"
#include "character/CharacterGeosets.hpp"
#include "character/SheetCache.hpp"
#include "character/SheetCompose.hpp"
#include "character/SheetRecipe.hpp"
#include "character/SpawnFade.hpp"
#include "native/Newer.hpp"

#include "wxl/Appearance.hpp"
#include "wxl/Hook.hpp"
#include "wxl/Log.hpp"
#include "wxl/offsets/CCharacterComponent.hpp"
#include "wxl/offsets/CGxTexFlags.hpp"
#include "wxl/offsets/CM2Model.hpp"
#include "wxl/offsets/SFile.hpp"
#include "wxl/offsets/free/A.hpp"
#include "wxl/offsets/free/C.hpp"
#include "wxl/offsets/free/G.hpp"
#include "wxl/offsets/free/H.hpp"
#include "wxl/offsets/free/S.hpp"
#include "wxl/offsets/free/T.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstring>
#include <deque>
#include <list>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

namespace wxl_modern_m2::character::skin
{
    using namespace wxl_modern_m2::gen;

    namespace
    {
        namespace off = ::wxl::offsets;

        // ---- the client ----

        namespace stock
        {
            inline const auto GeosRenderPrep = reinterpret_cast<void(__fastcall*)(uint8_t*, void*)>(off::CCharacterComponent::GeosRenderPrep);
            inline const auto DestroyRenderTextures = reinterpret_cast<void(__fastcall*)(uint8_t*, void*)>(off::CCharacterComponent::DestroyRenderTextures);
            inline const auto ReplaceTexture = reinterpret_cast<void(__fastcall*)(CM2Model*, void*, uint32_t, void*)>(off::CM2Model::ReplaceTexture);
            inline const auto CGxTexFlags_ctor = reinterpret_cast<void(__fastcall*)(CGxTexFlags*, void*, EGxTexFilter, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t)>(off::CGxTexFlags::ctor);
            using TexFunc = void(__cdecl*)(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, void*, uint32_t&, const void*&);
            /// TextureCreate(width, height, format, dataFormat, flags, userArg, userFunc, name, defaultFilter), Wow.exe
            /// 0x004B9200 (cdecl): the overload CCharacterComponent::CreateBaseTexture calls.
            inline const auto TextureCreate = reinterpret_cast<void*(__cdecl*)(uint32_t, uint32_t, EGxTexFormat, EGxTexFormat, CGxTexFlags, void*, TexFunc, const char*, int32_t)>(off::TextureCreate_4B9200);
            inline const auto TextureGetGxTex = reinterpret_cast<void*(__cdecl*)(void*, int32_t, void*)>(off::TextureGetGxTex);
            /// GxTexUpdate(tex, minX, minY, maxX, maxY, immediate), 0x00681F20.
            inline const auto GxTexUpdate = reinterpret_cast<void(__cdecl*)(void*, int32_t, int32_t, int32_t, int32_t, int32_t)>(off::GxTexUpdate_681F20);
            inline const auto GxTexSetCannotUpdate = reinterpret_cast<void(__cdecl*)(void*)>(off::GxTexSetCannotUpdate);
            inline const auto HandleClose = reinterpret_cast<void(__cdecl*)(void*)>(off::HandleClose);
            /// HandleDuplicate(handle), Wow.exe 0x0047BF70: one more reference (m_refcount + 1), the handle returned.
            inline const auto HandleDuplicate = reinterpret_cast<void*(__cdecl*)(void*)>(off::HandleDuplicate);
            inline const auto SFileOpenEx = reinterpret_cast<int32_t(__stdcall*)(void*, const char*, uint32_t, void**)>(off::SFile::OpenEx);
            inline const auto SFileGetFileSize = reinterpret_cast<uint32_t(__stdcall*)(void*, uint32_t*)>(off::SFileGetFileSize);
            inline const auto SFileCloseFile = reinterpret_cast<int32_t(__stdcall*)(void*)>(off::SFileCloseFile);
            inline const auto AsyncFileReadAllocObject = reinterpret_cast<void*(__cdecl*)()>(off::AsyncFileReadAllocObject);
            inline const auto AsyncFileReadObject = reinterpret_cast<void(__cdecl*)(void*, int32_t)>(off::AsyncFileReadObject);
            inline const auto AsyncFileReadDestroyObject = reinterpret_cast<void(__cdecl*)(void*)>(off::AsyncFileReadDestroyObject);
            inline const auto ActivePlayer = reinterpret_cast<uint8_t*(__cdecl*)()>(off::ClntObjMgrGetActivePlayerObj);
        }

        /// CCharacterComponent::s_bInRenderPrep (Wow.exe 0x00B6B884): a Lock while it is set does not compose.
        int32_t& InRenderPrep() { return *reinterpret_cast<int32_t*>(off::CCharacterComponent::s_bInRenderPrep); }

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

        /// The component's fields (CCharacterComponent; atlas fields).
        struct Component
        {
            uint8_t* p;
            void* LinkNext() const { return *reinterpret_cast<void**>(p + 0x04); }
            uint32_t& Flags() const { return *reinterpret_cast<uint32_t*>(p + 0x08); }
            uint32_t& Dirty() const { return *reinterpret_cast<uint32_t*>(p + 0x0C); }
            uint32_t Race() const { return *reinterpret_cast<const uint32_t*>(p + 0x18); }
            uint32_t Sex() const { return *reinterpret_cast<const uint32_t*>(p + 0x1C); }
            CM2Model* Model() const { return *reinterpret_cast<CM2Model**>(p + 0x38); }
            uint32_t DataFlags() const { return *reinterpret_cast<const uint32_t*>(p + 0x3C); } // ComponentData m_flags
            void*& BaseTexture() const { return *reinterpret_cast<void**>(p + 0x190); }
            /// m_section[s] (0x3C bytes from +0x1D0): m_layerTex[7], m_layerItemDisplayId[7], m_layerMask.
            const uint8_t* LayerTex(uint32_t s, uint32_t l) const { return *reinterpret_cast<const uint8_t* const*>(p + 0x1D0 + s * 0x3C + l * 4); }
            uint32_t LayerMask(uint32_t s) const { return *reinterpret_cast<const uint32_t*>(p + 0x1D0 + s * 0x3C + 0x38); }
            void*& Request() const { return *reinterpret_cast<void**>(p + 0x52C); }
        };

        // ---- state ----

        Config g_config;
        bool g_installed = false;
        ArmourSource g_armour = nullptr;
        Counters g_seen;

        /// What the sheets did since the last summary line (Summary, at most once a minute) and since start.
        struct Tally
        {
            uint64_t sharedComposed = 0, reused = 0, ownComposed = 0;
            double sharedMs = 0.0, ownMs = 0.0;
        };
        Tally g_window, g_total;
        std::chrono::steady_clock::time_point g_lastSummary{};

        wxl::Hook<decltype(&CCharacterComponent_CreateComponentRequest)> g_create;
        wxl::Hook<decltype(&CCharacterComponent_ProcessFinishedRequest)> g_finished;
        wxl::Hook<decltype(&CCharacterComponent_RenderPrepSections)> g_sections;
        wxl::Hook<decltype(&CCharacterComponent_RenderPrepAll)> g_all;
        wxl::Hook<decltype(&CCharacterComponent_RenderPrep)> g_prep;
        wxl::Hook<decltype(&CCharacterComponent_Update)> g_update;

        /// CM2Model::AttachToParent (Wow.exe 0x00831630, thiscall, four stack arguments): it sets the model's
        /// visibility bits of an attached model (m_fFlags |= 0x20080).
        void __fastcall CM2Model_AttachToParent(void* self, void* edx, void* parent, uint32_t id, const void* position, int32_t attachToRoot);
        wxl::Hook<decltype(&CM2Model_AttachToParent)> g_attach;
        bool g_keepHidden = true;

        /// One composition handed to the worker (character/SheetCache.hpp): owned whole by it and by the sheet, or the
        /// shared entry, that asked.
        using Job = sheet::Job;
        using Entry = sheet::SharedSheets::Entry;

        /// The sheets shared between components (PlayerHdSheetShare), the main thread's.
        sheet::SharedSheets g_shared;

        /// What the client's CCharacterComponent::m_request reads of a request: its flags at +0 (bit 0 wanted, bit 1
        /// done; Update 0x004F18F0, SetDirtySections 0x004E8E20, the destructor 0x004EFCA0). The size of a
        /// CComponentRequest (0x108), zeroed, so no read past it finds anything.
        struct FakeRequest
        {
            uint32_t flags = 0;
            uint8_t rest[0x104] = {};
        };

        /// A component's retail sheet.
        struct Sheet
        {
            bool decided = false, retail = false;
            FakeRequest request;
            std::shared_ptr<const sheet::Mips> current; ///< the texture's CPU copy (Latch), its own or its shared entry's
            void* texture = nullptr;                    ///< the CTexture it made (the component's m_baseSkinTexture), not shared
            std::shared_ptr<Job> job;                   ///< its own composition (the active player's, PlayerHdSheetShare off)
            Entry* entry = nullptr;                     ///< the shared sheet it shows (one of its holders)
            Entry* wanted = nullptr;                    ///< the shared sheet it waits for (one of its holders)
            /// The look the asked sheet was built from: its subject's revision (character/Looks.hpp), when it has one.
            bool askSubject = false;
            uint32_t askRevision = 0;
            std::vector<sheet::Rect> jobDirty;
            uint32_t chrModel = 0, extra = 0;
            uint32_t composed = 0;
            std::chrono::steady_clock::time_point asked{};
            bool waiting = false;
            void* hiddenModel = nullptr; ///< the model hidden until the first sheet (its component holds it)
            uint32_t hidden = 0;         ///< the visibility bits cleared on it
        };
        std::unordered_map<const void*, std::unique_ptr<Sheet>> g_sheets; // the main thread's

        // ---- the worker ----

        std::mutex g_queueLock;
        std::condition_variable g_queueWake;
        std::deque<std::shared_ptr<Job>> g_queue;
        bool g_workerUp = false;

        void Worker()
        {
            for (;;)
            {
                std::shared_ptr<Job> job;
                {
                    std::unique_lock<std::mutex> lock(g_queueLock);
                    g_queueWake.wait(lock, [] { return !g_queue.empty(); });
                    job = std::move(g_queue.front());
                    g_queue.pop_front();
                }
                sheet::Run(*job);
            }
        }

        void Submit(std::shared_ptr<Job> job)
        {
            std::lock_guard<std::mutex> lock(g_queueLock);
            if (!g_workerUp)
            {
                // Like the client's "Component" thread (CCharacterComponent::ThreadInitialize 0x004F16F0): one worker, for
                // the process's life (detached: never joined at exit).
                std::thread(Worker).detach();
                g_workerUp = true;
            }
            g_queue.push_back(std::move(job));
            g_queueWake.notify_one();
        }

        // ---- the recipe's files ----

        struct File
        {
            std::string name;
            std::shared_ptr<std::vector<uint8_t>> bytes;
            void* async = nullptr;
            bool ready = false, failed = false;
            uint64_t used = 0;
        };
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

        // ---- the layout ----

        const WXL_AppearanceApi* Api()
        {
            static const wxl::Service<wxl::Appearance> service;
            const wxl::Appearance* a = service.Get();
            return a ? a->Table() : nullptr;
        }

        struct Layout
        {
            uint32_t w = 0, h = 0;
            std::vector<WXL_TextureSection> sections;
            sheet::Rect Of(uint32_t type) const
            {
                for (const WXL_TextureSection& s : sections)
                    if (s.sectionType == type)
                        return {s.x, s.y, s.width, s.height};
                return {};
            }
            /// A recipe layer's rectangle: the whole sheet for the mask -1, else the first section (table order) whose
            /// type's bit the mask has.
            sheet::Rect ForMask(uint32_t mask) const
            {
                if (mask == 0xFFFFFFFFu)
                    return {0, 0, w, h};
                for (const WXL_TextureSection& s : sections)
                    if (s.sectionType < 32 && (mask >> s.sectionType) & 1)
                        return {s.x, s.y, s.width, s.height};
                return {};
            }
        };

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

        sheet::Rect Scaled(sheet::Rect r, uint32_t div) { return {r.x / div, r.y / div, r.w / div, r.h / div}; }

        bool Pow2(uint32_t v) { return v && !(v & (v - 1)); }

        sheet::Mips::Format FormatOf(uint32_t setting)
        {
            return setting == 1 ? sheet::Mips::Dxt1 : setting == 2 ? sheet::Mips::Dxt5 : sheet::Mips::Argb;
        }
        EGxTexFormat GxFormat(sheet::Mips::Format f) { return f == sheet::Mips::Dxt1 ? GxTex_Dxt1 : f == sheet::Mips::Dxt5 ? GxTex_Dxt5 : GxTex_Argb8888; }
        const char* FormatName(sheet::Mips::Format f) { return f == sheet::Mips::Dxt1 ? "DXT1" : f == sheet::Mips::Dxt5 ? "DXT5" : "A8R8G8B8"; }

        /// The active player's component: ComponentData flag 2 (CGUnit_C::BuildComponentObject 0x0071D010, its guid the
        /// active player's), or the one its unit holds now (CGUnit_C +0xB4C: the character selection's component handed
        /// on, CGUnit_C::InitializeActivePlayerComponent 0x0071CFA0). The player read, not kept.
        bool Active(const Component& c)
        {
            if (c.DataFlags() & 2)
                return true;
            const uint8_t* player = stock::ActivePlayer();
            return player && *reinterpret_cast<void* const*>(player + 0xB4C) == c.p;
        }

        // ---- deciding ----

        /// A component's sheet when it is a retail one: its model chunked, a ChrModel of a sheet layout for its race and
        /// sex, its skin not baked (ComponentData flag 1: CCharacterComponent::SkinNpc). Decided once.
        Sheet* RetailSheet(uint8_t* self)
        {
            if (!g_config.on || !self)
                return nullptr;
            auto& slot = g_sheets[self];
            if (!slot)
                slot = std::make_unique<Sheet>();
            Sheet& s = *slot;
            if (!s.decided)
            {
                const Component c{self};
                CM2Model* model = c.Model();
                Look look;
                Layout layout;
                s.retail = model && native::Newer(model->m_shared) && !(c.DataFlags() & 1) && ComponentLook(self, look) &&
                           LayoutOf(look.chrModel, layout);
                s.chrModel = look.chrModel;
                s.extra = look.extra;
                s.decided = true;
            }
            return s.retail ? &s : nullptr;
        }

        Sheet* Find(const void* component)
        {
            const auto it = g_sheets.find(component);
            return it != g_sheets.end() && it->second->retail ? it->second.get() : nullptr;
        }

        /// The model hidden before the first sheet shown again (the component's own model: alive while it is).
        void Unhide(const Component& c, Sheet& s)
        {
            if (s.hidden && s.hiddenModel && c.Model() == s.hiddenModel)
                ShowModel(s.hiddenModel, s.hidden);
            s.hidden = 0;
            s.hiddenModel = nullptr;
        }

        /// The sheet's rectangles of the client's dirty sections: types 0 to 7 the same numbers (the 3.3.5 sections at
        /// twice their size), the faces (8, 9) the head's sections (types 9 and 10).
        std::vector<sheet::Rect> DirtyRects(uint32_t dirty, const Layout& layout, uint32_t div)
        {
            std::vector<sheet::Rect> out;
            for (uint32_t s = 0; s < 8; ++s)
                if ((dirty >> s) & 1)
                    if (const sheet::Rect r = layout.Of(s); !r.Empty())
                        out.push_back(Scaled(r, div));
            if (dirty & 0x300)
                for (uint32_t type : {9u, 10u})
                    if (const sheet::Rect r = layout.Of(type); !r.Empty())
                        out.push_back(Scaled(r, div));
            return out;
        }

        /// The client's armour layers of a section, as its RenderPrepAU..FO paste them (0x004F09D0..0x004F0E40): the
        /// layers [first, last) of m_layerMask; the legs' range narrowed by the component's flag 0x20.
        void LayerRange(uint32_t section, uint32_t flags, uint32_t& first, uint32_t& last)
        {
            const bool f20 = (flags & 0x20) != 0;
            static constexpr uint32_t kLast[8] = {2, 7, 1, 5, 7, 3, 6, 1};
            first = 0, last = kLast[section];
            if (section == 5)
                first = f20 ? 1 : 0, last = f20 ? 2 : 3;
            else if (section == 6)
                first = f20 ? 1 : 0, last = f20 ? 4 : 6;
        }

        /// A texture cache entry's BLP bytes (CACHEENTRY: async object +0x18, data +0xAC,
        /// size:20 and loadFailed:1 at +0xB0), copied; empty when not read.
        std::vector<uint8_t> CacheEntryBytes(const uint8_t* entry)
        {
            if (!entry)
                return {};
            const void* asyncObject = *reinterpret_cast<void* const*>(entry + 0x18);
            const auto* data = *reinterpret_cast<const uint8_t* const*>(entry + 0xAC);
            const uint32_t bits = *reinterpret_cast<const uint32_t*>(entry + 0xB0);
            const uint32_t size = bits & 0xFFFFF;
            if (!data || asyncObject || (bits >> 20) & 1 || size < 0x94)
                return {};
            return std::vector<uint8_t>(data, data + size);
        }

        /// A texture cache entry's file name (CACHEENTRY m_fileName, +0x24, 128 bytes: the cache's key, so one name is
        /// one file's bytes), empty when there is none.
        std::string CacheEntryName(const uint8_t* entry)
        {
            if (!entry)
                return {};
            const char* name = reinterpret_cast<const char*>(entry + 0x24);
            size_t n = 0;
            while (n < 128 && name[n])
                ++n;
            return std::string(name, n);
        }

        /// FNV-1a over bytes (a cache entry of no name: its bytes are its identity).
        uint64_t Fnv(const std::vector<uint8_t>& bytes)
        {
            uint64_t h = 0xCBF29CE484222325ull;
            for (const uint8_t b : bytes)
                h = (h ^ b) * 0x100000001B3ull;
            return h;
        }

        void KeyRect(std::string& key, const sheet::Rect& r)
        {
            key += '|' + std::to_string(r.x) + ',' + std::to_string(r.y) + ',' + std::to_string(r.w) + ',' + std::to_string(r.h) + ';';
        }

        void LogOnce(const char* what, uint32_t key, const std::string& line)
        {
            static std::mutex lock;
            static std::set<std::pair<std::string, uint32_t>> told;
            std::lock_guard<std::mutex> guard(lock);
            if (told.size() < 256 && told.insert({what, key}).second)
                wxl::Log::Warn("characters: {}", line.c_str());
        }

        enum class Built { Ready, Pending, Failed };

        /// Builds the job of a composition, its files read: Pending while a file is being read (asked again at the next
        /// Update), Failed when the sheet cannot be made (logged). `key` is the request written out (SheetCache.hpp): the
        /// size and format, each recipe layer's file, blend and rectangle in paint order, each armour layer's file (the
        /// client's texture cache entry's name and size; a retail item's file) and rectangle in paste order. A shared
        /// sheet is always composed whole (its key the whole of what it is made of).
        Built BuildJob(const Component& c, Sheet& s, bool share, std::shared_ptr<Job>& out, std::string& key)
        {
            Look look;
            Layout layout;
            if (!ComponentLook(c.p, look) || !LayoutOf(look.chrModel, layout))
                return Built::Failed;
            const uint32_t div = std::clamp<uint32_t>(g_config.divisor, 1, 4);
            const uint32_t w = layout.w / div, h = layout.h / div;
            if (!Pow2(w) || !Pow2(h))
            {
                LogOnce("size", look.chrModel, "ChrModel " + std::to_string(look.chrModel) + ": sheet " + std::to_string(w) + "x" +
                                                   std::to_string(h) + " is not a power of two: the client's sheet kept");
                return Built::Failed;
            }
            auto job = std::make_shared<Job>();
            sheet::Request& rq = job->request;
            rq.w = w, rq.h = h;
            const bool hostCompose = sheet::HostCompositorActive();
            rq.format = hostCompose ? sheet::Mips::Argb : FormatOf(Active(c) ? g_config.activeFormat : g_config.otherFormat);
            key = std::to_string(w) + 'x' + std::to_string(h) + ' ' + FormatName(rq.format) + ';';
            sheet::RecipeBuilder recipeBuilder(w, h, sheet::RetailOverlay());

            // The recipe's layers of the skin sheet (texture type 1), in paint order (ChrModelTextureLayer.Layer).
            bool pending = false;
            for (const WXL_TextureLayer& layer : look.layers)
            {
                if (layer.textureType != 1)
                    continue;
                const sheet::Rect rect = Scaled(layout.ForMask(layer.sectionMask), div);
                const char* name = bind::MaterialTexture(layer.materialResourceId);
                if (rect.Empty() || !name || !*name)
                {
                    LogOnce("layer", layer.materialResourceId, "ChrModel " + std::to_string(look.chrModel) + " material " +
                                                                   std::to_string(layer.materialResourceId) +
                                                                   (rect.Empty() ? ": no section of its mask" : ": no file (wxl.fdid)") + ": left out");
                    continue;
                }
                const sheet::Blend blend = sheet::BlendOf(layer.blendMode);
                if (hostCompose)
                {
                    recipeBuilder.AddLayer(0, static_cast<uint8_t>(blend), rect, name);
                    ++job->stats.layers;
                }
                else
                {
                    File* file = Want(name);
                    if (file->failed)
                        continue;
                    if (!file->ready)
                    {
                        pending = true;
                        continue;
                    }
                    rq.layers.push_back({file->bytes, blend, rect});
                }
                key += 'L' + std::string(name) + '|' + std::to_string(static_cast<uint32_t>(blend));
                KeyRect(key, rect);
                const char* slash = std::strrchr(name, '\\');
                job->recipe += (job->recipe.empty() ? "" : ", ") + std::string(slash ? slash + 1 : name) + " (mode " +
                               std::to_string(layer.blendMode) + ")";
            }

            // The client's armour, section by section (types 0 to 7 the client's sections; the faces have none).
            for (uint32_t section = 0; section < 8; ++section)
            {
                const sheet::Rect rect = Scaled(layout.Of(section), div);
                if (rect.Empty())
                    continue;
                uint32_t first = 0, last = 0;
                LayerRange(section, c.Flags(), first, last);
                for (uint32_t l = first; l < last; ++l)
                    if ((c.LayerMask(section) >> l) & 1)
                    {
                        const uint8_t* entry = c.LayerTex(section, l);
                        const std::string name = CacheEntryName(entry);
                        if (hostCompose && !name.empty())
                        {
                            key += 'I' + name;
                            KeyRect(key, rect);
                            recipeBuilder.AddLayer(1, 0, rect, name);
                            ++job->stats.items;
                        }
                        else if (std::vector<uint8_t> bytes = CacheEntryBytes(entry); !bytes.empty())
                        {
                            key += 'I' + (name.empty() ? '#' + std::to_string(Fnv(bytes)) : name) + '|' + std::to_string(bytes.size());
                            KeyRect(key, rect);
                            if (hostCompose)
                            {
                                recipeBuilder.AddLayer(1, 0, rect, {}, bytes.data(), bytes.size());
                                ++job->stats.items;
                            }
                            else
                                rq.items.push_back({std::move(bytes), rect});
                        }
                    }
            }
            // A later source's armour (the retail items), over the client's.
            if (g_armour)
            {
                ArmourTexture given[64];
                const size_t n = std::min<size_t>(g_armour(c.p, given, 64), 64);
                std::stable_sort(given, given + n, [](const ArmourTexture& a, const ArmourTexture& b) { return a.layer < b.layer; });
                for (size_t i = 0; i < n; ++i)
                {
                    char path[bind::kNameSize];
                    const sheet::Rect rect = given[i].section < 8 ? Scaled(layout.Of(given[i].section), div) : sheet::Rect{};
                    if (rect.Empty() || !bind::NameOf(given[i].fileDataId, "blp", path))
                        continue;
                    if (hostCompose)
                    {
                        recipeBuilder.AddLayer(1, 0, rect, path);
                        ++job->stats.items;
                    }
                    else
                    {
                        File* file = Want(path);
                        if (!file->ready)
                        {
                            pending = pending || !file->failed;
                            continue;
                        }
                        rq.items.push_back({*file->bytes, rect});
                    }
                    key += 'R' + std::string(path);
                    KeyRect(key, rect);
                }
            }
            if (pending)
                return Built::Pending;

            if (hostCompose)
            {
                job->out = std::make_shared<sheet::Mips>();
                job->out->w = w;
                job->out->h = h;
                job->out->format = rq.format;
                job->out->hostRecipe = recipeBuilder.Finish();
                job->done.store(true);
            }
            else
            {
                // A sheet already on the texture: only the dirty sections composed again over it.
                const bool full = share || (c.Flags() & 1) || c.Dirty() == 0xFFFFFFFFu || !s.current || s.current->w != w ||
                                  s.current->h != h || s.current->format != rq.format;
                if (!full)
                {
                    rq.dirty = DirtyRects(c.Dirty(), layout, div);
                    rq.previous = s.current;
                }
            }
            s.chrModel = look.chrModel;
            s.extra = look.extra;
            s.askSubject = look.hasSubject;
            s.askRevision = look.revision;
            out = std::move(job);
            return Built::Ready;
        }

        /// Whether a component's sheet is shared (PlayerHdSheetShare): every one but the active player's, which keeps its
        /// own (its dirty sections composed again over it, its format PlayerHdSheetActiveFormat).
        bool Shares(const Component& c) { return g_config.share && !Active(c); }

        /// Asks a component's composition: its job to the worker, or the shared sheet of the same request (made once:
        /// composed, under way, or idle), the component's request the sheet's own (flag 1). False when the sheet cannot
        /// be made: the component is no retail sheet's any more (the client composes it).
        bool Ask(const Component& c, Sheet& s)
        {
            if (!s.waiting)
                s.asked = std::chrono::steady_clock::now(), s.waiting = true;
            const bool share = Shares(c);
            std::shared_ptr<Job> job;
            std::string key;
            const Built built = BuildJob(c, s, share, job, key);
            if (built == Built::Failed)
            {
                LogOnce("failed", s.chrModel, "ChrModel " + std::to_string(s.chrModel) + ": no retail sheet can be made: the client's composition");
                Unhide(c, s);
        if (c.Model())
            spawnfade::Cancel(c.Model());
                s.retail = false;
                return false;
            }
            if (built == Built::Pending)
                return true;
            if (s.job)
                s.job->dropped = true; // a job the client dropped (SetDirtySections, SetTexturesDirty): its result unused
            s.job.reset();
            if (s.wanted)
                g_shared.Release(s.wanted); // a shared sheet waited for and no longer wanted
            s.wanted = nullptr;
            if (share)
            {
                bool submit = false;
                s.wanted = g_shared.Acquire(key, job, submit);
                s.jobDirty.clear();
                if (submit && !job->done.load())
                    Submit(std::move(job));
            }
            else
            {
                s.job = job;
                s.jobDirty = job->request.dirty;
                if (!job->done.load())
                    Submit(std::move(job));
            }
            s.request.flags = 1;
            c.Request() = &s.request;
            return true;
        }

        /// The sheets' own CPU copies (not shared) and their count.
        size_t OwnBytes(uint32_t* count)
        {
            size_t total = 0;
            uint32_t n = 0;
            for (const auto& [key, s] : g_sheets)
                if (s->current && !s->entry)
                    total += s->current->bytes.size(), ++n;
            if (count)
                *count = n;
            return total;
        }

        /// The component's base texture let go: a shared sheet's reference closed (the texture stays the entry's and its
        /// other holders'), any other one as the component's destructor lets its own go (0x004EFCA0: it may no longer
        /// update, then closed); the shared entry it showed released.
        void DropBase(const Component& c, Sheet& s)
        {
            if (void* base = c.BaseTexture())
            {
                if (!(s.entry && base == s.entry->texture))
                    stock::GxTexSetCannotUpdate(stock::TextureGetGxTex(base, 1, nullptr));
                stock::HandleClose(base);
                c.BaseTexture() = nullptr;
            }
            if (s.entry)
                g_shared.Release(s.entry);
            s.entry = nullptr;
            s.texture = nullptr;
        }

        /// The composed sheet on the component's own texture: made again when there is none of that size and format (as
        /// CreateBaseTexture makes the client's, 0x004EFF10), then the whole of it or its dirty rectangles updated.
        void Upload(const Component& c, Sheet& s, std::shared_ptr<const sheet::Mips> mips, const std::vector<sheet::Rect>& dirty)
        {
            const bool same = !s.entry && s.texture && s.texture == c.BaseTexture() && s.current && s.current->w == mips->w &&
                              s.current->h == mips->h && s.current->format == mips->format;
            if (!same)
                DropBase(c, s);
            s.current = std::move(mips);
            const sheet::Mips& m = *s.current;
            if (!same)
            {
                CGxTexFlags flags;
                stock::CGxTexFlags_ctor(&flags, nullptr, GxTex_LinearMipLinear, 0, 0, 0, 0, 0, 1, 0, 0, 0);
                const EGxTexFormat format = GxFormat(m.format);
                s.texture = stock::TextureCreate(m.w, m.h, format, format, flags, c.p, &UpdateSheetTexture, "CharacterBaseSkinRetail", 1);
                c.BaseTexture() = s.texture;
                if (s.texture && c.Model())
                    stock::ReplaceTexture(c.Model(), nullptr, 1, s.texture);
            }
            if (!s.texture)
                return;
            void* gx = stock::TextureGetGxTex(s.texture, 1, nullptr);
            if (!gx)
                return;
            if (!same || dirty.empty())
                stock::GxTexUpdate(gx, 0, 0, static_cast<int32_t>(m.w), static_cast<int32_t>(m.h), 1);
            else
                for (const sheet::Rect& r : dirty)
                    stock::GxTexUpdate(gx, static_cast<int32_t>(r.x), static_cast<int32_t>(r.y), static_cast<int32_t>(r.x + r.w),
                                       static_cast<int32_t>(r.y + r.h), 1);
        }

        /// A shared sheet on the component: the entry's texture made the first time it is shown (its user argument the
        /// entry's id, never reused: UpdateSharedTexture), then a reference of it the component's base texture and its
        /// model's skin (CM2Model::ReplaceTexture 0x00825260 takes its own reference, HandleDuplicate). The entry it
        /// showed before released. `e` comes with the reference Acquire gave the sheet.
        void UploadShared(const Component& c, Sheet& s, Entry* e)
        {
            const sheet::Mips& m = *e->mips;
            if (!e->texture)
            {
                CGxTexFlags flags;
                stock::CGxTexFlags_ctor(&flags, nullptr, GxTex_LinearMipLinear, 0, 0, 0, 0, 0, 1, 0, 0, 0);
                const EGxTexFormat format = GxFormat(m.format);
                e->texture = stock::TextureCreate(m.w, m.h, format, format, flags, reinterpret_cast<void*>(uintptr_t{e->id}),
                                                  &UpdateSharedTexture, "CharacterBaseSkinShared", 1);
                if (void* gx = e->texture ? stock::TextureGetGxTex(e->texture, 1, nullptr) : nullptr)
                    stock::GxTexUpdate(gx, 0, 0, static_cast<int32_t>(m.w), static_cast<int32_t>(m.h), 1);
            }
            if (e == s.entry)
                g_shared.Release(e); // the same sheet again: the sheet's one reference kept
            else
            {
                DropBase(c, s);
                s.entry = e;
            }
            if (e->texture && c.BaseTexture() != e->texture)
            {
                // Init (0x004F24D0) closes the base texture of a skin not baked: a reference given again.
                if (void* base = c.BaseTexture())
                {
                    stock::GxTexSetCannotUpdate(stock::TextureGetGxTex(base, 1, nullptr));
                    stock::HandleClose(base);
                }
                c.BaseTexture() = stock::HandleDuplicate(e->texture);
                if (c.Model())
                    stock::ReplaceTexture(c.Model(), nullptr, 1, e->texture);
            }
            s.current = e->mips;
        }

        /// An entry let go by the cache: its texture as the component's destructor lets a texture go.
        void EvictShared(Entry& e)
        {
            if (e.texture)
            {
                stock::GxTexSetCannotUpdate(stock::TextureGetGxTex(e.texture, 1, nullptr));
                stock::HandleClose(e.texture);
                e.texture = nullptr;
            }
        }

        /// The summary line: compositions and reuses since the last one and since start, worker time, the memory held
        /// (shared, own, idle). At most once a minute, and only when a sheet was shown since.
        void Summary(bool force)
        {
            const auto now = std::chrono::steady_clock::now();
            const bool any = g_window.sharedComposed || g_window.reused || g_window.ownComposed;
            if (!any || (!force && now - g_lastSummary < std::chrono::seconds(60)))
                return;
            g_lastSummary = now;
            uint32_t held = 0, holders = 0, idle = 0, own = 0;
            const size_t heldBytes = g_shared.HeldBytes(&held, &holders), idleBytes = g_shared.IdleBytes(&idle), ownBytes = OwnBytes(&own);
            const sheet::SharedSheets::Totals& t = g_shared.Seen();
            wxl::Log::Info("characters: skin sheets since the last line: {} composed to be shared ({:.0f} ms on the worker), {} shown from a "
                           "sheet composed before, {} own composed ({:.0f} ms); since start {} / {} / {} ({:.0f} ms on the worker in all; "
                           "{} joined a composition under way, {} dropped, {} idle let go); now {} shared sheets for {} components "
                           "{:.1f} MiB, {} own {:.1f} MiB, {} idle {:.1f} MiB of {} MiB (PlayerHdSheetShare, PlayerHdSheetCacheMb)",
                           g_window.sharedComposed, g_window.sharedMs, g_window.reused, g_window.ownComposed, g_window.ownMs,
                           g_total.sharedComposed, g_total.reused, g_total.ownComposed, g_total.sharedMs + g_total.ownMs, t.joined,
                           t.dropped, t.evicted, held, holders, heldBytes / 1048576.0, own, ownBytes / 1048576.0, idle,
                           idleBytes / 1048576.0, g_config.cacheMb);
            g_window = {};
        }

        /// A sheet shown: its composition (composedNow) or the shared sheet it was given, composed before for another
        /// component or under way when it asked.
        void Tell(const Component& c, const Sheet& s, const sheet::Mips& m, const sheet::Stats& st, const std::string& recipe, double waitedMs,
                  const Entry* shared, bool composedNow)
        {
            static uint32_t first = 0, partial = 0, reused = 0;
            const bool isFirst = s.composed == 1;
            uint32_t& n = !composedNow ? reused : isFirst ? first : partial;
            const uint32_t keep = !composedNow ? 32 : isFirst ? 200 : 32;
            if (++n > keep && n % (isFirst && composedNow ? 100 : 200))
                return;
            uint32_t own = 0, held = 0, holders = 0, idle = 0;
            const size_t total = OwnBytes(&own) + g_shared.HeldBytes(&held, &holders) + g_shared.IdleBytes(&idle);
            const std::string sharing = shared ? ", shared sheet " + std::to_string(shared->id) + " now shown by " + std::to_string(shared->refs) +
                                                     " component(s)"
                                               : ", its own";
            if (!composedNow)
            {
                wxl::Log::Info("characters: skin sheet race {} sex {} (ChrModel {}{}{}): {}x{} {} {:.1f} MiB{}, composed before ({:.1f} ms "
                               "on the worker then): nothing composed, {:.0f} ms from the request; {} own + {} shared + {} idle sheets, "
                               "{:.1f} MiB in all (PlayerHdSheetShare)",
                               c.Race(), c.Sex(), s.chrModel, s.extra ? ", extra " : "", s.extra ? std::to_string(s.extra).c_str() : "", m.w,
                               m.h, FormatName(m.format), m.bytes.size() / 1048576.0, sharing.c_str(), st.ms, waitedMs, own, held, idle,
                               total / 1048576.0);
                return;
            }
            wxl::Log::Info("characters: skin sheet race {} sex {} (ChrModel {}{}{}): {}x{} {} {:.1f} MiB{}, {} on the worker in {:.1f} ms "
                           "({} recipe layers, {} armour layers{}), {:.0f} ms from the request; {} own + {} shared + {} idle sheets, "
                           "{:.1f} MiB in all (PlayerHdSheet) | recipe in paint order: {}",
                           c.Race(), c.Sex(), s.chrModel, s.extra ? ", extra " : "", s.extra ? std::to_string(s.extra).c_str() : "",
                           m.w, m.h, FormatName(m.format), m.bytes.size() / 1048576.0, sharing.c_str(),
                           st.partial ? "its dirty sections composed again" : "composed", st.ms, st.layers, st.items,
                           st.failed ? (", " + std::to_string(st.failed) + " not decoded").c_str() : "", waitedMs, own, held, idle,
                           total / 1048576.0, recipe.empty() ? "none" : recipe.c_str());
        }
    }

    // ---- the natives ----

    // CCharacterComponent::CreateComponentRequest, Wow.exe 0x004F1790 (thiscall): from Update, the textures loaded.
    void __fastcall CCharacterComponent_CreateComponentRequest(uint8_t* self, void* edx)
    {
        Sheet* s = RetailSheet(self);
        if (!s || !Ask(Component{self}, *s))
            g_create(self, edx);
    }

    // CCharacterComponent::RenderPrepSections, 0x004F14A0 (thiscall): Update without the thread, RenderPrep waiting. A
    // retail sheet is the worker's: asked there, the component left to the queue (RenderPrep relinks it while
    // m_flags bit 0 or its dirty sections are set).
    void __fastcall CCharacterComponent_RenderPrepSections(uint8_t* self, void* edx)
    {
        Sheet* s = RetailSheet(self);
        if (!s)
            return g_sections(self, edx);
        if (Component{self}.Request() != &s->request && !Ask(Component{self}, *s))
            g_sections(self, edx);
    }

    // CCharacterComponent::ProcessFinishedRequest, 0x004F0E80 (thiscall): from Update, the request's flag 2 set.
    void __fastcall CCharacterComponent_ProcessFinishedRequest(uint8_t* self, void* edx)
    {
        const Component c{self};
        Sheet* s = Find(self);
        if (!s || c.Request() != &s->request)
            return g_finished(self, edx);
        std::shared_ptr<Job> job = std::move(s->job);
        Entry* shared = s->wanted;
        s->wanted = nullptr;
        bool composedNow = true;
        if (shared)
        {
            composedNow = !shared->mips;
            if (!g_shared.Take(*shared))
            {
                g_shared.Release(shared);
                shared = nullptr;
            }
        }
        if (!shared && (!job || !job->out))
        {
            // Nothing composed (an empty request, a shared composition that gave nothing): the request let go, the
            // component still dirty (RenderPrep queues it again).
            s->request.flags &= ~1u;
            c.Request() = nullptr;
            return;
        }
        InRenderPrep() = 1;
        if (c.Flags() & 4)
            stock::GeosRenderPrep(self, nullptr);
        {
            ++s->composed;
            const double waited = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - s->asked).count();
            if (shared)
            {
                UploadShared(c, *s, shared);
                if (composedNow)
                {
                    ++g_seen.composed;
                    ++g_window.sharedComposed, ++g_total.sharedComposed;
                    g_window.sharedMs += shared->stats.ms, g_total.sharedMs += shared->stats.ms;
                }
                else
                {
                    ++g_seen.reused;
                    ++g_window.reused, ++g_total.reused;
                }
                Tell(c, *s, *shared->mips, shared->stats, shared->recipe, waited, shared, composedNow);
            }
            else
            {
                ++g_seen.composed;
                ++g_window.ownComposed, ++g_total.ownComposed;
                g_window.ownMs += job->stats.ms, g_total.ownMs += job->stats.ms;
                Upload(c, *s, job->out, s->jobDirty);
                Tell(c, *s, *job->out, job->stats, job->recipe, waited, nullptr, true);
            }
        }
        Unhide(c, *s); // the first sheet and the recipe's geosets on it: shown
        if (s->composed == 1 && sheet::HostCompositorActive() && stock::ActivePlayer() && !Active(c) && c.Model())
            spawnfade::Start(c.Model());
        // The look of that revision is whole on the model (wxl.character-look: ready, the listeners).
        if (s->askSubject)
            looks::SheetShown(self, s->askRevision);
        s->waiting = false;
        s->request.flags &= ~1u;
        c.Request() = nullptr;
        c.Flags() &= ~1u;
        c.Dirty() = 0;
        stock::DestroyRenderTextures(self, nullptr);
        InRenderPrep() = 0;
    }

    // CCharacterComponent::RenderPrepAll, 0x004EE2A0 (thiscall): only from the client's texture callback at a Lock. A
    // retail sheet's texture has its own callback; should a client texture of a retail component still ask, nothing is
    // composed on the main thread.
    void __fastcall CCharacterComponent_RenderPrepAll(uint8_t* self, void* edx)
    {
        if (!Find(self))
            return g_all(self, edx);
        LogOnce("prepall", 0, "RenderPrepAll asked for a retail sheet: left to the worker");
    }

    // CCharacterComponent::RenderPrep, 0x004F1520 (thiscall, its result in al): a retail sheet never waited for on the
    // main thread; asked as when not waiting (queued). Its answer, "drawable":
    //  - the client's (0 while m_flags bit 0 is set: the textures to compose; CGUnit_C::ShouldRender 0x00730F89 hides
    //    the unit, CGDressUpModelFrame::UpdateModel and CSimpleModel::IsDrawable hide their model);
    //  - but 1 once a sheet is on the texture: the model drawn with it, its geosets kept, while the next one composes (an
    //    armour or an appearance change never makes it blink);
    //  - before the first sheet, a caller that asked to wait draws the model without asking again (the selection and
    //    creation screens: UpdateModelStreamingState 0x004E6AE0, RenderPrep(1) then CM2Model::IsDrawable; the barber
    //    shop): the model hidden by its visibility bits as that function hides it while streaming, shown again with the
    //    first sheet (ProcessFinishedRequest), at FreeComponent, or when no sheet can be made.
    uint32_t __fastcall CCharacterComponent_RenderPrep(uint8_t* self, void* edx, int32_t wait)
    {
        Sheet* s = RetailSheet(self);
        if (!s)
            return g_prep(self, edx, wait) & 0xFF;
        if (g_prep(self, edx, 0) & 0xFF)
            return 1;
        if (s->current)
            return 1;
        const Component c{self};
        if (wait && !s->hidden && c.Model())
        {
            s->hiddenModel = c.Model();
            s->hidden = HideModel(s->hiddenModel);
        }
        return 0;
    }

    // CM2Model::AttachToParent, Wow.exe 0x00831630. A model hidden before its first sheet is hidden again once
    // attached: the selection and creation screens attach the character's model to their background model after
    // CGlueLoading::StartLoad hid it (CCharacterCreation::SetCharCustomizeModel 0x004E0040, from the interface's
    // SetCharCustomizeBackground once the race is chosen: a new background, then the character attached to it), and
    // AttachToParent sets the attached model's visibility bits, so the character was drawn from then to its first
    // sheet with no skin texture and none of its look's geosets (they are decided with that sheet,
    // ProcessFinishedRequest).
    namespace
    {
    void __fastcall CM2Model_AttachToParent(void* self, void* edx, void* parent, uint32_t id, const void* position, int32_t attachToRoot)
    {
        g_attach(self, edx, parent, id, position, attachToRoot);
        if (!g_keepHidden || !self)
            return;
        for (auto& [component, s] : g_sheets)
        {
            if (!s->retail || s->hiddenModel != self || s->current)
                continue;
            const uint32_t bits = HideModel(self);
            s->hidden |= bits;
            if (bits)
            {
                const Component c{static_cast<uint8_t*>(const_cast<void*>(component))};
                LogOnce("rehide", c.Race() * 2 + c.Sex(),
                        "race " + std::to_string(c.Race()) + " sex " + std::to_string(c.Sex()) +
                            ": its model, hidden before its first sheet, was attached again (CM2Model::AttachToParent sets its "
                            "visibility bits: the selection or creation screen's background): hidden again until the sheet "
                            "(PlayerHdKeepHidden)");
            }
        }
    }
    }

    // CCharacterComponent::Update, 0x004F18F0 (EVENT_ID_POLL): a sheet's request marked done (flag 2) when its job is,
    // the client's Update then finishing it.
    int32_t __cdecl CCharacterComponent_Update(const void* data, void* param)
    {
        for (auto& [key, s] : g_sheets)
        {
            const Component c{static_cast<uint8_t*>(const_cast<void*>(key))};
            if (s->retail && c.Request() == &s->request && ((s->job && s->job->done.load()) || (s->wanted && s->wanted->Ready())))
                s->request.flags |= 2;
        }
        Trim();
        Summary(false);
        const int32_t result = g_update(data, param);
        // The client's poll, on the glue screens too: the models a changed look has made again, outside the queue's
        // walk (character/Looks.hpp).
        looks::Frame();
        return result;
    }

    // Before CCharacterComponent::FreeComponent (0x004F16C0): the model still the component's (its destructor releases
    // it), shown again if this hid it. A shared sheet's reference closed here and the base texture put to null, so the
    // destructor (0x004EFCA0: GxTexSetCannotUpdate, then HandleClose) never marks the shared texture as one that may no
    // longer update while other components show it; the shared sheets it showed or waited for released.
    void BeforeFree(uint8_t* component)
    {
        const auto it = g_sheets.find(component);
        if (it == g_sheets.end())
            return;
        const Component c{component};
        Sheet& s = *it->second;
        Unhide(c, s);
        if (c.Model())
            spawnfade::Cancel(c.Model());
        if (s.entry)
        {
            if (void* base = c.BaseTexture(); base && base == s.entry->texture)
            {
                stock::HandleClose(base);
                c.BaseTexture() = nullptr;
            }
            g_shared.Release(s.entry);
            s.entry = nullptr;
        }
        if (s.wanted)
            g_shared.Release(s.wanted);
        s.wanted = nullptr;
    }

    // After it: the destructor has written the request's flags and let the texture go; the sheet dropped, its job, if
    // any, finishing on its own copies.
    void AfterFree(const void* component)
    {
        const auto it = g_sheets.find(component);
        if (it == g_sheets.end())
            return;
        if (it->second->job)
            it->second->job->dropped = true;
        g_sheets.erase(it);
    }

    uint32_t HideModel(void* model)
    {
        if (!model)
            return 0;
        auto* p = static_cast<uint8_t*>(model);
        uint32_t& flags = *reinterpret_cast<uint32_t*>(p + 0x10);
        const bool attached = *reinterpret_cast<void* const*>(p + 0x48) != nullptr;
        const uint32_t bits = flags & (attached ? 0x80u | 0x20000u : 0x8u | 0x10000u);
        flags &= ~bits;
        return bits;
    }

    void ShowModel(void* model, uint32_t bits)
    {
        if (model)
            *reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(model) + 0x10) |= bits;
    }

    // The retail sheet's texture callback (GxTexUserFunc, cdecl: CGxDeviceD3d::ITexUpload 0x006A2D80 calls Lock, a
    // Latch per level, Unlock; ITexForceRecreation 0x006A2AA0 a Recreate after a Reset).
    void __cdecl UpdateSheetTexture(uint32_t command, uint32_t width, uint32_t height, uint32_t face, uint32_t level, void* userArg,
                                    uint32_t& texelStrideInBytes, const void*& texels)
    {
        (void)width, (void)height, (void)face;
        switch (command)
        {
        case 0: // Lock: nothing composed here; hands the compact recipe when the 64-bit host composes
        {
            ++g_seen.locks;
            const Sheet* s = Find(userArg);
            const sheet::Mips* m = s ? s->current.get() : nullptr;
            if (m && !m->hostRecipe.empty())
            {
                texels = m->hostRecipe.data();
                texelStrideInBytes = sheet::kRecipePitchMask | static_cast<uint32_t>(m->hostRecipe.size() & 0x00FFFFFFu);
            }
            break;
        }
        case 1: // Latch: the CPU copy's level (none yet: nothing uploaded, as ITexUpload skips a null)
        {
            ++g_seen.latches;
            const Sheet* s = Find(userArg);
            const sheet::Mips* m = s ? s->current.get() : nullptr;
            texels = m ? m->Level(level) : nullptr;
            if (texels)
                texelStrideInBytes = m->Stride(level);
            break;
        }
        case 3: // Recreate: the CPU copy kept; nothing composed, no file read
            if (!g_seen.recreates++)
                wxl::Log::Info("characters: skin sheets recreated by the device: uploaded again from their CPU copy, nothing composed (PlayerHdSheet)");
            break;
        default:
            break;
        }
    }

    // A shared sheet's texture callback: its user argument the entry's id (an entry let go: nothing, and the cache has
    // marked its texture as one that may no longer update).
    void __cdecl UpdateSharedTexture(uint32_t command, uint32_t width, uint32_t height, uint32_t face, uint32_t level, void* userArg,
                                     uint32_t& texelStrideInBytes, const void*& texels)
    {
        (void)width, (void)height, (void)face;
        switch (command)
        {
        case 0:
        {
            ++g_seen.locks;
            const Entry* e = g_shared.ById(static_cast<uint32_t>(reinterpret_cast<uintptr_t>(userArg)));
            const sheet::Mips* m = e ? e->mips.get() : nullptr;
            if (m && !m->hostRecipe.empty())
            {
                texels = m->hostRecipe.data();
                texelStrideInBytes = sheet::kRecipePitchMask | static_cast<uint32_t>(m->hostRecipe.size() & 0x00FFFFFFu);
            }
            break;
        }
        case 1:
        {
            ++g_seen.latches;
            const Entry* e = g_shared.ById(static_cast<uint32_t>(reinterpret_cast<uintptr_t>(userArg)));
            const sheet::Mips* m = e ? e->mips.get() : nullptr;
            texels = m ? m->Level(level) : nullptr;
            if (texels)
                texelStrideInBytes = m->Stride(level);
            break;
        }
        case 3:
            if (!g_seen.recreates++)
                wxl::Log::Info("characters: skin sheets recreated by the device: uploaded again from their CPU copy, nothing composed (PlayerHdSheet)");
            break;
        default:
            break;
        }
    }

    void Configure(const Config& config)
    {
        g_config = config;
        g_shared.SetIdleBudget(size_t{config.cacheMb} << 20);
        g_shared.SetEvict(&EvictShared);
    }
    bool On() { return g_config.on && g_installed; }
    bool Shares() { return On() && g_config.share; }
    bool Composes(const void* component) { return g_installed && Find(component) != nullptr; }
    void ConfigureKeepHidden(bool on) { g_keepHidden = on; }
    void SetArmourSource(ArmourSource source) { g_armour = source; }
    Counters Seen() { return g_seen; }

    bool AdoptForTest(const void* component, uint32_t w, uint32_t h, uint32_t format)
    {
        auto s = std::make_unique<Sheet>();
        s->decided = s->retail = true;
        sheet::Request rq;
        rq.w = w, rq.h = h, rq.format = FormatOf(format);
        s->current = sheet::Compose(rq);
        const bool ok = s->current != nullptr;
        g_sheets[component] = std::move(s);
        return ok;
    }

    void ForgetForTest(const void* component) { g_sheets.erase(component); }

    bool Install()
    {
        namespace o = off::CCharacterComponent;
        if (!g_config.on)
            return false;
        g_installed = g_create.Attach("CCharacterComponent::CreateComponentRequest", o::CreateComponentRequest, &CCharacterComponent_CreateComponentRequest) &&
                      g_finished.Attach("CCharacterComponent::ProcessFinishedRequest", o::ProcessFinishedRequest, &CCharacterComponent_ProcessFinishedRequest) &&
                      g_sections.Attach("CCharacterComponent::RenderPrepSections", o::RenderPrepSections, &CCharacterComponent_RenderPrepSections) &&
                      g_all.Attach("CCharacterComponent::RenderPrepAll", o::RenderPrepAll, &CCharacterComponent_RenderPrepAll) &&
                      g_prep.Attach("CCharacterComponent::RenderPrep", o::RenderPrep, &CCharacterComponent_RenderPrep) &&
                      g_update.Attach("CCharacterComponent::Update", o::Update, &CCharacterComponent_Update);
        // A model hidden before its first sheet kept hidden when it is attached again (PlayerHdKeepHidden).
        if (g_installed && g_keepHidden &&
            !g_attach.Attach("CM2Model::AttachToParent (hidden before the first sheet)", ::wxl::offsets::CM2Model::AttachToParent,
                             &CM2Model_AttachToParent))
        {
            g_keepHidden = false;
            wxl::Log::Warn("characters: CM2Model::AttachToParent not hooked: a character attached to its screen's background before its "
                           "first sheet is drawn without its skin and geosets until the sheet");
        }
        if (!g_installed)
            g_config.on = false;
        // Sharing needs FreeComponent's before and after (character/CharacterGeosets.cpp): without them the
        // destructor would mark a shared texture as one that may no longer update.
        if (g_installed && g_config.share && !FreeSeen())
        {
            g_config.share = false;
            wxl::Log::Warn("characters: CCharacterComponent::FreeComponent not hooked: skin sheets are not shared (PlayerHdSheetShare)");
        }
        return g_installed;
    }
}
