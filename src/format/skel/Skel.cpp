// SPDX-License-Identifier: GPL-3.0-or-later
// The chunks of a skeleton file (.skel): what newer models moved out of MD20, offsets from each chunk's data.

#include "format/Tables.hpp"

namespace wxl_modern_m2::format::skel
{
    namespace
    {
        constexpr uint32_t T(const char (&text)[5]) { return wxl::formats::Tag(text, wxl::formats::TagOrder::AsRead); }

        constexpr Handler Row(const char (&tag)[5], uint32_t record, uint32_t fixed, Destination d, const char* name)
        {
            return {FileKind::Skel, Scope::Chunk, T(tag), 0, 0, record, fixed, CountOf::None, false, false, d, name};
        }

        constexpr auto C = Destination::Client;
        constexpr auto E = Destination::Extension;

        const Handler kSkel[] = {
            Row("SKL1", 0, 0, C, "SkeletonHeader"),
            Row("SKA1", 0, 0, C, "SkeletonAttachments"),
            Row("SKB1", 0, 0, C, "SkeletonBones"),
            Row("SKS1", 0, 0, C, "SkeletonSequences"),
            Row("SKPD", 0, 16, C, "SkeletonParent"),
            Row("AFID", 8, 0, C, "SkeletonAnimFileIds"),
            Row("BFID", 4, 0, E, "SkeletonBoneFileIds"),
        };
    }

    std::span<const Handler> SkelHandlers() { return kSkel; }
}
