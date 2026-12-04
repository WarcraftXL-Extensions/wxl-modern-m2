// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Shared::FinishLoadingLowPrioritySequence. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#include "gen/Types.gen.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/free/M.hpp"
#include "wxl/offsets/free/S.hpp"

namespace wxl_modern_m2::gen
{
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
            inline auto& s_sequenceIndex = *reinterpret_cast<uint32_t*>(::wxl::offsets::s_sequenceIndex);
            inline auto& s_sequenceData = *reinterpret_cast<uint8_t **>(::wxl::offsets::s_sequenceData);
            inline auto& s_sequenceSize = *reinterpret_cast<uint32_t*>(::wxl::offsets::s_sequenceSize);
        }
    }

    // M2Init, inlined in Wow.exe: a function of its own here.
    static int32_t __cdecl M2Init(uint8_t * base, uint32_t size, M2Data & data)
    {
        if (reinterpret_cast<uint8_t*>(&data) < base || reinterpret_cast<uint8_t*>(&data + 1) > base + size) {
            return 0;
        }

        if (data.m_magic != 0x3032444D) {
            return 0;
        }

        if (data.m_version < 0x108 || data.m_version > 0x108) {
            return 0;
        }

        return stock::M2Init_00835B80(base, size, data, data.m_name) && stock::M2Init_00835C20(base, size, data, data.m_loops) && stock::M2Init_00835C70(base, size, data, data.m_sequences) && stock::M2Init_00835DF0(base, size, data, data.m_sequenceIdxHashById) && stock::M2Init_008385A0(base, size, data, data.m_bones) && stock::M2Init_00835DF0(base, size, data, data.m_boneIndicesById) && stock::M2Init_00835AE0(base, size, data, data.m_vertices) && stock::M2Init_00837EE0(base, size, data, data.m_colors) && stock::M2Init_00836B60(base, size, data, data.m_textures) && stock::M2Init_008382A0(base, size, data, data.m_textureWeights) && stock::M2Init_00838B10(base, size, data, data.m_textureTransforms) && stock::M2Init_00835DF0(base, size, data, data.m_textureIndicesById) && stock::M2Init_00835C20_2(base, size, data, data.m_materials) && stock::M2Init_00835DF0(base, size, data, data.m_boneCombos) && stock::M2Init_00835DF0(base, size, data, data.m_textureCombos) && stock::M2Init_00835DF0(base, size, data, data.m_textureCoordCombos) && stock::M2Init_00835DF0(base, size, data, data.m_textureWeightCombos) && stock::M2Init_00835DF0(base, size, data, data.m_textureTransformCombos) && stock::M2Init_00835DF0(base, size, data, data.m_collisionIndices) && stock::M2Init_00835BD0(base, size, data, data.m_collisionPositions) && stock::M2Init_00835BD0(base, size, data, data.m_collisionFaceNormals) && stock::M2Init_00839080(base, size, data, data.m_attachments) && stock::M2Init_00835DF0(base, size, data, data.m_attachmentIndicesById) && stock::M2Init_00836E40(base, size, data, data.m_events) && stock::M2Init_00839270(base, size, data, data.m_lights) && stock::M2Init_00839EF0(base, size, data, data.m_cameras) && stock::M2Init_00835DF0(base, size, data, data.m_cameraIndicesById) && stock::M2Init_0083A460(base, size, data, data.m_ribbons) && stock::M2Init_0083AF90(base, size, data, data.m_particles) && (!(data.m_flags & 8) || stock::M2Init_00835DF0(base, size, data, data.m_textureCombinerCombos));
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

    // CM2Shared::FinishLoadingLowPrioritySequence, Wow.exe 0x0083C6E0 (thiscall).
    int32_t __fastcall CM2Shared_FinishLoadingLowPrioritySequence_0083C6E0(CM2Shared* self, void* /* edx */, uint32_t sequenceIndex, uint8_t * buffer, uint32_t size)
    {
        stock::s_sequenceIndex = sequenceIndex;
        stock::s_sequenceData = buffer;

        int32_t result = M2Init(reinterpret_cast<uint8_t*>(self->m_data), self->m_fileSize, *self->m_data);
        M2Sequence* sequence = &M2Array_M2Sequence_operator(&(self->m_data->m_sequences), sequenceIndex);

        stock::s_sequenceIndex = 0xFFFFFFFF;
        stock::s_sequenceData = nullptr;
        stock::s_sequenceSize = 0;

        if (!result) {
            (void)0;
            return 0;
        }

        sequence->m_flags = (sequence->m_flags & ~0x30u) | 0x20;

        return 1;
    }
}
