// SPDX-License-Identifier: GPL-3.0-or-later
// A model file's texture table (character/sheet/OwnTextures.hpp): made-up chunked and plain files, and the deployed
// knife_1h_stratholme_d_03.m2 when given (argument: the folder holding it; textures 0 and 0, TXID 144336
// and 146312, no object skin).

#include "character/sheet/OwnTextures.hpp"

#include "Check.hpp"

#include <filesystem>
#include <fstream>
#include <iterator>
#include <vector>

using namespace wxl_modern_m2::character::items;

namespace
{
    void Put32(std::vector<uint8_t>& b, size_t at, uint32_t v)
    {
        if (b.size() < at + 4)
            b.resize(at + 4);
        std::memcpy(b.data() + at, &v, 4);
    }

    std::vector<uint8_t> Md20(const std::vector<uint32_t>& types)
    {
        std::vector<uint8_t> d(0x140, 0);
        std::memcpy(d.data(), "MD20", 4);
        const uint32_t texturesAt = 0x200;
        Put32(d, 0x50, static_cast<uint32_t>(types.size())), Put32(d, 0x54, texturesAt);
        for (size_t i = 0; i < types.size(); ++i)
            Put32(d, texturesAt + 16 * i, types[i]);
        return d;
    }

    void Chunk(std::vector<uint8_t>& file, const char* tag, const std::vector<uint8_t>& data)
    {
        const size_t at = file.size();
        file.resize(at + 8);
        std::memcpy(file.data() + at, tag, 4);
        Put32(file, at + 4, static_cast<uint32_t>(data.size()));
        file.insert(file.end(), data.begin(), data.end());
    }

    std::vector<uint8_t> Md21(const std::vector<uint32_t>& types, const std::vector<uint32_t>& txid)
    {
        std::vector<uint8_t> file;
        Chunk(file, "MD21", Md20(types));
        std::vector<uint8_t> ids;
        for (size_t i = 0; i < txid.size(); ++i)
            Put32(ids, 4 * i, txid[i]);
        Chunk(file, "TXID", ids);
        return file;
    }

    std::vector<uint8_t> Load(const std::filesystem::path& p)
    {
        std::ifstream in(p, std::ios::binary);
        return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
    }
}

int main(int argc, char** argv)
{
    // The knife's layout: two textures of its own.
    const std::vector<uint8_t> knife = Md21({0, 0}, {144336, 146312});
    const own::Textures k = own::Read(knife.data(), knife.size());
    CHECK(k.readable);
    CHECK(!k.ObjectSkin());
    CHECK(k.FirstFile() == 144336);
    CHECK((k.files == std::vector<uint32_t>{144336, 146312}));

    // A weapon of an object skin (type 2 at 0, its TXID entry 0): no file of its own for it.
    const std::vector<uint8_t> skinned = Md21({2, 0}, {0, 144336});
    const own::Textures s = own::Read(skinned.data(), skinned.size());
    CHECK(s.readable && s.ObjectSkin());
    CHECK(s.FirstFile() == 144336);

    // A plain (MD20) file: its types, no files.
    const std::vector<uint8_t> plain = Md20({0, 11});
    const own::Textures p = own::Read(plain.data(), plain.size());
    CHECK(p.readable && !p.ObjectSkin() && p.FirstFile() == 0);

    // Unreadable: a chunk past the end, a texture table past the data.
    std::vector<uint8_t> cut = knife;
    cut.resize(40);
    CHECK(!own::Read(cut.data(), cut.size()).readable);
    std::vector<uint8_t> far = Md20({0});
    Put32(far, 0x54, 0x10000);
    CHECK(!own::Read(far.data(), far.size()).readable);
    CHECK(!own::Read(nullptr, 0).readable);

    if (argc > 1) {
        const std::vector<uint8_t> f = Load(std::filesystem::path(argv[1]) / "knife_1h_stratholme_d_03.m2");
        if (!f.empty()) {
            const own::Textures t = own::Read(f.data(), f.size());
            CHECK(t.readable && !t.ObjectSkin() && t.FirstFile() == 144336 && t.types.size() == 2);
            std::printf("knife_1h_stratholme_d_03.m2: %zu textures, object skin %s, first own file %u\n", t.types.size(),
                        t.ObjectSkin() ? "yes" : "no", t.FirstFile());
        }
    }
    std::printf(g_failures ? "%d failure(s)\n" : "all passed\n", g_failures);
    return g_failures ? 1 : 0;
}
