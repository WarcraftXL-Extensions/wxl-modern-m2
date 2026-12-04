// SPDX-License-Identifier: GPL-3.0-or-later
// Retail character models' geosets (character/CharacterGeosets.hpp).

// baseline: CCharacterComponent::GeosRenderPrep (Wow.exe 0x004ED900) and CCharacterComponent::ApplyMonsterGeosets
// (0x004E7790), copied whole; the retail branch added.

#include "character/CharacterGeosets.hpp"
#include "character/FaceBones.hpp"
#include "character/PlayerModel.hpp"
#include "character/RetailItems.hpp"
#include "character/SkinSheet.hpp"
#include "character/SkinnedModels.hpp"
#include "character/SlotTextures.hpp"

#include "bind/FileNames.hpp"
#include "native/Newer.hpp"

#include "wxl/Appearance.hpp"
#include "wxl/Hook.hpp"
#include "wxl/Log.hpp"
#include "wxl/game/World.hpp"
#include "wxl/offsets/CCharacterComponent.hpp"
#include "wxl/offsets/CGxTexFlags.hpp"
#include "wxl/offsets/free/H.hpp"
#include "wxl/offsets/free/T.hpp"
#include "wxl/offsets/CM2Model.hpp"
#include "wxl/offsets/free/C.hpp"
#include "wxl/offsets/free/G.hpp"

#include <algorithm>
#include <atomic>
#include <cstring>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include <tuple>
#include <unordered_map>
#include <unordered_set>

namespace wxl_modern_m2::character
{
    using namespace wxl_modern_m2::gen;

    namespace
    {
        namespace off = ::wxl::offsets;

        namespace stock
        {
            inline const auto SetGeometryVisible = reinterpret_cast<void(__fastcall*)(CM2Model*, void*, uint32_t, uint32_t, int32_t)>(off::CM2Model::SetGeometryVisible);
            inline const auto OptimizeVisibleGeometry = reinterpret_cast<void(__fastcall*)(CM2Model*, void*)>(off::CM2Model::OptimizeVisibleGeometry);
            /// WowClientDB_RLE<ItemDisplayInfoRec>::GetRecord (Wow.exe 0x004CFD90, thiscall): the 100-byte record copied.
            inline const auto GetItemDisplay = reinterpret_cast<int32_t(__fastcall*)(void*, void*, int32_t, void*)>(0x004CFD90);
            inline const auto ReplaceTexture = reinterpret_cast<void(__fastcall*)(CM2Model*, void*, uint32_t, CTexture*)>(off::CM2Model::ReplaceTexture);
            inline const auto HandleClose = reinterpret_cast<void(__cdecl*)(HOBJECT__*)>(off::HandleClose);
            inline const auto CGxTexFlags_ctor = reinterpret_cast<void(__fastcall*)(CGxTexFlags*, void*, EGxTexFilter, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t)>(off::CGxTexFlags::ctor);
            inline const auto TextureCreate = reinterpret_cast<CTexture*(__cdecl*)(const char*, CGxTexFlags, CStatus*, uint32_t)>(off::TextureCreate_4B9760);
            inline const auto GetGlobalStatusObj = reinterpret_cast<CStatus&(__cdecl*)()>(off::GetGlobalStatusObj);
            inline const auto ComponentGetSectionsRecord = reinterpret_cast<const uint8_t*(__cdecl*)(void*, int32_t, int32_t, uint32_t, int32_t, int32_t, uint8_t*)>(off::ComponentGetSectionsRecord);
        }

        /// The client's tables the prep reads (WowClientDB: max id +0x0C, min id +0x10, rows by id +0x20).
        void* const kItemDisplayInfoDb = reinterpret_cast<void*>(off::g_itemDisplayInfoDB);
        const uint8_t* const kHelmetGeosetVisDb = reinterpret_cast<const uint8_t*>(off::g_helmetGeosetVisDataDB);

        /// ItemDisplayInfoRec (3.3.5, 100 bytes): its geoset groups at 0x1C, its helmet geoset visibility per sex at 0x34.
        struct ItemDisplay
        {
            uint32_t raw[25];
            uint32_t Group(uint32_t i) const { return raw[7 + i]; }
            uint32_t HelmVis(uint32_t sex) const { return raw[13 + (sex & 1)]; }
        };
        static_assert(sizeof(ItemDisplay) == 100);

        enum ItemSlot : uint32_t
        {
            kHead = 0, kShirt = 2, kChest = 3, kBelt = 4, kPants = 5, kBoots = 6, kGloves = 8, kTabard = 9, kCape = 10,
        };

        /// The component's fields (CCharacterComponent, Wow.exe 3.3.5: atlas fields and GeosRenderPrep's reads).
        struct Component
        {
            uint8_t* p;
            uint32_t& Flags() const { return *reinterpret_cast<uint32_t*>(p + 0x08); }
            uint32_t Pref(uint32_t at) const { return *reinterpret_cast<uint32_t*>(p + 0x18 + at); }
            uint32_t Race() const { return Pref(0x00); }
            uint32_t Sex() const { return Pref(0x04); }
            uint32_t Class() const { return Pref(0x08); }
            uint32_t HairColor() const { return Pref(0x0C); }
            uint32_t Skin() const { return Pref(0x10); }
            uint32_t Face() const { return Pref(0x14); }
            uint32_t FacialHair() const { return Pref(0x18); }
            uint32_t HairStyle() const { return Pref(0x1C); }
            CM2Model* Model() const { return *reinterpret_cast<CM2Model**>(p + 0x38); }
            uint32_t Geoset(uint32_t i) const { return reinterpret_cast<const uint32_t*>(p + 0x144)[i]; }
            uint32_t ArmLowerLayers() const { return *reinterpret_cast<const uint32_t*>(p + 0x244); } // m_section[SECTION_ARM_LOWER].m_layerMask
            uint32_t Item(uint32_t slot) const { return reinterpret_cast<const uint32_t*>(p + 0x428)[slot]; }
        };

