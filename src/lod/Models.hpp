// SPDX-License-Identifier: GPL-3.0-or-later
// The level each model of the world's scene draws at this frame, its cross-fades, and the tag its batches carry to the
// draw (M2Element::m_doodadKey, which only the batches combined into one draw use, and those of a level never are).

#pragma once

#include "client/Types.hpp"
#include "lod/Fade.hpp"
#include "lod/Track.hpp"
#include "render/DrawTag.hpp"

#include <cstdint>

namespace wxl_modern_m2::bind
{
    struct LodLevels;
}

namespace wxl_modern_m2::lod
{
    /// What a model lists this frame: its batches at one level, or at two during a cross-fade (the level coming in, then
    /// the one going out), or nothing (hidden by the occlusion hook).
    struct Choice
    {
        bind::LodLevels* levels = nullptr;   ///< null: the client's draw, untouched
        uint32_t passes = 1;
        uint32_t level[2] = {};
        render::drawtag::Role role[2] = {};
        float mix = 1.0f;
        bool mirrored = false;
        bool hidden = false;
    };

    /// Once a CM2Scene::Animate of the world's scene, before its models: the frame's timers (fades, idle levels) and the
    /// periodic summary.
    void BeginFrame(client::CM2Scene* scene);

    /// The choice for a model about to list its batches (the base for every model outside the world's scene, with
    /// geometry made per model, or without distance skins).
    Choice Choose(client::CM2Scene* scene, client::CM2Model* model);

    /// The bone flags whose particle emitters the model does not draw at its levels (LDV1): `lo` at the level shown (the
    /// finer of two), `hi` at the coarser one, whose share of the pixels is `mix` (0 outside a fade). An emitter on a bone
    /// of flags f is drawn at the alpha share Share(f): 1 - mix for `lo` keeping it, mix for `hi` keeping it.
    struct Particles
    {
        uint32_t lo = 0, hi = 0;
        float mix = 0.0f;
        bool Any() const { return (lo | hi) != 0; }
        float Share(uint32_t flags) const { return (flags & lo ? 0.0f : 1.0f - mix) + (flags & hi ? 0.0f : mix); }
    };
    Particles ParticleLevels(client::CM2Scene* scene, const client::CM2Model* model);

    /// A batch listed: its triangles and those of the profile's same section (the triangles the base would draw), and
    /// whether a fade dithers it or draws it whole.
    void NoteBatch(uint32_t level, uint32_t triangles, uint32_t baseTriangles, render::drawtag::Role role, bool dithered);

    /// A mesh batch the world's scene lists, for the draw counts (one frame in eight): the element as listed, whether it can
    /// combine with others, the instances its skin holds; and the profile's batch it stands for, with its instances,
    /// when it stands for one (not the leaving level of a fade, which the profile alone would not draw).
    void NoteElement(client::CM2Scene* scene, const client::M2Element& element, bool combinable, uint32_t maxInstances,
                     client::M2Batch* profileBatch, bool profileCombinable, uint32_t profileMaxInstances);

    /// The groups the client made this frame (CM2Scene::Animate's doodad pass): the heads of `indices` and their counts.
    void NoteGroups(client::CM2Scene* scene, const client::M2Element* elements, const uint32_t* indices, uint32_t count);

    /// Device draws the model draw made for the world's scene (DrawBatch: one; DrawBatchDoodad: one an instanced run).
    void NoteDrawn(const client::CM2Scene* scene, uint32_t draws, uint32_t level);

    /// The summary: models by level, fades, triangles, draws and groups, the level path's time.
    void Summary();
}
