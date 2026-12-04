// SPDX-License-Identifier: GPL-3.0-or-later
// The world's model mesh draws counted by kind and pass, and traced.
//
// The newer client's height fog is drawn as one full-screen pass over the scene's depth at the client's second liquid
// pass (CGWorldFrame::OnWorldRender, Wow.exe 0x004F8EA0: CM2Scene::Draw(0), the detail doodads, CM2Scene::Draw(2), then
// liquid pass 1 where the pass runs, the ripples, weather, CM2Scene::Draw(1)). The models' Draw(0) is fogged there by its
// depth; CM2Scene::Draw(1) (0x00823CB0: the scene's m_passElements[1], the batches CM2Scene::Animate lists as
// transparent: a blend over 1, or an alpha under 1) comes after, and its batches keep the client's own fog, the sky's
// ramp. A model at a level of detail or in a cross-fade is no other: its transparent batches are those of its profile (a
// level's batch records are the profile's to the byte, format/Lod.cpp MatchRecords).
//
// The draws are counted each minute by kind (the base, a level, a cross-fade) and pass: without depth, unfogged, unlit;
// the instanced runs' models lit by another model's sun (lod/Draw.cpp). This module gives no fog of its own to any draw
// (the scene's fog contract is not read here).

#pragma once

#include "client/Types.hpp"

#include <cstdint>

namespace wxl_modern_m2::render::latefog
{
    /// FogTrace: at most this many lines (0: off), each case once: a world mesh draw past 30 yards the newer fog's pass
    /// does not fog by its depth (after it, or before it writing no depth with the client's fog off) or unlit, with the
    /// model, its level, pass, blend, material flags, alphas, fog mode, the lighting's fog, sun and flags, its lighting
    /// callback. Another value traces afresh.
    void SetTrace(int lines);

    /// FogTraceModels: comma-separated parts of file names (any case) whose every draw is traced, any pass or distance.
    void SetTraceModels(const char* parts);

    /// An opaque batch faded by its model's alpha taken into Draw(0) screen-door (DitherFade), or left blended (no twin).
    void NoteDitherFade(bool dithered);

    /// What a mesh draw stands for.
    enum class Kind : uint8_t { kBase, kLevel, kFade };

    /// A mesh draw made, counted when of the world's model scene: its kind, the models it drew (a run's), those of them
    /// lit by another model's sun or shadow state.
    void NoteDraw(const client::CM2SceneRender* self, Kind kind, uint32_t models, uint32_t foreignZone);

    /// A world frame began (lod::BeginFrame): the minute's line when due.
    void NoteFrame();
}
