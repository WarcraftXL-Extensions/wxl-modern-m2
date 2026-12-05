// SPDX-License-Identifier: GPL-3.0-or-later
// M2Init_NewerCameras: the camera records of a newer MD20 block (0x74 bytes each, format::kCameraStride), whose four
// tracks are positions (0x0C), target (0x2C), roll (0x4C) and field of view (0x60, format::kCameraFovTrack).
//
// In a model's full parse (s_sequenceIndex 0xFFFFFFFF) the array is first checked to lie within the block, counted in
// whole records so that no sum or product can wrap, and its offset made a pointer (0 when empty). Then, record after
// record and in each the tracks in that order, every track's arrays are made pointers, the first failure ending the
// read (what was made a pointer before stays so):
// - a track of the model's sequences (loop index 0xFFFF) is relocated here: its outer times and keys arrays always,
//   then, for each j below its count of times arrays, inner times array j and inner keys array j when the model's
//   sequence j has its keys in the file (flag 0x20), every times array before the keys; a j past the block's sequences
//   has no flags (left as an offset), and a track without keys arrays has no inner keys array written;
// - a track of a global sequence goes to the client's readers of arrays of arrays (times, then spline keys).
// While a streamed sequence k is parsed, the camera array is neither checked nor written: each track's inner times and
// keys arrays k (when it has them) are pointed into that sequence's data (s_sequenceData), and no reader is called.
// Nothing else is written: not the records' other bytes, not the header.

#include "native/Natives.hpp"

#include "client/Types.hpp"
#include "format/Newer.hpp"

#include "wxl/offsets/free/M.hpp"
#include "wxl/offsets/free/S.hpp"

#include <cstdint>

namespace wxl_modern_m2::native
{
    namespace
    {
        using namespace client;
        namespace off = ::wxl::offsets;

        constexpr uint32_t kFullParse = 0xFFFFFFFF; ///< s_sequenceIndex outside a streamed sequence's parse
        constexpr uint16_t kModelLoop = 0xFFFF;     ///< a track's loop index when it follows the model's sequences
        constexpr uint32_t kKeysInFile = 0x20;      ///< M2Sequence::m_flags: the sequence's keys lie in the model's file

        /// One of the client's array readers: the block, its size, its header and the array; non-zero once read.
        using ReaderFn = int32_t(__cdecl*)(uint8_t* base, uint32_t size, const M2Data& data, void* array);

        uint32_t AddressOf(const void* p) { return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(p)); }

        /// An array's offset made an address on `base` (0 for an empty array); its count kept.
        template <class Array>
        void Relocate(Array& array, uint32_t base)
        {
            array.m_offset = array.m_count ? base + array.m_offset : 0;
        }

        /// Inner array j of an array of arrays whose offset is already an address (counted from it, unchecked).
        template <class Outer>
        M2Array_unsignedint& InnerAt(const Outer& outer, uint32_t j)
        {
            return *reinterpret_cast<M2Array_unsignedint*>(static_cast<uintptr_t>(outer.m_offset) + sizeof(M2Array_unsignedint) * j);
        }

        /// The flags of the block's sequence j (its array already an address); none past the block's sequences.
        uint32_t SequenceFlags(const M2Data& data, uint32_t j)
        {
            if (j >= data.m_sequences.m_count)
                return 0;
            return reinterpret_cast<const M2Sequence*>(static_cast<uintptr_t>(data.m_sequences.m_offset) + sizeof(M2Sequence) * j)->m_flags;
        }

        /// A camera record's track at `at` bytes from the record's start.
        template <class Track>
        Track& TrackAt(uint8_t* record, uint32_t at)
        {
            return *reinterpret_cast<Track*>(record + at);
        }

        /// Whether `count` records of `stride` bytes fit in the block from `offset` on (no sum or product can wrap).
        bool Fits(uint32_t offset, uint32_t count, uint32_t stride, uint32_t size)
        {
            return offset <= size && static_cast<uint64_t>(count) * stride <= size - offset;
        }

        /// What every track of one call shares.
        struct Parse
        {
            uint8_t* base;
            uint32_t size;
            const M2Data& data;
            uint32_t sequence;     ///< s_sequenceIndex
            uint32_t sequenceData; ///< s_sequenceData's address, while a streamed sequence is parsed

            bool Read(uintptr_t reader, void* array) const { return reinterpret_cast<ReaderFn>(reader)(base, size, data, array) != 0; }

            /// One track: times, then keys (`keysReader` reads a global sequence's keys in a full parse).
            template <class Track>
            bool Animated(Track& track, uintptr_t keysReader) const
            {
                if (sequence != kFullParse)
                {
                    if (sequence < track.m_sequenceTimes.m_count)
                        Relocate(InnerAt(track.m_sequenceTimes, sequence), sequenceData);
                    if (sequence < track.m_sequenceKeys.m_count)
                        Relocate(InnerAt(track.m_sequenceKeys, sequence), sequenceData);
                    return true;
                }
                if (track.m_loopIndex != kModelLoop)
                    return Read(off::M2Init_836AD0, &track.m_sequenceTimes) && Read(keysReader, &track.m_sequenceKeys);
                const uint32_t at = AddressOf(base);
                const uint32_t sequences = track.m_sequenceTimes.m_count; // the bound of both the times and the keys
                Relocate(track.m_sequenceTimes, at);
                Relocate(track.m_sequenceKeys, at);
                for (uint32_t j = 0; j < sequences; ++j)
                    if (SequenceFlags(data, j) & kKeysInFile)
                        Relocate(InnerAt(track.m_sequenceTimes, j), at);
                // Past the count of keys arrays the inner arrays are rewritten all the same (no bound but the times'),
                // unless there are none: an empty keys array has no address to count from.
                if (track.m_sequenceKeys.m_count)
                    for (uint32_t j = 0; j < sequences; ++j)
                        if (SequenceFlags(data, j) & kKeysInFile)
                            Relocate(InnerAt(track.m_sequenceKeys, j), at);
                return true;
            }

            /// Every track of one record, in field order; false at the first failure.
            bool Record(uint8_t* record) const
            {
                using Vectors = M2Track_M2SplineKey_C3Vector;
                using Floats = M2Track_M2SplineKey_float;
                return Animated(TrackAt<Vectors>(record, format::kCameraTracks[0]), off::M2Init_837130) &&
                       Animated(TrackAt<Vectors>(record, format::kCameraTracks[1]), off::M2Init_837130) &&
                       Animated(TrackAt<Floats>(record, format::kCameraTracks[2]), off::M2Init_8371C0) &&
                       Animated(TrackAt<Floats>(record, format::kCameraFovTrack), off::M2Init_8371C0);
            }
        };
    }

    int32_t __cdecl M2Init_NewerCameras(uint8_t* base, uint32_t size, const M2Data& data, M2Array_M2Camera& array)
    {
        const uint32_t sequence = *reinterpret_cast<const uint32_t*>(off::s_sequenceIndex);
        const uint32_t sequenceData =
            sequence == kFullParse ? 0 : AddressOf(*reinterpret_cast<uint8_t* const*>(off::s_sequenceData));
        if (sequence == kFullParse)
        {
            if (!Fits(array.m_offset, array.m_count, format::kCameraStride, size))
                return 0;
            Relocate(array, AddressOf(base));
        }
        const Parse parse{base, size, data, sequence, sequenceData};
        for (uint32_t i = 0; i < array.m_count; ++i)
        {
            uint8_t* record = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(array.m_offset) +
                                                         static_cast<uintptr_t>(format::kCameraStride) * i);
            if (!parse.Record(record))
                return 0;
        }
        return 1;
    }
}
