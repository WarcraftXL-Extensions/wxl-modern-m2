// SPDX-License-Identifier: GPL-3.0-or-later
// The settings of the large-model arena (memory/Arena.hpp).

#pragma once

#include <wxl/Annotate.hpp>

struct WXL_SETTINGS("ModernM2") ModernM2MemorySettings
{
    /// The arena gives large model buffers out of an address range of its own, reserved for the first buffer asked of
    /// it. Nothing in this extension asks: without a caller nothing is reserved. Off: the arena gives no buffer.
    WXL_SETTING() bool Arena = true;
    /// The size of that range, in MB.
    WXL_SETTING(range(64, 2048), step = 64) int ArenaMb = 128;
    /// Reserve that range at start, before the world's loads break the address space up, rather than for the first
    /// buffer asked: ArenaMb of the 32-bit address space held from the start, used or not. Needs Arena.
    WXL_SETTING() bool ArenaAtStart = false;
};
