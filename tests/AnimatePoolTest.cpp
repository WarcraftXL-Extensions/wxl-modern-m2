// SPDX-License-Identifier: GPL-3.0-or-later
// The animation pool on real threads (animate/AnimatePool.hpp). Every item of a job runs exactly once, all of
// them before Run returns (the serial phase after it sees each one finished, and none changes after); jobs follow each
// other without one item of a job running in the next; the workers take part and carry the caller's x87 precision; a
// fault in an item on the calling thread closes the job before it goes on; idle workers cost no processor time.

#include "animate/AnimatePool.hpp"

#include "wxl/Common.hpp"

#include <windows.h>
#include <float.h>
#include <intrin.h>

#include <cstdio>
#include <cstring>
#include <vector>

using namespace wxl_modern_m2::animate::pool;

namespace
{
    int g_failures = 0;

    void Check(bool ok, const char* what)
    {
        std::printf("%s %s\n", ok ? "ok  " : "FAIL", what);
        if (!ok) ++g_failures;
    }

    constexpr uint32_t kModels = 1200;

    struct Model
    {
        volatile long animated; ///< times run
        volatile long stamp;    ///< the job that ran it last
        DWORD         thread;
        unsigned      x87;
        char          pad[48];
    };

    struct Frame
    {
        Model*        models;
        long          job;
        uint32_t      spin;          ///< up to this many ticks of work per item
        long          faultAt;       ///< the calling thread's item of this rank in the job faults (0: its first); -1 none
        DWORD         caller;
        volatile long stale;         ///< items that found their model not stamped by the previous job
        bool          faulted;
        long          callerItems;   ///< the items the calling thread has begun in this job
    };

    void Spin(uint64_t ticks)
    {
        const uint64_t start = __rdtsc();
        while (__rdtsc() - start < ticks) YieldProcessor();
    }

    void Item(void* context, uint32_t index)
    {
        Frame& f = *static_cast<Frame*>(context);
        Model& m = f.models[index];
        if (m.stamp != f.job - 1) _InterlockedIncrement(&f.stale);
        if (f.faultAt >= 0 && GetCurrentThreadId() == f.caller && !f.faulted && f.callerItems++ >= f.faultAt)
        {
            f.faulted = true;
            RaiseException(0xE0A10001, 0, 0, nullptr);
        }
        if (f.spin) Spin((index * 2654435761u) % f.spin);
        __control87_2(0, 0, &m.x87, nullptr);
        m.thread = GetCurrentThreadId();
        _InterlockedIncrement(&m.animated);
        _InterlockedExchange(&m.stamp, f.job);
    }

    /// Run under the SDK's fault guard (no C++ object here): true when the item's fault came out of it.
    bool RunCatching(Pool& pool, Frame& frame, uint32_t count)
    {
        bool caught = false;
        WXL_SEH_TRY(wxl::seh::Catch::Any)
        {
            pool.Run(&Item, &frame, count, 4);
        }
        WXL_SEH_EXCEPT
        {
            caught = WXL_SEH_CODE() == 0xE0A10001;
        }
        return caught;
    }

    uint64_t ProcessCpu100ns()
    {
        FILETIME create, exit, kernel, user;
        GetProcessTimes(GetCurrentProcess(), &create, &exit, &kernel, &user);
        auto v = [](const FILETIME& t) { return (uint64_t(t.dwHighDateTime) << 32) | t.dwLowDateTime; };
        return v(kernel) + v(user);
    }

