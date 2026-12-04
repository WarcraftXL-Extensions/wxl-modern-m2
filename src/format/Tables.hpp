// SPDX-License-Identifier: GPL-3.0-or-later
// Every handler table, one per file kind and version; a new version is a new table in its kind's folder.

#pragma once

#include "format/Chunk.hpp"

#include "wxl/formats/Chunks.hpp"

namespace wxl_modern_m2::format
{
    /// The tag a raw key file (the client's .anim, no chunks) is counted under: the whole file is one block.
    inline constexpr uint32_t kRawAnim = 0;

    namespace md21 { std::span<const Handler> ModelHandlers(); }
    namespace md20
    {
        std::span<const Handler> HeaderV264Handlers();
        std::span<const Handler> HeaderV272Handlers();
    }
    namespace skin
    {
        std::span<const Handler> SkinHandlers();
        std::span<const Handler> LodSkinHandlers();
    }
    namespace anim { std::span<const Handler> AnimHandlers(); }
    namespace skel { std::span<const Handler> SkelHandlers(); }
    namespace bone { std::span<const Handler> BoneHandlers(); }
    namespace phys { std::span<const Handler> PhysHandlers(); }

    /// The handler of a chunk id (or header array offset) in a file kind, scope and version, or null.
    const Handler* Find(FileKind kind, Scope scope, uint32_t tag, uint32_t version);

    /// Calls fn(const Handler&) for every handler of every table.
    template <class Fn>
    void EachHandler(Fn&& fn)
    {
        for (auto table : {md21::ModelHandlers(), md20::HeaderV264Handlers(), md20::HeaderV272Handlers(),
                           skin::SkinHandlers(), skin::LodSkinHandlers(), anim::AnimHandlers(), skel::SkelHandlers(),
                           bone::BoneHandlers(), phys::PhysHandlers()})
            for (const Handler& h : table)
                fn(h);
    }

    /// The kind of a file by its name (x.m2, x00.skin, x_lod01.skin, x0001-00.anim...), false for another file.
    bool KindOf(const char* name, FileKind& kind);

    /// How the kind's chunk tags are stored: physics reversed, the model files as read.
    wxl::formats::TagOrder TagOrderOf(FileKind kind);
}
