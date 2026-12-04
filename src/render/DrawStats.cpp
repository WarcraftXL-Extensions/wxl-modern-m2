// SPDX-License-Identifier: GPL-3.0-or-later
// The world's model draws timed part by part one frame in eight (render/DrawStats.hpp).

#include "render/DrawStats.hpp"

#include "gen/Types.gen.hpp"
#include "render/SceneStats.hpp"

#include "wxl/Hook.hpp"
#include "wxl/Log.hpp"

#include <windows.h>
#include <intrin.h>

#include <algorithm>
#include <climits>
#include <cstdint>

namespace wxl_modern_m2::render::drawstats
{
    namespace
    {
        // The world scene's model scene (CWorldScene::s_m2Scene), as occlusion/Doodads.cpp reads it.
        constexpr uintptr_t kWorldModelScene = 0x00CD754C;
        // CGxDevice's dirty ranges of the shader constants (IShaderConstantsFlush 0x006A9FE0 sends [min, max] and resets them).
        constexpr uintptr_t kVertexMin = 0x00C5FFEC, kVertexMax = 0x00C5FFE8, kPixelMin = 0x00C5EFE4, kPixelMax = 0x00C5EFE0;
        constexpr uintptr_t kIShaderConstantsFlush = 0x006A9FE0, kIRsSync = 0x00685B50;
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
        } g_minute;

        bool g_on = false, g_sampling = false;
        uint32_t g_frameNo = 0;
        int g_world = 0, g_batch = 0, g_device = 0, g_particleDraw = 0;

