// SPDX-License-Identifier: GPL-3.0-or-later
// The retail player model (character/looks/PlayerModel.hpp).

#include "character/looks/PlayerModel.hpp"

#include "character/looks/CharacterGeosets.hpp"

#include "wxl/Appearance.hpp"
#include "wxl/Hook.hpp"
#include "wxl/Log.hpp"
#include "wxl/game/World.hpp"
#include "wxl/offsets/CGObjectData.hpp"
#include "wxl/offsets/CGObject_C.hpp"
#include "wxl/offsets/CGUnitData.hpp"
#include "wxl/offsets/CGUnit_C.hpp"
#include "wxl/offsets/CreatureDisplayInfoRec.hpp"
#include "wxl/offsets/CreatureModelDataRec.hpp"
#include "wxl/offsets/WowClientDB.hpp"
#include "wxl/offsets/free/C.hpp"
#include "wxl/offsets/free/G.hpp"

#include <mutex>
#include <set>

namespace wxl_modern_m2::character::player
{
    namespace
    {
        namespace off = ::wxl::offsets;

        constexpr uintptr_t kRefreshDataPointers = off::CGUnit_C::RefreshDataPointers;       // CGUnit_C::RefreshDataPointers (thiscall)
        constexpr uintptr_t kDisplayInfoNeedsUpdate = off::CGUnit_C::DisplayInfoNeedsUpdate; // CGUnit_C::DisplayInfoNeedsUpdate (thiscall)
        constexpr uintptr_t kGetModelData = off::CGUnit_C::GetModelData;                     // CGUnit_C::GetModelData (thiscall)
        constexpr uintptr_t kGetModelName = off::GetModelDataRec;                            // Player_C_GetModelName / GetModelDataRec (cdecl)
        constexpr uintptr_t kGetDisplayId = off::GetDisplayIdFromRaceAndGender;              // GetDisplayIdFromRaceAndGender (cdecl)
        constexpr uintptr_t kCanEquipItems = off::CGUnit_C::CanEquipItemsInThisForm;         // CGUnit_C::CanEquipItemsInThisForm (thiscall)

        /// WowClientDB tables (m_maxID, m_minID, m_recordsById): CreatureDisplayInfo (0x00AD34B8, read at
        /// 0x00717A4B..0x00717A61) and CreatureModelData (0x00AD3500, read at 0x00717A87..0x00717A9C).
        constexpr uintptr_t kDisplayDb = off::g_creatureDisplayInfoDB;
        constexpr uintptr_t kModelDb = off::g_creatureModelDataDB;

        const uint8_t* Row(uintptr_t db, int32_t id)
        {
            namespace table = off::WowClientDB_T::fields;
            const auto* p = reinterpret_cast<const uint8_t*>(db);
            const int32_t maxId = *reinterpret_cast<const int32_t*>(p + table::m_maxID);
            const int32_t minId = *reinterpret_cast<const int32_t*>(p + table::m_minID);
            const auto* const* byId = *reinterpret_cast<const uint8_t* const* const*>(p + table::m_recordsById);
            return byId && id >= minId && id <= maxId ? byId[id - minId] : nullptr;
        }

        inline const auto GetDisplayId = reinterpret_cast<uint32_t(__cdecl*)(uint32_t, uint32_t)>(kGetDisplayId);
        inline const auto ActivePlayer = reinterpret_cast<uint8_t*(__cdecl*)()>(off::ClntObjMgrGetActivePlayerObj);

        uint32_t g_mode = 2;
        bool g_installed = false;
        wxl::Hook<decltype(&CGUnit_C_RefreshDataPointers)> g_refresh;
        wxl::Hook<decltype(&CGUnit_C_DisplayInfoNeedsUpdate)> g_needsUpdate;
        wxl::Hook<decltype(&CGUnit_C_GetModelData)> g_modelData;
        wxl::Hook<decltype(&Player_C_GetModelName)> g_modelName;
        wxl::Hook<decltype(&CGUnit_C_CanEquipItemsInThisForm)> g_canEquip;

        const WXL_AppearanceApi* Api()
        {
            static const wxl::Service<wxl::Appearance> service;
            const wxl::Appearance* a = service.Get();
            const WXL_AppearanceApi* api = a ? a->Table() : nullptr;
            return api && api->DisplayForChrModel ? api : nullptr;
        }

