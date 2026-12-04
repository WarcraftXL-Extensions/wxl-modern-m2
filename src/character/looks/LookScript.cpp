// SPDX-License-Identifier: GPL-3.0-or-later
// LookScript: a developer's script functions over the "wxl.character-look" service (character/looks/Looks.hpp), to set a
// list on a character and read what is drawn without another module:
//
//   WXL_SetCharacterLook(choices [, unit])   -> revision, kept, leftOut
//   WXL_ClearCharacterLook([unit])           -> revision
//   WXL_GetCharacterLook([unit])             -> shown, state, revision, shownRevision
//   WXL_ListCharacterLook([unit])            -> options (each option of the character's ChrModel and its choices,
//                                               written to the log)
//
// `choices`: ChrCustomizationChoice ids separated by spaces or commas ("6528", "439 6528"), each alone or as
// option:choice. `unit`: nothing for the active player in the world and the creation screen's character on a glue
// screen; "target" for the targeted player; "selected" for the selection screen's selected character; "creation" for
// the creation screen's. `shown`: the look drawn, "option:choice option:choice ...". `state`: the WXL_LOOK_STATE_*
// flags by name ("set character retail ready").

#include "character/looks/LookScript.hpp"

#include "character/looks/CharacterGeosets.hpp"
#include "character/looks/Looks.hpp"

#include "wxl/Log.hpp"
#include "wxl/game/World.hpp"
#include "wxl/offsets/CCharacterSelection.hpp"

#include <cstring>
#include <string>
#include <vector>

namespace wxl_modern_m2::character::looks
{
    namespace
    {
        namespace off = ::wxl::offsets;

        const WXL_LuaApi* g_lua = nullptr;
        constexpr uint32_t kTypePlayer = 0x10;

        /// The subject a script names; false when it names none (no target, no selected character).
        bool SubjectOf(void* state, int index, uint64_t& subject)
        {
            const char* unit = g_lua->ArgCount(state) >= index ? g_lua->ToString(state, index) : nullptr;
            const uint64_t active = wxl::game::world::ActivePlayerGuid();
            if (!unit || !*unit)
            {
                subject = active ? active : WXL_LOOK_SUBJECT_CREATION;
                return true;
            }
            if (!std::strcmp(unit, "creation"))
            {
                subject = WXL_LOOK_SUBJECT_CREATION;
                return true;
            }
            if (!std::strcmp(unit, "player"))
            {
                subject = active;
                return active != 0;
            }
            if (!std::strcmp(unit, "target"))
            {
                subject = active ? wxl::game::world::TargetGuid() : 0;
                return subject && wxl::game::world::ResolveObject(subject, kTypePlayer);
            }
            if (!std::strcmp(unit, "selected"))
            {
                // CCharacterSelection::s_selectionIndex and s_characterList (count +0x04, rows of 0x198 bytes +0x08).
                const int32_t i = *reinterpret_cast<const int32_t*>(off::CCharacterSelection::s_selectionIndex);
                const uint32_t count = *reinterpret_cast<const uint32_t*>(off::CCharacterSelection::s_characterList + 0x04);
                if (i < 0 || static_cast<uint32_t>(i) >= count)
                    return false;
                subject = *reinterpret_cast<const uint64_t*>(
                    *reinterpret_cast<const uint8_t* const*>(off::CCharacterSelection::s_characterList + 0x08) + size_t(i) * 0x198);
                return subject != 0;
            }
            return false;
        }

        /// "439 6528", "815:9158, 439": numbers, each alone (a choice) or as option:choice.
        std::vector<WXL_LookChoice> Parse(const char* text)
        {
            std::vector<WXL_LookChoice> out;
            const std::string s(text ? text : "");
            for (size_t at = 0; at < s.size() && out.size() <= WXL_LOOK_MAX_CHOICES;)
            {
                if (s[at] < '0' || s[at] > '9')
                {
                    ++at;
                    continue;
                }
                uint64_t first = 0, second = 0;
                bool pair = false;
                for (; at < s.size() && s[at] >= '0' && s[at] <= '9'; ++at)
                    first = first < 0xFFFFFFFFull ? first * 10 + uint64_t(s[at] - '0') : first;
                if (at + 1 < s.size() && s[at] == ':' && s[at + 1] >= '0' && s[at + 1] <= '9')
                {
                    pair = true;
                    for (++at; at < s.size() && s[at] >= '0' && s[at] <= '9'; ++at)
                        second = second < 0xFFFFFFFFull ? second * 10 + uint64_t(s[at] - '0') : second;
                }
                if (first > 0xFFFFFFFFull || second > 0xFFFFFFFFull)
                    continue;
                out.push_back(pair ? WXL_LookChoice{static_cast<uint32_t>(first), static_cast<uint32_t>(second)}
                                   : WXL_LookChoice{0, static_cast<uint32_t>(first)});
            }
            return out;
        }

        int __cdecl Script_Set(void* state)
        {
            uint64_t subject = 0;
            if (!SubjectOf(state, 2, subject))
                return 0;
            const std::vector<WXL_LookChoice> choices = Parse(g_lua->ToString(state, 1));
            const WXL_CharacterLookApi* api = Table();
            const uint32_t revision = api->Set(subject, choices.data(), static_cast<uint32_t>(choices.size()), "a script (WXL_SetCharacterLook)");
            WXL_LookState s{};
            api->GetState(subject, &s, sizeof s);
            g_lua->PushNumber(state, revision);
            g_lua->PushNumber(state, s.keptCount);
            g_lua->PushNumber(state, s.setCount - s.keptCount);
            return 3;
        }

