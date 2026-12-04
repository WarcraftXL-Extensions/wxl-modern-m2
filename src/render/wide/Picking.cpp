// SPDX-License-Identifier: GPL-3.0-or-later
// Picking: a triangle range computed from a submesh's 16-bit start moved to its wide start.

#include "Wide.hpp"

#include "bind/WideSkins.hpp"

#include "wxl/offsets/CM2Scene.hpp"

#include <vector>

using namespace wxl;

namespace wxl_modern_m2::wide
{
    namespace
    {
        namespace off = offsets;

        Hook<off::CM2Scene::IntersectHitTestTrianglesFn> g_origTriangleHitTest;

        // The scene's ray test hands the triangle test a [begin, end) range from the submesh's 16-bit start,
        // so a wide submesh is tested 65536 indices early and the test walks off its scratch window. The skins
        // refilled are noted with their submeshes copied (bind/WideSkins): nothing of a skin is read here.
        int __fastcall hkSceneTriangleHitTest(void* scratch, void* edx, uint16_t* indexBegin, uint16_t* indexEnd,
                                              int vertexBase, float* point, int mode, int candidate,
                                              float* bestDepth, int currentHit)
        {
            if (indexBegin && indexEnd > indexBegin)
            {
                const uint32_t count = static_cast<uint32_t>(indexEnd - indexBegin);
                if (const uint16_t* wide = bind::WidenedBegin(indexBegin, count))
                {
                    indexBegin = const_cast<uint16_t*>(wide);
                    indexEnd   = indexBegin + count;
                }
            }
            return g_origTriangleHitTest(scratch, edx, indexBegin, indexEnd, vertexBase, point, mode, candidate,
                                         bestDepth, currentHit);
        }
    }

    void NoteWideSkin(const M2SkinProfile* skin)
    {
        if (!skin || !skin->indices || !skin->submeshes) return;
        std::vector<bind::WideRange> submeshes(skin->submeshCount);
        for (uint32_t k = 0; k < skin->submeshCount; ++k)
        {
            const M2SkinSection& sec = skin->submeshes[k];
            submeshes[k] = {sec.indexStart, sec.indexCount, TriangleStart(sec, *skin)};
        }
        bind::NoteWideSkin(skin, skin->indices, skin->indexCount, std::move(submeshes));
    }

    bool AttachPickingHook()
    {
        return g_origTriangleHitTest.Attach("CM2Scene::IntersectHitTestTriangles", &hkSceneTriangleHitTest);
    }
}
