// SPDX-License-Identifier: GPL-3.0-or-later
// A newer model's skeleton files (.skel, by the model's SKID, then each one's SKPD parent): their bytes, read as
// they are shipped, and where the client's parse takes the arrays the model's MD20 block leaves to them (bones and
// key bone lookup from SKB1, global loops, sequences and sequence lookup from SKS1, attachments and attachment lookup
// from SKA1). A sequence's streamed keys (.anim) are found by FileDataID in the model's AFID, then in each skeleton's.

#pragma once

#include "client/Types.hpp"

#include <cstdint>
#include <span>

namespace wxl_modern_m2::bind
{
    /// How deep a chain of SKPD parents is followed (the 12.1.7 characters go one level: darkirondwarf -> dwarf_hd).
    inline constexpr uint32_t kMaxSkeletons = 4;

    /// One skeleton file read whole (SIMD::AllocA16), its FileDataID.
    struct SkeletonFile
    {
        uint8_t* bytes = nullptr;
        uint32_t size = 0;
        uint32_t fileDataId = 0;

        std::span<const uint8_t> File() const { return {bytes, size}; }
    };

    /// A model's skeleton files: [0] its SKID's, [1] that one's SKPD parent, and so on.
    struct Skeleton
    {
        SkeletonFile files[kMaxSkeletons];
        uint32_t count = 0;
        uint32_t bytes = 0; ///< what they take, for the memory budget
        /// Once its parent's sequences are the model's too (bind/SkeletonParent.hpp): how many of the model's sequences
        /// are its own skeleton's, the first ones; the rest are its parent's. 0: its own alone.
        uint32_t ownSequences = 0;
        uint32_t* room = nullptr; ///< per-sequence tables the parent's file had no room for (new[]), or null
    };

    /// A skeleton chunk's data (SKS1, SKB1, SKA1, AFID, BFID, SKPD, SKL1), empty when the file has none.
    std::span<const uint8_t> SkeletonChunk(std::span<const uint8_t> file, const char (&tag)[5]);

    /// The parent skeleton's FileDataID of a skeleton file (SKPD +8), 0 when it has none.
    uint32_t ParentSkeletonId(std::span<const uint8_t> file);

    /// Where one of the client's arrays is parsed from: a chunk's data (its offsets are from there) and its size.
    struct ArraySource
    {
        uint8_t* base = nullptr;
        uint32_t size = 0;
        bool skeleton = false; ///< from a skeleton file (else the model's MD20 block)
    };

    /// Where the bones, the sequences and the attachments are parsed from.
    struct ArraySources
    {
        ArraySource sequences, bones, attachments;
    };

    /// Why a model's skeleton cannot stand in for its block's arrays, or null. On success the block's seven arrays
    /// (global loops, sequences, sequence lookup, bones, key bone lookup, attachments, attachment lookup) hold the
    /// skeleton chunks' counts and offsets (from each chunk's data), to be parsed from `sources`; the first file of the
    /// chain holding a chunk gives it. An array the block holds itself and a skeleton holds too is refused (which of
    /// the two the model means is not known).
    const char* TakeSkeletonArrays(client::M2Data& block, uint32_t blockSize, const Skeleton& skeleton, ArraySources& sources);

    /// The FileDataID of a sequence's streamed keys: its (id, variation) in the model's AFID, then in each skeleton's;
    /// 0 when none names it (or names it 0). `parents`: a sequence the model took from its skeleton's parent, named by
    /// the parent's files alone (from [1] on).
    uint32_t AnimFileId(std::span<const uint8_t> modelAfid, const Skeleton* skeleton, uint16_t id, uint16_t variation,
                        bool parents = false);

    /// Whether every streamed sequence of `data` (parsed: its arrays are pointers; an alias taken to its source) has
    /// a FileDataID in the model's AFID or the skeletons' (a parent's sequence in its parent's). `firstMissing` gets
    /// the first one that has none.
    bool EveryStreamedSequenceNamed(const client::M2Data& data, std::span<const uint8_t> modelAfid, const Skeleton* skeleton,
                                    uint32_t& firstMissing);

    /// The chunks of a streamed sequence's file: the model's own tracks (AFM2, or the whole file when it is raw, as
    /// the client's), the bones' (AFSB, else the model's) and the attachments' (AFSA, else the model's).
    struct AnimChunks
    {
        std::span<uint8_t> model, bones, attachments;
        bool chunked = false;
    };
    AnimChunks SplitAnim(std::span<uint8_t> file);

    /// Why sequence `index`'s keys do not fit their file's chunks, or null: every per-sequence array of the bones',
    /// attachments', events', colours', texture weights' and texture transforms' tracks (and the cameras' at
    /// `cameraStride`, 0 to leave them) for that sequence lies within its chunk. `data` is parsed (pointers);
    /// the arrays checked still hold their offsets into the file. Lights, ribbons and particles are not checked.
    /// `skeletonOnly`: the bones' and the attachments' alone (a parent skeleton's sequence: its file's AFM2 chunk is
    /// its parent model's, not this one's).
    const char* AnimProblem(const client::M2Data& data, uint32_t index, const AnimChunks& chunks, uint32_t cameraStride,
                            bool skeletonOnly = false);

    /// Frees the files and the skeleton (`freeA16` the client's SIMD::FreeA16).
    void FreeSkeleton(Skeleton* skeleton, void(__cdecl* freeA16)(void*));
}
