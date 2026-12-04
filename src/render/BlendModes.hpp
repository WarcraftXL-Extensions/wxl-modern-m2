// SPDX-License-Identifier: GPL-3.0-or-later
// A model material's blend mode read through a table of its own: the client's table has seven columns, a newer
// model's blend mode 7 (premultiplied alpha) read the string data that follows it as a render state.

#pragma once

#include "wxl/offsets/CM2SceneRender.hpp"
#include "wxl/offsets/free/P.hpp"
#include "wxl/offsets/free/S.hpp"

#include <array>
#include <cstdint>

namespace wxl_modern_m2::blend
{
    // CM2SceneRender::SetupMaterial (Wow.exe 0x0081FE90) picks a batch's blend state with
    //   state = g_m2BlendModeTable[pass * 7 + material.blendMode]       (pass 0..2: its ESI+0x4C)
    // as `lea edx,[ecx*8] ; sub edx,ecx` (row * 7) at kStrideSite and `mov edx,[edx*4 + table]` at kReadSite, whose
    // displacement is the 4 bytes after its three opcode bytes. The table is read nowhere else.
    inline constexpr uintptr_t kStrideSite = ::wxl::offsets::CM2SceneRender::SetupMaterial_blendModeRowStride;
    inline constexpr uintptr_t kReadSite   = ::wxl::offsets::CM2SceneRender::SetupMaterial_blendModeTableRead;
    inline constexpr uintptr_t kTableField = kReadSite + 3;
    inline constexpr uintptr_t kStockTable = ::wxl::offsets::s_blendModes_A453B0;

    inline constexpr std::array<uint8_t, 9> kStockStride = {0x8D, 0x14, 0xCD, 0x00, 0x00, 0x00, 0x00, 0x2B, 0xD1};
    /// `mov edx,ecx ; shl edx,4` (a row is 16 entries), padded with nops.
    inline constexpr std::array<uint8_t, 9> kRowStride = {0x8B, 0xD1, 0xC1, 0xE2, 0x04, 0x90, 0x90, 0x90, 0x90};

    inline constexpr uint32_t kRowEntries = 16;
    inline constexpr uint32_t kRows       = 4; // the client's three passes and a spare, as the last one
    inline constexpr uint32_t kStockColumns = 7;

    // The client's render states by blend mode, and the added one.
    inline constexpr uint32_t kStateAlpha = 2, kStateAdd = 3, kStatePremultiplied = 13;
    inline constexpr uint32_t kModePremultiplied = 7;

    /// The client's rows (the first column of the later ones draw alpha where the first draws opaque and alpha-keyed).
    inline constexpr std::array<std::array<uint32_t, kStockColumns>, 3> kStockRows = {{
        {0, 1, 2, 10, 3, 4, 5},
        {2, 2, 2, 10, 3, 4, 5},
        {2, 2, 2, 10, 3, 4, 5},
    }};

    /// Set once the premultiplied state is in the device's tables (InstallBlendModes).
    inline bool g_premultipliedState = false;

    /// The device state of a material's blend mode, for the readers that do not go through the table (the ribbon
    /// emitters read the client's own seven-entry table of states).
    inline uint32_t StateOf(uint32_t mode, bool premultipliedState)
    {
        if (mode < kStockColumns)
            return kStockRows[0][mode];
        return mode == kModePremultiplied ? (premultipliedState ? kStatePremultiplied : kStateAdd) : kStateAlpha;
    }

