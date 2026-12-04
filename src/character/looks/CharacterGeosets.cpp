// SPDX-License-Identifier: GPL-3.0-or-later
// Retail character models' geosets (character/looks/CharacterGeosets.hpp).

// baseline: CCharacterComponent::GeosRenderPrep (Wow.exe 0x004ED900) and CCharacterComponent::ApplyMonsterGeosets
// (0x004E7790), copied whole; the retail branch added.

#include "character/looks/CharacterGeosets.hpp"

#include "character/items/RetailItems.hpp"
#include "character/looks/CharacterGeosetsInternal.hpp"
#include "character/looks/FaceBones.hpp"
#include "character/looks/Looks.hpp"
#include "character/looks/SkinnedModels.hpp"
#include "character/sheet/SkinSheet.hpp"

#include "bind/Newer.hpp"
#include "format/Newer.hpp"

#include "wxl/Hook.hpp"
#include "wxl/Log.hpp"
#include "wxl/offsets/CCharacterComponent.hpp"
#include "wxl/offsets/CharSectionsRec.hpp"

#include <mutex>
#include <set>
#include <utility>

namespace wxl_modern_m2::character
{
    using namespace wxl_modern_m2::client;
    using namespace detail;

    namespace detail
    {
        bool g_on = true;
        bool g_textures = true;
        bool g_hdFallback = true;
        bool g_hideCustom = true;
        bool g_itemGeosets = true;
        bool g_geosetGroups = true;
        bool g_condModels = true;
    }

    namespace
    {
        bool g_creatures = true;
        bool g_npcLooks = true;
        bool g_hairColorTextures = true;
        wxl::Hook<decltype(&CCharacterComponent_GeosRenderPrep)> g_prep;
        wxl::Hook<decltype(&CCharacterComponent_ApplyMonsterGeosets)> g_monster;

        /// CCharacterComponent::ReplaceHairTexture (Wow.exe 0x004EA150, thiscall, two stack arguments: a hair style,
        /// the priority): the model's hair slot (M2TEX_HAIR, 6) bound to the CharSections texture of that style and
        /// the component's hair colour. Its callers: SetHairColor (0x004EA2F0: the colour's preference set first; it
        /// does not set the component's flag 0x4, so no GeosRenderPrep follows a colour set alone) and SetBeardStyle
        /// (0x004EA590: style 1's texture when the beard has geosets and the hair's sections are not loaded; it sets
        /// 0x4, the geosets coming with the next sheet).
        void __fastcall CCharacterComponent_ReplaceHairTexture(uint8_t* self, void* edx, int32_t hairStyleId, uint32_t priority);
        wxl::Hook<decltype(&CCharacterComponent_ReplaceHairTexture)> g_replaceHairTexture;

        bool g_freeSeen = false;

        /// Whether a component draws a retail ChrModel, its look built when it does (logged once a kind when `tell`).
        bool RetailLookOf(const Component& c, bool eyeGlow, Look& look, bool tell = true)
        {
            CM2Model* model = c.Model();
            if (!g_on || !model || !bind::Newer(model->m_shared))
                return false;
            const LegacyBytes bytes{static_cast<uint8_t>(c.Skin()), static_cast<uint8_t>(c.Face()), static_cast<uint8_t>(c.HairStyle()),
                                    static_cast<uint8_t>(c.HairColor()), static_cast<uint8_t>(c.FacialHair())};
            // The client's glow (a death knight, or a face of CharSections flag 4) is the death knight's eyes.
            const uint32_t cls = eyeGlow ? 6 : c.Class();
            // The list set for the character this component is (wxl.character-look); an NPC's row names its own.
            const uint32_t extra = g_npcLooks ? ExtraOf(c.p) : 0;
            looks::Given given;
            const bool listed = !extra && looks::For(c.p, given);
            if (!BuildLook(c.Race(), c.Sex(), cls, &bytes, look, extra, MayForce(c.p), listed ? &given : nullptr))
                return false;
            if (tell)
                Tell("character", c.Race(), c.Sex(), cls, &bytes, look);
            return true;
        }

