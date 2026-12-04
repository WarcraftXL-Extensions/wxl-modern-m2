// SPDX-License-Identifier: GPL-3.0-or-later
// The "wxl.character-look" service (character/looks/Looks.hpp): the table another module calls, and what a change
// of a list does and tells.

#include "character/looks/CharacterGeosets.hpp"
#include "character/looks/LookStore.hpp"
#include "character/looks/LooksInternal.hpp"

#include "wxl/Log.hpp"
#include "wxl/game/World.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace wxl_modern_m2::character::looks
{
    using namespace wxl_modern_m2::client;
    using namespace detail;

    namespace
    {
        // ---- text ----

        const char* FateText(uint32_t fate)
        {
            switch (fate)
            {
            case WXL_LOOK_KEPT: return "kept";
            case WXL_LOOK_UNKNOWN_CHOICE: return "no such choice in the set";
            case WXL_LOOK_OTHER_MODEL: return "not a choice of the character's ChrModel";
            case WXL_LOOK_OPTION_MISMATCH: return "given with an option that is not its own";
            case WXL_LOOK_DUPLICATE_OPTION: return "a later entry names the same option";
            case WXL_LOOK_NEEDS_CHOICE: return "it needs a choice the look does not have";
            default: return "not judged";
            }
        }

        const char* Who(const char* who) { return who && *who ? who : "a module"; }

        uint32_t g_nextToken = 1;

        // ---- a change ----

        /// The entries of a subject's list with what its character makes of them now; false without a retail
        /// character of the subject.
        bool Judge(uint64_t subject, Look& look, const void** component = nullptr, Character** character = nullptr)
        {
            const void* primary = Primary(subject, character);
            if (component)
                *component = primary;
            ++g_peek;
            const bool retail = primary && ComponentLook(primary, look);
            --g_peek;
            return retail;
        }

        void Changed(uint64_t subject, const char* who, const char* what)
        {
            g_conditional.erase(subject);
            const uint32_t drawn = RefreshSubject(subject);
            g_modelChecks.push_back(subject);

            const Store::Entry* entry = g_store.Find(subject);
            const uint32_t count = entry && entry->set ? static_cast<uint32_t>(entry->choices.size()) : 0;
            Look look;
            const bool judged = count && Judge(subject, look);
            uint32_t kept = 0;
            std::string left;
            if (judged)
                for (const WXL_GivenChoice& g : look.given)
                {
                    if (g.fate == WXL_GIVEN_KEPT)
                    {
                        ++kept;
                        continue;
                    }
                    ++g_minute.leftOut;
                    const WXL_AppearanceApi* api = AppearanceTable();
                    const char* name = api ? api->ChoiceName(g.choiceId) : nullptr;
                    left += (left.empty() ? "" : "; ") + std::to_string(g.choiceId) + " \"" + (name ? name : "") + "\" (" + FateText(g.fate) +
                            (g.shownChoice ? ", its option shows " + std::to_string(g.shownChoice) : "") + ")";
                }
            // Every change for a while, then those that leave an entry out; the minute's line counts the rest.
            if (g_lines < 200 || (!left.empty() && g_lines < 400))
            {
                ++g_lines;
                std::string ids;
                if (entry && entry->set)
                    for (const WXL_LookChoice& c : entry->choices)
                        ids += (ids.empty() ? "" : " ") + (c.optionId ? std::to_string(c.optionId) + ":" : std::string()) +
                               std::to_string(c.choiceId);
                const std::string where = drawn ? std::to_string(drawn) + " character(s) of it drawn: decided again with the next sheet"
                                                : "no character of it is drawn: kept for the next";
                if (!count)
                    wxl::Log::Info("looks: {} {} the list of {} (revision {}): its five appearance bytes' look; {}", Who(who), what,
                                   SubjectText(subject).c_str(), g_store.Revision(subject), where.c_str());
                else if (judged)
                    wxl::Log::Info("looks: {} {} {} choice(s) on {} (revision {}): {}; {} kept{}{}; {}", Who(who), what, count,
                                   SubjectText(subject).c_str(), g_store.Revision(subject), ids.c_str(), kept,
                                   left.empty() ? ", none left out" : ", left out: ", left.c_str(), where.c_str());
                else
                    wxl::Log::Info("looks: {} {} {} choice(s) on {} (revision {}): {}; not judged (no retail character of it is drawn); {}",
                                   Who(who), what, count, SubjectText(subject).c_str(), g_store.Revision(subject), ids.c_str(),
                                   where.c_str());
            }
            if (const size_t gone = g_store.Trim(&InUse))
                wxl::Log::Info("looks: {} subjects kept: the {} of the oldest lists no character is drawn of forgotten", g_store.Subjects(), gone);
        }

        // ---- the service ----

        uint32_t __cdecl ApiSet(uint64_t subject, const WXL_LookChoice* choices, uint32_t count, const char* who)
        {
            if (!g_on)
                return 0;
            bool changed = false;
            const uint32_t revision = g_store.Set(subject, choices, count, changed);
            if (!revision && count)
            {
                ++g_minute.refused;
                if (g_lines++ < 400)
                    wxl::Log::Warn("looks: {} set a list of {} choice(s) on {}: refused ({}), the list it had is kept", Who(who), count,
                                   SubjectText(subject).c_str(), choices ? "more than 64" : "no entries given");
                return 0;
            }
            if (changed)
            {
                ++(count ? g_minute.sets : g_minute.clears);
                Changed(subject, who, count ? "set" : "cleared");
            }
            else
                ++g_minute.same;
            return revision;
        }

        uint32_t __cdecl ApiClear(uint64_t subject, const char* who)
        {
            if (!g_on)
                return 0;
            bool changed = false;
            const uint32_t revision = g_store.Clear(subject, changed);
            if (changed)
            {
                ++g_minute.clears;
                Changed(subject, who, "cleared");
            }
            return revision;
        }

        uint32_t __cdecl ApiClearAll(const char* who)
        {
            if (!g_on)
                return 0;
            std::vector<uint64_t> cleared;
            g_store.ClearAll(cleared);
            g_conditional.clear();
            uint32_t drawn = 0;
            for (uint64_t subject : cleared)
            {
                drawn += RefreshSubject(subject);
                g_modelChecks.push_back(subject);
            }
            g_minute.clears += static_cast<uint32_t>(cleared.size());
            if (!cleared.empty() && g_lines++ < 400)
                wxl::Log::Info("looks: {} cleared every list ({} subject(s)): {} character(s) drawn fall back on their five appearance "
                               "bytes, with their next sheet", Who(who), cleared.size(), drawn);
            return static_cast<uint32_t>(cleared.size());
        }

        uint32_t __cdecl ApiGetSet(uint64_t subject, WXL_LookEntry* out, uint32_t capacity)
        {
            const Store::Entry* entry = g_on ? g_store.Find(subject) : nullptr;
            if (!entry || !entry->set)
                return 0;
            const uint32_t count = static_cast<uint32_t>(entry->choices.size());
            if (!out || !capacity)
                return count;
            Look look;
            const bool judged = Judge(subject, look) && look.given.size() == count;
            for (uint32_t i = 0; i < count && i < capacity; ++i)
            {
                if (judged && look.given[i].fate != 255u)
                    out[i] = {look.given[i].optionId, look.given[i].choiceId, look.given[i].fate, look.given[i].shownChoice};
                else
                    out[i] = {entry->choices[i].optionId, entry->choices[i].choiceId, static_cast<uint32_t>(WXL_LOOK_NOT_JUDGED), 0};
            }
            return count;
        }

        uint32_t __cdecl ApiGetShown(uint64_t subject, WXL_LookChoice* out, uint32_t capacity)
        {
            Look look;
            if (!g_on || !Judge(subject, look))
                return 0;
            const uint32_t count = static_cast<uint32_t>(look.choices.size());
            for (uint32_t i = 0; out && i < count && i < capacity; ++i)
                out[i] = {OptionOf(look.chrModel, look.choices[i]), look.choices[i]};
            return count;
        }

        int __cdecl ApiGetState(uint64_t subject, WXL_LookState* out, uint32_t outSize)
        {
            if (!g_on || !out || !outSize)
                return 0;
            WXL_LookState state{};
            const Store::Entry* entry = g_store.Find(subject);
            state.revision = entry ? entry->revision : 0;
            if (entry && entry->set)
                state.flags |= WXL_LOOK_STATE_SET, state.setCount = static_cast<uint32_t>(entry->choices.size());
            const void* component = nullptr;
            Character* character = nullptr;
            Look look;
            const bool retail = Judge(subject, look, &component, &character);
            if (component)
            {
                const Component c{static_cast<const uint8_t*>(component)};
                state.flags |= WXL_LOOK_STATE_CHARACTER;
                state.race = c.Race(), state.sex = c.Sex(), state.classId = c.Class();
            }
            if (retail)
            {
                state.flags |= WXL_LOOK_STATE_RETAIL;
                state.chrModel = look.chrModel;
                for (const WXL_GivenChoice& g : look.given)
                    state.keptCount += g.fate == WXL_GIVEN_KEPT;
                if (!look.forced.empty())
                    state.flags |= WXL_LOOK_STATE_FORCED;
                if (character && character->whole)
                {
                    state.shownRevision = character->shown;
                    if (character->shown == state.revision)
                        state.flags |= WXL_LOOK_STATE_READY;
                }
                if (ModelOf(subject).differs)
                    state.flags |= WXL_LOOK_STATE_MODEL_PENDING;
            }
            std::memcpy(out, &state, outSize < sizeof(state) ? outSize : sizeof(state));
            return 1;
        }

        uint32_t __cdecl ApiListen(WXL_LookShownFn shown, void* user)
        {
            if (!shown || g_listeners.size() >= 16)
                return 0;
            g_listeners.push_back({g_nextToken, shown, user});
            return g_nextToken++;
        }

        void __cdecl ApiUnlisten(uint32_t token)
        {
            g_listeners.erase(std::remove_if(g_listeners.begin(), g_listeners.end(), [&](const Listener& l) { return l.token == token; }),
                              g_listeners.end());
        }
    }

    namespace detail
    {
        // ---- text ----

        std::string SubjectText(uint64_t subject)
        {
            if (subject == WXL_LOOK_SUBJECT_CREATION)
                return "the creation screen's character";
            char text[64];
            std::snprintf(text, sizeof text, "player 0x%016llX", static_cast<unsigned long long>(subject));
            std::string out(text);
            if (subject == wxl::game::world::ActivePlayerGuid())
                out += " (the active player)";
            return out;
        }

        // ---- the table ----

        const WXL_CharacterLookApi g_api = {
            sizeof(WXL_CharacterLookApi), WXL_CHARACTER_LOOK_API_VERSION,
            &ApiSet, &ApiClear, &ApiClearAll, &ApiGetSet, &ApiGetShown, &ApiGetState, &ApiListen, &ApiUnlisten,
        };
    }
}
