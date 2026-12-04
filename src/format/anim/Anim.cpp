// SPDX-License-Identifier: GPL-3.0-or-later
// A sequence's key file: the client's raw layout (one block of keys), or newer chunks around it.

#include "format/Tables.hpp"

namespace wxl_modern_m2::format::anim
{
    namespace
    {
        constexpr uint32_t T(const char (&text)[5]) { return wxl::formats::Tag(text, wxl::formats::TagOrder::AsRead); }

        constexpr Handler Row(uint32_t tag, const char* name)
        {
            return {FileKind::Anim, Scope::Chunk, tag, 0, 0, 0, 0, CountOf::None, false, false, Destination::Client, name};
        }

        const Handler kAnim[] = {
            Row(kRawAnim, "AnimKeys"),
            Row(T("AFM2"), "ModelAnimKeys"),
            Row(T("AFSA"), "AttachmentAnimKeys"),
            Row(T("AFSB"), "BoneAnimKeys"),
        };
    }

    std::span<const Handler> AnimHandlers() { return kAnim; }
}
