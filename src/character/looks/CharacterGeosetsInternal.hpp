// SPDX-License-Identifier: GPL-3.0-or-later
// What the pieces of the retail character geosets (CharacterGeosets.cpp, CharacterGeosetsComponents.cpp,
// CharacterGeosetsCustomization.cpp, CharacterGeosetsItems.cpp, CharacterGeosetsTextures.cpp) share.

#pragma once

#include "character/looks/CharacterGeosets.hpp"

#include "bind/Newer.hpp"
#include "client/Types.hpp"

#include "wxl/Hook.hpp"
#include "wxl/offsets/CCharacterComponent.hpp"
#include "wxl/offsets/CGUnit_C.hpp"
#include "wxl/offsets/CGxTexFlags.hpp"
#include "wxl/offsets/CharSectionsRec.hpp"
#include "wxl/offsets/CM2Model.hpp"
#include "wxl/offsets/ItemDisplayInfoRec.hpp"
#include "wxl/offsets/WowClientDB_RLE.hpp"
#include "wxl/offsets/free/C.hpp"
#include "wxl/offsets/free/G.hpp"
#include "wxl/offsets/free/H.hpp"
#include "wxl/offsets/free/T.hpp"

#include <atomic>
#include <cstdint>
#include <unordered_map>

namespace wxl_modern_m2::character
{
    namespace detail
    {
        namespace off = ::wxl::offsets;

        namespace stock
        {
            inline const auto SetGeometryVisible = reinterpret_cast<void(__fastcall*)(client::CM2Model*, void*, uint32_t, uint32_t, int32_t)>(off::CM2Model::SetGeometryVisible);
            inline const auto OptimizeVisibleGeometry = reinterpret_cast<void(__fastcall*)(client::CM2Model*, void*)>(off::CM2Model::OptimizeVisibleGeometry);
            /// WowClientDB_RLE<ItemDisplayInfoRec>::GetRecord (Wow.exe 0x004CFD90, thiscall): the 100-byte record copied.
            inline const auto GetItemDisplay = reinterpret_cast<int32_t(__fastcall*)(void*, void*, int32_t, void*)>(off::WowClientDB_RLE_ItemDisplayInfoRec::GetRecord);
            inline const auto ReplaceTexture = reinterpret_cast<void(__fastcall*)(client::CM2Model*, void*, uint32_t, client::CTexture*)>(off::CM2Model::ReplaceTexture);
            inline const auto HandleClose = reinterpret_cast<void(__cdecl*)(client::HOBJECT__*)>(off::HandleClose);
            inline const auto CGxTexFlags_ctor = reinterpret_cast<void(__fastcall*)(client::CGxTexFlags*, void*, client::EGxTexFilter, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t)>(off::CGxTexFlags::ctor);
            inline const auto TextureCreate = reinterpret_cast<client::CTexture*(__cdecl*)(const char*, client::CGxTexFlags, client::CStatus*, uint32_t)>(off::TextureCreate_4B9760);
            inline const auto GetGlobalStatusObj = reinterpret_cast<client::CStatus&(__cdecl*)()>(off::GetGlobalStatusObj);
            inline const auto ComponentGetSectionsRecord = reinterpret_cast<const uint8_t*(__cdecl*)(void*, int32_t, int32_t, uint32_t, int32_t, int32_t, uint8_t*)>(off::ComponentGetSectionsRecord);
        }

        /// The client's item display table the prep reads (WowClientDB_RLE<ItemDisplayInfoRec>, read through GetRecord).
        inline void* const kItemDisplayInfoDb = reinterpret_cast<void*>(off::g_itemDisplayInfoDB);

        /// ItemDisplayInfoRec (3.3.5): its geoset groups (m_geosetGroup), its helmet geoset visibility per sex
        /// (m_helmetGeosetVisID).
        struct ItemDisplay
        {
            uint32_t raw[off::ItemDisplayInfoRec::fields::kSize / 4];
            uint32_t Group(uint32_t i) const { return raw[off::ItemDisplayInfoRec::fields::m_geosetGroup / 4 + i]; }
            uint32_t HelmVis(uint32_t sex) const { return raw[off::ItemDisplayInfoRec::fields::m_helmetGeosetVisID / 4 + (sex & 1)]; }
        };
        static_assert(sizeof(ItemDisplay) == off::ItemDisplayInfoRec::fields::kSize);

