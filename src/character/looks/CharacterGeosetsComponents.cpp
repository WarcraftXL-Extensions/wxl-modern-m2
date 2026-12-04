// SPDX-License-Identifier: GPL-3.0-or-later
// The components the retail character geosets know: the model each draws, the NPC extra row it was made from, the
// races CharSections has no row for (CharacterGeosets.hpp).

#include "character/looks/CharacterGeosets.hpp"

#include "character/looks/CharacterGeosetsInternal.hpp"
#include "character/looks/FaceBones.hpp"
#include "character/looks/Looks.hpp"
#include "character/looks/PlayerModel.hpp"
#include "character/sheet/SkinSheet.hpp"

#include "bind/Newer.hpp"
#include "format/Newer.hpp"

#include "wxl/Hook.hpp"
#include "wxl/Log.hpp"
#include "wxl/game/World.hpp"
#include "wxl/offsets/CCharacterComponent.hpp"
#include "wxl/offsets/CGUnit_C.hpp"
#include "wxl/offsets/ChrRacesRec.hpp"
#include "wxl/offsets/WowClientDB.hpp"
#include "wxl/offsets/free/C.hpp"
#include "wxl/offsets/free/G.hpp"

#include <algorithm>
#include <mutex>
#include <set>
#include <tuple>
#include <unordered_map>
#include <unordered_set>

namespace wxl_modern_m2::character
{
    using namespace wxl_modern_m2::client;
    using namespace detail;

    namespace detail
    {
        bool g_raceNpcs = true;
        wxl::Hook<AllocComponentFn> g_alloc;
        wxl::Hook<BuildComponentObjectFn> g_build;
        wxl::Hook<InitFn> g_init;
        wxl::Hook<decltype(&CCharacterComponent_FreeComponent)> g_freeComponent;
        std::unordered_map<const void*, const void*> g_componentOf; // model -> component
    }

    namespace
    {
        /// RetailRaceComposed: the same races with a skin not baked (a mirror image), their sheet the compositor's.
        bool g_raceComposed = false;

        /// The extra row each NPC component was built from. Keyed by the component, which the client reuses: an entry
        /// lives from BuildComponentObject to the next AllocComponent handing out that address, so a component made
        /// another way (or a player's) is never read as an old NPC's. Values only: nothing is ever read through a key.
        std::mutex g_extrasLock;
        std::unordered_map<const void*, uint32_t> g_extraOf;
        /// The components built for a unit that is not the active player (another player's, an NPC's): ForcedChoices
        /// leaves them alone. Kept as g_extraOf is; a component made any other way (the selection and creation
        /// screens', a paper doll's, a dress-up frame's: the active player's own comes from the selection screen,
        /// InitializeActivePlayerComponent) is not in it.
        std::unordered_set<const void*> g_otherUnits;

        /// CCharacterComponent::ValidateComponentData (Wow.exe 0x004E9D50, cdecl, static: ComponentData*, context): each
        /// of the five appearance bytes held to the race's CharSections values; a race of none has all five put to 0
        /// (its counts are 0). Its callers: the creation screen (0x004E16C6, 0x004E17C2, 0x004E2280),
        /// CGDressUpModelFrame::SetModel (0x00598B04), CGUnit_C::BuildComponentObject (0x0071D1B0) and
        /// OnReceiveMirrorImageDataFromServer (0x0073052B, context 1).
        void __cdecl CCharacterComponent_ValidateComponentData(int32_t* data, int32_t context);
        wxl::Hook<decltype(&CCharacterComponent_ValidateComponentData)> g_validate;

        /// The model each live component draws (ComponentData m_model, set by Init; a component's model is its own until
        /// FreeComponent): main thread only, addresses compared, never read through.
        std::unordered_map<const void*, const void*> g_modelOf;     // component -> model

        void Draws(const void* component, const void* model)
        {
            if (const auto it = g_modelOf.find(component); it != g_modelOf.end())
            {
                if (const auto back = g_componentOf.find(it->second); back != g_componentOf.end() && back->second == component)
                    g_componentOf.erase(back);
                g_modelOf.erase(it);
            }
            if (component && model)
                g_modelOf[component] = model, g_componentOf[model] = component;
        }

