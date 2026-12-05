// SPDX-License-Identifier: GPL-3.0-or-later
// The AnimateMT phase of the native scene animate over a pool of threads (AnimateThreads). With M2UseThreads on (its
// default), the client's CM2Scene::Animate hands the odd models of its list to its one M2 worker (CM2Cache::BeginThread
// with CM2Scene::AnimateThread), animates the even ones itself, then waits (CM2Cache::WaitThread) before AnimateST,
// SetupLighting and the draw lists. With the pool on, the native scene animate (native/CM2Scene_Animate.cpp) runs the
// whole phase here instead: every model of the list without an attach parent, split between the pool's workers and the
// main thread, all done before Run returns; the client's worker is neither started nor waited for.
//
// Why AnimateMT may run on several threads at once: the client already runs any two models of a list together (its
// split is by place in a list whose order changes every frame), and in Wow.exe 12340 AnimateMT, AnimateMTSimple and
// what they call (the SampleTrack functions, AnimateTextureTransformsMT, AnimateParticlesMT, AnimateAttachmentsMT,
// CParticleEmitter2::HasLiveParticles, the C44Matrix, C3Vector and C4Quaternion maths) allocate nothing and write only
// the model and its attached children (animated by their parent, on its thread), reading the scene and the shared model
// data (tests/AnimateThreadsStockTest.cpp). The one exception is AnimateTextureTransformsMT's function-static pivot
// (CM2Model::s_textureTransformPivot, (0.5, 0.5, 0)), set at its first use without a lock: Install sets it once, before
// any worker runs.

#pragma once

#include "animate/AnimatePool.hpp"

#include <cstdint>

struct ModernM2AnimateSettings;

namespace wxl_modern_m2::animate::threads
{
    /// Starts the pool's workers (AnimateThreads: -1 the physical cores less two, at most 8; 0 none) once the native scene
    /// animate is in (`sceneNative`), after setting the texture transform pivot. Logs what is in; false when the pool was
    /// asked for and could not be had (the client's own M2 worker then animates).
    bool Install(const ModernM2AnimateSettings& settings, bool sceneNative);

    /// True when the pool runs the AnimateMT phase in place of the client's M2 worker.
    bool On();

    /// item(context, i) for every i below `count`, on the pool's workers and the calling thread (the main one), every
    /// item done when it returns; on the calling thread alone for a list too short to be worth waking a worker, or
    /// without the pool.
    void Run(pool::ItemFn item, void* context, uint32_t count);
}