        enum ItemSlot : uint32_t
        {
            kHead = 0, kShirt = 2, kChest = 3, kBelt = 4, kPants = 5, kBoots = 6, kGloves = 8, kTabard = 9, kCape = 10,
        };

        /// The component's fields (CCharacterComponent, Wow.exe 3.3.5: atlas fields and GeosRenderPrep's reads).
        struct Component
        {
            uint8_t* p;
            uint32_t& Flags() const { return *reinterpret_cast<uint32_t*>(p + off::CCharacterComponent::fields::m_flags); }
            uint32_t Pref(uint32_t at) const { return *reinterpret_cast<uint32_t*>(p + off::CCharacterComponent::fields::m_data_m_preferences_m_raceID + at); }
            uint32_t Race() const { return Pref(0x00); }
            uint32_t Sex() const { return Pref(0x04); }
            uint32_t Class() const { return Pref(0x08); }
            uint32_t HairColor() const { return Pref(0x0C); }
            uint32_t Skin() const { return Pref(0x10); }
            uint32_t Face() const { return Pref(0x14); }
            uint32_t FacialHair() const { return Pref(0x18); }
            uint32_t HairStyle() const { return Pref(0x1C); }
            client::CM2Model* Model() const { return *reinterpret_cast<client::CM2Model**>(p + off::CCharacterComponent::fields::m_data_m_model); }
            uint32_t Geoset(uint32_t i) const { return reinterpret_cast<const uint32_t*>(p + off::CCharacterComponent::fields::m_data_m_geosets)[i]; }
            uint32_t ArmLowerLayers() const { return *reinterpret_cast<const uint32_t*>(p + 0x244); } // m_section[SECTION_ARM_LOWER].m_layerMask
            uint32_t Item(uint32_t slot) const { return reinterpret_cast<const uint32_t*>(p + off::CCharacterComponent::fields::m_itemDisplayID)[slot]; }
        };

        /// The geoset group of an item the prep asks a look's changes for (the cloak, CHARGEOSET_CLOAK).
        constexpr uint32_t kCloakGroup = 15;

        inline bool ItemRecord(uint32_t id, ItemDisplay& rec) { return id && stock::GetItemDisplay(kItemDisplayInfoDb, nullptr, static_cast<int32_t>(id), &rec); }

        inline void Show(client::CM2Model* model, uint32_t first, uint32_t last, int32_t visible) { stock::SetGeometryVisible(model, nullptr, first, last, visible); }

        // The switches the Configure functions set, and what the pieces read.
        extern bool g_on;
        extern bool g_textures;
        extern bool g_hdFallback;
        extern bool g_hideCustom;
        extern bool g_raceNpcs;
        extern bool g_itemGeosets;
        extern bool g_geosetGroups;
        extern bool g_condModels;
        /// RetailNpcLooks (ConfigureLooks): an NPC's look from its extra row.
        inline bool g_npcLooks = true;
        /// Whether ForcedChoices holds any choice.
        extern std::atomic<bool> g_anyForced;
        /// The component each live model is drawn by (see ComponentOfModel).
        extern std::unordered_map<const void*, const void*> g_componentOf;

        /// CCharacterComponent::AllocComponent (Wow.exe 0x004F0980, cdecl, no argument): every component the client
        /// makes, a unit's, the creation screen's, a dress-up frame's, a corpse's, a mirror image's.
        using AllocComponentFn = uint8_t*(__cdecl*)();
        uint8_t* __cdecl CCharacterComponent_AllocComponent();
        extern wxl::Hook<AllocComponentFn> g_alloc;

