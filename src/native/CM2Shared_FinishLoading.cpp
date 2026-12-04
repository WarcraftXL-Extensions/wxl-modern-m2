// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Shared::FinishLoading: a chunked model's MD20 block of 272-274 parsed in place.

// baseline: gen/CM2Shared_FinishLoading.gen.cpp 0xf1c285b0d58d12e5

#include "gen/Types.gen.hpp"
#include "native/Natives.hpp"
#include "bind/Newer.hpp"
#include "format/Newer.hpp"
#include "bind/ModelExtras.hpp"
#include "bind/Skeleton.hpp"
#include "bind/SkeletonParent.hpp"
#include "native/Skeletons.hpp"
#include "physics/Physics.hpp"
#include "render/LightAttenuation.hpp"

#include "wxl/Log.hpp"

#include <algorithm>
#include <chrono>

#include <new>
#include <typeinfo>
#include "wxl/offsets/CM2Shared.hpp"
#include "wxl/offsets/free/M.hpp"
#include "wxl/offsets/free/S.hpp"

namespace wxl_modern_m2::native
{
    using namespace wxl_modern_m2::gen;

    namespace
    {
        namespace stock
        {
            inline const auto M2Init_00835B80 = reinterpret_cast<int32_t(__cdecl*)(uint8_t *, uint32_t, const M2Data &, M2Array_char &)>(::wxl::offsets::M2Init_char);
            inline const auto M2Init_00835C20 = reinterpret_cast<int32_t(__cdecl*)(uint8_t *, uint32_t, const M2Data &, M2Array_M2Loop &)>(::wxl::offsets::M2Init_M2Loop);
            inline const auto M2Init_00835C70 = reinterpret_cast<int32_t(__cdecl*)(uint8_t *, uint32_t, const M2Data &, M2Array_M2Sequence &)>(::wxl::offsets::M2Init_M2Sequence);
            inline const auto M2Init_00835DF0 = reinterpret_cast<int32_t(__cdecl*)(uint8_t *, uint32_t, const M2Data &, M2Array_unsignedshort &)>(::wxl::offsets::M2Init_unsigned_short);
            inline const auto M2Init_008385A0 = reinterpret_cast<int32_t(__cdecl*)(uint8_t *, uint32_t, const M2Data &, M2Array_M2CompBone &)>(::wxl::offsets::M2Init_M2CompBone);
            inline const auto M2Init_00835AE0 = reinterpret_cast<int32_t(__cdecl*)(uint8_t *, uint32_t, const M2Data &, M2Array_M2Vertex &)>(::wxl::offsets::M2Init_M2Vertex);
            inline const auto M2Init_00837EE0 = reinterpret_cast<int32_t(__cdecl*)(uint8_t *, uint32_t, const M2Data &, M2Array_M2Color &)>(::wxl::offsets::M2Init_M2Color);
            inline const auto M2Init_00836B60 = reinterpret_cast<int32_t(__cdecl*)(uint8_t *, uint32_t, const M2Data &, M2Array_M2Texture &)>(::wxl::offsets::M2Init_M2Texture);
            inline const auto M2Init_008382A0 = reinterpret_cast<int32_t(__cdecl*)(uint8_t *, uint32_t, const M2Data &, M2Array_M2TextureWeight &)>(::wxl::offsets::M2Init_M2TextureWeight);
            inline const auto M2Init_00838B10 = reinterpret_cast<int32_t(__cdecl*)(uint8_t *, uint32_t, const M2Data &, M2Array_M2TextureTransform &)>(::wxl::offsets::M2Init_M2TextureTransform);
            inline const auto M2Init_00835C20_2 = reinterpret_cast<int32_t(__cdecl*)(uint8_t *, uint32_t, const M2Data &, M2Array_M2Material &)>(::wxl::offsets::M2Init_M2Loop);
            inline const auto M2Init_00835BD0 = reinterpret_cast<int32_t(__cdecl*)(uint8_t *, uint32_t, const M2Data &, M2Array_C3Vector &)>(::wxl::offsets::M2Init_C3Vector);
            inline const auto M2Init_00839080 = reinterpret_cast<int32_t(__cdecl*)(uint8_t *, uint32_t, const M2Data &, M2Array_M2Attachment &)>(::wxl::offsets::M2Init_M2Attachment);
            inline const auto M2Init_00836E40 = reinterpret_cast<int32_t(__cdecl*)(uint8_t *, uint32_t, const M2Data &, M2Array_M2Event &)>(::wxl::offsets::M2Init_M2Event);
            inline const auto M2Init_00839270 = reinterpret_cast<int32_t(__cdecl*)(uint8_t *, uint32_t, const M2Data &, M2Array_M2Light &)>(::wxl::offsets::M2Init_M2Light);
            inline const auto M2Init_00839EF0 = reinterpret_cast<int32_t(__cdecl*)(uint8_t *, uint32_t, const M2Data &, M2Array_M2Camera &)>(::wxl::offsets::M2Init_M2Camera);
            inline const auto M2Init_0083A460 = reinterpret_cast<int32_t(__cdecl*)(uint8_t *, uint32_t, const M2Data &, M2Array_M2Ribbon &)>(::wxl::offsets::M2Init_M2Ribbon);
            inline const auto M2Init_0083AF90 = reinterpret_cast<int32_t(__cdecl*)(uint8_t *, uint32_t, const M2Data &, M2Array_M2Particle &)>(::wxl::offsets::M2Init_M2Particle);
            inline const auto CM2Shared_Initialize = reinterpret_cast<int32_t(__fastcall*)(CM2Shared*, void*)>(::wxl::offsets::CM2Shared::Initialize);
            inline const auto SMemAlloc = reinterpret_cast<void *(__stdcall*)(size_t, const char *, int32_t, uint32_t)>(::wxl::offsets::SMemAlloc);
            inline auto& s_sequenceData = *reinterpret_cast<uint8_t **>(::wxl::offsets::s_sequenceData);
        }

