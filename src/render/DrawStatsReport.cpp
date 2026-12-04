// SPDX-License-Identifier: GPL-3.0-or-later
// The world's model draws timed part by part one frame in eight (render/DrawStats.hpp): the buckets and the minute's lines.

#include "render/DrawStatsDetail.hpp"

#include "render/SceneStats.hpp"

#include "wxl/Log.hpp"

#include <windows.h>

#include <cstdint>

namespace wxl_modern_m2::render::drawstats::detail
{
    Minute g_minute;
    bool g_on = false, g_sampling = false;
    uint32_t g_frameNo = 0;
    int g_world = 0, g_batch = 0, g_device = 0, g_particleDraw = 0;
    Watch g_watch;
    bool g_watching = false;

    namespace
    {
        /// Some six times a pass's usual 1.5 to 2.2 ms (chosen by measurement: 25 ms at first let only the world's entry
        /// pass, while the frame profile's "m2 draw" reached 14 to 21 ms in the minutes after).
        constexpr double kSlowPassMs = 12.0;
        /// Lines a minute at most.
        constexpr uint32_t kSlowLines = 12;
        uint32_t g_slowTold = 0;
        uint64_t g_since = 0, g_tscSince = 0;
        LARGE_INTEGER g_qpcSince{};
    }

    /// A pass past kSlowPassMs told at once: its elements by kind and the slowest's model (a measured frame has its
    /// parts in the minute's lines instead).
    void TellSlow(uint32_t pass, uint64_t spent, bool watched)
    {
        const double usPerTick = scenestats::UsPerTick();
        if (!usPerTick || static_cast<double>(spent) * usPerTick < kSlowPassMs * 1000.0 || g_slowTold >= kSlowLines)
            return;
        ++g_slowTold;
        const auto ms = [&](uint64_t ticks) { return static_cast<double>(ticks) * usPerTick / 1000.0; };
        if (!watched) {
            wxl::Log::Info("model draws: a slow pass: CM2Scene::Draw({}) of the world's scene took {:.1f} ms in a frame measured part "
                           "by part (its parts are in the minute's lines)", pass, ms(spent));
            return;
        }
        static const char* const kKinds[kWatched] = {"batch", "instanced run", "particle draw", "projected batch", "ribbon", "callback"};
        const Watch& w = g_watch;
        uint64_t known = 0;
        for (uint64_t t : w.ticks)
            known += t;
        const client::CM2Shared* shared = w.worstModel ? w.worstModel->m_shared : nullptr;
        wxl::Log::Info("model draws: a slow pass: CM2Scene::Draw({}) of the world's scene took {:.1f} ms: {} batches {:.1f} ms, {} "
                       "instanced runs {:.1f}, {} particle draws {:.1f}, {} projected batches {:.1f}, {} ribbons {:.1f}, {} callbacks "
                       "{:.1f}, the rest (the scene's own, its sorting, the links) {:.1f}; its slowest element: a {} of {}, {:.1f} ms",
                       pass, ms(spent), w.count[kWBatch], ms(w.ticks[kWBatch]), w.count[kWRun], ms(w.ticks[kWRun]), w.count[kWParticle],
                       ms(w.ticks[kWParticle]), w.count[kWProjected], ms(w.ticks[kWProjected]), w.count[kWRibbon], ms(w.ticks[kWRibbon]),
                       w.count[kWCallback], ms(w.ticks[kWCallback]), ms(spent > known ? spent - known : 0), kKinds[w.worstKind],
                       shared ? shared->m_fileName : "(no model)", ms(w.worst));
        wxl::Log::Info("model draws: a slow pass, inside its elements: up to the end of SetupTextures (effect, lighting, material, "
                       "textures: a texture not made yet is waited for there) {:.1f} ms, the slowest {:.1f}; then to the end of "
                       "SetBatchVertices (a model's buffers made and filled) {:.1f} ms, the slowest {:.1f}; then to the end of the "
                       "device's draw (programs, bones, Direct3D) {:.1f} ms, the slowest {:.1f}",
                       ms(w.toTextures), ms(w.worstTextures), ms(w.toVertices), ms(w.worstVertices), ms(w.toDraw), ms(w.worstDraw));
    }

