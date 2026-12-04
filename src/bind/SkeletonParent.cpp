// SPDX-License-Identifier: GPL-3.0-or-later
// A skeleton file's parent: its sequences made the model's too (bind/SkeletonParent.hpp).

#include "bind/SkeletonParent.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <new>
#include <vector>

namespace wxl_modern_m2::bind
{
    namespace
    {
        /// One sequence's array of a track: its count, and its pointer (or, for a streamed sequence, its offset in
        /// its key file until the file is read).
        struct Entry
        {
            uint32_t count, at;
        };

        /// A track's table: an entry per sequence (M2Array<M2Array<T>>).
        struct Table
        {
            uint32_t count, at;
        };

        template <class T>
        T* At(uint32_t pointer) { return reinterpret_cast<T*>(static_cast<uintptr_t>(pointer)); }

        uint32_t Pointer(const void* p) { return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(p)); }

        // A track (M2Track): interpolation +0, global loop +2, the times' table +4, the keys' table +12.
        uint16_t& Type(uint8_t* track) { return *reinterpret_cast<uint16_t*>(track); }
        uint16_t Loop(const uint8_t* track) { return *reinterpret_cast<const uint16_t*>(track + 2); }
        Table& TableOf(uint8_t* track, uint32_t which) { return *reinterpret_cast<Table*>(track + 4 + 8 * which); }
        const Table& TableOf(const uint8_t* track, uint32_t which) { return *reinterpret_cast<const Table*>(track + 4 + 8 * which); }

        constexpr uint16_t kNoLoop = 0xFFFF;
        constexpr uint32_t kBone = 0x58, kAttachment = 0x28, kEvent = 0x24;
        constexpr uint32_t kBoneTracks[] = {0x10, 0x24, 0x38};
        constexpr uint32_t kAttachmentTrack = 0x14, kEventTrack = 0x18;

        /// Which sequence of the two files each sequence of the model is, once they are one.
        struct Plan
        {
            uint32_t own = 0, parents = 0, total = 0;
            std::vector<uint16_t> source;            ///< [merged - own]: the parent's index
            /// [merged - own]: 0xFFFF, or the model's own sequence a parent's alias now plays (its source in the
            /// parent is one the model's skeleton holds): its entries are that sequence's, as an alias's are its
            /// source's in the files.
            std::vector<uint16_t> ownData;
            std::vector<uint16_t> merged;            ///< [the parent's index]: the merged index
            std::vector<client::M2Sequence> sequences;  ///< the merged records
            uint32_t aliasesOfOwn = 0;               ///< parent's aliases that now play a sequence of the model's own
        };

        /// The sequence an alias (flag 0x40) plays, by its links, among `count` records; `count` when they never end.
        uint32_t SourceOf(const client::M2Sequence* records, uint32_t count, uint32_t at)
        {
            for (uint32_t steps = 0; steps <= count; ++steps)
            {
                if (at >= count)
                    return count;
                if (!(records[at].m_flags & 0x40))
                    return at;
                at = records[at].m_aliasNext;
            }
            return count;
        }

