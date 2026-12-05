// SPDX-License-Identifier: GPL-3.0-or-later
// A skeleton file's parent's tracks made the model's (bind/SkeletonParentInternal.hpp): a pair of tracks checked, a
// track's tables rewritten to hold both files' sequences, the attachments compared, the events' times taken from PEDC.

#include "bind/SkeletonParentInternal.hpp"

#include <cstring>

namespace wxl_modern_m2::bind::detail
{
    /// Why a pair of tracks (the model's, its parent's) cannot be made one, or null. `own`, `theirs`: the two
    /// files' sequence counts; `tables`: how many tables the track has (times, and keys but for an event).
    const char* TrackProblem(const uint8_t* mine, const uint8_t* base, uint32_t tables, uint32_t own, uint32_t theirs)
    {
        const bool myLoop = Loop(mine) != kNoLoop, baseLoop = Loop(base) != kNoLoop;
        for (uint32_t a = 0; a < tables; ++a)
        {
            const uint32_t m = TableOf(mine, a).count, b = TableOf(base, a).count;
            if (!myLoop && m != 0 && m != own)
                return "a track of its skeleton has a table that is neither empty nor one entry per sequence";
            if (!baseLoop && b != 0 && b != theirs)
                return "a track of its parent has a table that is neither empty nor one entry per sequence";
            if (m != TableOf(mine, 0).count || b != TableOf(base, 0).count)
                return "a track's keys and times do not have the same table";
        }
        if (!myLoop && baseLoop && TableOf(mine, 0).count)
            return "a track is per sequence in its skeleton and on a global loop in its parent";
        return nullptr;
    }

    /// One track of the model's made to hold both files' sequences (TrackProblem said it can): a track of a
    /// global loop of the model's kept as it is, in every sequence; one only the parent has, on a global loop,
    /// taken as it is (the parent's loops are the model's first ones); else each table becomes the model's entries
    /// then the parent's, written over the parent's table (as long), or into the room beside.
    void MergeTrack(uint8_t* mine, const uint8_t* base, uint32_t tables, const Plan& plan, Room& room, Entry* scratch,
                    ParentUse& use)
    {
        const bool write = !room.measure;
        if (Loop(mine) != kNoLoop)
        {
            use.ownLoops += write;
            return;
        }
        const uint32_t own = TableOf(mine, 0).count, theirs = TableOf(base, 0).count;
        if (Loop(base) != kNoLoop)
        {
            // TrackProblem: the model's is empty here.
            if (write)
            {
                std::memcpy(mine, base, 4 + 8 * tables);
                ++use.parentLoops;
            }
            return;
        }
        if (!own && !theirs)
            return;
        for (uint32_t a = 0; a < tables; ++a)
        {
            Table& out = TableOf(mine, a);
            const Table from = TableOf(base, a);
            Entry* table = from.count >= plan.total ? At<Entry>(from.at) : room.Take(plan.total);
            if (!write)
                continue;
            const Entry* myEntries = At<const Entry>(out.at);
            const Entry* baseEntries = At<const Entry>(from.at);
            for (uint32_t j = 0; j < plan.own; ++j)
                scratch[j] = out.count ? myEntries[j] : Entry{0, 0};
            for (uint32_t k = 0; k < plan.parents; ++k)
            {
                if (plan.ownData[k] != 0xFFFF)
                    scratch[plan.own + k] = out.count ? myEntries[plan.ownData[k]] : Entry{0, 0};
                else
                    scratch[plan.own + k] = from.count ? baseEntries[plan.source[k]] : Entry{0, 0};
            }
            std::memcpy(table, scratch, sizeof(Entry) * plan.total);
            out = {plan.total, Pointer(table)};
        }
        if (write)
        {
            if (!own)
                Type(mine) = *reinterpret_cast<const uint16_t*>(base);
            else if (theirs && Type(mine) != *reinterpret_cast<const uint16_t*>(base))
                ++use.interpolations;
            ++use.tracks;
        }
    }

