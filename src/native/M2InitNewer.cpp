// SPDX-License-Identifier: GPL-3.0-or-later
// The parse of a model's MD20 block: each header array, still an offset, made a pointer by the client's reader of its
// type, in the order of the header's fields. A newer model's skeleton arrays are parsed from their skeleton chunks, a
// streamed sequence's keys from its key file's chunks, and its cameras and particles by the readers of their newer
// layout.

#include "native/Natives.hpp"
#include "native/Skeletons.hpp"

#include "bind/Skeleton.hpp"
#include "client/Types.hpp"
#include "format/Newer.hpp"

#include "wxl/offsets/free/M.hpp"
#include "wxl/offsets/free/S.hpp"

#include <cstddef>
#include <cstdint>
#include <span>

namespace wxl_modern_m2::native
{
    using namespace wxl_modern_m2::client;

    namespace
    {
        namespace off = ::wxl::offsets;

        static_assert(sizeof(M2Data) == 0x138);

        /// "MD20" as read from the file.
        constexpr uint32_t kMagicMD20 = 0x3032444D;

        /// The header's flag that adds the texture combiner combos.
        constexpr uint32_t kFlagCombinerCombos = 0x8;

        /// One of the client's array readers (cdecl): the base the array's offsets are from, its size, the header, the
        /// array (count, offset). Non-zero once the array is relocated.
        using Reader = int32_t(__cdecl*)(uint8_t* base, uint32_t size, M2Data* data, void* array);

        /// Which chunks an array is parsed from.
        enum class Group : uint8_t
        {
            Model,       ///< the block (a streamed sequence: its file's model chunk)
            Sequences,   ///< global loops, sequences, sequence lookup (a skeleton's SKS1)
            Bones,       ///< bones, key bone lookup (a skeleton's SKB1; a streamed sequence's bone chunk)
            Attachments, ///< attachments, attachment lookup (a skeleton's SKA1; a streamed sequence's attachment chunk)
        };

        /// One parse: where each group's arrays are read from, and the client's sequence data pointed at their
        /// key file's chunk when a streamed sequence is parsed.
        class Parse
        {
        public:
            Parse(uint8_t* base, uint32_t size, M2Data& data, const bind::ArraySources& sources, const bind::AnimChunks* anim)
                : base_(base), size_(size), data_(data), sources_(sources), anim_(anim)
            {
            }

            /// One array by the client's reader at `reader`.
            template <class Array>
            bool Client(uintptr_t reader, Array& array, Group group)
            {
                uint8_t* base = base_;
                uint32_t size = size_;
                if (const bind::ArraySource* source = SourceOf(group); source && source->base)
                {
                    base = source->base;
                    size = source->size;
                }
                PointSequenceData(group);
                return reinterpret_cast<Reader>(reader)(base, size, &data_, &array) != 0;
            }

            /// A newer model's cameras, at their newer layout.
            bool NewerCameras()
            {
                PointSequenceData(Group::Model);
                return M2Init_NewerCameras(base_, size_, data_, data_.m_cameras) != 0;
            }

            /// A newer model's particles, at their newer stride.
            bool NewerParticles()
            {
                PointSequenceData(Group::Model);
                return M2Init_StridedParticles(base_, size_, data_, data_.m_particles, format::kParticleStride) != 0;
            }

        private:
            const bind::ArraySource* SourceOf(Group group) const
            {
                switch (group)
                {
                case Group::Sequences:
                    return &sources_.sequences;
                case Group::Bones:
                    return &sources_.bones;
                case Group::Attachments:
                    return &sources_.attachments;
                case Group::Model:
                    break;
                }
                return nullptr;
            }

            void PointSequenceData(Group group) const
            {
                if (!anim_)
                    return;
                const std::span<uint8_t>& chunk = group == Group::Bones         ? anim_->bones
                                                  : group == Group::Attachments ? anim_->attachments
                                                                                : anim_->model;
                *reinterpret_cast<uint8_t**>(off::s_sequenceData) = chunk.data();
            }

            uint8_t* base_;
            uint32_t size_;
            M2Data& data_;
            const bind::ArraySources& sources_;
            const bind::AnimChunks* anim_;
        };

