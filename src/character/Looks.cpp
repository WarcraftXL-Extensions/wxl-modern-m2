// SPDX-License-Identifier: GPL-3.0-or-later
// The "wxl.character-look" service (character/Looks.hpp).

#include "character/Looks.hpp"

#include "api/CharacterLook.hpp"
#include "character/CharacterGeosets.hpp"
#include "character/LookStore.hpp"
#include "character/PlayerModel.hpp"

#include "wxl/Hook.hpp"
#include "wxl/Log.hpp"
#include "wxl/game/World.hpp"
#include "wxl/offsets/CCharacterComponent.hpp"
#include "wxl/offsets/CCharacterCreation.hpp"
#include "wxl/offsets/CCharacterSelection.hpp"
#include "wxl/offsets/CGDressUpModelFrame.hpp"
#include "wxl/offsets/CGUnit_C.hpp"
#include "wxl/offsets/CGlueLoading.hpp"
#include "wxl/offsets/ComponentData.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <chrono>
#include <cstring>
#include <string>
#include <unordered_map>
#include <vector>

namespace wxl_modern_m2::character::looks
{
    using namespace wxl_modern_m2::gen;

    namespace
    {
        namespace off = ::wxl::offsets;

        // ---- the client ----

        namespace stock
        {
            /// CCharacterComponent::SetDirtySections (0x004E8E20, thiscall, ret 4): the sections to compose again,
            /// the component's request let go.
            inline const auto SetDirtySections = reinterpret_cast<void(__fastcall*)(uint8_t*, void*, uint32_t)>(off::CCharacterComponent::SetDirtySections);
            /// CCharacterComponent::RenderPrep (0x004F1520, thiscall, ret 4; its result in al).
            inline const auto RenderPrep = reinterpret_cast<uint32_t(__fastcall*)(uint8_t*, void*, int32_t)>(off::CCharacterComponent::RenderPrep);
            /// ComponentData::ComponentData (0x004DFDA0, thiscall): 0x178 bytes, the geoset defaults.
            inline const auto ComponentData_ctor = reinterpret_cast<void*(__fastcall*)(uint8_t*, void*)>(off::ComponentData::ctor);
            /// CCharacterCreation::InitCharacterComponents (0x004E13A0, cdecl): the creation screen's character made
            /// again from a ComponentData (its model by Player_C_GetModelName).
            inline const auto InitCharacterComponents = reinterpret_cast<void(__cdecl*)(uint8_t*, int32_t)>(off::CCharacterCreation::InitCharacterComponents);
            /// CGlueLoading::StartLoad (0x004E6AE0, cdecl): RenderPrep(1) and the model asked to be drawable.
            inline const auto StartLoad = reinterpret_cast<void(__cdecl*)(uint8_t*, int32_t)>(off::CGlueLoading::StartLoad);
            /// CGUnit_C::UpdateDisplayInfo (0x0073E410, thiscall, ret 4).
            inline const auto UpdateDisplayInfo = reinterpret_cast<void(__fastcall*)(uint8_t*, void*, int32_t)>(off::CGUnit_C::UpdateDisplayInfo);
        }

        constexpr uint32_t kTypePlayer = 0x10; // TYPE_PLAYER

        /// The component's fields the service reads (CCharacterComponent: its flags +0x08, its ComponentData +0x18).
        struct Component
        {
            const uint8_t* p;
            uint32_t Race() const { return *reinterpret_cast<const uint32_t*>(p + 0x18); }
            uint32_t Sex() const { return *reinterpret_cast<const uint32_t*>(p + 0x1C); }
            uint32_t Class() const { return *reinterpret_cast<const uint32_t*>(p + 0x20); }
            CM2Model* Model() const { return *reinterpret_cast<CM2Model* const*>(p + 0x38); }
        };

        /// The creation screen's character (CCharacterCreation::m_character), null off that screen.
        const uint8_t* CreationCharacter() { return *reinterpret_cast<const uint8_t* const*>(off::CCharacterCreation::m_character); }