        const char* MakePlan(const client::M2Data& model, const ParentArrays& parent, Plan& plan)
        {
            const uint32_t own = model.m_sequences.m_count, theirs = parent.sequences.m_count;
            if (!own || !theirs || own > theirs || theirs > 0xFFFF)
                return "its sequences and its parent's are not ones this load makes one (none, or more than its parent has)";
            const auto* mine = At<const client::M2Sequence>(model.m_sequences.m_offset);
            const auto* base = At<const client::M2Sequence>(parent.sequences.m_offset);
            plan.own = own;
            plan.merged.assign(theirs, 0xFFFF);
            for (uint32_t j = 0; j < own; ++j)
            {
                uint32_t found = theirs;
                for (uint32_t i = 0; i < theirs; ++i)
                    if (base[i].m_id == mine[j].m_id && base[i].m_variationIndex == mine[j].m_variationIndex)
                    {
                        found = i;
                        break;
                    }
                if (found == theirs || plan.merged[found] != 0xFFFF)
                    return "its skeleton holds a sequence its parent has not: the parent's tables have no room for it";
                plan.merged[found] = static_cast<uint16_t>(j);
            }
            for (uint32_t i = 0; i < theirs; ++i)
                if (plan.merged[i] == 0xFFFF)
                {
                    plan.merged[i] = static_cast<uint16_t>(own + plan.source.size());
                    plan.source.push_back(static_cast<uint16_t>(i));
                }
            plan.parents = static_cast<uint32_t>(plan.source.size());
            plan.total = own + plan.parents;
            plan.ownData.assign(plan.parents, 0xFFFF);

            // The records: the model's as they are, the parent's with their next variation taken to where it now is.
            // What each one plays: itself, or for an alias its source. A parent's alias whose source the model's
            // skeleton holds (the upright orc holds 64 and 65, not their aliases 1824 and 1826; the goblin skeleton
            // holds Stand, not its alias 804) plays the model's own: its record is that sequence's (its length, whether
            // its keys are in the file) under the alias's id, and its entries are that sequence's.
            plan.sequences.assign(mine, mine + own);
            std::vector<uint32_t> plays(plan.total);
            for (uint32_t j = 0; j < own; ++j)
                if ((plays[j] = SourceOf(mine, own, j)) == own)
                    return "an alias of its skeleton's sequences never reaches its source";
            for (uint32_t k = 0; k < plan.parents; ++k)
            {
                const uint32_t i = plan.source[k];
                client::M2Sequence record = base[i];
                plays[own + k] = own + k;
                if (record.m_flags & 0x40)
                {
                    const uint32_t source = SourceOf(base, theirs, i);
                    if (source == theirs)
                        return "an alias of its parent's sequences never reaches its source";
                    const uint32_t now = plan.merged[source];
                    plays[own + k] = now < own ? plays[now] : now;
                    if (now < own)
                    {
                        record = mine[plays[now]];
                        record.m_id = base[i].m_id;
                        record.m_variationIndex = base[i].m_variationIndex;
                        record.m_flags |= 0x40;
                        record.m_variationNext = base[i].m_variationNext;
                        plan.ownData[k] = static_cast<uint16_t>(plays[now]);
                        ++plan.aliasesOfOwn;
                    }
                }
                if (record.m_variationNext != 0xFFFF)
                {
                    if (record.m_variationNext >= theirs)
                        return "a sequence of its parent names a next variation past its sequences";
                    record.m_variationNext = plan.merged[record.m_variationNext];
                }
                plan.sequences.push_back(record);
            }
            // The alias links, made again: each sequence that plays itself heads a ring through its aliases and back, as
            // the files have them (the client walks an alias to its source, then the ring back to the sequence, without
            // a bound: CM2Shared::LoadLowPrioritySequence 0x0083DA10).
            std::vector<uint32_t> tail(plan.total);
            for (uint32_t m = 0; m < plan.total; ++m)
                if (plays[m] == m)
                {
                    plan.sequences[m].m_aliasNext = static_cast<uint16_t>(m);
                    tail[m] = m;
                }
            for (uint32_t m = 0; m < plan.total; ++m)
                if (plays[m] != m)
                {
                    const uint32_t head = plays[m];
                    if (head >= plan.total || plays[head] != head || !(plan.sequences[m].m_flags & 0x40))
                        return "an alias of its sequences and its parent's does not play a sequence that plays itself";
                    plan.sequences[tail[head]].m_aliasNext = static_cast<uint16_t>(m);
                    plan.sequences[m].m_aliasNext = static_cast<uint16_t>(head);
                    tail[head] = m;
                }
            // The variations end (the client walks them without a bound, CM2Model::LoadSequence 0x00827190).
            for (uint32_t m = 0; m < plan.total; ++m)
            {
                uint32_t at = m, steps = 0;
                for (; plan.sequences[at].m_variationNext != 0xFFFF && steps <= plan.total; ++steps)
                {
                    if (plan.sequences[at].m_variationNext >= plan.total)
                        return "a sequence names a next variation past the sequences";
                    at = plan.sequences[at].m_variationNext;
                }
                if (steps > plan.total)
                    return "the variations of a sequence never end";
            }
            return nullptr;
        }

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

        /// Room for the tables the parent's file cannot hold: measured first, then handed out.
        struct Room
        {
            Entry* next = nullptr;
            uint32_t wanted = 0; ///< entries
            bool measure = true;

            Entry* Take(uint32_t entries)
            {
                wanted += entries;
                if (measure)
                    return nullptr;
                Entry* at = next;
                next += entries;
                return at;
            }
        };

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