    /// `jobs` jobs of varied sizes on `workers` workers; the serial phase after each checks it.
    void Session(uint32_t workers, uint32_t jobs)
    {
        std::vector<Model> models(kModels);
        std::memset(models.data(), 0, sizeof(Model) * models.size());
        for (Model& m : models) m.stamp = 0;
        Pool pool;
        const uint32_t started = pool.Start(workers);
        char what[160];
        std::snprintf(what, sizeof what, "%u workers start", workers);
        Check(started == workers, what);

        static const uint32_t kSizes[] = { 0, 1, 3, 5, 17, 64, 640, 1200, 731 };
        bool exact = true, finished = true, still = true, sums = true, joinedOnce = false, several = false;
        long stale = 0;
        std::vector<long> before(kModels);
        for (uint32_t j = 1; j <= jobs; ++j)
        {
            const uint32_t count = kSizes[j % (sizeof kSizes / sizeof kSizes[0])];
            for (uint32_t i = 0; i < kModels; ++i) before[i] = models[i].animated;
            Frame frame{ models.data(), long(j), (j % 3) ? 3000u : 0u, -1, GetCurrentThreadId(), 0 };
            // The models out of this job keep their stamp: the next job starts them from it.
            for (uint32_t i = count; i < kModels; ++i) models[i].stamp = long(j);
            pool.Run(&Item, &frame, count, 4);
            stale += frame.stale;

            // The serial phase: in list order, every model of the job is done, once.
            DWORD first = 0;
            for (uint32_t i = 0; i < count; ++i)
            {
                if (models[i].stamp != long(j)) finished = false;
                if (models[i].animated != before[i] + 1) exact = false;
                if (!first) first = models[i].thread;
                else if (models[i].thread != first) several = true;
            }
            for (uint32_t i = count; i < kModels; ++i)
                if (models[i].animated != before[i]) exact = false;
            const Stats& s = pool.LastStats();
            uint32_t total = 0;
            for (uint32_t w = 0; w <= workers; ++w) total += s.items[w];
            if (total != count || s.count != count || s.joined > workers) sums = false;
            if (s.joined) joinedOnce = true;
            // Nothing runs once Run is back.
            if (j % 16 == 0)
            {
                Sleep(2);
                for (uint32_t i = 0; i < count; ++i)
                    if (models[i].animated != before[i] + 1) still = false;
            }
        }
        std::snprintf(what, sizeof what, "%u workers, %u jobs: every item runs exactly once, none outside its job", workers, jobs);
        Check(exact, what);
        Check(finished, "  every item is finished when Run returns (the serial phase sees it)");
        Check(stale == 0, "  no item of a job runs before the previous job is over");
        Check(still, "  nothing changes after Run returned");
        Check(sums, "  the items counted per thread add up to the job");
        Check(joinedOnce, "  workers take part");
        Check(several, "  a job's items run on several threads");
        pool.Stop();
        Check(pool.Workers() == 0, "  Stop joins the workers");
    }
}