        /// A parsed track's first key of its first sequence (0 when it has none); a global track (its keys in array 0
        /// whatever the sequence) or a model whose first sequence holds its keys (flag 0x20) only: a streamed one's keys
        /// are not there yet.
        float FirstKey(const M2Data& data, const M2Track_float& track)
        {
            struct Array { uint32_t count, offset; };
            const auto& sequences = reinterpret_cast<const Array&>(data.m_sequences);
            const bool embedded = sequences.count && sequences.offset &&
                                  (reinterpret_cast<const M2Sequence*>(static_cast<uintptr_t>(sequences.offset))->m_flags & 0x20);
            if (track.m_loopIndex == 0xFFFF && !embedded)
                return 0.0f;
            const auto& keys = reinterpret_cast<const Array&>(track.m_sequenceKeys);
            if (!keys.count || !keys.offset)
                return 0.0f;
            const auto& first = *reinterpret_cast<const Array*>(static_cast<uintptr_t>(keys.offset));
            return first.count && first.offset ? *reinterpret_cast<const float*>(static_cast<uintptr_t>(first.offset)) : 0.0f;
        }

        /// Logs once per newer model load its point lights and the reach their file gives.
        void NoteLightReach(const M2Data& data, const char* fileName)
        {
            const auto* lights = reinterpret_cast<const M2Light*>(static_cast<uintptr_t>(data.m_lights.m_offset));
            uint32_t points = 0, reached = 0, directional = 0;
            float nearest = 0.0f, farthest = 0.0f;
            for (uint32_t i = 0; lights && i < data.m_lights.m_count; ++i) {
                if (lights[i].m_type != 1) {
                    ++directional;
                    continue;
                }
                ++points;
                const float start = FirstKey(data, lights[i].m_attenuationStart), end = FirstKey(data, lights[i].m_attenuationEnd);
                render::Attenuation terms;
                if (!render::FileAttenuation(start, end, terms))
                    continue;
                nearest = reached ? std::min(nearest, end) : end;
                farthest = reached ? std::max(farthest, end) : end;
                ++reached;
            }
            if (!points)
                return;
            wxl::Log::Info("models: {}: {} point light(s), {} of them given their file's reach (ends {:.1f} to {:.1f} yd) as "
                           "1 / (1 + (d / m)^2), m the middle of start and end (not confirmed), {}; {} directional light(s)",
                           fileName, points, reached, nearest, farthest,
                           bind::g_switches.newerLightAttenuation ? "in place of the client's 1 / (0.7 d + 0.03 d^2) (NewerLightAttenuation)"
                                                            : "not used while NewerLightAttenuation is off: the client's 1 / (0.7 d + 0.03 d^2)",
                           directional);
        }
    }

