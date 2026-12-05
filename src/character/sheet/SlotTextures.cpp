// SPDX-License-Identifier: GPL-3.0-or-later
// A retail character's texture slot of several layers, composed (character/sheet/SlotTextures.hpp).

#include "character/sheet/SlotTextures.hpp"

#include "bind/FileNames.hpp"
#include "character/sheet/SheetCompose.hpp"
#include "character/sheet/SheetRecipe.hpp"
#include "client/Types.hpp"
#include "render/Configuration.hpp"

#include "wxl/Log.hpp"
#include "wxl/offsets/CGxTexFlags.hpp"
#include "wxl/offsets/SFile.hpp"
#include "wxl/offsets/free/G.hpp"
#include "wxl/offsets/free/S.hpp"
#include "wxl/offsets/free/T.hpp"

#include <windows.h>

#include <map>
#include <memory>
#include <string>
#include <vector>

namespace wxl_modern_m2::character::slots
{
    using namespace wxl_modern_m2::client;

    namespace
    {
        namespace off = ::wxl::offsets;

        namespace stock
        {
            inline const auto SFile_OpenEx = reinterpret_cast<int32_t(__stdcall*)(SArchive*, const char*, uint32_t, SFileImpl**)>(off::SFile::OpenEx);
            inline const auto SFileReadFile = reinterpret_cast<int32_t(__stdcall*)(SFileImpl*, void*, uint32_t, uint32_t*, void*, uint32_t)>(off::SFileReadFile);
            inline const auto SFileGetFileSize = reinterpret_cast<uint32_t(__stdcall*)(SFileImpl*, uint32_t*)>(off::SFileGetFileSize);
            inline const auto SFileCloseFile = reinterpret_cast<int32_t(__stdcall*)(SFileImpl*)>(off::SFileCloseFile);
            inline const auto CGxTexFlags_ctor = reinterpret_cast<void(__fastcall*)(CGxTexFlags*, void*, EGxTexFilter, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t)>(off::CGxTexFlags::ctor);
            using TexFunc = void(__cdecl*)(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, void*, uint32_t&, const void*&);
            /// TextureCreate(width, height, format, dataFormat, flags, userArg, userFunc, name, defaultFilter), Wow.exe
            /// 0x004B9200 (cdecl): the overload CCharacterComponent::CreateBaseTexture calls, as the skin sheet's.
            inline const auto TextureCreate = reinterpret_cast<void*(__cdecl*)(uint32_t, uint32_t, EGxTexFormat, EGxTexFormat, CGxTexFlags, void*, TexFunc, const char*, int32_t)>(off::TextureCreate_4B9200);
            inline const auto TextureGetGxTex = reinterpret_cast<void*(__cdecl*)(void*, int32_t, void*)>(off::TextureGetGxTex);
            /// GxTexUpdate(tex, minX, minY, maxX, maxY, immediate), 0x00681F20.
            inline const auto GxTexUpdate = reinterpret_cast<void(__cdecl*)(void*, int32_t, int32_t, int32_t, int32_t, int32_t)>(off::GxTexUpdate_681F20);
        }

        /// Largest layer file read (the eyes' are 23 to 45 KiB).
        constexpr uint32_t kMaxFileBytes = 4u << 20;

        bool g_on = true;
        uint32_t g_max = 64;
        Counters g_seen;

        /// One list of layers: its texture and the CPU copy the device's callback hands out; or why none.
        struct Entry
        {
            std::shared_ptr<const sheet::Mips> mips;
            void* texture = nullptr;
            bool refused = false;
        };
        /// By the slot and its layers (material, blend mode each): never erased, so an entry's address is the
        /// texture's userArg for the process. The main thread's (the look's textures are bound there).
        std::map<std::vector<uint32_t>, Entry> g_entries;
        uint32_t g_made = 0;

        double Milliseconds(const LARGE_INTEGER& from, const LARGE_INTEGER& to)
        {
            LARGE_INTEGER rate;
            QueryPerformanceFrequency(&rate);
            return double(to.QuadPart - from.QuadPart) * 1000.0 / double(rate.QuadPart);
        }

        /// A file read whole (SFile, synchronous); null when absent or too large.
        std::shared_ptr<const std::vector<uint8_t>> ReadWhole(const char* name)
        {
            SFileImpl* file = nullptr;
            if (!name || !*name || !stock::SFile_OpenEx(nullptr, name, 0, &file) || !file)
                return nullptr;
            const uint32_t size = stock::SFileGetFileSize(file, nullptr);
            auto bytes = std::make_shared<std::vector<uint8_t>>(size && size <= kMaxFileBytes ? size : 0);
            uint32_t got = 0;
            const bool read = !bytes->empty() && stock::SFileReadFile(file, bytes->data(), size, &got, nullptr, 0) && got == size;
            stock::SFileCloseFile(file);
            return read ? bytes : nullptr;
        }

