// SPDX-License-Identifier: GPL-3.0-or-later
// Vertex buffer refill for a model past 16-bit vertex addresses: each slot is the skin vertex of its number.

#include "Wide.hpp"

#include "wxl/game/Gx.hpp"
#include "wxl/offsets/CM2Shared.hpp"
#include "wxl/offsets/M2Vertex.hpp"

#include <cstring>

using namespace wxl;

namespace wxl_modern_m2::wide
{
    namespace
    {
        namespace off = offsets;
        using formats::m2::M2Header;

        constexpr uint32_t kBoneSlots    = 4;
        constexpr uint32_t kEachBoneSlot = 0x01010101u; // one stride added to all four slot bytes
        constexpr size_t   kVertexSize   = off::M2Vertex::fields::kSize;
    }

    // Refills every vertex slot past the 16-bit lookup's wrap: in such a model a slot's source vertex is its own
    // number.
    void RefillWideVertices(void* model, const M2SkinProfile& skin)
    {
        void* device = game::gx::RawGraphicsDevice();
        void* buffer = *At<void*>(model, off::CM2Shared::fields::m_vertexBuf);
        auto* header = *At<M2Header*>(model, off::CM2Shared::fields::m_data);
        if (!device || !buffer || !header || !skin.bones) return;

        // The load resolves the header's arrays in place: the offset is already a pointer.
        const auto* source = reinterpret_cast<const uint8_t*>(header->vertices.offset);
        if (!source || header->vertices.count < skin.vertexCount) return;

        const uint32_t copies = *At<uint32_t>(model, off::CM2Shared::fields::m_instances);
        auto* dst = static_cast<uint8_t*>(LockBuffer(device, buffer));
        if (!dst) return;

        for (uint32_t c = 0; c < (copies ? copies : 1u); ++c)
        {
            for (uint32_t i = 0; i < skin.submeshCount; ++i)
            {
                const M2SkinSection& s = skin.submeshes[i];
                uint32_t start = 0;
                if (!WideVertexStart(skin, i, start)) continue;
                if (uint64_t(start) + s.vertexCount > skin.vertexCount) continue;

                // Each instance copy's bone indices shift by the submesh's bone count, as the client does.
                const uint32_t shift = uint32_t(s.boneCount) * c * kEachBoneSlot;
                for (uint32_t k = 0; k < s.vertexCount; ++k)
                {
                    const uint32_t v = start + k;
                    uint8_t* slot = dst + (size_t(c) * skin.vertexCount + v) * kVertexSize;
                    std::memcpy(slot, source + size_t(v) * kVertexSize, kVertexSize);
                    uint32_t bones;
                    std::memcpy(&bones, skin.bones + size_t(v) * kBoneSlots, sizeof bones);
                    bones += shift;
                    std::memcpy(slot + off::M2Vertex::fields::m_indices, &bones, sizeof bones);
                }
            }
        }
        CommitBuffer(device, buffer);
    }
}
