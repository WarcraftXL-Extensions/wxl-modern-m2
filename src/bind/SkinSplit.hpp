// SPDX-License-Identifier: GPL-3.0-or-later
// Skin sections with more bones than the device's palette, split once at load into parts that fit: each part a run
// of the section's triangles with its own bone list, its vertices' bone indices made its own. The new arrays live in
// a side block; the skin and the model's bone lookup point to them.

#pragma once

#include "client/Types.hpp"

#include <cstdint>

namespace wxl_modern_m2::bind
{
    /// One section split: the section itself became the first part, the others follow in the skin's sections.
    struct SplitSection
    {
        uint16_t section = 0;    ///< the section's index (its first part)
        uint16_t firstExtra = 0; ///< the index of its second part, when it has more than one
        uint16_t parts = 0;      ///< how many parts it became
    };

    /// A skin's split: the block its arrays moved to, the model's bone lookup before it, what was split.
    struct SkinSplit
    {
        uint32_t bytes = 0;               ///< the block's size, for the memory budget
        uint32_t originalCombos = 0;      ///< the bone lookup's pointer before the split (restored on a new skin)
        uint32_t originalComboCount = 0;
        uint32_t sectionCount = 0;        ///< how many sections were split
        SplitSection* sections = nullptr; ///< each of them
        uint32_t parts = 0;               ///< the parts they became
        const client::M2Batch* batches = nullptr; ///< the skin's batches after the split (the block's)
        uint32_t batchCount = 0;          ///< how many: the skin's own, then the parts' copies
        const uint16_t* origins = nullptr; ///< per batch, the skin's own batch it is (itself) or was copied from
    };

    /// The skin batch a batch of a split skin stands for: itself, or for a part's copy the batch it was copied from.
    /// `batch` outside the split's batches is returned as it is.
    const client::M2Batch* OriginOf(const SkinSplit* split, const client::M2Batch* batch);

    /// Why a skin was not split.
    enum class SplitRefusal
    {
        None,        ///< split, or nothing to split
        TooMany,     ///< its parts would take the skin's vertices or the bone lookup past 16 bits
        LayerApart,  ///< a layered batch of the section rests on a batch of another section
        BadIndex,    ///< a vertex names a bone past its section's list
    };

    /// Splits every section of `skin` with more than `palette` bones. Null when there is none (nothing changed);
    /// else the split, the skin's arrays and `data`'s bone lookup moved to its block. On a refusal nothing is
    /// changed, `why` says why.
    SkinSplit* SplitSkin(client::M2Data& data, client::M2SkinProfile& skin, uint32_t palette, SplitRefusal& why);

    /// Puts back the model's bone lookup (the skin's arrays go with the skin) and frees the split.
    void UndoSplit(client::M2Data& data, SkinSplit* split);

    /// Frees the split's block (the model goes with it).
    void FreeSplit(SkinSplit* split);

    /// The text a refusal is logged with.
    const char* SplitRefusalText(SplitRefusal why);
}