    /// The model's attachments are its parent's, one for one (id and bone): their tracks can be made one.
    bool SameAttachments(const client::M2Data& model, const ParentArrays& parent, uint32_t own, uint32_t theirs)
    {
        if (model.m_attachments.m_count != parent.attachments.m_count)
            return false;
        const auto* mine = At<const uint8_t>(model.m_attachments.m_offset);
        const auto* base = At<const uint8_t>(parent.attachments.m_offset);
        for (uint32_t i = 0; i < model.m_attachments.m_count; ++i)
        {
            if (std::memcmp(mine + kAttachment * i, base + kAttachment * i, 6) != 0) // id (4), bone (2)
                return false;
            if (TrackProblem(mine + kAttachment * i + kAttachmentTrack, base + kAttachment * i + kAttachmentTrack, 2, own, theirs))
                return false;
        }
        return true;
    }

    /// The events' times in the parent's sequences, from the model's PEDC chunk (an array of tracks, the
    /// parent's event data: a track per event of the model, an entry per sequence of the parent; its offsets from
    /// the chunk's data; it holds the times of the parent's streamed sequences too). Each event's table
    /// becomes its own entries then PEDC's, written over PEDC's table.
    ///
    /// Every event that has a table gets one entry per sequence, whatever PEDC holds: the client reads an event's
    /// entry by the sequence's index with no look at the table's count (CM2Model::ProcessEventCallbacks 0x00830FB0,
    /// CM2Model::GetEventSequenceTime 0x00827780; the key tracks' reader, CM2Model::FindKey 0x008284D0, takes entry
    /// 0 past the count). An event without a PEDC track of that shape gets its table from the room beside, the
    /// parent's sequences without a time. An event on a global loop is read at entry 0 always: left.
    void MergeEvents(client::M2Data& model, std::span<uint8_t> chunk, const Plan& plan, uint32_t theirs, Room& room,
                     Entry* scratch, ParentUse& use)
    {
        const bool write = !room.measure;
        uint32_t count = 0, at = 0;
        if (chunk.size() >= 8)
        {
            std::memcpy(&count, chunk.data(), 4);
            std::memcpy(&at, chunk.data() + 4, 4);
        }
        const bool tracks = count && count == model.m_events.m_count && at <= chunk.size() && (chunk.size() - at) / 12 >= count;
        auto* events = At<uint8_t>(model.m_events.m_offset);
        const uint32_t base = Pointer(chunk.data());
        for (uint32_t e = 0; e < model.m_events.m_count; ++e)
        {
            uint8_t* mine = events + kEvent * e + kEventTrack;
            Table& out = TableOf(mine, 0);
            if (Loop(mine) != kNoLoop)
                continue;
            Table from{0, 0};
            if (tracks)
            {
                const uint8_t* track = chunk.data() + at + 12 * e;
                from = TableOf(track, 0);
                if (Loop(track) != kNoLoop || from.count != theirs || from.count < plan.total || from.at > chunk.size() ||
                    (chunk.size() - from.at) / sizeof(Entry) < from.count)
                    from = {0, 0};
            }
            // No table and none to take: the client skips the event (its table's count is 0).
            if (!out.count && !from.count)
                continue;
            Entry* table = from.count ? reinterpret_cast<Entry*>(chunk.data() + from.at) : room.Take(plan.total);
            if (!write)
                continue;
            const Entry* myEntries = At<const Entry>(out.at);
            for (uint32_t j = 0; j < plan.own; ++j)
                scratch[j] = j < out.count ? myEntries[j] : Entry{0, 0};
            for (uint32_t k = 0; k < plan.parents; ++k)
            {
                Entry entry{0, 0};
                if (plan.ownData[k] != 0xFFFF)
                    entry = plan.ownData[k] < out.count ? myEntries[plan.ownData[k]] : Entry{0, 0};
                else if (from.count)
                {
                    const Entry theirEntry = table[plan.source[k]];
                    if (theirEntry.count && theirEntry.at <= chunk.size() && (chunk.size() - theirEntry.at) / 4 >= theirEntry.count)
                        entry = {theirEntry.count, base + theirEntry.at};
                }
                scratch[plan.own + k] = entry;
            }
            std::memcpy(table, scratch, sizeof(Entry) * plan.total);
            out = {plan.total, Pointer(table)};
            if (from.count)
                ++use.events;
            else
                ++use.eventsLeft;
        }
    }
}