        /// The client's eye glow of a component (GeosRenderPrep 0x004ED900): a death knight, or a face of CharSections
        /// flag 4 (CHARTEXTUREVAR_FACE of the face and skin, CharSectionsRec m_flags +0x1C).
        bool EyeGlowOf(const Component& c)
        {
            if (c.Class() == 6)
                return true;
            const uint8_t* faceRec = stock::ComponentGetSectionsRecord(*reinterpret_cast<void**>(off::CCharacterComponent::s_chrVarArray),
                                                                     static_cast<int32_t>(c.Race()), static_cast<int32_t>(c.Sex()), 1,
                                                                     static_cast<int32_t>(c.Face()), static_cast<int32_t>(c.Skin()), nullptr);
            return faceRec && (*reinterpret_cast<const uint32_t*>(faceRec + off::CharSectionsRec::fields::m_flags) & 0x4);
        }

        // CCharacterComponent::ReplaceHairTexture, Wow.exe 0x004EA150 (thiscall). For a retail character the client's
        // CharSections hair texture is never bound: the look's texture slots are bound instead (BindLookTextures: the
        // retail hair texture of the component's colour, and the slots the same byte decides), in the same call.
        // Before, the client's 3.3.5 texture stayed on the retail hair until the next GeosRenderPrep: after a colour
        // set alone until another button was pressed, after a beard set until the next sheet was composed (the hair
        // drawn with a texture laid out for another model meanwhile).
        void __fastcall CCharacterComponent_ReplaceHairTexture(uint8_t* self, void* edx, int32_t hairStyleId, uint32_t priority)
        {
            const Component c{self};
            CM2Model* model = self ? c.Model() : nullptr;
            Look look;
            if (!g_on || !g_textures || !g_hairColorTextures || !model || !RetailLookOf(c, EyeGlowOf(c), look, false))
                return g_replaceHairTexture(self, edx, hairStyleId, priority);
            BindLookTextures(model, look);

            static std::mutex lock;
            static std::set<std::pair<uint32_t, uint32_t>> told;
            std::lock_guard<std::mutex> guard(lock);
            if (told.size() < 64 && told.insert({c.Race(), c.Sex()}).second)
                wxl::Log::Info("characters: race {} sex {}, ChrModel {}: the client's CharSections hair texture (CCharacterComponent::"
                               "ReplaceHairTexture, from a hair colour or a beard set) is not bound: the look's texture slots bound "
                               "instead, at once (RetailHairColorTextures)", c.Race(), c.Sex(), look.chrModel);
        }
    }

    bool ComponentLook(const void* component, Look& look)
    {
        const Component c{static_cast<uint8_t*>(const_cast<void*>(component))};
        return component && RetailLookOf(c, EyeGlowOf(c), look, false);
    }

    void Configure(bool on, bool textures, bool creatures)
    {
        g_on = on;
        g_textures = textures;
        g_creatures = creatures;
    }
    bool On() { return g_on; }

    bool FreeSeen() { return g_freeSeen; }
    void ConfigureItemGeosets(bool on) { g_itemGeosets = on; }
    void ConfigureConditionalModels(bool on) { g_condModels = on; }
    void ConfigureFixes(bool geosetGroups, bool hairColorTextures)
    {
        g_geosetGroups = geosetGroups;
        g_hairColorTextures = hairColorTextures;
    }

    void ConfigureLooks(bool npcLooks, bool hdFallback, bool hideCustom)
    {
        g_npcLooks = npcLooks;
        g_hdFallback = hdFallback;
        g_hideCustom = hideCustom;
    }

