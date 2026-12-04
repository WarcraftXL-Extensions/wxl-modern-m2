// SPDX-License-Identifier: GPL-3.0-or-later
// The chunks of a bone set file (.bone), version 1: after the version dword, bone ids and their matrices.

#include "format/Tables.hpp"

namespace wxl_modern_m2::format::bone
{
    namespace
    {
        constexpr uint32_t T(const char (&text)[5]) { return wxl::formats::Tag(text, wxl::formats::TagOrder::AsRead); }

        const Handler kBone[] = {
            {FileKind::Bone, Scope::Chunk, T("BIDA"), 1, 1, 2, 0, CountOf::None, false, false, Destination::Extension, "BoneIds"},
            {FileKind::Bone, Scope::Chunk, T("BOMT"), 1, 1, 64, 0, CountOf::None, false, false, Destination::Extension, "BoneMatrices"},
        };
    }

    std::span<const Handler> BoneHandlers() { return kBone; }
}
