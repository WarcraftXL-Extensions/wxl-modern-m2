// SPDX-License-Identifier: GPL-3.0-or-later

#include "occlusion/Doodads.hpp"

#include "client/Types.hpp"
#include "lod/Config.hpp"
#include "lod/Occlusion.hpp"
#include "occlusion/OcclusionSettings.hpp"
#include "occlusion/Rule.hpp"

#include "wxl/Hook.hpp"
#include "wxl/Log.hpp"
#include "wxl/SceneOcclusion.hpp"
#include "wxl/game/Gx.hpp"
#include "wxl/game/GxDevice.hpp"
#include "wxl/offsets/CM2Scene.hpp"
#include "wxl/offsets/CMapDoodadDef.hpp"
#include "wxl/offsets/CWorldScene.hpp"
#include "wxl/offsets/World.hpp"

#include <windows.h>

#include <algorithm>
#include <cstring>
#include <string>
#include <unordered_map>

namespace wxl_modern_m2::occlusion
{
    namespace
    {
        namespace off = ::wxl::offsets;
        using client::CM2Model;
        using client::M2Data;

        constexpr uint32_t kChannel = 1;     ///< the scene's channel of the doodads
        constexpr uint32_t kGpuSlot = 1;     ///< the scene's GPU timer of the world's model pass
        constexpr uint32_t kViewXform = 10;  ///< GxXform_View
        constexpr float    kMargin = 0.25f;
        // The period's line while the occlusion is on (a minute, as the module's other lines); off,
        // only the session's line at a world's leave.
        constexpr double   kLogSeconds = 60.0;

        // CMapDoodadDef, as CWorldScene::AddDoodadDefModelToModelScene (0x00791CB0) and CullDoodadsInterior (0x00799B70)
        // read it: the model at 0x34, the bounding sphere's centre at 0x38 and its radius at 0x44.
        constexpr uintptr_t kModelAt = off::CMapDoodadDef::fields::m_model, kCentreAt = off::CMapDoodadDef::fields::m_sphere_c_x,
                            kRadiusAt = off::CMapDoodadDef::fields::m_sphere_r;
        // The world scene's model scene (CWorldScene::s_m2Scene), whose Draw(0) CGWorldFrame::OnWorldRender makes.
        constexpr uintptr_t kWorldModelScene = off::World::s_m2Scene;

        const ModernM2OcclusionSettings* g_settings = nullptr;

        wxl::Service<wxl::SceneOcclusion> g_scene;
        bool                         g_begun = false, g_ready = false, g_inWorld = false;
        uint32_t                     g_frame = 0;
        Missed                       g_missed;
        uint64_t                     g_lastLog = 0;
        uint32_t                     g_lastVerified = 0, g_lastMisses = 0, g_lastReadings = 0;
        float                        g_lastGpu = 0.0f;
        // What the scene said of its occlusion at the last period's reading (WXL_OCCLUSION_STATUS_*), kNoStatus before.
        constexpr uint32_t           kNoStatus = 0xFFFFFFFFu;
        uint32_t                     g_status = kNoStatus;
        // With the levels of detail on, the decision is taken at their hook (CM2Scene::Animate, lod/Occlusion.hpp), once
        // a model a frame: the doodads put in the model scene this frame are remembered by their model, the others (units,
        // game objects) are not asked about.
        bool                         g_atLodHook = false;
        std::unordered_map<const void*, uint32_t> g_doodadOf;

        struct Counters
        {
            double   seconds = 0.0, drawMicroseconds = 0.0, ownMicroseconds = 0.0, gpuMilliseconds = 0.0;
            uint64_t frames = 0, readyFrames = 0, doodads = 0, hidden = 0, missesTaken = 0, verified = 0, missed = 0, gpuReadings = 0;
            uint64_t verdicts[static_cast<int>(Verdict::Count)] = {};
            void Add(const Counters& o)
            {
                seconds += o.seconds, drawMicroseconds += o.drawMicroseconds, ownMicroseconds += o.ownMicroseconds;
                gpuMilliseconds += o.gpuMilliseconds, gpuReadings += o.gpuReadings;
                frames += o.frames, readyFrames += o.readyFrames, doodads += o.doodads, hidden += o.hidden;
                missesTaken += o.missesTaken, verified += o.verified, missed += o.missed;
                for (int k = 0; k < static_cast<int>(Verdict::Count); ++k) verdicts[k] += o.verdicts[k];
            }
        };
        Counters g_period, g_total;