    // M2Init, inlined in Wow.exe: a function of its own here. A newer model's arrays its skeleton holds are parsed from
    // its chunks (`sources`: offsets from each chunk's data, as the documented skeleton layout has them); while a
    // streamed sequence's keys are parsed (s_sequenceIndex set), `anim` says which of its file's chunks each reader
    // takes them from.
    int32_t __cdecl M2InitNewer(uint8_t * base, uint32_t size, M2Data & data, bool newer, const bind::ArraySources& sources,
                                const bind::AnimChunks* anim, bool skeletonOnly)
    {
        if (reinterpret_cast<uint8_t*>(&data) < base || reinterpret_cast<uint8_t*>(&data + 1) > base + size) {
            return 0;
        }

        if (data.m_magic != 0x3032444D) {
            return 0;
        }

        if (newer ? data.m_version < format::kFirstNewer || data.m_version > format::kLastNewer : data.m_version != format::kClientVersion) {
            return 0;
        }

        auto from = [&](const bind::ArraySource& s, uint8_t*& b, uint32_t& n) {
            b = s.base ? s.base : base;
            n = s.base ? s.size : size;
        };
        auto keys = [&](std::span<uint8_t> chunk) {
            if (anim) {
                stock::s_sequenceData = chunk.data();
            }
        };
        uint8_t* sb; uint32_t sn; from(sources.sequences, sb, sn);
        uint8_t* bb; uint32_t bn; from(sources.bones, bb, bn);
        uint8_t* ab; uint32_t an; from(sources.attachments, ab, an);

        // A sequence of its skeleton's parent: its key file is the parent's, and so is the file's AFM2 chunk (the
        // parent model's events and tracks, laid out by the parent's sequences). Only the bones and the attachments
        // read it; the model's own tracks have no entry for that sequence (its events' come from PEDC, in the model).
        if (skeletonOnly) {
            if (!anim) {
                return 0;
            }

            keys(anim->bones);

            if (!stock::M2Init_008385A0(bb, bn, data, data.m_bones)) {
                return 0;
            }

            keys(anim->attachments);
            return stock::M2Init_00839080(ab, an, data, data.m_attachments);
        }

        if (anim) {
            keys(anim->model);
        }

        if (!(stock::M2Init_00835B80(base, size, data, data.m_name) && stock::M2Init_00835C20(sb, sn, data, data.m_loops) && stock::M2Init_00835C70(sb, sn, data, data.m_sequences) && stock::M2Init_00835DF0(sb, sn, data, data.m_sequenceIdxHashById))) {
            return 0;
        }

        if (anim) {
            keys(anim->bones);
        }

        if (!(stock::M2Init_008385A0(bb, bn, data, data.m_bones) && stock::M2Init_00835DF0(bb, bn, data, data.m_boneIndicesById))) {
            return 0;
        }

        if (anim) {
            keys(anim->model);
        }

        if (!(stock::M2Init_00835AE0(base, size, data, data.m_vertices) && stock::M2Init_00837EE0(base, size, data, data.m_colors) && stock::M2Init_00836B60(base, size, data, data.m_textures) && stock::M2Init_008382A0(base, size, data, data.m_textureWeights) && stock::M2Init_00838B10(base, size, data, data.m_textureTransforms) && stock::M2Init_00835DF0(base, size, data, data.m_textureIndicesById) && stock::M2Init_00835C20_2(base, size, data, data.m_materials) && stock::M2Init_00835DF0(base, size, data, data.m_boneCombos) && stock::M2Init_00835DF0(base, size, data, data.m_textureCombos) && stock::M2Init_00835DF0(base, size, data, data.m_textureCoordCombos) && stock::M2Init_00835DF0(base, size, data, data.m_textureWeightCombos) && stock::M2Init_00835DF0(base, size, data, data.m_textureTransformCombos) && stock::M2Init_00835DF0(base, size, data, data.m_collisionIndices) && stock::M2Init_00835BD0(base, size, data, data.m_collisionPositions) && stock::M2Init_00835BD0(base, size, data, data.m_collisionFaceNormals))) {
            return 0;
        }

        if (anim) {
            keys(anim->attachments);
        }

        if (!(stock::M2Init_00839080(ab, an, data, data.m_attachments) && stock::M2Init_00835DF0(ab, an, data, data.m_attachmentIndicesById))) {
            return 0;
        }

        if (anim) {
            keys(anim->model);
        }

        return stock::M2Init_00836E40(base, size, data, data.m_events) && stock::M2Init_00839270(base, size, data, data.m_lights) && (newer ? M2Init_NewerCameras(base, size, data, data.m_cameras) : stock::M2Init_00839EF0(base, size, data, data.m_cameras)) && stock::M2Init_00835DF0(base, size, data, data.m_cameraIndicesById) && stock::M2Init_0083A460(base, size, data, data.m_ribbons) && (newer ? M2Init_StridedParticles(base, size, data, data.m_particles, format::kParticleStride) : stock::M2Init_0083AF90(base, size, data, data.m_particles)) && (!(data.m_flags & 8) || stock::M2Init_00835DF0(base, size, data, data.m_textureCombinerCombos));
    }