        /// Reads only the 20-byte BLP2 header prefix to verify existence and extract base dimensions without buffering pixels.
        bool ReadBlpHeaderSize(const char* name, uint32_t& w, uint32_t& h)
        {
            SFileImpl* file = nullptr;
            if (!name || !*name || !stock::SFile_OpenEx(nullptr, name, 0, &file) || !file)
                return false;
            const uint32_t size = stock::SFileGetFileSize(file, nullptr);
            uint8_t header[0x14] = {};
            uint32_t got = 0;
            const bool ok = size >= 0x94 && size <= kMaxFileBytes && stock::SFileReadFile(file, header, sizeof(header), &got, nullptr, 0) &&
                            got == sizeof(header);
            stock::SFileCloseFile(file);
            if (!ok)
                return false;
            uint32_t magic = 0;
            std::memcpy(&magic, header, 4);
            std::memcpy(&w, header + 0x0C, 4);
            std::memcpy(&h, header + 0x10, 4);
            return magic == 0x32504C42u && w && h && w <= 8192 && h <= 8192;
        }

        // The texture's callback (GxTexUserFunc, cdecl: CGxDeviceD3d::ITexUpload 0x006A2D80 calls Lock, a Latch per
        // level, Unlock; ITexForceRecreation 0x006A2AA0 a Recreate after a Reset): hands the compact SKN1 recipe on
        // Lock when the native renderer host composes, or the CPU copy's levels on Latch otherwise.
        void __cdecl UpdateSlotTexture(uint32_t command, uint32_t width, uint32_t height, uint32_t face, uint32_t level, void* userArg,
                                       uint32_t& texelStrideInBytes, const void*& texels)
        {
            (void)width, (void)height, (void)face;
            if (command == 0)
            {
                const auto* entry = static_cast<const Entry*>(userArg);
                const sheet::Mips* m = entry ? entry->mips.get() : nullptr;
                if (m && !m->hostRecipe.empty())
                {
                    texels = m->hostRecipe.data();
                    texelStrideInBytes = ::wxl::m2::skinsheet::kRecipePitchMask | static_cast<uint32_t>(m->hostRecipe.size() & 0x00FFFFFFu);
                }
                return;
            }
            if (command != 1)
                return;
            ++g_seen.latches;
            const auto* entry = static_cast<const Entry*>(userArg);
            const sheet::Mips* m = entry ? entry->mips.get() : nullptr;
            texels = m ? m->Level(level) : nullptr;
            if (texels)
                texelStrideInBytes = m->Stride(level);
        }

        void Refuse(Entry& entry, uint32_t chrModel, uint32_t slot, const std::string& why)
        {
            entry.refused = true;
            ++g_seen.refused;
            wxl::Log::Warn("characters: ChrModel {} texture slot {}: its layers not composed ({}): the first bound alone (RetailSlotLayers)",
                           chrModel, slot, why.c_str());
        }
    }

    void Configure(bool on, uint32_t maxTextures)
    {
        g_on = on;
        g_max = maxTextures;
    }

    bool On() { return g_on; }
    Counters Seen() { return g_seen; }

