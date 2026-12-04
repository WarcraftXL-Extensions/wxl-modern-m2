// SPDX-License-Identifier: GPL-3.0-or-later
// The skin sheet compositor without the client (character/sheet/SheetCompose.hpp): BLP decoding (palette, DXT, A8R8G8B8),
// the blends, the armour paste, the levels, DXT1 / DXT5 blocks, a partial composition that leaves every block out of
// its dirty rectangles as it was; and, with WXL_SHEET_DIR (a folder of the deployment's character files), a human
// woman's sheet from her real files, timed (WXL_SHEET_OUT: its base level written there as raw BGRA).

#include "Check.hpp"

#include "character/sheet/SheetCompose.hpp"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

using namespace wxl_modern_m2::character::sheet;

namespace
{
    void Put32(std::vector<uint8_t>& v, size_t at, uint32_t x) { std::memcpy(v.data() + at, &x, 4); }

    /// A BLP2 file of one level: A8R8G8B8 (encoding 3) or a palette (encoding 1, alpha 8).
    std::vector<uint8_t> Blp(uint32_t w, uint32_t h, const std::vector<uint32_t>& px, bool palette = false)
    {
        const size_t header = 0x94 + 0x400;
        const size_t data = palette ? size_t{w} * h * 2 : size_t{w} * h * 4;
        std::vector<uint8_t> v(header + data, 0);
        Put32(v, 0, 0x32504C42u);
        Put32(v, 4, 1);
        v[8] = palette ? 1 : 3;
        v[9] = 8;
        v[10] = 8;
        v[11] = 0;
        Put32(v, 0x0C, w);
        Put32(v, 0x10, h);
        Put32(v, 0x14, static_cast<uint32_t>(header));
        Put32(v, 0x54, static_cast<uint32_t>(data));
        if (!palette)
            std::memcpy(v.data() + header, px.data(), data);
        else
        {
            // Palette entry i = the colour of pixel i's index (BGRA); the alpha after the indices.
            for (size_t i = 0; i < px.size(); ++i)
            {
                const uint32_t c = px[i];
                const uint8_t idx = static_cast<uint8_t>(i % 256);
                v[0x94 + 4 * idx + 0] = c & 0xFF, v[0x94 + 4 * idx + 1] = (c >> 8) & 0xFF, v[0x94 + 4 * idx + 2] = (c >> 16) & 0xFF;
                v[header + i] = idx;
                v[header + px.size() + i] = static_cast<uint8_t>(c >> 24);
            }
        }
        return v;
    }

    std::shared_ptr<const std::vector<uint8_t>> Shared(std::vector<uint8_t> v) { return std::make_shared<const std::vector<uint8_t>>(std::move(v)); }