    // M2Array<M2Sequence>::Data, inlined in Wow.exe: a function of its own here.
    static M2Sequence * __cdecl M2Array_M2Sequence_Data(M2Array_M2Sequence* self)
    {
        using T [[maybe_unused]] = M2Sequence;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2Sequence>::operator[], inlined in Wow.exe: a function of its own here.
    static M2Sequence & __cdecl M2Array_M2Sequence_operator(M2Array_M2Sequence* self, uint32_t index)
    {
        using T [[maybe_unused]] = M2Sequence;
        return M2Array_M2Sequence_Data(const_cast<M2Array_M2Sequence*>(self))[index];
    }

    // A skeleton's parent (SKPD): read whole as its skeleton was, its sequences, bones and attachments parsed by the
    // client's readers where they lie in its chunks, then made the model's too (bind/SkeletonParent.hpp). The model is
    // parsed already; a parent that cannot be used leaves it as it was, with its own sequences alone (logged).
    static void UseSkeletonParent(CM2Shared* self, bind::ModelSide& side)
    {
        bind::Skeleton& chain = *side.skeleton;
        const uint32_t parentId = bind::ParentSkeletonId(chain.files[0].File());

        if (!parentId || chain.ownSequences) {
            return;
        }

        // A skeleton whose parent could not be used is not given it again: the parent is read whole to find out
        // (18 MB for the upright orc's), and the answer is the files', the same at every load.
        static uint32_t s_unused[64];
        static uint32_t s_unusedCount = 0;

        for (uint32_t i = 0; i < s_unusedCount; i++) {
            if (s_unused[i] == chain.files[0].fileDataId) {
                return;
            }
        }

        const auto started = std::chrono::steady_clock::now();
        const char* why = nullptr;
        bind::ParentUse use{};
        const bool readHere = chain.count < 2;

        if (readHere) {
            why = ReadSkeletonFile(self, side, parentId);
        } else if (chain.files[1].fileDataId != parentId) {
            why = "another file than its SKPD's was read after its skeleton";
        }

        if (!why && bind::ParentSkeletonId(chain.files[1].File())) {
            why = "its parent has a parent of its own, which this load does not follow";
        }

        if (!why) {
            // The parent's arrays in a block of their own: the client's readers look at the block's sequences for
            // each track's entries (which hold their keys, flag 0x20), so the parent's tracks are read against the
            // parent's sequences.
            M2Data block = *self->m_data;
            block.m_loops = {};
            block.m_sequences = {};
            block.m_sequenceIdxHashById = {};
            block.m_bones = {};
            block.m_boneIndicesById = {};
            block.m_attachments = {};
            block.m_attachmentIndicesById = {};
            bind::Skeleton one{};
            one.files[0] = chain.files[1];
            one.count = 1;
            bind::ArraySources sources{};
            why = bind::TakeSkeletonArrays(block, 0, one, sources);

            if (!why && (!sources.sequences.base || !sources.bones.base || !block.m_sequences.m_count)) {
                why = "its parent holds no sequences or no bones";
            }

            if (!why && !bind::g_switches.streamedSequences &&
                !format::NewerSequencesEmbedded(block, sources.sequences.base, sources.sequences.size)) {
                why = "its parent's streamed sequences (.anim by FileDataID) are read with StreamedSequences on";
            }

            if (!why && !(stock::M2Init_00835C20(sources.sequences.base, sources.sequences.size, block, block.m_loops) &&
                          stock::M2Init_00835C70(sources.sequences.base, sources.sequences.size, block, block.m_sequences) &&
                          stock::M2Init_00835DF0(sources.sequences.base, sources.sequences.size, block, block.m_sequenceIdxHashById) &&
                          stock::M2Init_008385A0(sources.bones.base, sources.bones.size, block, block.m_bones) &&
                          (!sources.attachments.base ||
                           stock::M2Init_00839080(sources.attachments.base, sources.attachments.size, block, block.m_attachments)))) {
                why = "its parent's chunks are not ones this load reads (arrays inside them)";
            }

            if (!why) {
                const bind::ParentArrays parent{block.m_loops, block.m_sequences, block.m_sequenceIdxHashById, block.m_bones,
                                                block.m_attachments};
                const std::span<const uint8_t> events = bind::ChunkOf(side, "PEDC");
                why = bind::ComposeWithParent(*self->m_data, parent, {const_cast<uint8_t*>(events.data()), events.size()},
                                              bind::ChunkOf(side, "PSBC"), bind::g_switches.skeletonParentPivots, chain, use);
            }
        }

        const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - started).count();
        g_parentUnused = why;

        if (why) {
            wxl::Log::Warn("models: {}: its skeleton's parent (SKPD {}) not used, its own sequences alone ({} ms; not tried again): {}",
                           self->m_fileName, parentId, ms, why);

            // The parent's file handed back: nothing of the model points into it.
            if (readHere && chain.count == 2) {
                FreeA16(chain.files[1].bytes);
                chain.bytes -= chain.files[1].size;
                chain.files[1] = {};
                chain.count = 1;
            }

            if (s_unusedCount < 64) {
                s_unused[s_unusedCount++] = chain.files[0].fileDataId;
            }

            return;
        }

        wxl::Log::Info("models: {}: its skeleton's parent (SKPD {}) read with it ({} bytes, {} ms, {} bytes of tables beside): "
                       "{} sequences of its own, {} its parent's ({} streamed from .anim files, {} aliases of its own); {} bone and attachment "
                       "tracks hold both, {} on its own global loops, {} on its parent's, {} of two interpolations; its parent's "
                       "sequences' events from PEDC for {} of {}, their bounds {}; {} bones' pivots apart from its parent's, by {:.2g} at most "
                       "(the model's own kept); {} bones at another index in the parent",
                       self->m_fileName, parentId, chain.files[1].size, ms, use.roomBytes, use.own, use.parents, use.parentsStreamed, use.aliasesOfOwn,
                       use.tracks, use.ownLoops, use.parentLoops, use.interpolations, use.events, use.events + use.eventsLeft,
                       use.bounds ? "from PSBC" : "the parent's own (no PSBC)", use.pivotsApart, use.pivot, use.moved);
    }

