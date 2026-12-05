// SPDX-License-Identifier: GPL-3.0-or-later
// A model's batch in the native CM2Scene_Animate's draw list (CM2Scene_AnimateDrawInternal.hpp): the source's batch or
// its level's, the cases that leave it out, its alpha and whether it is transparent, the dither fade and the levels'
// fades, then its element added (CM2Scene_AnimateDrawElement.cpp).

#include "native/CM2Scene_AnimateDrawInternal.hpp"

#include "bind/Newer.hpp"
#include "format/Newer.hpp"
#include "lod/Config.hpp"
#include "lod/Effects.hpp"
#include "lod/Fade.hpp"
#include "lod/FadeAlpha.hpp"
#include "lod/FadeSource.hpp"
#include "lod/Levels.hpp"
#include "render/DrawTag.hpp"
#include "render/LateFog.hpp"

#include <cstdint>

namespace wxl_modern_m2::native::scene::detail
{
    namespace
    {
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
    }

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
}
