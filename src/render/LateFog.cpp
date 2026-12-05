// SPDX-License-Identifier: GPL-3.0-or-later
// The late batches fogged by the scene's fog state, the minute's count of the world's mesh draws by kind and pass, and
// their trace (render/LateFog.hpp).

#include "render/LateFog.hpp"

#include "render/DrawTag.hpp"
#include "render/LateFogRule.hpp"

#include "wxl/Hook.hpp"
#include "wxl/Log.hpp"
#include "wxl/SceneFog.hpp"
#include "wxl/Service.hpp"
#include "wxl/offsets/CShaderEffect.hpp"
#include "wxl/offsets/CWorldScene.hpp"
#include "wxl/offsets/World.hpp"
#include "wxl/offsets/free/G.hpp"

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <cctype>

namespace wxl_modern_m2::render::latefog
{
    using namespace wxl_modern_m2::client;

    namespace
    {
        namespace off = ::wxl::offsets;

        bool WorldScene(const CM2Scene* scene)
        {
            return scene && *reinterpret_cast<CM2Scene* const*>(off::World::s_m2Scene) == scene;
        }

        /// The minute's counts: [kind][pass].
        struct PassCount
        {
            uint64_t draws = 0, depthless = 0, unfogged = 0, unlit = 0, faded = 0;
        };
        struct Minute
        {
            PassCount pass[3][3];
            uint64_t models[3] = {}, foreign[3] = {};
            uint64_t frames = 0, dithered = 0, ditherRefused = 0;
            uint64_t sceneFogged = 0, clientFogged = 0;   ///< Draw(1) batches given the scene's fog, left with the client's
        };
        Minute g_minute;

        /// FogTrace: the lines still to write (0: none), and the cases already told (a shared model, its kind and level,
        /// pass, fog mode, depth write, alpha under 1, blend over 1, unlit).
        int g_traceLeft = 0;
        std::unordered_set<uint64_t> g_traced;
        /// The world's time since the trace's last new case (ms, counted at the world's frames, each at most 250 ms): a
        /// trace that finds no new case for kTraceIdleMs ends, its lines not spent (a scene whose cases are all told would
        /// otherwise keep Trace on every draw for the session: 16 lines of 300 were written in
        /// 24 minutes). Chosen: 5 minutes.
        uint64_t g_traceIdle = 0, g_traceTick = 0;
        int g_traceWritten = 0;
        constexpr uint64_t kTraceIdleMs = 5 * 60 * 1000;
        /// FogTraceModels: lower-case parts of file names whose draws are all traced, any pass.
        std::vector<std::string> g_traceNames;

        /// Whether a shared model is named in FogTraceModels, found once a model: the name copied and lowered at each of
        /// its draws (a heap string each, some 1,500 draws a frame while FogTrace has lines left) cost a good share of the
        /// draw's own links (DrawStats). Past this many models the cache is emptied (a model freed and another
        /// loaded at its address keeps the old one's answer until then; only the trace reads it); the number is chosen.
        constexpr size_t kMaxNamed = 8192;
        std::unordered_map<const void*, bool> g_named;

        bool NameTraced(const char* fileName);
        bool NamedModel(const CM2Shared* shared)
        {
            if (g_traceNames.empty() || !shared)
                return false;
            const auto it = g_named.find(shared);
            if (it != g_named.end())
                return it->second;
            const bool named = NameTraced(shared->m_fileName);
            if (g_named.size() >= kMaxNamed)
                g_named.clear();
            g_named.emplace(shared, named);
            return named;
        }

        bool NameTraced(const char* fileName)
        {
            if (g_traceNames.empty() || !fileName)
                return false;
            std::string lower(fileName);
            for (char& ch : lower)
                ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
            for (const std::string& part : g_traceNames)
                if (lower.find(part) != std::string::npos)
                    return true;
            return false;
        }

        /// The model's origin from the camera: its view matrix's translation (the world scene's view is taken from the
        /// camera, CM2Scene::Animate). Its own transform would not do: an attached model (a worn item) keeps there its
        /// place on the attachment, not in the world (CM2Model::AttachToParent, Wow.exe 0x00831630).
        float Distance(const CM2Model* model)
        {
            const C44Matrix& m = model->m_matrixF4;
            return std::sqrt(m.d0 * m.d0 + m.d1 * m.d1 + m.d2 * m.d2);
        }