        /// The race's ChrRaces row (WowClientDB<ChrRacesRec> 0x00AD3428: m_maxID, m_minID, m_recordsById),
        /// null when the table has none: Init's own lookup without its read of a row it lacks.
        const uint8_t* RaceRow(int32_t race)
        {
            namespace table = off::WowClientDB_T::fields;
            const auto* db = reinterpret_cast<const uint8_t*>(off::g_chrRacesDB);
            const int32_t maxId = *reinterpret_cast<const int32_t*>(db + table::m_maxID);
            const int32_t minId = *reinterpret_cast<const int32_t*>(db + table::m_minID);
            const auto* const* byId = *reinterpret_cast<const uint8_t* const* const*>(db + table::m_recordsById);
            return byId && race >= minId && race <= maxId ? byId[race - minId] : nullptr;
        }

        /// ComponentValidateBase (Wow.exe 0x004F3B50, cdecl; its result in al alone: `mov al, 1` / `xor al, al`).
        inline const auto ValidateBase = reinterpret_cast<bool(__cdecl*)(void*, int32_t, int32_t, int32_t, int32_t, int32_t)>(off::ComponentValidateBase);

        /// Whether a race ChrRaces holds has no CharSections base skin for a sex (not even skin 0, variation 0): Init's
        /// check with skin 0, inside the variation array (its (ChrRaces' largest id + 1) * 2 slots).
        bool NoCharSections(int32_t race, int32_t sex)
        {
            if (sex < 0 || sex > 1 || !RaceRow(race))
                return false;
            void* varArray = *reinterpret_cast<void**>(off::CCharacterComponent::s_chrVarArray);
            return varArray && !ValidateBase(varArray, race, sex, 0, 0, 0);
        }

        /// The five appearance bytes in ComponentData m_preferences, in ChrCustomizationConversion's order (OptionID - 1:
        /// skin +0x10, face +0x14, hair style +0x1C, hair colour +0x0C, facial hair +0x18; CharacterGeosets' Component),
        /// as int32 indices.
        constexpr int kByteField[5] = {4, 5, 7, 3, 6};

        /// The table when it has LegacyValues, else null.
        const WXL_AppearanceApi* LegacyApi()
        {
            const WXL_AppearanceApi* api = Api();
            return api && api->structSize >= offsetof(WXL_AppearanceApi, LegacyValues) + sizeof(void*) && api->LegacyValues
                       ? api
                       : nullptr;
        }

        namespace init
        {
            // Its result in al alone (`mov al, 1` / `xor al, al`, ret 4).
            inline const auto SkinNpc = reinterpret_cast<bool(__fastcall*)(uint8_t*, void*, uint32_t)>(off::CCharacterComponent::SkinNpc);
            inline const auto SetSkinColor = reinterpret_cast<void(__fastcall*)(uint8_t*, void*, int32_t, int32_t, char, uint32_t)>(off::CCharacterComponent::SetSkinColor);
            inline const auto SetHairStyle = reinterpret_cast<void(__fastcall*)(uint8_t*, void*, int32_t, uint32_t)>(off::CCharacterComponent::SetHairStyle);
            inline const auto SetBeardStyle = reinterpret_cast<void(__fastcall*)(uint8_t*, void*, int32_t, char, uint32_t)>(off::CCharacterComponent::SetBeardStyle);
        }

        // CCharacterComponent::ValidateComponentData (RetailRaceComposed). The chain's first (another module may hold
        // the bytes of the races it opens to players), then, for a race of no CharSections base skin, each byte given
        // back held to the values ChrCustomizationConversion gives it for the race, sex and class (kept when it is one,
        // else the first): the client, finding no CharSections value, put it to 0, so a mirror image of such a race
        // took the look of five zeros whatever the server sent. A class 0 is asked as a warrior's, as an NPC's look is
        // resolved (not confirmed: what retail does there). A byte of no value (a Kul Tiran woman's facial hair) is left
        // as the client left it.
        // Goes away when: the client has CharSections rows for the races wxl-db2 adds (never in 3.3.5), or the
        // mirror image carries retail choices instead of the five bytes.
        void __cdecl CCharacterComponent_ValidateComponentData(int32_t* data, int32_t context)
        {
            int32_t given[5] = {};
            if (data)
                for (int i = 0; i < 5; ++i)
                    given[i] = data[kByteField[i]];
            g_validate(data, context);
            if (g_raceComposed)
                HoldRaceBytes(data, given, context);
        }
    }

