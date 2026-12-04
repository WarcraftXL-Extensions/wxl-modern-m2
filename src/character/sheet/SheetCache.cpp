// SPDX-License-Identifier: GPL-3.0-or-later
// Composed skin sheets shared between components (character/sheet/SheetCache.hpp).

#include "character/sheet/SheetCache.hpp"

#include <vector>

namespace wxl_modern_m2::character::sheet
{
    void Run(Job& job)
    {
        if (!job.dropped.load())
        {
            job.started = true;
            job.out = Compose(job.request, &job.stats);
        }
        job.done = true;
    }

    void SharedSheets::SetIdleBudget(size_t bytes)
    {
        m_idleBudget = bytes;
        Trim();
    }

    SharedSheets::Entry* SharedSheets::Acquire(const std::string& key, const std::shared_ptr<Job>& job, bool& submit)
    {
        submit = false;
        auto& slot = m_byKey[key];
        if (!slot)
        {
            slot = std::make_unique<Entry>();
            slot->key = key;
            slot->id = m_nextId++;
            m_byId[slot->id] = slot.get();
        }
        Entry& e = *slot;
        const bool failed = !e.mips && (!e.job || (e.job->done.load() && !e.job->out));
        if (failed)
        {
            // New, or its composition gave nothing (a file not decoded that a later read may give): made with this job.
            e.job = job;
            submit = job != nullptr;
        }
        else if (e.mips)
            ++m_totals.reused;
        else
            ++m_totals.joined;
        ++e.refs;
        e.peakRefs = e.refs > e.peakRefs ? e.refs : e.peakRefs;
        e.idleSince = 0;
        return &e;
    }

    bool SharedSheets::Take(Entry& e)
    {
        if (!e.mips && e.job && e.job->done.load())
        {
            e.mips = e.job->out;
            e.stats = e.job->stats;
            e.recipe = e.job->recipe;
            if (e.mips)
            {
                ++m_totals.composed;
                m_totals.workerMs += e.stats.ms;
            }
            e.job.reset();
        }
        return e.mips != nullptr;
    }

    void SharedSheets::Release(Entry* e)
    {
        if (!e || !e->refs)
            return;
        if (--e->refs)
            return;
        if (!e->mips)
        {
            // Nobody waits for it any more: the worker skips it if it has not started, its result unused otherwise.
            if (e->job)
            {
                e->job->dropped = true;
                ++m_totals.dropped;
            }
            Erase(e);
            return;
        }
        e->idleSince = ++m_releases;
        Trim();
    }

    SharedSheets::Entry* SharedSheets::ById(uint32_t id) const
    {
        const auto it = m_byId.find(id);
        return it != m_byId.end() ? it->second : nullptr;
    }

    size_t SharedSheets::HeldBytes(uint32_t* entries, uint32_t* holders) const
    {
        size_t total = 0;
        uint32_t n = 0, h = 0;
        for (const auto& [key, e] : m_byKey)
            if (e->refs)
            {
                total += e->mips ? e->mips->bytes.size() : 0;
                ++n, h += e->refs;
            }
        if (entries)
            *entries = n;
        if (holders)
            *holders = h;
        return total;
    }

    size_t SharedSheets::IdleBytes(uint32_t* entries) const
    {
        size_t total = 0;
        uint32_t n = 0;
        for (const auto& [key, e] : m_byKey)
            if (!e->refs && e->mips)
                total += e->mips->bytes.size(), ++n;
        if (entries)
            *entries = n;
        return total;
    }

    void SharedSheets::Trim()
    {
        size_t idle = IdleBytes();
        while (idle > m_idleBudget)
        {
            Entry* oldest = nullptr;
            for (const auto& [key, e] : m_byKey)
                if (!e->refs && e->mips && (!oldest || e->idleSince < oldest->idleSince))
                    oldest = e.get();
            if (!oldest)
                break;
            idle -= oldest->mips->bytes.size();
            ++m_totals.evicted;
            Erase(oldest);
        }
    }

    void SharedSheets::Erase(Entry* e)
    {
        if (m_evict)
            m_evict(*e);
        if (e->job)
            e->job->dropped = true;
        m_byId.erase(e->id);
        const std::string key = e->key; // a copy: the entry (and its key) is gone past the erase
        m_byKey.erase(key);
    }

    void SharedSheets::Clear()
    {
        std::vector<Entry*> all;
        for (const auto& [key, e] : m_byKey)
            all.push_back(e.get());
        for (Entry* e : all)
            Erase(e);
    }
}
