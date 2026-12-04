// SPDX-License-Identifier: GPL-3.0-or-later
// Blend states 12, 13 and 14: the device's factor tables copied into storage with room, extended, repointed.

// The device resolves a blend state into a source and a destination factor through two tables that sit back
// to back in read-only data, so nothing can be appended in place. Each table has one reader, an instruction
// that carries its address as a displacement: rewriting those two displacements moves the tables.

#include "BlendStates.hpp"
#include "BlendModes.hpp"

#include "wxl/Log.hpp"
#include "wxl/Patch.hpp"
#include "wxl/offsets/CGxDeviceD3d.hpp"

#include <array>
#include <cstdint>
#include <span>
#include <cstring>

using namespace wxl;

namespace
{
    namespace off = offsets;

    constexpr uint32_t kStockStateCount = 12;
    constexpr uint32_t kOwnedStateCount = 16; // the stock states plus room for the added ones

    // The added states, numbered as the newer model data numbers them.
    constexpr uint32_t kStateScreenAdd = 12, kStatePremultipliedAlpha = 13;
    // Ours: a premultiplied draw whose colour is scaled by the device's blend factor (render/BlendAdd.cpp).
    constexpr uint32_t kStateBlendAddFaded = wxl_modern_m2::blend::kStateBlendAddFaded;

    // D3DBLEND values.
    constexpr uint32_t kD3dBlendOne = 2, kD3dBlendInvSrcAlpha = 6, kD3dBlendInvDestColor = 10, kD3dBlendBlendFactor = 14;

    struct AddedState
    {
        uint32_t    index;
        uint32_t    srcFactor;
        uint32_t    dstFactor;
        const char* what;
    };

    constexpr AddedState kAddedStates[] = {
        { kStateScreenAdd, kD3dBlendInvDestColor, kD3dBlendOne,
          "screen add (saturates toward white instead of clipping)" },
        { kStatePremultipliedAlpha, kD3dBlendOne, kD3dBlendInvSrcAlpha,
          "premultiplied alpha (translucent and additive from one texel)" },
        { kStateBlendAddFaded, kD3dBlendBlendFactor, kD3dBlendInvSrcAlpha,
          "premultiplied alpha, its colour scaled by the blend factor (a fading model's particles of blend 7)" },
    };

    // CGxDeviceD3d::s_srcBlend and s_dstBlend as build 12340's .rdata holds them: copied from here, so nothing
    // of the client is read before the repoint is checked.
    constexpr uint32_t kStockSrc[kStockStateCount] = { 2, 2, 5, 5, 9, 9, 9, 6, 6, 5, 2, 14 };
    constexpr uint32_t kStockDst[kStockStateCount] = { 1, 1, 6, 2, 1, 3, 2, 2, 1, 1, 2, 15 };

    // The tables the device reads from then on; static, so they outlive every device reset.
    uint32_t g_srcFactors[kOwnedStateCount]{};
    uint32_t g_dstFactors[kOwnedStateCount]{};

    static_assert(kStockStateCount < kOwnedStateCount, "no room for added states");
    static_assert(kStatePremultipliedAlpha < kOwnedStateCount, "added state past the owned tables");
    static_assert(kStateBlendAddFaded < kOwnedStateCount, "added state past the owned tables");

    /// Rewrites the table address inside one read instruction, once it holds `from`.
    bool Repoint(const char* what, uintptr_t displacementField, const uint32_t* from, const uint32_t* to)
    {
        const auto result = PatchValue<uint32_t>(what, displacementField, reinterpret_cast<uint32_t>(from),
                                                      reinterpret_cast<uint32_t>(to));
        if (!result) Log::Warn("gx-blend: {} not repointed ({})", what, result.Message());
        return bool(result);
    }
}

bool wxl_modern_m2::InstallBlendStates()
{
    std::memcpy(g_srcFactors, kStockSrc, sizeof kStockSrc);
    std::memcpy(g_dstFactors, kStockDst, sizeof kStockDst);
    for (const AddedState& state : kAddedStates)
    {
        g_srcFactors[state.index] = state.srcFactor;
        g_dstFactors[state.index] = state.dstFactor;
    }

    // Source first, the table read first in a state change; a failed destination puts the source back, so
    // the device never pairs a new source factor with a stale destination one.
    const auto* stockSrc = reinterpret_cast<const uint32_t*>(off::CGxDeviceD3d::s_srcBlend);
    const auto* stockDst = reinterpret_cast<const uint32_t*>(off::CGxDeviceD3d::s_dstBlend);
    if (!Repoint("blend source table", off::CGxDeviceD3d::IRsSendToHw_blendSrcReadDisp, stockSrc, g_srcFactors))
        return false;
    if (!Repoint("blend destination table", off::CGxDeviceD3d::IRsSendToHw_blendDstReadDisp, stockDst, g_dstFactors))
    {
        Repoint("blend source table", off::CGxDeviceD3d::IRsSendToHw_blendSrcReadDisp, g_srcFactors, stockSrc);
        return false;
    }

    for (const AddedState& state : kAddedStates)
        Log::Info("gx-blend: state {} added: {}", state.index, state.what);
    return true;
}

namespace
{
    /// Owned, static: read by every material setup from then on.
    std::array<uint32_t, wxl_modern_m2::blend::kRows * wxl_modern_m2::blend::kRowEntries> g_modeStates{};
}

bool wxl_modern_m2::InstallBlendModes(bool premultipliedState)
{
    namespace bl = blend;
    g_modeStates = bl::Table(premultipliedState);
    bl::g_premultipliedState = premultipliedState;
    // The table first (the stock stride never reaches past its first rows), then the stride that reads it; a
    // failed stride puts the table back, so the setup never reads a table with the wrong stride.
    const auto table = PatchValue<uint32_t>("blend mode table", bl::kTableField, bl::kStockTable,
                                            reinterpret_cast<uint32_t>(g_modeStates.data()));
    if (!table)
    {
        Log::Warn("gx-blend: blend mode table not repointed ({})", table.Message());
        return false;
    }
    const auto stride = Patch("blend mode row stride", bl::kStrideSite, std::span<const uint8_t>(bl::kStockStride),
                              std::span<const uint8_t>(bl::kRowStride));
    if (!stride)
    {
        Log::Warn("gx-blend: blend mode row stride not patched ({})", stride.Message());
        PatchValue<uint32_t>("blend mode table", bl::kTableField, reinterpret_cast<uint32_t>(g_modeStates.data()), bl::kStockTable);
        return false;
    }
    Log::Info("gx-blend: material blend modes 0..15 read through a table of their own (mode 7 -> state {})",
              g_modeStates[bl::kModePremultiplied]);
    return true;
}
