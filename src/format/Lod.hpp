// SPDX-License-Identifier: GPL-3.0-or-later
// A newer model's levels of detail as its files give them: the LDV1 chunk, its distance skins named after its skin
// profiles in SFID, and a distance skin held to the profile it stands in for. Device-free (no client type).

#pragma once

#include <cstdint>
#include <span>

namespace wxl_modern_m2::format::lod
{
    /// LDV1 (16 bytes): the field names are the documented ones where there are any.
    struct LodData
    {
        uint16_t flags = 0;              ///< unnamed (0, 4, 8, 12 in the corpus)
        uint16_t count = 1;              ///< levels, the base included (the highest level is count - 1)
        float factor = 0.0f;             ///< unnamed, read by fmaxf(fminf(740 / f, 5), 0.5) (purpose unknown)
        uint8_t particleBoneLod[4] = {}; ///< per level, the shift of the bone flag that hides an emitter
        uint32_t tail = 0;               ///< unnamed
    };

    /// The chunk read; false when it is not 16 bytes.
    bool ReadLodData(std::span<const uint8_t> chunk, LodData& out);

    /// The formula on the factor: clamp(740 / f, 0.5, 5), 1 without a positive factor. Used as a scale of the
    /// distances (the setting LodFileScale, off by default); what the client does with it is not confirmed.
    float FileScale(const LodData& d);

    /// The levels a model has, the base included: 1 + its distance skins (SFID's ids past its `views` skin profiles,
    /// the lod skin file data ids), no more than LDV1's count when it has one (a model of 3,586 in the corpus has
    /// one distance skin more than LDV1 counts; none has fewer). At most kMaxLevels.
    inline constexpr uint32_t kMaxLevels = 4;
    uint32_t LevelCount(const LodData* d, uint32_t sfidCount, uint32_t views);

    /// The index in SFID of level `level`'s skin (1 or more): past the profiles (the files are named "_lod%02d.skin", from 1).
    inline uint32_t SkinIndex(uint32_t views, uint32_t level) { return views + level - 1; }

    /// The bone flags whose emitters are not drawn at `level` (LDV1: 0x10000 << particleBoneLod[level],
    /// 0x10000 << (level - 1) without LDV1; none at the base).
    uint32_t ParticleBoneMask(const LodData* d, uint32_t level);

    /// A skin file's arrays (header offsets 0x04 to 0x24, as the client's M2SkinProfile; offsets from the file).
    struct SkinArrays
    {
        uint32_t vertices = 0, verticesAt = 0;
        uint32_t indices = 0, indicesAt = 0;
        uint32_t bones = 0, bonesAt = 0;
        uint32_t sections = 0, sectionsAt = 0;
        uint32_t batches = 0, batchesAt = 0;
        /// Header 0x2C: in a profile the bone budget it was made for (0 in newer ones); in a distance skin the first of
        /// the model's vertices its lookup counts from (its level's vertices follow the levels before it in the
        /// model's vertex array: every distance skin of the corpus, none of its profiles). The documented header calls
        /// it an offset into the model's vertex data where the lod data starts.
        uint32_t vertexOffset = 0;
    };
    /// The arrays of a skin file ('SKIN' first), false when one lies outside the file.
    bool ReadSkin(std::span<const uint8_t> file, SkinArrays& out);

    /// Why a distance skin cannot stand in for the profile.
    enum class Mismatch : uint8_t
    {
        None,
        Unreadable,     ///< not a skin, or an array outside the file
        Sections,       ///< not the profile's section count, or a section of another geoset
        Batches,        ///< not the profile's batch count, or a batch of another material, texture, colour, effect...
        Ranges,         ///< a section's vertices or triangles outside the skin's arrays, a vertex outside the model
        Palette,        ///< a section with more bones than the device's palette (the distance skin is not split)
        Wide,           ///< past the client's 16-bit draw (more than 65,535 vertices or indices, a wide start)
    };
    const char* MismatchText(Mismatch m);

    /// A skin's records where they lie (a file's, or a skin the client set up): sections (0x30 bytes each), batches
    /// (0x18 bytes each), and the counts of its vertex, index and bone arrays.
    struct Records
    {
        const uint8_t* sections = nullptr;
        uint32_t sectionCount = 0;
        const uint8_t* batches = nullptr;
        uint32_t batchCount = 0;
        uint32_t vertices = 0, indices = 0, bones = 0;
        /// The vertex lookup, the first model vertex it counts from and the model's vertex count: each looked-up vertex
        /// inside the model, on 16 bits (no check without a lookup or a count).
        const uint8_t* lookup = nullptr;
        uint32_t vertexOffset = 0, modelVertices = 0;
    };
    /// Match on the records: `base` holds the profile's sections and batches as the file gives them (the ones a skin
    /// split appends left out), `level` the distance skin's.
    Mismatch MatchRecords(const Records& base, const Records& level, uint32_t palette);

    /// The copies of a skin one instanced draw may hold, as CM2Shared::InitializeSkinProfile sizes a profile's (Wow.exe
    /// 0x00837A40): as many as its 16-bit indices address (0x10000 / indices), and the device's bone budget over each
    /// section's bones (`sections`: the skin's section records); at least 1.
    uint32_t MaxInstances(uint32_t indices, const uint8_t* sections, uint32_t sectionCount, uint32_t budget);

    /// Whether `level` (a distance skin file) draws as `base` (the profile's file) does, but for its triangles: the
    /// same sections by geoset and the same batches field for field (shader, section, material, layer, textures,
    /// coordinates, colour, weights, transforms, flags, priority), so its batches take the profile's lighting,
    /// materials and effects. Over the 10,276 distance skins of the corpus, all but 6 (one sky, a texture transform)
    /// are such a match. `palette`: the bones a section may have (0: no limit); `modelVertices`: the model's vertex count
    /// its looked-up vertices are held to (0: not checked).
    Mismatch Match(std::span<const uint8_t> base, std::span<const uint8_t> level, uint32_t palette, uint32_t modelVertices = 0);
}
