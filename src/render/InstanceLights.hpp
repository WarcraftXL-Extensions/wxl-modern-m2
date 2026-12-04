// SPDX-License-Identifier: GPL-3.0-or-later
// Instanced doodads and their point lights.
//
// The client draws the batches of models it can combine (CM2Model::IsBatchDoodadCompatible, opaque) in runs: one
// CM2SceneRender::DrawBatchDoodad (0x00820AE0) for every model of a run, its lighting set once from the run's first model
// (SetupLighting: CShaderEffect::SetLocalLighting(m_curLighting), the first element's model's m_currentLighting). A run is
// the elements CM2Scene::Animate gave one key (s_doodadHash: HashDoodadElement 0x0081CC50 and CM2Scene::SortDoodad compare the
// shared model, the batch, the fog, the sun's colours and the model's colours, never the point lights, CM2Lighting +0x84 to
// +0xA4). So every model of a run is lit by the point lights of its first: the map's lights near the others are lost. A
// model at a level of detail combines with the same model's at the same level (render/DrawTag.hpp), so a level's models often
// draw in runs.
//
// MapLightInstances: two elements share a key only when their models are lit by the same point lights as well (the same
// lights, in the same order) and by the same sun and shadow state (SameZone); a run is then lit right for each of its
// models. The log counts each minute the models drawn in runs and those lit by another model's point lights, at the base
// and at a level.

#pragma once

#include "client/Types.hpp"

#include <algorithm>
#include <cstdint>

namespace wxl_modern_m2::render::instancelights
{
    /// Whether two lightings hold the same point lights (count and pointers, in order).
    inline bool SameLights(const client::CM2Lighting* a, const client::CM2Lighting* b)
    {
        if (a == b)
            return true;
        if (!a || !b)
            return false;
        const uint32_t n = std::min(a->m_lightCount, 4u);
        if (n != std::min(b->m_lightCount, 4u))
            return false;
        for (uint32_t i = 0; i < n; ++i)
            if (a->m_lights[i] != b->m_lights[i])
                return false;
        return true;
    }

    /// Whether two lightings give the same sun and shadow state: what a run's single SetupLighting sends from its first
    /// model that the client's key leaves out. CM2Scene::SortDoodad (0x0081E5C0) compares the fog's start, end and colour,
    /// the sun's diffuse and ambient; CShaderEffect::SetLocalLighting (0x00873CA0) also sends the sun's direction and the
    /// interior shadow flag (CM2Lighting 0x8, SetShadowMapGenericInterior), CM2Scene::ComputeElementShaders (0x0081F1D0)
    /// reads 0x10 for the shadow, CM2SceneRender::SetupLighting (0x0081FB10) the fog scale for whether to fog at all.
    inline bool SameZone(const client::CM2Lighting* a, const client::CM2Lighting* b)
    {
        if (a == b)
            return true;
        if (!a || !b)
            return false;
        return a->m_sunDir.x == b->m_sunDir.x && a->m_sunDir.y == b->m_sunDir.y && a->m_sunDir.z == b->m_sunDir.z &&
               (a->m_flags & 0x18u) == (b->m_flags & 0x18u) && (a->m_fogScale > 0.0f) == (b->m_fogScale > 0.0f);
    }

    /// A hash of a lighting's point lights (0 without any), to spread the keys' slots.
    inline uint32_t LightsHash(const client::CM2Lighting* l)
    {
        if (!l)
            return 0;
        uint32_t h = std::min(l->m_lightCount, 4u);
        for (uint32_t i = 0; i < std::min(l->m_lightCount, 4u); ++i)
            h = h * 0x9E3779B1u ^ static_cast<uint32_t>(reinterpret_cast<uintptr_t>(l->m_lights[i]) >> 2);
        return h;
    }

    /// MapLightInstances (followed live).
    inline bool g_on = true;
    inline void Configure(bool on) { g_on = on; }
    inline bool On() { return g_on; }

    /// InstancedRuns (followed live): how CM2Scene::Animate keys the combinable batches. 0: each its own key, no run (its
    /// table read as one slot). 1: the client's table of 251 slots (a key past them takes a slot over and its batches met
    /// later draw alone; a full table is walked whole by every batch). 2: a table of our own that holds every key: the
    /// same runs, and those the client's table had no room for.
    inline int g_runs = 2;
    inline void ConfigureRuns(int mode) { g_runs = mode < 0 ? 0 : mode > 2 ? 2 : mode; }
    inline int Runs() { return g_runs; }

    /// The counting hook on CM2SceneRender::DrawBatchDoodad; the minute's line.
    bool Install();
}
