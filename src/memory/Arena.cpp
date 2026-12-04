// SPDX-License-Identifier: GPL-3.0-or-later
// The large-model arena: a 32-bit address range, reserved for the first buffer a caller asks (or at load:
// ArenaAtStart).

#include "memory/Arena.hpp"

#include "memory/ArenaRange.hpp"
#include "memory/MemorySettings.hpp"

#include "wxl/Log.hpp"

#include <windows.h>

#include <algorithm>
#include <cstdint>
#include <format>
#include <string>

using namespace wxl;

namespace
{
    using wxl_modern_m2::ArenaRange;

    constexpr uint64_t kMegabyte = 1024u * 1024u;

    double Megabytes(uint64_t bytes) { return static_cast<double>(bytes) / static_cast<double>(kMegabyte); }

    ArenaRange g_arena;
    uint32_t   g_sizeMb  = 0;
    bool       g_enabled = false;

    /// When and where the range was reserved, for a log line.
    std::string ReservedWhen(const ArenaRange::State& s)
    {
        if (s.when == ArenaRange::Reserved::Never)
        {
            if (!g_enabled) return "never: Arena is off";
            if (s.reserveFailed) return std::format("never: the system refused the range {} time(s)", s.reserveFailed);
            return "never: no buffer was asked of it";
        }
        return std::format("at 0x{:08X}, {} {:02}:{:02}:{:02}", static_cast<uint32_t>(reinterpret_cast<uintptr_t>(s.base)),
                           s.when == ArenaRange::Reserved::AtStart ? "at start (ArenaAtStart)," : "for the first buffer asked, at",
                           s.at.wHour, s.at.wMinute, s.at.wSecond);
    }
}

void* wxl_modern_m2::ArenaAlloc(uint32_t size, uint32_t* outOffset, uint32_t* outSize)
{
    ArenaRange::Event event = ArenaRange::Event::None;
    void* buffer = g_arena.Alloc(size, outOffset, outSize, &event);
    if (event == ArenaRange::Event::ReservedNow)
        Log::Info("m2-memory: large-model arena: {} MB reserved {} (a buffer of {:.1f} MB); nothing was reserved before",
                  g_sizeMb, ReservedWhen(g_arena.Snapshot()), Megabytes(size));
    else if (event == ArenaRange::Event::ReserveFailed)
        Log::Warn("m2-memory: large-model arena: the system refused a range of {} MB for the first buffer asked ({:.1f} MB): "
                  "the arena gives no buffer and its callers allocate on their own; lower ArenaMb",
                  g_sizeMb, Megabytes(size));
    return buffer;
}

void wxl_modern_m2::ArenaFree(uint32_t offset, uint32_t size) { g_arena.Free(offset, size); }

/// A coarse snapshot of the process's 32-bit address space, and the arena's free space.
void wxl_modern_m2::ArenaLogAddressSpace(const char* reason)
{
    SYSTEM_INFO info{};
    GetSystemInfo(&info);
    uintptr_t address = reinterpret_cast<uintptr_t>(info.lpMinimumApplicationAddress);
    const uintptr_t maximum = reinterpret_cast<uintptr_t>(info.lpMaximumApplicationAddress);
    uint64_t committed = 0, reserved = 0, freeBytes = 0, largestFree = 0;
    while (address < maximum)
    {
        MEMORY_BASIC_INFORMATION mbi{};
        if (!VirtualQuery(reinterpret_cast<const void*>(address), &mbi, sizeof(mbi)) || !mbi.RegionSize) break;
        const uint64_t bytes = static_cast<uint64_t>(mbi.RegionSize);
        if (mbi.State == MEM_COMMIT) committed += bytes;
        else if (mbi.State == MEM_RESERVE) reserved += bytes;
        else if (mbi.State == MEM_FREE)
        {
            freeBytes += bytes;
            largestFree = std::max(largestFree, bytes);
        }
        const uintptr_t next = address + static_cast<uintptr_t>(mbi.RegionSize);
        if (next <= address) break;
        address = next;
    }

    const ArenaRange::State arena = g_arena.Snapshot();
    Log::Info("client-memory: reason={} commit_mb={:.1f} reserve_mb={:.1f} free_mb={:.1f} largest_free_mb={:.1f} "
              "arena_free_mb={:.1f} arena_largest_mb={:.1f}",
              reason ? reason : "unknown", Megabytes(committed), Megabytes(reserved), Megabytes(freeBytes),
              Megabytes(largestFree), Megabytes(arena.freeBytes), Megabytes(arena.largestFree));
}

// Nothing in this extension allocates from the range: the model files it reads go to the client's own allocator
// (SIMD::AllocA16). The range is for a caller of ArenaAlloc, so it is reserved for the first buffer one asks,
// and a session without a caller keeps its address space. ArenaAtStart reserves it at load, on the loader thread,
// before world loading fragments the address space, as was done until then: a range taken at the first large buffer
// races the client's own loads for it. ArenaAlloc returns null when the arena is off or not reserved, and the caller
// allocates on its own.
void wxl_modern_m2::InstallArena(const ModernM2MemorySettings& settings)
{
    const bool enabled = settings.Arena;
    const uint32_t sizeMb = uint32_t(settings.ArenaMb);
    const bool atStart = settings.ArenaAtStart;
    g_enabled = enabled;
    g_sizeMb  = sizeMb;
    g_arena.Configure(enabled, uint64_t(sizeMb) * kMegabyte, atStart);
    const bool had = g_arena.Start();
    if (!enabled)
        Log::Info("m2-memory: large-model arena: off (Arena): nothing reserved, the arena gives no buffer");
    else if (!atStart)
        Log::Info("m2-memory: large-model arena: nothing reserved at start (ArenaAtStart off; on, {} MB are reserved here, "
                  "as they were until now); the {} MB are reserved for the first buffer asked of it",
                  sizeMb, sizeMb);
    else if (had)
        Log::Info("m2-memory: large-model arena: {} MB reserved {}, nothing committed", sizeMb, ReservedWhen(g_arena.Snapshot()));
    else
        Log::Warn("m2-memory: large-model arena: the system refused a range of {} MB at start (ArenaAtStart); it is asked "
                  "again for the first buffer; lower ArenaMb",
                  sizeMb);
}

void wxl_modern_m2::ArenaSummary(const char* moment)
{
    const ArenaRange::State s = g_arena.Snapshot();
    Log::Info("m2-memory: large-model arena at {}: {:.0f} MB reserved ({}); {:.1f} MB committed now in {} buffer(s), {:.1f} MB "
              "at most; since the start {} buffer(s) given, {} refused, the largest asked {:.1f} MB",
              moment, Megabytes(s.reservedBytes), ReservedWhen(s), Megabytes(s.committed), s.live, Megabytes(s.committedPeak),
              s.given, s.refused, Megabytes(s.largestAsked));
}
