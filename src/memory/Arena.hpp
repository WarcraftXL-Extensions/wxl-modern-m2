// SPDX-License-Identifier: GPL-3.0-or-later
// The large-model arena (memory/Arena.cpp): a 32-bit address range kept for large buffers, reserved at load or for the
// first buffer asked.

#pragma once

#include <cstdint>

struct ModernM2MemorySettings;

namespace wxl_modern_m2
{
    /// Reserves the range of ArenaMb now (ArenaAtStart) or for the first buffer asked; nothing when Arena is off.
    void InstallArena(const ModernM2MemorySettings& settings);

    /// Logs what is reserved and committed, and since when.
    void ArenaSummary(const char* moment);

    /// Commits a range for `size` bytes; the out values are what ArenaFree takes back. Null when the arena is off, full or
    /// the commit failed: the caller then allocates on its own.
    void* ArenaAlloc(uint32_t size, uint32_t* outOffset, uint32_t* outSize);

    /// Decommits a range ArenaAlloc gave and returns it to the arena.
    void ArenaFree(uint32_t offset, uint32_t size);

    /// Logs the process's committed, reserved and free address space and the arena's, under `reason`.
    void ArenaLogAddressSpace(const char* reason);
}
