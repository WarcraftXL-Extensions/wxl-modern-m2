// SPDX-License-Identifier: GPL-3.0-or-later
// The "wxl.character-look" service (character/looks/Looks.hpp): the model a look names, and the model made again.

#include "character/looks/CharacterGeosets.hpp"
#include "character/looks/LookStore.hpp"
#include "character/looks/LooksInternal.hpp"
#include "character/looks/PlayerModel.hpp"
#include "client/Types.hpp"

#include "wxl/Log.hpp"
#include "wxl/game/World.hpp"
#include "wxl/offsets/CCharacterComponent.hpp"
#include "wxl/offsets/CCharacterCreation.hpp"
#include "wxl/offsets/CGObject_C.hpp"
#include "wxl/offsets/CGUnit_C.hpp"
#include "wxl/offsets/CGlueLoading.hpp"
#include "wxl/offsets/ComponentData.hpp"
#include "wxl/offsets/CreatureModelDataRec.hpp"

#include <cctype>
#include <cstdint>
#include <cstring>
#include <string>
#include <unordered_map>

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

        /// Whether a model is the one a CreatureModelData row names (CreatureModelDataRec m_modelName; the
        /// model's file as it was loaded, CM2Shared m_fileName): the same path, whatever the extension and case.
        bool IsModelOf(const CM2Model* model, const uint8_t* row)
        {
            const char* name = row ? *reinterpret_cast<const char* const*>(row + off::CreatureModelDataRec::fields::m_modelName) : nullptr;
            if (!model || !model->m_shared || !name || !*name)
                return true; // nothing to compare: not a model to make again
            return Stem(name) == Stem(model->m_shared->m_fileName);
        }

        /// The creation screen's character made again with its own race, sex, class and bytes, as
        /// CCharacterCreation::SetSelectedSex (0x004E1540) makes it: InitCharacterComponents, then StartLoad.
        void RebuildCreation(const uint8_t* component)
        {
            alignas(8) uint8_t data[0x178];
            std::memset(data, 0, sizeof data);
            stock::ComponentData_ctor(data, nullptr);
            std::memcpy(data, component + off::CCharacterComponent::fields::m_data_m_preferences_m_raceID, 0x20); // CharacterPreferences: race, sex, class and the five bytes
            stock::InitCharacterComponents(data, 0);
            if (const uint8_t* made = CreationCharacter())
                stock::StartLoad(const_cast<uint8_t*>(made), 1);
        }
    }

    namespace detail
    {
        std::unordered_map<uint64_t, uint32_t> g_rebuiltAt;

        ModelState ModelOf(uint64_t subject)
        {
            ModelState state;
            const auto name = [](const uint8_t* row) {
                return row ? *reinterpret_cast<const char* const*>(row + off::CreatureModelDataRec::fields::m_modelName) : nullptr;
            };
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
                const auto* model = *reinterpret_cast<CM2Model* const*>(static_cast<const uint8_t*>(unit) + off::CGObject_C::fields::m_worldModel);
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
    }
}
