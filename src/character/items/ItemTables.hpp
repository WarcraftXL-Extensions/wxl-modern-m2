// SPDX-License-Identifier: GPL-3.0-or-later
// The retail item tables (12.1.7) read through wxl-db2's "wxl.db2" service, for the worn items' retail appearance
// (character/items/ItemAppearance.hpp): ItemModifiedAppearance, ItemAppearance, ItemDisplayInfo, ItemDisplayInfoMaterialRes,
// ItemDisplayInfoModelMatRes, TextureFileData, ModelFileData, ComponentTextureFileData, ComponentModelFileData,
// HelmetGeosetData and ChrRaces; for the creation screen's outfit, CharacterLoadout, CharacterLoadoutItem and Item.
//
// Read once, at the first item asked, on the asking thread (the main one), under a lock. The tables of many rows are
// kept as sorted pairs and let go; ItemAppearance, ItemDisplayInfo, the two Component tables and ChrRaces are kept to
// be read by id. The deployment holds them cut to the items it exports: a row missing is an item drawn as before.

#pragma once

#include "character/items/ItemAppearance.hpp"

#include "wxl/abi/Db2.h"

#include <cstdint>
#include <vector>

namespace wxl_modern_m2::character::items
{
    /// The tables as one Source. Ready() reads them the first time (false, logged once, when a table the chain cannot
    /// do without is not read: ItemModifiedAppearance, ItemAppearance, ItemDisplayInfo).
    Source& Tables();
    bool Ready();

    /// The retail Item row's InventoryType of an item (12.1.7 item.db2), 0 when not read or absent.
    uint32_t RetailInventoryType(uint32_t itemId);

    /// The ItemAppearance.DisplayType of an item's appearance of modifier 0 (0xFFFFFFFF: none), and the inventory
    /// type it stands for (0: none); the slot of an item of neither a 3.3.5 row nor a retail Item row.
    uint32_t AppearanceDisplayType(uint32_t itemId);
    uint32_t InventoryTypeOfDisplayType(uint32_t displayType);

    /// The items of the CharacterLoadout rows of a purpose for a class and race (Racemask by the race's
    /// ChrRaces.PlayableRaceBit, else race - 1 up to 32), in the table's order; empty when not read.
    std::vector<uint32_t> LoadoutItems(uint32_t purpose, uint32_t classId, uint32_t race);

    /// A harness's own wxl.db2 table instead of the published service (null: the service); the tables are read again
    /// at the next item asked.
    void UseDb2(const WXL_Db2Api* table);
}