        /// The selection screen's characters (CCharacterSelection::s_characterList, a TSGrowableArray: its count
        /// +0x04, its rows +0x08; a row 0x198 bytes: the character's GUID +0x00, race +0x178, sex +0x17A, its
        /// component +0x188).
        struct SelectionRow
        {
            const uint8_t* p;
            uint64_t Guid() const { return *reinterpret_cast<const uint64_t*>(p); }
            uint32_t Race() const { return p[0x178]; }
            uint32_t Sex() const { return p[0x17A]; }
            const uint8_t* Component() const { return *reinterpret_cast<const uint8_t* const*>(p + 0x188); }
        };
        uint32_t SelectionCount() { return *reinterpret_cast<const uint32_t*>(off::CCharacterSelection::s_characterList + 0x04); }
        SelectionRow SelectionAt(uint32_t i)
        {
            return {*reinterpret_cast<const uint8_t* const*>(off::CCharacterSelection::s_characterList + 0x08) + size_t{i} * 0x198};
        }

        // ---- state ----

        bool g_on = false; // until Configure
        bool g_modelRebuild = true;
        bool g_installed = false;
        Store g_store;

        enum class Kind : uint8_t { Creation, Selection, Unit, Frame };

        /// A component of a subject, from the first time its look is asked to its end.
        struct Character
        {
            uint64_t subject = 0;
            Kind kind = Kind::Unit;
            /// The client asked for its look (its geosets, its sheet's job, its hair texture): something drawn or
            /// being composed comes from the subject's list, so a change of the list decides it again. A character
            /// never asked takes the list at its first look, and is left alone until then.
            bool asked = false;
            bool geosKnown = false, sheetKnown = false, whole = false;
            uint32_t geos = 0;  ///< the revision its geosets were last decided from
            uint32_t sheet = 0; ///< the revision its sheet on the model was made from
            uint32_t shown = 0; ///< the revision it shows whole
            bool forced = false;
        };
        std::unordered_map<const void*, Character> g_characters;
        /// The service reading a look for its own answers (GetSet, GetShown, GetState): not the client asking.
        uint32_t g_peek = 0;

        /// What the next component the client makes is the character of.
        bool g_nextKnown = false;
        Kind g_nextKind = Kind::Unit;
        uint64_t g_nextGuid = 0;

        /// CCharacterCreation::InitCharacterComponents running: Player_C_GetModelName asks for the creation
        /// screen's model.
        uint32_t g_inCreation = 0;

        struct Listener
        {
            uint32_t token;
            WXL_LookShownFn shown;
            void* user;
        };
        std::vector<Listener> g_listeners;
        uint32_t g_nextToken = 1;

        /// The subjects whose model is to be checked at the next frame, and the revision a model was last made
        /// again at (once a revision: a model that is still not the look's is told, not made a third time).
        std::vector<uint64_t> g_modelChecks;
        std::unordered_map<uint64_t, uint32_t> g_rebuiltAt;
        bool g_worldEntered = false, g_worldChecked = false;

        /// The conditional model of a subject's list, kept until the list, ForcedChoices or the race and sex change.
        struct Conditional
        {
            uint32_t revision, generation, race, sex, model;
            bool forced;
        };
        std::unordered_map<uint64_t, Conditional> g_conditional;

        struct Counters
        {
            uint32_t sets = 0, same = 0, clears = 0, refused = 0, refreshed = 0, shown = 0, rebuilt = 0, leftOut = 0;
        };
        Counters g_minute;
        uint32_t g_lines = 0;
        std::chrono::steady_clock::time_point g_minuteStart = std::chrono::steady_clock::now();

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

        // ---- the characters of a subject ----

        /// Registers a component as a subject's.
        Character& Know(const void* component, uint64_t subject, Kind kind)
        {
            Character& c = g_characters[component];
            c.subject = subject;
            c.kind = kind;
            return c;
        }

