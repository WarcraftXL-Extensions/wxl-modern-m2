// SPDX-License-Identifier: GPL-3.0-or-later
// The skins whose index buffers were refilled from their wide submesh starts (render/WideIndices.cpp), for the mouse's
// triangle test (render/wide/Picking.cpp): each kept as it was then, its submeshes' starts copied, so that a test never
// reads a skin that may since have been freed, and forgotten when its skin goes (CM2Shared::~CM2Shared, a distance
// skin's release). The table was once 64 skins read through their pointers, never emptied.

#pragma once

#include <cstdint>
#include <vector>

namespace wxl_modern_m2::bind
{
    /// A submesh as the triangle test asks for it: its 16-bit start, its index count, and the start it is drawn from.
    struct WideRange
    {
        uint32_t start16 = 0;
        uint32_t count = 0;
        uint32_t wide = 0;
    };

    /// Keeps (or replaces) a skin's note: its triangle array and every submesh in the skin's order.
    void NoteWideSkin(const void* skin, const uint16_t* indices, uint32_t indexCount, std::vector<WideRange> submeshes);

    /// Forgets the note of a skin about to be freed (nothing when it has none).
    void ForgetWideSkin(const void* skin);

    /// The wide begin of a [begin, begin + count) range of a noted skin's triangle array that matches a submesh's 16-bit
    /// start and count (the first such submesh, in the skin's order), or null when the range is not one to move.
    const uint16_t* WidenedBegin(const uint16_t* begin, uint32_t count);

    /// Skins noted now (the log and the tests).
    uint32_t WideSkinCount();
}