        void TellOnce(uint32_t race, uint32_t sex, uint32_t stockDisplay, uint32_t display, const char* where)
        {
            static std::mutex lock;
            static std::set<uint64_t> told;
            std::lock_guard<std::mutex> guard(lock);
            if (told.size() < 128 && told.insert(uint64_t{race} << 40 | uint64_t{sex} << 32 | display).second)
                wxl::Log::Info("characters: {} of race {} sex {}: display {} (its ChrModel's) instead of {} (PlayerHdModel {})", where, race, sex,
                               display, stockDisplay, g_mode);
        }

        /// A player's conditional model told once a race, sex and place.
        void TellConditional(uint32_t race, uint32_t sex, uint32_t model, const uint8_t* row, const char* where)
        {
            static std::mutex lock;
            static std::set<uint64_t> told;
            std::lock_guard<std::mutex> guard(lock);
            if (told.size() >= 128 || !told.insert(uint64_t{race} << 40 | uint64_t{sex} << 32 | uint64_t(where[0]) << 24 | model).second)
                return;
            // CreatureModelDataRec m_modelName (the name CCharacterCreation::InitCharacterComponents and
            // CGUnit_C::GetModelFileName hand to CM2Scene::CreateModel).
            const char* name = row ? *reinterpret_cast<const char* const*>(row + off::CreatureModelDataRec::fields::m_modelName) : nullptr;
            wxl::Log::Info("characters: {} of race {} sex {}: drawn by CreatureModelData {} ({}), the conditional model of its look's "
                           "choices (ChrCustomizationCondModel), instead of its display's (RetailConditionalModels)", where, race, sex,
                           model, name ? name : "?");
        }

        /// The CreatureModelData row a player of a race and sex is drawn with instead of its retail display's model:
        /// its look's conditional model when the client's table holds it; null for none. The look is the one of the
        /// list set for the player (`subject`, wxl.character-look) when it has one, else the one of no choice given.
        const uint8_t* ConditionalRow(uint32_t race, uint32_t sex, bool forced, const char* where, bool hasSubject = false,
                                      uint64_t subject = 0)
        {
            uint32_t model = 0;
            if (!(hasSubject && looks::ConditionalModel(subject, race, sex, forced, model)))
                model = character::ConditionalModel(race, sex, forced);
            const uint8_t* row = model ? Row(kModelDb, static_cast<int32_t>(model)) : nullptr;
            if (row)
                TellConditional(race, sex, model, row, where);
            return row;
        }

        /// The unit's fields (CGUnit_C): m_obj +0x08 (its type at +0x08, TYPE_PLAYER 0x10),
        /// m_unit +0xD0 (UNIT_FIELD_BYTES_0 +0x44: race, class, sex; DISPLAYID +0xF4, NATIVEDISPLAYID +0xF8),
        /// m_displayId +0x9D4.
        struct Unit
        {
            uint8_t* p;
            bool Player() const
            {
                const auto* obj = *reinterpret_cast<const uint8_t* const*>(p + off::CGObject_C::fields::m_obj);
                return obj && (*reinterpret_cast<const uint32_t*>(obj + off::CGObjectData::fields::m_type) & 0x10);
            }
            const uint8_t* Fields() const { return *reinterpret_cast<const uint8_t* const*>(p + off::CGUnit_C::fields::m_unit); }
            int32_t& DisplayId() const { return *reinterpret_cast<int32_t*>(p + off::CGUnit_C::fields::m_displayId); }
        };
    }

    void Configure(uint32_t mode) { g_mode = mode > 2 ? 2 : mode; }
    uint32_t Mode() { return g_mode; }

    uint32_t RetailDisplay(uint32_t race, uint32_t sex)
    {
        // Asked for each player at each UnitUpdateProc (CGUnit_C::UpdateCritterDisplay 0x0072E270 puts a player's
        // m_displayId back to 0 and asks DisplayInfoNeedsUpdate again): kept per race and sex once known. The tables do
        // not change once loaded; a miss (the service not up yet) is asked again.
        static uint32_t known[64][2] = {};
        if (!g_mode || sex > 1)
            return 0;
        if (race < 64 && known[race][sex])
            return known[race][sex] == ~0u ? 0 : known[race][sex];
        const WXL_AppearanceApi* api = Api();
        if (!api)
            return 0;
        const uint32_t model = api->ChrModelForRace(race, sex);
        uint32_t display = model ? api->DisplayForChrModel(model) : 0;
        if (display && display == GetDisplayId(race, sex))
            display = 0;
        // Its row and its model's (CreatureDisplayInfoRec m_modelID) in the client's tables.
        const uint8_t* row = display ? Row(kDisplayDb, static_cast<int32_t>(display)) : nullptr;
        const uint32_t found =
            row && Row(kModelDb, *reinterpret_cast<const int32_t*>(row + off::CreatureDisplayInfoRec::fields::m_modelID)) ? display : 0;
        if (race < 64 && model && GetDisplayId(race, sex))
            known[race][sex] = found ? found : ~0u;
        return found;
    }

