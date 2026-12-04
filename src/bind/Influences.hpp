// SPDX-License-Identifier: GPL-3.0-or-later
// A newer skin's sections of 0 bone influences (the file leaves the count to the reader) given their vertices' own:
// the most nonzero weights one of them has, at least one. Shared by the skin profile's setup and its distance skins'.

#pragma once

#include "client/Types.hpp"

#include <cstdint>

namespace wxl_modern_m2::bind
{
    /// Fills every section of `skin` that names no bone influences; how many were filled.
    inline uint32_t FillInfluences(const client::M2Data& data, client::M2SkinProfile& skin)
    {
        auto* sections = reinterpret_cast<client::M2SkinSection*>(static_cast<uintptr_t>(skin.m_skinSections.m_offset));
        const auto* lookup = reinterpret_cast<const uint16_t*>(static_cast<uintptr_t>(skin.m_vertices.m_offset));
        const auto* vertices = reinterpret_cast<const client::M2Vertex*>(static_cast<uintptr_t>(data.m_vertices.m_offset));
        uint32_t filled = 0;
        for (uint32_t i = 0; i < skin.m_skinSections.m_count; i++) {
            client::M2SkinSection& section = sections[i];
            if (section.m_boneInfluences)
                continue;
            uint16_t most = 1;
            const uint32_t last = static_cast<uint32_t>(section.m_vertexStart) + section.m_vertexCount;
            const uint32_t end = last < skin.m_vertices.m_count ? last : skin.m_vertices.m_count;
            for (uint32_t j = section.m_vertexStart; j < end; j++) {
                const uint32_t at = lookup[j];
                if (at < data.m_vertices.m_count) {
                    const client::ubyte4& weights = vertices[at].m_weights;
                    const uint16_t count = static_cast<uint16_t>((weights.b[0] != 0) + (weights.b[1] != 0) + (weights.b[2] != 0) + (weights.b[3] != 0));
                    most = count > most ? count : most;
                }
            }
            section.m_boneInfluences = most;
            filled++;
        }
        return filled;
    }
}