        bool g_on = true;
        bool g_textures = true;
        bool g_creatures = true;
        bool g_npcLooks = true;
        bool g_hdFallback = true;
        bool g_hideCustom = true;
        bool g_raceNpcs = true;
        /// RetailRaceComposed: the same races with a skin not baked (a mirror image), their sheet the compositor's.
        bool g_raceComposed = false;
        bool g_itemGeosets = true;
        bool g_geosetGroups = true;
        bool g_condModels = true;
        /// Bumped at each change of ForcedChoices: what was kept from the forced look is asked again.
        std::atomic<uint32_t> g_forcedGeneration{1};
        bool g_hairColorTextures = true;
        /// The geoset group of an item the prep asks a look's changes for (the cloak, CHARGEOSET_CLOAK).
        constexpr uint32_t kCloakGroup = 15;
        wxl::Hook<decltype(&CCharacterComponent_GeosRenderPrep)> g_prep;
        wxl::Hook<decltype(&CCharacterComponent_ApplyMonsterGeosets)> g_monster;

        /// CCharacterComponent::AllocComponent (Wow.exe 0x004F0980, cdecl, no argument): every component the client
        /// makes, a unit's, the creation screen's, a dress-up frame's, a corpse's, a mirror image's.
        using AllocComponentFn = uint8_t*(__cdecl*)();
        uint8_t* __cdecl CCharacterComponent_AllocComponent();
        wxl::Hook<AllocComponentFn> g_alloc;

        /// CGUnit_C::BuildComponentObject (Wow.exe 0x0071D010, thiscall, ret 8): a unit's component, made with
        /// AllocComponent and stored at CGUnit_C +0xB4C, from the player's appearance (`player` non-null) or else from
        /// the unit's CreatureDisplayInfoExtra row (CGUnit_C +0x96C, its id at +0x00). Its only caller is
        /// CGUnit_C::InitializeComponent (0x00730100).
        constexpr uintptr_t kBuildComponentObject = 0x0071D010;
        int32_t __fastcall CGUnit_C_BuildComponentObject(uint8_t* unit, void* edx, void* player, int32_t fromExtra);
        using BuildComponentObjectFn = decltype(&CGUnit_C_BuildComponentObject);
        wxl::Hook<BuildComponentObjectFn> g_build;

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

