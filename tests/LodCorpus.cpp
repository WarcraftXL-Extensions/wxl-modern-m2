// SPDX-License-Identifier: GPL-3.0-or-later
// The distance skins of every newer model of a corpus: LDV1 read, the levels it and SFID give, each level's file found
// beside the model (<model>_lodNN.skin, the documented naming) and held to the model's first skin profile as the draw
// holds it (format/Lod.hpp, Match: the same sections by geoset and the same batches field for field, so the same
// materials, textures, colours and effects, and the same lighting; its own triangles). Counts by outcome, the triangles
// a level keeps, the missing files named. Fails on a level file that cannot be read or whose sections lie outside its
// arrays.
//
//   wxl-modern-m2-lod-corpus <folders separated by '|'>   (77: none given, or no newer model in them)

#include "format/Lod.hpp"

#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using namespace wxl_modern_m2::format::lod;

namespace
{
    std::vector<uint8_t> Read(const fs::path& p)
    {
        std::ifstream f(p, std::ios::binary);
        return f ? std::vector<uint8_t>(std::istreambuf_iterator<char>(f), {}) : std::vector<uint8_t>{};
    }

    uint32_t U32(const std::vector<uint8_t>& b, size_t at)
    {
        uint32_t v = 0;
        if (at + 4 <= b.size())
            std::memcpy(&v, b.data() + at, 4);
        return v;
    }

    struct Chunk
    {
        const uint8_t* data = nullptr;
        size_t size = 0;
    };

    Chunk Find(const std::vector<uint8_t>& file, const char (&tag)[5])
    {
        for (size_t at = 0; at + 8 <= file.size();) {
            const uint32_t size = U32(file, at + 4);
            if (at + 8 + size > file.size())
                break;
            if (std::memcmp(file.data() + at, tag, 4) == 0)
                return {file.data() + at + 8, size};
            at += 8 + size;
        }
        return {};
    }

    /// The palette the draw holds a level's sections to: a device of 256 vertex constants (the client's bone budget,
    /// (256 - 64) / 3, CM2Shared::Initialize, Wow.exe 0x0083CC80).
    constexpr uint32_t kPalette = 64;
}