    // --- Blend add (mode 7) for particles, and its alpha reference and fog ------------------------------------------
    //
    // A particle record's blend is turned into a device state at load (CM2Model::InitializeLoaded, our native: 0..6 as
    // the client's switch), kept in the emitter's CParticleMat, then turned back into a material blend mode when drawn:
    // ParticleBlendToM2Blend (Wow.exe 0x0081CA20, eax in and out, a jump table of 11 cases) read by DrawParticle
    // (0x008214E0) and SortAdditiveParticleElements (0x0081F9E0). Its first 16 bytes are replaced by a read of a table of
    // ours, so the state a newer particle of blend 7 keeps (kParticleStateBlendAdd) comes back as material mode 7 (or 4,
    // the client's additive, with ParticleBlendAdd off).
    //
    // Retail's particle blend 7 is its material blend 7, BlendAdd (One, InvSrcAlpha): the same index space as the
    // materials (the client's own switch maps particle 0..6 as material 0..6; particle blends 0..7 are Opaque,
    // AlphaKey, Alpha, NoAlphaAdd, Add, Mod, Mod2x, BlendAdd).
    inline constexpr uintptr_t kParticleToM2Site = ::wxl::offsets::ParticleBlendToM2Blend;
    inline constexpr std::array<uint8_t, 16> kParticleToM2Stock = {0x83, 0xF8, 0x0A, 0x77, 0x2B, 0xFF, 0x24, 0x85,
                                                                   0x54, 0xCA, 0x81, 0x00, 0xB8, 0x01, 0x00, 0x00};
    /// The device state (CParticleMat blend) a newer particle of blend 7 keeps: the premultiplied state.
    inline constexpr uint32_t kParticleStateBlendAdd = kStatePremultiplied;
    /// The material mode the client's additive particles draw with (state 3, Add).
    inline constexpr uint32_t kModeAdd = 4;

    /// `cmp eax,15 ; ja zero ; movzx eax, byte [eax + table] ; ret ; zero: xor eax,eax ; ret`.
    inline std::array<uint8_t, 16> ParticleToM2Code(uint32_t table)
    {
        std::array<uint8_t, 16> c = {0x83, 0xF8, 0x0F, 0x77, 0x08, 0x0F, 0xB6, 0x80, 0, 0, 0, 0, 0xC3, 0x33, 0xC0, 0xC3};
        for (int i = 0; i < 4; ++i) c[8 + i] = static_cast<uint8_t>(table >> (8 * i));
        return c;
    }

    /// The material mode of each particle state: the client's cases (1, 2, 3, 4, 5, 10), the blend add state 13 as
    /// mode 7 (or the client's additive, mode 4, without ParticleBlendAdd), every other state 0 as the client's default.
    inline std::array<uint8_t, 16> ParticleToM2Table(bool blendAdd)
    {
        std::array<uint8_t, 16> t{};
        t[1] = 1, t[2] = 2, t[3] = 4, t[4] = 5, t[5] = 6, t[10] = 3;
        t[kParticleStateBlendAdd] = static_cast<uint8_t>(blendAdd ? kModePremultiplied : kModeAdd);
        return t;
    }

    // CM2SceneRender::SetupMaterial's alpha reference (0x0081FF74..0x0081FFA0): mode 0 -> 0, mode 1 -> the element's
    // alpha x 0.878, any other -> 1/255 (the float at 0x00A45564), then CShaderEffect::SetAlphaRef. Mode 7 adds its
    // colour where its alpha is 0 too (One, InvSrcAlpha): tested at 1/255 its glow is cut off where the texture or the
    // particle's alpha is 0. Retail tests no alpha there: 12.1.7 pixel\particle_mod (permutation 52) multiplies by
    // step(cutoff, t0.a) with the EXP2 cutoff (0 by default) and discards nothing else; combiners_mod discards only for
    // its alpha-key classes. The 18 bytes from 0x0081FF7E: mode 1 as before, every other mode's reference read from a
    // table of ours (and eax & 15).
    inline constexpr uintptr_t kAlphaRefSite = ::wxl::offsets::CM2SceneRender::SetupMaterial_alphaRefModeSwitch;
    inline constexpr std::array<uint8_t, 18> kAlphaRefStock = {0x83, 0xE8, 0x00, 0x74, 0x1B, 0x83, 0xE8, 0x01, 0x74,
                                                               0x08, 0xD9, 0x05, 0x64, 0x55, 0xA4, 0x00, 0xEB, 0x10};
    /// The client's 1/255 (0x00A45564), as its bits.
    inline constexpr uint32_t kAlphaRefBits = 0x3B808081;