    // CM2Shared::FinishLoading, Wow.exe 0x0083CF00 (thiscall).
    int32_t __fastcall CM2Shared_FinishLoading(CM2Shared* self, void* /* edx */)
    {
        if (self->m_flags & 1) {
            return 1;
        }

        bind::ModelSide* side = bind::Newer(self);

        // Without the record step, what reads particles and cameras takes the client's records; streamed sequences
        // are read by name until the animation step: a newer model with either waits.
        if (side && !bind::g_switches.records && (self->m_data->m_particles.m_count || self->m_data->m_cameras.m_count)) {
            bind::Refuse(self->m_fileName, "its particles and cameras are read from the record step on");
            return 0;
        }

        // A skeleton file (SKID): read as shipped, its bones, sequences and attachments parsed from its chunks, where
        // they lie (the client's readers take a base and a size: the chunk's data, the documented skeleton layout's
        // offsets).
        bind::ArraySources sources{};
        const bool skeleton = side && !bind::ChunkOf(*side, "SKID").empty();
        const auto started = std::chrono::steady_clock::now();

        if (skeleton) {
            if (!bind::g_switches.skeletons) {
                bind::Refuse(self->m_fileName, "its bones and sequences are in its skeleton file (SKID, .skel), read with Skeletons on");
                return 0;
            }

            if (!side->skeleton) {
                if (const char* why = ReadSkeletonFile(self, *side, bind::IdAt(bind::ChunkOf(*side, "SKID"), 0))) {
                    bind::Refuse(self->m_fileName, why);
                    return 0;
                }
            }

            if (const char* why = bind::TakeSkeletonArrays(*self->m_data, self->m_fileSize, *side->skeleton, sources)) {
                bind::Refuse(self->m_fileName, why);
                return 0;
            }
        }

        // Before the parse: its readers of the tracks look at their sequences' flags, and fault on a model of none.
        if (side) {
            const uint8_t* sequences = sources.sequences.base ? sources.sequences.base : reinterpret_cast<const uint8_t*>(self->m_data);
            const uint32_t sequencesSize = sources.sequences.base ? sources.sequences.size : self->m_fileSize;

            if (const char* why = bind::NewerSequenceRefusal(*self->m_data, self->m_fileSize, sequences, sequencesSize, skeleton)) {
                bind::Refuse(self->m_fileName, why);
                return 0;
            }
        }

        if (!M2InitNewer(reinterpret_cast<uint8_t*>(self->m_data), self->m_fileSize, *self->m_data, side != nullptr, sources, nullptr)) {
            if (side) {
                bind::Refuse(self->m_fileName, skeleton ? "its MD20 block or its skeleton's chunks are not ones this load reads (version 272 to 274, arrays inside them)"
                                                  : "its MD20 block is not one this load reads (version 272 to 274, arrays inside it)");
            }
            return 0;
        }

        // The sequences its skeleton leaves to its parent (SKPD) made its own too.
        if (skeleton && bind::g_switches.skeletonParents) {
            UseSkeletonParent(self, *side);
        }

        // Its streamed sequences named by AFID: the model's, then its skeleton's, then (read only when one is named
        // nowhere else) each SKPD parent's, as the documented skeleton layout has a child use its parent's .anim files.
        if (side) {
            const std::span<const uint8_t> afid = bind::ChunkOf(*side, "AFID");
            uint32_t missing = 0;

            while (!bind::EveryStreamedSequenceNamed(*self->m_data, afid, side->skeleton, missing) && side->skeleton &&
                   side->skeleton->count < bind::kMaxSkeletons) {
                const uint32_t parent = bind::ParentSkeletonId(side->skeleton->files[side->skeleton->count - 1].File());

                if (!parent) {
                    break;
                }

                if (const char* why = ReadSkeletonFile(self, *side, parent)) {
                    wxl::Log::Warn("models: {}: its skeleton's parent (SKPD {}) not read: {}", self->m_fileName, parent, why);
                    break;
                }
            }

            uint32_t streamed = 0;
            const auto* list = reinterpret_cast<const M2Sequence*>(static_cast<uintptr_t>(self->m_data->m_sequences.m_offset));

            for (uint32_t i = 0; i < self->m_data->m_sequences.m_count; i++) {
                streamed += !(list[i].m_flags & 0x20);
            }

            if (!bind::EveryStreamedSequenceNamed(*self->m_data, afid, side->skeleton, missing)) {
                wxl::Log::Warn("models: {}: streamed sequence {} (id {}, variation {}) named by no AFID: it does not play", self->m_fileName,
                               missing, list[missing].m_id, list[missing].m_variationIndex);
            }

            if (skeleton) {
                const uint32_t parent = side->skeleton->ownSequences ? 0 : bind::ParentSkeletonId(side->skeleton->files[side->skeleton->count - 1].File());
                const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - started).count();
                wxl::Log::Info("models: {}: skeleton read with it ({} file{}, {} bytes, {} ms): {} bones, {} key bones, {} sequences "
                               "({} streamed from .anim files), {} attachments{}", self->m_fileName, side->skeleton->count,
                               side->skeleton->count > 1 ? "s" : "", side->skeleton->bytes, ms, self->m_data->m_bones.m_count,
                               self->m_data->m_boneIndicesById.m_count, self->m_data->m_sequences.m_count, streamed,
                               self->m_data->m_attachments.m_count,
                               parent ? "; its last file's SKPD parent's sequences are not its own (SkeletonParents off, or the parent not used)" : "");
            }
        }

