// SPDX-License-Identifier: GPL-3.0-or-later
// The level rule: starts by distance and radius, hysteresis on the way down, the nearest ready level.

#include "lod/Select.hpp"

#include <algorithm>

namespace wxl_modern_m2::lod
{
    float Start(const Thresholds& t, uint32_t level, float radius, float scale)
    {
        const uint32_t k = std::clamp<uint32_t>(level, 1, 3) - 1;
        const float fogNear = FogNear(t, k);
        const float start = std::max(fogNear >= 0.0f ? fogNear : t.minimum[k], t.factor[k] * radius) * (scale > 0.0f ? scale : 1.0f);
        // None past the fog's start in its rule.
        return t.fog > 0.0f ? std::min(start, t.fog) : start;
    }

    uint32_t Select(const Thresholds& t, float distance, float radius, uint32_t levels, uint32_t current, float scale)
    {
        if (levels <= 1)
            return 0;
        levels = std::min(levels, kMaxLevels);
        current = std::min(current, levels - 1);
        uint32_t up = 0;
        for (uint32_t level = 1; level < levels; ++level)
            if (distance + t.lead > Start(t, level, radius, scale))
                up = level;
        if (up >= current)
            return up;
        // Going down: the highest level at or below the current one whose band the distance is still in.
        uint32_t down = 0;
        for (uint32_t level = 1; level <= current; ++level)
            if (distance > t.hysteresis * Start(t, level, radius, scale))
                down = level;
        return down;
    }

    uint32_t Available(uint32_t wanted, uint32_t ready)
    {
        ready |= 1;
        while (wanted && !(ready >> wanted & 1))
            --wanted;
        return wanted;
    }

    bool Sanitize(Thresholds& t)
    {
        bool same = true;
        for (uint32_t k = 0; k < 3; ++k)
        {
            if (!(t.minimum[k] >= 0.0f))
                t.minimum[k] = 0.0f, same = false;
            if (!(t.factor[k] >= 0.0f))
                t.factor[k] = 0.0f, same = false;
            if (k && t.minimum[k] < t.minimum[k - 1])
                t.minimum[k] = t.minimum[k - 1], same = false;
            if (k && t.factor[k] < t.factor[k - 1])
                t.factor[k] = t.factor[k - 1], same = false;
        }
        if (!(t.hysteresis > 0.0f && t.hysteresis <= 1.0f))
            t.hysteresis = t.hysteresis > 1.0f ? 1.0f : 0.85f, same = false;
        for (uint32_t k = 0; k < 3; ++k) {
            if (!(t.view[k] >= 0.0f))
                t.view[k] = 0.0f, same = false;
            if (k && t.view[k] < t.view[k - 1])
                t.view[k] = t.view[k - 1], same = false;
        }
        if (!(t.fog >= 0.0f))
            t.fog = 0.0f, same = false;
        if (!(t.lead >= 0.0f))
            t.lead = 0.0f, same = false;
        return same;
    }
}