        // The slow pass's watch: on the frames not measured part by part, every pass of the world's scene is timed whole
        // and each of its elements by kind (two counter reads an element), the slowest kept by its model; a pass past
        // kSlowPassMs writes its line at once ("model draws: a slow pass"). The frame profile's "m2 draw" reached 2641 ms
        // in one frame with nothing to say where.
        /// Some six times a pass's usual 1.5 to 2.2 ms (chosen by measurement: 25 ms at first let only the world's entry
        /// pass, while the frame profile's "m2 draw" reached 14 to 21 ms in the minutes after).
        constexpr double kSlowPassMs = 12.0;
        /// Lines a minute at most.
        constexpr uint32_t kSlowLines = 12;
        enum Watched : uint32_t { kWBatch, kWRun, kWParticle, kWProjected, kWRibbon, kWCallback, kWatched };
        struct Watch
        {
            uint64_t ticks[kWatched] = {}, worst = 0;
            uint32_t count[kWatched] = {}, worstKind = 0;
            const gen::CM2Model* worstModel = nullptr;
            // Inside the elements, by three stamps at the client's own functions' ends: up to SetupTextures' end (the
            // effect, the lighting, the material, the textures: TextureGetGxTex(texture, 1) waits there for a texture not
            // made yet), from there to SetBatchVertices' end (a shared model's buffers made and filled), from there to the
            // device's draw's end (the programs, the bones' rows, Direct3D); each part's slowest.
            uint64_t last = 0, toTextures = 0, toVertices = 0, toDraw = 0, worstTextures = 0, worstVertices = 0, worstDraw = 0;
        } g_watch;
        bool g_watching = false;
        uint32_t g_slowTold = 0;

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
                const gen::M2Element* element = render ? static_cast<const gen::CM2SceneRender*>(render)->m_curElement : nullptr;
                g_watch.worstModel = element ? element->m_model : nullptr;
            }
        }
        // CParticleEmitter2's render (thiscall): its whole, its prep, its vertex buffer (CGxDevice::BufStream), its vertices
        // built (the per-particle loop), their draw.
        constexpr uintptr_t kRenderParticles = 0x0097E730, kRenderPrep = 0x0097A390, kBufStream = 0x00684850,
                            kBuildVertices = 0x0097E580, kRenderVertices = 0x0097A580;
        constexpr uintptr_t kLiveCount = 0x50;
        // A particle's quad (thiscall): BuildVertex, its tracks (InterpolateAllTracks, InterpolateAllTracksSimple) and spin.
        constexpr uintptr_t kBuildVertex = 0x0097BE80, kInterpolateAll = 0x00979E90, kInterpolateSimple = 0x00979D60,
                            kComputeSpin = 0x0097A130;
        uint64_t g_since = 0, g_tscSince = 0;
        LARGE_INTEGER g_qpcSince{};

        inline uint64_t Now() { return __rdtsc(); }
        inline void Add(Part p, uint64_t t)
        {
            g_minute.ticks[p] += t;
            ++g_minute.calls[p];
        }

        // --- the links ---------------------------------------------------------------------------------------------

        using SceneDrawFn = void(__fastcall*)(void*, void*, uint32_t);
        using ThisFn = void(__fastcall*)(void*, void*);
        using RunFn = void(__fastcall*)(void*, void*, void*, uint32_t*);
        using VerticesFn = void(__fastcall*)(void*, void*, int32_t);
        using ShadersFn = void(__cdecl*)(uint32_t, uint32_t);
        using DeviceDrawFn = void(__fastcall*)(void*, void*, void*, int32_t);
        using RsSyncFn = void(__fastcall*)(void*, void*, int32_t);
        using ParticleFn = uint32_t(__fastcall*)(void*, void*, uint32_t, void*, uint32_t*, uint32_t);
        using OneArgFn = void(__fastcall*)(void*, void*, void*);

        wxl::Hook<SceneDrawFn> g_sceneDraw;
        wxl::Hook<ThisFn> g_batchOuter, g_batchInner, g_effect, g_lightOuter, g_lightInner, g_material, g_textures, g_flush, g_ribbon;
        wxl::Hook<RunFn> g_runOuter, g_runInner;
        wxl::Hook<VerticesFn> g_vertices;
        wxl::Hook<ShadersFn> g_shaders;
        wxl::Hook<DeviceDrawFn> g_deviceOuter, g_deviceInner;
        wxl::Hook<RsSyncFn> g_rsSync;
        wxl::Hook<ParticleFn> g_particle;
        using Two = uint32_t(__fastcall*)(void*, void*, void*, void*);
        using Three = uint32_t(__fastcall*)(void*, void*, void*, uint32_t, void*);
        using BufFn = void*(__fastcall*)(void*, void*, uint32_t, uint32_t, uint32_t);
        using Four = uint32_t(__fastcall*)(void*, void*, void*, uint32_t, uint32_t, uint32_t);
        wxl::Hook<Two> g_pRender, g_pPrep;
        wxl::Hook<BufFn> g_pBuffer;
        wxl::Hook<Three> g_pBuild;
        wxl::Hook<Four> g_pVertices;
        using VertexFn = int32_t(__fastcall*)(void*, void*, const void*, void*);
        using TracksFn = void(__fastcall*)(void*, void*, const void*, void*, void*, void*, void*);
        using SpinFn = void(__fastcall*)(void*, void*, const void*, float*, float*);
        wxl::Hook<VertexFn> g_vOuter, g_vInner;
        wxl::Hook<TracksFn> g_tracks, g_tracksSimple;
        wxl::Hook<SpinFn> g_spin;
        // The rest of the passes: CM2SceneRender's constructor (0x0081F330: six effects by name), its Draw (0x00823130: the
        // elements' loop), its projected batches (DrawBatchProj 0x00820720) and callbacks (DrawCallback 0x008230D0), the
        // shared models' update list (CM2Cache::LinkToSharedUpdateList 0x0081C840, once an element), and every link on
        // DrawBatch outside ours (an outermost of all, at the lowest priority: the frame profile's audits among them).
        constexpr uintptr_t kRenderCtor = 0x0081F330, kRenderDrawFn = 0x00823130, kDrawBatchProj = 0x00820720, kDrawCallback = 0x008230D0,
                            kLinkShared = 0x0081C840;
        constexpr uintptr_t kDrawBatch = 0x008203B0;
        constexpr int kOutermost = INT_MIN + 16;
        using RenderDrawFn = void(__fastcall*)(void*, void*, uint32_t, void*, uint32_t*, uint32_t);
        using CtorFn = void*(__fastcall*)(void*, void*, void*);
        wxl::Hook<RenderDrawFn> g_renderDraw;
        wxl::Hook<CtorFn> g_ctor;
        wxl::Hook<ThisFn> g_proj, g_callback, g_batchAll;
        wxl::Hook<OneArgFn> g_link;

        int32_t __fastcall VOuter(void* self, void* edx, const void* particle, void* vertex)
        {
            if (!g_particleDraw)
                return g_vOuter(self, edx, particle, vertex);
            const uint64_t t = Now();
            const int32_t r = g_vOuter(self, edx, particle, vertex);
            Add(kVOuter, Now() - t);
            return r;
        }
        int32_t __fastcall VInner(void* self, void* edx, const void* particle, void* vertex)
        {
            if (!g_particleDraw)
                return g_vInner(self, edx, particle, vertex);
            const uint64_t t = Now();
            const int32_t r = g_vInner(self, edx, particle, vertex);
            Add(kVInner, Now() - t);
            return r;
        }
        void __fastcall Tracks(void* self, void* edx, const void* p, void* a, void* b, void* c, void* d)
        {
            if (!g_particleDraw)
                return g_tracks(self, edx, p, a, b, c, d);
            const uint64_t t = Now();
            g_tracks(self, edx, p, a, b, c, d);
            Add(kTracks, Now() - t);
        }
        void __fastcall TracksSimple(void* self, void* edx, const void* p, void* a, void* b, void* c, void* d)
        {
            if (!g_particleDraw)
                return g_tracksSimple(self, edx, p, a, b, c, d);
            const uint64_t t = Now();
            g_tracksSimple(self, edx, p, a, b, c, d);
            Add(kTracksSimple, Now() - t);
        }
        void __fastcall Spin(void* self, void* edx, const void* p, float* a, float* b)
        {
            if (!g_particleDraw)
                return g_spin(self, edx, p, a, b);
            const uint64_t t = Now();
            g_spin(self, edx, p, a, b);
            Add(kSpin, Now() - t);
        }

        uint32_t __fastcall PRender(void* self, void* edx, void* a, void* b)
        {
            if (!g_particleDraw)
                return g_pRender(self, edx, a, b);
            g_minute.particles += self ? *reinterpret_cast<const uint32_t*>(static_cast<const uint8_t*>(self) + kLiveCount) : 0;
            const uint64_t t = Now();
            const uint32_t r = g_pRender(self, edx, a, b);
            Add(kPRender, Now() - t);
            return r;
        }
        uint32_t __fastcall PPrep(void* self, void* edx, void* a, void* b)
        {
            if (!g_particleDraw)
                return g_pPrep(self, edx, a, b);
            const uint64_t t = Now();
            const uint32_t r = g_pPrep(self, edx, a, b);
            Add(kPPrep, Now() - t);
            return r;
        }
        void* __fastcall PBuffer(void* self, void* edx, uint32_t a, uint32_t b, uint32_t c)
        {
            if (!g_particleDraw)
                return g_pBuffer(self, edx, a, b, c);
            const uint64_t t = Now();
            void* r = g_pBuffer(self, edx, a, b, c);
            Add(kPBuffer, Now() - t);
            return r;
        }
        uint32_t __fastcall PBuild(void* self, void* edx, void* a, uint32_t b, void* c)
        {
            if (!g_particleDraw)
                return g_pBuild(self, edx, a, b, c);
            const uint64_t t = Now();
            const uint32_t r = g_pBuild(self, edx, a, b, c);
            Add(kPBuild, Now() - t);
            return r;
        }
        uint32_t __fastcall PVertices(void* self, void* edx, void* a, uint32_t b, uint32_t c, uint32_t d)
        {
            if (!g_particleDraw)
                return g_pVertices(self, edx, a, b, c, d);
            const uint64_t t = Now();
            const uint32_t r = g_pVertices(self, edx, a, b, c, d);
            Add(kPVertices, Now() - t);
            return r;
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
            const gen::CM2Shared* shared = w.worstModel ? w.worstModel->m_shared : nullptr;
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

        void __fastcall SceneDraw(void* scene, void* edx, uint32_t pass)
        {
            if (!scene || scene != *reinterpret_cast<void* const*>(kWorldModelScene) || g_world || g_watching)
                return g_sceneDraw(scene, edx, pass);
            if (!g_sampling) {
                g_watch = Watch{};
                g_watching = true;
                const uint64_t t = Now();
                g_sceneDraw(scene, edx, pass);
                const uint64_t spent = Now() - t;
                g_watching = false;
                TellSlow(pass, spent, true);
                return;
            }
            ++g_world;
            const uint64_t t = Now();
            g_sceneDraw(scene, edx, pass);
            const uint32_t at = std::min<uint32_t>(pass, 3);
            const uint64_t spent = Now() - t;
            g_minute.pass[at] += spent;
            ++g_minute.passCalls[at];
            --g_world;
            TellSlow(pass, spent, false);
        }

        /// A batch's or a run's own link: the whole (outer) or the client's alone (inner).
        void __fastcall BatchOuter(void* self, void* edx)
        {
            if (!g_world)
                return g_batchOuter(self, edx);
            ++g_batch;
            const uint64_t t = Now();
            g_batchOuter(self, edx);
            Add(kBatchOuter, Now() - t);
            --g_batch;
        }
        void __fastcall BatchInner(void* self, void* edx)
        {
            if (!g_batch)
                return g_batchInner(self, edx);
            const uint64_t t = Now();
            g_batchInner(self, edx);
            Add(kBatchInner, Now() - t);
        }
        void __fastcall RunOuter(void* self, void* edx, void* elements, uint32_t* indices)
        {
            if (!g_world && g_watching) {
                const uint64_t t = Now();
                g_watch.last = t;
                g_runOuter(self, edx, elements, indices);
                return Watch1(kWRun, self, Now() - t);
            }
            if (!g_world)
                return g_runOuter(self, edx, elements, indices);
            ++g_batch;
            const uint64_t t = Now();
            g_runOuter(self, edx, elements, indices);
            Add(kRunOuter, Now() - t);
            --g_batch;
        }
        void __fastcall RunInner(void* self, void* edx, void* elements, uint32_t* indices)
        {
            if (!g_batch)
                return g_runInner(self, edx, elements, indices);
            const uint64_t t = Now();
            g_runInner(self, edx, elements, indices);
            Add(kRunInner, Now() - t);
        }

        /// A client part of a batch's draw, at its innermost link.
#define WXL_TIMED_THIS(name, hook, part)                                                                                       \
    void __fastcall name(void* self, void* edx)                                                                              \
    {                                                                                                                         \
        if (!g_batch)                                                                                                         \
            return hook(self, edx);                                                                                           \
        const uint64_t t = Now();                                                                                             \
        hook(self, edx);                                                                                                      \
        Add(part, Now() - t);                                                                                                 \
    }
        WXL_TIMED_THIS(Effect, g_effect, kEffect)
        WXL_TIMED_THIS(LightOuter, g_lightOuter, kLightOuter)
        WXL_TIMED_THIS(LightInner, g_lightInner, kLightInner)
        WXL_TIMED_THIS(Material, g_material, kMaterial)
#undef WXL_TIMED_THIS
        void __fastcall Textures(void* self, void* edx)
        {
            if (!g_batch) {
                g_textures(self, edx);
                if (g_watching)
                    Stamp(g_watch.toTextures, g_watch.worstTextures);
                return;
            }
            const uint64_t t = Now();
            g_textures(self, edx);
            Add(kTextures, Now() - t);
        }

        void __fastcall Vertices(void* self, void* edx, int32_t shared)
        {
            if (!g_batch) {
                g_vertices(self, edx, shared);
                if (g_watching)
                    Stamp(g_watch.toVertices, g_watch.worstVertices);
                return;
            }
            const uint64_t t = Now();
            g_vertices(self, edx, shared);
            Add(kVertices, Now() - t);
        }
        void __cdecl Shaders(uint32_t vertex, uint32_t pixel)
        {
            if (!g_batch)
                return g_shaders(vertex, pixel);
            const uint64_t t = Now();
            g_shaders(vertex, pixel);
            Add(kShaders, Now() - t);
        }
        void __fastcall DeviceOuter(void* self, void* edx, void* batch, int32_t count)
        {
            if (!g_batch) {
                g_deviceOuter(self, edx, batch, count);
                if (g_watching)
                    Stamp(g_watch.toDraw, g_watch.worstDraw);
                return;
            }
            ++g_device;
            const uint64_t t = Now();
            g_deviceOuter(self, edx, batch, count);
            Add(kDeviceOuter, Now() - t);
            --g_device;
        }
        void __fastcall DeviceInner(void* self, void* edx, void* batch, int32_t count)
        {
            if (!g_device)
                return g_deviceInner(self, edx, batch, count);
            const uint64_t t = Now();
            g_deviceInner(self, edx, batch, count);
            Add(kDeviceInner, Now() - t);
        }
        void __fastcall Flush(void* self, void* edx)
        {
            if (!g_device)
                return g_flush(self, edx);
            const int32_t vMin = *reinterpret_cast<const int32_t*>(kVertexMin), vMax = *reinterpret_cast<const int32_t*>(kVertexMax);
            const int32_t pMin = *reinterpret_cast<const int32_t*>(kPixelMin), pMax = *reinterpret_cast<const int32_t*>(kPixelMax);
            const uint64_t vRows = vMin <= vMax ? static_cast<uint64_t>(vMax - vMin + 1) : 0;
            g_minute.vertexRows += vRows;
            g_minute.pixelRows += pMin <= pMax ? static_cast<uint64_t>(pMax - pMin + 1) : 0;
            ++g_minute.flushes;
            ++g_minute.rowsBy[vRows == 0 ? 0 : vRows <= 16 ? 1 : vRows <= 64 ? 2 : vRows <= 128 ? 3 : 4];
            const uint64_t t = Now();
            g_flush(self, edx);
            Add(kFlush, Now() - t);
        }
        void __fastcall RsSync(void* self, void* edx, int32_t a)
        {
            if (!g_device)
                return g_rsSync(self, edx, a);
            const uint64_t t = Now();
            g_rsSync(self, edx, a);
            Add(kRsSync, Now() - t);
        }
        uint32_t __fastcall Particle(void* self, void* edx, uint32_t a, void* b, uint32_t* c, uint32_t d)
        {
            if (!g_world && g_watching) {
                const uint64_t t = Now();
                g_watch.last = t;
                const uint32_t r = g_particle(self, edx, a, b, c, d);
                Watch1(kWParticle, self, Now() - t);
                return r;
            }
            if (!g_world)
                return g_particle(self, edx, a, b, c, d);
            ++g_particleDraw;
            const uint64_t t = Now();
            const uint32_t r = g_particle(self, edx, a, b, c, d);
            Add(kParticle, Now() - t);
            --g_particleDraw;
            return r;
        }
        void __fastcall Ribbon(void* self, void* edx)
        {
            if (!g_world && g_watching) {
                const uint64_t t = Now();
                g_watch.last = t;
                g_ribbon(self, edx);
                return Watch1(kWRibbon, self, Now() - t);
            }
            if (!g_world)
                return g_ribbon(self, edx);
            const uint64_t t = Now();
            g_ribbon(self, edx);
            Add(kRibbon, Now() - t);
        }

        void __fastcall RenderDraw(void* self, void* edx, uint32_t pass, void* elements, uint32_t* indices, uint32_t count)
        {
            if (!g_world)
                return g_renderDraw(self, edx, pass, elements, indices, count);
            g_minute.elements += count;
            const uint64_t t = Now();
            g_renderDraw(self, edx, pass, elements, indices, count);
            Add(kRenderDraw, Now() - t);
        }
        void* __fastcall Ctor(void* self, void* edx, void* scene)
        {
            if (!g_world)
                return g_ctor(self, edx, scene);
            const uint64_t t = Now();
            void* r = g_ctor(self, edx, scene);
            Add(kCtor, Now() - t);
            return r;
        }
        // A projected batch's pass (World::ProjectTextureCallback 0x0077F500 -> ProjectTex2dDrawShaderEffect 0x007E3AA0, cdecl:
        // box, colour, triangle flags, flags, polygon offset): its whole; the world's triangles queried in the box
        // (CMap::QueryTris 0x007A6AF0, cdecl, three: the terrain's and the map objects' under the box), their count read from
        // World::TriData (batches at 0x00CD8080, 0x24 bytes each, the index count at +0x18; their count at 0x00CB752C); its
        // draws (GxDraw 0x00482A40, cdecl); the doodads redrawn (CM2Model::RenderModelBatchesForProjectedTexture 0x00829AA0).
        // Its vertices and indices built (ProjectTex2d__StreamDrawVertices, BuildShaderEffectVertices,
        // Gx_SetSequentialIndexBuffer: the triangle batch in ESI, no link of ours there) are the rest of its whole.
        constexpr uintptr_t kProjectDraw = 0x007E3AA0, kQueryTris = 0x007A6AF0, kGxDraw = 0x00482A40, kModelProjected = 0x00829AA0;
        constexpr uintptr_t kTriBatches = 0x00CD8080, kTriBatchCount = 0x00CB752C;
        int g_projDepth = 0;
        using ProjectDrawFn = void(__cdecl*)(const void*, const void*, uint32_t, uint32_t, float);
        using QueryTrisFn = uint32_t(__cdecl*)(void*, void*, uint32_t);
        using GxDrawFn = void(__cdecl*)(void*, uint32_t);
        wxl::Hook<ProjectDrawFn> g_projectDraw;
        wxl::Hook<QueryTrisFn> g_queryTris;
        wxl::Hook<GxDrawFn> g_gxDraw;
        wxl::Hook<ThisFn> g_modelProjected;

        void __fastcall Proj(void* self, void* edx)
        {
            if (!g_world && g_watching) {
                const uint64_t t = Now();
                g_watch.last = t;
                g_proj(self, edx);
                return Watch1(kWProjected, self, Now() - t);
            }
            if (!g_world)
                return g_proj(self, edx);
            ++g_projDepth;
            const uint64_t t = Now();
            g_proj(self, edx);
            Add(kProj, Now() - t);
            --g_projDepth;
        }
        void __cdecl ProjectDraw(const void* box, const void* colour, uint32_t triFlags, uint32_t flags, float offset)
        {
            if (!g_projDepth)
                return g_projectDraw(box, colour, triFlags, flags, offset);
            const uint64_t t = Now();
            g_projectDraw(box, colour, triFlags, flags, offset);
            Add(kXTotal, Now() - t);
        }
        uint32_t __cdecl QueryTris(void* a, void* b, uint32_t c)
        {
            if (!g_projDepth)
                return g_queryTris(a, b, c);
            const uint64_t t = Now();
            const uint32_t r = g_queryTris(a, b, c);
            Add(kXQuery, Now() - t);
            const uint32_t n = std::min<uint32_t>(*reinterpret_cast<const uint32_t*>(kTriBatchCount), 4096u);
            g_minute.projBatches += n;
            for (uint32_t i = 0; i < n; ++i)
                g_minute.projTris += *reinterpret_cast<const uint16_t*>(kTriBatches + 0x24 * i + 0x18);
            return r;
        }
        void __cdecl GxDrawHook(void* batch, uint32_t count)
        {
            if (!g_projDepth)
                return g_gxDraw(batch, count);
            const uint64_t t = Now();
            g_gxDraw(batch, count);
            Add(kXDraw, Now() - t);
        }
        void __fastcall ModelProjected(void* self, void* edx)
        {
            if (!g_projDepth)
                return g_modelProjected(self, edx);
            const uint64_t t = Now();
            g_modelProjected(self, edx);
            Add(kXDoodads, Now() - t);
        }
        void __fastcall Callback(void* self, void* edx)
        {
            if (!g_world && g_watching) {
                const uint64_t t = Now();
                g_watch.last = t;
                g_callback(self, edx);
                return Watch1(kWCallback, self, Now() - t);
            }
            if (!g_world)
                return g_callback(self, edx);
            const uint64_t t = Now();
            g_callback(self, edx);
            Add(kCallback, Now() - t);
        }
        void __fastcall Link(void* self, void* edx, void* shared)
        {
            if (!g_world)
                return g_link(self, edx, shared);
            const uint64_t t = Now();
            g_link(self, edx, shared);
            Add(kLink, Now() - t);
        }
        void __fastcall BatchAll(void* self, void* edx)
        {
            if (!g_world && g_watching) {
                const uint64_t t = Now();
                g_watch.last = t;
                g_batchAll(self, edx);
                return Watch1(kWBatch, self, Now() - t);
            }
            if (!g_world)
                return g_batchAll(self, edx);
            const uint64_t t = Now();
            g_batchAll(self, edx);
            Add(kBatchAll, Now() - t);
        }

        // --- the minute ----------------------------------------------------------------------------------------------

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

    bool Install(bool on)
    {
        g_on = false;
        if (!on) {
            wxl::Log::Info("model draws: DrawStats off: no link on the world's model draws, no \"model draws\" nor \"model scene\" "
                           "lines (DrawStats on measures them, at a cost on every frame)");
            return true;
        }
        bool ok = g_sceneDraw.Attach("CM2Scene::Draw", &SceneDraw, kOuter);
        ok = ok && g_batchOuter.Attach("CM2SceneRender::DrawBatch", &BatchOuter, kOuter) &&
             g_batchInner.Attach("CM2SceneRender::DrawBatch", &BatchInner, kInner);
        ok = ok && g_runOuter.Attach("CM2SceneRender::DrawBatchDoodad", &RunOuter, kOuter) &&
             g_runInner.Attach("CM2SceneRender::DrawBatchDoodad", &RunInner, kInner);
        ok = ok && g_effect.Attach("CShaderEffect::SetCurrent", &Effect, kInner);
        ok = ok && g_lightOuter.Attach("CM2SceneRender::SetupLighting", &LightOuter, kOuter) &&
             g_lightInner.Attach("CM2SceneRender::SetupLighting", &LightInner, kInner);
        ok = ok && g_material.Attach("CM2SceneRender::SetupMaterial", &Material, kInner);
        ok = ok && g_textures.Attach("CM2SceneRender::SetupTextures", &Textures, kInner);
        ok = ok && g_vertices.Attach("CM2SceneRender::SetBatchVertices", &Vertices, kInner);
        ok = ok && g_shaders.Attach("CShaderEffect::SetShaders", &Shaders, kInner);
        ok = ok && g_deviceOuter.Attach("CGxDeviceD3d::Draw", &DeviceOuter, kOuter) &&
             g_deviceInner.Attach("CGxDeviceD3d::Draw", &DeviceInner, kInner);
        ok = ok && g_flush.Attach("CGxDeviceD3d::IShaderConstantsFlush", kIShaderConstantsFlush, &Flush, kInner);
        ok = ok && g_rsSync.Attach("CGxDevice::IRsSync", kIRsSync, &RsSync, kInner);
        ok = ok && g_particle.Attach("CM2SceneRender::DrawParticle", &Particle, kOuter) &&
             g_ribbon.Attach("CM2SceneRender::DrawRibbon", &Ribbon, kOuter);
        // The particles' parts: told apart when attached, else the particles' line has their whole only.
        const bool parts = g_pRender.Attach("CParticleEmitter2::RenderParticles (draw stats)", kRenderParticles, &PRender, kInner) &&
                           g_pPrep.Attach("CParticleEmitter2::RenderParticlesPrep (draw stats)", kRenderPrep, &PPrep, kInner) &&
                           g_pBuffer.Attach("CGxDevice::BufStream (draw stats)", kBufStream, &PBuffer, kInner) &&
                           g_pBuild.Attach("CParticleEmitter2::BuildParticleVertices (draw stats)", kBuildVertices, &PBuild, kInner) &&
                           g_pVertices.Attach("CParticleEmitter2::RenderParticleVertices (draw stats)", kRenderVertices, &PVertices, kInner);
        const bool quads = g_vOuter.Attach("CParticleEmitter2::BuildVertex (draw stats)", kBuildVertex, &VOuter, kOuter) &&
                           g_vInner.Attach("CParticleEmitter2::BuildVertex (draw stats, inner)", kBuildVertex, &VInner, kInner) &&
                           g_tracks.Attach("CParticleEmitter2::InterpolateAllTracks (draw stats)", kInterpolateAll, &Tracks, kInner) &&
                           g_tracksSimple.Attach("CParticleEmitter2::InterpolateAllTracksSimple (draw stats)", kInterpolateSimple, &TracksSimple, kInner) &&
                           g_spin.Attach("CParticleEmitter2::ComputeParticleSpin (draw stats)", kComputeSpin, &Spin, kInner);
        const bool rest = g_renderDraw.Attach("CM2SceneRender::Draw (draw stats)", kRenderDrawFn, &RenderDraw, kOuter) &&
                          g_ctor.Attach("CM2SceneRender::CM2SceneRender (draw stats)", kRenderCtor, &Ctor, kOuter) &&
                          g_proj.Attach("CM2SceneRender::DrawBatchProj (draw stats)", kDrawBatchProj, &Proj, kOuter) &&
                          g_callback.Attach("CM2SceneRender::DrawCallback (draw stats)", kDrawCallback, &Callback, kOuter) &&
                          g_link.Attach("CM2Cache::LinkToSharedUpdateList (draw stats)", kLinkShared, &Link, kInner) &&
                          g_batchAll.Attach("CM2SceneRender::DrawBatch (draw stats, outermost)", kDrawBatch, &BatchAll, kOutermost);
        const bool proj = g_projectDraw.Attach("ProjectTex2dDrawShaderEffect (draw stats)", kProjectDraw, &ProjectDraw, kOuter) &&
                          g_queryTris.Attach("CMap::QueryTris (draw stats)", kQueryTris, &QueryTris, kOuter) &&
                          g_gxDraw.Attach("GxDraw (draw stats)", kGxDraw, &GxDrawHook, kOuter) &&
                          g_modelProjected.Attach("CM2Model::RenderModelBatchesForProjectedTexture (draw stats)", kModelProjected,
                                                  &ModelProjected, kOuter);
        if (!parts || !quads || !rest || !proj)
            wxl::Log::Warn("model draws: the particles' parts not all followed: their line is partial");
        g_on = ok;
        wxl::Log::Info("model draws: {}", ok ? "DrawStats on: the world's model draws timed part by part one frame in eight, a minute's "
                                               "lines \"model draws\""
                                             : "DrawStats: a link refused, nothing measured");
        return ok;
    }

    void NewFrame()
    {
        if (!g_on)
            return;
        if (g_sampling)
            ++g_minute.frames;
        ++g_frameNo;
        g_sampling = (g_frameNo & 7) == 0 && !g_world;
        Tell();
    }
}
