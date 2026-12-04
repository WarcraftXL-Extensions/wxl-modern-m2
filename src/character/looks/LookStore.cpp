// SPDX-License-Identifier: GPL-3.0-or-later
// The lists of the "wxl.character-look" service (character/looks/LookStore.hpp).

#include "character/looks/LookStore.hpp"

#include <algorithm>

namespace wxl_modern_m2::character::looks
{
    uint32_t Store::Set(uint64_t subject, const WXL_LookChoice* choices, uint32_t count, bool& changed)
    {
        changed = false;
        if (!count)
            return Clear(subject, changed);
        if (!choices || count > WXL_LOOK_MAX_CHOICES)
            return 0;
        Entry& entry = m_entries[subject];
        if (entry.set && entry.choices.size() == count &&
            std::equal(entry.choices.begin(), entry.choices.end(), choices, [](const WXL_LookChoice& a, const WXL_LookChoice& b) {
                return a.optionId == b.optionId && a.choiceId == b.choiceId;
            }))
            return entry.revision;
        entry.choices.assign(choices, choices + count);
        m_lists += !entry.set;
        entry.set = true;
        entry.revision = ++m_revision;
        changed = true;
        return entry.revision;
    }

    uint32_t Store::Clear(uint64_t subject, bool& changed)
    {
        changed = false;
        const auto it = m_entries.find(subject);
        if (it == m_entries.end())
            return 0;
        Entry& entry = it->second;
        if (!entry.set)
            return entry.revision;
        entry.set = false;
        entry.choices.clear();
        entry.revision = ++m_revision;
        --m_lists;
        changed = true;
        return entry.revision;
    }

    void Store::ClearAll(std::vector<uint64_t>& cleared)
    {
        cleared.clear();
        for (auto& [subject, entry] : m_entries)
        {
            if (!entry.set)
                continue;
            entry.set = false;
            entry.choices.clear();
            entry.revision = ++m_revision;
            cleared.push_back(subject);
        }
        m_lists = 0;
    }

    const Store::Entry* Store::Find(uint64_t subject) const
    {
        const auto it = m_entries.find(subject);
        return it == m_entries.end() ? nullptr : &it->second;
    }

    uint32_t Store::Revision(uint64_t subject) const
    {
        const Entry* entry = Find(subject);
        return entry ? entry->revision : 0;
    }

    size_t Store::Trim(const std::function<bool(uint64_t)>& inUse)
    {
        if (m_entries.size() <= kMaxSubjects)
            return 0;
        // The subjects that may go, the lowest revisions first: down to three quarters of the room.
        std::vector<std::pair<uint32_t, uint64_t>> idle;
        for (const auto& [subject, entry] : m_entries)
            if (subject != WXL_LOOK_SUBJECT_CREATION && !(inUse && inUse(subject)))
                idle.push_back({entry.revision, subject});
        std::sort(idle.begin(), idle.end());
        const size_t target = kMaxSubjects - kMaxSubjects / 4;
        size_t gone = 0;
        for (const auto& [revision, subject] : idle)
        {
            if (m_entries.size() <= target)
                break;
            const auto it = m_entries.find(subject);
            m_lists -= it->second.set;
            m_entries.erase(it);
            ++gone;
        }
        return gone;
    }
}
