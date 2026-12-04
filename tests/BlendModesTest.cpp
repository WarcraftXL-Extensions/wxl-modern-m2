// SPDX-License-Identifier: GPL-3.0-or-later
// The material blend-mode read of CM2SceneRender::SetupMaterial in Wow.exe's own image: the two instructions our
// table and stride replace are where we expect them, the client's table is the one we copy, the read past its
// seven columns is what crashed a draw, and every mode of every pass reaches a state the device knows.

#include "StockImage.hpp"
#include "render/BlendModes.hpp"

#include <cstdint>
#include <cstdio>
#include <cstring>

namespace
{
    namespace stock = wxl::stock;
    namespace bl    = wxl_modern_m2::blend;
    using stock::Check;

    bool Same(uintptr_t at, const uint8_t* bytes, size_t n) { return std::memcmp(reinterpret_cast<const void*>(at), bytes, n) == 0; }
}

int main(int argc, char** argv)
{
    const char* exe = stock::ExePath(argc, argv);
    std::string why;
    if (!exe || !stock::Map(exe, why))
    {
        std::printf("skipped: %s\n", exe ? why.c_str() : "no Wow.exe");
        return stock::kSkipped;
    }

    Check(Same(bl::kStrideSite, bl::kStockStride.data(), bl::kStockStride.size()),
          "the row stride (pass * 7) is the bytes we replace");
    const uint8_t read[] = {0x8B, 0x14, 0x95};
    Check(Same(bl::kReadSite, read, 3), "the table read is `mov edx,[edx*4 + table]`");
    uint32_t field;
    std::memcpy(&field, reinterpret_cast<const void*>(bl::kTableField), 4);
    Check(field == bl::kStockTable, "its displacement is the client's table");

    // The client's table: three rows of seven, which our rows copy.
    const auto* table = reinterpret_cast<const uint32_t*>(bl::kStockTable);
    bool rows = true;
    for (uint32_t r = 0; r < 3; ++r)
        for (uint32_t m = 0; m < bl::kStockColumns; ++m) rows &= table[r * 7 + m] == bl::kStockRows[r][m];
    Check(rows, "the client's table is the three rows of seven we copy");

    // What crashed: pass 2, mode 7 is the 22nd entry, which is the first dword past the table (the text of a file name).
    const uint32_t overrun = table[2 * 7 + 7];
    Check(overrun == 0x324D5C2E, "pass 2, mode 7 reads the dword that is the crash's render state");

    // The stride the new bytes make: `mov edx,ecx ; shl edx,4`, and the lookup from there.
    for (const bool premultiplied : {true, false})
    {
        const auto t = bl::Table(premultiplied);
        bool inRange = true, copied = true;
        for (uint32_t pass = 0; pass < bl::kRows; ++pass)
            for (uint32_t mode = 0; mode < bl::kRowEntries; ++mode)
            {
                const uint32_t state = t[(pass << 4) + mode];
                inRange &= state <= (premultiplied ? 13u : 11u);
                if (mode < 7) copied &= state == bl::kStockRows[pass < 3 ? pass : 2][mode];
            }
        Check(inRange, premultiplied ? "every pass and mode reaches a state of the device's tables (fourteen)"
                                     : "without the added states, none past the client's twelve");
        Check(copied, "the client's seven columns are unchanged");
        Check(t[7] == (premultiplied ? 13u : 3u) && t[2 * 16 + 7] == (premultiplied ? 13u : 3u),
              "mode 7 is premultiplied alpha (additive without the state)");
        Check(t[15] == 2 && t[3 * 16 + 9] == 2, "modes past 7 are alpha");
        Check(bl::StateOf(7, premultiplied) == t[7] && bl::StateOf(3, premultiplied) == 10 && bl::StateOf(12, premultiplied) == 2,
              "the ribbons' reader agrees with the table");
    }
    Check(bl::kRowStride.size() == bl::kStockStride.size() && bl::kRowStride[3] == 0xE2 && bl::kRowStride[4] == 4,
          "the new stride is `shl edx,4` in the bytes of the old one");

    // --- Blend add for particles ---

    // ParticleBlendToM2Blend: the 16 bytes we replace, and its jump table read as it reads it, against our table.
    Check(Same(bl::kParticleToM2Site, bl::kParticleToM2Stock.data(), bl::kParticleToM2Stock.size()),
          "ParticleBlendToM2Blend starts with the bytes we replace");
    {
        const auto ours = bl::ParticleToM2Table(false);
        const auto* jumps = reinterpret_cast<const uint32_t*>(0x0081CA54);
        bool same = true;
        for (uint32_t state = 0; state < 16; ++state)
        {
            uint32_t mode = 0;
            if (state <= 10)
            {
                const auto* at = reinterpret_cast<const uint8_t*>(jumps[state]);
                if (at[0] == 0xB8) std::memcpy(&mode, at + 1, 4);   // mov eax, imm32 (xor eax,eax: 0)
            }
            const uint32_t want = state == bl::kParticleStateBlendAdd ? bl::kModeAdd : mode;
            same &= ours[state] == want;
        }
        Check(same, "our particle table gives every state the client's mode, the blend add state its additive without ParticleBlendAdd");
        Check(bl::ParticleToM2Table(true)[bl::kParticleStateBlendAdd] == bl::kModePremultiplied, "with it, the blend add state is mode 7");
        const auto code = bl::ParticleToM2Code(0x11223344);
        Check(code[3] == 0x77 && 5 + code[4] == 13 && code[13] == 0x33 && code[12] == 0xC3 && code[8] == 0x44 && code[11] == 0x11,
              "past 15 the new code jumps to `xor eax,eax ; ret`, else reads the table's byte and returns");
    }

    // SetupMaterial's alpha reference: the 18 bytes we replace, the client's 1/255, and the branches the new code keeps.
    Check(Same(bl::kAlphaRefSite, bl::kAlphaRefStock.data(), bl::kAlphaRefStock.size()), "SetupMaterial's alpha reference choice is the bytes we replace");
    {
        uint32_t bits;
        std::memcpy(&bits, reinterpret_cast<const void*>(0x00A45564), 4);
        Check(bits == bl::kAlphaRefBits, "the client's reference past the alpha key is the 1/255 we copy");
        const auto code = bl::AlphaRefCode(0x11223344);
        const uintptr_t key = bl::kAlphaRefSite + 5 + code[4], set = bl::kAlphaRefSite + 17 + code[16];
        const uint8_t keyBytes[] = {0x8B, 0x46, 0x50, 0xD9, 0x40, 0x0C}, setBytes[] = {0x51, 0xD9, 0x1C, 0x24};
        Check(key == 0x0081FF90 && Same(key, keyBytes, sizeof keyBytes), "mode 1 still jumps to the alpha key's reference");
        Check(set == 0x0081FFA0 && Same(set, setBytes, sizeof setBytes), "the others jump to the call of SetAlphaRef with the loaded float");
        Check(code.size() == bl::kAlphaRefStock.size() && code[17] == 0x90, "the new bytes fill the old ones exactly");
        const auto off = bl::AlphaRefBits(false), on = bl::AlphaRefBits(true);
        bool clientRefs = off[0] == 0;
        for (uint32_t m = 2; m < 16; ++m) clientRefs &= off[m] == bl::kAlphaRefBits;
        Check(clientRefs, "without the rule every mode keeps the client's reference");
        Check(on[bl::kModePremultiplied] == 0 && on[6] == bl::kAlphaRefBits, "with it mode 7 alone is not alpha-tested");
    }

    // SetupLighting's fog mode: the read we repoint, the client's seven, and what mode 7 read past them.
    {
        const uint8_t read[] = {0x8B, 0x04, 0x8D};
        Check(Same(bl::kFogReadField - 3, read, 3), "the fog mode read is `mov eax,[ecx*4 + table]`");
        uint32_t fogField;
        std::memcpy(&fogField, reinterpret_cast<const void*>(bl::kFogReadField), 4);
        Check(fogField == bl::kStockFogModes, "its displacement is the client's fog mode table");
        const auto* fog = reinterpret_cast<const uint32_t*>(bl::kStockFogModes);
        bool row = true;
        for (uint32_t m = 0; m < bl::kStockColumns; ++m) row &= fog[m] == bl::kStockFogRow[m];
        Check(row, "the client's fog modes are the seven we copy");
        Check(fog[7] == 0 && bl::FogModes(false)[7] == 0, "mode 7 read 0 past the table (unfogged), kept without the rule");
        Check(bl::FogModes(true)[7] == 2, "with the rule mode 7 is fogged toward black, as the additive modes");
    }
    return stock::Result();
}