        /// One line a case of a world mesh draw the newer fog's pass does not fog by its depth (drawn after it, or before
        /// it writing no depth with the client's fog off) or that the client does not light, past 30 yards: what tells
        /// it from the models the fog reaches.
        void Trace(const CM2SceneRender* self, Kind kind, uint32_t pass, bool depthless)
        {
            const CM2Model* model = self->m_curModel;
            const M2Element* e = self->m_curElement;
            const M2Material* material = self->m_curMaterial;
            const CM2Lighting* l = self->m_curLighting;
            if (!model || !e || !material || !l || !model->m_shared)
                return;
            const bool after = pass == 1, unfogged = self->m_curFogMode == 0, unlit = self->m_curLocalLighting == 0;
            const bool named = NamedModel(model->m_shared);
            // Every draw of a model named in FogTraceModels; else the lit ones the passes do not fog by their depth (the unlit
            // lamps and glows, additive or multiplying, are most of the others: counted, not traced).
            if (!named && (unlit || (!after && !(depthless && unfogged))))
                return;
            const float distance = Distance(model);
            if (!named && distance < 30.0f)
                return;
            const uint64_t level = wxl::m2::drawtag::LevelOfIndex(static_cast<uint32_t>(e->m_index));
            const uint64_t key = (static_cast<uint64_t>(reinterpret_cast<uintptr_t>(model->m_shared)) << 24) ^
                                 (static_cast<uint64_t>(kind) | level << 2 | static_cast<uint64_t>(pass) << 5 |
                                  static_cast<uint64_t>(self->m_curFogMode) << 7 | static_cast<uint64_t>(depthless) << 10 |
                                  static_cast<uint64_t>(e->m_alpha < 0.99999f) << 11 | static_cast<uint64_t>(material->m_blendMode > 1) << 12 |
                                  static_cast<uint64_t>(unlit) << 13);
            if (!g_traced.insert(key).second)
                return;
            --g_traceLeft;
            ++g_traceWritten;
            g_traceIdle = 0;
            static constexpr const char* kKinds[3] = {"at the base", "at a level", "in a cross-fade"};
            wxl::Log::Info("model fog trace: {} {}{}, {:.0f} yd from the camera: {} (Draw {}), element type {}, blend {}, material flags "
                           "0x{:x}{}{}; alpha {:.3f} (model {:.3f}, fade {:.3f}, base {:.3f}); fog mode {} (lighting fog {:.1f}..{:.1f}, "
                           "scale {:.5f}, colour ({:.2f}, {:.2f}, {:.2f})); {} with {} point lights, lighting flags 0x{:x}, ambient ({:.2f}, "
                           "{:.2f}, {:.2f}), diffuse ({:.2f}, {:.2f}, {:.2f}), sun ({:.2f}, {:.2f}, {:.2f}); depth write {}; "
                           "lighting callback 0x{:08X}, model flags 0x{:x} / 0x{:x}, attached {}",
                           model->m_shared->m_fileName, kKinds[static_cast<uint32_t>(kind)], level ? " " + std::to_string(level) : std::string(),
                           distance, after ? "after the fog's pass" : depthless ? "before the pass, writing no depth" : "before the pass",
                           pass, e->m_type, material->m_blendMode, material->m_flags, (material->m_flags & 1) ? " (unlit)" : "",
                           (material->m_flags & 2) ? " (unfogged)" : "", e->m_alpha, model->m_alpha, model->m_fadeAlpha, model->m_baseAlpha,
                           self->m_curFogMode, l->m_fogStart, l->m_fogEnd, l->m_fogScale, l->m_fogColor.x, l->m_fogColor.y, l->m_fogColor.z,
                           unlit ? "unlit" : "lit", l->m_lightCount, l->m_flags, l->m_sunAmbient.x, l->m_sunAmbient.y, l->m_sunAmbient.z,
                           l->m_sunDiffuse.x, l->m_sunDiffuse.y, l->m_sunDiffuse.z, l->m_sunDir.x, l->m_sunDir.y, l->m_sunDir.z,
                           depthless ? "off" : "on",
                           static_cast<uint32_t>(reinterpret_cast<uintptr_t>(model->m_lightingCallback)), model->m_flags, model->m_fFlags,
                           model->m_attachParent ? "yes" : "no");
            if (!g_traceLeft)
                wxl::Log::Info("model fog trace: the last line (FogTrace lines spent; set it to another value to trace afresh)");
        }
        uint64_t g_since = 0;

        CGxDevice* Device() { return *reinterpret_cast<CGxDevice**>(off::g_theGxDevicePtr); }

