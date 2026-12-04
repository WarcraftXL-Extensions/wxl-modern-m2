// SPDX-License-Identifier: GPL-3.0-or-later
// A model's level over the frames, device-free: the level shown (wxl/lod/Blend.hpp), and the tally of the draws a frame's
// batches make. lod/Models.cpp moves the level once a model a frame; the tests walk the rule on made-up distances.

#pragma once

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
