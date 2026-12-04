// SPDX-License-Identifier: GPL-3.0-or-later
// What the pieces of the CPU sheet composition share (SheetCompose.cpp, SheetComposeBlend.cpp): the channels of a
// 0xAARRGGBB pixel.

#pragma once

#include <cstdint>

namespace wxl_modern_m2::character::sheet::detail
{
    constexpr uint32_t A(uint32_t c) { return c >> 24; }
    constexpr uint32_t R(uint32_t c) { return (c >> 16) & 0xFF; }
    constexpr uint32_t G(uint32_t c) { return (c >> 8) & 0xFF; }
    constexpr uint32_t B(uint32_t c) { return c & 0xFF; }
    constexpr uint32_t Pack(uint32_t a, uint32_t r, uint32_t g, uint32_t b) { return a << 24 | r << 16 | g << 8 | b; }
}
