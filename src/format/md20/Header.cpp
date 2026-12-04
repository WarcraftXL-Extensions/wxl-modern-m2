// SPDX-License-Identifier: GPL-3.0-or-later
// The arrays of the MD20 header, by the header offset of each: the client's version 264, and 272 to 274 where
// cameras (0x74) and particles (0x1EC) are longer. Particles are 0x1EC from 264 too when the header sets 0x200.

#include "format/Tables.hpp"

namespace wxl_modern_m2::format::md20
{
    namespace
    {
        struct Array
        {
            uint32_t offset;
            uint32_t record;
            const char* name;
        };

        // Records the client and newer models lay out alike.
        constexpr Array kShared[] = {
            {0x08, 1, "Name"},                     {0x14, 4, "GlobalLoops"},
            {0x1C, 0x40, "Sequences"},             {0x24, 2, "SequenceLookup"},
            {0x2C, 0x58, "Bones"},                 {0x34, 2, "KeyBoneLookup"},
            {0x3C, 0x30, "Vertices"},              {0x48, 0x28, "Colors"},
            {0x50, 0x10, "Textures"},              {0x58, 0x14, "TextureWeights"},
            {0x60, 0x3C, "TextureTransforms"},     {0x68, 2, "TextureReplacements"},
            {0x70, 4, "Materials"},                {0x78, 2, "BoneCombos"},
            {0x80, 2, "TextureCombos"},            {0x88, 2, "TextureCoordCombos"},
            {0x90, 2, "TextureWeightCombos"},      {0x98, 2, "TextureTransformCombos"},
            {0xD8, 2, "CollisionIndices"},         {0xE0, 12, "CollisionPositions"},
            {0xE8, 12, "CollisionNormals"},        {0xF0, 0x28, "Attachments"},
            {0xF8, 2, "AttachmentLookup"},         {0x100, 0x24, "Events"},
            {0x108, 0x9C, "Lights"},               {0x118, 2, "CameraLookup"},
            {0x120, 0xB0, "Ribbons"},              {0x130, 2, "TextureCombinerCombos"},
        };

        constexpr size_t kSharedCount = sizeof kShared / sizeof kShared[0];

        template <size_t N>
        struct Table
        {
            Handler rows[N];
        };

        constexpr Handler Row(uint16_t from, uint16_t to, uint32_t offset, uint32_t record, const char* name)
        {
            return {FileKind::Model, Scope::Header, offset, from, to, record, 0, CountOf::None, false, false,
                    Destination::Client, name};
        }

        constexpr Table<kSharedCount + 2> Make(uint16_t from, uint16_t to, uint32_t camera, uint32_t particle)
        {
            Table<kSharedCount + 2> t{};
            for (size_t i = 0; i < kSharedCount; ++i)
                t.rows[i] = Row(from, to, kShared[i].offset, kShared[i].record, kShared[i].name);
            t.rows[kSharedCount] = Row(from, to, 0x110, camera, "Cameras");
            t.rows[kSharedCount + 1] = Row(from, to, 0x128, particle, "Particles");
            return t;
        }

        constexpr auto kV264 = Make(264, 264, 0x64, 0x1DC);
        constexpr auto kV272 = Make(272, 274, 0x74, 0x1EC);
    }

    std::span<const Handler> HeaderV264Handlers() { return kV264.rows; }
    std::span<const Handler> HeaderV272Handlers() { return kV272.rows; }
}
