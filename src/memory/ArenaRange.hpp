// SPDX-License-Identifier: GPL-3.0-or-later
// The large-model arena's address range: reserved at start or for the first buffer asked, committed a buffer at a
// time, and counted. No client code and no log: memory/Arena.cpp says what happens.

#pragma once

#include "FreeList.hpp"

#include <windows.h>

#include <algorithm>
#include <cstdint>
#include <mutex>

namespace wxl_modern_m2
{
    /// A range of 32-bit addresses and its free list, sorted by offset. Pages are committed per buffer, outside the
    /// lock: the commit is a kernel call that zero-fills megabytes, and loader threads must not queue on it.
    class ArenaRange
    {
    public:
        /// When the range was reserved.
        enum class Reserved : uint8_t
        {
            Never,         ///< not reserved: off, or no buffer asked yet
            AtStart,       ///< by Start, before the client loads anything
            AtFirstBuffer, ///< by the first Alloc
        };

        /// What an Alloc did besides giving its buffer.
        enum class Event : uint8_t
        {
            None,
            ReservedNow,   ///< this buffer made the range
            ReserveFailed, ///< the range could not be made (told for the first failure only; each one is counted)
        };

        /// The range and its use, as of one moment.
        struct State
        {
            const uint8_t* base          = nullptr;
            uint64_t       reservedBytes = 0;
            Reserved       when          = Reserved::Never;
            SYSTEMTIME     at{};               ///< the local time the range was reserved at
            uint64_t       committed     = 0;  ///< bytes committed now
            uint64_t       committedPeak = 0;  ///< the most they were
            uint32_t       live          = 0;  ///< buffers given and not taken back
            uint64_t       given         = 0;  ///< buffers given since the start
            uint64_t       refused       = 0;  ///< buffers asked and not given (off, no range, full, no commit)
            uint32_t       largestAsked  = 0;  ///< the largest buffer asked, in bytes
            uint32_t       reserveFailed = 0;  ///< times the range was asked of the system and not had
            uint64_t       freeBytes     = 0;  ///< of the reserved range
            uint64_t       largestFree   = 0;
        };

        static constexpr uint32_t kPageSize    = 0x1000;
        static constexpr uint32_t kPadding     = 0x20; ///< room around each buffer
        static constexpr uint32_t kHeaderBytes = 0x10; ///< the pointer handed out sits this far into its range

        /// `enabled` off: no range, no buffer. `atStart` off: the range is made by the first Alloc, not by Start.
        void Configure(bool enabled, uint64_t bytes, bool atStart, size_t freeListCapacity = 256)
        {
            m_enabled  = enabled;
            m_bytes    = bytes;
            m_atStart  = atStart;
            m_capacity = freeListCapacity;
        }

        /// Reserves the range now when it is on and wanted at start. False when it was wanted and not had.
        bool Start()
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            return !m_enabled || !m_atStart || EnsureLocked(Reserved::AtStart);
        }

        /// Commits a range for `size` bytes; null when the arena is off, could not be reserved, is full, or the
        /// commit failed. The out values are what Free takes back.
        void* Alloc(uint32_t size, uint32_t* outOffset, uint32_t* outSize, Event* event = nullptr)
        {
            if (event) *event = Event::None;
            const bool fits = size <= UINT32_MAX - kPadding - kPageSize;
            const uint32_t need = fits ? AlignUp(size + kPadding, kPageSize) : 0;
            uint32_t offset = 0;
            {
                std::lock_guard<std::mutex> lock(m_mutex);
                m_largestAsked = std::max(m_largestAsked, size);
                const bool had = m_base != nullptr;
                const uint32_t failures = m_reserveFailed;
                const bool range = fits && EnsureLocked(Reserved::AtFirstBuffer);
                if (event && !had && m_base) *event = Event::ReservedNow;
                if (event && failures == 0 && m_reserveFailed == 1) *event = Event::ReserveFailed;
                if (!range || !m_free.Take(need, offset))
                {
                    ++m_refused;
                    return nullptr;
                }
                // Counted before the commit, taken back if it fails: one lock on the way that gives a buffer.
                ++m_given;
                ++m_live;
                m_committed += need;
                m_committedPeak = std::max(m_committedPeak, m_committed);
            }
            // VirtualAlloc commits the whole range or nothing: on failure the range just goes back.
            if (!VirtualAlloc(m_base + offset, need, MEM_COMMIT, PAGE_READWRITE))
            {
                std::lock_guard<std::mutex> lock(m_mutex);
                m_free.GiveBack(offset, need);
                --m_given;
                --m_live;
                m_committed -= need;
                ++m_refused;
                return nullptr;
            }
            uint8_t* ptr = m_base + offset + kHeaderBytes;
            ptr[-1] = kHeaderBytes;
            if (outOffset) *outOffset = offset;
            if (outSize) *outSize = need;
            return ptr;
        }

        /// Decommits a range Alloc gave and returns it to the free list.
        void Free(uint32_t offset, uint32_t size)
        {
            if (!m_base || size == 0) return;
            VirtualFree(m_base + offset, size, MEM_DECOMMIT);
            std::lock_guard<std::mutex> lock(m_mutex);
            m_free.GiveBack(offset, size);
            if (m_live) --m_live;
            m_committed -= std::min<uint64_t>(m_committed, size);
        }

        State Snapshot()
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            State s;
            s.base          = m_base;
            s.reservedBytes = m_base ? m_bytes : 0;
            s.when          = m_when;
            s.at            = m_at;
            s.committed     = m_committed;
            s.committedPeak = m_committedPeak;
            s.live          = m_live;
            s.given         = m_given;
            s.refused       = m_refused;
            s.largestAsked  = m_largestAsked;
            s.reserveFailed = m_reserveFailed;
            for (const FreeList::Range& r : m_free.Ranges())
            {
                s.freeBytes += r.size;
                s.largestFree = std::max<uint64_t>(s.largestFree, r.size);
            }
            return s;
        }

        /// Gives the whole range back to the system: nothing it gave may still be in use.
        void Release()
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            if (m_base) VirtualFree(m_base, 0, MEM_RELEASE);
            m_base = nullptr;
            m_when = Reserved::Never;
            m_free = FreeList{};
            m_committed = 0;
            m_live = 0;
        }

    private:
        static uint32_t AlignUp(uint32_t value, uint32_t align) { return (value + align - 1u) & ~(align - 1u); }

        bool EnsureLocked(Reserved when)
        {
            if (m_base) return true;
            if (!m_enabled || m_bytes == 0 || m_bytes > UINT32_MAX) return false;
            auto* base = static_cast<uint8_t*>(VirtualAlloc(nullptr, SIZE_T(m_bytes), MEM_RESERVE, PAGE_READWRITE));
            if (!base)
            {
                ++m_reserveFailed;
                return false;
            }
            m_base = base;
            m_when = when;
            GetLocalTime(&m_at);
            m_free.Reset(uint32_t(m_bytes), m_capacity);
            return true;
        }

        std::mutex m_mutex;
        uint8_t*   m_base = nullptr;
        FreeList   m_free;
        uint64_t   m_bytes    = 0;
        size_t     m_capacity = 256; // ranges the free list holds before it grows
        bool       m_enabled  = false;
        bool       m_atStart  = false;
        Reserved   m_when     = Reserved::Never;
        SYSTEMTIME m_at{};
        uint64_t   m_committed = 0, m_committedPeak = 0, m_given = 0, m_refused = 0;
        uint32_t   m_live = 0, m_largestAsked = 0, m_reserveFailed = 0;
    };
}
