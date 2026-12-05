// SPDX-License-Identifier: GPL-3.0-or-later
// The roles of a batch in a cross-fade and the tag's fields as the draws read them, over the draw tag of the SDK
// (wxl/m2/DrawTag.hpp: its layout, the level in an element's index) that lod/Models.cpp writes into the client's
// elements. Device-free.

#pragma once

#include "wxl/m2/DrawTag.hpp"

#include <cstdint>

namespace wxl_modern_m2::render::drawtag
{
    /// What a draw is in a cross-fade: not in one, the level coming in, the level going out (the tag's role values).
    enum class Role : uint8_t { kNone, kEnter, kLeave };
    static_assert(static_cast<uint32_t>(Role::kNone) == ::wxl::m2::drawtag::kRoleNone);

    /// The tag a batch carries to the draw (M2Element::m_doodadKey); 0 for the base outside a fade (the client's draw
    /// untouched). `alpha` is the model's own fade the screen door also keeps (1: the whole model).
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

    /// The level of an element's index, for the late fog's kinds.
    using ::wxl::m2::drawtag::LevelOfIndex;
}
