// SPDX-License-Identifier: GPL-3.0-or-later

#include "bind/WideSkins.hpp"

#include "wxl/Log.hpp"

#include <windows.h>

#include <utility>

namespace wxl_modern_m2::bind
{
    namespace
    {
        constexpr uint32_t kShortMax = 0xFFFF;
        /// The old table's size: past it a line says how many are kept now (they were left without picking before).
        constexpr size_t kOldTable = 64;

        struct Note
        {
            const void* skin = nullptr;
            const uint16_t* indices = nullptr;
            uint32_t indexCount = 0;
            std::vector<WideRange> submeshes;
        };

        std::vector<Note> g_notes;
        size_t g_most = 0;
        SRWLOCK g_lock = SRWLOCK_INIT;
    }

    void NoteWideSkin(const void* skin, const uint16_t* indices, uint32_t indexCount, std::vector<WideRange> submeshes)
    {
        if (!skin || !indices)
            return;
        AcquireSRWLockExclusive(&g_lock);
        Note* note = nullptr;
        for (Note& n : g_notes)
            if (n.skin == skin) {
                note = &n;
                break;
            }
        if (!note)
            note = &g_notes.emplace_back();
        note->skin = skin, note->indices = indices, note->indexCount = indexCount, note->submeshes = std::move(submeshes);
        const size_t count = g_notes.size();
        const bool tell = count > kOldTable && count > g_most;
        g_most = count > g_most ? count : g_most;
        ReleaseSRWLockExclusive(&g_lock);
        if (tell && (count == kOldTable + 1 || count % 64 == 0))
            wxl::Log::Info("picking: {} skins of wide submesh starts kept for the mouse's triangle test (the table once held "
                           "{}: the skins past it were tested from their 16-bit starts)", count, kOldTable);
    }

    void ForgetWideSkin(const void* skin)
    {
        if (!skin)
            return;
        AcquireSRWLockExclusive(&g_lock);
        for (size_t i = 0; i < g_notes.size(); ++i)
            if (g_notes[i].skin == skin) {
                g_notes.erase(g_notes.begin() + static_cast<ptrdiff_t>(i));
                break;
            }
        ReleaseSRWLockExclusive(&g_lock);
    }

    const uint16_t* WidenedBegin(const uint16_t* begin, uint32_t count)
    {
        if (!begin)
            return nullptr;
        const uint16_t* wide = nullptr;
        AcquireSRWLockShared(&g_lock);
        for (const Note& n : g_notes) {
            if (begin < n.indices || begin >= n.indices + n.indexCount)
                continue;
            const uint32_t low = static_cast<uint32_t>(begin - n.indices);
            if (low <= kShortMax)   // past it, a full address already
                for (const WideRange& r : n.submeshes)
                    if (r.start16 == low && r.count == count) {
                        wide = r.wide != r.start16 ? n.indices + r.wide : nullptr;
                        break;
                    }
            break;
        }
        ReleaseSRWLockShared(&g_lock);
        return wide;
    }

    uint32_t WideSkinCount()
    {
        AcquireSRWLockShared(&g_lock);
        const auto n = static_cast<uint32_t>(g_notes.size());
        ReleaseSRWLockShared(&g_lock);
        return n;
    }
}
