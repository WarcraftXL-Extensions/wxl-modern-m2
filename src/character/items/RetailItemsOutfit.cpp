// SPDX-License-Identifier: GPL-3.0-or-later
// Worn items drawn with their retail appearance (character/items/RetailItems.hpp): a new character's retail outfit on the
// creation screen and its wxl.creation-outfit service.

#include "character/items/RetailItems.hpp"

#include "api/CreationOutfitApi.h"
#include "character/items/ItemTables.hpp"
#include "character/items/RetailItemsInternal.hpp"
#include "client/Types.hpp"
#include "wxl/Log.hpp"
#include "wxl/offsets/CCharacterCreation.hpp"
#include "wxl/offsets/ItemRec.hpp"
#include "wxl/offsets/WowClientDB.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace wxl_modern_m2::character::items
{
    using namespace wxl_modern_m2::client;
    using namespace detail;

    namespace
    {
        /// Item.dbc's row of an item (ItemRec: m_displayInfoID, m_inventoryType), null for none.
        const uint8_t* ItemRow(uint32_t item)
        {
            namespace table = off::WowClientDB_ItemRec::fields;
            const int32_t maxId = *reinterpret_cast<const int32_t*>(kItemDb + table::m_maxID);
            const int32_t minId = *reinterpret_cast<const int32_t*>(kItemDb + table::m_minID);
            const auto* const* byId = *reinterpret_cast<const uint8_t* const* const*>(kItemDb + table::m_recordsById);
            if (!byId || static_cast<int32_t>(item) < minId || static_cast<int32_t>(item) > maxId)
                return nullptr;
            return byId[static_cast<int32_t>(item) - minId];
        }
    }

    // CCharacterCreation::Dress, Wow.exe 0x004E0FD0 (cdecl): a new character's outfit, the retail one
    // (RetailCreationOutfit: CharacterLoadout Purpose 1, Enum.NewCharGear Preview; 9, Start; provisional).
    void __cdecl CCharacterCreation_Dress()
    {
        const int32_t existing = *reinterpret_cast<const int32_t*>(off::CCharacterCreation::m_existingCharacterIndex);
        uint8_t* character = *reinterpret_cast<uint8_t**>(off::CCharacterCreation::m_character);
        if (!g_config.on || !g_config.outfit || existing >= 0 || !character)
            return g_dress();
        const Component c{character};
        CM2Model* model = c.Model();
        const uint32_t classId = *reinterpret_cast<const uint32_t*>(off::CCharacterCreation::m_selectedClassID);
        const uint32_t purpose = g_gear == WXL_NEW_CHAR_GEAR_START ? 9 : 1;
        const std::vector<uint32_t> outfit = model ? LoadoutItems(purpose, classId, c.Race()) : std::vector<uint32_t>{};
        if (outfit.empty())
        {
            Tell(false, "outfit-none", (uint64_t{purpose} << 16) | (classId << 8) | c.Race(),
                 "creation outfit: no CharacterLoadout of purpose " + std::to_string(purpose) + " for class " + std::to_string(classId) +
                     " and race " + std::to_string(c.Race()) + ": CharStartOutfit");
            return g_dress();
        }
        // As the client undresses a new character (0x004E0FD0): every item slot, then the hands.
        for (int32_t slot = 0; slot < 12; ++slot)
            stock::RemoveItem(character, nullptr, slot);
        stock::RemoveHandItem(model, 15, 0, 0);
        stock::RemoveHandItem(model, 16, 0, 0);
        stock::RemoveHandItem(model, 16, 0, 1);
        stock::RemoveHandItem(model, 17, 0, 0);
        uint32_t worn = 0, skipped = 0, byAppearance = 0;
        bool mainHand = false;
        for (uint32_t item : outfit)
        {
            const uint8_t* row3 = ItemRow(item);
            const uint32_t display3 = row3 ? rec::U32(row3, off::ItemRec::fields::m_displayInfoID) : 0;
            // Its slot: Item.dbc's, else the retail Item row's (item.db2, when deployed), else its appearance's
            // DisplayType (ItemAppearance, which the chain reads anyway).
            uint32_t type = row3 ? rec::U32(row3, off::ItemRec::fields::m_inventoryType) : RetailInventoryType(item);
            if (!type)
                if (const uint32_t displayType = AppearanceDisplayType(item); displayType != 0xFFFFFFFFu)
                    type = InventoryTypeOfDisplayType(displayType), ++byAppearance;
            const uint32_t tag = Tag(item, display3);
            const uint32_t display = tag ? tag : display3;
            // The client leaves the head out (INVTYPE_HEAD) and, for a hunter, the melee weapons; a hunter's bow goes
            // to its ranged slot (INVTYPE_RANGED 15, RANGEDRIGHT 26).
            if (!display || type == 1 || type == 0 || type == 18 /* bag */)
            {
                ++skipped;
                continue;
            }
            if (classId == 3 && (type == 13 || type == 17 || type == 21 || type == 22))
                continue;
            if (type == 15 || type == 26)
            {
                uint8_t row[rec::kSize];
                if (classId == 3 && ItemDisplayInfo_GetRecord(kItemDisplayInfoDb, nullptr, static_cast<int32_t>(display), row))
                    CCharacterComponent_AddHandItem(model, row, 17, 0, 0, 0, type == 26, 0), ++worn;
                continue;
            }
            // A second one-hand weapon (the rogue's two daggers: the loadout names 124365 twice) goes to the off hand:
            // the client's AddItemByType puts every INVTYPE_WEAPON in the main hand. Not confirmed: whether retail shows
            // it there.
            const bool oneHand = type == 13 || type == 21;
            if (oneHand && mainHand)
                type = 22;
            mainHand = mainHand || oneHand || type == 17;
            stock::AddItemByType(character, nullptr, type, static_cast<int32_t>(display));
            ++worn;
        }
        Tell(false, "outfit", (uint64_t{purpose} << 16) | (classId << 8) | c.Race() | (uint64_t{c.Sex()} << 24),
             "creation outfit: CharacterLoadout purpose " + std::to_string(purpose) + " for class " + std::to_string(classId) + ", race " +
                 std::to_string(c.Race()) + " sex " + std::to_string(c.Sex()) + ": " + std::to_string(outfit.size()) + " items, " +
                 std::to_string(worn) + " worn (" + std::to_string(byAppearance) + " slotted by ItemAppearance.DisplayType), " +
                 std::to_string(skipped) + " left out (RetailCreationOutfit)" + (worn ? "" : ": none worn, CharStartOutfit"));
        // Nothing of it could be worn: the client's own outfit rather than none.
        if (!worn)
            g_dress();
    }

    namespace
    {
        // wxl.creation-outfit: the new character's outfit as retail's screen asks it.
        int __cdecl SetPreviewGearType(uint32_t gear)
        {
            if (gear != WXL_NEW_CHAR_GEAR_START && gear != WXL_NEW_CHAR_GEAR_PREVIEW)
            {
                Tell(true, "gear-unknown", gear, "creation outfit: Enum.NewCharGear " + std::to_string(gear) + " unknown: kept");
                return 0;
            }
            if (!g_installed || !g_config.outfit || !g_dress.Original())
            {
                Tell(false, "gear-off", gear, std::string("creation outfit: ") + (gear == WXL_NEW_CHAR_GEAR_START ? "Start" : "Preview") +
                                                  " asked; the retail outfit is off (RetailCreationOutfit 0, or RetailItems off): CharStartOutfit");
                return 0;
            }
            const bool changed = gear != g_gear;
            g_gear = gear;
            wxl::Log::Info("items: creation outfit: {} asked (CharacterLoadout Purpose {}){}", gear == WXL_NEW_CHAR_GEAR_START ? "Start" : "Preview",
                           gear == WXL_NEW_CHAR_GEAR_START ? 9 : 1, changed ? ", the character dressed again" : "");
            // Dressed again through the client's own function (0x004E0FD0, ours first in its chain), so every extension
            // that follows it does as for any dressing; only for a new character on screen (as the hook dresses it).
            const int32_t existing = *reinterpret_cast<const int32_t*>(off::CCharacterCreation::m_existingCharacterIndex);
            if (changed && existing < 0 && *reinterpret_cast<uint8_t**>(off::CCharacterCreation::m_character))
                reinterpret_cast<void(__cdecl*)()>(off::CCharacterCreation::Dress)();
            return 1;
        }

        uint32_t __cdecl GetPreviewGearType() { return g_gear; }
    }

    namespace detail
    {
        uint32_t g_gear = WXL_NEW_CHAR_GEAR_PREVIEW;

        const WXL_CreationOutfitApi g_outfitApi = {sizeof(WXL_CreationOutfitApi), WXL_CREATION_OUTFIT_API_VERSION, &SetPreviewGearType,
                                                   &GetPreviewGearType};
    }
}