        /// The subject of a component: told when it was made (a unit's, a frame's), the creation screen's, or a
        /// selection screen's (kept from then on: the selected one's component goes on to the world).
        Character* CharacterOf(const void* component)
        {
            if (!component)
                return nullptr;
            const auto it = g_characters.find(component);
            // A component told when it was made, or found on the selection screen before.
            if (it != g_characters.end() && it->second.kind != Kind::Creation)
                return &it->second;
            // The creation screen's (CCharacterCreation::m_character is put to null when it is freed, Shutdown
            // 0x004E1E20, and replaced at once when made again, InitCharacterComponents).
            if (component == CreationCharacter())
                return it != g_characters.end() ? &it->second : &Know(component, WXL_LOOK_SUBJECT_CREATION, Kind::Creation);
            if (it != g_characters.end())
                g_characters.erase(it); // known as the creation screen's, and no longer its character
            const uint32_t count = SelectionCount();
            for (uint32_t i = 0; i < count && i < 64; ++i)
                if (const SelectionRow row = SelectionAt(i); row.Component() == component && row.Guid())
                    return &Know(component, row.Guid(), Kind::Selection);
            return nullptr;
        }

        /// The character of a subject the state speaks of: its unit's or its screen's before a frame's copy.
        const void* Primary(uint64_t subject, Character** out = nullptr)
        {
            if (subject == WXL_LOOK_SUBJECT_CREATION)
            {
                const uint8_t* component = CreationCharacter();
                if (!component || !Drawn(component))
                    return nullptr;
                Character* c = CharacterOf(component);
                if (out)
                    *out = c;
                return component;
            }
            const void* best = nullptr;
            Character* bestCharacter = nullptr;
            for (auto& [component, c] : g_characters)
                if (c.subject == subject && c.kind != Kind::Creation && Drawn(component) &&
                    (!best || (bestCharacter->kind == Kind::Frame && c.kind != Kind::Frame)))
                    best = component, bestCharacter = &c;
            // A selection screen's character whose look was never asked yet.
            if (!best)
            {
                const uint32_t count = SelectionCount();
                for (uint32_t i = 0; i < count && i < 64 && !best; ++i)
                    if (const SelectionRow row = SelectionAt(i); row.Guid() == subject && row.Component() && Drawn(row.Component()))
                        best = row.Component(), bestCharacter = CharacterOf(best);
            }
            if (out)
                *out = bestCharacter;
            return best;
        }

        bool InUse(uint64_t subject)
        {
            for (const auto& [component, c] : g_characters)
                if (c.subject == subject)
                    return true;
            return false;
        }

        // ---- drawing ----

        /// A character of a changed list decided again as the client decides one whose appearance changed: its
        /// geosets to prepare (flag 0x4), every section of its sheet dirty (its request let go), and one RenderPrep
        /// that queues it. Its geosets then come with its next sheet.
        void Refresh(const void* component)
        {
            auto* p = static_cast<uint8_t*>(const_cast<void*>(component));
            *reinterpret_cast<uint32_t*>(p + 0x08) |= 0x4;
            stock::SetDirtySections(p, nullptr, 0xFFFFFFFFu);
            stock::RenderPrep(p, nullptr, 0);
            ++g_minute.refreshed;
        }

        uint32_t RefreshSubject(uint64_t subject)
        {
            // The components first: a refresh may not add or remove one, but nothing is assumed. Only those the
            // client asked a look for: the others take the list at their first look.
            std::vector<const void*> components;
            const uint8_t* creation = CreationCharacter();
            for (const auto& [component, c] : g_characters)
                if (c.subject == subject && c.asked && Drawn(component) && (c.kind == Kind::Creation) == (component == creation))
                    components.push_back(component);
            for (const void* component : components)
                Refresh(component);
            return static_cast<uint32_t>(components.size());
        }

        void Notify(uint64_t subject, uint32_t revision)
        {
            ++g_minute.shown;
            // A copy: a listener may add or remove one.
            const std::vector<Listener> listeners = g_listeners;
            for (const Listener& l : listeners)
                l.shown(subject, revision, l.user);
        }

        /// A character's whole look, once its geosets and its sheet are of the same revision.
        void Whole(Character& c)
        {
            if (!c.geosKnown || !c.sheetKnown)
                return;
            const uint32_t shown = std::min(c.geos, c.sheet);
            if (c.whole && shown == c.shown)
                return;
            c.whole = true;
            c.shown = shown;
            if (c.kind != Kind::Frame)
                Notify(c.subject, shown);
        }

