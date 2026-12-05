// SPDX-License-Identifier: GPL-3.0-or-later
// M2Init_StridedParticles: the particle records of an MD20 block read at a given stride (0x1EC for a newer model,
// 0x1DC for the client's own layout).
//
// In a model's full parse (s_sequenceIndex 0xFFFFFFFF) the array is first checked to lie within the block, counted in
// whole records so that no sum can wrap, and its offset made a pointer. Then, in the full parse as in a streamed
// sequence's parse, every array of every record is made a pointer, record after record and field after field, the
// first failure ending the read (what was made a pointer before stays so):
// - names, part tracks and the spline go to the client's array readers, which handle both parses themselves;
// - a track of the model's sequences (loop index 0xFFFF) has its arrays relocated here: its outer arrays always, the
//   inner arrays of a sequence whose keys lie in the model's file (sequence flag 0x20), up to its count of times
//   arrays; a track of a global sequence goes to the client's readers of arrays of arrays;
// - while a streamed sequence k is parsed, each track's times and keys arrays k (when it has them) are pointed into
//   that sequence's data (s_sequenceData), and the particle array itself is neither checked nor written.
// Only the first 0x1DC bytes of each record (the client's layout) are read or written.

#include "native/Natives.hpp"

#include "client/Types.hpp"

#include "wxl/offsets/free/M.hpp"
#include "wxl/offsets/free/S.hpp"

#include <cstddef>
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

        /// One of the client's array readers: the block, its size, its header and the array; 1 read, 0 failed.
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

        /// The flags of the block's sequence j (its array already an address); none past the block's sequences, whose
        /// entries a track may list but no sequence plays.
        uint32_t SequenceFlags(const M2Data& data, uint32_t j)
        {
            if (j >= data.m_sequences.m_count)
                return 0;
            return reinterpret_cast<const M2Sequence*>(static_cast<uintptr_t>(data.m_sequences.m_offset) + sizeof(M2Sequence) * j)->m_flags;
        }

        /// What every reader of one call shares.
        struct Parse
        {
            uint8_t* base;
            uint32_t size;
            const M2Data& data;
            uint32_t sequence;     ///< s_sequenceIndex
            uint32_t sequenceData; ///< s_sequenceData's address, while a streamed sequence is parsed

            bool Read(uintptr_t reader, void* array) const { return reinterpret_cast<ReaderFn>(reader)(base, size, data, array) != 0; }

            /// A part track: its times, then its values.
            template <class PartTrack>
            bool Part(PartTrack& track, uintptr_t valuesReader) const
            {
                return Read(off::M2Init_unsigned_short, &track.m_times) && Read(valuesReader, &track.m_values);
            }

            /// A track: times, then keys (`keysReader` reads a global sequence's keys).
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
                for (uint32_t j = 0; j < sequences; ++j)
                    if (SequenceFlags(data, j) & kKeysInFile)
                        Relocate(InnerAt(track.m_sequenceTimes, j), at);
                Relocate(track.m_sequenceKeys, at);
                for (uint32_t j = 0; j < sequences; ++j)
                    if (SequenceFlags(data, j) & kKeysInFile)
                        Relocate(InnerAt(track.m_sequenceKeys, j), at);
                return true;
            }

            /// Every array of one record, in field order; false at the first failure.
            bool Record(M2Particle& p) const
            {
                const uintptr_t floats = off::M2Init_836AD0;
                return Read(off::M2Init_char, &p.m_geometryMdl) && Read(off::M2Init_char, &p.m_recursionMdl) &&
                       Animated(p.m_speedTrack, floats) && Animated(p.m_variationTrack, floats) &&
                       Animated(p.m_latitudeTrack, floats) && Animated(p.m_longitudeTrack, floats) &&
                       Animated(p.m_gravityTrack, floats) && Animated(p.m_lifeTrack, floats) &&
                       Animated(p.m_emissionRateTrack, floats) && Animated(p.m_widthTrack, floats) &&
                       Animated(p.m_lengthTrack, floats) && Animated(p.m_zsourceTrack, floats) &&
                       Part(p.m_colorTrack, off::M2Init_C3Vector) && Part(p.m_alphaTrack, off::M2Init_unsigned_short) &&
                       Part(p.m_scaleTrack, off::M2Init_835E40) && Part(p.m_headCellTrack, off::M2Init_unsigned_short) &&
                       Part(p.m_tailCellTrack, off::M2Init_unsigned_short) && Read(off::M2Init_C3Vector, &p.m_spline) &&
                       Animated(p.m_visibilityTrack, off::M2Init_8370A0);
            }
        };

        /// Whether `count` records of `stride` bytes fit in the block from `offset` on (no sum or product can wrap).
        bool Fits(uint32_t offset, uint32_t count, uint32_t stride, uint32_t size)
        {
            return offset <= size && static_cast<uint64_t>(count) * stride <= size - offset;
        }
    }

    int32_t __cdecl M2Init_StridedParticles(uint8_t* base, uint32_t size, const M2Data& data, M2Array_M2Particle& array,
                                            uint32_t stride)
    {
        const uint32_t sequence = *reinterpret_cast<const uint32_t*>(off::s_sequenceIndex);
        const uint32_t sequenceData =
            sequence == kFullParse ? 0 : AddressOf(*reinterpret_cast<uint8_t* const*>(off::s_sequenceData));
        if (sequence == kFullParse)
        {
            if (!Fits(array.m_offset, array.m_count, stride, size))
                return 0;
            Relocate(array, AddressOf(base));
        }
        const Parse parse{base, size, data, sequence, sequenceData};
        for (uint32_t i = 0; i < array.m_count; ++i)
        {
            auto& record = *reinterpret_cast<M2Particle*>(static_cast<uintptr_t>(array.m_offset) + static_cast<uintptr_t>(stride) * i);
            if (!parse.Record(record))
                return 0;
        }
        return 1;
    }
}
