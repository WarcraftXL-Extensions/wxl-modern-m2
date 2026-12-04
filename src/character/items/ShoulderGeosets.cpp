// SPDX-License-Identifier: GPL-3.0-or-later
// A retail shoulder model's group 26 variant (character/items/ShoulderGeosets.hpp).

#include "character/items/ShoulderGeosets.hpp"

#include <algorithm>
#include <cstring>

namespace wxl_modern_m2::character::items::shoulders
{
    namespace
    {
        bool U32(const uint8_t* p, size_t size, size_t at, uint32_t& out)
        {
            if (at > size || size - at < 4)
                return false;
            std::memcpy(&out, p + at, 4);
            return true;
        }
        bool U16(const uint8_t* p, size_t size, size_t at, uint16_t& out)
        {
            if (at > size || size - at < 2)
                return false;
            std::memcpy(&out, p + at, 2);
            return true;
        }

        /// The M2 data (MD20) of a file: the file itself, or its MD21 chunk's content.
        bool Data(const uint8_t* m2, size_t size, const uint8_t*& data, size_t& dataSize)
        {
            if (size >= 4 && std::memcmp(m2, "MD20", 4) == 0)
                return data = m2, dataSize = size, true;
            for (size_t at = 0; at + 8 <= size;) {
                uint32_t length = 0;
                U32(m2, size, at + 4, length);
                if (size - at - 8 < length)
                    return false;
                if (std::memcmp(m2 + at, "MD21", 4) == 0)
                    return data = m2 + at + 8, dataSize = length, true;
                at += 8 + size_t{length};
            }
            return false;
        }
    }

    Variants Read(const uint8_t* m2, size_t m2Size, const uint8_t* skin, size_t skinSize)
    {
        Variants out;
        const uint8_t* d = nullptr;
        size_t ds = 0;
        if (!m2 || !skin || !Data(m2, m2Size, d, ds) || skinSize < 0x2C || std::memcmp(skin, "SKIN", 4) != 0)
            return out;
        uint32_t textures = 0, texturesAt = 0, combos = 0, combosAt = 0, sections = 0, sectionsAt = 0, batches = 0, batchesAt = 0;
        if (!U32(d, ds, 0x50, textures) || !U32(d, ds, 0x54, texturesAt) || !U32(d, ds, 0x80, combos) || !U32(d, ds, 0x84, combosAt) ||
            !U32(skin, skinSize, 0x1C, sections) || !U32(skin, skinSize, 0x20, sectionsAt) || !U32(skin, skinSize, 0x24, batches) ||
            !U32(skin, skinSize, 0x28, batchesAt))
            return out;
        for (uint32_t i = 0; i < batches; ++i) {
            const size_t b = size_t{batchesAt} + 24u * i;
            uint16_t section = 0, count = 0, combo = 0, geoset = 0;
            if (!U16(skin, skinSize, b + 4, section) || !U16(skin, skinSize, b + 0x0E, count) || !U16(skin, skinSize, b + 0x10, combo) ||
                section >= sections || !U16(skin, skinSize, size_t{sectionsAt} + 48u * section, geoset))
                return out;
            if (geoset < 2600 || geoset > 2699)
                continue;
            auto it = std::find_if(out.list.begin(), out.list.end(), [&](const Variants::Variant& v) { return v.geoset == geoset; });
            if (it == out.list.end())
                it = out.list.insert(out.list.end(), Variants::Variant{geoset, {}});
            for (uint16_t k = 0; k < count; ++k) {
                uint16_t index = 0;
                uint32_t type = 0;
                if (uint32_t{combo} + k >= combos || !U16(d, ds, size_t{combosAt} + 2u * (combo + k), index) || index >= textures ||
                    !U32(d, ds, size_t{texturesAt} + 16u * index, type))
                    return out;
                if (type && std::find(it->types.begin(), it->types.end(), type) == it->types.end())
                    it->types.push_back(type);
            }
        }
        // Sections of the group without a batch count too (nothing drawn, but a variant all the same).
        for (uint32_t k = 0; k < sections; ++k) {
            uint16_t geoset = 0;
            if (!U16(skin, skinSize, size_t{sectionsAt} + 48u * k, geoset))
                return out;
            if (geoset >= 2600 && geoset <= 2699 &&
                std::none_of(out.list.begin(), out.list.end(), [&](const Variants::Variant& v) { return v.geoset == geoset; }))
                out.list.push_back({geoset, {}});
        }
        for (Variants::Variant& v : out.list)
            std::sort(v.types.begin(), v.types.end());
        std::sort(out.list.begin(), out.list.end(), [](const Variants::Variant& a, const Variants::Variant& b) { return a.geoset < b.geoset; });
        out.readable = true;
        return out;
    }

    uint16_t Choose(const Variants& v, int32_t attach0, const std::vector<uint32_t>& given)
    {
        if (!v.readable || v.list.size() < 2)
            return 0;
        auto has = [&](uint16_t g) { return std::any_of(v.list.begin(), v.list.end(), [&](const Variants::Variant& x) { return x.geoset == g; }); };
        if (attach0 != 0) {
            const int32_t named = 2601 + attach0;
            return named >= 2601 && named <= 2699 && has(static_cast<uint16_t>(named)) ? static_cast<uint16_t>(named) : 0;
        }
        // The highest variant drawing a type no other variant draws, every such type given by the display.
        for (auto it = v.list.rbegin(); it != v.list.rend(); ++it) {
            std::vector<uint32_t> own;
            for (uint32_t t : it->types) {
                const bool elsewhere = std::any_of(v.list.begin(), v.list.end(), [&](const Variants::Variant& o) {
                    return o.geoset != it->geoset && std::find(o.types.begin(), o.types.end(), t) != o.types.end();
                });
                if (!elsewhere)
                    own.push_back(t);
            }
            if (!own.empty() && std::all_of(own.begin(), own.end(), [&](uint32_t t) { return std::find(given.begin(), given.end(), t) != given.end(); }))
                return it->geoset;
        }
        return has(2601) ? uint16_t{2601} : v.list.front().geoset;
    }
}