        uint64_t Ticks()
        {
            LARGE_INTEGER t;
            QueryPerformanceCounter(&t);
            return static_cast<uint64_t>(t.QuadPart);
        }

        double Seconds(uint64_t ticks)
        {
            LARGE_INTEGER f;
            QueryPerformanceFrequency(&f);
            return f.QuadPart ? static_cast<double>(ticks) / static_cast<double>(f.QuadPart) : 0.0;
        }

        int Mode() { return g_settings ? g_settings->Occlusion : 0; }

        template <class T>
        T At(const void* base, uintptr_t offset) { return *reinterpret_cast<const T*>(static_cast<const uint8_t*>(base) + offset); }

        /// Particles, ribbons or lights: what a model shows past its bounds (M2Data's arrays, read once the file is).
        bool Effects(const CM2Model* model)
        {
            const M2Data* data = model->m_shared ? model->m_shared->m_data : nullptr;
            return !data || data->m_particles.m_count || data->m_ribbons.m_count || data->m_lights.m_count;
        }

        /// The occlusion of the frame, asked at its first doodad: the camera on the device since CGWorldFrame::OnWorldUpdate.
        void Begin()
        {
            g_begun = true;
            g_ready = false;
            if (!g_scene || Mode() <= 0) return;
            void* device = wxl::game::gx::RawGraphicsDevice();
            if (!device) return;
            float view[16], projection[16];
            WorldToView(wxl::game::gxdevice::XformTop(device, kViewXform), reinterpret_cast<const float*>(off::CWorldScene::s_camPos), view);
            const float* p = wxl::game::gxdevice::ApiProjection(device);
            std::copy(p, p + 16, projection);
            uint32_t keys[64];
            while (const uint32_t n = g_scene->TakeMissed(kChannel, keys, 64))
            {
                for (uint32_t k = 0; k < n; ++k) g_missed.Note(keys[k], g_frame);
                g_period.missesTaken += n;
                if (n < 64) break;
            }
            if ((g_frame & 255) == 0) g_missed.Expire(g_frame);
            g_ready = g_scene->BeginFrame(view, projection);
            g_period.readyFrames += g_ready;
        }

        /// Whether the doodad of `key` (its model, its bounding sphere in the world) is left out of this frame.
        bool Judge(const CM2Model* model, const float centre[3], float radius, uint32_t key)
        {
            // Off: the doodad counted, nothing timed nor asked (two counter reads a doodad otherwise, 14 to 29 us a frame
            // for 480 to 620 doodads, measured).
            if (Mode() <= 0)
            {
                ++g_period.doodads;
                return false;
            }
            const uint64_t t0 = Ticks();
            if (!g_begun) Begin();
            Inputs in;
            in.enabled = Mode() > 0 && g_scene;
            in.ready   = g_ready;
            in.model   = model != nullptr;
            in.effects = model && Effects(model);
            in.missed  = g_missed.Has(key, g_frame);
            float min[3], max[3];
            SphereBox(centre, radius, kMargin, min, max);
            if (Testable(in)) in.hidden = g_scene->Hidden(min, max, kChannel, key);
            const Verdict verdict = Decide(in);
            ++g_period.verdicts[static_cast<int>(verdict)];
            ++g_period.doodads;
            if (verdict == Verdict::Hidden)
            {
                ++g_period.hidden;
                if (g_settings && g_settings->OcclusionDebug == 2) g_scene->DebugBox(min, max, 0xFFFF8020u);
            }
            g_period.ownMicroseconds += Seconds(Ticks() - t0) * 1e6;
            return verdict == Verdict::Hidden && Mode() >= 2;
        }

        /// Whether the doodad is left out of this frame's model scene (the levels of detail off: decided here).
        bool Hidden(const void* doodad)
        {
            const auto* model = At<const CM2Model*>(doodad, kModelAt);
            return Judge(model, reinterpret_cast<const float*>(static_cast<const uint8_t*>(doodad) + kCentreAt), At<float>(doodad, kRadiusAt),
                         static_cast<uint32_t>(reinterpret_cast<uintptr_t>(doodad)));
        }