        // ---- the model ----

        std::string Stem(const char* name)
        {
            std::string stem(name ? name : "");
            if (const size_t dot = stem.find_last_of('.'); dot != std::string::npos && stem.find_first_of("\\/", dot) == std::string::npos)
                stem.resize(dot);
            for (char& ch : stem)
                ch = ch == '/' ? '\\' : static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
            return stem;
        }

        /// Whether a model is the one a CreatureModelData row names (CreatureModelDataRec m_modelName +0x08; the
        /// model's file as it was loaded, CM2Shared m_fileName): the same path, whatever the extension and case.
        bool IsModelOf(const CM2Model* model, const uint8_t* row)
        {
            const char* name = row ? *reinterpret_cast<const char* const*>(row + 0x08) : nullptr;
            if (!model || !model->m_shared || !name || !*name)
                return true; // nothing to compare: not a model to make again
            return Stem(name) == Stem(model->m_shared->m_fileName);
        }

        /// The model a character of a subject is drawn with and the row its look names, when they differ.
        struct ModelState
        {
            bool differs = false;
            const uint8_t* unit = nullptr;      ///< the world's unit of the subject, when its model differs
            const uint8_t* creation = nullptr;  ///< the creation screen's component, when its model differs
            const uint8_t* selection = nullptr; ///< a selection screen's component, when its model differs
            const char* wanted = nullptr;
        };

        ModelState ModelOf(uint64_t subject)
        {
            ModelState state;
            const auto name = [](const uint8_t* row) { return row ? *reinterpret_cast<const char* const*>(row + 0x08) : nullptr; };
            if (subject == WXL_LOOK_SUBJECT_CREATION)
            {
                const uint8_t* component = CreationCharacter();
                if (!component || !Drawn(component))
                    return state;
                const Component c{component};
                const uint8_t* row = player::ScreenModelRow(c.Race(), c.Sex(), true, subject);
                if (row && !IsModelOf(c.Model(), row))
                    state.differs = true, state.creation = component, state.wanted = name(row);
                return state;
            }
            if (void* unit = wxl::game::world::ResolveObject(subject, kTypePlayer))
            {
                // The row every reader of the unit's model is given (the natives': its look's conditional model).
                const auto* row = static_cast<const uint8_t*>(player::ModelRowOf(static_cast<uint8_t*>(unit)));
                const auto* model = *reinterpret_cast<CM2Model* const*>(static_cast<const uint8_t*>(unit) + 0xB4); // CGObject_C m_worldModel
                if (row && model && !IsModelOf(model, row))
                    state.differs = true, state.unit = static_cast<const uint8_t*>(unit), state.wanted = name(row);
                return state;
            }
            const uint32_t count = SelectionCount();
            for (uint32_t i = 0; i < count && i < 64; ++i)
            {
                const SelectionRow row = SelectionAt(i);
                if (row.Guid() != subject || !row.Component() || !Drawn(row.Component()))
                    continue;
                const uint8_t* modelRow = player::ScreenModelRow(row.Race(), row.Sex(), true, subject);
                if (modelRow && !IsModelOf(Component{row.Component()}.Model(), modelRow))
                    state.differs = true, state.selection = row.Component(), state.wanted = name(modelRow);
                break;
            }
            return state;
        }

        /// The creation screen's character made again with its own race, sex, class and bytes, as
        /// CCharacterCreation::SetSelectedSex (0x004E1540) makes it: InitCharacterComponents, then StartLoad.
        void RebuildCreation(const uint8_t* component)
        {
            alignas(8) uint8_t data[0x178];
            std::memset(data, 0, sizeof data);
            stock::ComponentData_ctor(data, nullptr);
            std::memcpy(data, component + 0x18, 0x20); // CharacterPreferences: race, sex, class and the five bytes
            stock::InitCharacterComponents(data, 0);
            if (const uint8_t* made = CreationCharacter())
                stock::StartLoad(const_cast<uint8_t*>(made), 1);
        }

