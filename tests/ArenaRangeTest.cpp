// SPDX-License-Identifier: GPL-3.0-or-later
// The arena's range: nothing reserved before the first buffer asked (or all of it at start), buffers the size of the
// largest model files committed and given back, a full or refused range answered by null, the counts of its summary.

#include "Check.hpp"

#include "memory/ArenaRange.hpp"

#include <atomic>
#include <thread>
#include <vector>

namespace
{
    using wxl_modern_m2::ArenaRange;

    constexpr uint64_t kMb = 1024u * 1024u;

    /// The bytes of the allocation `base` begins, reserved and committed (0, 0 when `base` begins none).
    void Allocation(const uint8_t* base, uint64_t& reserved, uint64_t& committed)
    {
        reserved = committed = 0;
        const uint8_t* at = base;
        for (;;)
        {
            MEMORY_BASIC_INFORMATION mbi{};
            if (!VirtualQuery(at, &mbi, sizeof mbi) || mbi.AllocationBase != base || mbi.State == MEM_FREE) return;
            (mbi.State == MEM_COMMIT ? committed : reserved) += mbi.RegionSize;
            at += mbi.RegionSize;
        }
    }

    struct Buffer
    {
        uint8_t* data = nullptr;
        uint32_t offset = 0, size = 0;
    };

    Buffer Ask(ArenaRange& range, uint32_t bytes, ArenaRange::Event* event = nullptr)
    {
        Buffer b;
        b.data = static_cast<uint8_t*>(range.Alloc(bytes, &b.offset, &b.size, event));
        if (b.data)
        {
            // The whole buffer is the caller's to write: its first and last bytes.
            b.data[0] = 0xA5;
            b.data[bytes - 1] = 0x5A;
        }
        return b;
    }

    void NothingBeforeTheFirstBuffer()
    {
        ArenaRange range;
        range.Configure(true, 64 * kMb, false);
        CHECK(range.Start());
        ArenaRange::State s = range.Snapshot();
        CHECK(s.base == nullptr && s.reservedBytes == 0 && s.when == ArenaRange::Reserved::Never);
        CHECK(s.committed == 0 && s.given == 0 && s.refused == 0);

        ArenaRange::Event event = ArenaRange::Event::None;
        const Buffer a = Ask(range, uint32_t(kMb), &event);
        CHECK(a.data && event == ArenaRange::Event::ReservedNow);
        CHECK((reinterpret_cast<uintptr_t>(a.data) & 0xF) == 0 && a.data[-1] == ArenaRange::kHeaderBytes);
        s = range.Snapshot();
        CHECK(s.base && s.reservedBytes == 64 * kMb && s.when == ArenaRange::Reserved::AtFirstBuffer);
        CHECK(s.given == 1 && s.live == 1 && s.committed == a.size && s.committedPeak == a.size && s.largestAsked == kMb);
        // The system agrees: one allocation of 64 MB, the buffer's pages committed and no others.
        uint64_t reserved = 0, committed = 0;
        Allocation(s.base, reserved, committed);
        CHECK(reserved + committed == 64 * kMb && committed == a.size);

        const Buffer b = Ask(range, 4096, &event);
        CHECK(b.data && event == ArenaRange::Event::None);
        range.Free(a.offset, a.size);
        range.Free(b.offset, b.size);
        s = range.Snapshot();
        CHECK(s.live == 0 && s.committed == 0 && s.given == 2 && s.committedPeak == a.size + b.size);
        CHECK(s.freeBytes == 64 * kMb && s.largestFree == 64 * kMb);
        Allocation(s.base, reserved, committed);
        CHECK(reserved == 64 * kMb && committed == 0);
        range.Release();
        Allocation(s.base, reserved, committed);
        CHECK(reserved == 0 && committed == 0);
    }

    // The three largest model buffers of a retail character set: a 33.0 MB model, a 25.0 MB one, a 23.5 MB skeleton
    // file (each read whole into one buffer, the model's with 8 bytes before it).
    constexpr uint32_t kLargest[] = { 33049482 + 8, 25003768 + 8, 23462688 };

    void TheLargestModelFiles()
    {
        ArenaRange range;
        range.Configure(true, 128 * kMb, false);
        range.Start();
        Buffer held[3];
        uint64_t committed = 0;
        for (int i = 0; i < 3; ++i)
        {
            held[i] = Ask(range, kLargest[i]);
            CHECK(held[i].data && held[i].size >= kLargest[i] + ArenaRange::kHeaderBytes);
            committed += held[i].size;
        }
        ArenaRange::State s = range.Snapshot();
        CHECK(s.live == 3 && s.committed == committed && s.largestAsked == kLargest[0] && s.refused == 0);
        // The middle one given back and asked again: the same place.
        range.Free(held[1].offset, held[1].size);
        const Buffer again = Ask(range, kLargest[1]);
        CHECK(again.data == held[1].data);
        for (const Buffer& b : { held[0], again, held[2] })
            range.Free(b.offset, b.size);
        s = range.Snapshot();
        CHECK(s.committed == 0 && s.committedPeak == committed && s.largestFree == 128 * kMb);
        range.Release();
    }