    bool PlaysParents(const client::M2Data& model, const Skeleton* skeleton, uint32_t index)
    {
        if (!skeleton || !skeleton->ownSequences)
            return false;
        const uint32_t source = SourceOf(At<const client::M2Sequence>(model.m_sequences.m_offset), model.m_sequences.m_count, index);
        return source >= skeleton->ownSequences;
    }

    const char* ComposeWithParent(client::M2Data& model, const ParentArrays& parent, std::span<uint8_t> events,
                                  std::span<const uint8_t> bounds, float pivotSlack, Skeleton& skeleton, ParentUse& use)
    {
        use = {};
        // The bones: the parent's, one for one by name (M2CompBone's name CRC), under the same parent bone. Most
        // children keep the parent's order (the mechagnomes, the upright orc); goblinskeleton.skel has 18 of
        // goblinmale.skel's 200 at other indices.
        const uint32_t boneCount = model.m_bones.m_count;
        if (!boneCount || boneCount != parent.bones.m_count)
            return "its bones are not its parent's (another count)";
        auto* bones = At<client::M2CompBone>(model.m_bones.m_offset);
        const auto* allParentBones = At<const client::M2CompBone>(parent.bones.m_offset);
        std::vector<uint32_t> match(boneCount);
        for (uint32_t b = 0; b < boneCount; ++b)
        {
            uint32_t found = boneCount, named = 0;
            for (uint32_t i = 0; i < boneCount; ++i)
                if (allParentBones[i].m_boneNameCRC == bones[b].m_boneNameCRC)
                {
                    ++named;
                    if (found == boneCount || i == b)
                        found = i;
                }
            if (found == boneCount || (named > 1 && found != b))
                return "its bones are not its parent's (a bone's name is not the parent's, or names several bones there)";
            match[b] = found;
            use.moved += found != b;
        }
        for (uint32_t b = 0; b < boneCount; ++b)
        {
            const uint16_t mine = bones[b].m_parentIndex, theirs = allParentBones[match[b]].m_parentIndex;
            if ((mine < boneCount) != (theirs < boneCount) || (mine < boneCount && match[mine] != theirs))
                return "its bones are not its parent's (a bone under another parent bone)";
            for (uint32_t other = 0; other < b; ++other)
                if (match[other] == match[b])
                    return "its bones are not its parent's (two bones of one name)";
            const client::M2CompBone& theirBone = allParentBones[match[b]];
            const float away = std::max({std::fabs(bones[b].m_pivot.x - theirBone.m_pivot.x),
                                         std::fabs(bones[b].m_pivot.y - theirBone.m_pivot.y),
                                         std::fabs(bones[b].m_pivot.z - theirBone.m_pivot.z)});
            use.pivot = std::max(use.pivot, away);
            use.pivotsApart += away > 0.001f;
        }
        if (!(use.pivot <= pivotSlack))
            return "its bones' pivots lie farther from its parent's than SkeletonParentPivots lets";
        auto parentBone = [&](uint32_t b) -> const client::M2CompBone& { return allParentBones[match[b]]; };
        // The global loops: the parent's are the model's first ones, so a parent's track names the same loop here.
        if (parent.loops.m_count > model.m_loops.m_count ||
            (parent.loops.m_count && std::memcmp(At<const void>(model.m_loops.m_offset), At<const void>(parent.loops.m_offset),
                                                 sizeof(client::M2Loop) * parent.loops.m_count) != 0))
            return "its global loops do not start with its parent's";

        Plan plan;
        if (const char* why = MakePlan(model, parent, plan))
            return why;
        const uint32_t theirs = parent.sequences.m_count;

        // Every track can be made one, and no two tracks of the parent share a table (each is rewritten in place).
        std::vector<std::pair<uint32_t, uint32_t>> spans;
        auto note = [&](const uint8_t* track, uint32_t tables) {
            if (Loop(track) != kNoLoop)
                return;
            for (uint32_t a = 0; a < tables; ++a)
                if (const Table t = TableOf(track, a); t.count)
                    spans.emplace_back(t.at, t.at + t.count * static_cast<uint32_t>(sizeof(Entry)));
        };
        for (uint32_t b = 0; b < boneCount; ++b)
            for (const uint32_t t : kBoneTracks)
            {
                const auto* mine = reinterpret_cast<const uint8_t*>(&bones[b]) + t;
                const auto* base = reinterpret_cast<const uint8_t*>(&parentBone(b)) + t;
                if (const char* why = TrackProblem(mine, base, 2, plan.own, theirs))
                    return why;
                note(base, 2);
            }
        const bool attachments = SameAttachments(model, parent, plan.own, theirs);
        for (uint32_t i = 0; attachments && i < parent.attachments.m_count; ++i)
            note(At<const uint8_t>(parent.attachments.m_offset) + kAttachment * i + kAttachmentTrack, 2);
        std::sort(spans.begin(), spans.end());
        for (size_t i = 1; i < spans.size(); ++i)
            if (spans[i].first < spans[i - 1].second)
                return "two tracks of its parent share a table";

        // Measured, then written: nothing is changed before the room is had.
        std::vector<Entry> scratch(plan.total);
        Room room;
        auto tracks = [&] {
            for (uint32_t b = 0; b < boneCount; ++b)
                for (const uint32_t t : kBoneTracks)
                    MergeTrack(reinterpret_cast<uint8_t*>(&bones[b]) + t, reinterpret_cast<const uint8_t*>(&parentBone(b)) + t, 2,
                               plan, room, scratch.data(), use);
            for (uint32_t i = 0; attachments && i < parent.attachments.m_count; ++i)
                MergeTrack(At<uint8_t>(model.m_attachments.m_offset) + kAttachment * i + kAttachmentTrack,
                           At<const uint8_t>(parent.attachments.m_offset) + kAttachment * i + kAttachmentTrack, 2, plan, room,
                           scratch.data(), use);
            MergeEvents(model, events, plan, theirs, room, scratch.data(), use);
        };
        tracks();
        if (room.wanted)
        {
            skeleton.room = new (std::nothrow) uint32_t[static_cast<size_t>(room.wanted) * 2];
            if (!skeleton.room)
                return "no memory for its tracks' tables";
            use.roomBytes = room.wanted * static_cast<uint32_t>(sizeof(Entry));
            skeleton.bytes += use.roomBytes;
        }
        room = {reinterpret_cast<Entry*>(skeleton.room), 0, false};
        tracks();
        use.attachments = attachments;

        // A bone the parent animates (0x200, the bone flag "transformed") is animated here too: in a sequence of
        // the model's its own entries are read, empty where its skeleton left the bone alone.
        for (uint32_t b = 0; b < boneCount; ++b)
            bones[b].m_flags |= parentBone(b).m_flags & 0x200;

        // The parent's sequences' bounds for this model (PSBC: an array of bounds, one per parent sequence).
        if (bounds.size() >= 8)
        {
            uint32_t count, at;
            std::memcpy(&count, bounds.data(), 4);
            std::memcpy(&at, bounds.data() + 4, 4);
            if (count == theirs && at <= bounds.size() && (bounds.size() - at) / sizeof(client::M2Bounds) >= count)
            {
                for (uint32_t k = 0; k < plan.parents; ++k)
                    std::memcpy(&plan.sequences[plan.own + k].m_bounds, bounds.data() + at + sizeof(client::M2Bounds) * plan.source[k],
                                sizeof(client::M2Bounds));
                use.bounds = true;
            }
        }

        // The sequences and their lookup: written over the parent's (as many), the lookup's indices taken along.
        std::memcpy(At<void>(parent.sequences.m_offset), plan.sequences.data(), sizeof(client::M2Sequence) * plan.total);
        model.m_sequences.m_count = plan.total;
        model.m_sequences.m_offset = parent.sequences.m_offset;
        auto* lookup = At<uint16_t>(parent.lookup.m_offset);
        for (uint32_t i = 0; i < parent.lookup.m_count; ++i)
            if (lookup[i] < theirs)
                lookup[i] = plan.merged[lookup[i]];
        model.m_sequenceIdxHashById.m_count = parent.lookup.m_count;
        model.m_sequenceIdxHashById.m_offset = parent.lookup.m_offset;

        skeleton.ownSequences = plan.own;
        use.own = plan.own;
        use.parents = plan.parents;
        use.aliasesOfOwn = plan.aliasesOfOwn;
        for (uint32_t k = 0; k < plan.parents; ++k)
            use.parentsStreamed += !(plan.sequences[plan.own + k].m_flags & 0x20);
        return nullptr;
    }
}
