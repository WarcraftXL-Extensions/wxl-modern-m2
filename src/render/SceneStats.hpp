// SPDX-License-Identifier: GPL-3.0-or-later
// SceneStats: where the processor time of the world's model scene's CM2Scene::Animate (0x00821A20, our native) goes, part
// by part, on every frame while DrawStats is on, logged once a minute ("model scene"). Nothing listed changes.
//
// The frame profile's "m2 scene" is that function's own time (its AnimateMT, AnimateST and WaitThread calls counted
// apart); its p95 was ten times its p50 in one recorded session (1.86 / 17.10 ms), against 2.38 ms standing: the
// minute's averages cannot tell which part bursts, so the frames past kSlowMs are summed apart and the slowest is kept
// whole. The parts: the levels of detail's frame (lod::BeginFrame: its states and its device buffers
// given back), AnimateMT with the pool's wait, AnimateST, the models' lighting (CM2Model::SetupLighting), the draw list
// (of it CM2Model::IsDrawable, which finishes a model's load, and the levels' choice, which opens and prepares distance
// skins), the particles' list, the instanced runs' grouping, the passes' sorts. A distance skin's open (SFile::OpenEx on
// the main thread) and its preparation are timed one by one.
//
// The time is read with the processor's counter (rdtsc), its rate measured once against QueryPerformanceCounter.

#pragma once

#include <intrin.h>

#include <cstdint>

namespace wxl_modern_m2::render::scenestats
{
    enum Part : uint32_t
    {
        kLevelsFrame,
        kAnimateMT,
        kAnimateST,
        kLighting,
        kList,
        kParticles,
        kRuns,
        kSorts,
        kParts
    };
    enum Inner : uint32_t
    {
        kDrawable,
        kChoice,
        kInners
    };

    struct Frame
    {
        bool on = false;
        uint64_t last = 0;
        uint64_t part[kParts] = {};
        uint64_t inner[kInners] = {};
    };
    inline Frame g_frame;
    inline bool g_on = false;

    /// DrawStats (at start): the scene's parts timed.
    void Configure(bool on);
    /// Microseconds a tick of the processor's counter (0 until Configure measured it).
    double UsPerTick();

    /// The world scene's Animate begins (`world`: the scene is the world's).
    inline void Begin(bool world)
    {
        g_frame = Frame{};
        if (g_on && world) {
            g_frame.on = true;
            g_frame.last = __rdtsc();
        }
    }
    /// The part that just ended.
    inline void Mark(Part p)
    {
        if (!g_frame.on)
            return;
        const uint64_t t = __rdtsc();
        g_frame.part[p] += t - g_frame.last;
        g_frame.last = t;
    }
    inline uint64_t InnerBegin() { return g_frame.on ? __rdtsc() : 0; }
    inline void InnerEnd(Inner i, uint64_t t0)
    {
        if (t0)
            g_frame.inner[i] += __rdtsc() - t0;
    }

    /// The frame's counts and its end: models listed, elements, combinable batches, instanced runs and the batches in them.
    void End(uint32_t models, uint32_t elements, uint32_t combinable, uint32_t runs, uint32_t inRuns);

    /// A distance skin's file opened (its read started) or prepared, timed (`t0` from Tick()).
    inline uint64_t Tick() { return g_on ? __rdtsc() : 0; }
    void NoteSkin(bool prepared, uint64_t t0);
    /// A distance skin's open left to a later frame (LodOpenBudget).
    void NotePutOff();
}
