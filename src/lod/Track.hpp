// SPDX-License-Identifier: GPL-3.0-or-later
// A model's level over the frames, device-free: the level shown (wxl/lod/Blend.hpp), and the tag its batches carry to the
// draw. lod/Models.cpp moves it once a model a frame; the tests walk the rule on made-up distances.

#pragma once

#include "lod/Fade.hpp"

#include "wxl/lod/Blend.hpp"

#include <cstdint>
#include <unordered_map>

namespace wxl_modern_m2::lod
{
    /// A model's level over the frames: the level shown with its fraction (wxl/lod/Blend.hpp), moved once a frame.
    struct Track
    {
        ::wxl::lod::blend::Shown shown;
        uint64_t frame = 0;   ///< the frame it was last moved in (a model listed twice in a frame moves once)
    };

    /// The tag a batch carries to the draw (M2Element::m_doodadKey): a mark, the level (2 bits), the model's alpha the
    /// screen door also keeps (6 bits, 1 - alpha: 0 for a whole model, lod/FadeAlpha.hpp), the role, the mirror and the
    /// mix on 12 bits; 0 for the base outside a fade (the client's draw untouched).
    inline constexpr uint32_t kTagMark = 0xA5000000u, kTagMask = 0xFF000000u;
    uint32_t Tag(uint32_t level, fade::Role role, float mix, bool mirrored, float alpha = 1.0f);
    struct Tagged
    {
        bool lod = false;
        uint32_t level = 0;
        fade::Role role = fade::Role::kNone;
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

    /// The draws a frame's mesh batches make, as the client makes them (CM2Scene::Animate, DrawBatchDoodad): the batches
    /// of one key combined into draws of at most `maxInstances` copies each (the instances of their skin), a key of one
    /// batch drawn alone, the batches that cannot combine (transparent, projected, a fade's) one draw each.
    class DrawTally
    {
    public:
        void Add(uint64_t key, uint32_t maxInstances, bool combinable);
        void Clear();
        struct Result
        {
            uint64_t draws = 0, groups = 0, grouped = 0;   ///< draws; keys of two batches or more, and their batches
        };
        Result Count() const;

    private:
        struct Group
        {
            uint32_t count = 0, maxInstances = 1;
        };
        std::unordered_map<uint64_t, Group> m_groups;
        uint64_t m_alone = 0;
    };
}
