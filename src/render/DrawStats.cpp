// SPDX-License-Identifier: GPL-3.0-or-later
// The world's model draws timed part by part one frame in eight (render/DrawStats.hpp): the links on the draws.

#include "render/DrawStats.hpp"

#include "render/DrawStatsDetail.hpp"

#include "wxl/Hook.hpp"
#include "wxl/Log.hpp"
#include "wxl/offsets/CGxDevice.hpp"
#include "wxl/offsets/CGxDeviceD3d9Ex.hpp"
#include "wxl/offsets/CM2Cache.hpp"
#include "wxl/offsets/CM2Model.hpp"
#include "wxl/offsets/CM2SceneRender.hpp"
#include "wxl/offsets/CMap.hpp"
#include "wxl/offsets/World.hpp"
#include "wxl/offsets/free/G.hpp"
#include "wxl/offsets/free/P.hpp"

#include <algorithm>
#include <climits>
#include <cstdint>

namespace wxl_modern_m2::render::drawstats
{
    using namespace detail;

    namespace
    {
        namespace off = ::wxl::offsets;

        // The world scene's model scene (CWorldScene::s_m2Scene), as occlusion/Doodads.cpp reads it.
        constexpr uintptr_t kWorldModelScene = off::World::s_m2Scene;
        // CGxDevice's dirty ranges of the shader constants (IShaderConstantsFlush 0x006A9FE0 sends [min, max] and resets them).
        constexpr uintptr_t kVertexMin = off::CGxDevice::s_vertexConstantsDirtyMin, kVertexMax = off::CGxDevice::s_vertexConstantsDirtyMax,
                            kPixelMin = off::CGxDevice::s_pixelConstantsDirtyMin, kPixelMax = off::CGxDevice::s_pixelConstantsDirtyMax;
        constexpr uintptr_t kIShaderConstantsFlush = off::CGxDeviceD3d::IShaderConstantsFlush, kIRsSync = off::CGxDevice::IRsSync;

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

        // The rest of the passes: CM2SceneRender's constructor (0x0081F330: six effects by name), its Draw (0x00823130: the
        // elements' loop), its projected batches (DrawBatchProj 0x00820720) and callbacks (DrawCallback 0x008230D0), the
        // shared models' update list (CM2Cache::LinkToSharedUpdateList 0x0081C840, once an element), and every link on
        // DrawBatch outside ours (an outermost of all, at the lowest priority: the frame profile's audits among them).
        constexpr uintptr_t kRenderCtor = off::CM2SceneRender::ctor, kRenderDrawFn = off::CM2SceneRender::Draw,
                            kDrawBatchProj = off::CM2SceneRender::DrawBatchProj, kDrawCallback = off::CM2SceneRender::DrawCallback,
                            kLinkShared = off::CM2Cache::LinkToSharedUpdateList;
        constexpr uintptr_t kDrawBatch = off::CM2SceneRender::DrawBatch;
        constexpr int kOutermost = INT_MIN + 16;
        using RenderDrawFn = void(__fastcall*)(void*, void*, uint32_t, void*, uint32_t*, uint32_t);
        using CtorFn = void*(__fastcall*)(void*, void*, void*);
        wxl::Hook<RenderDrawFn> g_renderDraw;
        wxl::Hook<CtorFn> g_ctor;
        wxl::Hook<ThisFn> g_proj, g_callback, g_batchAll;
        wxl::Hook<OneArgFn> g_link;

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
        constexpr uintptr_t kProjectDraw = off::ProjectTex2dDrawShaderEffect, kQueryTris = off::CMap::QueryTris, kGxDraw = off::GxDraw,
                            kModelProjected = off::CM2Model::RenderModelBatchesForProjectedTexture;
        constexpr uintptr_t kTriBatches = off::World::TriData::batches, kTriBatchCount = off::World::TriData::nBatches;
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
        const bool particles = AttachParticles();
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
        if (!particles || !rest || !proj)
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
