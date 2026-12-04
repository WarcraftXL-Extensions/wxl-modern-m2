// SPDX-License-Identifier: GPL-3.0-or-later
// The tag a batch carries to the draw, and the level a mesh batch is drawn at: what lod/Models.cpp writes into the
// client's elements and the draws read back. Device-free.

#pragma once

#include <cstdint>

namespace wxl_modern_m2::render::drawtag
{
    /// What a draw is in a cross-fade: not in one, the level coming in, the level going out.
    enum class Role : uint8_t { kNone, kEnter, kLeave };

    /// The tag a batch carries to the draw (M2Element::m_doodadKey): a mark, the level (2 bits), the model's alpha the
    /// screen door also keeps (6 bits, 1 - alpha: 0 for a whole model), the role, the mirror and the
    /// mix on 12 bits; 0 for the base outside a fade (the client's draw untouched).
    inline constexpr uint32_t kTagMark = 0xA5000000u, kTagMask = 0xFF000000u;
    uint32_t Tag(uint32_t level, Role role, float mix, bool mirrored, float alpha = 1.0f);
    struct Tagged
    {
        bool lod = false;
        uint32_t level = 0;
        Role role = Role::kNone;
        float mix = 1.0f;
        bool mirrored = false;
        float alpha = 1.0f;   ///< the model's own fade, kept by the same screen door (1: the whole model)
    };
    Tagged Untag(uint32_t tag);

    /// The level a mesh batch is drawn at, in its element's index (M2Element::m_index): the batch's index in the low half,
    /// the level in the high one. The client's doodad hash and sort read the index (Wow.exe 0x0081CC50, 0x0081E5C0), so
    /// models at one level are combined with one another, never with another level's; nothing else of the draw reads it
    /// for a mesh batch (CM2SceneRender::Draw dispatches by type, DrawBatch and DrawBatchDoodad read the batch and section).
    inline uint32_t LevelIndex(uint32_t batch, uint32_t level) { return batch | level << 16; }
    inline uint32_t LevelOfIndex(uint32_t index) { return index >> 16; }
}