    void Tell()
    {
        const uint64_t now = GetTickCount64();
        LARGE_INTEGER qpc, hz;
        QueryPerformanceCounter(&qpc);
        QueryPerformanceFrequency(&hz);
        const uint64_t tsc = Now();
        if (!g_since) {
            g_since = now, g_qpcSince = qpc, g_tscSince = tsc;
            return;
        }
        if (now - g_since < 60000)
            return;
        const double seconds = static_cast<double>(qpc.QuadPart - g_qpcSince.QuadPart) / static_cast<double>(hz.QuadPart);
        const double usPerTick = tsc > g_tscSince ? seconds * 1.0e6 / static_cast<double>(tsc - g_tscSince) : 0.0;
        g_since = now, g_qpcSince = qpc, g_tscSince = tsc;
        const Minute m = g_minute;
        g_minute = {};
        g_slowTold = 0;
        if (!m.frames || !usPerTick)
            return;
        const double f = m.frames;
        const auto msFrame = [&](uint64_t ticks) { return static_cast<double>(ticks) * usPerTick / 1000.0 / f; };
        const uint64_t draws = m.calls[kBatchOuter] + m.calls[kRunOuter];
        const auto us = [&](Part p) { return draws ? static_cast<double>(m.ticks[p]) * usPerTick / static_cast<double>(draws) : 0.0; };
        const uint64_t clientTicks = m.ticks[kBatchInner] + m.ticks[kRunInner];
        const uint64_t named = m.ticks[kEffect] + m.ticks[kLightOuter] + m.ticks[kMaterial] + m.ticks[kTextures] + m.ticks[kVertices] +
                               m.ticks[kShaders] + m.ticks[kDeviceOuter];
        const double perDraw = draws ? 1.0 / static_cast<double>(draws) : 0.0;
        const double flushes = m.flushes ? static_cast<double>(m.flushes) : 1.0;
        wxl::Log::Info(
            "model draws (the last minute, {} frames measured, one in eight; a frame, the world's model scene): passes 0 / 1 / 2 "
            "{:.3f} / {:.3f} / {:.3f} ms; {:.1f} batch draws and {:.1f} instanced runs a frame, {:.3f} ms for them; particles "
            "{:.1f} calls {:.3f} ms, ribbons {:.1f} calls {:.3f} ms; the rest of the passes (sorting, the scene's own) {:.3f} ms",
            m.frames, msFrame(m.pass[0]), msFrame(m.pass[1]), msFrame(m.pass[2]), m.calls[kBatchOuter] / f, m.calls[kRunOuter] / f,
            msFrame(m.ticks[kBatchOuter] + m.ticks[kRunOuter]), m.calls[kParticle] / f, msFrame(m.ticks[kParticle]),
            m.calls[kRibbon] / f, msFrame(m.ticks[kRibbon]),
            msFrame(m.pass[0] + m.pass[1] + m.pass[2] + m.pass[3] - m.ticks[kBatchOuter] - m.ticks[kRunOuter] - m.ticks[kParticle] -
                    m.ticks[kRibbon]));
        wxl::Log::Info(
            "model draws, a draw (batch or run) in microseconds: {:.2f} in all; every extension's links outside the client's "
            "DrawBatch and DrawBatchDoodad {:.2f}; the client's {:.2f}: its effect {:.2f}, its lighting {:.2f} (of it the "
            "links on SetupLighting, LateFog's and others', {:.2f}), material {:.2f}, textures {:.2f}, vertices {:.2f}, programs "
            "{:.2f}, the device's draw {:.2f} (of it the links on it {:.2f}; its constants' flush {:.2f}, its render states "
            "{:.2f}, the rest and Direct3D {:.2f}), the bones' rows and the rest of the function {:.2f}",
            us(kBatchOuter) + us(kRunOuter), us(kBatchOuter) + us(kRunOuter) - static_cast<double>(clientTicks) * usPerTick * perDraw,
            static_cast<double>(clientTicks) * usPerTick * perDraw, us(kEffect), us(kLightOuter), us(kLightOuter) - us(kLightInner),
            us(kMaterial), us(kTextures), us(kVertices), us(kShaders), us(kDeviceOuter), us(kDeviceOuter) - us(kDeviceInner),
            us(kFlush), us(kRsSync), us(kDeviceInner) - us(kFlush) - us(kRsSync),
            (static_cast<double>(clientTicks) - static_cast<double>(named)) * usPerTick * perDraw);
        wxl::Log::Info(
            "model draws, the device's constants: {:.1f} vertex rows and {:.1f} pixel rows sent a draw (the dirty range, first to "
            "last row changed); draws sending 0 / 1-16 / 17-64 / 65-128 / more vertex rows: {:.0f}% / {:.0f}% / {:.0f}% / {:.0f}% / "
            "{:.0f}% (DrawStats; the measure's own links on every frame, measured at 0.1 to 0.3 ms)",
            m.vertexRows / flushes, m.pixelRows / flushes, 100.0 * m.rowsBy[0] / flushes, 100.0 * m.rowsBy[1] / flushes,
            100.0 * m.rowsBy[2] / flushes, 100.0 * m.rowsBy[3] / flushes, 100.0 * m.rowsBy[4] / flushes);
        const double emitters = m.calls[kParticle] ? static_cast<double>(m.calls[kParticle]) : 1.0;
        const auto usEmitter = [&](Part p) { return static_cast<double>(m.ticks[p]) * usPerTick / emitters; };
        wxl::Log::Info(
            "model draws, particles: {:.1f} emitters drawn and {:.0f} live particles a frame ({:.1f} an emitter); an emitter's draw "
            "{:.2f} us: its render {:.2f} (its prep {:.2f}, its vertex buffer {:.2f}, its vertices built {:.2f} ({:.3f} us a "
            "particle), their draw {:.2f}), the rest (its states, lighting, billboard, the extensions' links) {:.2f}",
            m.calls[kParticle] / f, m.particles / f, m.particles / emitters, usEmitter(kParticle), usEmitter(kPRender),
            usEmitter(kPPrep), usEmitter(kPBuffer), usEmitter(kPBuild),
            m.particles ? static_cast<double>(m.ticks[kPBuild]) * usPerTick / static_cast<double>(m.particles) : 0.0,
            usEmitter(kPVertices), usEmitter(kParticle) - usEmitter(kPRender));
        {
            const double el = m.elements ? static_cast<double>(m.elements) : 1.0;
            const double renderMs = msFrame(m.ticks[kRenderDraw]);
            wxl::Log::Info(
                "model draws, the rest of the passes: CM2SceneRender::Draw {:.3f} ms a frame over {:.0f} elements ({:.2f} us an "
                "element); its scene render made {:.3f} ms ({:.1f} times); projected batches {:.1f} calls {:.3f} ms; callbacks {:.1f} "
                "calls {:.3f} ms; the shared models' update list {:.3f} ms; the links on DrawBatch outside ours (the frame profile's "
                "among them) {:.3f} ms; the elements' loop and the rest {:.3f} ms",
                renderMs, m.elements / f, m.elements ? static_cast<double>(m.ticks[kRenderDraw]) * usPerTick / el : 0.0, msFrame(m.ticks[kCtor]),
                m.calls[kCtor] / f, m.calls[kProj] / f, msFrame(m.ticks[kProj]), m.calls[kCallback] / f, msFrame(m.ticks[kCallback]),
                msFrame(m.ticks[kLink]), msFrame(m.ticks[kBatchAll] > m.ticks[kBatchOuter] ? m.ticks[kBatchAll] - m.ticks[kBatchOuter] : 0),
                msFrame(m.ticks[kRenderDraw]) - msFrame(m.ticks[kBatchAll] + m.ticks[kRunOuter] + m.ticks[kParticle] + m.ticks[kRibbon] +
                                                        m.ticks[kProj] + m.ticks[kCallback] + m.ticks[kLink]));
        }
        if (m.calls[kProj]) {
            const double calls = static_cast<double>(m.calls[kProj]);
            const auto usProj = [&](Part p) { return static_cast<double>(m.ticks[p]) * usPerTick / calls; };
            const double rest = usProj(kXTotal) - usProj(kXQuery) - usProj(kXDraw) - usProj(kXDoodads);
            wxl::Log::Info(
                "model draws, projected batches: {:.1f} a frame, {:.1f} us each: its projection pass {:.1f} (the world's triangles "
                "queried in its box {:.1f}, {:.0f} triangles in {:.1f} batches; their draws {:.1f} in {:.1f} calls; the doodads "
                "redrawn {:.1f} in {:.1f} calls; the triangles' vertices and indices built and the rest {:.1f}), the rest of the "
                "batch (its setup) {:.1f}",
                calls / f, usProj(kProj), usProj(kXTotal), usProj(kXQuery), static_cast<double>(m.projTris) / 3.0 / calls,
                static_cast<double>(m.projBatches) / calls, usProj(kXDraw), m.calls[kXDraw] / calls, usProj(kXDoodads),
                m.calls[kXDoodads] / calls, rest, usProj(kProj) - usProj(kXTotal));
        }
        const auto usCall = [&](Part p) { return m.calls[p] ? static_cast<double>(m.ticks[p]) * usPerTick / static_cast<double>(m.calls[p]) : 0.0; };
        wxl::Log::Info(
            "model draws, a particle's quad (BuildVertex, {:.0f} calls a frame): {:.3f} us (the links on it {:.3f}; the client's {:.3f}: "
            "its tracks {:.3f} ({:.0f} calls a frame, the simple ones {:.3f}, {:.0f} calls), its spin {:.3f}, the rest (its billboard, the "
            "vertices written) {:.3f}); vertices built in ordinary memory: ParticleScratch",
            m.calls[kVOuter] / f, usCall(kVOuter), usCall(kVOuter) - usCall(kVInner), usCall(kVInner), usCall(kTracks), m.calls[kTracks] / f,
            usCall(kTracksSimple), m.calls[kTracksSimple] / f, usCall(kSpin),
            m.calls[kVInner] ? (static_cast<double>(m.ticks[kVInner]) - static_cast<double>(m.ticks[kTracks] + m.ticks[kTracksSimple] + m.ticks[kSpin])) *
                                   usPerTick / static_cast<double>(m.calls[kVInner])
                             : 0.0);
    }
}
