// SPDX-License-Identifier: GPL-3.0-or-later
// The draw list of CM2Scene_Animate. Each model leaves the scene's draw list (its draw marks cleared); a drawable one
// not set aside by its flags is counted, and unless HideModels names it, it lists:
// - its batches, from its optimized geometry when it has one, else from its skin profile, once per pass of its level
//   choice (lod::Choose: one level, two in a cross-fade, none when hidden). A batch is left out when its section is
//   hidden, when it is a projected decal ProjectedDecals leaves out, when its level has no such batch, when it is the
//   client's merged-layer mark or a hidden fade, when its alpha (the model's, its colour's, its texture weight's) is not
//   at least 0.0001, or when it has no effect. A level's batch and section stand for the profile's. The dither fade and
//   the levels' fades may then make it opaque, change its effect for its fade twin, or leave it to one level;
// - its live ribbons, and its draw callback.
// Every element is added at the end of the scene's elements (the fields not named here left as the buffer held them)
// and filed: combinable batches in the doodad list, transparent ones in the pass above or below the water (or both),
// the rest in the opaque pass. A depth-sorted model's transparent batch is listed twice, the copy marked 0x1.
// A model's batches are listed by CM2Scene_AnimateDrawBatch.cpp, its elements added and filed by
// CM2Scene_AnimateDrawElement.cpp.

#include "native/CM2Scene_AnimateDrawInternal.hpp"

#include "bind/Newer.hpp"
#include "lod/Models.hpp"
#include "render/SceneStats.hpp"

#include <cstdint>

namespace wxl_modern_m2::native::scene
{
    using namespace detail;

    namespace
    {
        Side SideOf(const CM2Scene* scene, const CM2Model* model)
        {
            const uint32_t flags = model->m_currentLighting->m_flags;
            Side side{(flags & kLightAbove) != 0, (flags & kLightBelow) != 0};
            if (side.above && side.below)
            {
                float radius = 0.0f;
                const float distance = WaterDistance(model, radius);
                side.above = -radius <= distance;
                side.below = distance <= radius;
                if (side.above && side.below && !(scene->m_cache->m_flags & kCacheBothSides))
                {
                    if (scene->m_liquidTypeId == 0)
                        side.below = false;
                    else
                        side.above = false;
                }
            }
            return side;
        }

        Source SourceOf(const CM2Model* model)
        {
            if (const M2ModelOptGeo* geometry = model->m_optGeo)
                return {geometry->m_batches, geometry->m_batchCount, geometry->m_skinSections, geometry->m_effects, true};
            const CM2Shared* shared = model->m_shared;
            const M2SkinProfile* skin = shared->m_skinData;
            return {Items<M2Batch>(skin->m_batches.m_offset), skin->m_batches.m_count, shared->m_skinSections, shared->m_effects, false};
        }

        /// The model's ribbons whose emitter is alive.
        bool ListRibbons(const Listing& l)
        {
            CM2Model* model = l.model;
            const M2Data& data = *l.data;
            const M2Ribbon* records = Items<M2Ribbon>(data.m_ribbons.m_offset);
            for (uint32_t i = 0; i < data.m_ribbons.m_count; ++i)
            {
                if (At<IsDeadFn>(off::CRibbonEmitter::IsDead)(model->m_ribbonEmitters[i], nullptr))
                    continue;
                const M2Ribbon& ribbon = records[i];
                float alpha = model->m_effectiveAlpha;
                if (ribbon.m_alphaTrack.m_sequenceTimes.m_count)
                    alpha *= model->m_ribbons[i].m_alphaTrack.m_currentValue;
                uint32_t index = 0;
                if (!AddOther(l, kTypeRibbon, alpha, static_cast<int32_t>(i), ribbon.m_priorityPlane, index))
                    return false;
                // A ribbon without materials has no blend of its own.
                const uint16_t blend =
                    ribbon.m_materialIndices.m_count ? l.materials[Items<uint16_t>(ribbon.m_materialIndices.m_offset)[0]].m_blendMode : 0;
                const bool transparent = blend > 1 || alpha < kOpaqueAlpha;
                const uint32_t pass = !transparent ? kPassOpaque : l.side.above ? kPassAbove : kPassBelow;
                if (!PushIndex(l.scene->m_passElements[pass], index))
                    return false;
            }
            return true;
        }

        bool ListCallback(const Listing& l)
        {
            if (!l.model->m_drawCallback)
                return true;
            uint32_t index = 0;
            if (!AddOther(l, kTypeCallback, 1.0f, 0, 0, index))
                return false;
            const uint32_t pass = (l.model->m_fFlags & kCallbackOpaque) ? kPassOpaque : l.side.above ? kPassAbove : kPassBelow;
            return PushIndex(l.scene->m_passElements[pass], index);
        }

        bool ListModel(CM2Scene* scene, CM2Model* model)
        {
            Listing l{scene, model, model->m_shared->m_data, nullptr, {}, {}, false, {}};
            l.materials = Items<const M2Material>(l.data->m_materials.m_offset);
            l.side = SideOf(scene, model);
            l.depthSorted = (scene->m_cache->m_flags & kCacheSortByDepth) && !(model->m_flags & kModelNoDepthSort) &&
                            (model->m_fFlags & kDepthSorted);
            l.source = SourceOf(model);
            const uint64_t t0 = stats::InnerBegin();
            l.choice = lod::Choose(scene, model);
            stats::InnerEnd(stats::kChoice, t0);
            if (!l.choice.hidden)
            {
                const uint32_t passes = l.choice.passes < 2 ? l.choice.passes : 2;
                for (uint32_t pass = 0; pass < passes; ++pass)
                    for (uint32_t i = 0; i < l.source.count; ++i)
                        if (!ListBatch(l, pass, i))
                            return false;
            }
            return ListRibbons(l) && ListCallback(l);
        }
    }

    bool ListDrawModels(CM2Scene* scene, Frame& frame)
    {
        const bool hideModels = bind::g_switches.hideModels;
        while (scene->m_drawList)
        {
            CM2Model* model = TakeHead(scene->m_drawList, &CM2Model::m_drawPrev, &CM2Model::m_drawNext);
            model->m_fFlags &= ~kDrawMarks;
            const uint64_t t0 = stats::InnerBegin();
            const int32_t drawable = IsDrawable(model);
            stats::InnerEnd(stats::kDrawable, t0);
            if (!drawable || (model->m_fFlags & kSetAside))
                continue;
            ++frame.models;
            if (hideModels && bind::HiddenModel(model->m_shared->m_fileName))
                continue;
            if (!ListModel(scene, model))
                return false;
        }
        return true;
    }
}