        int __cdecl Script_Clear(void* state)
        {
            uint64_t subject = 0;
            if (!SubjectOf(state, 1, subject))
                return 0;
            g_lua->PushNumber(state, Table()->Clear(subject, "a script (WXL_ClearCharacterLook)"));
            return 1;
        }

        int __cdecl Script_Get(void* state)
        {
            uint64_t subject = 0;
            if (!SubjectOf(state, 1, subject))
                return 0;
            const WXL_CharacterLookApi* api = Table();
            WXL_LookChoice shown[WXL_LOOK_MAX_CHOICES];
            const uint32_t n = api->GetShown(subject, shown, WXL_LOOK_MAX_CHOICES);
            std::string text;
            for (uint32_t i = 0; i < n && i < WXL_LOOK_MAX_CHOICES; ++i)
                text += (text.empty() ? "" : " ") + std::to_string(shown[i].optionId) + ":" + std::to_string(shown[i].choiceId);
            WXL_LookState s{};
            api->GetState(subject, &s, sizeof s);
            std::string flags;
            const auto flag = [&](uint32_t bit, const char* name) {
                if (s.flags & bit)
                    flags += (flags.empty() ? "" : " ") + std::string(name);
            };
            flag(WXL_LOOK_STATE_SET, "set");
            flag(WXL_LOOK_STATE_CHARACTER, "character");
            flag(WXL_LOOK_STATE_RETAIL, "retail");
            flag(WXL_LOOK_STATE_READY, "ready");
            flag(WXL_LOOK_STATE_FORCED, "forced");
            flag(WXL_LOOK_STATE_MODEL_PENDING, "modelpending");
            g_lua->PushString(state, text.c_str());
            g_lua->PushString(state, flags.c_str());
            g_lua->PushNumber(state, s.revision);
            g_lua->PushNumber(state, s.shownRevision);
            return 4;
        }

        int __cdecl Script_List(void* state)
        {
            uint64_t subject = 0;
            if (!SubjectOf(state, 1, subject))
                return 0;
            const WXL_CharacterLookApi* api = Table();
            WXL_LookState s{};
            api->GetState(subject, &s, sizeof s);
            const WXL_AppearanceApi* tables = AppearanceTable();
            if (!tables || !s.chrModel)
            {
                g_lua->PushNumber(state, 0);
                return 1;
            }
            WXL_LookChoice shown[WXL_LOOK_MAX_CHOICES];
            const uint32_t n = api->GetShown(subject, shown, WXL_LOOK_MAX_CHOICES);
            const uint32_t options = tables->OptionCount(s.chrModel);
            wxl::Log::Info("looks: race {} sex {} class {}, ChrModel {}: {} option(s); a choice marked * is the one drawn "
                           "(WXL_ListCharacterLook)", s.race, s.sex, s.classId, s.chrModel, options);
            for (uint32_t i = 0; i < options; ++i)
            {
                WXL_ChrOption option{};
                if (!tables->OptionAt(s.chrModel, i, &option))
                    continue;
                uint32_t drawn = 0;
                for (uint32_t k = 0; k < n && k < WXL_LOOK_MAX_CHOICES; ++k)
                    if (shown[k].optionId == option.id)
                        drawn = shown[k].choiceId;
                std::string line;
                const uint32_t choices = tables->ChoiceCount(option.id);
                for (uint32_t k = 0; k < choices; ++k)
                {
                    WXL_ChrChoice choice{};
                    if (!tables->ChoiceAt(option.id, k, &choice))
                        continue;
                    const char* name = tables->ChoiceName(choice.id);
                    line += (line.empty() ? "" : ", ") + std::to_string(choice.id) + (choice.id == drawn ? "*" : "") +
                            (name && *name ? " \"" + std::string(name) + "\"" : "");
                }
                const char* name = tables->OptionName(option.id);
                wxl::Log::Info("looks:   option {} \"{}\": {}", option.id, name ? name : "", line.c_str());
            }
            g_lua->PushNumber(state, options);
            return 1;
        }
    }

    bool RegisterScript(const WXL_LuaApi& lua)
    {
        g_lua = &lua;
        const int in = lua.RegisterFunction("WXL_SetCharacterLook", &Script_Set) + lua.RegisterFunction("WXL_ClearCharacterLook", &Script_Clear) +
                       lua.RegisterFunction("WXL_GetCharacterLook", &Script_Get) + lua.RegisterFunction("WXL_ListCharacterLook", &Script_List);
        wxl::Log::Info("looks: {} of 4 developer script functions added (LookScript): WXL_SetCharacterLook(\"choice ids\" [, unit]), "
                       "WXL_ClearCharacterLook([unit]), WXL_GetCharacterLook([unit]), WXL_ListCharacterLook([unit]); unit: nothing (the "
                       "active player, or the creation screen's character), \"target\", \"selected\", \"creation\"", in);
        return in == 4;
    }
}