        void CheckModel(uint64_t subject)
        {
            const ModelState state = ModelOf(subject);
            if (!state.differs)
                return;
            const uint32_t revision = g_store.Revision(subject);
            const std::string who = SubjectText(subject);
            const char* wanted = state.wanted ? state.wanted : "?";
            if (!g_modelRebuild || state.selection)
            {
                if (g_lines++ < 400)
                    wxl::Log::Info("looks: {}: its look (revision {}) names another model, {}: {}; taken when its model is next made "
                                   "(WXL_LOOK_STATE_MODEL_PENDING)", who.c_str(), revision, wanted,
                                   state.selection ? "a selection screen's model is not made again" : "LookModelRebuild is off");
                return;
            }
            if (const auto it = g_rebuiltAt.find(subject); it != g_rebuiltAt.end() && it->second == revision)
            {
                if (g_lines++ < 400)
                    wxl::Log::Warn("looks: {}: its model was made again for revision {} and is still not {}: left as it is", who.c_str(),
                                   revision, wanted);
                return;
            }
            g_rebuiltAt[subject] = revision;
            ++g_minute.rebuilt;
            if (g_lines++ < 400)
                wxl::Log::Info("looks: {}: its look (revision {}) names another model, {}: its model made again {} (LookModelRebuild)",
                               who.c_str(), revision, wanted,
                               state.unit ? "by CGUnit_C::UpdateDisplayInfo(1), as a forced display update"
                                          : "by CCharacterCreation::InitCharacterComponents, as a change of sex");
            if (state.unit)
                stock::UpdateDisplayInfo(const_cast<uint8_t*>(state.unit), nullptr, 1);
            else if (state.creation)
                RebuildCreation(state.creation);
        }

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

        const WXL_CharacterLookApi g_api = {
            sizeof(WXL_CharacterLookApi), WXL_CHARACTER_LOOK_API_VERSION,
            &ApiSet, &ApiClear, &ApiClearAll, &ApiGetSet, &ApiGetShown, &ApiGetState, &ApiListen, &ApiUnlisten,
        };

        // ---- the hooks ----

        // CCharacterCreation::InitCharacterComponents, Wow.exe 0x004E13A0 (cdecl): while it runs, the model
        // Player_C_GetModelName is asked for is the creation screen's.
        void __cdecl CCharacterCreation_InitCharacterComponents(uint8_t* data, int32_t randomize);
        wxl::Hook<decltype(&CCharacterCreation_InitCharacterComponents)> g_initCreation;
        void __cdecl CCharacterCreation_InitCharacterComponents(uint8_t* data, int32_t randomize)
        {
            ++g_inCreation;
            g_initCreation(data, randomize);
            --g_inCreation;
        }

        // CGDressUpModelFrame::SetModel, Wow.exe 0x005989E0 (thiscall, ret 4): the frame's component (+0x380) is made
        // for the player of its unit's GUID (+0x368).
        void __fastcall CGDressUpModelFrame_SetModel(uint8_t* frame, void* edx, void* model);
        wxl::Hook<decltype(&CGDressUpModelFrame_SetModel)> g_dressUp;
        void __fastcall CGDressUpModelFrame_SetModel(uint8_t* frame, void* edx, void* model)
        {
            if (frame && model)
                NextIsFrame(*reinterpret_cast<const uint64_t*>(frame + 0x368));
            g_dressUp(frame, edx, model);
            NoNext();
        }
    }

    void Configure(bool on, bool modelRebuild)
    {
        const bool changed = on != g_on;
        g_on = on;
        g_modelRebuild = modelRebuild;
        if (!changed || !g_installed)
            return;
        // Every character of a list decided again: with its list, or with its bytes.
        std::vector<uint64_t> subjects;
        for (const auto& [component, c] : g_characters)
            if (const Store::Entry* entry = g_store.Find(c.subject); entry && entry->set &&
                                                                    std::find(subjects.begin(), subjects.end(), c.subject) == subjects.end())
                subjects.push_back(c.subject);
        uint32_t drawn = 0;
        for (uint64_t subject : subjects)
        {
            drawn += RefreshSubject(subject);
            g_modelChecks.push_back(subject);
        }
        g_conditional.clear();
        wxl::Log::Info("looks: the lists set through wxl.character-look are {} (CharacterLooks): {} list(s) set, {} character(s) drawn "
                       "decided again", on ? "drawn" : "kept and not drawn: every character its five appearance bytes' look",
                       g_store.Lists(), drawn);
    }

