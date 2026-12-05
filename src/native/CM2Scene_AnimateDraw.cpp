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

#include "native/CM2Scene_Animate.hpp"

#include "bind/Newer.hpp"
#include "format/Newer.hpp"
#include "lod/Config.hpp"
#include "lod/Effects.hpp"
#include "lod/Fade.hpp"
#include "lod/FadeAlpha.hpp"
#include "lod/FadeSource.hpp"
#include "lod/Levels.hpp"
#include "lod/Models.hpp"
#include "render/DrawTag.hpp"
#include "render/LateFog.hpp"
#include "render/SceneStats.hpp"

#include <cfloat>
#include <cstdint>

namespace wxl_modern_m2::native::scene
{
    namespace
    {
        using namespace client;
        using render::drawtag::Role;
        namespace stats = render::scenestats;

        // CM2Model::m_fFlags.
        constexpr uint32_t kDrawMarks = 0x8 | 0x10000;   ///< cleared as the model leaves the draw list
        constexpr uint32_t kSetAside = 0x4000;           ///< not listed
        constexpr uint32_t kDepthSorted = 0x40;          ///< its transparent batches sorted by depth
        constexpr uint32_t kCallbackOpaque = 0x20;       ///< its draw callback drawn in the opaque pass
        // CM2Model::m_flags, M2Data::m_flags, M2Batch::m_flags, M2Material::m_flags.
        constexpr uint32_t kModelNoDepthSort = 0x1;
        constexpr uint32_t kDataSortByCentre = 0x10;
        constexpr uint8_t kBatchNearer = 0x1, kBatchFarther = 0x2, kBatchProjected = 0x4;
        constexpr uint16_t kMaterialNoDepthSort = 0x10;
        // M2Element::m_flags.
        constexpr uint32_t kElementCopy = 0x1, kElementBothSides = 0x2, kElementOptimized = 0x4;
        constexpr float kNearZero = 2.3841858e-7f;   ///< a direction this short (squared) is not normalized

        struct Side
        {
            bool above = false, below = false;
        };

        /// Where a model's batches come from: its optimized geometry, or its skin profile.
        struct Source
        {
            M2Batch* batches = nullptr;
            uint32_t count = 0;
            M2SkinSection* sections = nullptr;
            CShaderEffect** effects = nullptr;
            bool optimized = false;
        };

        /// One model being listed.
        struct Listing
        {
            CM2Scene* scene;
            CM2Model* model;
            const M2Data* data;
            const M2Material* materials;
            Source source;
            Side side;
            bool depthSorted;
            lod::Choice choice;
        };

        /// One batch on its way to an element.
        struct Candidate
        {
            uint32_t index = 0;              ///< its place in the source
            M2Batch* batch = nullptr;        ///< the batch drawn (a level's, or the source's)
            M2SkinSection* section = nullptr;
            M2Batch* sourceBatch = nullptr;  ///< the source's batch it stands for
            M2SkinSection* sourceSection = nullptr;
            CShaderEffect* effect = nullptr;
            uint32_t level = 0;
            Role role = Role::kNone;
            float mix = 1.0f;                ///< the tag's mix: the level's, or the dither fade's
            float fadeAlpha = 1.0f;          ///< the model's own fade the screen door keeps
            float alpha = 0.0f;
            bool transparent = false;
            bool projected = false;
            bool dithered = false;           ///< drawn by its fade twin
            bool resorted = false;           ///< listed twice (a depth-sorted model's transparent batch)
        };

        template <class T>
        T* Items(uint32_t offset)
        {
            return reinterpret_cast<T*>(static_cast<uintptr_t>(offset));
        }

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

        /// The batch's alpha: the model's, times its colour's current alpha when it names one of the model's colours,
        /// times its texture weight when it has textures. `own`: the same without the model's.
        float BatchAlpha(const CM2Model& model, const M2Data& data, const M2Batch& batch, float& own)
        {
            float alpha = model.m_alpha;
            own = 1.0f;
            if (batch.m_colorIndex < data.m_colors.m_count)
            {
                const float color = model.m_colors[batch.m_colorIndex].m_alphaTrack.m_currentValue;
                alpha *= color;
                own *= color;
            }
            if (batch.m_textureCount)
            {
                const uint16_t combo = Items<uint16_t>(data.m_textureWeightCombos.m_offset)[batch.m_textureWeightComboIndex];
                const float weight = model.m_textureWeights[combo].m_currentValue;
                alpha *= weight;
                own *= weight;
            }
            return alpha;
        }

        /// The material whose blend says whether a batch is transparent: the one m_materialLayer places before its own.
        const M2Material& BaseMaterial(const Listing& l, const M2Batch& batch)
        {
            const uint32_t own = batch.m_materialIndex;
            return l.materials[batch.m_materialLayer <= own ? own - batch.m_materialLayer : own];
        }

        /// Whether a depth-sorted model's transparent batch is sorted by its model and listed twice.
        bool Resorted(const Listing& l, const Candidate& c)
        {
            return l.depthSorted && c.transparent && !c.projected && !(l.materials[c.batch->m_materialIndex].m_flags & kMaterialNoDepthSort);
        }

        /// Only the level on screen draws a batch whole during a cross-fade: the entering one from half the fade on.
        bool ActiveLevel(const Candidate& c) { return (c.role == Role::kEnter) == (c.mix >= 0.5f); }

