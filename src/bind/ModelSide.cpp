// SPDX-License-Identifier: GPL-3.0-or-later
// The newer models' side table: open addressing by shared model, backward-shift deletion. Its writers (a model's load
// and release) take a lock; its readers (FindModel: every frame, from the main thread and the animation's workers) take
// none: a sequence count, odd while a writer moves slots, tells a reader to look again (a shared lock taken on
// every lookup bounced its one cache line between the threads).

#include "bind/ModelSide.hpp"
#include "bind/SkinSplit.hpp"

#include <windows.h>

#include <atomic>
#include <cstdint>

namespace wxl_modern_m2::bind
{
    namespace
    {
        constexpr uint32_t kSlots = 16384; // 512 KB; a session holds a few thousand shared models at most

        ModelSide g_slots[kSlots];
        uint32_t g_count = 0;
        SRWLOCK g_lock = SRWLOCK_INIT;
        /// Even when no writer is inside, odd while one changes the slots (seqlock).
        std::atomic<uint32_t> g_sequence{0};

        /// A slot's model read by a reader while a writer may write it: a whole aligned 32-bit word.
        const void* SharedAt(uint32_t i)
        {
            return std::atomic_ref<const void*>(g_slots[i].shared).load(std::memory_order_relaxed);
        }

        uint32_t Home(const void* shared)
        {
            const auto p = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(shared));
            return (p >> 4) * 2654435761u % kSlots;
        }

        /// A writer: the lock, and the sequence odd for as long as it holds it (a full barrier each way, lock add).
        struct Exclusive
        {
            Exclusive()
            {
                AcquireSRWLockExclusive(&g_lock);
                g_sequence.fetch_add(1, std::memory_order_acq_rel);
            }
            ~Exclusive()
            {
                g_sequence.fetch_add(1, std::memory_order_acq_rel);
                ReleaseSRWLockExclusive(&g_lock);
            }
        };
    }

    bool AddModel(const void* shared, uint8_t* base, uint32_t fileSize)
    {
        Exclusive lock;
        if (g_count >= kSlots - kSlots / 8)
            return false;
        for (uint32_t i = Home(shared);; i = (i + 1) % kSlots)
        {
            ModelSide& s = g_slots[i];
            if (s.shared == shared || !s.shared)
            {
                g_count += !s.shared;
                s = ModelSide{shared, base, fileSize, 0, 0, nullptr, nullptr, nullptr, nullptr};
                return true;
            }
        }
    }

    ModelSide* FindModel(const void* shared)
    {
        if (!shared)
            return nullptr;
        for (;;)
        {
            const uint32_t before = g_sequence.load(std::memory_order_acquire);
            if (before & 1)
            {
                YieldProcessor(); // a writer is moving slots
                continue;
            }
            if (!std::atomic_ref<uint32_t>(g_count).load(std::memory_order_relaxed))
                return nullptr;
            ModelSide* found = nullptr;
            // Bounded: a writer caught halfway can make a chain look endless; the sequence then sends the reader back.
            for (uint32_t i = Home(shared), n = 0; n < kSlots; i = (i + 1) % kSlots, ++n)
            {
                const void* at = SharedAt(i);
                if (at == shared)
                {
                    found = &g_slots[i];
                    break;
                }
                if (!at)
                    break;
            }
            std::atomic_thread_fence(std::memory_order_acquire);
            if (g_sequence.load(std::memory_order_relaxed) == before)
                return found;
        }
    }

    uint8_t* RemoveModel(const void* shared, ModelExtras** extras, Skeleton** skeleton)
    {
        Exclusive lock;
        uint32_t i = Home(shared);
        while (g_slots[i].shared != shared)
        {
            if (!g_slots[i].shared)
                return nullptr;
            i = (i + 1) % kSlots;
        }
        uint8_t* base = g_slots[i].base;
        if (extras)
            *extras = g_slots[i].extras;
        if (skeleton)
            *skeleton = g_slots[i].skeleton;
        FreeSplit(g_slots[i].split); // the skin it was made for goes with the model
        g_slots[i] = {};
        --g_count;
        // Backward shift: the slots after the hole that could live in it move up, so no probe chain breaks.
        for (uint32_t j = (i + 1) % kSlots; g_slots[j].shared; j = (j + 1) % kSlots)
        {
            const uint32_t home = Home(g_slots[j].shared);
            const bool between = i <= j ? (home > i && home <= j) : (home > i || home <= j);
            if (!between)
            {
                g_slots[i] = g_slots[j];
                g_slots[j] = {};
                i = j;
            }
        }
        return base;
    }

    uint32_t ModelCount() { return g_count; }
}