    namespace detail
    {
        uint32_t ExtraOf(const void* component)
        {
            std::lock_guard<std::mutex> guard(g_extrasLock);
            const auto it = g_extraOf.find(component);
            return it == g_extraOf.end() ? 0 : it->second;
        }

        bool MayForce(const void* component)
        {
            if (!g_anyForced.load(std::memory_order_relaxed))
                return false;
            std::lock_guard<std::mutex> guard(g_extrasLock);
            return !g_otherUnits.count(component) && !g_extraOf.count(component);
        }

        uint8_t* __cdecl CCharacterComponent_AllocComponent()
        {
            uint8_t* component = g_alloc();
            if (component)
            {
                RememberNpcExtra(component, 0);
                {
                    std::lock_guard<std::mutex> guard(g_extrasLock);
                    g_otherUnits.erase(component);
                }
                // The address handed out again: no subject of the component it was (character/looks/Looks.hpp), then the
                // one its maker told, if any.
                looks::Gone(component);
                looks::Made(component);
            }
            return component;
        }

        int32_t __fastcall CGUnit_C_BuildComponentObject(uint8_t* unit, void* edx, void* player, int32_t fromExtra)
        {
            // A player's component is the character of its unit's GUID, from the moment it is made (Init asks for
            // its look: CCharacterComponent::ReplaceHairTexture).
            if (unit && player)
                looks::NextIsUnit(wxl::game::world::Guid(unit));
            const int32_t built = g_build(unit, edx, player, fromExtra);
            looks::NoNext();
            if (built && unit && !player)
            {
                const auto* component = *reinterpret_cast<void* const*>(unit + off::CGUnit_C::fields::m_characterComponent);
                const auto* extra = *reinterpret_cast<const uint32_t* const*>(unit + off::CGUnit_C::fields::m_displayInfoExtra);
                if (component && extra)
                    RememberNpcExtra(component, extra[0]);
            }
            // Any unit's but the active player's: ForcedChoices leaves its look alone.
            if (built && unit)
                if (const auto* component = *reinterpret_cast<void* const*>(unit + off::CGUnit_C::fields::m_characterComponent);
                    component && (!player || wxl::game::world::Guid(unit) != wxl::game::world::ActivePlayerGuid()))
                {
                    std::lock_guard<std::mutex> guard(g_extrasLock);
                    g_otherUnits.insert(component);
                }
            return built;
        }

        // CCharacterComponent::Init for an NPC of a race CharSections has no row for (a race wxl-db2 adds to ChrRaces:
        // the Kul Tirans' 32), drawn by a chunked model whose race and sex wxl.appearance pairs with a ChrModel, its skin
        // baked (ComponentData +0x24 bit 0, component +0x3C: CGUnit_C::BuildComponentObject's BakedNpcTextures name).
        // The client's Init copies the data and stops at its CharSections check; the rest of it is done here as it does
        // it, each call after the check reading the race's variations through ComponentValidateBase,
        // ComponentGetSectionsRecord or the facial hair list and finding none:
        //  - s_chrVarArray and s_characterFacialHairStylesList hold (ChrRaces' largest id + 1) * 2 slots
        //    (CCharacterComponent::Initialize 0x004F1D94: lea esi, [esi + esi + 2]): a race ChrRaces holds is in bounds;
        //  - SkinNpc (0x004F1FC0) binds the baked skin; its ReplaceExtraSkinTexture checks first (ComponentValidateBase);
        //  - SetSkinColor (0x004EA6B0) does nothing for a baked skin (component +0x3C bit 0);
        //  - SetHairStyle (0x004EA3E0) checks first (ComponentValidateBase, type 3);
        //  - SetBeardStyle (0x004EA590): the race's count of facial styles 0, ResolveFacialHairStyleRecord (0x004EA000)
        //    a scan of CharacterFacialHairStyles finding none, nothing else for a baked skin.
        // A baked skin the client cannot make leaves the component unready, as the check would have.
        // RetailRaceComposed: a skin not baked (a mirror image) is made ready the same way, SkinNpc not called (as Init
        // does not call it), the skin sheet then the compositor's (character/sheet/SkinSheet.hpp).
        bool __fastcall CCharacterComponent_Init(uint8_t* self, void* edx, const int32_t* data, uint32_t priority)
        {
            const bool ready = g_init(self, edx, data, priority) || ((g_raceNpcs || g_raceComposed) && data && FinishPastSections(self, priority));
            if (self)
                Draws(self, Component{self}.Model());
            return ready;
        }