        /// ForcedChoices: the ids, and each one's option by ChrModel once looked up (0: not that model's).
        std::mutex g_forcedLock;
        std::vector<uint32_t> g_forced;
        std::string g_forcedText;
        std::map<std::pair<uint32_t, uint32_t>, uint32_t> g_forcedOption; // (ChrModel, choice) -> option
        std::atomic<bool> g_anyForced{false};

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
                // The address handed out again: no subject of the component it was (character/Looks.hpp), then the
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
                const auto* component = *reinterpret_cast<void* const*>(unit + 0xB4C);
                const auto* extra = *reinterpret_cast<const uint32_t* const*>(unit + 0x96C);
                if (component && extra)
                    RememberNpcExtra(component, extra[0]);
            }
            // Any unit's but the active player's: ForcedChoices leaves its look alone.
            if (built && unit)
                if (const auto* component = *reinterpret_cast<void* const*>(unit + 0xB4C);
                    component && (!player || wxl::game::world::Guid(unit) != wxl::game::world::ActivePlayerGuid()))
                {
                    std::lock_guard<std::mutex> guard(g_extrasLock);
                    g_otherUnits.insert(component);
                }
            return built;
        }

        /// CCharacterComponent::Init (Wow.exe 0x004F24D0, thiscall, ret 8; its result in al alone: `mov al, 1` at
        /// 0x004F2625, `xor al, al` at 0x004F262E): the component from its ComponentData, ready only when CharSections
        /// holds the race's base skin (ComponentValidateBase(s_chrVarArray, race, sex, 0, 0, skin)).
        bool __fastcall CCharacterComponent_Init(uint8_t* self, void* edx, const int32_t* data, uint32_t priority);
        using InitFn = decltype(&CCharacterComponent_Init);
        wxl::Hook<InitFn> g_init;

        void __cdecl CCharacterComponent_FreeComponent(uint8_t* component);
        wxl::Hook<decltype(&CCharacterComponent_FreeComponent)> g_freeComponent;
        bool g_freeSeen = false;

        /// CCharacterComponent::ValidateComponentData (Wow.exe 0x004E9D50, cdecl, static: ComponentData*, context): each
        /// of the five appearance bytes held to the race's CharSections values; a race of none has all five put to 0
        /// (its counts are 0). Its callers: the creation screen (0x004E16C6, 0x004E17C2, 0x004E2280),
        /// CGDressUpModelFrame::SetModel (0x00598B04), CGUnit_C::BuildComponentObject (0x0071D1B0) and
        /// OnReceiveMirrorImageDataFromServer (0x0073052B, context 1).
        void __cdecl CCharacterComponent_ValidateComponentData(int32_t* data, int32_t context);
        wxl::Hook<decltype(&CCharacterComponent_ValidateComponentData)> g_validate;

        /// CCharacterComponent::ReplaceHairTexture (Wow.exe 0x004EA150, thiscall, two stack arguments: a hair style,
        /// the priority): the model's hair slot (M2TEX_HAIR, 6) bound to the CharSections texture of that style and
        /// the component's hair colour. Its callers: SetHairColor (0x004EA2F0: the colour's preference set first; it
        /// does not set the component's flag 0x4, so no GeosRenderPrep follows a colour set alone) and SetBeardStyle
        /// (0x004EA590: style 1's texture when the beard has geosets and the hair's sections are not loaded; it sets
        /// 0x4, the geosets coming with the next sheet).
        void __fastcall CCharacterComponent_ReplaceHairTexture(uint8_t* self, void* edx, int32_t hairStyleId, uint32_t priority);
        wxl::Hook<decltype(&CCharacterComponent_ReplaceHairTexture)> g_replaceHairTexture;

        /// The model each live component draws (ComponentData m_model, set by Init; a component's model is its own until
        /// FreeComponent): main thread only, addresses compared, never read through.
        std::unordered_map<const void*, const void*> g_modelOf;     // component -> model
        std::unordered_map<const void*, const void*> g_componentOf; // model -> component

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

        /// The extra row an NPC component was built from, 0 for any other.
        uint32_t ExtraOf(const void* component)
        {
            std::lock_guard<std::mutex> guard(g_extrasLock);
            const auto it = g_extraOf.find(component);
            return it == g_extraOf.end() ? 0 : it->second;
        }

        /// Whether a component is one ForcedChoices may change: not built for another unit.
        bool MayForce(const void* component)
        {
            if (!g_anyForced.load(std::memory_order_relaxed))
                return false;
            std::lock_guard<std::mutex> guard(g_extrasLock);
            return !g_otherUnits.count(component) && !g_extraOf.count(component);
        }

        /// The option of a ChrModel a choice belongs to (the service's options and their choices walked once a
        /// choice and model), 0 when it is none of that model's.
        uint32_t OptionOfChoice(const WXL_AppearanceApi* api, uint32_t chrModel, uint32_t choice)
        {
            const auto key = std::make_pair(chrModel, choice);
            if (const auto it = g_forcedOption.find(key); it != g_forcedOption.end())
                return it->second;
            uint32_t found = 0;
            const uint32_t options = api->OptionCount(chrModel);
            for (uint32_t i = 0; i < options && !found; ++i)
            {
                WXL_ChrOption option{};
                if (!api->OptionAt(chrModel, i, &option))
                    continue;
                const uint32_t choices = api->ChoiceCount(option.id);
                for (uint32_t k = 0; k < choices && !found; ++k)
                {
                    WXL_ChrChoice c{};
                    if (api->ChoiceAt(option.id, k, &c) && c.id == choice)
                        found = option.id;
                }
            }
            return g_forcedOption[key] = found;
        }

        /// ForcedChoices on a look's choices (one an option): each forced choice of this ChrModel takes the place
        /// of its option's choice, or is added when the option had none. Told once a race, sex and choice.
        void ForceChoices(const WXL_AppearanceApi* api, uint32_t race, uint32_t sex, uint32_t chrModel, uint32_t* choices,
                          uint32_t& count, uint32_t capacity, Look& out)
        {
            std::lock_guard<std::mutex> guard(g_forcedLock);
            for (const uint32_t forced : g_forced)
            {
                const uint32_t option = OptionOfChoice(api, chrModel, forced);
                if (!option)
                    continue;
                uint32_t replaced = 0;
                bool placed = false;
                for (uint32_t i = 0; i < count && !placed; ++i)
                    if (choices[i] == forced)
                        placed = true, replaced = forced;
                    else if (OptionOfChoice(api, chrModel, choices[i]) == option)
                        replaced = choices[i], choices[i] = forced, placed = true;
                if (!placed && count < capacity)
                    choices[count++] = forced, placed = true;
                if (!placed)
                    continue;
                out.forced.push_back({forced, replaced == forced ? 0 : replaced});

                static std::set<std::tuple<uint32_t, uint32_t, uint32_t, uint32_t>> told;
                if (told.size() < 256 && told.insert({race, sex, forced, replaced}).second)
                {
                    const char* name = api->ChoiceName(forced);
                    const char* optionName = api->OptionName(option);
                    const char* was = replaced ? api->ChoiceName(replaced) : nullptr;
                    if (replaced == forced)
                        wxl::Log::Info("characters: forced choice {} \"{}\" (option {} \"{}\") is already the choice of race {} sex {} "
                                       "(ForcedChoices)", forced, name ? name : "", option, optionName ? optionName : "", race, sex);
                    else
                        wxl::Log::Info("characters: choice {} \"{}\" (option {} \"{}\") forced on race {} sex {}, ChrModel {}, in place of "
                                       "{} \"{}\": the active player or a character model of the interface, its requirements not checked, "
                                       "the other options' choices kept (ForcedChoices)", forced, name ? name : "", option,
                                       optionName ? optionName : "", race, sex, chrModel, replaced, was ? was : "");
                }
            }
        }

        bool ItemRecord(uint32_t id, ItemDisplay& rec) { return id && stock::GetItemDisplay(kItemDisplayInfoDb, nullptr, static_cast<int32_t>(id), &rec); }

        void Show(CM2Model* model, uint32_t first, uint32_t last, int32_t visible) { stock::SetGeometryVisible(model, nullptr, first, last, visible); }

        const WXL_AppearanceApi* g_given = nullptr;

        const WXL_AppearanceApi* Api()
        {
            if (g_given)
                return g_given;
            static const wxl::Service<wxl::Appearance> service;
            const wxl::Appearance* a = service.Get();
            const WXL_AppearanceApi* api = a ? a->Table() : nullptr;
            // The table to ResolveChoices at least; a later member is read only when the table covers it.
            return api && api->structSize >= offsetof(WXL_AppearanceApi, ResolveExtraChoices) ? api : nullptr;
        }

        /// ExtrasForCharacter: what a look names beside its recipe.
        bool HasExtras(const WXL_AppearanceApi* api)
        {
            return api->structSize >= offsetof(WXL_AppearanceApi, ExtrasForCharacter) + sizeof(void*) && api->ExtrasForCharacter;
        }

        bool HasExtraChoices(const WXL_AppearanceApi* api)
        {
            return api->structSize >= offsetof(WXL_AppearanceApi, ResolveExtraChoices) + sizeof(void*) && api->ResolveExtraChoices;
        }

        /// The race's ChrRaces row (WowClientDB<ChrRacesRec> 0x00AD3428: max id +0x0C, min id +0x10, rows by id +0x20),
        /// null when the table has none: Init's own lookup without its read of a row it lacks.
        const uint8_t* RaceRow(int32_t race)
        {
            const auto* db = reinterpret_cast<const uint8_t*>(off::g_chrRacesDB);
            const int32_t maxId = *reinterpret_cast<const int32_t*>(db + 0x0C);
            const int32_t minId = *reinterpret_cast<const int32_t*>(db + 0x10);
            const auto* const* byId = *reinterpret_cast<const uint8_t* const* const*>(db + 0x20);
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
        // does not call it), the skin sheet then the compositor's (character/SkinSheet.hpp).
        bool __fastcall CCharacterComponent_Init(uint8_t* self, void* edx, const int32_t* data, uint32_t priority)
        {
            const bool ready = g_init(self, edx, data, priority) || ((g_raceNpcs || g_raceComposed) && data && FinishPastSections(self, priority));
            if (self)
                Draws(self, Component{self}.Model());
            return ready;
        }

        // CCharacterComponent::FreeComponent, Wow.exe 0x004F16C0 (cdecl): the component forgotten before its
        // destructor releases its model; the skin sheet's own before and after (character/SkinSheet.hpp).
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
            if ((baked ? !g_raceNpcs : !g_raceComposed) || !raceRow || !model || !native::Newer(model->m_shared) || !api ||
                !api->ChrModelForRace(c.Race(), c.Sex()))
                return false;
            // A skin not baked: the compositor's sheet, from a layout of the ChrModel (else the client's refusal stands).
            if (!baked && !api->LayoutForModel(api->ChrModelForRace(c.Race(), c.Sex())))
                return false;

            uint32_t& flags = c.Flags();
            flags = (flags & ~0x45u) | 5;
            *reinterpret_cast<int32_t*>(self + 0x0C) = -1;
            *reinterpret_cast<uint32_t*>(self + 0x52C) = 0;
            // Init (0x004F24D0): a skin not baked lets the component's base texture go first.
            if (!baked)
                if (auto*& texture = *reinterpret_cast<HOBJECT__**>(self + 0x190))
                {
                    stock::HandleClose(texture);
                    texture = nullptr;
                }
            if (*reinterpret_cast<const uint32_t*>(self + 0x3C) & 2)
                *reinterpret_cast<uint32_t*>(self + 0x14) = *reinterpret_cast<const uint32_t*>(off::CCharacterComponent::s_gxFormatHigh);
            // ChrRacesRec m_flags (+0x04) bit 2: the component's flag 0x10.
            flags = (flags & ~0x10u) | ((*reinterpret_cast<const uint32_t*>(raceRow + 4) & 2) ? 0x10u : 0u);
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

    namespace
    {

        /// A look's elements by target, and which of them nothing draws yet: " | elements: ..." (a line saying they are
        /// not known without ExtrasForCharacter).
        std::string ElementsText(const Look& look)
        {
            if (!look.extras)
                return " | elements by target not known (no ExtrasForCharacter)";
            const uint32_t* n = look.elements;
            uint32_t other = 0;
            for (uint32_t kind : {WXL_ELEMENT_DISPLAY_INFO, WXL_ELEMENT_VOICE, WXL_ELEMENT_ANIM_KIT, WXL_ELEMENT_PARTICLE_COLOR,
                                  WXL_ELEMENT_GEO_COMPONENT_LINK})
                other += n[kind];
            std::string text = " | elements: " + std::to_string(n[WXL_ELEMENT_GEOSET]) + " geoset, " +
                               std::to_string(n[WXL_ELEMENT_MATERIAL]) + " material, " + std::to_string(n[WXL_ELEMENT_BONE_SET]) +
                               " bone set, " + std::to_string(n[WXL_ELEMENT_SKINNED_MODEL]) + " skinned model, " +
                               std::to_string(n[WXL_ELEMENT_ITEM_GEO_MODIFY]) + " item geoset change, " +
                               std::to_string(n[WXL_ELEMENT_COND_MODEL]) + " conditional model, " + std::to_string(other) + " other";
            // What no code draws: said so the log tells what a look loses.
            std::string lost;
            const auto lose = [&](uint32_t count, const char* what) {
                if (count)
                    lost += (lost.empty() ? "" : ", ") + std::to_string(count) + " " + what;
            };
            if (!face::On())
                lose(n[WXL_ELEMENT_BONE_SET], "bone set (RetailFaceBones off)");
            if (!skinned::On())
                lose(n[WXL_ELEMENT_SKINNED_MODEL], "skinned model (RetailSkinnedModels off)");
            // The cloak's changes are applied; a change of another group is asked nowhere.
            uint32_t unasked = 0;
            for (const WXL_ItemGeoModify& change : look.itemGeoModifies)
                unasked += !g_itemGeosets || change.geosetType != kCloakGroup;
            lose(unasked, g_itemGeosets ? "item geoset change of a group other than the cloak's"
                                        : "item geoset change (RetailItemGeosetChanges off)");
            if (!g_condModels)
                lose(n[WXL_ELEMENT_COND_MODEL], "conditional model (RetailConditionalModels off)");
            lose(other, "other");
            lose(look.missingRows, "of a row the set lacks");
            text += lost.empty() ? "; none ignored" : "; ignored (not drawn): " + lost;
            return text;
        }

        /// Logs a look once per character kind (race, sex, class, bytes): what the client's bytes became.
        void Tell(const char* where, uint32_t race, uint32_t sex, uint32_t classId, const LegacyBytes* bytes, const Look& look)
        {
            static std::mutex lock;
            static std::set<std::tuple<uint32_t, uint32_t, uint32_t, uint64_t>> told;
            uint64_t key = look.named ? (uint64_t{look.extra} | 2ull << 40) : bytes ? (uint64_t{bytes->skin} | uint64_t{bytes->face} << 8 | uint64_t{bytes->hairStyle} << 16 |
                                          uint64_t{bytes->hairColor} << 24 | uint64_t{bytes->facialHair} << 32 | 1ull << 40)
                                       : 0;
            // A look ForcedChoices changed is another kind: told again, its forced choices in its list.
            for (const Look::Forced& f : look.forced)
                key ^= (uint64_t{f.choice} * 0x9E3779B97F4A7C15ull) | 4ull << 40;
            std::lock_guard<std::mutex> guard(lock);
            // A look of a list: told apart, on its own count (a panel sets many).
            if (!look.given.empty())
            {
                static std::set<std::tuple<uint64_t, uint32_t>> listed;
                if (listed.size() >= 96 || !listed.insert({look.subject, look.revision}).second)
                    return;
            }
            else if (told.size() >= 256 || !told.insert({race, sex, classId, key}).second)
                return;
            std::string choices, shown;
            for (uint32_t c : look.choices)
                choices += (choices.empty() ? "" : " ") + std::to_string(c);
            for (uint16_t g : look.shown)
                shown += (shown.empty() ? "" : " ") + std::to_string(g);
            if (!look.given.empty())
            {
                uint32_t kept = 0;
                for (const WXL_GivenChoice& g : look.given)
                    kept += g.fate == WXL_GIVEN_KEPT;
                wxl::Log::Info("characters: {} race {} sex {} class {}: ChrModel {}, {} of the {} choice(s) set for {} (revision {}, "
                               "wxl.character-look) kept, the other options from bytes skin {} face {} hair {} colour {} facial {} -> "
                               "choices {}; geosets shown {}, {} governed{}", where, race, sex, classId, look.chrModel, kept,
                               look.given.size(), look.subject ? "its player" : "the creation screen's character", look.revision,
                               bytes ? bytes->skin : 0, bytes ? bytes->face : 0, bytes ? bytes->hairStyle : 0,
                               bytes ? bytes->hairColor : 0, bytes ? bytes->facialHair : 0, choices.c_str(), shown.c_str(),
                               look.governed.size(), ElementsText(look).c_str());
            }
            else if (look.extra && look.named)
                wxl::Log::Info("characters: {} race {} sex {} class {}: ChrModel {}, extra {} names {} choice(s) "
                               "(CreatureDisplayInfoOption, RetailNpcLooks) -> choices {}; geosets shown {}, {} governed{}", where, race, sex,
                               classId, look.chrModel, look.extra, look.named, choices.c_str(), shown.c_str(), look.governed.size(),
                               ElementsText(look).c_str());
            else if (bytes)
                wxl::Log::Info("characters: {} race {} sex {} class {}: ChrModel {}, bytes skin {} face {} hair {} colour {} facial {} -> "
                               "choices {}; geosets shown {}, {} governed (RetailCharacters){}", where, race, sex, classId, look.chrModel,
                               bytes->skin, bytes->face, bytes->hairStyle, bytes->hairColor, bytes->facialHair, choices.c_str(),
                               shown.c_str(), look.governed.size(), ElementsText(look).c_str());
            else
                wxl::Log::Info("characters: {} race {} sex {}: ChrModel {}, no appearance bytes -> each option's first choice {}; "
                               "geosets shown {}, {} governed (RetailCharacters){}", where, race, sex, look.chrModel, choices.c_str(),
                               shown.c_str(), look.governed.size(), ElementsText(look).c_str());
        }

        /// The skin sheet: the slot the client's component composes (M2 texture type 1, TEX_COMPONENT_SKIN).
        constexpr uint32_t kSkinSheet = 1;

        /// Logs a slot once per ChrModel, slot and material: the file bound, or why none.
        void TellSlot(uint32_t chrModel, uint32_t slot, uint32_t layers, uint32_t material, const char* name)
        {
            static std::mutex lock;
            static std::set<std::tuple<uint32_t, uint32_t, uint32_t>> told;
            std::lock_guard<std::mutex> guard(lock);
            if (told.size() >= 512 || !told.insert({chrModel, slot, material}).second)
                return;
            if (!name)
                wxl::Log::Warn("characters: ChrModel {} texture slot {}: material {} names no file (wxl.fdid): left as it is", chrModel, slot, material);
            else if (layers > 1)
                wxl::Log::Warn("characters: ChrModel {} texture slot {}: {} layers to compose, the first bound ({}, material {}) until the "
                               "composition", chrModel, slot, layers, name, material);
            else
                wxl::Log::Info("characters: ChrModel {} texture slot {}: {} (material {})", chrModel, slot, name, material);
        }

        /// The groups HelmetGeosetVisData's seven columns hide (CCharacterComponent::AddHelm, Wow.exe 0x004EF0D0: hair,
        /// beard, sideburns, moustache, ears, facial jewelry, eye effects).
        constexpr uint32_t kHelmGroups[7] = {0, 1, 2, 3, 7, 16, 17};

        /// The helmet's hidden groups on a retail model, by the client's own table for the item (HelmetGeosetVisData by
        /// ItemDisplayInfo.m_helmetGeosetVisID[sex], a race's bit): the whole group hidden, geoset 0 kept. Retail reads
        /// HelmetGeosetData (any group, by race), which the deployment does not hold: this deviates, the seven groups only.
        void HideUnderHelm(CM2Model* model, const Component& c)
        {
            ItemDisplay rec;
            if (!ItemRecord(c.Item(kHead), rec))
                return;
            const uint32_t vis = rec.HelmVis(c.Sex());
            const int32_t maxId = *reinterpret_cast<const int32_t*>(kHelmetGeosetVisDb + 0x0C);
            const int32_t minId = *reinterpret_cast<const int32_t*>(kHelmetGeosetVisDb + 0x10);
            const auto* const* byId = *reinterpret_cast<const uint32_t* const* const*>(kHelmetGeosetVisDb + 0x20);
            if (!vis || !byId || static_cast<int32_t>(vis) < minId || static_cast<int32_t>(vis) > maxId)
                return;
            const uint32_t* row = byId[static_cast<int32_t>(vis) - minId];
            if (!row)
                return;
            const uint32_t race = 1u << c.Race();
            for (uint32_t k = 0; k < 7; ++k)
                if (row[1 + k] & race)
                    Show(model, kHelmGroups[k] ? kHelmGroups[k] * 100 + 1 : 1, kHelmGroups[k] * 100 + 99, 0);
        }

        /// The item groups past 2000 (the documented meaning of ItemDisplayInfo's geoset group field, 8.3: 20 feet,
        /// 21 head, 22 torso, 23 hands, 26 shoulders, 27 helm, 28 chest), each shown at its default x01.
        constexpr uint32_t kItemGroupsPast2000[] = {20, 21, 22, 23, 26, 27, 28};

        /// A chunked character model drawn with the client's geosets (its race and sex of no ChrModel: a race not
        /// exported) past what they decide: the item groups at x01 and, with RetailHdFallbackHideCustom, every other
        /// geoset past 2000 hidden (the customization groups: no recipe says which shows). Without it, a retail
        /// model shows every geoset of those groups at once (every earring and necklace). True when applied.
        bool FallbackPastStock(CM2Model* model, const Component& c)
        {
            if (!g_on || !g_hdFallback || !model || !native::Newer(model->m_shared))
                return false;
            if (g_hideCustom)
                Show(model, 2001, 0xFFFF, 0);
            else
                for (uint32_t group : kItemGroupsPast2000)
                    Show(model, group * 100, group * 100 + 99, 0);
            for (uint32_t group : kItemGroupsPast2000)
                Show(model, group * 100 + 1, group * 100 + 1, 1);

            static std::mutex lock;
            static std::set<std::pair<uint32_t, uint32_t>> told;
            std::lock_guard<std::mutex> guard(lock);
            if (told.size() < 64 && told.insert({c.Race(), c.Sex()}).second)
                wxl::Log::Info("characters: race {} sex {} on a chunked model of no ChrModel (wxl.appearance has none for it): the client's "
                               "geosets below 2000, the item groups 20 to 23 and 26 to 28 at x01 (ItemDisplayInfo){} (RetailHdFallback{})",
                               c.Race(), c.Sex(),
                               g_hideCustom ? ", every other geoset past 2000 hidden (no recipe says which shows)" : ", the other geosets past 2000 left shown",
                               g_hideCustom ? ", RetailHdFallbackHideCustom" : "");
            return true;
        }

        /// Whether a component draws a retail ChrModel, its look built when it does (logged once a kind when `tell`).
        bool RetailLookOf(const Component& c, bool eyeGlow, Look& look, bool tell = true)
        {
            CM2Model* model = c.Model();
            if (!g_on || !model || !native::Newer(model->m_shared))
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
            return faceRec && (*reinterpret_cast<const uint32_t*>(faceRec + 0x1C) & 0x4);
        }
    }

    namespace
    {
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

    void UseAppearance(const WXL_AppearanceApi* table) { g_given = table; }

    const WXL_AppearanceApi* AppearanceTable() { return Api(); }
    uint32_t ForcedGeneration() { return g_forcedGeneration.load(std::memory_order_relaxed); }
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

    uint32_t OptionOf(uint32_t chrModel, uint32_t choice)
    {
        const WXL_AppearanceApi* api = Api();
        if (!api || !chrModel || !choice)
            return 0;
        std::lock_guard<std::mutex> guard(g_forcedLock);
        return OptionOfChoice(api, chrModel, choice);
    }

    void Configure(bool on, bool textures, bool creatures)
    {
        g_on = on;
        g_textures = textures;
        g_creatures = creatures;
    }
    bool On() { return g_on; }

    void RememberNpcExtra(const void* component, uint32_t extraId)
    {
        std::lock_guard<std::mutex> guard(g_extrasLock);
        if (extraId)
            g_extraOf[component] = extraId;
        else
            g_extraOf.erase(component);
    }

    void ConfigureRaces(bool raceNpcs) { g_raceNpcs = raceNpcs; }

    bool FreeSeen() { return g_freeSeen; }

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
    void ConfigureItemGeosets(bool on) { g_itemGeosets = on; }
    void ConfigureConditionalModels(bool on) { g_condModels = on; }

    uint32_t ConditionalModel(uint32_t race, uint32_t sex, bool forced)
    {
        if (!g_on || !g_condModels || race >= 64 || sex > 1)
            return 0;
        // The model + 1 (0: not asked yet), and the ForcedChoices generation it was asked at. Main thread.
        static uint32_t kept[64][2][2] = {};
        static uint32_t generation[64][2][2] = {};
        const uint32_t now = g_forcedGeneration.load(std::memory_order_relaxed);
        uint32_t& slot = kept[race][sex][forced];
        if (slot && generation[race][sex][forced] == now)
            return slot - 1;
        if (!Api())
            return 0; // the service not up yet: asked again
        Look look;
        const uint32_t model = BuildLook(race, sex, 0, nullptr, look, 0, forced) ? look.condModel : 0;
        slot = model + 1;
        generation[race][sex][forced] = now;
        return model;
    }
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

    void SetForcedChoices(const char* text)
    {
        std::lock_guard<std::mutex> guard(g_forcedLock);
        const std::string now(text ? text : "");
        if (now == g_forcedText)
            return;
        g_forcedText = now;
        g_forcedGeneration.fetch_add(1, std::memory_order_relaxed);
        g_forced.clear();
        for (size_t at = 0; at < now.size();)
        {
            if (now[at] < '0' || now[at] > '9')
            {
                ++at;
                continue;
            }
            uint64_t id = 0;
            for (; at < now.size() && now[at] >= '0' && now[at] <= '9'; ++at)
                id = id < 0xFFFFFFFFull ? id * 10 + uint64_t(now[at] - '0') : id;
            if (id && id <= 0xFFFFFFFFull && g_forced.size() < 32 &&
                std::find(g_forced.begin(), g_forced.end(), static_cast<uint32_t>(id)) == g_forced.end())
                g_forced.push_back(static_cast<uint32_t>(id));
        }
        g_anyForced.store(!g_forced.empty(), std::memory_order_relaxed);
        if (g_forced.empty())
        {
            if (!now.empty())
                wxl::Log::Warn("characters: ForcedChoices \"{}\" names no choice id: nothing forced", now.c_str());
            return;
        }
        std::string ids;
        for (uint32_t id : g_forced)
            ids += (ids.empty() ? "" : " ") + std::to_string(id);
        wxl::Log::Info("characters: ForcedChoices: the choices {} are forced on the active player and the interface's character "
                       "models (selection, creation, paper doll, dress-up) whose ChrModel has their option, from each one's next "
                       "geosets (an item put on or taken off, a new login); no other unit's look changes", ids.c_str());
    }

    namespace
    {
        /// ResolveGivenChoices: a character's own list.
        bool HasGiven(const WXL_AppearanceApi* api)
        {
            return api->structSize >= offsetof(WXL_AppearanceApi, ResolveGivenChoices) + sizeof(void*) && api->ResolveGivenChoices;
        }
    }

    bool BuildLook(uint32_t race, uint32_t sex, uint32_t classId, const LegacyBytes* bytes, Look& out, uint32_t extraId, bool force,
                   const looks::Given* given)
    {
        const WXL_AppearanceApi* api = Api();
        if (!api)
            return false;
        out = Look{};
        out.chrModel = api->ChrModelForRace(race, sex);
        if (!out.chrModel)
            return false;
        uint8_t raw[5] = {};
        if (bytes)
            raw[0] = bytes->skin, raw[1] = bytes->face, raw[2] = bytes->hairStyle, raw[3] = bytes->hairColor, raw[4] = bytes->facialHair;
        uint32_t choices[64];
        // An NPC's extra row naming its look (CreatureDisplayInfoOption): its choices as they are, before the bytes.
        uint32_t n = 0;
        if (extraId && HasExtraChoices(api))
            if ((n = api->ResolveExtraChoices(extraId, race, sex, classId, choices, 64, &out.named)) != 0)
                out.extra = extraId;
        // The character's own list (wxl.character-look): its kept entries stand for their options, the others come
        // from the bytes as below. Without ResolveGivenChoices the list is not used (said once).
        if (given && !out.extra)
        {
            out.hasSubject = true;
            out.subject = given->subject;
            out.revision = given->revision;
            if (given->choices && !given->choices->empty())
            {
                for (const WXL_LookChoice& c : *given->choices)
                    out.given.push_back({c.optionId, c.choiceId, 255u, 0u});
                if (HasGiven(api))
                    n = api->ResolveGivenChoices(race, sex, classId, bytes ? raw : nullptr, out.given.data(),
                                                 static_cast<uint32_t>(out.given.size()), choices, 64);
                else
                {
                    static bool told = false;
                    if (!told)
                        wxl::Log::Warn("characters: wxl.appearance has no ResolveGivenChoices: the lists set through "
                                       "wxl.character-look are kept and not drawn");
                    told = true;
                }
            }
        }
        if (!n)
            n = api->ResolveChoices(race, sex, classId, bytes ? raw : nullptr, nullptr, 0, choices, 64);
        if (force && !out.extra && g_anyForced.load(std::memory_order_relaxed))
            ForceChoices(api, race, sex, out.chrModel, choices, n, 64, out);
        out.choices.assign(choices, choices + n);
        WXL_Recipe recipe{};
        if (!api->BuildForCharacter(race, sex, choices, n, &recipe))
            return false;
        out.shown.assign(recipe.geosets, recipe.geosets + recipe.geosetCount);
        out.governed.assign(recipe.governedGeosets, recipe.governedGeosets + recipe.governedCount);
        out.layers.assign(recipe.layers, recipe.layers + recipe.layerCount);
        out.attached.assign(recipe.attached, recipe.attached + recipe.attachedCount);
        // What the same choices name beside the recipe: the faces' bone sets, and the counts the log tells.
        WXL_LookExtras extras{};
        if (HasExtras(api) && api->ExtrasForCharacter(race, sex, choices, n, &extras, sizeof(extras)))
        {
            out.extras = true;
            std::copy(std::begin(extras.elements), std::end(extras.elements), std::begin(out.elements));
            out.missingRows = extras.missingRows;
            out.boneSets.assign(extras.boneSets, extras.boneSets + extras.boneSetCount);
            out.itemGeoModifies.assign(extras.itemGeoModifies, extras.itemGeoModifies + extras.itemGeoModifyCount);
            out.condModel = extras.condModelCreatureModelDataId;
            out.condModelFile = extras.condModelFileDataId;
        }
        return true;
    }

    namespace
    {
        constexpr uint32_t kEarGroup = 7;      // CHARGEOSET_EAR
        constexpr uint32_t kDefaultEars = 702; // ComponentData::InitGeosetDefaults (0x004DFDA0): m_geosets[7] = 702
    }

    void ShowLook(CM2Model* model, const Look& look)
    {
        // The defaults of a group no option of the recipe decides: geoset 0, every x01, every 32xx; not 17xx nor 35xx.
        // Not confirmed: the retail client's own rule; the eye effects and earrings start hidden, their options show
        // them.
        // The ears (group 7) at 702: the client's own default (ComponentData::InitGeosetDefaults, Wow.exe 0x004DFDA0:
        // m_geosets[7] = 0x2BE, every other group of 1 to 18 its x01), the retail models' ears (trolls, tauren, human
        // and orc women: 702 alone in group 7; 701 where present, the helmet's).
        Show(model, 0, 0, 1);
        for (uint32_t group = 1; group < 100; ++group)
        {
            if (group == 17 || group == 35)
                continue;
            if (group == 32)
                Show(model, 3200, 3299, 1);
            else if (group == kEarGroup)
                Show(model, kDefaultEars, kDefaultEars, 1);
            else
                Show(model, group * 100 + 1, group * 100 + 1, 1);
        }
        for (uint16_t id : look.governed)
            if (id)
                Show(model, id, id, 0);
        // A geoset a choice shows sets its group (ChrCustomizationGeoset: GeosetType, GeosetID): the group's other
        // geosets are hidden, its default x01 too, as a creature display's geoset data does (the group
        // hidden, then the geoset shown). An undead man's jaw is group 1:
        // his model holds 101 to 104, his Jaw Features choices name 100, 102, 103 or 104 and none names 101, which
        // stayed shown beside the chosen one (two jaws). Group 0 keeps geoset 0 (the body). Not confirmed beyond that
        // case: the retail client's own rule.
        // Group 32 is left as it is (every 32xx shown, as the defaults above have it: a human's Face Shape choice shows
        // 3202 to 3204 beside the model's small 3201, the state looked at and found right).
        if (g_geosetGroups)
            for (uint16_t id : look.shown)
            {
                const uint32_t group = id / 100;
                if (group != 32)
                    Show(model, group ? group * 100 : 1, group * 100 + 99, 0);
            }
        for (uint16_t id : look.shown)
            Show(model, id, id, 1);
    }

    void BindLookTextures(CM2Model* model, const Look& look)
    {
        if (!model || !g_textures)
            return;
        // The slots in the order of their first layer (the recipe's layers come sorted by Layer).
        std::vector<uint32_t> slots;
        for (const WXL_TextureLayer& layer : look.layers)
            if (layer.textureType != kSkinSheet && std::find(slots.begin(), slots.end(), layer.textureType) == slots.end())
                slots.push_back(layer.textureType);
        for (uint32_t slot : slots)
        {
            const WXL_TextureLayer* first = nullptr;
            std::vector<const WXL_TextureLayer*> layers;
            for (const WXL_TextureLayer& layer : look.layers)
                if (layer.textureType == slot)
                    first = first ? first : &layer, layers.push_back(&layer);
            const uint32_t count = static_cast<uint32_t>(layers.size());
            // A slot of several layers (the eye colour under the Eyesight option's blind eye): its layers composed into
            // one texture (RetailSlotLayers), the cache's own; else its first layer alone, as before.
            if (count > 1)
                if (void* composed = ::wxl_modern_m2::character::slots::Composed(look.chrModel, slot, layers))
                {
                    stock::ReplaceTexture(model, nullptr, slot, static_cast<CTexture*>(composed));
                    continue;
                }
            // TextureFileData's file of the material (usage 0: every goblin row), as wxl.fdid names it.
            const char* name = bind::MaterialTexture(first->materialResourceId);
            if (!name || !*name)
            {
                TellSlot(look.chrModel, slot, count, first->materialResourceId, nullptr);
                continue;
            }
            // As the client makes a model's texture (CM2Shared::Initialize): linear, mipmapped, wrapped.
            CGxTexFlags flags;
            stock::CGxTexFlags_ctor(&flags, nullptr, GxTex_Linear, 0, 0, 0, 0, 0, 1, 0, 0, 0);
            flags.m_filter = GxTex_LinearMipLinear;
            flags.m_wrapU = 1;
            flags.m_wrapV = 1;
            if (CTexture* texture = stock::TextureCreate(name, flags, &stock::GetGlobalStatusObj(), 0))
            {
                stock::ReplaceTexture(model, nullptr, slot, texture);
                stock::HandleClose(reinterpret_cast<HOBJECT__*>(texture));
            }
            TellSlot(look.chrModel, slot, count, first->materialResourceId, name);
        }
    }

    bool ShowCreatureGeosets(CM2Model* model, uint32_t displayId)
    {
        const WXL_AppearanceApi* api = Api();
        WXL_Recipe recipe{};
        if (!api || !api->BuildForCreature || !api->BuildForCreature(displayId, &recipe) || !recipe.geosetCount)
            return false;
        Show(model, 1, 899, 0);
        for (uint32_t i = 0; i < recipe.geosetCount; ++i)
        {
            const uint32_t group = recipe.geosets[i] / 100 * 100;
            Show(model, group, group + 99, 0);
            Show(model, recipe.geosets[i], recipe.geosets[i], 1);
        }
        static std::mutex lock;
        static std::set<uint32_t> told;
        std::lock_guard<std::mutex> guard(lock);
        if (told.size() < 256 && told.insert(displayId).second)
        {
            std::string shown;
            for (uint32_t i = 0; i < recipe.geosetCount; ++i)
                shown += (shown.empty() ? "" : " ") + std::to_string(recipe.geosets[i]);
            wxl::Log::Info("creatures: display {}: geosets {} (CreatureDisplayInfoGeosetData, RetailCreatureGeosets)", displayId, shown.c_str());
        }
        return true;
    }

    namespace
    {
        /// The value an item's geoset is shown at in a look: its change for the group and value (ChrCustItemGeoModify:
        /// GeosetType, Original, Override, the geoset's value within its group), else the value itself. Told once a
        /// ChrModel and change.
        uint32_t ItemGeosetValue(const Look* look, uint32_t group, uint32_t value)
        {
            if (!look || !g_itemGeosets)
                return value;
            for (const WXL_ItemGeoModify& change : look->itemGeoModifies)
            {
                if (change.geosetType != group || change.original != value)
                    continue;
                static std::mutex lock;
                static std::set<std::tuple<uint32_t, uint32_t, uint32_t>> told;
                std::lock_guard<std::mutex> guard(lock);
                if (told.size() < 256 && told.insert({look->chrModel, group, value}).second)
                    wxl::Log::Info("characters: ChrModel {}: an item's geoset {} shown as {} (ChrCustItemGeoModify of the look's "
                                   "choices, RetailItemGeosetChanges)", look->chrModel, group * 100 + value,
                                   group * 100 + change.replacement);
                return change.replacement;
            }
            return value;
        }
    }

    bool ShowItemGeoset(CM2Model* model, uint32_t first, uint32_t last, uint32_t geoset)
    {
        // The skin's ids once it is read (CM2Shared::Initialize clears m_skinData; the client's SetGeometryVisible
        // keeps its call for later until the model is loaded): a newer skin's ids are their 16 low bits.
        const CM2Shared* shared = model ? model->m_shared : nullptr;
        const M2SkinProfile* skin = shared ? shared->m_skinData : nullptr;
        std::vector<uint32_t> ids;
        if (skin)
        {
            const auto* sections = reinterpret_cast<const M2SkinSection*>(static_cast<uintptr_t>(skin->m_skinSections.m_offset));
            const uint32_t mask = native::Newer(shared) ? 0xFFFFu : 0xFFFFFFFFu;
            ids.reserve(skin->m_skinSections.m_count);
            for (uint32_t i = 0; i < skin->m_skinSections.m_count; ++i)
                ids.push_back(sections[i].m_skinSectionId & mask);
        }
        if (items::ItemGeosetTakesGroup(geoset, ids.data(), ids.size(), skin != nullptr))
        {
            Show(model, first, last, 0);
            Show(model, geoset, geoset, 1);
            return true;
        }
        static std::mutex lock;
        static std::set<std::pair<const void*, uint32_t>> told;
        std::lock_guard<std::mutex> guard(lock);
        if (told.size() < 256 && told.insert({shared, geoset}).second)
            wxl::Log::Info("items: geoset {} an item asks is not in {}: its group ({} to {}) left as the look set it (not confirmed: "
                           "the retail client's rule is not read; a retail mechagnome's heavy belt)",
                           geoset, shared->m_fileName, first, last);
        return false;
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

        if (g_on && model && display && !display[3] && native::Newer(model->m_shared)) {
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
        if (g_creatures && model && display && !data && native::Newer(model->m_shared) && ShowCreatureGeosets(model, display[0])) {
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