    // CCharacterComponent::GeosRenderPrep, Wow.exe 0x004ED900 (thiscall).
    void __fastcall CCharacterComponent_GeosRenderPrep(void* self, void* /* edx */)
    {
        const Component c{static_cast<uint8_t*>(self)};
        // CHARTEXTUREVAR_FACE (1) of the face and skin: flag 0x4 glows (CharSectionsRec m_flags +0x1C), a death knight's.
        const bool eyeGlow = EyeGlowOf(c);

        CM2Model* model = c.Model();
        Look look;
        const bool retail = RetailLookOf(c, eyeGlow, look);
        bool fallback = false;

        if (retail) {
            // A retail ChrModel: every geoset hidden, its look shown (no group stands for itself past 2000 any more).
            Show(model, 0, 0xFFFF, 0);
            ShowLook(model, look);
            // A retail helmet hides the groups HelmetGeosetData names for the race (RetailItems); any other, the
            // client's HelmetGeosetVisData.
            if (!items::HideUnderRetailHelm(model, c.Item(kHead), c.Race(), c.Sex()))
                HideUnderHelm(model, c);
            BindLookTextures(model, look);
            face::Apply(model, look);
            skinned::Apply(model, look);
            looks::GeosetsDecided(c.p, look, skin::Composes(c.p));
        } else {
            Show(model, 0, 2000, 0);
            Show(model, 0, 0, 1);

            for (uint32_t i = 0; i < 19; i++) {
                if (i == 17 && eyeGlow) {
                    Show(model, 1703, 1703, 1);
                } else {
                    Show(model, c.Geoset(i), c.Geoset(i), 1);
                }
            }

            fallback = FallbackPastStock(model, c);
        }

        // The equipment, as the client sets it (its geoset groups below 2000 are the retail ones too).
        ItemDisplay rec;

        if (ItemRecord(c.Item(kGloves), rec) && rec.Group(0)) {
            ShowItemGeoset(model, 401, 499, rec.Group(0) + 401);
        } else if (ItemRecord(c.Item(kChest), rec) && rec.Group(0)) {
            Show(model, rec.Group(0) + 801, rec.Group(0) + 801, 1);
        }

        int32_t layer;

        for (layer = 1; layer < 7; layer++) {
            if ((1u << layer) & c.ArmLowerLayers()) {
                break;
            }
        }

        if (layer >= 7 && ItemRecord(c.Item(kShirt), rec) && rec.Group(0)) {
            Show(model, rec.Group(0) + 801, rec.Group(0) + 801, 1);
        }

        bool robe = false;
        bool dress = false;
        bool tabard = false;

        if (ItemRecord(c.Item(kChest), rec) && rec.Group(2)) {
            Show(model, 501, 599, 0);
            Show(model, 902, 999, 0);
            Show(model, 1100, 1199, 0);
            Show(model, 1300, 1399, 0);
            Show(model, rec.Group(2) + 1301, rec.Group(2) + 1301, 1);
            robe = true;
        } else if (ItemRecord(c.Item(kPants), rec) && rec.Group(2) && !(c.Flags() & 0x20)) {
            Show(model, 501, 599, 0);
            Show(model, 902, 999, 0);
            Show(model, 1100, 1199, 0);
            Show(model, 1300, 1399, 0);
            Show(model, rec.Group(2) + 1301, rec.Group(2) + 1301, 1);
            dress = true;
        } else {
            if (ItemRecord(c.Item(kBoots), rec) && rec.Group(0)) {
                Show(model, 901, 901, 1);
                ShowItemGeoset(model, 501, 599, rec.Group(0) + 501);
            } else if (ItemRecord(c.Item(kPants), rec) && rec.Group(1) && !(c.Flags() & 0x20)) {
                Show(model, rec.Group(1) + 901, rec.Group(1) + 901, 1);
            } else {
                Show(model, 901, 901, 1);
            }

            if (ItemRecord(c.Item(kTabard), rec) && rec.Group(0)) {
                Show(model, rec.Group(0) + 1201, rec.Group(0) + 1201, 1);
                tabard = true;
            }
        }

        if (c.Flags() & 0x40) {
            Show(model, 1201, 1201, 1);

            if (!robe && !dress) {
                Show(model, 1202, 1202, 1);
            }
        }

        if (!robe) {
            if (!tabard && ItemRecord(c.Item(kShirt), rec) && rec.Group(1)) {
                Show(model, rec.Group(1) + 1001, rec.Group(1) + 1001, 1);
            }

            if (!(c.Flags() & 0x20) && ItemRecord(c.Item(kPants), rec) && rec.Group(0)) {
                if (rec.Group(0) > 2) {
                    Show(model, 1300, 1399, 0);
                    Show(model, rec.Group(0) + 1101, rec.Group(0) + 1101, 1);
                } else if (!tabard) {
                    Show(model, rec.Group(0) + 1101, rec.Group(0) + 1101, 1);
                }
            }
        }

        if (ItemRecord(c.Item(kCape), rec) && rec.Group(0)) {
            // The cloak's geoset, as the look's choices change it (a retail undead's skin type).
            const uint32_t cloak = 1500 + ItemGeosetValue(retail ? &look : nullptr, kCloakGroup, rec.Group(0) + 1);
            ShowItemGeoset(model, 1500, 1599, cloak);
        }

        // A belt's geoset a model lacks (a retail mechagnome's 1802) leaves the look's (1801): else a gap at the waist.
        if (ItemRecord(c.Item(kBelt), rec) && rec.Group(0)) {
            ShowItemGeoset(model, 1800, 1899, rec.Group(0) + 1801);
        }

        // The retail feet (group 20, ItemDisplayInfo 8.3: 2001 bare, 2002 in boots of no second group;
        // the client's boots have none): boots of a geoset group cover the toes.
        if ((retail || fallback) && ItemRecord(c.Item(kBoots), rec) && rec.Group(0)) {
            ShowItemGeoset(model, 2001, 2099, 2002);
        }

        // The retail items' geosets of the groups past 20 (the helm, the skull, the shoulders, the torso, the upper
        // arms, the hand attachments, the feet), on a retail body (RetailItems).
        if (retail)
        {
            uint32_t worn[12];
            for (uint32_t slot = 0; slot < 12; ++slot)
                worn[slot] = c.Item(slot);
            items::ShowRetailGeosets(model, worn, c.Race(), c.Sex());
        }

        stock::OptimizeVisibleGeometry(model, nullptr);
        c.Flags() &= ~0x4u;
    }