        /// The dither fade and the levels' fades; false when the batch is not drawn.
        bool Fade(const Listing& l, Candidate& c, uint16_t baseBlend, float own)
        {
            const bool unitBlend = bind::g_switches.unitAlphaBlend;
            if (bind::g_switches.ditherFade && c.transparent && !c.projected && baseBlend <= 1 && own >= kOpaqueAlpha &&
                lod::Current().enabled)
            {
                const bool unitFaded = lod::fadesource::UnitFaded(l.model);
                const uint32_t role = static_cast<uint32_t>(c.role);
                if (c.role == Role::kNone)
                {
                    const bool door = lod::fadesource::ScreenDoor(unitFaded, unitBlend);
                    lod::fadesource::NoteDecision(l.model, c.alpha, role, c.mix, door);
                    if (!door)
                    {
                        lod::fadesource::NoteBlended();
                        return true;
                    }
                    if (!lod::fade::Draws(Role::kEnter, c.alpha))
                        return false;
                    CShaderEffect* twin = lod::FadeTwin(c.effect);
                    render::latefog::NoteDitherFade(twin != nullptr);
                    if (twin)
                    {
                        c.effect = twin;
                        c.transparent = false;
                        c.role = Role::kEnter;
                        c.mix = c.alpha;
                        c.alpha = 1.0f;
                        c.dithered = true;
                    }
                    return true;
                }
                if (CShaderEffect* twin = lod::FadeTwin(c.effect))
                {
                    if (unitFaded && unitBlend)
                    {
                        lod::fadesource::NoteDecision(l.model, c.alpha, role, c.mix, false);
                        render::latefog::NoteDitherFade(false);
                        if (!ActiveLevel(c))
                            return false;
                        c.role = Role::kNone;
                        return true;
                    }
                    lod::fadesource::NoteDecision(l.model, c.alpha, role, c.mix, true);
                    if (!lod::fade::DrawsAlpha(c.role, c.mix, c.alpha))
                        return false;
                    render::latefog::NoteDitherFade(true);
                    c.effect = twin;
                    c.transparent = false;
                    c.fadeAlpha = c.alpha;
                    c.alpha = 1.0f;
                    c.dithered = true;
                    return true;
                }
            }
            if (c.role == Role::kNone)
                return true;
            if (!(c.transparent && unitBlend))
                if (CShaderEffect* twin = lod::FadeTwin(c.effect))
                {
                    c.effect = twin;
                    c.dithered = true;
                    return true;
                }
            if (!ActiveLevel(c))
                return false;
            c.role = Role::kNone;
            return true;
        }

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

        /// The batch's element (twice for a depth-sorted model's transparent batch); false when it cannot be added.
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

        /// Batch `i` of the source in pass `pass` of the level choice; false only when an element cannot be added.
        bool ListBatch(const Listing& l, uint32_t pass, uint32_t i)
        {
            CM2Model* model = l.model;
            const M2Data& data = *l.data;
            Candidate c;
            c.index = i;
            c.sourceBatch = c.batch = &l.source.batches[i];
            c.sourceSection = c.section = &l.source.sections[c.batch->m_skinSectionIndex];
            bool decal = false;
            const uint8_t decals = bind::g_switches.projectedDecals;
            if (!l.source.optimized)
            {
                if (!model->m_skinSections[c.batch->m_skinSectionIndex])
                    return true;
                if (format::ProjectedDecal(data, *c.batch))
                {
                    bind::NoteDecal(model->m_shared, model->m_shared->m_fileName, decals);
                    if (!decals)
                        return true;
                    decal = true;
                }
            }
            c.projected = ((c.batch->m_flags & kBatchProjected) || (decal && decals == 2)) && l.scene->m_projectTextureCallback;
            if (c.projected && pass != 0)
                return true;
            if (!c.projected)
            {
                c.level = l.choice.level[pass];
                c.role = l.choice.role[pass];
                if (c.level && l.choice.levels)
                {
                    if (c.level >= lod::kMaxLevels)
                        return true;
                    lod::Level& level = l.choice.levels->level[c.level];
                    const M2SkinProfile* skin = level.Skin();
                    if (i >= skin->m_batches.m_count)
                        return true;
                    c.batch = &Items<M2Batch>(skin->m_batches.m_offset)[i];
                    c.section = &level.sections[c.batch->m_skinSectionIndex];
                }
            }
            if (format::MergedLayer(data, c.batch->m_shader) || bind::HiddenFade(data, c.batch->m_shader))
                return true;
            float own = 1.0f;
            c.alpha = BatchAlpha(*model, data, *c.batch, own);
            if (c.alpha < kMinAlpha) // a NaN alpha is kept, as the client keeps it
                return true;
            c.effect = l.source.effects[i];
            if (!c.effect)
                return true;

            const uint16_t baseBlend = BaseMaterial(l, *c.batch).m_blendMode;
            c.transparent = baseBlend > 1 || !(c.alpha >= kOpaqueAlpha); // a NaN alpha draws as transparent
            c.mix = l.choice.mix;
            if (!Fade(l, c, baseBlend, own))
                return true;
            c.resorted = Resorted(l, c);
            const uint32_t tag = render::drawtag::Tag(c.level, c.role, c.mix, l.choice.mirrored, c.fadeAlpha);
            return AddBatch(l, c, tag);
        }

        /// An element of the model that is neither a batch nor a particle (a ribbon, the draw callback).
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