    bool On() { return g_on; }

    bool For(const void* component, Given& out)
    {
        if (!g_on)
            return false;
        Character* c = CharacterOf(component);
        if (!c)
            return false;
        if (!g_peek)
            c->asked = true;
        out.subject = c->subject;
        const Store::Entry* entry = g_store.Find(c->subject);
        out.revision = entry ? entry->revision : 0;
        out.choices = entry && entry->set ? &entry->choices : nullptr;
        return true;
    }

    void NextIsUnit(uint64_t guid) { g_nextKnown = guid != 0, g_nextKind = Kind::Unit, g_nextGuid = guid; }
    void NextIsFrame(uint64_t guid) { g_nextKnown = guid != 0, g_nextKind = Kind::Frame, g_nextGuid = guid; }
    void NoNext() { g_nextKnown = false; }

    void Made(const void* component)
    {
        if (g_nextKnown && component)
            Know(component, g_nextGuid, g_nextKind);
    }

    void Gone(const void* component) { g_characters.erase(component); }

    void GeosetsDecided(const void* component, const Look& look, bool sheetFollows)
    {
        if (!look.hasSubject)
            return;
        const auto it = g_characters.find(component);
        if (it == g_characters.end())
            return;
        Character& c = it->second;
        c.geosKnown = true;
        c.geos = look.revision;
        c.forced = !look.forced.empty();
        // Without a composed sheet (the client's own, a baked skin), the look is whole with its geosets.
        if (!sheetFollows)
            c.sheetKnown = true, c.sheet = look.revision;
        Whole(c);
    }

    void SheetShown(const void* component, uint32_t revision)
    {
        const auto it = g_characters.find(component);
        if (it == g_characters.end())
            return;
        it->second.sheetKnown = true;
        it->second.sheet = revision;
        Whole(it->second);
    }

    bool ConditionalModel(uint64_t subject, uint32_t race, uint32_t sex, bool forced, uint32_t& model)
    {
        if (!g_on)
            return false;
        const Store::Entry* entry = g_store.Find(subject);
        if (!entry || !entry->set)
            return false;
        const uint32_t generation = ForcedGeneration();
        if (const auto it = g_conditional.find(subject);
            it != g_conditional.end() && it->second.revision == entry->revision && it->second.generation == generation &&
            it->second.race == race && it->second.sex == sex && it->second.forced == forced)
        {
            model = it->second.model;
            return true;
        }
        if (!AppearanceTable())
            return false; // the service not up yet: asked again
        // As without a list: the look of no appearance bytes (no byte decides a conditional model), the list over it.
        Given given;
        given.subject = subject, given.revision = entry->revision, given.choices = &entry->choices;
        Look look;
        model = BuildLook(race, sex, 0, nullptr, look, 0, forced, &given) ? look.condModel : 0;
        if (g_conditional.size() > 1024)
            g_conditional.clear();
        g_conditional[subject] = {entry->revision, generation, race, sex, model, forced};
        return true;
    }

    bool ScreenSubject(uint32_t race, uint32_t sex, uint64_t& subject)
    {
        if (!g_on)
            return false;
        if (g_inCreation)
        {
            subject = WXL_LOOK_SUBJECT_CREATION;
            return true;
        }
        // CCharacterSelection::ShowCharacter (0x004E3CD0): the selected character's model.
        const int32_t index = *reinterpret_cast<const int32_t*>(off::CCharacterSelection::s_selectionIndex);
        if (index < 0 || static_cast<uint32_t>(index) >= SelectionCount())
            return false;
        const SelectionRow row = SelectionAt(static_cast<uint32_t>(index));
        if (!row.Guid() || row.Race() != race || row.Sex() != sex)
            return false;
        subject = row.Guid();
        return true;
    }

