// SPDX-License-Identifier: GPL-3.0-or-later
// DecalTriangleCache (render/DecalQueryCache.hpp): the map object triangles a projected batch's query appends to
// World::TriData, kept for its decal and appended again as the query appends them; the groups under a box in a reached
// root and their state, and whether a box is the kept one (DecalQueryCacheInternal.hpp).

#include "render/DecalQueryCacheInternal.hpp"

#include "wxl/offsets/CMapObj.hpp"
#include "wxl/offsets/CMapObjGroup.hpp"
#include "wxl/offsets/SMOGroupInfo.hpp"
#include "wxl/offsets/World.hpp"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

namespace wxl_modern_m2::render::decalquery::detail
{
    namespace
    {
        // World::TriData: its status, counts, cursors and pools, and the room in its pools.
        constexpr uintptr_t kTriStatus = off::World::TriData::statusFlags, kTriBatchCount = off::World::TriData::nBatches,
                            kTriFaceCursor = off::World::TriData::faceIndexCursor, kTriIndexCursor = off::World::TriData::indexCursor,
                            kTriMatrixCount = off::World::TriData::matrixPoolCount, kTriFacePool = off::World::TriData::faceIndexPool,
                            kTriIndexPool = off::World::TriData::indexPool, kTriBatches = off::World::TriData::batches;
        constexpr uint32_t kTriMaxBatches = 32, kTriMaxIndices = 0xC000, kTriMaxFaces = 0x4000;
        // CMapObj (the root) and CMapObjGroup as CMapObj::GetTris reads them (Wow.exe 0x007AEF18 to 0x007AEFAF); the
        // group's arrays as CMapObjGroup::GetTrisFromQuery (0x007C7AE0) hands them to the batch.
        namespace mapobj = off::CMapObj::fields;
        namespace groupinfo = off::SMOGroupInfo::fields;
        namespace mapgroup = off::CMapObjGroup::fields;

        template <class T>
        T& TriAt(uintptr_t address) { return *reinterpret_cast<T*>(address); }
    }

    TriState ReadTri()
    {
        return {TriAt<uint32_t>(kTriStatus), TriAt<uint32_t>(kTriBatchCount), TriAt<uint32_t>(kTriFaceCursor), TriAt<uint32_t>(kTriIndexCursor),
                TriAt<uint32_t>(kTriMatrixCount)};
    }

    void GroupsUnder(const uint8_t* root, const Box& local, std::vector<uint32_t>& out)
    {
        const uint32_t count = *reinterpret_cast<const uint32_t*>(root + mapobj::m_groupInfoCount);
        const uint8_t* info = *reinterpret_cast<const uint8_t* const*>(root + mapobj::m_groupInfo);
        if (!info)
            return;
        for (uint32_t i = 0; i < count; ++i) {
            const float* b = reinterpret_cast<const float*>(info + i * groupinfo::kSize + groupinfo::m_boundingBox); // b.x b.y b.z t.x t.y t.z
            if (local.t.x < b[0] || local.t.y < b[1] || local.t.z < b[2] || local.b.x > b[3] || local.b.y > b[4] || local.b.z > b[5])
                continue;
            out.push_back(i);
        }
    }

    uint64_t GroupsState(const std::vector<Reach>& reach)
    {
        uint64_t h = 1469598103934665603ull;
        const auto mix = [&](uint64_t v) { h = (h ^ v) * 1099511628211ull; };
        for (const Reach& r : reach) {
            const uint8_t* root = *reinterpret_cast<const uint8_t* const*>(r.def + kDefOwner);
            mix(reinterpret_cast<uintptr_t>(root));
            mix(*(r.def + kDefFlags) & 0x20u);
            if (!root || root != r.root)
                continue;
            mix(*reinterpret_cast<const uint32_t*>(root + mapobj::m_isGroupLoaded) != 0);
            mix(*reinterpret_cast<const uint32_t*>(root + mapobj::m_groupInfoCount));
            mix(*reinterpret_cast<const uint32_t*>(root + mapobj::m_groupInfo));
            if (!*reinterpret_cast<const uint32_t*>(root + mapobj::m_isGroupLoaded))
                continue;
            const uint8_t* const* groups = reinterpret_cast<const uint8_t* const*>(root + mapobj::m_mapObjGroupArray);
            const uint32_t count = *reinterpret_cast<const uint32_t*>(root + mapobj::m_groupInfoCount);
            for (uint32_t i : r.groups) {
                if (i >= count) {
                    mix(~0ull);   // a root with fewer groups than when kept: its slot is not read
                    continue;
                }
                const uint8_t* group = groups[i];
                mix(reinterpret_cast<uintptr_t>(group));
                if (!group)
                    continue;
                mix((*(group + mapgroup::m_unkLoadedFlag) & 1u) | (*(group + mapgroup::m_flags) & 0x80u));
                mix(*reinterpret_cast<const uint32_t*>(group + mapgroup::m_vertexList));
                mix(*reinterpret_cast<const uint32_t*>(group + mapgroup::m_normalList));
                mix(*reinterpret_cast<const uint32_t*>(group + mapgroup::m_indices));
            }
        }
        return h;
    }

