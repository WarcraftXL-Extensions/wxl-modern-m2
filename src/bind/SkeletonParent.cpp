// SPDX-License-Identifier: GPL-3.0-or-later
// A skeleton file's parent: its sequences made the model's too (bind/SkeletonParent.hpp). The merged sequences'
// plan, the bones matched, the bounds, records and lookup written; the tracks' merge is SkeletonParentTracks.cpp.

#include "bind/SkeletonParent.hpp"
#include "bind/SkeletonParentInternal.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <new>
#include <vector>

namespace wxl_modern_m2::bind
{
    using namespace detail;

    namespace
    {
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
