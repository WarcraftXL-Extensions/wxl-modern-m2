// SPDX-License-Identifier: GPL-3.0-or-later
// The draw tally.

#include "lod/Track.hpp"

namespace wxl_modern_m2::lod
{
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
