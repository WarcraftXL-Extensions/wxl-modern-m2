// SPDX-License-Identifier: GPL-3.0-or-later
// The chunks of a chunked model (MD21), versions 272 to 274: layouts held over the whole corpus.

#include "format/Tables.hpp"

namespace wxl_modern_m2::format::md21
{
    namespace
    {
        constexpr uint32_t T(const char (&text)[5]) { return wxl::formats::Tag(text, wxl::formats::TagOrder::AsRead); }

        constexpr Handler Chunk(const char (&tag)[5], uint32_t record, uint32_t fixed, CountOf count, bool padded,
                                bool array, Destination destination, const char* name)
        {
            return {FileKind::Model, Scope::Chunk, T(tag), 272, 274, record, fixed, count, padded, array, destination, name};
        }

        constexpr auto C = Destination::Client;
        constexpr auto E = Destination::Extension;
        using N = CountOf;

        const Handler kModel[] = {
            Chunk("MD21", 0, 0, N::None, false, false, C, "ModelData"),
            Chunk("SFID", 4, 0, N::SkinProfilesAtLeast, false, false, C, "SkinFileIds"),
            Chunk("TXID", 4, 0, N::Textures, false, false, C, "TextureFileIds"),
            Chunk("AFID", 8, 0, N::None, false, false, C, "AnimFileIds"),
            Chunk("SKID", 0, 4, N::None, false, false, C, "SkeletonFileId"),
            Chunk("GPID", 4, 0, N::Particles, false, false, C, "ParticleGeometryModelIds"),
            Chunk("RPID", 4, 0, N::Particles, false, false, C, "ParticleRecursionModelIds"),
            Chunk("EXPT", 12, 0, N::Particles, false, false, C, "ParticleExtrasV1"),
            Chunk("EXP2", 0x1C, 0, N::Particles, true, true, C, "ParticleExtras"),
            Chunk("BFID", 4, 0, N::None, false, false, E, "BoneFileIds"),
            Chunk("PFID", 0, 4, N::None, false, false, E, "PhysicsFileId"),
            Chunk("PFDC", 0, 0, N::None, false, false, E, "InlinePhysics"),
            Chunk("LDV1", 0, 16, N::None, false, false, E, "LodData"),
            Chunk("TXAC", 2, 0, N::MaterialsAndParticles, false, false, E, "MaterialExtras"),
            Chunk("PGD1", 2, 0, N::Particles, true, true, E, "ParticleGeosets"),
            Chunk("PABC", 2, 0, N::None, true, true, E, "ParentSequenceBlacklist"),
            Chunk("PADC", 0x14, 0, N::None, true, true, E, "ParentTextureWeights"),
            Chunk("PSBC", 0x1C, 0, N::None, true, true, E, "ParentSequenceBounds"),
            Chunk("PEDC", 0x0C, 0, N::None, true, true, E, "ParentEventTracks"),
            Chunk("EDGF", 0x18, 0, N::None, true, false, E, "EdgeFade"),
            Chunk("NERF", 0, 16, N::None, false, false, E, "AlphaByDistance"),
            Chunk("DETL", 12, 0, N::Lights, true, false, E, "LightDetails"),
            Chunk("TEXL", 16, 0, N::Lights, false, false, E, "TexturedLights"),
            Chunk("DBOC", 16, 0, N::None, false, false, E, "Dboc"),
            Chunk("AFRA", 16, 0, N::None, false, false, E, "Afra"),
            Chunk("DPIV", 32, 0, N::None, false, false, E, "Dpiv"),
            Chunk("PCOL", 0, 0, N::None, false, false, E, "HousingCollision"),
            Chunk("WFV1", 0, 16, N::None, false, false, E, "WaterfallV1"),
            Chunk("WFV2", 0, 64, N::None, false, false, E, "WaterfallV2"),
            Chunk("WFV3", 0, 0, N::None, false, false, E, "WaterfallV3"),
        };
    }

    std::span<const Handler> ModelHandlers() { return kModel; }
}