int main()
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);

    Check(AutoWorkers(1) == 0 && AutoWorkers(2) == 0, "two cores or fewer: no worker (the client's own)");
    Check(AutoWorkers(3) == 1 && AutoWorkers(4) == 2 && AutoWorkers(8) == 6, "cores less two");
    Check(AutoWorkers(10) == 8 && AutoWorkers(16) == 8 && AutoWorkers(64) == 8, "at most 8");
    std::printf("     this machine: %u physical cores, %u workers by default\n", PhysicalCores(), AutoWorkers(PhysicalCores()));
    Check(PhysicalCores() >= 1, "the physical cores are counted");

    for (uint32_t workers : { 1u, 2u, 4u, 8u, 15u }) Session(workers, 400);

    // The caller's x87 precision on the workers (D3D9 leaves the main thread at 24 bits).
    {
        std::vector<Model> models(kModels);
        std::memset(models.data(), 0, sizeof(Model) * models.size());
        Pool pool;
        pool.Start(8);
        unsigned saved = 0, now = 0;
        __control87_2(0, 0, &saved, nullptr);
        __control87_2(_PC_24, _MCW_PC, &now, nullptr);
        bool same = true, onWorker = false;
        for (long j = 1; j <= 20; ++j)
        {
            Frame frame{ models.data(), j, 3000u, -1, GetCurrentThreadId(), 0 };
            pool.Run(&Item, &frame, kModels, 4);
            for (const Model& m : models)
            {
                if ((m.x87 & _MCW_PC) != _PC_24) same = false;
                if (m.thread != GetCurrentThreadId()) onWorker = true;
            }
        }
        __control87_2(saved, _MCW_PC, &now, nullptr);
        Check(onWorker && same, "items on the workers run at the caller's x87 precision (24 bits)");

        // A fault in the calling thread's first item: the job is closed and its claimed items finished before the
        // fault goes on; the next job runs whole. With more threads than processors the workers can take the whole
        // job before the calling thread claims an item: that job ran without a fault, and it is run again.
        bool caught = false;
        for (int attempt = 0; attempt < 100 && !caught; ++attempt)
        {
            Frame faulty{ models.data(), 21, 3000u, 0, GetCurrentThreadId(), 0 };
            caught = RunCatching(pool, faulty, kModels);
            if (!caught && faulty.callerItems > 0) break;
        }
        std::vector<long> after(kModels);
        for (uint32_t i = 0; i < kModels; ++i) after[i] = models[i].animated;
        Sleep(5);
        bool quiet = true;
        for (uint32_t i = 0; i < kModels; ++i)
            if (models[i].animated != after[i]) quiet = false;
        Check(caught, "a fault in an item on the calling thread comes out of Run");
        Check(quiet, "  no worker runs an item once it is out");
        for (Model& m : models) m.stamp = 21;
        Frame next{ models.data(), 22, 0u, -1, GetCurrentThreadId(), 0 };
        pool.Run(&Item, &next, kModels, 4);
        bool whole = next.stale == 0;
        for (const Model& m : models)
            if (m.stamp != 22) whole = false;
        Check(whole, "  the next job runs whole");

        // Idle workers sleep: no processor time while nothing is handed out.
        const uint64_t cpu0 = ProcessCpu100ns();
        Sleep(300);
        const uint64_t cpu = ProcessCpu100ns() - cpu0;
        std::printf("     8 idle workers, 300 ms: %.2f ms of processor time\n", double(cpu) / 1e4);
        Check(cpu < 300000, "idle workers cost no processor time (under 30 ms in 300 ms)");

        // What a frame's dispatch costs: 640 trivial items, the wait included.
        LARGE_INTEGER f, t0, t1;
        QueryPerformanceFrequency(&f);
        int64_t  total  = 0;
        uint32_t joined = 0;
        for (long j = 0; j < 200; ++j)
        {
            Sleep(1); // the workers asleep, as between two frames
            Frame frame{ models.data(), 23 + j, 0u, -1, GetCurrentThreadId(), 0 };
            for (Model& m : models) m.stamp = 22 + j;
            QueryPerformanceCounter(&t0);
            pool.Run(&Item, &frame, 640, 4);
            QueryPerformanceCounter(&t1);
            total += t1.QuadPart - t0.QuadPart;
            joined += pool.LastStats().joined;
        }
        std::printf("     a job of 640 trivial items, the workers asleep before it: %.1f us, %.1f workers joined\n",
                    double(total) * 1e6 / double(f.QuadPart) / 200.0, joined / 200.0);
        // And of 640 items of about 3 us each (an AnimateMT): what the main thread spends on them.
        int64_t heavy = 0;
        for (long j = 0; j < 100; ++j)
        {
            Sleep(1);
            Frame frame{ models.data(), 223 + j, 0u, -1, GetCurrentThreadId(), 0 };
            frame.spin = 30000; // up to 30000 ticks, about 3 us on average at 5 GHz
            for (Model& m : models) m.stamp = 222 + j;
            QueryPerformanceCounter(&t0);
            pool.Run(&Item, &frame, 640, 4);
            QueryPerformanceCounter(&t1);
            heavy += t1.QuadPart - t0.QuadPart;
        }
        Frame alone{ models.data(), 323, 30000u, -1, GetCurrentThreadId(), 0 };
        for (Model& m : models) m.stamp = 322;
        QueryPerformanceCounter(&t0);
        for (uint32_t i = 0; i < 640; ++i) Item(&alone, i);
        QueryPerformanceCounter(&t1);
        std::printf("     640 items of ~3 us: %.0f us on the pool, %.0f us on one thread\n",
                    double(heavy) * 1e6 / double(f.QuadPart) / 100.0,
                    double(t1.QuadPart - t0.QuadPart) * 1e6 / double(f.QuadPart));
        pool.Stop();
    }

    std::printf("%s\n", g_failures ? "FAILED" : "all passed");
    return g_failures ? 1 : 0;
}
