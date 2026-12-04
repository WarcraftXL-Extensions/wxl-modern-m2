// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Scene::Animate: the draw list's models and the elements of their batches.

#include "native/CM2Scene_Animate.hpp"
#include "lod/Config.hpp"
#include "lod/Effects.hpp"
#include "lod/FadeAlpha.hpp"
#include "lod/FadeSource.hpp"
#include "lod/Levels.hpp"
#include "lod/Models.hpp"
#include "bind/Newer.hpp"
#include "format/Newer.hpp"
#include "render/LateFog.hpp"
#include "render/SceneStats.hpp"

#include <cfloat>

namespace wxl_modern_m2::native::detail::scene_animate
{
    int32_t BuildElements(CM2Scene* self, uint32_t& elementIndex, uint32_t& listedModels)
    {
        namespace ss = ::wxl_modern_m2::render::scenestats;
        while (self->m_drawList) {
            CM2Model* model = self->m_drawList;
            self->m_drawList = model->m_drawNext;
            model->m_fFlags &= ~0x10008u;
            model->m_drawPrev = nullptr;
            model->m_drawNext = nullptr;

            const uint64_t drawableSince = ss::InnerBegin();
            const int32_t drawable = stock::CM2Model_IsDrawable(model, nullptr, 0, 0);
            ss::InnerEnd(ss::kDrawable, drawableSince);

            if (!drawable || (model->m_fFlags & 0x4000)) {
                continue;
            }

            listedModels++;

            // Debug (HideModels): a model left out by name lists no batch, as one the client does not draw.
            if (bind::g_switches.hideModels && bind::HiddenModel(model->m_shared->m_fileName)) {
                continue;
            }

            CM2Lighting* lighting = model->m_currentLighting;
            M2Data* data = model->m_shared->m_data;
            int32_t above = lighting->m_flags & 0x20;
            int32_t below = lighting->m_flags & 0x40;

            if (above && below) {
                C3Vector center = [&] { C3Vector wxl_t; C3Vector_ctor(&wxl_t, (data->m_bounds.m_extent.b.x + data->m_bounds.m_extent.t.x) * 0.5f, (data->m_bounds.m_extent.t.y + data->m_bounds.m_extent.b.y) * 0.5f, 0.5f * (data->m_bounds.m_extent.t.z + data->m_bounds.m_extent.b.z)); return wxl_t; }();
                const C44Matrix& matrix = model->m_matrixF4;
                float radius = sqrtf(matrix.a2 * matrix.a2 + matrix.a1 * matrix.a1 + matrix.a0 * matrix.a0) * data->m_bounds.m_radius;
                C3Vector position = [&] { C3Vector wxl_r; stock::op_mul_004C21B0(&wxl_r, center, matrix); return wxl_r; }();
                const C4Plane& plane = lighting->m_liquidPlane;
                float dist = plane.n.y * position.y + plane.n.z * position.z + position.x * plane.n.x + plane.d;

                above = 1;

                if (-radius > dist) {
                    above = 0;
                }

                below = radius >= dist;

                if (!(self->m_cache->m_flags & 2) && above && radius >= dist) {
                    below = self->m_liquidTypeId != 0;
                    above = self->m_liquidTypeId == 0;
                }
            }

            M2ModelOptGeo* optGeo = model->m_optGeo;
            M2SkinProfile* skinData = model->m_shared->m_skinData;
            int32_t optimized = optGeo != nullptr;
            int32_t depthSort = (self->m_cache->m_flags & 1) && !(model->m_flags & 1) && (model->m_fFlags & 0x40);
            uint32_t batchCount = optGeo ? optGeo->m_batchCount : skinData->m_batches.m_count;

            // Its level of detail (lod/Models.hpp): the batches of one level, or of two during a cross-fade, each tagged for
            // the draw (lod/Draw.cpp); the occlusion hook's hidden models list none.
            const uint64_t choiceSince = ss::InnerBegin();
            const lod::Choice choice = lod::Choose(self, model);
            ss::InnerEnd(ss::kChoice, choiceSince);

            for (uint32_t pass = 0; pass < (choice.hidden ? 0u : choice.passes); pass++)
            for (uint32_t i = 0; i < batchCount; i++) {
                M2Batch* batch;
                M2SkinSection* section;
                const uint32_t levelIndex = choice.level[pass];
                render::drawtag::Role role = choice.role[pass];
                const lod::Level* level = levelIndex ? &choice.levels->level[levelIndex] : nullptr;

                if (optimized) {
                    batch = &optGeo->m_batches[i];
                    section = &optGeo->m_skinSections[batch->m_skinSectionIndex];
                } else {
                    batch = &M2Array_M2Batch_operator(&(skinData->m_batches), i);
                    section = &model->m_shared->m_skinSections[batch->m_skinSectionIndex];

                    if (!model->m_skinSections[batch->m_skinSectionIndex]) {
                        continue;
                    }
                }

                const uint32_t baseTriangles = section->m_indexCount / 3u;
                M2Batch* const profileBatch = batch;
                // A newer model's projected decal (Newer.hpp, ProjectedDecal) as ProjectedDecals says: left out, its quad, or
                // projected as the client projects its own batches of flag 0x4 (in a scene that projects; else its quad).
                const bool decal = format::ProjectedDecal(*model->m_shared->m_data, *batch);
                if (decal) {
                    bind::NoteDecal(model->m_shared, model->m_shared->m_fileName, bind::g_switches.projectedDecals);
                    if (bind::g_switches.projectedDecals == 0) {
                        continue;
                    }
                }

                const bool projectedBatch =
                    ((batch->m_flags & 4) || (decal && bind::g_switches.projectedDecals == 2)) && self->m_projectTextureCallback;

                // A projected batch lights the world under it (CM2SceneRender::DrawBatchProj, its region from the profile's
                // section): listed once, from the profile, untagged.
                if (projectedBatch && pass) {
                    continue;
                }

                if (level && !projectedBatch) {
                    // The level's batch i is the profile's (format/Lod.hpp, Match): its own triangles, its section whole (the
                    // parts a split appends to the profile are the profile's alone).
                    if (i >= level->Skin()->m_batches.m_count) {
                        continue;
                    }

                    batch = &M2Array_M2Batch_operator(&(level->Skin()->m_batches), i);
                    section = &level->sections[batch->m_skinSectionIndex];
                }

                if (projectedBatch) {
                    role = render::drawtag::Role::kNone;
                }

                if (format::MergedLayer(*model->m_shared->m_data, batch->m_shader)) {
                    continue;
                }

                if (bind::HiddenFade(*model->m_shared->m_data, batch->m_shader)) {
                    continue;
                }

                float alpha = model->m_alpha;
                float ownAlpha = 1.0f;   // the batch's own (colour and texture weight), without the model's

                if (batch->m_colorIndex < data->m_colors.m_count) {
                    alpha *= model->m_colors[batch->m_colorIndex].m_alphaTrack.m_currentValue;
                    ownAlpha *= model->m_colors[batch->m_colorIndex].m_alphaTrack.m_currentValue;
                }

                if (batch->m_textureCount) {
                    alpha *= model->m_textureWeights[M2Array_unsigned_short_operator(&(data->m_textureWeightCombos), batch->m_textureWeightComboIndex)].m_currentValue;
                    ownAlpha *= model->m_textureWeights[M2Array_unsigned_short_operator(&(data->m_textureWeightCombos), batch->m_textureWeightComboIndex)].m_currentValue;
                }

                if (alpha < 0.000099999997f) {
                    continue;
                }

                M2Material* material = &M2Array_M2Material_operator(&(data->m_materials), batch->m_materialIndex);
                int32_t projected = projectedBatch;
                M2Material* baseMaterial = batch->m_materialLayer ? &M2Array_M2Material_operator(&(data->m_materials), batch->m_materialIndex - batch->m_materialLayer) : material;
                int32_t transparent = baseMaterial->m_blendMode > 1 || alpha < 0.99998999f;
                CShaderEffect* effect = optimized ? model->m_optGeo->m_effects[i] : model->m_shared->m_effects[i];

                if (!effect) {
                    continue;
                }

                // In a cross-fade: our twin of the effect keeps the pixels of its level (lod/Effects.hpp); a batch without one
                // is drawn whole by the entering level from half the fade on, by the leaving one before.
                bool dithered = false;

                // DitherFade: an opaque batch (blend 0 or 1) under 1 by its model's alpha alone (the doodads' fade by size and
                // distance, CMapDoodadDef; a unit's fade) is listed transparent by the client, so drawn in CM2Scene::Draw(1)
                // after wxl-modern-adt's fog passes, which fog by the depth: neither the height fog nor the volumes reach it.
                // Drawn opaque instead, in Draw(0), with our twin keeping the share of its pixels its alpha gives (the cross-
                // fade's screen door, the entering level's role at mix = alpha): it writes its depth and is fogged by the passes.
                float ditherMix = -1.0f;
                // In a cross-fade too (the levels' band, where a model may rest): both screen doors on one threshold, the
                // model's alpha riding in the tag (lod/FadeAlpha.hpp); without it such a model went on blended after the
                // passes until a step took it out of the band.
                float fadeAlpha = 1.0f;

                const uint32_t traceRole = static_cast<uint32_t>(role);
                const float traceAlpha = alpha;
                bool traceScreen = false;
                if (bind::g_switches.ditherFade && transparent && !projectedBatch && baseMaterial->m_blendMode <= 1 &&
                    ownAlpha >= 0.99998999f && lod::Current().enabled) {
                    if (role == render::drawtag::Role::kNone) {
                        // A unit's alpha (an invisibility aura, its fade in/out) is not the doodads' distance fade the
                        // screen door was made for: keep the client's blended pass so it fades as a whole.
                        if (lod::fadesource::ScreenDoor(lod::fadesource::UnitFaded(model), bind::g_switches.unitAlphaBlend)) {
                            traceScreen = true;
                            if (!lod::fade::Draws(render::drawtag::Role::kEnter, alpha)) {
                                continue;   // under the first threshold: no pixel kept
                            }

                            if (lod::FadeTwin(effect)) {
                                ditherMix = alpha;
                                role = render::drawtag::Role::kEnter;
                                transparent = 0;
                                alpha = 1.0f;
                                ::wxl_modern_m2::render::latefog::NoteDitherFade(true);
                            } else {
                                ::wxl_modern_m2::render::latefog::NoteDitherFade(false);
                            }
                        } else {
                            lod::fadesource::NoteBlended();
                            ::wxl_modern_m2::render::latefog::NoteDitherFade(false);
                        }
                    } else if (lod::FadeTwin(effect)) {
                        if (bind::g_switches.unitAlphaBlend && lod::fadesource::UnitFaded(model)) {
                            // A piece of armour sits in a level band while the body does not: its Bayer door, whether
                            // the mix's or the alpha's, is the dots left on a helmet or shoulders.
                            // Draw one level from half the band on, as an effect without a twin is drawn, and leave the
                            // unit's alpha to the client's blend: no screen door on a transparent unit at all.
                            if ((role == render::drawtag::Role::kEnter) != (choice.mix >= 0.5f)) {
                                continue;
                            }
                            role = render::drawtag::Role::kNone;
                            lod::fadesource::NoteBlended();
                            ::wxl_modern_m2::render::latefog::NoteDitherFade(false);
                        } else {
                            if (!lod::fade::DrawsAlpha(role, choice.mix, alpha)) {
                                continue;   // this level keeps no pixel of the model's share
                            }
                            traceScreen = true;

                            fadeAlpha = alpha;
                            transparent = 0;
                            alpha = 1.0f;
                            ::wxl_modern_m2::render::latefog::NoteDitherFade(true);
                        }
                    } else {
                        ::wxl_modern_m2::render::latefog::NoteDitherFade(false);
                    }
                }
                lod::fadesource::NoteDecision(model, traceAlpha, traceRole, choice.mix, traceScreen);

                if (role != render::drawtag::Role::kNone) {
                    // A semi-transparent batch (a faded unit/creature/item, a batch with ownAlpha < 1, or a blended material)
                    // must never get a 4x4 Bayer screen door in a LOD cross-fade: draw the active level whole from the midpoint on.
                    if (!(bind::g_switches.unitAlphaBlend && transparent)) {
                        if (CShaderEffect* twin = lod::FadeTwin(effect)) {
                            effect = twin;
                            dithered = true;
                        }
                    }
                    if (!dithered) {
                        if ((role == render::drawtag::Role::kEnter) != (choice.mix >= 0.5f)) {
                            continue;
                        }
                        role = render::drawtag::Role::kNone;
                    }
                }

                if (choice.levels) {
                    lod::NoteBatch(levelIndex, section->m_indexCount / 3u, baseTriangles, choice.role[pass], dithered);
                }

                M2Element* element = TSGrowableArray_M2Element_New(&(self->m_elements));

                if (!element) {
                    return 0;
                }

                // A batch of a level combines with the same model's at the same level: the level rides in m_index
                // (lod/Track.hpp, LevelIndex), which the client's doodad key reads. A batch of a fade is drawn alone, its
                // role and mix in m_doodadKey (which only the combined batches use).
                const bool fadingBatch = !projected && role != render::drawtag::Role::kNone;
                const uint32_t tag = !fadingBatch ? 0u
                                     : ditherMix >= 0.0f ? render::drawtag::Tag(levelIndex, role, ditherMix, false)
                                                         : render::drawtag::Tag(levelIndex, role, choice.mix, choice.mirrored, fadeAlpha);
                const bool combinable = !projected && stock::CM2Model_IsBatchDoodadCompatible(model, nullptr, batch) && !transparent;

                if (projected) {
                    element->m_type = 1;
                } else if (fadingBatch || !combinable) {
                    element->m_type = 0;
                } else {
                    element->m_type = 2;
                }

                element->m_doodadKey = tag;

                element->m_model = model;
                element->m_flags = 0;

                if (transparent == 1 && above && below && !projected) {
                    element->m_flags = 2;
                }

                if (optimized) {
                    element->m_flags |= 4;
                }

                element->m_alpha = alpha;
                element->m_index = projected ? i : render::drawtag::LevelIndex(i, levelIndex);
                element->m_priorityPlane = batch->m_priorityPlane;
                element->m_batch = batch;
                element->m_skinSection = section;
                element->m_effect = effect;
                stock::CM2Scene_ComputeElementShaders(element);

                // The draw counts (lod/Models.hpp): this batch as listed, and the profile's it stands for (the leaving level
                // of a fade stands for none: the profile alone draws one batch).
                if (choice.levels) {
                    const uint32_t levelInstances = level && !projectedBatch ? level->maxInstances : model->m_shared->m_maxInstances;
                    const bool profileCombinable = !projected && stock::CM2Model_IsBatchDoodadCompatible(model, nullptr, profileBatch) &&
                                                   !transparent;
                    lod::NoteElement(self, *element, combinable && !fadingBatch, levelIndex ? levelInstances : model->m_shared->m_maxInstances,
                                     choice.role[pass] == render::drawtag::Role::kLeave ? nullptr : profileBatch, profileCombinable,
                                     model->m_shared->m_maxInstances);
                } else if (!projected) {
                    lod::NoteElement(self, *element, combinable, model->m_shared->m_maxInstances, profileBatch, combinable,
                                     model->m_shared->m_maxInstances);
                }

                float sortDepth;

                if (transparent < 1) {
                    element->m_depth = model->m_scaleSq;
                    sortDepth = model->m_scaleSq;
                } else if (data->m_flags & 0x10) {
                    C3Vector position = [&] { C3Vector wxl_r; stock::op_mul_004C21B0(&wxl_r, section->m_sortCenterPosition, model->m_boneMatrices[section->m_centerBoneIndex]); return wxl_r; }();
                    element->m_depth = position.z * position.z + position.y * position.y + position.x * position.x;
                    sortDepth = model->m_scaleSq;
                } else {
                    const C44Matrix& bone = model->m_boneMatrices[section->m_centerBoneIndex];
                    float depth;

                    if (batch->m_flags & 3) {
                        C3Vector position = [&] { C3Vector wxl_r; stock::op_mul_004C21B0(&wxl_r, section->m_sortCenterPosition, bone); return wxl_r; }();
                        C3Vector normal = position;
                        float lengthSq = position.x * position.x + position.z * position.z + position.y * position.y;

                        if (lengthSq > 0.00000023841858f) {
                            float inv = 1.0f / sqrtf(lengthSq);
                            normal.x = position.x * inv;
                            normal.y = inv * position.y;
                            normal.z = inv * position.z;
                        }

                        float radius = sqrtf(bone.a2 * bone.a2 + bone.a1 * bone.a1 + bone.a0 * bone.a0) * section->m_sortRadius;

                        if (batch->m_flags & 1) {
                            position.x = position.x - normal.x * radius;
                            position.y = position.y - normal.y * radius;
                            position.z = position.z - normal.z * radius;
                        } else {
                            position.x = normal.x * radius + position.x;
                            position.y = normal.y * radius + position.y;
                            position.z = normal.z * radius + position.z;
                        }

                        depth = position.y * position.y + position.x * position.x + position.z * position.z;

                        if (position.z < 0.0f) {
                            depth = -depth;
                        }
                    } else {
                        C3Vector position = [&] { C3Vector wxl_r; stock::op_mul_004C21B0(&wxl_r, section->m_sortCenterPosition, bone); return wxl_r; }();
                        depth = position.z * position.z + position.y * position.y + position.x * position.x;
                    }

                    element->m_depth = depth;

                    if (!depthSort || projected || (material->m_flags & 0x10)) {
                        sortDepth = element->m_depth;
                    } else {
                        sortDepth = model->m_scaleSq;
                    }
                }

                element->m_sortDepth = sortDepth;

                if (element->m_type == 2) {
                    TSGrowableArray_unsigned_int_New(&(self->m_doodadElements), elementIndex);
                } else if (transparent == 1) {
                    if (projected) {
                        if (!below) {
                            stock::TSGrowableArray_unsigned_int_New(&(self->m_passElements[1]), nullptr, elementIndex);
                        } else {
                            stock::TSGrowableArray_unsigned_int_New(&(self->m_passElements[2]), nullptr, elementIndex);
                        }
                    } else {
                        if (above) {
                            stock::TSGrowableArray_unsigned_int_New(&(self->m_passElements[1]), nullptr, elementIndex);
                        }

                        if (below) {
                            stock::TSGrowableArray_unsigned_int_New(&(self->m_passElements[2]), nullptr, elementIndex);
                        }
                    }
                } else {
                    TSGrowableArray_unsigned_int_New(&(self->m_passElements[transparent]), elementIndex);
                }

                elementIndex++;

                if (depthSort && !projected && transparent >= 1 && !(material->m_flags & 0x10)) {
                    element->m_depth = FLT_MAX;

                    M2Element* copy = TSGrowableArray_M2Element_New(&(self->m_elements));

                    if (!copy) {
                        return 0;
                    }

                    *copy = self->m_elements.m_data[elementIndex - 1];
                    copy->m_flags |= 1;

                    if (above) {
                        stock::TSGrowableArray_unsigned_int_New(&(self->m_passElements[1]), nullptr, elementIndex);
                    }

                    if (below) {
                        stock::TSGrowableArray_unsigned_int_New(&(self->m_passElements[2]), nullptr, elementIndex);
                    }

                    elementIndex++;
                }
            }

            for (uint32_t i = 0; i < data->m_ribbons.m_count; i++) {
                if (stock::CRibbonEmitter_IsDead(model->m_ribbonEmitters[i], nullptr)) {
                    continue;
                }

                float alpha = model->m_effectiveAlpha;
                M2Ribbon* ribbon = &M2Array_M2Ribbon_operator(&(data->m_ribbons), i);

                if (ribbon->m_alphaTrack.m_sequenceTimes.m_count) {
                    alpha *= model->m_ribbons[i].m_alphaTrack.m_currentValue;
                }

                M2Material* material = &M2Array_M2Material_operator(&(data->m_materials), M2Array_unsigned_short_operator(&(ribbon->m_materialIndices), 0));
                M2Element* element = TSGrowableArray_M2Element_New(&(self->m_elements));

                if (!element) {
                    continue;
                }

                element->m_alpha = alpha;
                element->m_index = i;
                element->m_type = 3;
                element->m_model = model;
                element->m_flags = 0;
                element->m_priorityPlane = ribbon->m_priorityPlane;
                element->m_sortDepth = model->m_scaleSq;
                element->m_effect = nullptr;
                element->m_depth = model->m_scaleSq;
                element->m_vertexPermute = 0xFFFFFFFF;
                element->m_pixelPermute = 0xFFFFFFFF;
                element->m_shadowValue = 0;

                if (material->m_blendMode > 1 || alpha < 0.99998999f) {
                    if (above) {
                        TSGrowableArray_unsigned_int_New(&(self->m_passElements[1]), elementIndex);
                    } else {
                        TSGrowableArray_unsigned_int_New(&(self->m_passElements[2]), elementIndex);
                    }
                } else {
                    TSGrowableArray_unsigned_int_New(&(self->m_passElements[0]), elementIndex);
                }

                elementIndex++;
            }

            if (model->m_drawCallback) {
                M2Element* element = TSGrowableArray_M2Element_New(&(self->m_elements));

                if (element) {
                    element->m_type = 5;
                    element->m_alpha = 1.0f;
                    element->m_model = model;
                    element->m_flags = 0;
                    element->m_index = 0;
                    element->m_priorityPlane = 0;
                    element->m_sortDepth = model->m_scaleSq;
                    element->m_effect = nullptr;
                    element->m_depth = model->m_scaleSq;
                    element->m_vertexPermute = 0xFFFFFFFF;
                    element->m_pixelPermute = 0xFFFFFFFF;
                    element->m_shadowValue = 0;

                    if (model->m_fFlags & 0x20) {
                        TSGrowableArray_unsigned_int_New(&(self->m_passElements[0]), elementIndex);
                    } else if (above) {
                        TSGrowableArray_unsigned_int_New(&(self->m_passElements[1]), elementIndex);
                    } else {
                        TSGrowableArray_unsigned_int_New(&(self->m_passElements[2]), elementIndex);
                    }

                    elementIndex++;
                }
            }
        }

        return 1;
    }
}