    void FullRangeAnswersNull()
    {
        // 48 MiB: the 33.0 MB model (31.5 MiB) leaves 16.5 MiB.
        ArenaRange range;
        range.Configure(true, 48 * kMb, false);
        const Buffer first = Ask(range, kLargest[0]);
        CHECK(first.data != nullptr);
        // The same again does not fit in what is left: null, the caller allocates on its own; a 16.5 MB skeleton file
        // (15.7 MiB) still fits.
        const Buffer second = Ask(range, kLargest[0]);
        CHECK(second.data == nullptr);
        const Buffer third = Ask(range, 16503384);
        CHECK(third.data != nullptr);
        const ArenaRange::State s = range.Snapshot();
        CHECK(s.given == 2 && s.refused == 1 && s.live == 2 && s.committed == first.size + third.size);
        // A size no range holds.
        CHECK(range.Alloc(UINT32_MAX, nullptr, nullptr) == nullptr && range.Snapshot().refused == 2);
        range.Release();
    }

    void ReservedAtStart()
    {
        ArenaRange range;
        range.Configure(true, 64 * kMb, true);
        CHECK(range.Start());
        ArenaRange::State s = range.Snapshot();
        CHECK(s.base && s.reservedBytes == 64 * kMb && s.when == ArenaRange::Reserved::AtStart && s.committed == 0);
        uint64_t reserved = 0, committed = 0;
        Allocation(s.base, reserved, committed);
        CHECK(reserved == 64 * kMb && committed == 0);
        ArenaRange::Event event = ArenaRange::Event::ReservedNow;
        const Buffer a = Ask(range, uint32_t(kMb), &event);
        CHECK(a.data && event == ArenaRange::Event::None && range.Snapshot().when == ArenaRange::Reserved::AtStart);
        range.Release();
    }

    void OffGivesNothing()
    {
        ArenaRange range;
        range.Configure(false, 64 * kMb, true);
        CHECK(range.Start());
        ArenaRange::Event event = ArenaRange::Event::ReservedNow;
        CHECK(range.Alloc(uint32_t(kMb), nullptr, nullptr, &event) == nullptr && event == ArenaRange::Event::None);
        const ArenaRange::State s = range.Snapshot();
        CHECK(s.base == nullptr && s.reservedBytes == 0 && s.refused == 1 && s.reserveFailed == 0);
        range.Free(0, 4096); // nothing to give back to: ignored
    }

    void RefusedRangeToldOnce()
    {
        if (sizeof(void*) != 4) return; // a 64-bit process has the room
        // 3.9 GB of a 32-bit address space in one piece: the system has no such range.
        ArenaRange range;
        range.Configure(true, 4000 * kMb, false);
        CHECK(range.Start()); // not wanted at start: nothing asked, nothing refused
        ArenaRange::Event event = ArenaRange::Event::None;
        CHECK(range.Alloc(uint32_t(kMb), nullptr, nullptr, &event) == nullptr && event == ArenaRange::Event::ReserveFailed);
        CHECK(range.Alloc(uint32_t(kMb), nullptr, nullptr, &event) == nullptr && event == ArenaRange::Event::None);
        const ArenaRange::State s = range.Snapshot();
        CHECK(s.base == nullptr && s.refused == 2 && s.reserveFailed == 2 && s.when == ArenaRange::Reserved::Never);

        ArenaRange atStart;
        atStart.Configure(true, 4000 * kMb, true);
        CHECK(!atStart.Start());
        CHECK(atStart.Alloc(uint32_t(kMb), nullptr, nullptr, &event) == nullptr && event == ArenaRange::Event::None);
    }

    void OneRangeForManyThreads()
    {
        ArenaRange range;
        range.Configure(true, 64 * kMb, false);
        std::atomic<int> made{ 0 }, given{ 0 };
        std::vector<std::thread> threads;
        for (int t = 0; t < 6; ++t)
            threads.emplace_back([&] {
                for (int i = 0; i < 200; ++i)
                {
                    ArenaRange::Event event = ArenaRange::Event::None;
                    const Buffer b = Ask(range, 64 * 1024 + 4096 * (i % 7), &event);
                    made += event == ArenaRange::Event::ReservedNow;
                    if (!b.data) continue;
                    ++given;
                    range.Free(b.offset, b.size);
                }
            });
        for (std::thread& t : threads)
            t.join();
        const ArenaRange::State s = range.Snapshot();
        CHECK(made == 1 && given == 1200 && s.given == 1200 && s.refused == 0 && s.live == 0 && s.committed == 0);
        CHECK(s.freeBytes == 64 * kMb && s.largestFree == 64 * kMb);
        range.Release();
    }
}

int main()
{
    NothingBeforeTheFirstBuffer();
    TheLargestModelFiles();
    FullRangeAnswersNull();
    ReservedAtStart();
    OffGivesNothing();
    RefusedRangeToldOnce();
    OneRangeForManyThreads();
    std::printf("%d failure(s)\n", g_failures);
    return g_failures ? 1 : 0;
}
