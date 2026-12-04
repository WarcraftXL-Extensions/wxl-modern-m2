// SPDX-License-Identifier: GPL-3.0-or-later
// The arena's free ranges: first-fit takes and merging give-backs, sorted by offset. Not thread-safe.

#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace wxl_modern_m2
{
    class FreeList
    {
    public:
        struct Range
        {
            uint32_t offset = 0;
            uint32_t size = 0;
        };

        /// One free range of `size` bytes; room for `capacity` ranges before the list grows.
        void Reset(uint32_t size, size_t capacity)
        {
            m_ranges.clear();
            m_ranges.reserve(capacity);
            m_ranges.push_back({ 0, size });
        }

        /// First fit: the front of the first range large enough, or all of it when it fits exactly.
        bool Take(uint32_t need, uint32_t& offset)
        {
            for (size_t i = 0; i < m_ranges.size(); ++i)
            {
                Range& range = m_ranges[i];
                if (range.size < need) continue;
                offset = range.offset;
                if (range.size == need)
                    m_ranges.erase(m_ranges.begin() + static_cast<ptrdiff_t>(i));
                else
                {
                    range.offset += need;
                    range.size -= need;
                }
                return true;
            }
            return false;
        }

        /// Inserts a range in offset order and merges it with the neighbours it touches.
        void GiveBack(uint32_t offset, uint32_t size)
        {
            auto it = std::find_if(m_ranges.begin(), m_ranges.end(), [&](const Range& r) { return r.offset >= offset; });
            it = m_ranges.insert(it, Range{ offset, size });
            if (it != m_ranges.begin())
            {
                auto prev = it - 1;
                if (prev->offset + prev->size == it->offset)
                {
                    prev->size += it->size;
                    it = m_ranges.erase(it) - 1;
                }
            }
            auto next = it + 1;
            if (next != m_ranges.end() && it->offset + it->size == next->offset)
            {
                it->size += next->size;
                m_ranges.erase(next);
            }
        }

        const std::vector<Range>& Ranges() const { return m_ranges; }

    private:
        std::vector<Range> m_ranges;
    };
}