int main(int argc, char** argv)
{
    if (argc < 2 || !*argv[1]) {
        std::printf("no corpus given: skipped\n");
        return 77;
    }
    std::vector<fs::path> roots;
    for (std::string all = argv[1]; !all.empty();) {
        const size_t bar = all.find('|');
        roots.emplace_back(all.substr(0, bar));
        all = bar == std::string::npos ? std::string() : all.substr(bar + 1);
    }

    uint64_t profileMissing = 0, models = 0, withLdv1 = 0, withLevels = 0, levelsAsked = 0, present = 0, missing = 0, ldv1Short = 0, sfidShort = 0;
    uint64_t outcome[8] = {}, levelsAt[kMaxLevels] = {}, readyAt[kMaxLevels] = {};
    double kept[kMaxLevels] = {};
    std::vector<std::string> missingNames, mismatchNames;
    for (const fs::path& root : roots) {
        std::error_code ec;
        if (!fs::is_directory(root, ec))
            continue;
        for (fs::recursive_directory_iterator it(root, fs::directory_options::skip_permission_denied, ec), end; it != end; it.increment(ec)) {
            if (ec || !it->is_regular_file(ec))
                continue;
            const fs::path& path = it->path();
            std::string ext = path.extension().string();
            for (char& c : ext)
                c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            if (ext != ".m2")
                continue;
            const std::vector<uint8_t> file = Read(path);
            if (file.size() < 8 || std::memcmp(file.data(), "MD21", 4) != 0)
                continue;
            ++models;
            const Chunk md = Find(file, "MD21"), sfid = Find(file, "SFID"), ldv1 = Find(file, "LDV1");
            if (md.size < 0x48)
                continue;
            uint32_t views = 0, modelVertices = 0;
            std::memcpy(&views, md.data + 0x44, 4);
            std::memcpy(&modelVertices, md.data + 0x3C, 4);
            LodData data;
            const bool has = ldv1.data && ReadLodData({ldv1.data, ldv1.size}, data);
            withLdv1 += has;
            const uint32_t sfidCount = static_cast<uint32_t>(sfid.size / 4);
            const uint32_t levels = LevelCount(has ? &data : nullptr, sfidCount, views);
            if (has && data.count > 1 && sfidCount < views + data.count - 1)
                ++sfidShort;   // LDV1 counts more levels than SFID names
            if (has && sfidCount > views + data.count - 1)
                ++ldv1Short;   // SFID names more distance skins than LDV1 counts
            if (levels <= 1)
                continue;
            ++withLevels;
            fs::path stem = path;
            stem.replace_extension();
            const std::vector<uint8_t> base = Read(fs::path(stem.string() + "00.skin"));
            SkinArrays baseArrays;
            const bool baseRead = ReadSkin(base, baseArrays);
            for (uint32_t l = 1; l < levels; ++l) {
                ++levelsAsked, ++levelsAt[l];
                char suffix[16];
                std::snprintf(suffix, sizeof suffix, "_lod%02u.skin", l);
                const fs::path levelPath(stem.string() + suffix);
                if (!fs::exists(levelPath, ec)) {
                    ++missing;
                    if (missingNames.size() < 40)
                        missingNames.push_back(fs::relative(levelPath, root, ec).string());
                    continue;
                }
                ++present;
                const std::vector<uint8_t> level = Read(levelPath);
                if (!baseRead) {
                    ++profileMissing;   // nothing to hold it to (the profile's file absent or unreadable)
                    continue;
                }
                const Mismatch m = Match(base, level, kPalette, modelVertices);
                ++outcome[static_cast<uint32_t>(m)];
                if (m == Mismatch::None) {
                    ++readyAt[l];
                    SkinArrays a;
                    ReadSkin(level, a);
                    kept[l] += baseArrays.indices ? static_cast<double>(a.indices) / baseArrays.indices : 1.0;
                } else if (mismatchNames.size() < 20 || m == Mismatch::Ranges) {
                    mismatchNames.push_back(fs::relative(levelPath, root, ec).string() + ": " + MismatchText(m));
                }
            }
        }
    }
    if (!models) {
        std::printf("no newer model in the corpus: skipped\n");
        return 77;
    }
    std::printf("models (MD21) %llu, with LDV1 %llu, with distance skins %llu (LDV1 counting more than SFID names %llu, fewer %llu)\n",
                (unsigned long long)models, (unsigned long long)withLdv1, (unsigned long long)withLevels, (unsigned long long)sfidShort,
                (unsigned long long)ldv1Short);
    std::printf("levels %llu: files present %llu (%llu of them beside no readable 00.skin), missing %llu\n", (unsigned long long)levelsAsked,
                (unsigned long long)present, (unsigned long long)profileMissing, (unsigned long long)missing);
    for (uint32_t m = 0; m < 7; ++m)
        std::printf("  %s: %llu\n", MismatchText(static_cast<Mismatch>(m)), (unsigned long long)outcome[m]);
    for (uint32_t l = 1; l < kMaxLevels; ++l)
        std::printf("  level %u: %llu asked, %llu drawable, %.1f %% of the profile's triangles on average\n", l, (unsigned long long)levelsAt[l],
                    (unsigned long long)readyAt[l], readyAt[l] ? 100.0 * kept[l] / readyAt[l] : 0.0);
    for (const std::string& n : missingNames)
        std::printf("  missing: %s\n", n.c_str());
    for (const std::string& n : mismatchNames)
        std::printf("  not drawn: %s\n", n.c_str());
    const uint64_t broken = outcome[static_cast<uint32_t>(Mismatch::Unreadable)] + outcome[static_cast<uint32_t>(Mismatch::Ranges)];
    std::printf("%s\n", broken ? "FAILED: level files unreadable or out of their arrays" : "ok");
    return broken ? 1 : 0;
}
