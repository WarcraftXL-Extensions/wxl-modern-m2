// SPDX-License-Identifier: GPL-3.0-or-later
// Wide indices: submesh triangle and vertex starts read from a synthetic skin past 16 bits.

#include "Check.hpp"

#include "render/wide/SkinLayout.hpp"

#include <memory>
#include <vector>

namespace
{
    using namespace wxl_modern_m2::wide;

    M2SkinSection Section(uint16_t level, uint16_t indexStart, uint16_t indexCount, uint16_t vertexStart,
                          uint16_t vertexCount)
    {
        M2SkinSection s{};
        s.level = level;
        s.indexStart = indexStart;
        s.indexCount = indexCount;
        s.vertexStart = vertexStart;
        s.vertexCount = vertexCount;
        return s;
    }

    M2SkinProfile Skin(std::vector<M2SkinSection>& sections, uint32_t indexCount, uint32_t vertexCount)
    {
        static uint16_t indices[1];
        M2SkinProfile skin{};
        skin.indexCount = indexCount;
        skin.indices = indices;
        skin.vertexCount = vertexCount;
        skin.submeshCount = uint32_t(sections.size());
        skin.submeshes = sections.data();
        return skin;
    }

    void ReadsTriangleStarts()
    {
        std::vector<M2SkinSection> sections = { Section(0, 0, 300, 0, 100), Section(1, 100, 300, 100, 100) };
        const M2SkinProfile skin = Skin(sections, 65536 + 400, 200);
        CHECK(WideStart(sections[1]) == 65636);
        CHECK(TriangleStart(sections[0], skin) == 0);
        CHECK(TriangleStart(sections[1], skin) == 65636);
        CHECK(UsesWideStarts(&skin));

        // A level that names a start outside the array is a marker: the 16-bit start stands.
        const M2SkinSection marker = Section(2, 100, 300, 0, 0);
        CHECK(TriangleStart(marker, skin) == 100);
        // Exactly filling the array still fits; one past does not.
        const M2SkinSection last = Section(1, 100, 300, 0, 0);
        CHECK(TriangleStart(last, Skin(sections, 65936, 200)) == 65636);
        CHECK(TriangleStart(last, Skin(sections, 65935, 200)) == 100);
        // A level that would wrap the bound does not.
        CHECK(TriangleStart(Section(0xFFFF, 0xFFFF, 300, 0, 0), skin) == 0xFFFF);
    }

    void IgnoresNarrowSkins()
    {
        std::vector<M2SkinSection> sections = { Section(0, 0, 300, 0, 100), Section(3, 300, 300, 100, 100) };
        const M2SkinProfile skin = Skin(sections, 600, 200);
        CHECK(!UsesWideStarts(&skin));
        CHECK(!UsesWideStarts(nullptr));
        CHECK(!NeedsWideVertices(&skin));
        CHECK(!NeedsWideVertices(nullptr));
    }

    void ReadsVertexStarts()
    {
        // 40000 + 40000 + 10 vertices end to end: the third starts at 80000, stored as its low half.
        std::vector<M2SkinSection> sections = { Section(0, 0, 3, 0, 40000), Section(0, 3, 3, 40000, 40000),
                                                Section(1, 6, 3, uint16_t(80000), 10) };
        const M2SkinProfile skin = Skin(sections, 65536 + 9, 80010);
        CHECK(NeedsWideVertices(&skin));
        uint32_t start = 0;
        CHECK(WideVertexStart(skin, 1, start) && start == 40000);
        CHECK(WideVertexStart(skin, 2, start) && start == 80000);
        CHECK(!WideVertexStart(skin, 3, start));

        // A stored start that disagrees while the total still fits: not laid out end to end.
        sections[1].vertexStart = 39999;
        CHECK(!WideVertexStart(skin, 2, start));
        sections[1].vertexStart = 40000;
        // Counts that run past the skin's vertices.
        CHECK(!WideVertexStart(Skin(sections, 65536 + 9, 70000), 2, start));
    }

    void MatchesDrawCopies()
    {
        std::vector<M2SkinSection> sections = { Section(0, 0, 300, 0, 100), Section(1, 100, 300, 100, 100) };
        const M2SkinProfile skin = Skin(sections, 65536 + 400, 200);
        uint32_t index = 0;
        CHECK(SubmeshIndexOf(Section(1, 100, 300, 0, 0), skin, index) && index == 1);
        CHECK(SubmeshIndexOf(Section(0, 0, 300, 0, 0), skin, index) && index == 0);
        CHECK(!SubmeshIndexOf(Section(1, 100, 299, 0, 0), skin, index));
    }

    // The skin batch a drawn batch stands for (the edge fade's EDGF ordinal counts the skin's batches up to it).
    // goblinshreddermech00.skin: 16 batches, flags2 0x8 on 1, 2, 12 and 13. Its optimized geometry (display 122881,
    // geosets 102 201 301) copies the visible ones into an array of their own, far from the skin's: the crash of
    // 07:29:13 walked from the skin's batches to such a copy (m2 +0x4DFD0, SetEdgeFade).
    void FindsSkinBatches()
    {
        using wxl::offsets::layout::M2Batch;
        std::vector<M2Batch> own(16);
        for (uint16_t i = 0; i < 16; ++i)
            own[i].m_geosetIndex = (i == 1 || i == 2 || i == 12 || i == 13) ? 0x8 : 0;
        M2SkinProfile skin{};
        skin.batches = own.data();
        skin.batchCount = 16;

        // Merged copies of batches 0, 2 and 13 (ranges {first, last}), in another allocation.
        auto copies = std::make_unique<M2Batch[]>(3);
        copies[0] = own[0], copies[1] = own[2], copies[2] = own[13];
        const uint32_t ranges[6] = {0, 1, 2, 2, 13, 13};
        const OptGeoView opt{copies.get(), 3, nullptr, 3, ranges};
        const SkinBatches arrays{&opt, nullptr, 0, nullptr};
        CHECK(SkinBatchOf(&own[12], skin, arrays) == &own[12]);
        CHECK(SkinBatchOf(&copies[1], skin, arrays) == &own[2]);
        CHECK(SkinBatchOf(&copies[2], skin, arrays) == &own[13]);
        M2Batch foreign{};
        CHECK(SkinBatchOf(&foreign, skin, arrays) == nullptr);
        CHECK(SkinBatchOf(&copies[1], skin, SkinBatches{}) == nullptr);

        // A split skin: its batches the skin's own then the parts' copies (bind/SkinSplit), each copy its origin.
        std::vector<M2Batch> splitBatches(own.begin(), own.end());
        splitBatches.push_back(own[13]);
        splitBatches.push_back(own[1]);
        std::vector<uint16_t> origins(18);
        for (uint16_t i = 0; i < 16; ++i)
            origins[i] = i;
        origins[16] = 13, origins[17] = 1;
        M2SkinProfile split{};
        split.batches = splitBatches.data();
        split.batchCount = 18;
        const SkinBatches splitArrays{nullptr, splitBatches.data(), 18, origins.data()};
        CHECK(SkinBatchOf(&splitBatches[16], split, splitArrays) == &splitBatches[13]);
        CHECK(SkinBatchOf(&splitBatches[17], split, splitArrays) == &splitBatches[1]);
        CHECK(SkinBatchOf(&splitBatches[5], split, splitArrays) == &splitBatches[5]);
    }
}

int main()
{
    ReadsTriangleStarts();
    IgnoresNarrowSkins();
    ReadsVertexStarts();
    MatchesDrawCopies();
    FindsSkinBatches();
    std::printf("%d failure(s)\n", g_failures);
    return g_failures ? 1 : 0;
}