        /// Whether the whole header lies within [base, base + size).
        bool HeaderInside(const uint8_t* base, uint32_t size, const M2Data& data)
        {
            if (!base)
                return false;
            const uintptr_t from = reinterpret_cast<uintptr_t>(base);
            const uintptr_t at = reinterpret_cast<uintptr_t>(&data);
            if (at < from || at - from > size)
                return false;
            return size - (at - from) >= sizeof(M2Data);
        }

        bool VersionRead(uint32_t version, bool newer)
        {
            return newer ? version >= format::kFirstNewer && version <= format::kLastNewer : version == format::kClientVersion;
        }
    }

    int32_t __cdecl M2InitNewer(uint8_t* base, uint32_t size, M2Data& data, bool newer, const bind::ArraySources& sources,
                                const bind::AnimChunks* anim, bool skeletonOnly)
    {
        if (skeletonOnly && !anim)
            return 0;
        if (!HeaderInside(base, size, data) || data.m_magic != kMagicMD20 || !VersionRead(data.m_version, newer))
            return 0;

        Parse p(base, size, data, sources, anim);
        if (skeletonOnly)
            return p.Client(off::M2Init_M2CompBone, data.m_bones, Group::Bones) &&
                           p.Client(off::M2Init_M2Attachment, data.m_attachments, Group::Attachments)
                       ? 1
                       : 0;

        // In the order of the header's fields; the first reader that fails stops the parse.
        const bool read =
            p.Client(off::M2Init_char, data.m_name, Group::Model) &&
            p.Client(off::M2Init_M2Loop, data.m_loops, Group::Sequences) &&
            p.Client(off::M2Init_M2Sequence, data.m_sequences, Group::Sequences) &&
            p.Client(off::M2Init_unsigned_short, data.m_sequenceIdxHashById, Group::Sequences) &&
            p.Client(off::M2Init_M2CompBone, data.m_bones, Group::Bones) &&
            p.Client(off::M2Init_unsigned_short, data.m_boneIndicesById, Group::Bones) &&
            p.Client(off::M2Init_M2Vertex, data.m_vertices, Group::Model) &&
            p.Client(off::M2Init_M2Color, data.m_colors, Group::Model) &&
            p.Client(off::M2Init_M2Texture, data.m_textures, Group::Model) &&
            p.Client(off::M2Init_M2TextureWeight, data.m_textureWeights, Group::Model) &&
            p.Client(off::M2Init_M2TextureTransform, data.m_textureTransforms, Group::Model) &&
            p.Client(off::M2Init_unsigned_short, data.m_textureIndicesById, Group::Model) &&
            // Materials: records of a global loop's size.
            p.Client(off::M2Init_M2Loop, data.m_materials, Group::Model) &&
            p.Client(off::M2Init_unsigned_short, data.m_boneCombos, Group::Model) &&
            p.Client(off::M2Init_unsigned_short, data.m_textureCombos, Group::Model) &&
            p.Client(off::M2Init_unsigned_short, data.m_textureCoordCombos, Group::Model) &&
            p.Client(off::M2Init_unsigned_short, data.m_textureWeightCombos, Group::Model) &&
            p.Client(off::M2Init_unsigned_short, data.m_textureTransformCombos, Group::Model) &&
            p.Client(off::M2Init_unsigned_short, data.m_collisionIndices, Group::Model) &&
            p.Client(off::M2Init_C3Vector, data.m_collisionPositions, Group::Model) &&
            p.Client(off::M2Init_C3Vector, data.m_collisionFaceNormals, Group::Model) &&
            p.Client(off::M2Init_M2Attachment, data.m_attachments, Group::Attachments) &&
            p.Client(off::M2Init_unsigned_short, data.m_attachmentIndicesById, Group::Attachments) &&
            p.Client(off::M2Init_M2Event, data.m_events, Group::Model) &&
            p.Client(off::M2Init_M2Light, data.m_lights, Group::Model) &&
            (newer ? p.NewerCameras() : p.Client(off::M2Init_M2Camera, data.m_cameras, Group::Model)) &&
            p.Client(off::M2Init_unsigned_short, data.m_cameraIndicesById, Group::Model) &&
            p.Client(off::M2Init_M2Ribbon, data.m_ribbons, Group::Model) &&
            (newer ? p.NewerParticles() : p.Client(off::M2Init_M2Particle, data.m_particles, Group::Model)) &&
            (!(data.m_flags & kFlagCombinerCombos) || p.Client(off::M2Init_unsigned_short, data.m_textureCombinerCombos, Group::Model));
        return read ? 1 : 0;
    }
}