        /// The levels of detail's hook: a model of the world's scene about to list its batches. Only a doodad put in the
        /// scene this frame is decided, by the model's own bounds as the hook gives them (world centre, radius).
        bool __cdecl AtLodHook(void*, const lod::OcclusionQuery& query)
        {
            if (Mode() <= 0)
                return false;
            const auto it = g_doodadOf.find(query.model);
            if (it == g_doodadOf.end()) return false;
            return Judge(static_cast<const CM2Model*>(query.model), query.worldCentre, query.radius, it->second);
        }

        /// The scene's occlusion as its last reading said.
        const char* StatusName()
        {
            if (!g_scene) return "wxl.scene.occlusion not published";
            switch (g_status)
            {
            case WXL_OCCLUSION_STATUS_OFF: return "the scene's occlusion switched off by its setting";
            case WXL_OCCLUSION_STATUS_NO_SCENE: return "the scene has no readable depth";
            case WXL_OCCLUSION_STATUS_NO_CAMERA: return "no perspective camera";
            case WXL_OCCLUSION_STATUS_WAITING: return "no snapshot handed back yet";
            case WXL_OCCLUSION_STATUS_STALE: return "the snapshot too old or the camera jumped";
            case WXL_OCCLUSION_STATUS_READY: return "ready";
            case WXL_OCCLUSION_STATUS_UNSUPPORTED: return "the device lacks a format, a query or the programs";
            default: return "not read yet";
            }
        }

        void Write(const char* what, const Counters& c)
        {
            if (!c.frames)
            {
                // Off the whole session: one line says so, and that nothing was asked.
                if (std::strcmp(what, "the session") == 0 && Mode() <= 0)
                    wxl::Log::Info("doodad occlusion (the session): off (Occlusion 0): no doodad asked about, nothing timed nor "
                                   "remembered; 1 counts, 2 leaves out (the depth taken by the scene itself, wxl.scene.occlusion)");
                return;
            }
            const double f   = static_cast<double>(c.frames);
            const auto   per = [&](uint64_t v) { return static_cast<double>(v) / f; };
            const auto   v   = [&](Verdict k) { return per(c.verdicts[static_cast<int>(k)]); };
            wxl::Log::Info("doodad occlusion ({}, {:.0f} s, {} frames; {}): doodads put in the model scene {:.1f} a frame, hidden {:.1f} "
                           "a frame; kept because: seen {:.1f}, particles/ribbons/lights {:.1f}, no model yet {:.1f}, found seen not "
                           "long ago {:.1f}, nothing known {:.1f} ({} of the frames with an occlusion; the scene: {}); the world's model pass takes "
                           "{:.3f} ms of CPU a frame, the occlusion {:.1f} us; its GPU time {} ({} readings); hidden boxes checked {}, "
                           "found seen {} (misses handed back {})",
                           what, c.seconds, c.frames,
                           Mode() >= 2 ? "doodads left out" : Mode() == 1 ? "counted only, every doodad drawn" : "off",
                           per(c.doodads), per(c.hidden), v(Verdict::Seen), v(Verdict::Effects), v(Verdict::NoModel), v(Verdict::Missed),
                           v(Verdict::Unknown), c.readyFrames, StatusName(), c.drawMicroseconds / f / 1000.0, c.ownMicroseconds / f,
                           c.gpuReadings ? std::to_string(c.gpuMilliseconds / static_cast<double>(c.gpuReadings)) + " ms" : std::string("not measured"),
                           c.gpuReadings, c.verified, c.missed, c.missesTaken);
        }

        void EndFrame(double drawMicroseconds)
        {
            ++g_period.frames;
            g_period.drawMicroseconds += drawMicroseconds;
            ++g_frame;
            const uint64_t now = Ticks();
            if (!g_lastLog) g_lastLog = now;
            const double seconds = Seconds(now - g_lastLog);
            if (seconds < kLogSeconds) return;
            if (g_scene)
            {
                const WXL_OcclusionStats s = g_scene->Stats();
                g_status = s.status;
                g_period.verified        = s.channels[kChannel].verified - g_lastVerified;
                g_period.missed          = s.channels[kChannel].missed - g_lastMisses;
                g_period.gpuMilliseconds = s.gpuMilliseconds[kGpuSlot] - g_lastGpu;
                g_period.gpuReadings     = s.gpuReadings[kGpuSlot] - g_lastReadings;
                g_lastVerified = s.channels[kChannel].verified, g_lastMisses = s.channels[kChannel].missed;
                g_lastGpu = s.gpuMilliseconds[kGpuSlot], g_lastReadings = s.gpuReadings[kGpuSlot];
            }
            g_period.seconds = seconds;
            Write("the last seconds", g_period);
            g_total.Add(g_period);
            g_period  = Counters{};
            g_lastLog = now;
        }

