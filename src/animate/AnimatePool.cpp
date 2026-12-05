// SPDX-License-Identifier: GPL-3.0-or-later
// The animation pool (animate/AnimatePool.hpp): persistent workers asleep on an address, a job open while its items are
// handed out, the calling thread working beside them and waiting only for the items they claimed.

#include "animate/AnimatePool.hpp"

#include "wxl/Common.hpp"

#include <windows.h>
#include <float.h>
#include <intrin.h>

#include <cwchar>
#include <vector>

namespace wxl_modern_m2::animate::pool
{
    namespace
    {
        constexpr long     kOpen = 0x40000000; ///< m_active: the job takes workers
        constexpr uint32_t kSpin = 4000;       ///< pauses before sleeping on the last workers (a few tens of microseconds)
        /// The x87 fields carried to the workers: precision, rounding, infinity, exception masks.
        constexpr unsigned kX87Mask = _MCW_PC | _MCW_RC | _MCW_IC | _MCW_EM;
        /// The SSE fields carried to the workers: rounding, exception masks, denormals (MXCSR's control bits).
        constexpr unsigned kSseMask = _MCW_RC | _MCW_EM | _MCW_DN;

        void NameThread(void* thread, uint32_t slot)
        {
            using SetDescriptionFn = HRESULT(WINAPI*)(HANDLE, PCWSTR);
            static const auto setDescription = reinterpret_cast<SetDescriptionFn>(
                reinterpret_cast<void*>(GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "SetThreadDescription")));
            if (!setDescription) return;
            wchar_t name[32] = L"wxl M2 animation ";
            size_t at = std::wcslen(name);
            if (slot >= 10) name[at++] = wchar_t(L'0' + slot / 10);
            name[at++] = wchar_t(L'0' + slot % 10);
            name[at]   = 0;
            setDescription(thread, name);
        }
    }

    uint32_t AutoWorkers(uint32_t physicalCores)
    {
        if (physicalCores <= 2) return 0;
        const uint32_t workers = physicalCores - 2;
        return workers < 8 ? workers : 8;
    }

    uint32_t PhysicalCores()
    {
        DWORD bytes = 0;
        GetLogicalProcessorInformation(nullptr, &bytes);
        if (bytes)
        {
            std::vector<SYSTEM_LOGICAL_PROCESSOR_INFORMATION> info(bytes / sizeof(SYSTEM_LOGICAL_PROCESSOR_INFORMATION) + 1);
            if (GetLogicalProcessorInformation(info.data(), &bytes))
            {
                uint32_t cores = 0;
                for (size_t i = 0; i < bytes / sizeof(SYSTEM_LOGICAL_PROCESSOR_INFORMATION); ++i)
                    if (info[i].Relationship == RelationProcessorCore) ++cores;
                if (cores) return cores;
            }
        }
        SYSTEM_INFO system{};
        GetNativeSystemInfo(&system);
        return system.dwNumberOfProcessors ? system.dwNumberOfProcessors : 1;
    }

    uint32_t Pool::Start(uint32_t workers)
    {
        if (m_workers) return m_workers;
        if (workers > kMaxWorkers) workers = kMaxWorkers;
        m_quit = 0;
        for (uint32_t i = 0; i < workers; ++i)
        {
            m_args[i] = { this, i + 1 };
            // A reserve of 256 KiB: AnimateMT's frames are small, and the client's address space is 32-bit.
            HANDLE thread = CreateThread(nullptr, 256 * 1024, &Pool::ThreadMain, &m_args[i],
                                         STACK_SIZE_PARAM_IS_A_RESERVATION, nullptr);
            if (!thread) break;
            NameThread(thread, i + 1);
            m_threads[m_workers++] = thread;
        }
        return m_workers;
    }

    void Pool::Stop()
    {
        if (!m_workers) return;
        Close();
        _InterlockedExchange(&m_quit, 1);
        _InterlockedIncrement(&m_generation.value);
        WakeByAddressAll(const_cast<long*>(&m_generation.value));
        WaitForMultipleObjects(m_workers, reinterpret_cast<HANDLE*>(m_threads), TRUE, INFINITE);
        for (uint32_t i = 0; i < m_workers; ++i)
        {
            CloseHandle(m_threads[i]);
            m_threads[i] = nullptr;
        }
        m_workers = 0;
    }

    unsigned long __stdcall Pool::ThreadMain(void* param)
    {
        const StartArg* arg = static_cast<const StartArg*>(param);
        arg->pool->WorkerLoop(arg->slot);
        return 0;
    }

    uint32_t Pool::RunItems()
    {
        const ItemFn   fn      = m_fn;
        void* const    context = m_context;
        const uint32_t count   = m_count;
        const uint32_t chunk   = m_chunk;
        uint32_t       done    = 0;
        for (;;)
        {
            const uint32_t first = uint32_t(_InterlockedExchangeAdd(&m_next.value, long(chunk)));
            if (first >= count) return done;
            const uint32_t end = count - first > chunk ? first + chunk : count;
            for (uint32_t i = first; i < end; ++i) fn(context, i);
            done += end - first;
        }
    }

    void Pool::WorkerLoop(uint32_t slot)
    {
        long     seen = m_generation.value;
        unsigned x87  = 0;
        unsigned sse  = 0;
        __control87_2(0, 0, &x87, &sse);
        for (;;)
        {
            long generation = m_generation.value;
            while (generation == seen)
            {
                WaitOnAddress(const_cast<long*>(&m_generation.value), &seen, sizeof seen, INFINITE);
                generation = m_generation.value;
            }
            seen = generation;
            if (m_quit) return;

            // Joins the job if it is still open; a job closed meanwhile is left alone (its fields may change).
            long active = m_active.value;
            bool joined = false;
            while (active & kOpen)
            {
                const long before = _InterlockedCompareExchange(&m_active.value, active + 1, active);
                if (before == active)
                {
                    joined = true;
                    break;
                }
                active = before;
            }
            if (!joined) continue;

            if ((x87 & kX87Mask) != (m_x87 & kX87Mask)) __control87_2(m_x87, kX87Mask, &x87, nullptr);
            if ((sse & kSseMask) != (m_sse & kSseMask)) __control87_2(m_sse, kSseMask, nullptr, &sse);

            const uint64_t start = __rdtsc();
            const uint32_t items = RunItems();
            Slot&          own   = m_slots[slot];
            // A worker can join the same job twice (woken for the one before, it saw this one open): it adds up.
            own.items += items;
            own.busy += __rdtsc() - start;
            own.joined = 1;
            if (_InterlockedDecrement(&m_active.value) == 0) WakeByAddressSingle(const_cast<long*>(&m_active.value));
        }
    }

    void Pool::Open(ItemFn fn, void* context, uint32_t count, uint32_t chunk)
    {
        Close();
        m_fn      = fn;
        m_context = context;
        m_count   = count;
        m_chunk   = chunk ? chunk : 1;
        __control87_2(0, 0, &m_x87, &m_sse);
        for (Slot& s : m_slots) s = {};
        m_stats       = {};
        m_stats.count = count;
        m_next.value  = 0;
        m_open        = true;
        // Nothing worth waking a worker for: the calling thread runs it alone.
        if (!m_workers || count <= m_chunk) return;
        _InterlockedExchange(&m_active.value, kOpen);
        _InterlockedIncrement(&m_generation.value);
        WakeByAddressAll(const_cast<long*>(&m_generation.value));
    }

    void Pool::WorkGuarded()
    {
        bool  faulted = false;
        DWORD code    = 0;
        WXL_SEH_TRY(::wxl::seh::Catch::Any)
        {
            m_slots[0].items = RunItems();
        }
        WXL_SEH_EXCEPT
        {
            faulted = true;
            code    = WXL_SEH_CODE();
        }
        if (!faulted) return;
        // The workers finish what they claimed and claim nothing more; then the fault goes on.
        Close();
        RaiseException(code, EXCEPTION_NONCONTINUABLE, 0, nullptr);
    }

    void Pool::Work()
    {
        if (!m_open) return;
        const uint64_t start = __rdtsc();
        WorkGuarded();
        m_slots[0].busy = __rdtsc() - start;
    }

    void Pool::Close()
    {
        if (!m_open) return;
        m_open = false;
        const uint64_t start  = __rdtsc();
        const long     inside = _InterlockedAnd(&m_active.value, ~kOpen) & ~kOpen;
        if (inside)
        {
            for (uint32_t spin = 0; spin < kSpin && m_active.value; ++spin) YieldProcessor();
            long now;
            while ((now = m_active.value) != 0)
                WaitOnAddress(const_cast<long*>(&m_active.value), &now, sizeof now, INFINITE);
        }
        m_stats.waitTicks = __rdtsc() - start;
        for (uint32_t s = 0; s <= m_workers; ++s)
        {
            m_stats.items[s] = m_slots[s].items;
            m_stats.busy[s]  = m_slots[s].busy;
            if (s) m_stats.joined += m_slots[s].joined;
        }
    }

    void Pool::Run(ItemFn fn, void* context, uint32_t count, uint32_t chunk)
    {
        Open(fn, context, count, chunk);
        Work();
        Close();
    }
}
