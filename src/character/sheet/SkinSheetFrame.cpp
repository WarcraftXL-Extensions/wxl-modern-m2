// SPDX-License-Identifier: GPL-3.0-or-later
// The frame of the retail skin sheet compositor (character/sheet/SkinSheet.hpp): the client's natives it takes over, the
// sheet each component has, the summary line.

#include "character/sheet/SkinSheet.hpp"

#include "character/looks/CharacterGeosets.hpp"
#include "character/looks/Looks.hpp"
#include "character/sheet/SheetCache.hpp"
#include "character/sheet/SheetCompose.hpp"
#include "character/sheet/SkinSheetInternal.hpp"
#include "character/sheet/SpawnFade.hpp"
#include "client/Types.hpp"
#include "bind/Newer.hpp"
#include "format/Newer.hpp"
#include "render/Configuration.hpp"

#include "wxl/Log.hpp"
#include "wxl/offsets/CCharacterComponent.hpp"

#include <chrono>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace wxl_modern_m2::character::skin
{
    using namespace detail;
    using namespace wxl_modern_m2::client;

    namespace
    {
        /// CCharacterComponent::s_bInRenderPrep (Wow.exe 0x00B6B884): a Lock while it is set does not compose.
        int32_t& InRenderPrep() { return *reinterpret_cast<int32_t*>(off::CCharacterComponent::s_bInRenderPrep); }

        /// What the sheets did since the last summary line (Summary, at most once a minute) and since start.
        struct Tally
        {
            uint64_t sharedComposed = 0, reused = 0, ownComposed = 0;
            double sharedMs = 0.0, ownMs = 0.0;
        };
        Tally g_window, g_total;
        std::chrono::steady_clock::time_point g_lastSummary{};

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
                s.retail = model && bind::Newer(model->m_shared) && !(c.DataFlags() & 1) && ComponentLook(self, look) &&
                           LayoutOf(look.chrModel, layout);
                s.chrModel = look.chrModel;
                s.extra = look.extra;
                s.decided = true;
            }
            return s.retail ? &s : nullptr;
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

    namespace detail
    {
        /// The model hidden before the first sheet shown again (the component's own model: alive while it is).
        void Unhide(const Component& c, Sheet& s)
        {
            if (s.hidden && s.hiddenModel && c.Model() == s.hiddenModel)
                ShowModel(s.hiddenModel, s.hidden);
            s.hidden = 0;
            s.hiddenModel = nullptr;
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
        if (s->composed == 1 && render::configuration::NativeRenderer() && stock::ActivePlayer() && !Active(c) && c.Model())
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
        // walk (character/looks/Looks.hpp).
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
        uint32_t& flags = *reinterpret_cast<uint32_t*>(p + off::CM2Model::fields::m_fFlags);
        const bool attached = *reinterpret_cast<void* const*>(p + off::CM2Model::fields::m_attachParent) != nullptr;
        const uint32_t bits = flags & (attached ? 0x80u | 0x20000u : 0x8u | 0x10000u);
        flags &= ~bits;
        return bits;
    }

    void ShowModel(void* model, uint32_t bits)
    {
        if (model)
            *reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(model) + off::CM2Model::fields::m_fFlags) |= bits;
    }
}