    bool Near(const Box& a, const Box& b)
    {
        const float* x = &a.b.x;
        const float* y = &b.b.x;
        for (int k = 0; k < 6; ++k)
            if (!(std::fabs(x[k] - y[k]) <= kNearYards))
                return false;
        return true;
    }

    void Keep(TriKept& kept, const Box& box, bool result, const TriState& before, const TriState& after, std::vector<Reach>&& reach)
    {
        kept.usable = false;
        kept.batches.clear(), kept.indices.clear(), kept.faces.clear();
        if (after.batches < before.batches || after.batches > kTriMaxBatches || after.indexCursor < before.indexCursor ||
            after.faceCursor < before.faceCursor || after.indexCursor > kTriMaxIndices || after.faceCursor > kTriMaxFaces ||
            (after.status & ~before.status) || after.matrixCount != before.matrixCount)
            return;
        const uint16_t* indexPool = reinterpret_cast<const uint16_t*>(kTriIndexPool);
        const uint16_t* facePool = reinterpret_cast<const uint16_t*>(kTriFacePool);
        const TriBatch* batches = reinterpret_cast<const TriBatch*>(kTriBatches);
        for (uint32_t i = before.batches; i < after.batches; ++i) {
            TriBatch b = batches[i];
            bool known = false;
            for (const Reach& r : reach)
                known = known || (b.def == r.def && b.matrix == r.def + kDefMat);
            if (!known || b.heightList || !b.indices || !b.faceIndices)
                return;
            const size_t indexAt = static_cast<size_t>(b.indices - indexPool), faceAt = static_cast<size_t>(b.faceIndices - facePool);
            if (indexAt < before.indexCursor || indexAt + b.indexCount > after.indexCursor || faceAt < before.faceCursor ||
                faceAt + b.faceCount > after.faceCursor)
                return;
            b.indices = reinterpret_cast<uint16_t*>(indexAt - before.indexCursor);
            b.faceIndices = reinterpret_cast<uint16_t*>(faceAt - before.faceCursor);
            kept.batches.push_back(b);
        }
        kept.indices.assign(indexPool + before.indexCursor, indexPool + after.indexCursor);
        kept.faces.assign(facePool + before.faceCursor, facePool + after.faceCursor);
        kept.reach = std::move(reach);
        kept.state = GroupsState(kept.reach);
        kept.box = box, kept.result = result, kept.frame = g_frame;
        kept.usable = true;
    }

    bool Give(const TriKept& kept)
    {
        const TriState now = ReadTri();
        if (now.batches + kept.batches.size() + 1 > kTriMaxBatches || now.indexCursor + kept.indices.size() >= kTriMaxIndices ||
            now.faceCursor + kept.faces.size() >= kTriMaxFaces)
            return false;
        uint16_t* indexPool = reinterpret_cast<uint16_t*>(kTriIndexPool) + now.indexCursor;
        uint16_t* facePool = reinterpret_cast<uint16_t*>(kTriFacePool) + now.faceCursor;
        if (!kept.indices.empty())
            std::memcpy(indexPool, kept.indices.data(), kept.indices.size() * sizeof(uint16_t));
        if (!kept.faces.empty())
            std::memcpy(facePool, kept.faces.data(), kept.faces.size() * sizeof(uint16_t));
        TriBatch* batches = reinterpret_cast<TriBatch*>(kTriBatches) + now.batches;
        for (size_t i = 0; i < kept.batches.size(); ++i) {
            TriBatch b = kept.batches[i];
            b.indices = indexPool + reinterpret_cast<uintptr_t>(b.indices);
            b.faceIndices = facePool + reinterpret_cast<uintptr_t>(b.faceIndices);
            batches[i] = b;
        }
        TriAt<uint32_t>(kTriBatchCount) = now.batches + static_cast<uint32_t>(kept.batches.size());
        TriAt<uint32_t>(kTriIndexCursor) = now.indexCursor + static_cast<uint32_t>(kept.indices.size());
        TriAt<uint32_t>(kTriFaceCursor) = now.faceCursor + static_cast<uint32_t>(kept.faces.size());
        return true;
    }
}
