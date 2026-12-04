// SPDX-License-Identifier: GPL-3.0-or-later
// A model file's texture table, device-free: whether an attached item model draws an object skin (texture type 2) at
// all, and its own textures.
//
// A retail display may name no object skin for its model: ItemDisplayInfo.ModelMaterialResourcesID 0 and no
// ItemDisplayInfoModelMatRes row of type 2 (12.1.7 tables deployed: display 184694 (item 206503's), models
// 16139 -> knife_1h_stratholme_d_03.m2 146313). Such a model's textures are all its own: type 0,
// their files in its TXID chunk (144336 armorreflect_hard_orange, 146312 knife_1h_stratholme_d_03). Of the 18 323
// names of the generated items' pool, 203 (1.11 %) have such a display, every file of them with no type 2 texture
// (measured).

#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace wxl_modern_m2::character::items::own
{
    /// A model's textures: their types (header textures 0x50, 16 bytes each, type at +0) and, for a chunked file,
    /// their FileDataIDs (TXID, one a texture; 0 where the type is not 0 or the file names none).
    struct Textures
    {
        std::vector<uint32_t> types;
        std::vector<uint32_t> files;
        bool readable = false;

        /// Whether a texture of the file is the object skin (type 2), the one AddLink replaces.
        bool ObjectSkin() const;
        /// The first of its own textures' FileDataIDs (0 when none).
        uint32_t FirstFile() const;
    };

    /// Read from a chunked (MD21, TXID) or plain (MD20) model file.
    Textures Read(const uint8_t* m2, size_t size);
}
