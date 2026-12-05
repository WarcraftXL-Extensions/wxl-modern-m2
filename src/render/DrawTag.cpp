// SPDX-License-Identifier: GPL-3.0-or-later
// The tag a model's batches carry to the draw.

#include "render/DrawTag.hpp"

namespace wxl_modern_m2::render::drawtag
{
    namespace tag = ::wxl::m2::drawtag;

    uint32_t Tag(uint32_t level, Role role, float mix, bool mirrored, float alpha)
    {
        if (!level && role == Role::kNone)
            return 0;
        return tag::Pack(level, static_cast<uint32_t>(role), tag::MixSteps(mix), mirrored, tag::GoneSteps(alpha));
    }

    Tagged Untag(uint32_t key)
    {
        Tagged t;
        if (!tag::IsTag(key))
            return t;
        t.lod = true;
        t.level = tag::Level(key);
        t.alpha = tag::Alpha(key);
        t.role = static_cast<Role>(tag::Role(key));
        t.mirrored = tag::Mirrored(key);
        t.mix = tag::MixShare(key);
        return t;
    }
}