    /// `cmp eax,1 ; je alphakey(+0x0D) ; and eax,15 ; fld dword [eax*4 + table] ; jmp setref(+0x11) ; nop`.
    inline std::array<uint8_t, 18> AlphaRefCode(uint32_t table)
    {
        std::array<uint8_t, 18> c = {0x83, 0xF8, 0x01, 0x74, 0x0D, 0x83, 0xE0, 0x0F, 0xD9,
                                     0x04, 0x85, 0, 0, 0, 0, 0xEB, 0x11, 0x90};
        for (int i = 0; i < 4; ++i) c[11 + i] = static_cast<uint8_t>(table >> (8 * i));
        return c;
    }

    /// The alpha reference of each mode, as the client's (0 for mode 0, 1/255 past it), mode 7 0 with the rule.
    /// Mode 1 never reads it (the alpha key keeps its own branch).
    inline std::array<uint32_t, 16> AlphaRefBits(bool rule)
    {
        std::array<uint32_t, 16> t{};
        for (uint32_t m = 1; m < 16; ++m) t[m] = kAlphaRefBits;
        if (rule) t[kModePremultiplied] = 0;
        return t;
    }

    // CM2SceneRender::SetupLighting's fog mode (0x0081FB7B: `mov eax,[ecx*4 + 0x00A45390]`, s_fogModes, seven entries):
    // mode 7 reads the dword after the table (0x00A453AC, 0: unfogged). Repointed to a table of ours. With the rule
    // mode 7 is fogged toward black (fog mode 2, as the additive modes): retail's fog for a premultiplied draw is
    // colour (1 - f) + alpha f fogColour (12.1.7 particle_mod, cb0[2].x == 4); the client's fixed fog gives colour
    // (1 - f) toward black, without the second term (an approximation, not confirmed against retail; the client's s_fogModes[7]).
    inline constexpr uintptr_t kFogReadField = ::wxl::offsets::CM2SceneRender::SetupLighting_fogModeRead + 3;
    inline constexpr uintptr_t kStockFogModes = ::wxl::offsets::s_fogModes;
    inline constexpr std::array<uint32_t, kStockColumns> kStockFogRow = {1, 1, 1, 2, 2, 3, 4};

    /// The fog mode of each material mode: the client's seven, mode 7 black (2) with the rule or unfogged (0, what the
    /// client read past its table), modes past 7 unfogged.
    inline std::array<uint32_t, 16> FogModes(bool rule)
    {
        std::array<uint32_t, 16> t{};
        for (uint32_t m = 0; m < kStockColumns; ++m) t[m] = kStockFogRow[m];
        t[kModePremultiplied] = rule ? 2u : 0u;
        return t;
    }

    /// The added device state of a premultiplied particle whose model is fading (its emitter's alpha scale under 1):
    /// source factor the device's blend factor (the scale), destination InvSrcAlpha. Retail multiplies the colour of
    /// such a draw by its fades (12.1.7 particle_mod: `rgb *= r0.y` when cb0[26].x == 4, r0.y = cb0[6].x x the depth
    /// fade x the cutoff step); the client's emitter puts the model's alpha in the vertices' alpha only
    /// (CParticleEmitter2::InterpolateAllTracks 0x00979E90: alpha x m_alphaScale), so a fading model's premultiplied
    /// particles would keep their whole glow. Not confirmed: that cb0[6].x is the model's alpha.
    inline constexpr uint32_t kStateBlendAddFaded = 14;

    /// Set once the particle blend, alpha reference and fog reads are ours (render/BlendAdd.cpp).
    inline bool g_blendAddInstalled = false;

    /// The table: the client's seven columns, mode 7 the premultiplied state (or additive when that state is not in
    /// the device's tables), every mode past it plain alpha, so no material can reach past the table.
    inline std::array<uint32_t, kRows * kRowEntries> Table(bool premultipliedState)
    {
        std::array<uint32_t, kRows * kRowEntries> t{};
        for (uint32_t row = 0; row < kRows; ++row)
            for (uint32_t mode = 0; mode < kRowEntries; ++mode)
            {
                uint32_t state = kStateAlpha;
                if (mode < kStockColumns)
                    state = kStockRows[row < kStockRows.size() ? row : kStockRows.size() - 1][mode];
                else if (mode == kModePremultiplied)
                    state = premultipliedState ? kStatePremultiplied : kStateAdd;
                t[row * kRowEntries + mode] = state;
            }
        return t;
    }
}