        // CWorldScene::AddDoodadDefModelToModelScene (cdecl; its callers push a second argument it does not read): asked
        // first. A doodad left out goes through the client's own path for one that is not drawn: the function unlinks
        // the doodad from the list at 0xA8, then returns when the doodad's flags (0x0C) hold 0x20 (disabled) before it
        // marks its model visible; the flag is set for the call and put back.
        void __cdecl AddDoodad(void* doodad, uint32_t level);
        wxl::Hook<decltype(&AddDoodad)> g_addDoodad;
        constexpr uintptr_t kFlagsAt = off::CMapDoodadDef::fields::m_flags;
        constexpr uint32_t  kDisabled = 0x20;

        void __cdecl AddDoodad(void* doodad, uint32_t level)
        {
            // Off: the client's own path, nothing remembered (the doodads were put in a map every frame at 0).
            if (Mode() <= 0)
                return g_addDoodad(doodad, level);
            if (doodad && g_atLodHook)
            {
                // Decided at the levels' hook: only remembered here.
                if (const void* model = At<const void*>(doodad, kModelAt))
                    g_doodadOf[model] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(doodad));
                return g_addDoodad(doodad, level);
            }
            if (!doodad || !Hidden(doodad)) return g_addDoodad(doodad, level);
            auto& flags = *reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(doodad) + kFlagsAt);
            const uint32_t saved = flags;
            flags |= kDisabled;
            g_addDoodad(doodad, level);
            flags = saved;
        }

        // CM2Scene::Draw (thiscall, the pass pushed): the world's opaque model pass (pass 0 of the world scene's model
        // scene, from CGWorldFrame::OnWorldRender 0x004F911D) timed on the CPU and the GPU; the others passed on.
        void __fastcall Draw(void* scene, void* edx, uint32_t pass);
        wxl::Hook<decltype(&Draw)> g_draw;

        void __fastcall Draw(void* scene, void* edx, uint32_t pass)
        {
            // Off: neither timed on the CPU nor on the GPU (two timestamp queries a frame), no period's line.
            const bool world = pass == 0 && g_inWorld && Mode() > 0 && scene && scene == *reinterpret_cast<void* const*>(kWorldModelScene);
            if (!world) return g_draw(scene, edx, pass);
            g_inWorld = false;
            if (g_scene) g_scene->GpuTimerBegin(kGpuSlot);
            const uint64_t t0 = Ticks();
            g_draw(scene, edx, pass);
            const double spent = Seconds(Ticks() - t0) * 1e6;
            if (g_scene) g_scene->GpuTimerEnd(kGpuSlot);
            EndFrame(spent);
        }
    }

    bool Install(const ModernM2OcclusionSettings* settings)
    {
        g_settings = settings;
        const bool add = g_addDoodad.Attach("CWorldScene::AddDoodadDefModelToModelScene", off::CWorldScene::AddDoodadDefModelToModelScene, &AddDoodad);
        const bool draw = g_draw.Attach("CM2Scene::Draw", off::CM2Scene::Draw, &Draw);
        if (!add) wxl::Log::Warn("doodad occlusion: CWorldScene::AddDoodadDefModelToModelScene is not observed: no doodad is left out");
        // One decision a doodad: at the levels of detail's hook when they are on (the model listed with no batch, its
        // animation, particles and level going on), else here by the client's path for a doodad not drawn.
        g_atLodHook = add && lod::Current().enabled;
        if (g_atLodHook) lod::SetOcclusion(&AtLodHook, nullptr);
        wxl::Log::Info("doodad occlusion: decided {}", g_atLodHook ? "at the levels of detail's hook (CM2Scene::Animate), for the doodads put in the model scene"
                                                                  : "as the client puts a doodad in the model scene (CWorldScene::AddDoodadDefModelToModelScene)");
        if (!draw) wxl::Log::Warn("doodad occlusion: CM2Scene::Draw is not observed: the world's model pass is not timed");
        return add;
    }

    void NewFrame()
    {
        g_doodadOf.clear();
        g_inWorld = true;
        g_begun = false;
        g_ready = false;
    }

    void Summary()
    {
        g_total.Add(g_period);
        g_period = Counters{};
        Write("the session", g_total);
        g_total = Counters{};
    }
}
