// SPDX-License-Identifier: GPL-3.0-or-later
// A pool of persistent threads that runs the items of one job beside the thread that hands it out, and returns once
// every item is done. Made for the AnimateMT phase of the native scene animate (animate/AnimateThreads.hpp): one job per
// scene and frame, a few hundred items.

#pragma once

#include <cstdint>

namespace wxl_modern_m2::animate::pool
{
    inline constexpr uint32_t kMaxWorkers = 31;

    /// The workers the AnimateThreads setting's automatic value (-1) gives: the physical cores less two (the main
    /// thread and the rest of the process), at most 8; none on a machine of two cores or fewer.
    uint32_t AutoWorkers(uint32_t physicalCores);

    /// Physical cores of the machine (logical processors when Windows does not say).
    uint32_t PhysicalCores();

    /// One item, on whichever thread claims it.
    using ItemFn = void (*)(void* context, uint32_t index);

    /// What the last job did.
    struct Stats
    {
        uint32_t count;                    ///< items of the job
        uint32_t joined;                   ///< workers that took part (the calling thread excepted)
        uint32_t items[kMaxWorkers + 1];   ///< items run by each: [0] the calling thread, [1..] the workers
        uint64_t busy[kMaxWorkers + 1];    ///< time stamp counter ticks each spent running items
        uint64_t waitTicks;                ///< the calling thread's wait for the workers, once no item was left
    };

    /// Workers sleep on an address (WaitOnAddress) between jobs. A job is open from Open to Close: a worker that
    /// wakes while it is open joins it and claims items `chunk` at a time; one that wakes after it closed goes back
    /// to sleep without touching it, so the calling thread never waits for a worker's wake-up, only for the items
    /// workers already claimed. One job at a time, from one thread.
    class Pool
    {
    public:
        Pool() = default;
        ~Pool() { Stop(); }
        Pool(const Pool&) = delete;
        Pool& operator=(const Pool&) = delete;

        /// Starts `workers` threads (at most kMaxWorkers); the number started.
        uint32_t Start(uint32_t workers);
        /// Ends and joins the workers (the game never does: they sleep until the process ends).
        void Stop();
        uint32_t Workers() const { return m_workers; }

        /// Opens a job of `count` items and wakes the workers. The calling thread's x87 and SSE control words are
        /// carried to the workers, so every item computes as it would on that thread.
        void Open(ItemFn fn, void* context, uint32_t count, uint32_t chunk);
        /// The calling thread claims and runs items until none is left. A fault in an item closes the job (the workers
        /// finish what they claimed, and claim nothing more), then is raised again with its code (noncontinuable; its
        /// address and context stay with the first raise).
        void Work();
        /// Closes the job and waits for the workers still running items: a short spin, then a sleep on an address.
        /// Every item is done when it returns.
        void Close();
        /// Open, Work, Close.
        void Run(ItemFn fn, void* context, uint32_t count, uint32_t chunk);

        const Stats& LastStats() const { return m_stats; }

    private:
        static unsigned long __stdcall ThreadMain(void* param);
        void WorkerLoop(uint32_t slot);
        uint32_t RunItems();
        void WorkGuarded();

        struct Padded
        {
            volatile long value;
            char          pad[60];
        };
        struct Slot
        {
            uint32_t items;
            uint32_t joined;
            uint64_t busy;
            char     pad[48];
        };
        struct StartArg
        {
            Pool*    pool;
            uint32_t slot;
        };

        Padded   m_active{};     ///< kOpen while the job takes workers, plus the workers inside it
        Padded   m_next{};       ///< the next unclaimed item
        Padded   m_generation{}; ///< raised at each Open: what the workers sleep on
        ItemFn   m_fn      = nullptr;
        void*    m_context = nullptr;
        uint32_t m_count   = 0;
        uint32_t m_chunk   = 1;
        unsigned m_x87     = 0;
        unsigned m_sse     = 0;
        bool     m_open    = false;
        volatile long m_quit = 0;
        void*    m_threads[kMaxWorkers] = {};
        StartArg m_args[kMaxWorkers] = {};
        uint32_t m_workers = 0;
        Slot     m_slots[kMaxWorkers + 1] = {};
        Stats    m_stats{};
    };
}
