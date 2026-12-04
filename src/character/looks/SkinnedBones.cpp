// SPDX-License-Identifier: GPL-3.0-or-later
// A skinned model's bones as its character's (character/looks/SkinnedBones.hpp).

#include "character/looks/SkinnedBones.hpp"

#include <cmath>
#include <unordered_map>

namespace wxl_modern_m2::character::skinned
{
    using namespace wxl_modern_m2::client;

    Remap BuildRemap(const M2CompBone* child, uint32_t childCount, const M2CompBone* parent, uint32_t parentCount)
    {
        Remap remap;
        remap.bone.assign(childCount, kNoBone);
        if (!child || !parent || !parentCount)
        {
            remap.none = childCount;
            return remap;
        }
        if (parentCount > kNoBone)
            parentCount = kNoBone;

        // The character's bones by name: the first of each CRC, and whether others share it.
        std::unordered_map<uint32_t, uint16_t> first;
        std::unordered_map<uint32_t, uint32_t> count;
        for (uint32_t j = 0; j < parentCount; ++j)
        {
            first.try_emplace(parent[j].m_boneNameCRC, static_cast<uint16_t>(j));
            ++count[parent[j].m_boneNameCRC];
        }

        std::vector<uint8_t> named(childCount, 0);
        for (uint32_t i = 0; i < childCount; ++i)
        {
            const auto it = first.find(child[i].m_boneNameCRC);
            if (it == first.end())
                continue;
            named[i] = 1;
            if (count[child[i].m_boneNameCRC] == 1)
            {
                remap.bone[i] = it->second;
                ++remap.byName;
                continue;
            }
            // Several bones of that name: the one at the nearest pivot.
            float best = 0.0f;
            for (uint32_t j = it->second; j < parentCount; ++j)
            {
                if (parent[j].m_boneNameCRC != child[i].m_boneNameCRC)
                    continue;
                const float dx = parent[j].m_pivot.x - child[i].m_pivot.x, dy = parent[j].m_pivot.y - child[i].m_pivot.y,
                            dz = parent[j].m_pivot.z - child[i].m_pivot.z;
                const float distance = dx * dx + dy * dy + dz * dz;
                if (remap.bone[i] == kNoBone || distance < best)
                    best = distance, remap.bone[i] = static_cast<uint16_t>(j);
            }
            ++remap.byPivot;
        }

        // A bone the character does not name: its nearest named ancestor's (a parent index past the bones ends the walk,
        // as does a chain longer than the bones).
        for (uint32_t i = 0; i < childCount; ++i)
        {
            if (named[i])
                continue;
            uint32_t up = child[i].m_parentIndex;
            for (uint32_t steps = 0; up < childCount && steps < childCount && !named[up]; ++steps)
                up = child[up].m_parentIndex;
            if (up < childCount && named[up])
                remap.bone[i] = remap.bone[up], ++remap.byParent;
            else
                ++remap.none;
        }
        return remap;
    }

    void CopyBones(C44Matrix* childMatrices, uint32_t childCount, const C44Matrix* parentMatrices, uint32_t parentCount,
                   const C44Matrix& root, const Remap& remap)
    {
        if (!childMatrices || !parentMatrices)
            return;
        const uint32_t count = childCount < remap.bone.size() ? childCount : static_cast<uint32_t>(remap.bone.size());
        for (uint32_t i = 0; i < count; ++i)
        {
            const uint16_t j = remap.bone[i];
            childMatrices[i] = j < parentCount ? parentMatrices[j] : root;
        }
        for (uint32_t i = count; i < childCount; ++i)
            childMatrices[i] = root;
    }
}
