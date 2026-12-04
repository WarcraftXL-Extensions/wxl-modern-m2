// SPDX-License-Identifier: GPL-3.0-or-later
// A model's batches' tag and the draw tally.

#include "lod/Track.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace wxl_modern_m2::lod
{
    uint32_t Tag(uint32_t level, fade::Role role, float mix, bool mirrored, float alpha)
    {
        if (!level && role == fade::Role::kNone)
            return 0;
        const uint32_t share = static_cast<uint32_t>(std::lround(std::clamp(mix, 0.0f, 1.0f) * 4095.0f));
        const uint32_t gone = static_cast<uint32_t>(std::lround((1.0f - std::clamp(alpha, 0.0f, 1.0f)) * 63.0f));
        return kTagMark | share << 12 | (mirrored ? 1u : 0u) << 10 | static_cast<uint32_t>(role) << 8 | gone << 2 | (level & 3);
    }

    Tagged Untag(uint32_t tag)
    {
        Tagged t;
        if ((tag & kTagMask) != kTagMark)
            return t;
        t.lod = true;
        t.level = tag & 3;
        t.alpha = 1.0f - static_cast<float>(tag >> 2 & 63) / 63.0f;
        t.role = static_cast<fade::Role>(tag >> 8 & 3);
        t.mirrored = (tag >> 10 & 1) != 0;
        t.mix = static_cast<float>(tag >> 12 & 0xFFF) / 4095.0f;
        return t;
    }

    void DrawTally::Add(uint64_t key, uint32_t maxInstances, bool combinable)
    {
        if (!combinable) {
            ++m_alone;
            return;
        }
        Group& g = m_groups[key];
        ++g.count;
        g.maxInstances = maxInstances ? maxInstances : 1;
    }

    void DrawTally::Clear()
    {
        m_groups.clear();
        m_alone = 0;
    }

    DrawTally::Result DrawTally::Count() const
    {
        Result r;
        r.draws = m_alone;
        for (const auto& [key, g] : m_groups) {
            if (g.count == 1) {
                ++r.draws;   // a combinable batch alone in its key: the client draws it as a single batch
                continue;
            }
            ++r.groups, r.grouped += g.count;
            r.draws += (g.count + g.maxInstances - 1) / g.maxInstances;
        }
        return r;
    }
}
