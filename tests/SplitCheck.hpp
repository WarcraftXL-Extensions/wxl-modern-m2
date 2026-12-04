// SPDX-License-Identifier: GPL-3.0-or-later
// Whether a split skin gives back each split section: its parts' triangles, in order, name the same model
// vertices with the same weights and the same bones as the section's own did, no part passes the palette, and every
// section starts where the client's fill puts it.

#pragma once

#include "bind/SkinSplit.hpp"
#include "client/Types.hpp"

#include <cstdint>
#include <vector>

namespace split_check
{
    using namespace wxl_modern_m2::client;

    struct Totals
    {
        uint64_t sections = 0, parts = 0, triangles = 0;
        uint64_t wrong = 0;       ///< sections whose parts do not give back their triangles, weights and bones
        uint64_t overPalette = 0; ///< parts with more bones than the palette, or a vertex naming one past its list
        uint64_t sectionsLeft = 0; ///< sections of the skin still past the palette
        uint64_t misplaced = 0;    ///< sections not laid out where the client's fill puts them (after the ones before)
    };

    template <class T, class A>
    const T* At(const A& array) { return reinterpret_cast<const T*>(static_cast<uintptr_t>(array.m_offset)); }

    /// A section's first index as the wide-index draw reads it: (level << 16) | indexStart when it fits.
    inline uint32_t FirstIndex(const M2SkinSection& s, uint32_t indexCount)
    {
        const uint32_t wide = ((s.m_skinSectionId >> 16) << 16) | s.m_indexStart;
        return wide + s.m_indexCount <= indexCount ? wide : s.m_indexStart;
    }

    /// One triangle corner: its model vertex, then each slot's weight and the bone it names (0xFFFF unweighted).
    using Corner = std::vector<uint32_t>;

    inline Corner CornerOf(const M2Data& data, uint16_t modelVertex, ubyte4 bones, const uint16_t* combos, uint32_t comboBase)
    {
        Corner c{modelVertex};
        const M2Vertex& v = At<M2Vertex>(data.m_vertices)[modelVertex];
        for (uint32_t k = 0; k < 4; ++k)
        {
            c.push_back(v.m_weights.b[k]);
            c.push_back(v.m_weights.b[k] ? combos[comboBase + bones.b[k]] : 0xFFFFu);
        }
        return c;
    }

    /// `old*`: the skin's arrays and the bone lookup as they were before the split.
    inline void Check(const M2Data& data, const M2SkinProfile& skin, const wxl_modern_m2::bind::SkinSplit& split,
                      const uint16_t* oldVertices, const ubyte4* oldBones, const uint16_t* oldIndices,
                      const M2SkinSection* oldSections, const uint16_t* oldCombos, uint32_t palette, Totals& t)
    {
        const M2SkinSection* sections = At<M2SkinSection>(skin.m_skinSections);
        const uint16_t* indices = At<uint16_t>(skin.m_indices);
        const uint16_t* vertices = At<uint16_t>(skin.m_vertices);
        const ubyte4* bones = At<ubyte4>(skin.m_bones);
        const uint16_t* combos = At<uint16_t>(data.m_boneCombos);
        // The client fills its index buffer section after section (CM2Shared::SetIndices 0x008360A0) and the draw
        // reads (level << 16) | indexStart: each section has to start where the ones before it end.
        uint32_t running = 0;
        for (uint32_t i = 0; i < skin.m_skinSections.m_count; ++i)
        {
            t.sectionsLeft += sections[i].m_boneCount > palette;
            t.misplaced += FirstIndex(sections[i], skin.m_indices.m_count) != running;
            running += sections[i].m_indexCount;
        }
        for (uint32_t r = 0; r < split.sectionCount; ++r)
        {
            const wxl_modern_m2::bind::SplitSection& rec = split.sections[r];
            const M2SkinSection& was = oldSections[rec.section];
            std::vector<Corner> before, after;
            const uint32_t wasFirst = FirstIndex(was, skin.m_indices.m_count); // the index count is unchanged
            for (uint32_t j = 0; j < was.m_indexCount; ++j)
            {
                const uint16_t v = oldIndices[wasFirst + j];
                before.push_back(CornerOf(data, oldVertices[v], oldBones[v], oldCombos, was.m_boneComboIndex));
            }
            for (uint32_t p = 0; p < rec.parts; ++p)
            {
                const M2SkinSection& part = sections[p == 0 ? rec.section : rec.firstExtra + p - 1];
                t.overPalette += part.m_boneCount > palette || (part.m_skinSectionId & 0xFFFF) != (was.m_skinSectionId & 0xFFFF);
                const uint32_t partFirst = FirstIndex(part, skin.m_indices.m_count);
                for (uint32_t j = 0; j < part.m_indexCount; ++j)
                {
                    const uint16_t v = indices[partFirst + j];
                    bool inside = v >= part.m_vertexStart && v < part.m_vertexStart + part.m_vertexCount;
                    for (uint32_t k = 0; k < 4; ++k)
                        inside = inside && bones[v].b[k] < part.m_boneCount;
                    t.overPalette += !inside;
                    after.push_back(CornerOf(data, vertices[v], bones[v], combos, part.m_boneComboIndex));
                }
            }
            ++t.sections;
            t.parts += rec.parts;
            t.triangles += was.m_indexCount / 3u;
            t.wrong += before != after;
        }
    }
}