    void Prime(uint8_t* unitPtr)
    {
        if (!unitPtr || !g_mode)
            return;
        const Unit unit{unitPtr};
        const uint8_t* fields = unit.Fields();
        if (!fields || !unit.Player())
            return;
        const int32_t display = *reinterpret_cast<const int32_t*>(fields + off::CGUnitData::fields::m_unitFieldDisplayid);
        const int32_t native = *reinterpret_cast<const int32_t*>(fields + off::CGUnitData::fields::m_unitFieldNativedisplayid);
        if (display != native) // a morph or a shapeshift: the client reads the descriptor
            return;
        const uint32_t race = fields[off::CGUnitData::fields::m_unitFieldBytes0], sex = fields[off::CGUnitData::fields::m_unitFieldBytes0 + 2];
        const uint32_t stockDisplay = GetDisplayId(race, sex & 1);
        const uint32_t retail = RetailDisplay(race, sex);
        int32_t& own = unit.DisplayId();
        const bool wanted = retail && static_cast<uint32_t>(native) == stockDisplay && (g_mode == 2 || unitPtr == ActivePlayer());
        if (wanted && (own == 0 || own == native))
        {
            own = static_cast<int32_t>(retail);
            TellOnce(race, sex, stockDisplay, retail, unitPtr == ActivePlayer() ? "the active player" : "a player");
        }
        else if (!wanted && retail && own == static_cast<int32_t>(retail))
            own = 0;
    }

    // CGUnit_C::RefreshDataPointers, Wow.exe 0x0072D940 (thiscall).
    void __fastcall CGUnit_C_RefreshDataPointers(uint8_t* unit, void* edx)
    {
        Prime(unit);
        g_refresh(unit, edx);
    }

    // CGUnit_C::DisplayInfoNeedsUpdate, 0x0072A480 (thiscall).
    int32_t __fastcall CGUnit_C_DisplayInfoNeedsUpdate(uint8_t* unit, void* edx)
    {
        Prime(unit);
        return g_needsUpdate(unit, edx);
    }

    // CGUnit_C::GetModelData, 0x00717A20 (thiscall).
    //
    // The model's row is what every reader of a unit's model takes (its file through GetModelFileName 0x00717B20, its
    // collision, its sounds): for a player drawn by its retail display whose look names a conditional model, that
    // model's row is given instead of the display's own (the retail client swaps the model and keeps the display).
    // The active player's look takes ForcedChoices; no other player's does.
    void* __fastcall CGUnit_C_GetModelData(uint8_t* unit, void* edx)
    {
        Prime(unit);
        void* row = g_modelData(unit, edx);
        if (!row || !unit || !g_mode)
            return row;
        const Unit u{unit};
        const uint8_t* fields = u.Fields();
        if (!fields || !u.Player())
            return row;
        const uint32_t race = fields[off::CGUnitData::fields::m_unitFieldBytes0], sex = fields[off::CGUnitData::fields::m_unitFieldBytes0 + 2];
        const uint32_t retail = RetailDisplay(race, sex);
        if (!retail || u.DisplayId() != static_cast<int32_t>(retail))
            return row; // not drawn by its retail display (a morph, a shapeshift, the setting off)
        const bool active = unit == ActivePlayer();
        if (const uint8_t* conditional =
                ConditionalRow(race, sex, active, active ? "the active player" : "a player", true, wxl::game::world::Guid(unit)))
            return const_cast<uint8_t*>(conditional);
        return row;
    }

