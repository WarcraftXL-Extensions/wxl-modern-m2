// SPDX-License-Identifier: GPL-3.0-or-later
// The palette split on a made-up skin: a section of 100 bones over a 64-bone palette becomes parts whose
// triangles, weights and bones give the section back, its layered batches follow each part, and a skin that
// fits is left alone.

#include "Check.hpp"
#include "SplitCheck.hpp"

#include "bind/SkinSplit.hpp"

#include <cstring>
#include <vector>

namespace
{
    using namespace wxl_modern_m2::client;
    namespace bind = wxl_modern_m2::bind;

    template <class A, class T>
    void Point(A& array, std::vector<T>& v)
    {
        array.m_count = static_cast<uint32_t>(v.size());
        array.m_offset = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(v.data()));
    }

    /// A model of 300 vertices and a skin of two sections: 0 small (one bone), 1 of 100 bones whose triangle t
    /// names bones 3t, 3t+1, 3t+2 (mod 100), two weights on its last vertex. Batches: one on section 0 between a
    /// base batch on section 1 and its layer.
    struct Made
    {
        std::vector<M2Vertex> modelVertices = std::vector<M2Vertex>(300);
        std::vector<uint16_t> combos, vertices, indices;
        std::vector<ubyte4> bones;
        std::vector<M2SkinSection> sections = std::vector<M2SkinSection>(2);
        std::vector<M2Batch> batches = std::vector<M2Batch>(3);
        M2Data data{};
        M2SkinProfile skin{};

        Made()
        {
            for (uint16_t b = 0; b < 101; ++b)
                combos.push_back(static_cast<uint16_t>(1000 + b)); // section 0's bone, then section 1's 100
            vertices.push_back(0);
            bones.push_back({{0, 0, 0, 0}});
            modelVertices[0].m_weights = {{255, 0, 0, 0}};
            for (uint16_t v = 1; v < 300; ++v)
            {
                vertices.push_back(v);
                bones.push_back({{static_cast<uint8_t>((v - 1) % 100), static_cast<uint8_t>(v % 100), 7, 0}});
                modelVertices[v].m_weights = {{static_cast<uint8_t>(v % 3 == 2 ? 128 : 255), static_cast<uint8_t>(v % 3 == 2 ? 127 : 0), 0, 0}};
            }
            indices = {0, 0, 0};
            for (uint16_t t = 0; t < 99; ++t)
                for (uint16_t c = 0; c < 3; ++c)
                    indices.push_back(static_cast<uint16_t>(1 + 3 * t + c));
            sections[0].m_vertexStart = 0, sections[0].m_vertexCount = 1, sections[0].m_indexStart = 0, sections[0].m_indexCount = 3;
            sections[0].m_boneCount = 1, sections[0].m_boneComboIndex = 0, sections[0].m_boneInfluences = 1;
            sections[1].m_skinSectionId = 7;
            sections[1].m_vertexStart = 1, sections[1].m_vertexCount = 299, sections[1].m_indexStart = 3;
            sections[1].m_indexCount = 297, sections[1].m_boneCount = 100, sections[1].m_boneComboIndex = 1;
            sections[1].m_boneInfluences = 2;
            batches[0].m_skinSectionIndex = 1, batches[0].m_geosetIndex = 1, batches[0].m_materialIndex = 4;
            batches[1].m_skinSectionIndex = 0, batches[1].m_materialIndex = 5;
            batches[2].m_skinSectionIndex = 1, batches[2].m_geosetIndex = 1, batches[2].m_materialLayer = 2, batches[2].m_materialIndex = 6;
            Point(data.m_vertices, modelVertices);
            Point(data.m_boneCombos, combos);
            Point(skin.m_vertices, vertices);
            Point(skin.m_bones, bones);
            Point(skin.m_indices, indices);
            Point(skin.m_skinSections, sections);
            Point(skin.m_batches, batches);
        }
    };

    void SplitsAndGivesBack()
    {
        Made m;
        bind::SplitRefusal why;
        bind::SkinSplit* split = bind::SplitSkin(m.data, m.skin, 64, why);
        CHECK(split && why == bind::SplitRefusal::None);
        if (!split)
            return;
        CHECK(split->sectionCount == 1 && split->sections[0].section == 1 && split->parts >= 2);
        split_check::Totals t;
        split_check::Check(m.data, m.skin, *split, m.vertices.data(), m.bones.data(), m.indices.data(), m.sections.data(),
                           m.combos.data(), 64, t);
        CHECK(t.sections == 1 && t.wrong == 0 && t.overPalette == 0 && t.sectionsLeft == 0 && t.triangles == 99 &&
              t.misplaced == 0);
        // Each later part draws the section's two batches again, the layer on its own part's base.
        const auto* batches = split_check::At<M2Batch>(m.skin.m_batches);
        CHECK(m.skin.m_batches.m_count == 3 + 2 * (split->parts - 1));
        for (uint32_t p = 1; p < split->parts; ++p)
        {
            const M2Batch& base = batches[3 + 2 * (p - 1)];
            const M2Batch& layer = batches[3 + 2 * (p - 1) + 1];
            const uint16_t part = static_cast<uint16_t>(split->sections[0].firstExtra + p - 1);
            CHECK(base.m_skinSectionIndex == part && base.m_geosetIndex == part && base.m_materialIndex == 4);
            CHECK(layer.m_skinSectionIndex == part && layer.m_materialLayer == 1 && layer.m_materialIndex == 6);
        }
        CHECK(batches[0].m_skinSectionIndex == 1 && batches[2].m_materialLayer == 2); // the first part keeps them
        // The made-up arrays are as they were; the model's bone lookup comes back with the undo.
        CHECK(m.sections[1].m_boneCount == 100 && m.combos.size() == 101);
        const uint32_t comboCount = m.data.m_boneCombos.m_count;
        CHECK(comboCount > 101);
        bind::UndoSplit(m.data, split);
        CHECK(m.data.m_boneCombos.m_count == 101 &&
              m.data.m_boneCombos.m_offset == static_cast<uint32_t>(reinterpret_cast<uintptr_t>(m.combos.data())));
    }

    /// A section after the split one, and starts past 16 bits: every part, the later ones at the end, starts where the
    /// client's fill puts it (CM2Shared::SetIndices, one section after the other), its level the high half. Kept in
    /// their section's range, a later part was drawn from another section's triangles (taurenmale_hd).
    void LaysPartsWhereTheClientFills()
    {
        Made m;
        // 65,535 indices of a first section on vertex 0 put the split section at the edge of 16 bits; a last
        // one-bone section follows it, past 16 bits.
        std::vector<uint16_t> indices(65535, 0);
        indices.insert(indices.end(), m.indices.begin() + 3, m.indices.end());
        indices.insert(indices.end(), {0, 0, 0});
        m.indices = indices;
        m.sections[0].m_indexCount = 65535;
        m.sections[1].m_indexStart = 65535;
        M2SkinSection last = m.sections[0];
        constexpr uint32_t kLastStart = 65535 + 297;
        last.m_skinSectionId = 9 | ((kLastStart >> 16) << 16), last.m_indexStart = static_cast<uint16_t>(kLastStart);
        last.m_indexCount = 3;
        m.sections.push_back(last);
        M2Batch lastBatch{};
        lastBatch.m_skinSectionIndex = 2, lastBatch.m_materialIndex = 8;
        m.batches.push_back(lastBatch);
        Point(m.skin.m_indices, m.indices);
        Point(m.skin.m_skinSections, m.sections);
        Point(m.skin.m_batches, m.batches);

        bind::SplitRefusal why;
        bind::SkinSplit* split = bind::SplitSkin(m.data, m.skin, 64, why);
        CHECK(split && why == bind::SplitRefusal::None);
        if (!split)
            return;
        CHECK(split->parts >= 2 && split->sections[0].firstExtra == 3);
        split_check::Totals t;
        split_check::Check(m.data, m.skin, *split, m.vertices.data(), m.bones.data(), m.indices.data(), m.sections.data(),
                           m.combos.data(), 64, t);
        CHECK(t.wrong == 0 && t.overPalette == 0 && t.misplaced == 0);
        // The last section's triangle comes before the later parts' now, still its own; its level is its start's.
        const auto* sections = split_check::At<M2SkinSection>(m.skin.m_skinSections);
        const auto* laid = split_check::At<uint16_t>(m.skin.m_indices);
        const uint32_t lastStart = split_check::FirstIndex(sections[2], m.skin.m_indices.m_count);
        CHECK(lastStart == 65535u + sections[1].m_indexCount && lastStart > 0xFFFF && sections[2].m_indexCount == 3 &&
              (sections[2].m_skinSectionId >> 16) == 1 && (sections[2].m_skinSectionId & 0xFFFF) == 9);
        CHECK(laid[lastStart] == 0 && laid[lastStart + 1] == 0 && laid[lastStart + 2] == 0);
        CHECK(m.skin.m_indices.m_count == m.indices.size());
        bind::UndoSplit(m.data, split);
    }

    void LeavesFittingSkinsAlone()
    {
        Made m;
        bind::SplitRefusal why;
        const uint32_t before = m.skin.m_skinSections.m_offset;
        CHECK(bind::SplitSkin(m.data, m.skin, 100, why) == nullptr && why == bind::SplitRefusal::None);
        CHECK(m.skin.m_skinSections.m_offset == before);
    }

    void RefusesALayerApart()
    {
        Made m;
        m.batches[2].m_materialLayer = 1; // its base is now section 0's batch
        bind::SplitRefusal why;
        const uint32_t before = m.skin.m_batches.m_offset;
        CHECK(bind::SplitSkin(m.data, m.skin, 64, why) == nullptr && why == bind::SplitRefusal::LayerApart);
        CHECK(m.skin.m_batches.m_offset == before);
    }
}

int main()
{
    SplitsAndGivesBack();
    LaysPartsWhereTheClientFills();
    LeavesFittingSkinsAlone();
    RefusesALayerApart();
    std::printf("%d failure(s)\n", g_failures);
    return g_failures ? 1 : 0;
}
