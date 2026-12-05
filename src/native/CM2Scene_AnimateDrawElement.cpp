// SPDX-License-Identifier: GPL-3.0-or-later
// The elements of the native CM2Scene_Animate's draw list (CM2Scene_AnimateDrawInternal.hpp): a batch's element (its
// type, fields, shaders, draw counts and depth, a depth-sorted model's transparent copy) filed in the doodad list or its
// passes, and the element of a ribbon or a draw callback.

#include "native/CM2Scene_AnimateDrawInternal.hpp"

#include "lod/Levels.hpp"
#include "lod/Models.hpp"
#include "render/DrawTag.hpp"

#include <cfloat>
#include <cstdint>

namespace wxl_modern_m2::native::scene::detail
{
    namespace
    {
        /// A transparent batch's depth: its section's sort centre in its centre bone, moved toward (0x1) or away from
        /// (0x2) the eye by its sort radius, signed by the side of the eye it lies on. The client keeps every step at
        /// the FPU's precision and rounds the squared length to a float once; doubles give the same bits.
        float TransparentDepth(const Listing& l, const Candidate& c, bool& byModel)
        {
            const C44Matrix& bone = l.model->m_boneMatrices[c.section->m_centerBoneIndex];
            const C3Vector at = Transform(c.section->m_sortCenterPosition, bone);
            const double x = at.x, y = at.y, z = at.z;
            byModel = (l.data->m_flags & kDataSortByCentre) != 0;
            if (byModel || !(c.batch->m_flags & (kBatchNearer | kBatchFarther)))
                return LengthSq(at);
            const double lengthSq = x * x + y * y + z * z;
            double dx = x, dy = y, dz = z;
            if (lengthSq > kNearZero)
            {
                const double inverse = 1.0 / std::sqrt(lengthSq);
                dx *= inverse, dy *= inverse, dz *= inverse;
            }
            const double radius = ColumnLength(bone) * c.section->m_sortRadius;
            const double step = (c.batch->m_flags & kBatchNearer) ? -radius : radius;
            const double mx = x + dx * step, my = y + dy * step, mz = z + dz * step;
            const float depth = static_cast<float>(mx * mx + my * my + mz * mz);
            return mz < 0.0 ? -depth : depth;
        }

        void Depth(const Listing& l, const Candidate& c, M2Element& e)
        {
            const float scaleSq = l.model->m_scaleSq;
            if (!c.transparent)
            {
                e.m_depth = scaleSq;
                e.m_sortDepth = scaleSq;
                return;
            }
            bool byModel = false;
            e.m_depth = TransparentDepth(l, c, byModel);
            e.m_sortDepth = byModel || (l.depthSorted && !c.projected && !(l.materials[c.batch->m_materialIndex].m_flags & kMaterialNoDepthSort))
                                ? scaleSq
                                : e.m_depth;
        }

        /// Files a batch's element in the doodad list or its passes.
        bool FileBatch(const Listing& l, const Candidate& c, int32_t type, uint32_t index)
        {
            CM2Scene* scene = l.scene;
            if (type == kTypeDoodad)
                return PushIndex(scene->m_doodadElements, index);
            if (c.transparent && c.projected)
                return PushIndex(scene->m_passElements[l.side.below ? kPassBelow : kPassAbove], index);
            if (c.transparent)
                return (!l.side.above || PushIndex(scene->m_passElements[kPassAbove], index)) &&
                       (!l.side.below || PushIndex(scene->m_passElements[kPassBelow], index));
            return PushIndex(scene->m_passElements[kPassOpaque], index);
        }

        /// The draw counts of a mesh batch (observation only).
        void Note(const Listing& l, const Candidate& c, const M2Element& e, int32_t type)
        {
            const bool combinable = type == kTypeDoodad;
            const uint32_t profileInstances = l.model->m_shared->m_maxInstances;
            uint32_t instances = profileInstances;
            bool profileCombinable = combinable;
            if (c.level && l.choice.levels)
            {
                instances = l.choice.levels->level[c.level].maxInstances;
                profileCombinable = !c.transparent &&
                                    At<CompatibleFn>(off::CM2Model::IsBatchDoodadCompatible)(l.model, nullptr, c.sourceBatch);
            }
            M2Batch* profile = c.role == Role::kLeave ? nullptr : c.sourceBatch;
            lod::NoteElement(l.scene, e, combinable, instances, profile, profileCombinable, profileInstances);
            if (l.choice.levels)
                lod::NoteBatch(c.level, c.section->m_indexCount / 3u, c.sourceSection->m_indexCount / 3u, c.role, c.dithered);
        }
    }

    bool AddBatch(const Listing& l, const Candidate& c, uint32_t tag)
    {
        const bool combinable = !c.projected && c.role == Role::kNone && !c.transparent &&
                                At<CompatibleFn>(off::CM2Model::IsBatchDoodadCompatible)(l.model, nullptr, c.batch);
        const int32_t type = c.projected ? kTypeProjected : combinable ? kTypeDoodad : kTypeBatch;
        uint32_t index = 0;
        M2Element* e = AddElement(l.scene, index);
        if (!e)
            return false;
        e->m_type = type;
        e->m_doodadKey = tag;
        e->m_model = l.model;
        e->m_flags = (c.transparent && l.side.above && l.side.below && !c.projected ? kElementBothSides : 0u) |
                     (l.source.optimized ? kElementOptimized : 0u);
        e->m_alpha = c.alpha;
        e->m_index = static_cast<int32_t>(c.projected ? c.index : wxl::m2::drawtag::LevelIndex(c.index, c.level));
        e->m_priorityPlane = c.batch->m_priorityPlane;
        e->m_batch = c.batch;
        e->m_skinSection = c.section;
        e->m_effect = c.effect;
        ComputeShaders(e);
        if (!c.projected)
            Note(l, c, *e, type);
        Depth(l, c, *e);
        if (!FileBatch(l, c, type, index))
            return false;
        if (!c.resorted)
            return true;

        e->m_depth = FLT_MAX;
        const M2Element copy = *e;   // the buffer may move as the copy is added
        uint32_t copyIndex = 0;
        M2Element* second = AddElement(l.scene, copyIndex);
        if (!second)
            return false;
        *second = copy;
        second->m_flags |= kElementCopy;
        return (!l.side.above || PushIndex(l.scene->m_passElements[kPassAbove], copyIndex)) &&
               (!l.side.below || PushIndex(l.scene->m_passElements[kPassBelow], copyIndex));
    }

    M2Element* AddOther(const Listing& l, int32_t type, float alpha, int32_t index, int32_t plane, uint32_t& at)
    {
        M2Element* e = AddElement(l.scene, at);
        if (!e)
            return nullptr;
        e->m_type = type;
        e->m_alpha = alpha;
        e->m_index = index;
        e->m_model = l.model;
        e->m_flags = 0;
        e->m_priorityPlane = plane;
        e->m_depth = l.model->m_scaleSq;
        e->m_sortDepth = l.model->m_scaleSq;
        e->m_effect = nullptr;
        e->m_vertexPermute = 0xFFFFFFFFu;
        e->m_pixelPermute = 0xFFFFFFFFu;
        e->m_shadowValue = 0;
        return e;
    }
}