    // CCharacterComponent::ApplyMonsterGeosets, Wow.exe 0x004E7790 (cdecl).
    void __cdecl CCharacterComponent_ApplyMonsterGeosets(CM2Model* model, const void* displayRec)
    {
        const auto* display = static_cast<const uint32_t*>(displayRec);

        // A display of no extra row (CreatureDisplayInfoRec: model +0x04, extra +0x0C) drawing a retail ChrModel: the
        // look of each option's first choice. A display of an extra row is its character component's to decide.
        // A model a character component draws (a player's: CGUnit_C::PostInit 0x0073FD9B and UpdateDisplayInfo
        // 0x0073E5A1 ask for every unit, the player's retail display of no extra row included): left to its component,
        // as the client leaves a player's stock display (no geoset data). Else the defaults would overwrite the look
        // its component set (the active player's model and component handed on from the selection screen by
        // InitializeActivePlayerComponent: never prepped again).
        if (g_on && model && display && !display[3] && g_componentOf.count(model)) {
            static std::set<uint32_t> told;
            if (told.size() < 64 && told.insert(display[0]).second)
                wxl::Log::Info("characters: display {} on a model its character component draws: its look left to the component "
                               "(the player's appearance bytes)", display[0]);
            return;
        }

        if (g_on && model && display && !display[3] && bind::Newer(model->m_shared)) {
            if (const WXL_AppearanceApi* api = Api()) {
                uint32_t race = 0, sex = 0;
                Look look;
                if (api->ChrModelForCreatureModel(display[1], &race, &sex) && BuildLook(race, sex, 0, nullptr, look)) {
                    Tell("display", race, sex, 0, nullptr, look);
                    Show(model, 0, 0xFFFF, 0);
                    ShowLook(model, look);
                    BindLookTextures(model, look);
                    face::Apply(model, look);
                    skinned::Apply(model, look);
                    stock::OptimizeVisibleGeometry(model, nullptr);
                    return;
                }
            }
        }

        // CreatureDisplayInfoRec m_creatureGeosetData (+0x38, Wow.exe 0x004E77A1): a nibble a group of 100 to 800.
        const uint32_t data = display ? display[14] : 0;

        // A retail display holds its geosets in CreatureDisplayInfoGeosetData, which the client's record has no field
        // for (wxl-db2 leaves +0x38 at 0): the retail ApplyMonsterGeosets hides 1 to 899,
        // then each row's group and shows its geoset, any group (gnoll2.m2: 13 groups).
        if (g_creatures && model && display && !data && bind::Newer(model->m_shared) && ShowCreatureGeosets(model, display[0])) {
            stock::OptimizeVisibleGeometry(model, nullptr);
            return;
        }

        if (!model || !display || !data) {
            return;
        }

        for (uint32_t group = 100, shift = 0; group < 900; group += 100, shift += 4) {
            const uint32_t geoset = (data >> shift) & 0xF;

            if (geoset) {
                Show(model, group, group + 99, 0);
                Show(model, group + geoset, group + geoset, 1);
            }
        }

        stock::OptimizeVisibleGeometry(model, nullptr);
    }

