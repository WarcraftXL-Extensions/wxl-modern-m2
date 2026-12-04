// SPDX-License-Identifier: GPL-3.0-or-later
// "wxl.m2arena": the large-model address range of wxl-modern-m2. A consumer keeps a copy of this header.

#ifndef WXL_M2ARENA_API_H
#define WXL_M2ARENA_API_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define WXL_M2ARENA_API_NAME    "wxl.m2arena"
#define WXL_M2ARENA_API_VERSION 1

/// A 32-bit address range reserved at engine start, before world loading fragments the address space.
typedef struct WXL_M2ArenaApi
{
    uint32_t structSize;
    uint32_t apiVersion;

    /// Commits a range for `size` bytes; the out values are what Free takes back. Null when the arena is
    /// off, full or the commit failed: the caller then allocates on its own.
    void*(__cdecl* Alloc)(uint32_t size, uint32_t* outOffset, uint32_t* outSize);

    /// Decommits a range Alloc gave and returns it to the arena.
    void(__cdecl* Free)(uint32_t offset, uint32_t size);

    /// Logs the process's committed, reserved and free address space and the arena's, under `reason`.
    void(__cdecl* LogAddressSpace)(const char* reason);
} WXL_M2ArenaApi;

#ifdef __cplusplus
}
#endif

#endif // WXL_M2ARENA_API_H