    std::vector<uint8_t> ReadFile(const std::string& path)
    {
        std::ifstream f(path, std::ios::binary);
        return std::vector<uint8_t>((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    }

    uint32_t At(const Mips& m, uint32_t x, uint32_t y) // an A8R8G8B8 sheet's base pixel
    {
        uint32_t c;
        std::memcpy(&c, m.Level(0) + (size_t{y} * m.w + x) * 4, 4);
        return c;
    }
}

int main()
{
    // ---- decoding ----
    {
        std::vector<uint32_t> px(16 * 8);
        for (uint32_t i = 0; i < px.size(); ++i)
            px[i] = 0xFF000000u | (i * 2) << 16 | 0x40 << 8 | (255 - i);
        Image img;
        CHECK(DecodeBlp(Blp(16, 8, px).data(), Blp(16, 8, px).size(), 1, 1, img));
        CHECK(img.w == 16 && img.h == 8 && img.px == px);
        uint32_t alpha = 0;
        std::vector<uint32_t> pal(16 * 8);
        for (uint32_t i = 0; i < pal.size(); ++i)
            pal[i] = (i * 2u) << 24 | (i % 256) << 16 | 0x11 << 8 | 0x22;
        const auto file = Blp(16, 8, pal, true);
        CHECK(DecodeBlp(file.data(), file.size(), 1, 1, img, &alpha));
        CHECK(alpha == 8 && img.px == pal);
        CHECK(!DecodeBlp(file.data(), 100, 1, 1, img)); // a header past the bytes
    }

    // ---- DXT1 / DXT5 blocks ----
    {
        uint32_t px[16], back[16];
        for (uint32_t i = 0; i < 16; ++i)
            px[i] = (i * 17u) << 24 | (40 + i * 10) << 16 | (80 + i * 5) << 8 | (200 - i * 8);
        uint8_t block[8];
        EncodeDxt1Block(px, block);
        DecodeDxtBlock(block, 0, false, back);
        int worst = 0;
        for (uint32_t i = 0; i < 16; ++i)
            for (uint32_t s = 0; s < 24; s += 8)
                worst = std::max(worst, std::abs(static_cast<int>((px[i] >> s) & 0xFF) - static_cast<int>((back[i] >> s) & 0xFF)));
        std::printf("DXT1 gradient block: worst channel error %d\n", worst);
        CHECK(worst <= 28); // four colours along a 150-wide gradient: a sixth of it, plus the 1/16 inset
        uint8_t full[16];
        EncodeDxt5AlphaBlock(px, *reinterpret_cast<uint8_t(*)[8]>(full));
        EncodeDxt1Block(px, *reinterpret_cast<uint8_t(*)[8]>(full + 8));
        DecodeDxtBlock(full, 7, false, back);
        int worstA = 0;
        for (uint32_t i = 0; i < 16; ++i)
            worstA = std::max(worstA, std::abs(static_cast<int>(px[i] >> 24) - static_cast<int>(back[i] >> 24)));
        CHECK(worstA <= 19);
        uint32_t flat[16];
        std::fill(std::begin(flat), std::end(flat), 0xFF336699u);
        EncodeDxt1Block(flat, block);
        DecodeDxtBlock(block, 0, false, back);
        CHECK((back[5] & 0xFFFFFF) == 0x336699 || std::abs(static_cast<int>(back[5] & 0xFF) - 0x99) <= 4);
    }

    // ---- sizes and levels ----
    {
        Request rq;
        rq.w = 2048, rq.h = 1024, rq.format = Mips::Dxt1;
        const auto m = Compose(rq);
        CHECK(m && m->Levels() == 12);
        CHECK(m->Stride(0) == 4096 && m->LevelBytes(0) == 1048576u);
        CHECK(m->Stride(11) == 8 && m->LevelBytes(11) == 8);
        CHECK(m->bytes.size() == SheetBytes(2048, 1024, Mips::Dxt1));
        std::printf("sheet bytes with levels: A8R8G8B8 %zu, DXT1 %zu, DXT5 %zu\n", SheetBytes(2048, 1024, Mips::Argb),
                    SheetBytes(2048, 1024, Mips::Dxt1), SheetBytes(2048, 1024, Mips::Dxt5));
        CHECK(SheetBytes(2048, 1024, Mips::Argb) / 1024 / 1024 == 10);
    }

    // ---- blends and placement ----
    {
        Request rq;
        rq.w = 64, rq.h = 32, rq.format = Mips::Argb;
        // Base: copied whole (a 32x16 file stretched over the 64x32 sheet), alpha kept.
        std::vector<uint32_t> base(32 * 16, 0x80808080u);
        rq.layers.push_back({Shared(Blp(32, 16, base)), BlendOf(1), {0, 0, 64, 32}});
        // A half-alpha red over the right half (mode 15).
        std::vector<uint32_t> red(32 * 32, 0x80FF0000u);
        rq.layers.push_back({Shared(Blp(32, 32, red)), BlendOf(15), {32, 0, 32, 32}});
        // Multiply by a half grey over the top-left quarter (mode 4).
        std::vector<uint32_t> grey(16 * 8, 0xFF808080u);
        rq.layers.push_back({Shared(Blp(16, 8, grey)), BlendOf(4), {0, 0, 16, 8}});
        // An armour layer of alpha 255 then 0 halves, pasted as the client pastes it (alpha 255 after).
        std::vector<uint32_t> armour(8 * 8);
        for (uint32_t y = 0; y < 8; ++y)
            for (uint32_t x = 0; x < 8; ++x)
                armour[y * 8 + x] = x < 4 ? 0xFF00FF00u : 0x000000FFu;
        rq.items.push_back({Blp(8, 8, armour, true), {0, 16, 8, 8}});
        Stats st;
        const auto m = Compose(rq, &st);
        CHECK(m && st.layers == 3 && st.items == 1 && !st.failed && !st.partial);
        CHECK(At(*m, 10, 20) == 0x80808080u);                         // the base, its alpha copied
        const uint32_t r = At(*m, 40, 20);
        CHECK(((r >> 16) & 0xFF) > 0xB0 && ((r >> 8) & 0xFF) < 0x50); // red over grey by half
        const uint32_t mul = At(*m, 4, 4);
        CHECK(((mul >> 8) & 0xFF) == 0x60); // grey x grey (0x40), by the base's alpha x 1 (0x80): (0x40 x 128 + 0x80 x 127) / 255
        CHECK(At(*m, 1, 17) == 0xFF00FE00u);                           // the armour's opaque half: (255 x 255) >> 8 = 254, as the client
        CHECK(At(*m, 6, 17) == 0xFF7F7F7Fu); // its clear half: the skin by (255 x 0x80) >> 8, alpha 255
    }

    // ---- overlay (mode 6): the retail compositor's, the base deciding (texturecompositing.bls case 6) ----
    // The human woman's skin colour 4971: a light skin (humanfemale_hd_skin_color_3575228, about 175 119 83) under its
    // overlay humanfemale_hd_skin_color_3571519 (0 78 88, opaque). The base decides: red over 0.5 is lightened toward
    // 1 - 2 (1 - b) (1 - l), so the skin stays warm (its swatch: a5 6f 49). The layer deciding (the
    // compositor's case 8) took the red to 0: a green skin.
    for (const bool retail : {true, false})
    {
        ConfigureOverlay(retail);
        CHECK(BlendOf(6) == (retail ? Blend::Overlay : Blend::HardLight));
        Request rq;
        rq.w = 8, rq.h = 8, rq.format = Mips::Argb;
        rq.layers.push_back({Shared(Blp(8, 8, std::vector<uint32_t>(64, 0xFFAF7753u))), BlendOf(1), {0, 0, 8, 8}});
        rq.layers.push_back({Shared(Blp(8, 8, std::vector<uint32_t>(64, 0xFF004E58u))), BlendOf(6), {0, 0, 8, 8}});
        const auto m = Compose(rq);
        const uint32_t c = At(*m, 3, 3);
        std::printf("overlay of 004e58 over af7753, %s: %06x\n", retail ? "the base deciding" : "the layer deciding", c & 0xFFFFFF);
        if (retail)
            CHECK((c & 0xFFFFFF) == 0x5F483A); // 255 - 2 x 80 = 95; 2 x 36 = 72; 2 x 29 = 58
        else
            CHECK(((c >> 16) & 0xFF) == 0 && ((c >> 8) & 0xFF) > 0x40); // green
        // A grey layer (0.5) leaves the skin as it is, either way (the scars' and grime's ground).
        Request grey = rq;
        grey.layers[1] = {Shared(Blp(8, 8, std::vector<uint32_t>(64, 0xFF808080u))), BlendOf(6), {0, 0, 8, 8}};
        const uint32_t g = At(*Compose(grey), 3, 3) & 0xFFFFFF;
        CHECK(std::abs(static_cast<int>(g >> 16) - 0xAF) <= 1 && std::abs(static_cast<int>((g >> 8) & 0xFF) - 0x77) <= 1 &&
              std::abs(static_cast<int>(g & 0xFF) - 0x53) <= 1);
    }
    ConfigureOverlay(true);

    // ---- a partial composition keeps every block out of its dirty rectangles ----
    for (const Mips::Format format : {Mips::Dxt1, Mips::Dxt5, Mips::Argb})
    {
        Request rq;
        rq.w = 256, rq.h = 128, rq.format = format;
        std::vector<uint32_t> skin(64 * 32);
        for (uint32_t i = 0; i < skin.size(); ++i)
            skin[i] = 0xFF000000u | (i * 7 % 255) << 16 | (i * 3 % 255) << 8 | (i % 255);
        rq.layers.push_back({Shared(Blp(64, 32, skin)), Blend::Copy, {0, 0, 256, 128}});
        const auto first = Compose(rq);
        Request again = rq;
        std::vector<uint32_t> plate(16 * 16, 0xFF2040FFu);
        again.items.push_back({Blp(16, 16, plate), {64, 32, 64, 32}});
        again.dirty = {{64, 32, 64, 32}};
        again.previous = first;
        Stats st;
        const auto second = Compose(again, &st);
        CHECK(second && st.partial && st.items == 1);
        // Level 0: the blocks of x < 64 identical, those inside changed.
        const uint32_t bb = format == Mips::Argb ? 16 : second->BlockBytes();
        const size_t rowBytes = second->Stride(0);
        bool outsideSame = true, insideChanged = false;
        for (uint32_t y = 0; y < 128; y += 4)
            for (uint32_t x = 0; x < 256; x += 4)
            {
                const size_t at = format == Mips::Argb ? size_t{y} * rowBytes + x * 4 : size_t{y / 4} * rowBytes + (x / 4) * bb;
                const bool inside = x >= 64 && x < 128 && y >= 32 && y < 64;
                const bool same = std::memcmp(first->Level(0) + at, second->Level(0) + at, bb) == 0;
                if (!inside && !same)
                    outsideSame = false;
                if (inside && !same)
                    insideChanged = true;
            }
        CHECK(outsideSame && insideChanged);
        // A full one of the same inputs gives the same sheet (the partial one is exact).
        Request whole = again;
        whole.dirty.clear();
        whole.previous.reset();
        const auto third = Compose(whole);
        if (format == Mips::Argb)
            CHECK(third->bytes == second->bytes);
    }

    // ---- a slot of several layers: the eye colour (blend 1) under a blind eye (blend 9) of one half ----
    {
        std::vector<uint32_t> eye(32 * 16, 0xFF3060C0u);
        std::vector<uint32_t> blind(64 * 32, 0x00000000u);
        for (uint32_t y = 0; y < 32; ++y)
            for (uint32_t x = 32; x < 64; ++x)
                blind[y * 64 + x] = 0xFFE0E0E0u; // the right half opaque, the left one clear
        uint32_t bw = 0, bh = 0;
        const auto blindFile = Blp(64, 32, blind);
        CHECK(BlpSize(blindFile.data(), blindFile.size(), bw, bh) && bw == 64 && bh == 32);
        CHECK(!BlpSize(blindFile.data(), 16, bw, bh));
        Request rq;
        CHECK(SlotRequest({{Shared(Blp(32, 16, eye)), 1}, {Shared(blindFile), 9}}, Mips::Argb, rq));
        CHECK(rq.w == 64 && rq.h == 32 && rq.layers.size() == 2 && rq.layers[1].blend == Blend::AlphaAdd);
        Stats st;
        const auto m = Compose(rq, &st);
        CHECK(m && st.layers == 2 && !st.failed);
        CHECK(At(*m, 10, 10) == 0xFF3060C0u); // the eye colour where the blind eye is clear
        CHECK(At(*m, 50, 10) == 0xFFE0E0E0u); // the blind eye over it
        // No file of a power-of-two size: refused (the first layer bound alone).
        std::vector<uint32_t> odd(24 * 16, 0xFF000000u);
        CHECK(!SlotRequest({{Shared(Blp(24, 16, odd)), 1}}, Mips::Argb, rq));
        CHECK(!SlotRequest({}, Mips::Argb, rq));
    }

    // ---- the human man's eyes from the deployed files (WXL_SLOT_DIR: patch-deployment) ----
    if (const char* dir = std::getenv("WXL_SLOT_DIR"); dir && *dir)
    {
        const std::string d = std::string(dir) + "/";
        // ChrModel 1, layout 103: layer 68 (slot 19, target 25 Eye Color, blend 1), layer 4008 (slot 19, target 44
        // Eyesight, blend 9). Choice 45088 "Left": material 93704, MaterialResourcesID 775292, FileDataID 4705408.
        auto color = Shared(ReadFile(d + "patch-characters-2/character/human/eyes00_00_3484643.blp"));
        auto left = Shared(ReadFile(d + "patch-characters/character/human/male/humanmale_hd_eyesight_4705408.blp"));
        CHECK(!color->empty() && !left->empty());
        Request alone, both;
        CHECK(SlotRequest({{color, 1}}, Mips::Argb, alone) && SlotRequest({{color, 1}, {left, 9}}, Mips::Argb, both));
        Stats st;
        const auto a = Compose(alone), b = Compose(both, &st);
        CHECK(a && b && b->w == 256 && b->h == 128 && !st.failed);
        // Pixels changed by more than 32 in a channel (the file's faint alpha edges aside).
        uint32_t changedLeft = 0, changedRight = 0;
        for (uint32_t y = 0; y < 128; ++y)
            for (uint32_t x = 0; x < 256; ++x)
            {
                const uint32_t p = At(*a, x, y), q = At(*b, x, y);
                int worst = 0;
                for (uint32_t s = 0; s < 24; s += 8)
                    worst = std::max(worst, std::abs(static_cast<int>((p >> s) & 0xFF) - static_cast<int>((q >> s) & 0xFF)));
                if (worst > 32)
                    ++(x < 128 ? changedLeft : changedRight);
            }
        std::printf("human man's eyes, Eyesight \"Left\" over the eye colour: %u pixels changed by more than 32 in the texture's left "
                    "half, %u in its right half; composed in %.2f ms\n", changedLeft, changedRight, st.ms);
        CHECK(changedRight > 200 && changedLeft == 0); // measured: 0 and 488
    }
    else
        std::printf("no WXL_SLOT_DIR: the deployed eye files left out\n");

    // ---- the real files ----
    if (const char* dir = std::getenv("WXL_SHEET_DIR"); dir && *dir)
    {
        const std::string d = std::string(dir) + "/";
        auto skin = Shared(ReadFile(d + "humanfemaleskin00_00_hd.blp"));
        auto face = Shared(ReadFile(d + "humanfemale_hd_face_3488598.blp"));
        auto pelvis = Shared(ReadFile(d + "humanfemalenakedpelvisskin00_00_hd.blp"));
        auto torso = Shared(ReadFile(d + "humanfemalenakedtorsoskin00_00_hd.blp"));
        CHECK(!skin->empty() && !face->empty() && !pelvis->empty() && !torso->empty());
        for (const Mips::Format format : {Mips::Argb, Mips::Dxt1, Mips::Dxt5})
        {
            Request rq;
            rq.w = 2048, rq.h = 1024, rq.format = format;
            // Layout 104 (the human woman's): ChrModelTextureLayer 29 (target 1, mask -1, blend 1), 31 (target 4, mask 512 =
            // section 9 (1024,0,1024,1024), blend 15), 39 (target 13, mask 32 = section 5 (512,384,512,256), blend 15),
            // 64 (target 14, mask 8 = section 3 (512,0,512,256), blend 15).
            rq.layers.push_back({skin, BlendOf(1), {0, 0, 2048, 1024}});
            rq.layers.push_back({face, BlendOf(15), {1024, 0, 1024, 1024}});
            rq.layers.push_back({pelvis, BlendOf(15), {512, 384, 512, 256}});
            rq.layers.push_back({torso, BlendOf(15), {512, 0, 512, 256}});
            Stats st;
            const auto m = Compose(rq, &st);
            CHECK(m && st.layers == 4 && !st.failed);
            std::printf("human woman's sheet 2048x1024 %s: %.1f ms, %.2f MiB\n", format == Mips::Argb ? "A8R8G8B8" : format == Mips::Dxt1 ? "DXT1" : "DXT5",
                        st.ms, m->bytes.size() / 1048576.0);
            if (const char* out = std::getenv("WXL_SHEET_OUT"); out && *out && format == Mips::Argb)
            {
                std::ofstream f(std::string(out) + "/humanfemale-sheet-2048x1024.bgra", std::ios::binary);
                f.write(reinterpret_cast<const char*>(m->Level(0)), 2048 * 1024 * 4);
            }
            // A partial one: the torso section again (an armour change), the rest kept.
            Request again = rq;
            again.dirty = {{512, 0, 512, 256}};
            again.previous = m;
            Stats st2;
            Compose(again, &st2);
            std::printf("  its torso section again: %.1f ms\n", st2.ms);
        }
    }
    else
        std::printf("no WXL_SHEET_DIR: the real files left out\n");

    // ---- a sheet from a manifest (WXL_SHEET_MANIFEST): any race's recipe and armour, as a tool resolved them ----
    // Lines "L <file>|<BlendMode>|x|y|w|h" (the recipe's layers of the skin sheet, in paint order) and
    // "I <file>|x|y|w|h" (armour layers, in paste order); "#" lines ignored. The sheet is the layout's 2048x1024
    // (WXL_SHEET_SIZE "WxH" otherwise), composed A8R8G8B8 and written to WXL_SHEET_OUT as <manifest name>.bgra. Card
    // 784: a Kul Tiran man's sheet from five appearance bytes and three deployed retail items.
    if (const char* manifest = std::getenv("WXL_SHEET_MANIFEST"); manifest && *manifest)
    {
        Request rq;
        rq.w = 2048, rq.h = 1024, rq.format = Mips::Argb;
        if (const char* size = std::getenv("WXL_SHEET_SIZE"); size && *size)
            std::sscanf(size, "%ux%u", &rq.w, &rq.h);
        std::ifstream list(manifest);
        std::string line;
        uint32_t missing = 0;
        while (std::getline(list, line))
        {
            if (line.size() < 3 || (line[0] != 'L' && line[0] != 'I'))
                continue;
            std::vector<std::string> f;
            size_t from = 2;
            for (size_t bar; (bar = line.find('|', from)) != std::string::npos; from = bar + 1)
                f.push_back(line.substr(from, bar - from));
            f.push_back(line.substr(from));
            std::vector<uint8_t> bytes = ReadFile(f[0]);
            missing += bytes.empty();
            if (line[0] == 'L' && f.size() == 6)
                rq.layers.push_back({Shared(std::move(bytes)), BlendOf(uint32_t(std::stoul(f[1]))),
                                     {uint32_t(std::stoul(f[2])), uint32_t(std::stoul(f[3])), uint32_t(std::stoul(f[4])), uint32_t(std::stoul(f[5]))}});
            else if (line[0] == 'I' && f.size() == 5)
                rq.items.push_back({std::move(bytes),
                                    {uint32_t(std::stoul(f[1])), uint32_t(std::stoul(f[2])), uint32_t(std::stoul(f[3])), uint32_t(std::stoul(f[4]))}});
        }
        Stats st;
        const auto m = Compose(rq, &st);
        CHECK(m && !missing && !st.failed && st.layers == rq.layers.size() && st.items == rq.items.size());
        std::printf("manifest %s: %ux%u, %u recipe layers, %u armour layers, %u not decoded, %u missing, %.1f ms\n", manifest, rq.w, rq.h,
                    st.layers, st.items, st.failed, missing, st.ms);
        if (const char* out = std::getenv("WXL_SHEET_OUT"); m && out && *out)
        {
            std::string name(manifest);
            name = name.substr(name.find_last_of("/\\") + 1);
            name = name.substr(0, name.find_last_of('.'));
            std::ofstream f(std::string(out) + "/" + name + ".bgra", std::ios::binary);
            f.write(reinterpret_cast<const char*>(m->Level(0)), std::streamsize(size_t{rq.w} * rq.h * 4));
        }
    }

    std::printf("%s (%d failures)\n", g_failures ? "FAILED" : "ok", g_failures);
    return g_failures ? 1 : 0;
}