    void* Composed(uint32_t chrModel, uint32_t slot, const std::vector<const WXL_TextureLayer*>& layers)
    {
        if (!g_on || layers.size() < 2)
            return nullptr;
        std::vector<uint32_t> key{slot};
        for (const WXL_TextureLayer* layer : layers)
            key.push_back(layer->materialResourceId), key.push_back(layer->blendMode);
        const auto found = g_entries.find(key);
        if (found != g_entries.end())
        {
            if (found->second.texture)
                ++g_seen.bound;
            return found->second.texture;
        }
        if (g_made >= g_max)
        {
            static bool told = false;
            if (!told)
                wxl::Log::Warn("characters: {} slot textures composed, the most RetailSlotLayersMax allows: a new list of layers binds "
                               "its first layer alone", g_made);
            told = true;
            return nullptr;
        }
        Entry& entry = g_entries[key];

        LARGE_INTEGER start, read, end;
        QueryPerformanceCounter(&start);
        const bool hostCompose = render::configuration::NativeRenderer();
        std::string names;
        size_t bytes = 0;

        if (hostCompose)
        {
            uint32_t w = 0, h = 0;
            std::vector<std::pair<std::string, uint32_t>> recipeLayers;
            recipeLayers.reserve(layers.size());
            for (const WXL_TextureLayer* layer : layers)
            {
                if (layer->sectionMask != 0xFFFFFFFFu)
                {
                    Refuse(entry, chrModel, slot, "material " + std::to_string(layer->materialResourceId) + " covers a section mask " +
                                                      std::to_string(layer->sectionMask) + ", not the whole texture");
                    return nullptr;
                }
                const char* name = bind::MaterialTexture(layer->materialResourceId);
                const std::string file = name ? name : "";
                uint32_t lw = 0, lh = 0;
                if (file.empty() || !ReadBlpHeaderSize(file.c_str(), lw, lh))
                {
                    Refuse(entry, chrModel, slot, "material " + std::to_string(layer->materialResourceId) +
                                                      (file.empty() ? " names no file (wxl.fdid)" : ": " + file + " not read"));
                    return nullptr;
                }
                if (lw > w) w = lw;
                if (lh > h) h = lh;
                names += (names.empty() ? "" : " + ") + file + " (blend " + std::to_string(layer->blendMode) + ")";
                recipeLayers.emplace_back(file, layer->blendMode);
            }
            QueryPerformanceCounter(&read);

            const auto pow2 = [](uint32_t v) { return v && !(v & (v - 1)); };
            if (!pow2(w) || !pow2(h))
            {
                Refuse(entry, chrModel, slot, "no file of a power-of-two size: " + names);
                return nullptr;
            }
            sheet::RecipeBuilder rb(w, h, sheet::RetailOverlay());
            const sheet::Rect full{0, 0, w, h};
            for (const auto& [path, blendMode] : recipeLayers)
                rb.AddLayer(0, static_cast<uint8_t>(sheet::BlendOf(blendMode)), full, path);

            auto mips = std::make_shared<sheet::Mips>();
            mips->format = sheet::Mips::Argb;
            mips->w = w;
            mips->h = h;
            mips->hostRecipe = rb.Finish();
            entry.mips = std::move(mips);
        }
        else
        {
            std::vector<sheet::SlotLayer> files;
            for (const WXL_TextureLayer* layer : layers)
            {
                // Every layer of a slot in the deployed tables covers the whole texture (mask -1).
                if (layer->sectionMask != 0xFFFFFFFFu)
                {
                    Refuse(entry, chrModel, slot, "material " + std::to_string(layer->materialResourceId) + " covers a section mask " +
                                                      std::to_string(layer->sectionMask) + ", not the whole texture");
                    return nullptr;
                }
                const char* name = bind::MaterialTexture(layer->materialResourceId);
                const std::string file = name ? name : "";
                auto data = ReadWhole(file.c_str());
                if (!data)
                {
                    Refuse(entry, chrModel, slot, "material " + std::to_string(layer->materialResourceId) +
                                                      (file.empty() ? " names no file (wxl.fdid)" : ": " + file + " not read"));
                    return nullptr;
                }
                bytes += data->size();
                names += (names.empty() ? "" : " + ") + file + " (blend " + std::to_string(layer->blendMode) + ")";
                files.push_back({std::move(data), layer->blendMode});
            }
            QueryPerformanceCounter(&read);

            sheet::Request rq;
            if (!sheet::SlotRequest(files, sheet::Mips::Argb, rq))
            {
                Refuse(entry, chrModel, slot, "no file of a power-of-two size: " + names);
                return nullptr;
            }
            sheet::Stats stats;
            std::shared_ptr<const sheet::Mips> mips = sheet::Compose(rq, &stats);
            if (!mips || stats.failed)
            {
                Refuse(entry, chrModel, slot, std::to_string(stats.failed) + " file(s) not decoded: " + names);
                return nullptr;
            }
            entry.mips = std::move(mips);
        }

        // As the client makes a model's texture (CM2Shared::Initialize): linear, mipmapped, wrapped.
        CGxTexFlags flags;
        stock::CGxTexFlags_ctor(&flags, nullptr, GxTex_LinearMipLinear, 0, 0, 0, 0, 0, 1, 0, 0, 0);
        flags.m_wrapU = 1;
        flags.m_wrapV = 1;
        const sheet::Mips& m = *entry.mips;
        entry.texture = stock::TextureCreate(m.w, m.h, GxTex_Argb8888, GxTex_Argb8888, flags, &entry, &UpdateSlotTexture,
                                             "CharacterSlotRetail", 1);
        if (!entry.texture)
        {
            Refuse(entry, chrModel, slot, "TextureCreate gave none");
            entry.mips.reset();
            return nullptr;
        }
        if (void* gx = stock::TextureGetGxTex(entry.texture, 1, nullptr))
            stock::GxTexUpdate(gx, 0, 0, static_cast<int32_t>(m.w), static_cast<int32_t>(m.h), 1);
        QueryPerformanceCounter(&end);
        ++g_made;
        ++g_seen.composed;
        ++g_seen.bound;
        wxl::Log::Info("characters: ChrModel {} texture slot {}: {} layers composed, {}x{} A8R8G8B8 {:.0f} KiB with its levels "
                       "(files {} KiB read in {:.2f} ms, {} in {:.2f} ms; {} slot textures in all): {} "
                       "(RetailSlotLayers)",
                       chrModel, slot, layers.size(), m.w, m.h, m.bytes.size() / 1024.0, bytes / 1024, Milliseconds(start, read),
                       hostCompose ? "offloaded to native GPU host" : "composed on the main thread",
                       Milliseconds(read, end), g_made, names.c_str());
        return entry.texture;
    }
}
