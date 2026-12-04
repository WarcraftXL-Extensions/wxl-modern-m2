// SPDX-License-Identifier: GPL-3.0-or-later
// A character's skinned model (ChrCustomizationSkinnedModel: a collection file, an M2 of its own whose sections are a
// character's horns, blindfolds, mechanical limbs) follows the character's skeleton: which of the character's bones
// each of its bones is. Nothing here calls the client.
//
// Read from the 12.1.7 files (the mechagnomes' collections_mechagnome_mg_m/f.m2 against mechagnomemale/female.m2, the
// night elves' and blood elves' 7760202 to 7760205 against their _hd models): a collection file holds a part of the
// character's bones in its own MD20 block (37 to 67 of 200 to 252), under other indices (5 to 8 at the same index),
// each with the name CRC (M2CompBone +0x0C) of exactly one bone of the character, at the same pivot to the last bit,
// under the same parent; none has a key of its own (one sequence, no track). Its vertices use 29 to 58 of them.

#pragma once

#include "client/Types.hpp"

#include <cstdint>
#include <vector>

namespace wxl_modern_m2::character::skinned
{
    /// No bone of the character: the character's own matrix is taken.
    inline constexpr uint16_t kNoBone = 0xFFFF;

    /// Each bone of a skinned model as a bone of its character.
    struct Remap
    {
        std::vector<uint16_t> bone; ///< by the skinned model's bone: the character's, or kNoBone
        uint32_t byName = 0;        ///< matched by their name CRC alone (one bone of the character has it)
        uint32_t byPivot = 0;       ///< their CRC shared by several of the character's bones: the nearest pivot taken
        uint32_t byParent = 0;      ///< of no name in the character: their nearest matched ancestor's bone
        uint32_t none = 0;          ///< of no name and no matched ancestor: kNoBone
    };

    /// The remap of a skinned model's bones (`child`, `childCount`) onto a character's (`parent`, `parentCount`), by
    /// the bones' name CRC; a CRC several of the character's bones share takes the one whose pivot is nearest; a bone
    /// the character does not name takes what its nearest matched ancestor in the skinned model took.
    Remap BuildRemap(const client::M2CompBone* child, uint32_t childCount, const client::M2CompBone* parent, uint32_t parentCount);

    /// The skinned model's bone matrices from the character's of this frame: matrix i is the character's matrix
    /// `remap.bone[i]`, or `root` (the character's own matrix) for kNoBone and for an index past `parentCount`.
    void CopyBones(client::C44Matrix* childMatrices, uint32_t childCount, const client::C44Matrix* parentMatrices, uint32_t parentCount,
                   const client::C44Matrix& root, const Remap& remap);
}
