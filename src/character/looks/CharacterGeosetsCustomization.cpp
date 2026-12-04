// SPDX-License-Identifier: GPL-3.0-or-later
// The customization geosets of the retail character models: a look built from a race, a sex and their choices, the
// geosets it shows, ForcedChoices and the creature displays (CharacterGeosets.hpp).

#include "character/looks/CharacterGeosets.hpp"

#include "character/looks/CharacterGeosetsInternal.hpp"
#include "character/looks/FaceBones.hpp"
#include "character/looks/Looks.hpp"
#include "character/looks/SkinnedModels.hpp"

#include "wxl/Appearance.hpp"
#include "wxl/Log.hpp"

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace wxl_modern_m2::character
{
    using namespace wxl_modern_m2::client;
    using namespace detail;

    namespace detail
    {
        std::atomic<bool> g_anyForced{false};
    }

    namespace
    {
        /// Bumped at each change of ForcedChoices: what was kept from the forced look is asked again.
        std::atomic<uint32_t> g_forcedGeneration{1};

        /// ForcedChoices: the ids, and each one's option by ChrModel once looked up (0: not that model's).
        std::mutex g_forcedLock;
        std::vector<uint32_t> g_forced;
        std::string g_forcedText;
        std::map<std::pair<uint32_t, uint32_t>, uint32_t> g_forcedOption; // (ChrModel, choice) -> option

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

        const WXL_AppearanceApi* g_given = nullptr;

        /// ExtrasForCharacter: what a look names beside its recipe.
        bool HasExtras(const WXL_AppearanceApi* api)
        {
            return api->structSize >= offsetof(WXL_AppearanceApi, ExtrasForCharacter) + sizeof(void*) && api->ExtrasForCharacter;
        }

        bool HasExtraChoices(const WXL_AppearanceApi* api)
        {
            return api->structSize >= offsetof(WXL_AppearanceApi, ResolveExtraChoices) + sizeof(void*) && api->ResolveExtraChoices;
        }

        /// ResolveGivenChoices: a character's own list.
        bool HasGiven(const WXL_AppearanceApi* api)
        {
            return api->structSize >= offsetof(WXL_AppearanceApi, ResolveGivenChoices) + sizeof(void*) && api->ResolveGivenChoices;
        }

        constexpr uint32_t kEarGroup = 7;      // CHARGEOSET_EAR
        constexpr uint32_t kDefaultEars = 702; // ComponentData::InitGeosetDefaults (0x004DFDA0): m_geosets[7] = 702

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
    }

    namespace detail
    {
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
    }

    void UseAppearance(const WXL_AppearanceApi* table) { g_given = table; }

    const WXL_AppearanceApi* AppearanceTable() { return Api(); }
    uint32_t ForcedGeneration() { return g_forcedGeneration.load(std::memory_order_relaxed); }

    uint32_t OptionOf(uint32_t chrModel, uint32_t choice)
    {
        const WXL_AppearanceApi* api = Api();
        if (!api || !chrModel || !choice)
            return 0;
        std::lock_guard<std::mutex> guard(g_forcedLock);
        return OptionOfChoice(api, chrModel, choice);
    }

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
}
