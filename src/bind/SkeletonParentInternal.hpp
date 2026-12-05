// SPDX-License-Identifier: GPL-3.0-or-later
// What the pieces of a skeleton file's parent composition share (SkeletonParent.cpp, SkeletonParentTracks.cpp): a
// track's tables and entries, the merged sequences' plan, the room beside the parent's file, the tracks' merge.

#pragma once

#include "bind/SkeletonParent.hpp"

#include <cstdint>
#include <span>
#include <vector>

namespace wxl_modern_m2::bind::detail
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

    inline uint32_t Pointer(const void* p) { return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(p)); }

    // A track (M2Track): interpolation +0, global loop +2, the times' table +4, the keys' table +12.
    inline uint16_t& Type(uint8_t* track) { return *reinterpret_cast<uint16_t*>(track); }
    inline uint16_t Loop(const uint8_t* track) { return *reinterpret_cast<const uint16_t*>(track + 2); }
    inline Table& TableOf(uint8_t* track, uint32_t which) { return *reinterpret_cast<Table*>(track + 4 + 8 * which); }
    inline const Table& TableOf(const uint8_t* track, uint32_t which) { return *reinterpret_cast<const Table*>(track + 4 + 8 * which); }

    inline constexpr uint16_t kNoLoop = 0xFFFF;
    inline constexpr uint32_t kBone = 0x58, kAttachment = 0x28, kEvent = 0x24;
    inline constexpr uint32_t kBoneTracks[] = {0x10, 0x24, 0x38};
    inline constexpr uint32_t kAttachmentTrack = 0x14, kEventTrack = 0x18;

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

    // SkeletonParentTracks.cpp
    const char* TrackProblem(const uint8_t* mine, const uint8_t* base, uint32_t tables, uint32_t own, uint32_t theirs);
    void MergeTrack(uint8_t* mine, const uint8_t* base, uint32_t tables, const Plan& plan, Room& room, Entry* scratch,
                    ParentUse& use);
    bool SameAttachments(const client::M2Data& model, const ParentArrays& parent, uint32_t own, uint32_t theirs);
    void MergeEvents(client::M2Data& model, std::span<uint8_t> chunk, const Plan& plan, uint32_t theirs, Room& room,
                     Entry* scratch, ParentUse& use);
}
