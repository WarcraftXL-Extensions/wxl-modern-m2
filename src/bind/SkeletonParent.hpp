// SPDX-License-Identifier: GPL-3.0-or-later
// A skeleton file's parent (SKPD): the sequences a model's own skeleton leaves to it. A child skeleton holds every
// bone of its parent's, by name, and only the sequences made for its model (mechagnomemale.skel: 62,
// Stand, the swims and emotes; gnomemale_hd.skel, its parent: 354); every other one is its parent's, played on the
// parent's keys (SKPD of the .skel file; PABC, PSBC and PEDC of the model). The client knows one array of
// sequences and one table of keys per track: the two are made one, without a key copied.
//
// The model's own sequences stay first, at their indices: the tracks of its MD20 block (events, colours, texture
// weights and transforms, particles) and its key files' AFM2 chunks are laid out by them. The parent's sequences its
// own skeleton does not hold (by id and variation) follow, in the parent's order. Each per-sequence table of a bone's
// or an attachment's track becomes the parent's table, in place in the parent's file: the model's entries first, then
// the parent's. The parent's sequences take their events from the model's PEDC chunk and their bounds from its PSBC.
// A parent's alias (flag 0x40) of a sequence the model's skeleton holds plays the model's own.

#pragma once

#include "bind/Skeleton.hpp"
#include "client/Types.hpp"

#include <cstdint>
#include <span>

namespace wxl_modern_m2::bind
{
    /// A parent skeleton's arrays, parsed as the client parses a model's (pointers into the parent file's chunks; a
    /// streamed sequence's entries still its offsets in its key file).
    struct ParentArrays
    {
        client::M2Array_M2Loop loops;
        client::M2Array_M2Sequence sequences;
        client::M2Array_unsignedshort lookup;
        client::M2Array_M2CompBone bones;
        client::M2Array_M2Attachment attachments;
    };

    /// What a model took from its skeleton's parent, for the log.
    struct ParentUse
    {
        uint32_t own = 0;            ///< sequences of the model's own skeleton
        uint32_t parents = 0;        ///< sequences taken from the parent
        uint32_t parentsStreamed = 0; ///< of which their keys are in key files (the parent's, or the model's for an alias of its own)
        uint32_t aliasesOfOwn = 0;   ///< of which aliases whose source the model's skeleton holds: they play the model's own
        uint32_t tracks = 0;         ///< bone and attachment tracks whose tables hold both
        uint32_t ownLoops = 0;       ///< tracks on a global loop of the model's skeleton, kept in every sequence
        uint32_t parentLoops = 0;    ///< tracks only the parent has, on a global loop: taken, in every sequence
        uint32_t interpolations = 0; ///< tracks whose two interpolations differ (the model's kept)
        uint32_t events = 0;         ///< events whose times in the parent's sequences come from PEDC
        uint32_t eventsLeft = 0;     ///< events without a PEDC track of that shape: no time in the parent's sequences
        bool bounds = false;         ///< the parent's sequences' bounds taken from PSBC
        bool attachments = false;    ///< the attachments' tracks hold both (else the model's own, slot 0 in a parent's sequence)
        uint32_t roomBytes = 0;      ///< tables made beside the files (a track or an event the parent's files have no table for)
        float pivot = 0.0f;          ///< the farthest a bone's pivot lies from its parent's
        uint32_t pivotsApart = 0;    ///< bones whose pivot lies more than 0.001 from its parent's
        uint32_t moved = 0;          ///< bones the parent holds at another index (found by name)
    };

    /// Makes the parent's sequences the model's too, or says why not (nothing is changed then). `model` is parsed
    /// (its skeleton's arrays taken, pointers); `events` is the model's PEDC chunk and `bounds` its PSBC (empty when
    /// it has none); `pivotSlack`: how far a bone's pivot may lie from its parent's (the parent's keys turn the
    /// model's bones about the model's own pivots).
    ///
    /// Refused: bones that are not the parent's (count; a name CRC the parent has not, or has twice; another parent
    /// bone; a pivot past the slack; the bones are matched by name, at whatever index the parent holds them), a sequence
    /// of the model's the parent has not (the tables are the parent's, in place: no room for more), global loops
    /// that are not the parent's first, a track whose table is neither empty nor one entry per sequence, a track per
    /// sequence in the model and on a global loop in the parent, parent tables shared between tracks, alias or
    /// variation links that do not end.
    ///
    /// On success `skeleton.ownSequences` is the count of the model's own; `skeleton.room` holds what the parent's
    /// file had no room for. A sequence's keys are then the parent's when the sequence it plays (itself, or its
    /// source for an alias) lies past the model's own (PlaysParents).
    const char* ComposeWithParent(client::M2Data& model, const ParentArrays& parent, std::span<uint8_t> events,
                                  std::span<const uint8_t> bounds, float pivotSlack, Skeleton& skeleton, ParentUse& use);

    /// Whether sequence `index` of a parsed model plays its skeleton's parent's keys: the sequence it plays (an alias
    /// taken to its source) lies past the model's own. False for a model that took nothing from a parent.
    bool PlaysParents(const client::M2Data& model, const Skeleton* skeleton, uint32_t index);
}