        // Its physics (global flag 0x20: load the .phys data): its rig read now, simulated as its models animate.
        if (side && (self->m_data->m_flags & 0x20)) {
            physics::Load(self, *side);
        }

        self->m_data->m_flags &= ~0x60u;

        // A newer model's point lights: the reach their file gives, which CM2Model::AnimateMT now uses.
        if (side && self->m_data->m_lights.m_count) {
            NoteLightReach(*self->m_data, self->m_fileName);
        }

        // A newer model's particles: their EXP2 source heights, their compressed gravity read as the client's.
        if (side && self->m_data->m_particles.m_count) {
            side->extras = bind::BuildExtras(*self->m_data, bind::FileOf(*side), format::kParticleStride);

            for (uint32_t i = 0; side->extras && i < side->extras->particles; i++) {
                if (side->extras->particle[i].sidewaysGravity) {
                    bind::NoteOnce(*side, bind::kNoteGravity, self->m_fileName,
                                   "sideways gravity is dropped: the client's emitters pull along z only");
                }
            }
        }

        if (!stock::CM2Shared_Initialize(self, nullptr)) {
            (void)0;
            return 0;
        }

        uint32_t count = 0;

        for (uint32_t i = 0; i < self->m_data->m_sequences.m_count; i++) {
            if (!(M2Array_M2Sequence_operator(&(self->m_data->m_sequences), i).m_flags & 0x20)) {
                count++;
            }
        }

        self->m_lowPrioritySequenceBuffers = static_cast<uint8_t**>(stock::SMemAlloc(sizeof(uint8_t*) * count, ".\\M2Shared.cpp", 0, 8));
        self->m_lowPrioritySequenceCapacity = count;
        self->m_flags |= 1;
        self->m_lowPrioritySequenceCount = 0;

        return 1;
    }
}
