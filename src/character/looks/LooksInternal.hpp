// SPDX-License-Identifier: GPL-3.0-or-later
// What the pieces of the "wxl.character-look" service (Looks.cpp, LooksRebuild.cpp, LooksService.cpp) share.

#pragma once

#include "api/CharacterLookApi.h"
#include "character/looks/LookStore.hpp"
#include "client/Types.hpp"

#include "wxl/offsets/CCharacterComponent.hpp"

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace wxl_modern_m2::character::looks
{
    namespace detail
    {
        // ---- the client ----

        constexpr uint32_t kTypePlayer = 0x10; // TYPE_PLAYER

        /// The component's fields the service reads (CCharacterComponent: its flags +0x08, its ComponentData +0x18).
        struct Component
        {
            const uint8_t* p;
            uint32_t Race() const { return *reinterpret_cast<const uint32_t*>(p + ::wxl::offsets::CCharacterComponent::fields::m_data_m_preferences_m_raceID); }
            uint32_t Sex() const { return *reinterpret_cast<const uint32_t*>(p + ::wxl::offsets::CCharacterComponent::fields::m_data_m_preferences_m_sexID); }
            uint32_t Class() const { return *reinterpret_cast<const uint32_t*>(p + 0x20); }
            client::CM2Model* Model() const { return *reinterpret_cast<client::CM2Model* const*>(p + ::wxl::offsets::CCharacterComponent::fields::m_data_m_model); }
        };

        /// The creation screen's character (CCharacterCreation::m_character), null off that screen.
        const uint8_t* CreationCharacter();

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
        uint32_t SelectionCount();
        SelectionRow SelectionAt(uint32_t i);

        // ---- state ----

        extern bool g_on; // until Configure
        extern bool g_modelRebuild;
        extern Store g_store;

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
        extern std::unordered_map<const void*, Character> g_characters;
        /// The service reading a look for its own answers (GetSet, GetShown, GetState): not the client asking.
        extern uint32_t g_peek;

        struct Listener
        {
            uint32_t token;
            WXL_LookShownFn shown;
            void* user;
        };
        extern std::vector<Listener> g_listeners;

        /// The subjects whose model is to be checked at the next frame, and the revision a model was last made
        /// again at (once a revision: a model that is still not the look's is told, not made a third time).
        extern std::vector<uint64_t> g_modelChecks;
        extern std::unordered_map<uint64_t, uint32_t> g_rebuiltAt;

        /// The conditional model of a subject's list, kept until the list, ForcedChoices or the race and sex change.
        struct Conditional
        {
            uint32_t revision, generation, race, sex, model;
            bool forced;
        };
        extern std::unordered_map<uint64_t, Conditional> g_conditional;

        struct Counters
        {
            uint32_t sets = 0, same = 0, clears = 0, refused = 0, refreshed = 0, shown = 0, rebuilt = 0, leftOut = 0;
        };
        extern Counters g_minute;
        extern uint32_t g_lines;

        /// The service's table.
        extern const WXL_CharacterLookApi g_api;

        // ---- the model ----

        /// The model a character of a subject is drawn with and the row its look names, when they differ.
        struct ModelState
        {
            bool differs = false;
            const uint8_t* unit = nullptr;      ///< the world's unit of the subject, when its model differs
            const uint8_t* creation = nullptr;  ///< the creation screen's component, when its model differs
            const uint8_t* selection = nullptr; ///< a selection screen's component, when its model differs
            const char* wanted = nullptr;
        };

        ModelState ModelOf(uint64_t subject);
        void CheckModel(uint64_t subject);

        // ---- the characters of a subject ----

        /// The character of a subject the state speaks of: its unit's or its screen's before a frame's copy.
        const void* Primary(uint64_t subject, Character** out = nullptr);
        bool InUse(uint64_t subject);
        uint32_t RefreshSubject(uint64_t subject);

        // ---- text ----

        std::string SubjectText(uint64_t subject);
    }
}
