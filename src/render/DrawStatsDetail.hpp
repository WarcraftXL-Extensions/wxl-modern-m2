// SPDX-License-Identifier: GPL-3.0-or-later
// Declarations shared by the pieces of DrawStats (DrawStats.cpp: the links on the world's draws; DrawStatsParticles.cpp:
// the links on a particle's draw; DrawStatsReport.cpp: the buckets and the minute's lines). Not part of the module's
// interface.

#pragma once

#include "client/Types.hpp"

#include <intrin.h>

#include <cstdint>

namespace wxl_modern_m2::render::drawstats::detail
{
    // Outermost and innermost on each address: every other party's link inside the outer one, none inside the inner one.
    constexpr int kOuter = -1000, kInner = 1000;

    enum Part : uint32_t
    {
        kBatchOuter, kBatchInner, kRunOuter, kRunInner, kEffect, kLightOuter, kLightInner, kMaterial, kTextures, kVertices,
        kShaders, kDeviceOuter, kDeviceInner, kFlush, kRsSync, kParticle, kRibbon,
        kPRender, kPPrep, kPBuffer, kPBuild, kPVertices, kVOuter, kVInner, kTracks, kTracksSimple, kSpin,
        kRenderDraw, kProj, kCallback, kLink, kCtor, kBatchAll, kXTotal, kXQuery, kXDraw, kXDoodads, kParts
    };

    struct Minute
    {
        uint64_t ticks[kParts] = {}, calls[kParts] = {};
        uint64_t pass[4] = {}, passCalls[4] = {};
        uint64_t vertexRows = 0, pixelRows = 0, flushes = 0;
        uint64_t rowsBy[5] = {};   ///< vertex rows a flush: 0, 1-16, 17-64, 65-128, more
        uint64_t particles = 0;    ///< live particles of the emitters rendered (CParticleEmitter2 +0x50)
        uint64_t elements = 0;     ///< the elements CM2SceneRender::Draw went through (its count)
        uint64_t projTris = 0, projBatches = 0;   ///< the world's triangles a projected batch's query gave (World::TriData)
        uint32_t frames = 0;
    };

    extern Minute g_minute;

    extern bool g_on, g_sampling;
    extern uint32_t g_frameNo;
    extern int g_world, g_batch, g_device, g_particleDraw;

    // The slow pass's watch: on the frames not measured part by part, every pass of the world's scene is timed whole
    // and each of its elements by kind (two counter reads an element), the slowest kept by its model; a pass past
    // kSlowPassMs writes its line at once ("model draws: a slow pass"). The frame profile's "m2 draw" reached 2641 ms
    // in one frame with nothing to say where.
    enum Watched : uint32_t { kWBatch, kWRun, kWParticle, kWProjected, kWRibbon, kWCallback, kWatched };
    struct Watch
    {
        uint64_t ticks[kWatched] = {}, worst = 0;
        uint32_t count[kWatched] = {}, worstKind = 0;
        const client::CM2Model* worstModel = nullptr;
        // Inside the elements, by three stamps at the client's own functions' ends: up to SetupTextures' end (the
        // effect, the lighting, the material, the textures: TextureGetGxTex(texture, 1) waits there for a texture not
        // made yet), from there to SetBatchVertices' end (a shared model's buffers made and filled), from there to the
        // device's draw's end (the programs, the bones' rows, Direct3D); each part's slowest.
        uint64_t last = 0, toTextures = 0, toVertices = 0, toDraw = 0, worstTextures = 0, worstVertices = 0, worstDraw = 0;
    };
    extern Watch g_watch;
    extern bool g_watching;

    inline void Stamp(uint64_t& sum, uint64_t& worst)
    {
        const uint64_t now = __rdtsc();
        const uint64_t spent = now - g_watch.last;
        g_watch.last = now;
        sum += spent;
        if (spent > worst)
            worst = spent;
    }

    inline void Watch1(uint32_t kind, const void* render, uint64_t spent)
    {
        g_watch.ticks[kind] += spent;
        ++g_watch.count[kind];
        if (spent > g_watch.worst) {
            g_watch.worst = spent;
            g_watch.worstKind = kind;
            const client::M2Element* element = render ? static_cast<const client::CM2SceneRender*>(render)->m_curElement : nullptr;
            g_watch.worstModel = element ? element->m_model : nullptr;
        }
    }

    inline uint64_t Now() { return __rdtsc(); }
    inline void Add(Part p, uint64_t t)
    {
        g_minute.ticks[p] += t;
        ++g_minute.calls[p];
    }

    /// A pass past kSlowPassMs told at once (DrawStatsReport.cpp).
    void TellSlow(uint32_t pass, uint64_t spent, bool watched);
    /// The minute's lines once a minute has passed (DrawStatsReport.cpp).
    void Tell();
    /// The links on a particle's draw (DrawStatsParticles.cpp): whether all were attached.
    bool AttachParticles();
}