        void Tell()
        {
            const uint64_t now = GetTickCount64();
            if (!g_since)
                g_since = now;
            if (now - g_since < 60000)
                return;
            g_since = now;
            const Minute m = g_minute;
            g_minute = {};
            if (!m.frames)
                return;
            const double f = static_cast<double>(m.frames);
            static constexpr const char* kKinds[3] = {"at the base", "at a level", "in a cross-fade"};
            std::string text;
            for (uint32_t k = 0; k < 3; ++k) {
                char line[512];
                const PassCount& a = m.pass[k][0];
                const PassCount& b = m.pass[k][1];
                const PassCount& c = m.pass[k][2];
                std::snprintf(line, sizeof line,
                              "%s%s: Draw(0) %.1f (%.1f writing no depth, %.1f unfogged, %.1f unlit), Draw(1) after the fog's pass %.1f "
                              "(%.1f writing no depth, %.1f unfogged, %.1f unlit, %.1f opaque faded by their alpha), "
                              "Draw(2) %.1f (%.1f writing no depth); %.1f models drawn, %.2f of them in a run lit by another model's sun",
                              text.empty() ? "" : "; ", kKinds[k], a.draws / f, a.depthless / f, a.unfogged / f, a.unlit / f, b.draws / f,
                              b.depthless / f, b.unfogged / f, b.unlit / f, b.faded / f, c.draws / f, c.depthless / f, m.models[k] / f,
                              m.foreign[k] / f);
                text += line;
            }
            wxl::Log::Info("model fog and light: last minute, the world's mesh draws a frame ({} frames; opaque batches faded by their "
                           "model drawn screen-door in Draw(0) a frame {:.1f}, left blended (no twin) {:.1f}; fogged batches of "
                           "Draw(1) a frame given wxl.scene.fog's fog {:.1f}, left with the client's {:.1f}): {}",
                           m.frames, m.dithered / f, m.ditherRefused / f, m.sceneFogged / f, m.clientFogged / f, text);
        }

        // --- The late fog: Draw(1)'s fogged batches given the scene's fog state ---

        using SetupLightingFn = void(__fastcall*)(CM2SceneRender* self, void* edx);
        using SetFogParamsFn = void(__cdecl*)(float start, float end, float density, const uint32_t* colour);
        wxl::Hook<SetupLightingFn> g_setupLighting;
        wxl::Service<wxl::SceneFog> g_fog;
        WXL_SceneFogState g_state = StateOf(nullptr);
        bool g_stale = true;      ///< the state is read again at the frame's first late batch
        int g_toldFog = -1;       ///< what was last told: 0 the client's fog, 1 the scene's

        /// The state read once a world frame, at its first late batch (Draw(1) comes after the scene's state is made, at the
        /// world frame's start); a change between the client's fog and the scene's told once.
        const WXL_SceneFogState& FrameState()
        {
            if (!g_stale)
                return g_state;
            g_stale = false;
            const wxl::SceneFog* fog = g_fog.Get();
            g_state = StateOf(fog);
            const int scene = LateOf(g_state, kFogLightingColour).row ? 1 : 0;
            if (scene != g_toldFog) {
                g_toldFog = scene;
                if (scene)
                    wxl::Log::Info("models: late fog: the fogged batches of Draw(1) given the ramp row and colour of wxl.scene.fog "
                                   "(LightParams {})", g_state.paramsId);
                else
                    wxl::Log::Info("models: late fog: the fogged batches of Draw(1) keep the client's fog ({})",
                                   !fog ? "wxl.scene.fog not published" : !g_state.active ? "the retail fog is not the world's"
                                                                                           : "wxl.scene.fog gives no ramp this frame");
            }
            return g_state;
        }

        /// After the client's setup: a fogged batch of the world's Draw(1) under the client's programs gets the state's row
        /// in CShaderEffect::s_fogParams, sent by the client's own SetFogEnabled (vertex c30), and, when it fogs toward the
        /// lighting's colour, the state's colour through the client's own SetFogParams (pixel c2 or the device's fog colour,
        /// as the device's caps say). Every other batch keeps what the client set.
        void __fastcall SetupLighting(CM2SceneRender* self, void* edx)
        {
            g_setupLighting(self, edx);
            if (!self || self->m_pass != M2PASS_1 || !self->m_curFogMode || !WorldScene(self->m_scene))
                return;
            if (!*reinterpret_cast<const int32_t*>(off::CShaderEffect::s_enableShaders))
                return;
            const Late late = LateOf(FrameState(), self->m_curFogMode);
            if (!late.row) {
                ++g_minute.clientFogged;
                return;
            }
            if (late.colour && self->m_curLighting) {
                const CM2Lighting* l = self->m_curLighting;
                const uint32_t colour = PackColour(late.rgb);
                reinterpret_cast<SetFogParamsFn>(off::CShaderEffect::SetFogParams)(l->m_fogStart, l->m_fogEnd, l->m_fogDensity, &colour);
            }
            float* params = reinterpret_cast<float*>(off::CShaderEffect::s_fogParams);
            for (uint32_t k = 0; k < 4; ++k)
                params[k] = late.ramp[k];
            reinterpret_cast<off::CShaderEffect::SetFogEnabledFn>(off::CShaderEffect::SetFogEnabled)(1u);
            ++g_minute.sceneFogged;
        }
    }

