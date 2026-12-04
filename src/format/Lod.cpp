// SPDX-License-Identifier: GPL-3.0-or-later
// LDV1, the distance skins' places in SFID, and a distance skin held to its profile.

#include "format/Lod.hpp"

#include <algorithm>
#include <cstring>

namespace wxl_modern_m2::format::lod
{
    namespace
    {
        uint32_t U32(std::span<const uint8_t> b, size_t at)
        {
            uint32_t v = 0;
            std::memcpy(&v, b.data() + at, 4);
            return v;
        }
        uint16_t U16(std::span<const uint8_t> b, size_t at)
        {
            uint16_t v = 0;
            std::memcpy(&v, b.data() + at, 2);
            return v;
        }

        constexpr uint32_t kSectionSize = 0x30, kBatchSize = 0x18;
    }

    bool ReadLodData(std::span<const uint8_t> chunk, LodData& out)
    {
        if (chunk.size() != 16)
            return false;
        out.flags = U16(chunk, 0);
        out.count = U16(chunk, 2);
        std::memcpy(&out.factor, chunk.data() + 4, 4);
        std::memcpy(out.particleBoneLod, chunk.data() + 8, 4);
        out.tail = U32(chunk, 12);
        return true;
    }

    float FileScale(const LodData& d)
    {
        if (!(d.factor > 0.0f))
            return 1.0f;
        return std::max(std::min(740.0f / d.factor, 5.0f), 0.5f);
    }

    uint32_t LevelCount(const LodData* d, uint32_t sfidCount, uint32_t views)
    {
        if (sfidCount <= views)
            return 1;
        uint32_t levels = 1 + (sfidCount - views);
        if (d && d->count >= 1)
            levels = std::min<uint32_t>(levels, d->count);
        return std::min(levels, kMaxLevels);
    }

    uint32_t ParticleBoneMask(const LodData* d, uint32_t level)
    {
        if (level < 1 || level >= kMaxLevels)
            return 0;
        const uint32_t shift = d ? d->particleBoneLod[level] : level - 1;
        return shift < 16 ? 0x10000u << shift : 0;
    }

    bool ReadSkin(std::span<const uint8_t> file, SkinArrays& out)
    {
        if (file.size() < 0x2C || std::memcmp(file.data(), "SKIN", 4) != 0)
            return false;
        uint32_t* const fields[] = {&out.vertices, &out.verticesAt, &out.indices, &out.indicesAt, &out.bones, &out.bonesAt,
                                    &out.sections, &out.sectionsAt, &out.batches, &out.batchesAt};
        for (uint32_t k = 0; k < 10; ++k)
            *fields[k] = U32(file, 4 + 4 * k);
        out.vertexOffset = U32(file, 0x2C);
        const uint64_t size = file.size();
        auto inside = [&](uint32_t count, uint32_t at, uint32_t record) { return !count || at + uint64_t(count) * record <= size; };
        return inside(out.vertices, out.verticesAt, 2) && inside(out.indices, out.indicesAt, 2) && inside(out.bones, out.bonesAt, 4) &&
               inside(out.sections, out.sectionsAt, kSectionSize) && inside(out.batches, out.batchesAt, kBatchSize);
    }

    uint32_t MaxInstances(uint32_t indices, const uint8_t* sections, uint32_t sectionCount, uint32_t budget)
    {
        uint32_t most = indices ? 0x10000 / indices : 1;
        for (uint32_t i = 0; i < sectionCount; i++) {
            uint16_t bones = 0;
            std::memcpy(&bones, sections + kSectionSize * i + 12, 2);
            const uint32_t instances = bones ? budget / bones : budget;
            most = instances < most ? instances : most;
        }
        return most ? most : 1;
    }

    const char* MismatchText(Mismatch m)
    {
        switch (m) {
        case Mismatch::None: return "none";
        case Mismatch::Unreadable: return "not a readable skin";
        case Mismatch::Sections: return "its sections are not the profile's (count or geosets)";
        case Mismatch::Batches: return "its batches are not the profile's (count or a field other than the triangles)";
        case Mismatch::Ranges: return "a section's vertices or triangles lie outside its arrays, or a vertex outside the model";
        case Mismatch::Palette: return "a section has more bones than the device's palette";
        case Mismatch::Wide: return "it is past the client's 16-bit draw (vertices, indices or a triangle start)";
        }
        return "?";
    }

    Mismatch MatchRecords(const Records& base, const Records& level, uint32_t palette)
    {
        auto u16 = [](const uint8_t* p, size_t at) {
            uint16_t v;
            std::memcpy(&v, p + at, 2);
            return v;
        };
        if (base.sectionCount != level.sectionCount || (base.sectionCount && (!base.sections || !level.sections)))
            return Mismatch::Sections;
        for (uint32_t i = 0; i < base.sectionCount; ++i)
            if (u16(base.sections, kSectionSize * i) != u16(level.sections, kSectionSize * i))
                return Mismatch::Sections;
        if (base.batchCount != level.batchCount || (base.batchCount && (!base.batches || !level.batches)))
            return Mismatch::Batches;
        for (uint32_t i = 0; i < base.batchCount; ++i)
            if (std::memcmp(base.batches + kBatchSize * i, level.batches + kBatchSize * i, kBatchSize) != 0)
                return Mismatch::Batches;
        // The level is drawn by the client's 16-bit draw: its own arrays, each section inside them.
        if (level.vertices > 0xFFFF || level.indices > 0xFFFF)
            return Mismatch::Wide;
        for (uint32_t i = 0; i < level.sectionCount; ++i) {
            const size_t at = kSectionSize * i;
            const uint32_t wide = u16(level.sections, at + 2);   // the high half of a wide triangle start
            const uint32_t vStart = u16(level.sections, at + 4), vCount = u16(level.sections, at + 6);
            const uint32_t iStart = u16(level.sections, at + 8), iCount = u16(level.sections, at + 10);
            const uint32_t bones = u16(level.sections, at + 12);
            if (wide)
                return Mismatch::Wide;
            if (vStart + vCount > level.vertices || iStart + iCount > level.indices || vStart + vCount > level.bones)
                return Mismatch::Ranges;
            if (palette && bones > palette)
                return Mismatch::Palette;
        }
        if (level.lookup && level.modelVertices)
            for (uint32_t j = 0; j < level.vertices; ++j) {
                const uint32_t v = level.vertexOffset + u16(level.lookup, 2 * j);
                if (v > 0xFFFF)
                    return Mismatch::Wide;
                if (v >= level.modelVertices)
                    return Mismatch::Ranges;
            }
        return Mismatch::None;
    }

    Mismatch Match(std::span<const uint8_t> base, std::span<const uint8_t> level, uint32_t palette, uint32_t modelVertices)
    {
        SkinArrays a, b;
        if (!ReadSkin(base, a) || !ReadSkin(level, b))
            return Mismatch::Unreadable;
        const Records ra{base.data() + a.sectionsAt, a.sections, base.data() + a.batchesAt, a.batches, a.vertices, a.indices, a.bones};
        const Records rb{level.data() + b.sectionsAt, b.sections, level.data() + b.batchesAt, b.batches, b.vertices, b.indices, b.bones,
                         level.data() + b.verticesAt, b.vertexOffset, modelVertices};
        return MatchRecords(ra, rb, palette);
    }
}
