// SPDX-License-Identifier: GPL-3.0-or-later
// Where a submesh starts in a skin past 16 bits: its triangle start from level, its vertex start from the layout.

#pragma once

#include "wxl/game/M2.hpp"
#include "wxl/offsets/CM2Model.hpp"
#include "wxl/offsets/M2Batch.hpp"

#include <cstdint>

namespace wxl_modern_m2::wide
{
    using namespace wxl;
    using game::m2::M2SkinProfile;
    using formats::m2::M2SkinSection;

    /// The largest value a 16-bit index or start can hold.
    constexpr uint32_t kShortMax = 0xFFFF;

    /// (level << 16) | indexStart: how a skin past 65535 indices spells a submesh's first triangle index.
    inline uint32_t WideStart(const M2SkinSection& section)
    {
        return (static_cast<uint32_t>(section.level) << 16) | section.indexStart;
    }

    /// The submesh's first index: the wide start when it and the count fit in the triangle array, else indexStart.
    uint32_t TriangleStart(const M2SkinSection& section, const M2SkinProfile& skin);

    /// True when at least one submesh of the skin takes the wide start.
    bool UsesWideStarts(const M2SkinProfile* skin);

    /// True when the skin names more vertices than a 16-bit index can address.
    inline bool NeedsWideVertices(const M2SkinProfile* skin)
    {
        return skin && skin->submeshes && skin->vertexCount > kShortMax;
    }

    /// A submesh's first vertex past 16 bits: the running total of the counts before it, checked against the stored
    /// vertexStart while it fits; false when the skin is not laid out end to end.
    bool WideVertexStart(const M2SkinProfile& skin, uint32_t index, uint32_t& start);

    /// The skin's submesh a draw's copy came from, matched on the wide start and the index count.
    bool SubmeshIndexOf(const M2SkinSection& copy, const M2SkinProfile& skin, uint32_t& index);

    /// CM2Model::m_optGeo (+0x2D0; M2ModelOptGeo, client/Types.hpp): a model's visible batches merged by
    /// CM2Model::OptimizeVisibleGeometry (Wow.exe 0x0082C970) into an array of their own, the model's elements then
    /// drawing those; each merged batch's range names the skin batch it was copied from (m_batchRanges[k].m_first).
    struct OptGeoView
    {
        const offsets::layout::M2Batch* batches;
        uint32_t batchCount;
        const void* sections;
        uint32_t sectionCount;
        const uint32_t* ranges; // {first, last} per merged batch
    };
    inline constexpr size_t kOptGeo = offsets::CM2Model::fields::m_optGeo;

    /// The arrays a drawn batch may lie in besides the skin's: the model's optimized geometry, and for a split skin
    /// (bind/SkinSplit) its batches with the skin batch each was copied from.
    struct SkinBatches
    {
        const OptGeoView* optGeo = nullptr;
        const void* splitBatches = nullptr;
        uint32_t splitCount = 0;
        const uint16_t* origins = nullptr;
    };

    /// The skin batch a drawn batch stands for: itself when it lies in the skin's array; when it lies in the model's
    /// optimized geometry, the skin batch its merged copy started at; then, for a split skin whose batches are the
    /// skin's, a part's copy is the batch it was copied from. Null when it lies in neither array (no walk past them).
    const offsets::layout::M2Batch* SkinBatchOf(const offsets::layout::M2Batch* batch, const M2SkinProfile& skin,
                                                const SkinBatches& arrays);
}