    bool Install()
    {
        if (g_setupLighting.Original())
            return true;
        if (!g_setupLighting.Attach("CM2SceneRender::SetupLighting", &SetupLighting)) {
            wxl::Log::Warn("models: late fog: CM2SceneRender::SetupLighting not followed: the batches of Draw(1) keep the client's fog");
            return false;
        }
        return true;
    }

    void NewFrame() { g_stale = true; }

    void SetTrace(int lines)
    {
        static int s_last = -1;
        if (lines == s_last)
            return;
        s_last = lines;
        g_traceLeft = lines > 0 ? lines : 0;
        g_traceWritten = 0;
        g_traceIdle = 0, g_traceTick = 0;
        g_traced.clear();
        if (lines > 0)
            wxl::Log::Info("model fog trace: on, {} lines at most (each case once: the world's mesh draws past 30 yards the newer fog's "
                           "pass does not fog by their depth, or unlit; FogTrace), ended after {} s of world without a new case", lines,
                           kTraceIdleMs / 1000);
        else
            wxl::Log::Info("model fog trace: off (FogTrace 0)");
    }

    void NoteDraw(const CM2SceneRender* self, Kind kind, uint32_t models, uint32_t foreignZone)
    {
        if (!self || !WorldScene(self->m_scene))
            return;
        const uint32_t pass = static_cast<uint32_t>(self->m_pass) < 3 ? static_cast<uint32_t>(self->m_pass) : 2u;
        const uint32_t k = static_cast<uint32_t>(kind);
        PassCount& c = g_minute.pass[k][pass];
        ++c.draws;
        bool depthless = false;
        if (CGxDevice* device = Device())
            depthless = device->m_appRenderStates.m_data[GxRs_DepthWrite].m_value.m_data.i[0] == 0;
        c.depthless += depthless;
        if (g_traceLeft > 0)
            Trace(self, kind, pass, depthless);
        c.unfogged += self->m_curFogMode == 0;
        c.unlit += self->m_curLocalLighting == 0;
        // An opaque batch drawn after the passes for its alpha (a model's fade): what DitherFade takes back into Draw(0).
        c.faded += pass == 1 && self->m_curMaterial && self->m_curMaterial->m_blendMode <= 1 && self->m_curElement &&
                   self->m_curElement->m_alpha < 0.99998999f;
        g_minute.models[k] += models;
        g_minute.foreign[k] += foreignZone;
    }

    void NoteDitherFade(bool dithered) { ++(dithered ? g_minute.dithered : g_minute.ditherRefused); }

    void SetTraceModels(const char* parts)
    {
        static std::string s_last = "\x01";
        const std::string text = parts ? parts : "";
        if (text == s_last)
            return;
        s_last = text;
        g_traceNames.clear();
        std::string part;
        for (const char ch : text + ",") {
            if (ch == ',') {
                while (!part.empty() && part.back() == ' ')
                    part.pop_back();
                size_t start = part.find_first_not_of(' ');
                if (start != std::string::npos)
                    g_traceNames.push_back(part.substr(start));
                part.clear();
            } else {
                part += static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
            }
        }
        g_traced.clear();
        g_named.clear();
        wxl::Log::Info("model fog trace: every draw of the models named {} (FogTraceModels)", text.empty() ? std::string("none") : text);
    }

    void NoteFrame()
    {
        ++g_minute.frames;
        if (g_traceLeft > 0) {
            const uint64_t now = GetTickCount64();
            g_traceIdle += g_traceTick ? std::min<uint64_t>(now - g_traceTick, 250) : 0;
            g_traceTick = now;
        }
        if (g_traceLeft > 0 && g_traceIdle >= kTraceIdleMs) {
            wxl::Log::Info("model fog trace: ended, no new case in {} s of world ({} line(s) written, {} left unspent); the draws are no "
                           "longer traced (set FogTrace to another value to trace afresh)", kTraceIdleMs / 1000, g_traceWritten, g_traceLeft);
            g_traceLeft = 0;
        }
        Tell();
    }
}