    // CGUnit_C::CanEquipItemsInThisForm, 0x007202C0 (thiscall, its answer in al): "no shapeshift, no morph", read by
    // EquipVisibleItem (0x006E08C0: the world's armour laid on the component through AddItemBySlot), RefreshVisibleItems,
    // UpdateInventoryComponent, Show/HideHelm and Show/HideCloak, RefreshComponentItem, the barber shop and the tabard
    // vendor (15 callers). Its stock answer, m_displayId == NATIVEDISPLAYID when m_displayId is set, is false for a
    // player drawn by its retail display (Prime sets m_displayId to it): no item equipped in the world ever reached the
    // active player's model, its look the selection screen's (in the world, VisibleItem_C::GetDisplayID is asked from
    // 0x006E08E6, EquipVisibleItem's first call, never from 0x006E0993, its call for AddItemBySlot). The retail display
    // stands for the native one; a real morph or shapeshift (the descriptor's display not the native one) still
    // answers no.
    int32_t __fastcall CGUnit_C_CanEquipItemsInThisForm(uint8_t* unit, void* edx)
    {
        const int32_t stock = g_canEquip(unit, edx);
        if ((stock & 0xFF) || !unit || !g_mode)
            return stock;
        const Unit u{unit};
        const uint8_t* fields = u.Fields();
        if (!fields || !u.Player())
            return stock;
        const int32_t display = *reinterpret_cast<const int32_t*>(fields + off::CGUnitData::fields::m_unitFieldDisplayid);
        const int32_t native = *reinterpret_cast<const int32_t*>(fields + off::CGUnitData::fields::m_unitFieldNativedisplayid);
        const uint32_t race = fields[off::CGUnitData::fields::m_unitFieldBytes0], sex = fields[off::CGUnitData::fields::m_unitFieldBytes0 + 2];
        const uint32_t retail = RetailDisplay(race, sex);
        if (!retail || display != native || u.DisplayId() != static_cast<int32_t>(retail))
            return stock;
        static std::once_flag told;
        std::call_once(told, [&] {
            wxl::Log::Info("characters: CGUnit_C::CanEquipItemsInThisForm: a player drawn by its retail display (race {} sex {}: {}, native {}) "
                           "can wear its items: their models and textures laid on it in the world (PlayerHdModel)",
                           race, sex, retail, native);
        });
        return 1;
    }

    const void* ModelRowOf(uint8_t* unit) { return g_installed && unit ? CGUnit_C_GetModelData(unit, nullptr) : nullptr; }

    const uint8_t* ScreenModelRow(uint32_t race, uint32_t gender, bool hasSubject, uint64_t subject)
    {
        if (gender >= 2)
            return nullptr;
        const uint32_t retail = RetailDisplay(race, gender);
        const uint8_t* row = retail ? Row(kDisplayDb, static_cast<int32_t>(retail)) : nullptr;
        const uint8_t* model =
            row ? Row(kModelDb, *reinterpret_cast<const int32_t*>(row + off::CreatureDisplayInfoRec::fields::m_modelID)) : nullptr;
        if (!model)
            return nullptr;
        TellOnce(race, gender, GetDisplayId(race, gender), retail, "the selection or creation screen");
        // The look's conditional model (the screens take ForcedChoices): the same model as in the world, so the
        // selected character's model handed on to the world is the right one.
        if (const uint8_t* conditional = ConditionalRow(race, gender, true, "the selection or creation screen", hasSubject, subject))
            return conditional;
        return model;
    }

    // Player_C_GetModelName (GetModelDataRec), 0x006DC810 (cdecl): the selection and creation screens' model.
    void* __cdecl Player_C_GetModelName(uint32_t race, uint32_t gender)
    {
        // The character the screen makes this model for (the creation screen's, the selected one): its list's look.
        uint64_t subject = 0;
        const bool hasSubject = looks::ScreenSubject(race, gender, subject);
        if (const uint8_t* row = ScreenModelRow(race, gender, hasSubject, subject))
            return const_cast<uint8_t*>(row);
        return g_modelName(race, gender);
    }

    bool Install()
    {
        if (!g_mode)
            return false;
        const bool world = g_refresh.Attach("CGUnit_C::RefreshDataPointers", kRefreshDataPointers, &CGUnit_C_RefreshDataPointers) &&
                           g_needsUpdate.Attach("CGUnit_C::DisplayInfoNeedsUpdate", kDisplayInfoNeedsUpdate, &CGUnit_C_DisplayInfoNeedsUpdate) &&
                           g_modelData.Attach("CGUnit_C::GetModelData", kGetModelData, &CGUnit_C_GetModelData);
        const bool screens = g_modelName.Attach("Player_C_GetModelName", kGetModelName, &Player_C_GetModelName);
        if (world && !g_canEquip.Attach("CGUnit_C::CanEquipItemsInThisForm", kCanEquipItems, &CGUnit_C_CanEquipItemsInThisForm))
            wxl::Log::Warn("characters: CGUnit_C::CanEquipItemsInThisForm not hooked: a player drawn by its retail display wears in the world "
                           "only what it wore on the selection screen (PlayerHdModel)");
        if (!world || !screens)
        {
            g_mode = 0;
            return false;
        }
        g_installed = true;
        return true;
    }
}