        // CCharacterComponent::FreeComponent, Wow.exe 0x004F16C0 (cdecl): the component forgotten before its
        // destructor releases its model; the skin sheet's own before and after (character/sheet/SkinSheet.hpp).
        void __cdecl CCharacterComponent_FreeComponent(uint8_t* component)
        {
            skin::BeforeFree(component);
            if (component)
                face::Forget(Component{component}.Model());
            looks::Gone(component);
            Draws(component, nullptr);
            g_freeComponent(component);
            skin::AfterFree(component);
        }
    }

    bool FinishPastSections(void* component, uint32_t priority)
    {
        auto* self = static_cast<uint8_t*>(component);
        if (!g_on || !self)
            return false;
        {
            const Component c{self};
            const int32_t race = static_cast<int32_t>(c.Race());
            CM2Model* model = c.Model();
            const uint32_t baked = *reinterpret_cast<const uint32_t*>(self + 0x3C) & 1;
            const uint8_t* raceRow = RaceRow(race);
            const WXL_AppearanceApi* api = Api();
            if ((baked ? !g_raceNpcs : !g_raceComposed) || !raceRow || !model || !bind::Newer(model->m_shared) || !api ||
                !api->ChrModelForRace(c.Race(), c.Sex()))
                return false;
            // A skin not baked: the compositor's sheet, from a layout of the ChrModel (else the client's refusal stands).
            if (!baked && !api->LayoutForModel(api->ChrModelForRace(c.Race(), c.Sex())))
                return false;

            uint32_t& flags = c.Flags();
            flags = (flags & ~0x45u) | 5;
            *reinterpret_cast<int32_t*>(self + off::CCharacterComponent::fields::m_dirtySections) = -1;
            *reinterpret_cast<uint32_t*>(self + off::CCharacterComponent::fields::m_request) = 0;
            // Init (0x004F24D0): a skin not baked lets the component's base texture go first.
            if (!baked)
                if (auto*& texture = *reinterpret_cast<HOBJECT__**>(self + off::CCharacterComponent::fields::m_baseSkinTexture))
                {
                    stock::HandleClose(texture);
                    texture = nullptr;
                }
            if (*reinterpret_cast<const uint32_t*>(self + 0x3C) & 2)
                *reinterpret_cast<uint32_t*>(self + 0x14) = *reinterpret_cast<const uint32_t*>(off::CCharacterComponent::s_gxFormatHigh);
            // ChrRacesRec m_flags (+0x04) bit 2: the component's flag 0x10.
            flags = (flags & ~0x10u) | ((*reinterpret_cast<const uint32_t*>(raceRow + off::ChrRacesRec::fields::m_flags) & 2) ? 0x10u : 0u);
            const bool skinned = !baked || (init::SkinNpc(self, nullptr, priority) && (*reinterpret_cast<const uint32_t*>(self + 0x3C) & 1));

            static std::mutex lock;
            static std::set<std::tuple<uint32_t, uint32_t, uint32_t>> told;
            {
                std::lock_guard<std::mutex> guard(lock);
                if (told.size() < 64 && told.insert({c.Race(), c.Sex(), baked}).second)
                {
                    const uint32_t chrModel = api->ChrModelForRace(c.Race(), c.Sex());
                    if (baked)
                        wxl::Log::Info("characters: race {} sex {} has no CharSections row: its NPCs' components made from their baked skin "
                                       "and ChrModel {}{} (RetailRaceNpcs)", c.Race(), c.Sex(), chrModel,
                                       skinned ? "" : "; the baked skin was not made: left unready, as the client leaves it");
                    else
                        wxl::Log::Info("characters: race {} sex {} has no CharSections row: a component of a skin not baked (a mirror "
                                       "image) made ready past Init's check, its skin sheet composed from ChrModel {}'s layout "
                                       "(RetailRaceComposed)", c.Race(), c.Sex(), chrModel);
                }
            }
            if (!skinned)
            {
                flags &= ~5u;
                return false;
            }
            init::SetSkinColor(self, nullptr, *reinterpret_cast<const int32_t*>(self + 0x28), 0, 1, priority);
            init::SetHairStyle(self, nullptr, *reinterpret_cast<const int32_t*>(self + 0x34), priority);
            init::SetBeardStyle(self, nullptr, *reinterpret_cast<const int32_t*>(self + 0x30), 0, priority);
            return true;
        }
    }

