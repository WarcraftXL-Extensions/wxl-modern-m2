// SPDX-License-Identifier: GPL-3.0-or-later
// The retail skin sheet compositor's textures (character/sheet/SkinSheet.hpp): the composed sheet put on the component's own
// texture or on a shared one, and the textures' callbacks (Lock handing the host's compact recipe, Latch, Recreate).

#include "character/sheet/SkinSheet.hpp"

#include "character/sheet/SheetCompose.hpp"
#include "character/sheet/SheetRecipe.hpp"
#include "character/sheet/SkinSheetInternal.hpp"
#include "client/Types.hpp"

#include "wxl/Log.hpp"

#include <memory>
#include <utility>
#include <vector>

namespace wxl_modern_m2::character::skin
{
    using namespace detail;
    using namespace wxl_modern_m2::client;

    namespace
    {
        EGxTexFormat GxFormat(sheet::Mips::Format f) { return f == sheet::Mips::Dxt1 ? GxTex_Dxt1 : f == sheet::Mips::Dxt5 ? GxTex_Dxt5 : GxTex_Argb8888; }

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
    }

    namespace detail
    {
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
                texelStrideInBytes = ::wxl::m2::skinsheet::kRecipePitchMask | static_cast<uint32_t>(m->hostRecipe.size() & 0x00FFFFFFu);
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
                texelStrideInBytes = ::wxl::m2::skinsheet::kRecipePitchMask | static_cast<uint32_t>(m->hostRecipe.size() & 0x00FFFFFFu);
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
}
