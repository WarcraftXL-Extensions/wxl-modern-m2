// SPDX-License-Identifier: GPL-3.0-or-later
// Where a submesh starts in a skin past 16 bits: its triangle start from level, its vertex start from the layout.

#include "SkinLayout.hpp"

using namespace wxl;

namespace wxl_modern_m2::wide
{
    uint32_t TriangleStart(const M2SkinSection& section, const M2SkinProfile& skin)
    {
        const uint32_t wide = WideStart(section);
        // A subtraction, so a garbage level cannot wrap the bound it is checked against.
        if (wide <= skin.indexCount && section.indexCount <= skin.indexCount - wide) return wide;
        return section.indexStart;
    }

    bool UsesWideStarts(const M2SkinProfile* skin)
    {
        if (!skin || !skin->submeshes || !skin->indices) return false;
        for (uint32_t i = 0; i < skin->submeshCount; ++i)
        {
            const M2SkinSection& s = skin->submeshes[i];
            if (TriangleStart(s, *skin) != s.indexStart) return true;
        }
        return false;
    }

    bool WideVertexStart(const M2SkinProfile& skin, uint32_t index, uint32_t& start)
    {
        if (!skin.submeshes || index >= skin.submeshCount) return false;
        uint32_t running = 0;
        for (uint32_t i = 0; i <= index; ++i)
        {
            const M2SkinSection& s = skin.submeshes[i];
            if (running <= kShortMax && uint16_t(running) != s.vertexStart) return false;
            if (i == index) break;
            running += s.vertexCount;
            if (running > skin.vertexCount) return false;
        }
        start = running;
        return true;
    }

    bool SubmeshIndexOf(const M2SkinSection& copy, const M2SkinProfile& skin, uint32_t& index)
    {
        const uint32_t want = WideStart(copy);
        for (uint32_t i = 0; i < skin.submeshCount; ++i)
        {
            const M2SkinSection& s = skin.submeshes[i];
            if (TriangleStart(s, skin) == want && s.indexCount == copy.indexCount)
            {
                index = i;
                return true;
            }
        }
        return false;
    }

    const offsets::layout::M2Batch* SkinBatchOf(const offsets::layout::M2Batch* batch, const M2SkinProfile& skin,
                                                const SkinBatches& arrays)
    {
        if (!batch || !skin.batches) return nullptr;
        const offsets::layout::M2Batch* own = nullptr;
        if (batch >= skin.batches && batch < skin.batches + skin.batchCount)
            own = batch;
        else if (const OptGeoView* opt = arrays.optGeo;
                 opt && opt->batches && opt->ranges && batch >= opt->batches && batch < opt->batches + opt->batchCount)
        {
            const uint32_t first = opt->ranges[2 * static_cast<size_t>(batch - opt->batches)];
            own = first < skin.batchCount ? skin.batches + first : nullptr;
        }
        if (!own || !arrays.origins || arrays.splitBatches != static_cast<const void*>(skin.batches)) return own;
        const size_t index = static_cast<size_t>(own - skin.batches);
        if (index >= arrays.splitCount) return own;
        const uint16_t origin = arrays.origins[index];
        return origin < skin.batchCount ? skin.batches + origin : nullptr;
    }
}