    bool HoldRaceBytes(int32_t* data, const int32_t* given, int32_t context)
    {
        const WXL_AppearanceApi* api = data && given ? LegacyApi() : nullptr;
        const int32_t race = data ? data[0] : 0, sex = data ? data[1] : 0;
        if (!api || !NoCharSections(race, sex) || !api->ChrModelForRace(static_cast<uint32_t>(race), static_cast<uint32_t>(sex)))
            return false;
        const uint32_t cls = data[2] > 0 ? static_cast<uint32_t>(data[2]) : 1u;
        int32_t held[5] = {};
        uint32_t counts[5] = {};
        bool changed = false;
        for (int i = 0; i < 5; ++i)
        {
            uint8_t values[256];
            const uint32_t n = std::min<uint32_t>(api->LegacyValues(static_cast<uint32_t>(race), static_cast<uint32_t>(sex), cls,
                                                                    static_cast<uint32_t>(i), values, 256),
                                                  256);
            counts[i] = n;
            held[i] = data[kByteField[i]];
            if (!n)
                continue;
            const bool known = given[i] >= 0 && given[i] < 256 && std::binary_search(values, values + n, static_cast<uint8_t>(given[i]));
            held[i] = known ? given[i] : values[0];
            changed |= held[i] != data[kByteField[i]];
            data[kByteField[i]] = held[i];
        }
        static std::mutex lock;
        static std::set<std::tuple<int32_t, int32_t, int32_t>> told;
        std::lock_guard<std::mutex> guard(lock);
        if (told.size() < 64 && told.insert({race, sex, context}).second)
            wxl::Log::Info("characters: race {} sex {} has no CharSections row (ValidateComponentData, context {}): its appearance "
                           "bytes held to ChrCustomizationConversion's values (skin {}, face {}, hair style {}, hair colour {}, "
                           "facial hair {} of them), not put to 0: given {} {} {} {} {}, kept {} {} {} {} {}{} (RetailRaceComposed)",
                           race, sex, context, counts[0], counts[1], counts[2], counts[3], counts[4], given[0], given[1], given[2],
                           given[3], given[4], held[0], held[1], held[2], held[3], held[4], changed ? "" : " (the client's own)");
        return true;
    }

    void ComposedRacesForTest(bool on) { g_raceComposed = on; }

    bool Drawn(const void* component) { return component && g_modelOf.count(component) != 0; }

    const void* ComponentOfModel(const void* model)
    {
        const auto it = model ? g_componentOf.find(model) : g_componentOf.end();
        return it == g_componentOf.end() ? nullptr : it->second;
    }

    bool NpcComponent(const void* component) { return component && ExtraOf(component) != 0; }

    bool RetailBody(const void* component)
    {
        if (!component || !g_on || NpcComponent(component))
            return false;
        const Component c{static_cast<uint8_t*>(const_cast<void*>(component))};
        const WXL_AppearanceApi* api = Api();
        if (!api || !api->ChrModelForRace(c.Race(), c.Sex()))
            return false;
        const uint32_t mode = player::Mode();
        if (mode == 2)
            return true;
        std::lock_guard<std::mutex> guard(g_extrasLock);
        return mode == 1 && !g_otherUnits.count(component);
    }
    void DrawsForTest(const void* component, const void* model) { Draws(component, model); }

    void RememberNpcExtra(const void* component, uint32_t extraId)
    {
        std::lock_guard<std::mutex> guard(g_extrasLock);
        if (extraId)
            g_extraOf[component] = extraId;
        else
            g_extraOf.erase(component);
    }

    void ConfigureRaces(bool raceNpcs) { g_raceNpcs = raceNpcs; }

    bool ConfigureComposedRaces(bool on)
    {
        g_raceComposed = on && g_on;
        if (g_raceComposed && !g_init)
            g_raceComposed = false; // Init not hooked (Install): nothing finishes the component
        if (g_raceComposed && !g_validate &&
            !g_validate.Attach("CCharacterComponent::ValidateComponentData", off::CCharacterComponent::ValidateComponentData,
                               &CCharacterComponent_ValidateComponentData))
        {
            g_raceComposed = false;
            wxl::Log::Warn("characters: CCharacterComponent::ValidateComponentData not hooked: a mirror image of a race of no CharSections "
                           "row keeps the look of five zero bytes (RetailRaceComposed off)");
        }
        return g_raceComposed;
    }
}
