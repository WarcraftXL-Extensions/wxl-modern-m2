// SPDX-License-Identifier: GPL-3.0-or-later
// A shoulder model's group 26 variant (character/items/ShoulderGeosets.hpp): a made-up model and skin laid out as the goblin
// raid shoulders' (shoulder_plate_raidwarriorgoblin_d_01_l: textures 4 type 2, 5 type 0, 6 type 3; 2601's body draws
// [2, 0], 2602's [2, 0, 3]; the glow cards' geoset 0), the rule's cases, and the deployed files when given (argument:
// the folder holding shoulder_plate_raidwarriorgoblin_d_01_l.m2 and its 00 skin).

#include "character/items/ShoulderGeosets.hpp"

#include "Check.hpp"

#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

using namespace wxl_modern_m2::character::items;

namespace
{
    void Put16(std::vector<uint8_t>& b, size_t at, uint16_t v)
    {
        if (b.size() < at + 2)
            b.resize(at + 2);
        std::memcpy(b.data() + at, &v, 2);
    }
    void Put32(std::vector<uint8_t>& b, size_t at, uint32_t v)
    {
        if (b.size() < at + 4)
            b.resize(at + 4);
        std::memcpy(b.data() + at, &v, 4);
    }

    /// An MD21-chunked model of the given texture types and combos.
    std::vector<uint8_t> Model(const std::vector<uint32_t>& types, const std::vector<uint16_t>& combos)
    {
        std::vector<uint8_t> d(0x140, 0);
        std::memcpy(d.data(), "MD20", 4);
        const uint32_t texturesAt = 0x200, combosAt = 0x400;
        Put32(d, 0x50, static_cast<uint32_t>(types.size())), Put32(d, 0x54, texturesAt);
        Put32(d, 0x80, static_cast<uint32_t>(combos.size())), Put32(d, 0x84, combosAt);
        for (size_t i = 0; i < types.size(); ++i)
            Put32(d, texturesAt + 16 * i, types[i]);
        for (size_t i = 0; i < combos.size(); ++i)
            Put16(d, combosAt + 2 * i, combos[i]);
        std::vector<uint8_t> file(8, 0);
        std::memcpy(file.data(), "MD21", 4);
        Put32(file, 4, static_cast<uint32_t>(d.size()));
        file.insert(file.end(), d.begin(), d.end());
        return file;
    }

    struct Batch
    {
        uint16_t section, count, combo;
    };

    std::vector<uint8_t> Skin(const std::vector<uint16_t>& sections, const std::vector<Batch>& batches)
    {
        std::vector<uint8_t> s(0x30, 0);
        std::memcpy(s.data(), "SKIN", 4);
        const uint32_t sectionsAt = 0x100, batchesAt = 0x400;
        Put32(s, 0x1C, static_cast<uint32_t>(sections.size())), Put32(s, 0x20, sectionsAt);
        Put32(s, 0x24, static_cast<uint32_t>(batches.size())), Put32(s, 0x28, batchesAt);
        for (size_t i = 0; i < sections.size(); ++i)
            Put16(s, sectionsAt + 48 * i, sections[i]);
        for (size_t i = 0; i < batches.size(); ++i) {
            Put16(s, batchesAt + 24 * i + 4, batches[i].section);
            Put16(s, batchesAt + 24 * i + 0x0E, batches[i].count);
            Put16(s, batchesAt + 24 * i + 0x10, batches[i].combo);
        }
        return s;
    }

    std::vector<uint8_t> Load(const std::filesystem::path& p)
    {
        std::ifstream in(p, std::ios::binary);
        return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
    }
}

int main(int argc, char** argv)
{
    // The goblin shoulder's layout: textures 0-3 particles' (type 0), 4 type 2, 5 type 0 (armorreflect4), 6 type 3,
    // 7 type 0; combos [4, 7, 4, 5, 6]; sections 0 (cards), 2601, 2602 (body), 2602 (cards); batches as the file's.
    const std::vector<uint8_t> m2 = Model({0, 0, 0, 0, 2, 0, 3, 0}, {4, 7, 4, 5, 6});
    const std::vector<uint8_t> skin = Skin({0, 2601, 2602, 2602}, {{2, 3, 2}, {1, 2, 2}, {0, 2, 0}, {3, 2, 0}});
    const shoulders::Variants v = shoulders::Read(m2.data(), m2.size(), skin.data(), skin.size());
    CHECK(v.readable);
    CHECK(v.list.size() == 2);
    CHECK(v.list.size() == 2 && v.list[0].geoset == 2601 && v.list[0].types == std::vector<uint32_t>{2});
    CHECK(v.list.size() == 2 && v.list[1].geoset == 2602 && (v.list[1].types == std::vector<uint32_t>{2, 3}));

    // Its displays give types 2 and 3: the variant drawing type 3.
    CHECK(shoulders::Choose(v, 0, {2, 3}) == 2602);
    // A display without the type 3: the plain one.
    CHECK(shoulders::Choose(v, 0, {2}) == 2601);
    // AttachmentGeosetGroup names it when not 0; a variant the file lacks: left as it is.
    CHECK(shoulders::Choose(v, 1, {2}) == 2602);
    CHECK(shoulders::Choose(v, 2, {2, 3}) == 0);

    // One variant only (2602 alone, as 579 displays' files): left as it is.
    const std::vector<uint8_t> one = Skin({0, 2602}, {{0, 2, 0}, {1, 2, 0}});
    CHECK(shoulders::Choose(shoulders::Read(m2.data(), m2.size(), one.data(), one.size()), 0, {2, 3}) == 0);
    // Variants drawing the same types (raidwarrioremerald's): 2601.
    const std::vector<uint8_t> same = Skin({2601, 2602}, {{0, 2, 0}, {1, 2, 0}});
    CHECK(shoulders::Choose(shoulders::Read(m2.data(), m2.size(), same.data(), same.size()), 0, {2, 3}) == 2601);
    // Unreadable: left as it is.
    CHECK(shoulders::Choose(shoulders::Read(m2.data(), 10, skin.data(), skin.size()), 0, {2, 3}) == 0);
    const std::vector<uint8_t> badCombo = Skin({2601, 2602}, {{0, 2, 9}});
    CHECK(!shoulders::Read(m2.data(), m2.size(), badCombo.data(), badCombo.size()).readable);

    // The deployed files, when given.
    if (argc > 1) {
        const std::filesystem::path dir = argv[1];
        for (const char* side : {"l", "r"}) {
            const std::string stem = std::string("shoulder_plate_raidwarriorgoblin_d_01_") + side;
            const std::vector<uint8_t> fm = Load(dir / (stem + ".m2")), fs = Load(dir / (stem + "00.skin"));
            if (fm.empty() || fs.empty())
                continue;
            const shoulders::Variants fv = shoulders::Read(fm.data(), fm.size(), fs.data(), fs.size());
            CHECK(fv.readable && fv.list.size() == 2);
            CHECK(shoulders::Choose(fv, 0, {2, 3}) == 2602);
            std::printf("%s: %zu variants, display 693386 (types 2 and 3) shows %u\n", stem.c_str(), fv.list.size(),
                        static_cast<unsigned>(shoulders::Choose(fv, 0, {2, 3})));
        }
    }
    std::printf(g_failures ? "%d failure(s)\n" : "all passed\n", g_failures);
    return g_failures ? 1 : 0;
}
