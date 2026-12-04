// SPDX-License-Identifier: GPL-3.0-or-later
// The "wxl.character-look" service (character/looks/Looks.hpp): the characters of a subject, what draws them, the
// hooks and the entry points.

#include "character/looks/Looks.hpp"

#include "api/CharacterLook.hpp"
#include "character/looks/CharacterGeosets.hpp"
#include "character/looks/LookStore.hpp"
#include "character/looks/LooksInternal.hpp"

#include "wxl/Hook.hpp"
#include "wxl/Log.hpp"
#include "wxl/game/World.hpp"
#include "wxl/offsets/CCharacterComponent.hpp"
#include "wxl/offsets/CCharacterCreation.hpp"
#include "wxl/offsets/CCharacterSelection.hpp"
#include "wxl/offsets/CGDressUpModelFrame.hpp"

#include <algorithm>
#include <chrono>
#include <unordered_map>
#include <vector>

namespace wxl_modern_m2::character::looks
{
    using namespace wxl_modern_m2::client;
    using namespace detail;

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
        }

        // ---- state ----

        bool g_installed = false;

        /// What the next component the client makes is the character of.
        bool g_nextKnown = false;
        Kind g_nextKind = Kind::Unit;
        uint64_t g_nextGuid = 0;

        /// CCharacterCreation::InitCharacterComponents running: Player_C_GetModelName asks for the creation
        /// screen's model.
        uint32_t g_inCreation = 0;

        bool g_worldEntered = false, g_worldChecked = false;
        std::chrono::steady_clock::time_point g_minuteStart = std::chrono::steady_clock::now();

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

        /// A character of a changed list decided again as the client decides one whose appearance changed: its
        /// geosets to prepare (flag 0x4), every section of its sheet dirty (its request let go), and one RenderPrep
        /// that queues it. Its geosets then come with its next sheet.
        void Refresh(const void* component)
        {
            auto* p = static_cast<uint8_t*>(const_cast<void*>(component));
            *reinterpret_cast<uint32_t*>(p + off::CCharacterComponent::fields::m_flags) |= 0x4;
            stock::SetDirtySections(p, nullptr, 0xFFFFFFFFu);
            stock::RenderPrep(p, nullptr, 0);
            ++g_minute.refreshed;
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

    namespace detail
    {
        // ---- the client ----

        const uint8_t* CreationCharacter() { return *reinterpret_cast<const uint8_t* const*>(off::CCharacterCreation::m_character); }

        uint32_t SelectionCount() { return *reinterpret_cast<const uint32_t*>(off::CCharacterSelection::s_characterList + 0x04); }
        SelectionRow SelectionAt(uint32_t i)
        {
            return {*reinterpret_cast<const uint8_t* const*>(off::CCharacterSelection::s_characterList + 0x08) + size_t{i} * 0x198};
        }

        // ---- state ----

        bool g_on = false;
        bool g_modelRebuild = true;
        Store g_store;
        std::unordered_map<const void*, Character> g_characters;
        uint32_t g_peek = 0;
        std::vector<Listener> g_listeners;
        std::vector<uint64_t> g_modelChecks;
        std::unordered_map<uint64_t, Conditional> g_conditional;
        Counters g_minute;
        uint32_t g_lines = 0;

        // ---- the characters of a subject ----

        const void* Primary(uint64_t subject, Character** out)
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