    void Frame()
    {
        if (!g_installed)
            return;
        // The active player's model, once it is in the world: the selection screen's, handed on, is the one of the
        // list set when that screen showed it. Asked only after the client entered a world (nothing of the client is
        // read from a frame's event before the client itself did something).
        if (g_worldEntered && !g_worldChecked)
            if (const uint64_t active = wxl::game::world::ActivePlayerGuid(); active && wxl::game::world::ResolveObject(active, kTypePlayer))
                g_worldChecked = true, g_modelChecks.push_back(active);

        if (!g_modelChecks.empty())
        {
            std::vector<uint64_t> checks;
            checks.swap(g_modelChecks);
            std::sort(checks.begin(), checks.end());
            checks.erase(std::unique(checks.begin(), checks.end()), checks.end());
            if (g_on)
                for (uint64_t subject : checks)
                    CheckModel(subject);
        }

        const auto now = std::chrono::steady_clock::now();
        if (now - g_minuteStart < std::chrono::seconds(60))
            return;
        g_minuteStart = now;
        const Counters m = g_minute;
        g_minute = Counters{};
        if (!(m.sets + m.same + m.clears + m.refused + m.refreshed + m.shown + m.rebuilt))
            return;
        wxl::Log::Info("looks: a minute: {} list(s) set, {} set again unchanged (nothing done), {} cleared, {} refused; {} entries left "
                       "out; {} character(s) decided again, {} look(s) shown whole, {} model(s) made again; {} list(s) kept for {} "
                       "subject(s), {} character(s) of a subject drawn, {} listener(s) (wxl.character-look)", m.sets, m.same, m.clears,
                       m.refused, m.leftOut, m.refreshed, m.shown, m.rebuilt, g_store.Lists(), g_store.Subjects(), g_characters.size(),
                       g_listeners.size());
    }

    void WorldEntered() { g_worldEntered = true, g_worldChecked = false; }
    void WorldLeft() { g_worldEntered = false, g_worldChecked = false; }

    const WXL_CharacterLookApi* Table() { return &g_api; }

    void ResetForTest()
    {
        g_store = Store{};
        g_characters.clear();
        g_listeners.clear();
        g_modelChecks.clear();
        g_rebuiltAt.clear();
        g_conditional.clear();
        g_minute = Counters{};
        g_nextKnown = false;
        g_inCreation = 0;
        g_peek = 0;
        g_lines = 0;
    }

    bool Install()
    {
        // The creation screen's model told apart from a selection screen's; a dress-up frame's player. Without
        // them, the first takes no conditional model of its list and the second its bytes' look.
        if (!g_initCreation.Attach("CCharacterCreation::InitCharacterComponents", off::CCharacterCreation::InitCharacterComponents,
                                   &CCharacterCreation_InitCharacterComponents))
            wxl::Log::Warn("looks: CCharacterCreation::InitCharacterComponents not hooked: the creation screen's character does not take "
                           "the conditional model of its list");
        if (!g_dressUp.Attach("CGDressUpModelFrame::SetModel", off::CGDressUpModelFrame::SetModel, &CGDressUpModelFrame_SetModel))
            wxl::Log::Warn("looks: CGDressUpModelFrame::SetModel not hooked: a dress-up frame's character takes its five appearance "
                           "bytes' look");
        g_installed = true;
        const bool published = wxl::Publish<CharacterLook>(&g_api);
        wxl::Log::Info("looks: wxl.character-look version {} {}: a character's retail customization choices set by subject (the creation "
                       "screen's character, a player's GUID) {}; a look that names another model has it made again {}",
                       WXL_CHARACTER_LOOK_API_VERSION, published ? "published" : "not published",
                       g_on ? "are drawn over its five appearance bytes (CharacterLooks)" : "are kept and not drawn (CharacterLooks off)",
                       g_modelRebuild ? "in the world and on the creation screen (LookModelRebuild)" : "at its next creation only");
        return published;
    }
}
