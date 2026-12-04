// SPDX-License-Identifier: GPL-3.0-or-later
// The occlusion hook of the model draw: one question asked of every model of the world's scene before its batches are
// listed (CM2Scene::Animate, beside the level choice), answered by whoever registers. Nothing here culls by itself: the
// occlusion system (a generic one in wxl-modern-scene, map objects first, then models) plugs in here, and a model it
// calls hidden lists no batch this frame (its animation, particles and level state go on, so it comes back as it was).

#pragma once

#include <cstdint>

namespace wxl_modern_m2::lod
{
    /// What the hook is asked about: a model's bounding sphere, in view space (the camera at the origin, the client's
    /// model-to-view matrix CM2Model::m_matrixF4) and in world space, and the model and its scene for a system that
    /// keeps its own per-object state.
    struct OcclusionQuery
    {
        float viewCentre[3];
        float worldCentre[3];
        float radius;
        const void* model;   ///< the CM2Model
        const void* scene;   ///< the CM2Scene (the world's)
    };

    /// True when the model is hidden this frame. Called on the main thread, once a model a frame.
    using OcclusionFn = bool(__cdecl*)(void* user, const OcclusionQuery& query);

    /// Registers the answer (null: none, every model listed). One at a time; the last registered wins.
    void SetOcclusion(OcclusionFn fn, void* user);

    /// The registered answer for a model (false without one).
    bool Hidden(const OcclusionQuery& query);
    bool HasOcclusion();
}