    bool Install()
    {
        namespace o = off::CCharacterComponent;
        if (!g_prep.Attach("CCharacterComponent::GeosRenderPrep", o::GeosRenderPrep, &CCharacterComponent_GeosRenderPrep) ||
            !g_monster.Attach("CCharacterComponent::ApplyMonsterGeosets", o::ApplyMonsterGeosets, &CCharacterComponent_ApplyMonsterGeosets))
            return false;
        // Every component's model known (Init, FreeComponent); an NPC of a race CharSections lacks (RetailRaceNpcs): its
        // component made from its baked skin.
        const bool init = g_init.Attach("CCharacterComponent::Init", o::Init, &CCharacterComponent_Init);
        g_freeSeen = init && g_freeComponent.Attach("CCharacterComponent::FreeComponent", o::FreeComponent, &CCharacterComponent_FreeComponent);
        if (!g_freeSeen)
        {
            g_raceNpcs = false;
            wxl::Log::Warn("characters: CCharacterComponent::Init or FreeComponent not hooked: an NPC of a race of no CharSections row is not "
                           "drawn as one, and a player's model may take its display's default look");
        }
        // The client's hair texture never left on a retail model (RetailHairColorTextures).
        if (g_textures && g_hairColorTextures &&
            !g_replaceHairTexture.Attach("CCharacterComponent::ReplaceHairTexture", o::ReplaceHairTexture,
                                         &CCharacterComponent_ReplaceHairTexture))
        {
            g_hairColorTextures = false;
            wxl::Log::Warn("characters: CCharacterComponent::ReplaceHairTexture not hooked: a hair colour or a beard set shows the "
                           "client's CharSections hair texture until the character's next geosets");
        }
        // An NPC's extra row, for its look (RetailNpcLooks); without these, NPCs take their bytes' look.
        // The same two tell which player a unit's component is the character of (wxl.character-look).
        if ((g_npcLooks || looks::On()) &&
            !(g_alloc.Attach("CCharacterComponent::AllocComponent", o::AllocComponent, &CCharacterComponent_AllocComponent) &&
              g_build.Attach("CGUnit_C::BuildComponentObject", kBuildComponentObject, &CGUnit_C_BuildComponentObject)))
        {
            g_npcLooks = false;
            wxl::Log::Warn("characters: CCharacterComponent::AllocComponent or CGUnit_C::BuildComponentObject not hooked: NPCs take their "
                           "appearance bytes' look, and a list set for a player in the world (wxl.character-look) is not drawn");
        }
        return true;
    }
}
