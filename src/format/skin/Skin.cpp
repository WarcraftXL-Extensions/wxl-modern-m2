// SPDX-License-Identifier: GPL-3.0-or-later
// The arrays of a skin profile's header (SKIN), by header offset; newer skins add shadow batches at 0x30.
// A distance skin (_lodNN) has the same layout and is never read by the client.

#include "format/Tables.hpp"

namespace wxl_modern_m2::format::skin
{
    namespace
    {
        constexpr Handler Row(FileKind kind, uint32_t offset, uint32_t record, Destination d, const char* name)
        {
            return {kind, Scope::Header, offset, 0, 0, record, 0, CountOf::None, false, false, d, name};
        }

        constexpr auto C = Destination::Client;
        constexpr auto E = Destination::Extension;

        const Handler kSkin[] = {
            Row(FileKind::Skin, 0x04, 2, C, "VertexLookup"),
            Row(FileKind::Skin, 0x0C, 2, C, "Indices"),
            Row(FileKind::Skin, 0x14, 4, C, "BoneIndices"),
            Row(FileKind::Skin, 0x1C, 0x30, C, "Sections"),
            Row(FileKind::Skin, 0x24, 0x18, C, "Batches"),
            Row(FileKind::Skin, 0x30, 0x0C, E, "ShadowBatches"),
        };

        const Handler kLodSkin[] = {
            Row(FileKind::LodSkin, 0x04, 2, E, "LodVertexLookup"),
            Row(FileKind::LodSkin, 0x0C, 2, E, "LodIndices"),
            Row(FileKind::LodSkin, 0x14, 4, E, "LodBoneIndices"),
            Row(FileKind::LodSkin, 0x1C, 0x30, E, "LodSections"),
            Row(FileKind::LodSkin, 0x24, 0x18, E, "LodBatches"),
            Row(FileKind::LodSkin, 0x30, 0x0C, E, "LodShadowBatches"),
        };
    }

    std::span<const Handler> SkinHandlers() { return kSkin; }
    std::span<const Handler> LodSkinHandlers() { return kLodSkin; }
}
