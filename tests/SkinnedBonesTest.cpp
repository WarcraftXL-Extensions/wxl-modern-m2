// SPDX-License-Identifier: GPL-3.0-or-later
// A skinned model's bones as its character's (character/looks/SkinnedBones.hpp), device-free, on made-up bones: matched by
// name, by name and nearest pivot, by the nearest named ancestor, by none; the matrices copied from the character's.

#include "Check.hpp"

#include "character/looks/SkinnedBones.hpp"

#include <cstring>
#include <vector>

namespace
{
    using namespace wxl_modern_m2::client;
    namespace skinned = wxl_modern_m2::character::skinned;

    M2CompBone Bone(uint32_t crc, uint16_t parent, float x = 0.0f, float y = 0.0f, float z = 0.0f)
    {
        M2CompBone bone;
        std::memset(&bone, 0, sizeof bone);
        bone.m_boneId = 0xFFFFFFFFu;
        bone.m_parentIndex = parent;
        bone.m_boneNameCRC = crc;
        bone.m_pivot.x = x;
        bone.m_pivot.y = y;
        bone.m_pivot.z = z;
        return bone;
    }

    C44Matrix Matrix(float tag)
    {
        C44Matrix m;
        std::memset(&m, 0, sizeof m);
        m.a0 = m.b1 = m.c2 = m.d3 = 1.0f;
        m.d0 = tag;
        return m;
    }
}

int main()
{
    // The character: six bones; two share the name 0x50 at different pivots.
    const std::vector<M2CompBone> parent = {
        Bone(0x10, 0xFFFF), Bone(0x20, 0), Bone(0x30, 1, 1.0f), Bone(0x40, 2, 2.0f), Bone(0x50, 3, 0.0f, 1.0f), Bone(0x50, 3, 0.0f, -1.0f),
    };
    // The skinned model: the same names under other indices; one bone of no name in the character under a named one,
    // one of no name and no ancestor.
    const std::vector<M2CompBone> child = {
        Bone(0x40, 0xFFFF, 2.0f),       // 0 -> 3, by name
        Bone(0x50, 0, 0.0f, -0.9f),     // 1 -> 5, the nearest pivot of the two
        Bone(0x20, 0xFFFF),             // 2 -> 1, by name
        Bone(0x99, 1),                  // 3 -> its ancestor 1's: 5
        Bone(0x98, 3),                  // 4 -> its ancestor's ancestor: 5
        Bone(0x97, 0xFFFF),             // 5 -> none
        Bone(0x50, 2, 0.0f, 0.8f),      // 6 -> 4
    };

    const skinned::Remap remap = skinned::BuildRemap(child.data(), static_cast<uint32_t>(child.size()), parent.data(),
                                                     static_cast<uint32_t>(parent.size()));
    CHECK(remap.bone.size() == child.size());
    CHECK(remap.bone[0] == 3 && remap.bone[1] == 5 && remap.bone[2] == 1 && remap.bone[6] == 4);
    CHECK(remap.bone[3] == 5 && remap.bone[4] == 5 && remap.bone[5] == skinned::kNoBone);
    CHECK(remap.byName == 2 && remap.byPivot == 2 && remap.byParent == 2 && remap.none == 1);

    // The matrices: each the character's of its bone, the character's own for none.
    std::vector<C44Matrix> parentMatrices;
    for (size_t j = 0; j < parent.size(); ++j)
        parentMatrices.push_back(Matrix(10.0f + float(j)));
    const C44Matrix root = Matrix(99.0f);
    std::vector<C44Matrix> childMatrices(child.size(), Matrix(-1.0f));
    skinned::CopyBones(childMatrices.data(), static_cast<uint32_t>(childMatrices.size()), parentMatrices.data(),
                       static_cast<uint32_t>(parentMatrices.size()), root, remap);
    CHECK(childMatrices[0].d0 == 13.0f && childMatrices[1].d0 == 15.0f && childMatrices[2].d0 == 11.0f);
    CHECK(childMatrices[3].d0 == 15.0f && childMatrices[4].d0 == 15.0f && childMatrices[5].d0 == 99.0f && childMatrices[6].d0 == 14.0f);

    // A character of fewer bones than the remap was built for: the bones past it take the character's own matrix.
    std::vector<C44Matrix> again(child.size(), Matrix(-1.0f));
    skinned::CopyBones(again.data(), static_cast<uint32_t>(again.size()), parentMatrices.data(), 4, root, remap);
    CHECK(again[0].d0 == 13.0f && again[1].d0 == 99.0f && again[2].d0 == 11.0f && again[6].d0 == 99.0f);
    // More child matrices than the remap names: the rest take the character's own matrix.
    std::vector<C44Matrix> more(child.size() + 2, Matrix(-1.0f));
    skinned::CopyBones(more.data(), static_cast<uint32_t>(more.size()), parentMatrices.data(),
                       static_cast<uint32_t>(parentMatrices.size()), root, remap);
    CHECK(more[0].d0 == 13.0f && more[7].d0 == 99.0f && more[8].d0 == 99.0f);

    // No character bones: every bone of none; a parent chain that loops ends.
    const skinned::Remap empty = skinned::BuildRemap(child.data(), static_cast<uint32_t>(child.size()), parent.data(), 0);
    CHECK(empty.none == child.size() && empty.bone[0] == skinned::kNoBone);
    const std::vector<M2CompBone> loop = {Bone(0x91, 1), Bone(0x92, 0)};
    const skinned::Remap looped = skinned::BuildRemap(loop.data(), 2, parent.data(), static_cast<uint32_t>(parent.size()));
    CHECK(looped.none == 2 && looped.bone[0] == skinned::kNoBone && looped.bone[1] == skinned::kNoBone);

    std::printf("%s (%d failure(s))\n", g_failures ? "FAILED" : "ok", g_failures);
    return g_failures ? 1 : 0;
}