        /// CGUnit_C::BuildComponentObject (Wow.exe 0x0071D010, thiscall, ret 8): a unit's component, made with
        /// AllocComponent and stored at CGUnit_C +0xB4C, from the player's appearance (`player` non-null) or else from
        /// the unit's CreatureDisplayInfoExtra row (CGUnit_C +0x96C, its id at +0x00). Its only caller is
        /// CGUnit_C::InitializeComponent (0x00730100).
        constexpr uintptr_t kBuildComponentObject = off::CGUnit_C::InitializeExtendedDisplay; // the SDK's name of BuildComponentObject
        int32_t __fastcall CGUnit_C_BuildComponentObject(uint8_t* unit, void* edx, void* player, int32_t fromExtra);
        using BuildComponentObjectFn = decltype(&CGUnit_C_BuildComponentObject);
        extern wxl::Hook<BuildComponentObjectFn> g_build;

        /// CCharacterComponent::Init (Wow.exe 0x004F24D0, thiscall, ret 8; its result in al alone: `mov al, 1` at
        /// 0x004F2625, `xor al, al` at 0x004F262E): the component from its ComponentData, ready only when CharSections
        /// holds the race's base skin (ComponentValidateBase(s_chrVarArray, race, sex, 0, 0, skin)).
        bool __fastcall CCharacterComponent_Init(uint8_t* self, void* edx, const int32_t* data, uint32_t priority);
        using InitFn = decltype(&CCharacterComponent_Init);
        extern wxl::Hook<InitFn> g_init;

        void __cdecl CCharacterComponent_FreeComponent(uint8_t* component);
        extern wxl::Hook<decltype(&CCharacterComponent_FreeComponent)> g_freeComponent;

        /// The table the looks are built from: the one UseAppearance gave, else the published wxl.appearance (null when
        /// absent or too short to hold ResolveChoices).
        const WXL_AppearanceApi* Api();

        /// The extra row an NPC component was built from, 0 for any other.
        uint32_t ExtraOf(const void* component);

        /// Whether a component is one ForcedChoices may change: not built for another unit.
        bool MayForce(const void* component);

        /// Logs a look once per character kind (race, sex, class, bytes): what the client's bytes became.
        void Tell(const char* where, uint32_t race, uint32_t sex, uint32_t classId, const LegacyBytes* bytes, const Look& look);

        /// The helmet's hidden groups on a retail model, by the client's own table for the item (HelmetGeosetVisData by
        /// ItemDisplayInfo.m_helmetGeosetVisID[sex], a race's bit): the whole group hidden, geoset 0 kept. Retail reads
        /// HelmetGeosetData (any group, by race), which the deployment does not hold: this deviates, the seven groups only.
        void HideUnderHelm(client::CM2Model* model, const Component& c);

        /// A chunked character model drawn with the client's geosets (its race and sex of no ChrModel: a race not
        /// exported) past what they decide: the item groups at x01 and, with RetailHdFallbackHideCustom, every other
        /// geoset past 2000 hidden (the customization groups: no recipe says which shows). Without it, a retail
        /// model shows every geoset of those groups at once (every earring and necklace). True when applied.
        bool FallbackPastStock(client::CM2Model* model, const Component& c);

        /// The value an item's geoset is shown at in a look: its change for the group and value (ChrCustItemGeoModify:
        /// GeosetType, Original, Override, the geoset's value within its group), else the value itself. Told once a
        /// ChrModel and change.
        uint32_t ItemGeosetValue(const Look* look, uint32_t group, uint32_t value);

        /// Whether a component draws a retail ChrModel, its look built when it does (logged once a kind when `tell`).
        inline bool RetailLookOf(const Component& c, bool eyeGlow, Look& look, bool tell = true)
        {
            client::CM2Model* model = c.Model();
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
        inline bool EyeGlowOf(const Component& c)
        {
            if (c.Class() == 6)
                return true;
            const uint8_t* faceRec = stock::ComponentGetSectionsRecord(*reinterpret_cast<void**>(off::CCharacterComponent::s_chrVarArray),
                                                                     static_cast<int32_t>(c.Race()), static_cast<int32_t>(c.Sex()), 1,
                                                                     static_cast<int32_t>(c.Face()), static_cast<int32_t>(c.Skin()), nullptr);
            return faceRec && (*reinterpret_cast<const uint32_t*>(faceRec + off::CharSectionsRec::fields::m_flags) & 0x4);
        }
    }
}
