// SPDX-License-Identifier: GPL-3.0-or-later
// The native compositor of a retail character's skin sheet (character/sheet/SkinSheet.hpp).

#include "character/sheet/SkinSheet.hpp"

#include "character/looks/CharacterGeosets.hpp"
#include "character/sheet/SheetCache.hpp"
#include "character/sheet/SheetCompose.hpp"
#include "character/sheet/SkinSheetInternal.hpp"

#include "wxl/Hook.hpp"
#include "wxl/Log.hpp"
#include "wxl/offsets/CCharacterComponent.hpp"
#include "wxl/offsets/CM2Model.hpp"

#include <memory>
#include <string>
#include <unordered_map>
#include <utility>

namespace wxl_modern_m2::character::skin
{
    using namespace detail;

    namespace detail
    {
        Config g_config;
        ArmourSource g_armour = nullptr;
        Counters g_seen;

        wxl::Hook<decltype(&CCharacterComponent_CreateComponentRequest)> g_create;
        wxl::Hook<decltype(&CCharacterComponent_ProcessFinishedRequest)> g_finished;
        wxl::Hook<decltype(&CCharacterComponent_RenderPrepSections)> g_sections;
        wxl::Hook<decltype(&CCharacterComponent_RenderPrepAll)> g_all;
        wxl::Hook<decltype(&CCharacterComponent_RenderPrep)> g_prep;
        wxl::Hook<decltype(&CCharacterComponent_Update)> g_update;

        sheet::SharedSheets g_shared;
        std::unordered_map<const void*, std::unique_ptr<Sheet>> g_sheets;
    }

    namespace
    {
        bool g_installed = false;

        /// CM2Model::AttachToParent (Wow.exe 0x00831630, thiscall, four stack arguments): it sets the model's
        /// visibility bits of an attached model (m_fFlags |= 0x20080).
        void __fastcall CM2Model_AttachToParent(void* self, void* edx, void* parent, uint32_t id, const void* position, int32_t attachToRoot);
        wxl::Hook<decltype(&CM2Model_AttachToParent)> g_attach;
        bool g_keepHidden = true;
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
        // Sharing needs FreeComponent's before and after (character/looks/CharacterGeosets.cpp): without them the
        // destructor would mark a shared texture as one that may no longer update.
        if (g_installed && g_config.share && !FreeSeen())
        {
            g_config.share = false;
            wxl::Log::Warn("characters: CCharacterComponent::FreeComponent not hooked: skin sheets are not shared (PlayerHdSheetShare)");
        }
        return g_installed;
    }
}
