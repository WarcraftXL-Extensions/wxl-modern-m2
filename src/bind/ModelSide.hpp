// SPDX-License-Identifier: GPL-3.0-or-later
// What the client's shared model does not hold for a newer model: the buffer its MD20 block lies in, the file's
// size, the device's bone budget for its skins, its particles' extras, its skin's split, its distance skins, its
// skeleton files and the notes logged. 32 bytes a model.

#pragma once

#include <cstdint>
#include <span>

namespace wxl_modern_m2::bind
{
    /// One newer model's side state, kept from its load to its release.
    struct ModelSide
    {
        const void* shared = nullptr;  ///< the client's CM2Shared
        uint8_t* base = nullptr;       ///< the buffer read (AllocA16): the file starts 8 bytes in
        uint32_t fileSize = 0;         ///< the file's bytes, from base + 8
        uint16_t bones = 0;            ///< the device's bone budget its skins are instanced by
        uint16_t told = 0;             ///< which one-time notes were logged for this model (Note bits)
        struct ModelExtras* extras = nullptr; ///< what its particles read beside their records (bind/ModelExtras)
        struct SkinSplit* split = nullptr;    ///< its skin's sections split to the palette (bind/SkinSplit), or null
        struct LodLevels* lod = nullptr;      ///< its distance skins (lod/Levels), or null before they are looked at
        struct Skeleton* skeleton = nullptr;  ///< its skeleton files (bind/Skeleton), or null when it has none
    };
    static_assert(sizeof(ModelSide) == 32);

    /// The file read into a side's buffer.
    inline std::span<const uint8_t> FileOf(const ModelSide& side) { return {side.base + 8, side.fileSize}; }

    /// Notes logged once per model.
    enum Note : uint16_t
    {
        kNoteEffects = 1,   ///< effects past the client's drawn with its nearest
        kNoteTextures = 2,  ///< batches of more than two textures: drawn with their first two, or effect 3's with its third added
        kNoteNames = 4,     ///< a file named by FileDataID that no pack names
        kNoteGravity = 8,   ///< sideways gravity the client's emitter cannot take
        kNoteMultiTexture = 16, ///< particles of several textures drawn with their first
        kNoteParticleBlend = 32, ///< particle blend 7 drawn as the client's additive
        kNoteCameraFov = 64, ///< a camera without a field of view key
        kNoteInfluences = 128, ///< skin sections of no bone influences given their vertices' own
        kNoteFadeEffects = 256, ///< batches of edge-fade or depth-fade effects, undrawn while HideFadeEffects is on
        kNoteSplit = 512,       ///< skin sections split to the device's palette
        kNoteStandIn = 1024,    ///< effects past the client's three drawn with the nearest program it has
        kNoteLegacyFade = 2048, ///< edge-fade batches without an EDGF record faded by the older curve
        kNoteDecalHidden = 4096,     ///< projected decal batches not drawn (ProjectedDecals 0)
        kNoteDecalQuad = 8192,       ///< projected decal batches drawn as their quad (ProjectedDecals 1)
        kNoteDecalProjected = 16384, ///< projected decal batches projected onto the world (ProjectedDecals 2)
        kNoteRefraction = 32768,     ///< refraction particles not emitted, or drawn plain (RefractionParticles)
    };

    /// Adds a newer model's side (false when the table is full: the model is then refused, logged).
    bool AddModel(const void* shared, uint8_t* base, uint32_t fileSize);

    /// The side of a shared model, or null for the client's own models.
    ModelSide* FindModel(const void* shared);

    /// Forgets a shared model's side and hands back its buffer (null when it had none); `extras` gets its extras,
    /// `skeleton` its skeleton files (the caller frees them).
    uint8_t* RemoveModel(const void* shared, ModelExtras** extras = nullptr, struct Skeleton** skeleton = nullptr);

    /// Newer models alive (for the log and the tests).
    uint32_t ModelCount();
}
