// SPDX-License-Identifier: GPL-3.0-or-later
// The depth fade of the models' blended batches (render/DepthFade.hpp).

#include "render/DepthFade.hpp"

#include "render/BlendModes.hpp"
#include "render/Combiner.hpp"
#include "render/DepthFadeRule.hpp"
#include "render/GroundConform.hpp"
#include "render/Programs.hpp"
#include "render/Twin.hpp"
#include "render/WorldPass.hpp"

#include "client/Types.hpp"

#include "wxl/Hook.hpp"
#include "wxl/Log.hpp"
#include "wxl/offsets/CGxDeviceD3d.hpp"
#include "wxl/offsets/CGxShader.hpp"
#include "wxl/offsets/CGxTex.hpp"
#include "wxl/offsets/CShaderEffect.hpp"
#include "wxl/offsets/free/G.hpp"

#include <windows.h>
#include <d3d9.h>

#include <algorithm>
#include <cstring>
#include <map>
#include <new>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <cctype>

namespace wxl_modern_m2::render::depthfade
{
    using namespace wxl_modern_m2::client;

    namespace
    {
        namespace off = ::wxl::offsets;

        bool g_on = true;
        float g_scale = 1.0f, g_exponent = 1.0f;
        int g_models = 1;
        bool g_attached = true;
        bool g_modelsTold = false;

        using DrawBatchFn = void(__fastcall*)(CM2SceneRender* self, void* edx);
        wxl::Hook<DrawBatchFn> g_drawBatch;
        bool g_installed = false;

        // --- The twins: ours alone, outside the client's effect manager, as lod/Effects.cpp keeps the fade's ---

        struct Twin
        {
            CShaderEffect* effect = nullptr;
            const CGxShader* vertex = nullptr;   ///< the original's first programs when it was made (an effect freed and
            const CGxShader* pixel = nullptr;    ///< another made at its address names others)
            bool fading = false;                 ///< the original is a level cross-fade's twin (its row at c15 is set)
        };
        std::unordered_map<const CShaderEffect*, Twin> g_twins;
        std::map<std::string, uint64_t> g_without;   ///< the effects without a twin, by "vertex family / combiner"

        const char* KeyOf(const CGxShader* shader)
        {
            return shader ? *reinterpret_cast<const char* const*>(reinterpret_cast<const uint8_t*>(shader) + off::CGxShader::fields::m_key_m_str)
                          : nullptr;
        }

        void Release(CGxShader** slot)
        {
            void* device = *reinterpret_cast<void**>(off::g_theGxDevicePtr);
            if (!device || !*reinterpret_cast<const int32_t*>(off::CShaderEffect::s_enableShaders))
                return;
            reinterpret_cast<void(__fastcall*)(void*, void*, CGxShader**)>(
                (*reinterpret_cast<void* const* const*>(device))[off::CGxDeviceD3d::vftable_slot::ShaderDestroy])(device, nullptr, slot);
        }

        /// A twin given back when its effect's address names another effect: kept until then (CShaderEffect::s_curEffect
        /// may still name the last twin drawn, so none is freed at a world change; each holds its programs, a few hundred
        /// at most).
        void Free(Twin& t)
        {
            if (!t.effect)
                return;
            if (*reinterpret_cast<CShaderEffect* const*>(off::CShaderEffect::s_curEffect) == t.effect)
                return;   // still the current effect: kept (its programs held) rather than freed under the client
            render::fadetwin::ReleaseTwin(*t.effect, &Release);
            ::operator delete(t.effect);
            t.effect = nullptr;
        }

        CShaderEffect* MakeTwin(CShaderEffect* effect, std::string& why, bool& fading)
        {
            char vertex[render::combiner::kCombinerNameSize] = {}, pixel[render::combiner::kCombinerNameSize] = {};
            render::combiner::FamilyOf(KeyOf(effect->m_vertexShaders[0]), vertex);
            render::combiner::FamilyOf(KeyOf(effect->m_pixelShaders[0]), pixel);
            why = std::string(vertex[0] ? vertex : "?") + " / " + (pixel[0] ? pixel : "?");
            CombinerPart(pixel, &fading);
            char family[96];
            if (!FamilyFor(pixel, ViewSetsOf(vertex), family))
                return nullptr;
            void* const* programs = programs::PixelFamily(family, nullptr, "its batches are drawn without the depth fade");
            if (!programs)
                return nullptr;
            void* memory = ::operator new(sizeof(CShaderEffect), std::nothrow);
            if (!memory)
                return nullptr;
            std::memset(memory, 0, sizeof(CShaderEffect));
            auto* twin = static_cast<CShaderEffect*>(memory);
            if (!CopyDepthTwin(*twin, *effect, programs)) {
                ::operator delete(memory);
                return nullptr;
            }
            return twin;
        }

        const Twin* TwinOf(CShaderEffect* effect)
        {
            if (!effect || !*reinterpret_cast<const int32_t*>(off::CShaderEffect::s_enableShaders) || !programs::DeviceRunsShaderModel3())
                return nullptr;
            const auto it = g_twins.find(effect);
            if (it != g_twins.end()) {
                if (it->second.vertex == effect->m_vertexShaders[0] && it->second.pixel == effect->m_pixelShaders[0])
                    return it->second.effect ? &it->second : nullptr;
                Free(it->second);
                g_twins.erase(it);
            }
            std::string why;
            bool fading = false;
            CShaderEffect* twin = MakeTwin(effect, why, fading);
            if (!twin && g_without[why]++ == 0)
                wxl::Log::Info("models: depth fade: no program for the effect {}: its blended batches are drawn without the fade", why);
            const auto made = g_twins.emplace(effect, Twin{twin, effect->m_vertexShaders[0], effect->m_pixelShaders[0], fading});
            return twin ? &made.first->second : nullptr;
        }

        // --- The counts ---

        struct Counts
        {
            uint64_t faded = 0;
            uint64_t skipped[static_cast<uint32_t>(Skip::Count)] = {};
            uint64_t ticks = 0;   ///< the processor time of our part of the draws (QueryPerformanceCounter)
            uint64_t frames = 0;
        };
        Counts g_minute;
        uint64_t g_minuteStart = 0;
        uint64_t g_frequency = 0;
        bool g_firstTold = false;

        uint64_t Now()
        {
            LARGE_INTEGER t;
            QueryPerformanceCounter(&t);
            return static_cast<uint64_t>(t.QuadPart);
        }

        void Tell()
        {
            if (!g_minute.frames)
                return;
            const double frames = static_cast<double>(g_minute.frames);
            const double us = g_frequency ? static_cast<double>(g_minute.ticks) * 1e6 / static_cast<double>(g_frequency) / frames : 0.0;
            const auto per = [&](Skip s) { return static_cast<double>(g_minute.skipped[static_cast<uint32_t>(s)]) / frames; };
            wxl::Log::Info("models: depth fade: {:.1f} blended batches a frame faded, {:.3f} ms a frame of processor time for them; "
                           "not faded a frame: {:.1f} of a model kind left out (DepthFadeModels {}), {:.1f} attached (DepthFadeAttached), "
                           "{:.1f} writing depth, {:.1f} without colour, {:.1f} without a program, {:.1f} without the world's depth, "
                           "{:.1f} sampler busy ({:.0f} frames; DepthFade {}, scale {:.2f}/yd, exponent {:.2f})",
                           static_cast<double>(g_minute.faded) / frames, us / 1000.0, per(Skip::ModelKind), g_models, per(Skip::Attached),
                           per(Skip::WritesDepth), per(Skip::NoColour), per(Skip::NoTwin), per(Skip::NoDepth), per(Skip::SlotBusy), frames,
                           g_on ? "on" : "off", g_scale, g_exponent);
        }

        // --- The trace (DepthFadeTrace): each batch of the models named, once, with what the fade did ---

        std::vector<std::string> g_traceNames;
        std::unordered_set<uint64_t> g_traced;
        uint32_t g_traceLines = 0;
        constexpr uint32_t kTraceLines = 400;

        bool Traced(const char* file)
        {
            if (g_traceNames.empty() || g_traceLines >= kTraceLines || !file)
                return false;
            std::string lower(file);
            for (char& c : lower)
                c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            for (const std::string& part : g_traceNames)
                if (lower.find(part) != std::string::npos)
                    return true;
            return false;
        }

        void Trace(const CM2Shared* shared, const M2Element* element, const M2Material& material, uint32_t pass, uint32_t state,
                   const char* verdict)
        {
            if (!Traced(shared->m_fileName))
                return;
            const uint64_t key = (static_cast<uint64_t>(reinterpret_cast<uintptr_t>(shared)) << 24) ^
                                 static_cast<uint64_t>(reinterpret_cast<uintptr_t>(element->m_batch)) ^ (static_cast<uint64_t>(pass) << 60);
            if (!g_traced.insert(key).second)
                return;
            ++g_traceLines;
            const CShaderEffect* effect = element->m_effect;
            const char* vertex = effect ? KeyOf(effect->m_vertexShaders[element->m_vertexPermute < 90 ? element->m_vertexPermute : 0]) : nullptr;
            const char* pixel = effect ? KeyOf(effect->m_pixelShaders[element->m_pixelPermute < 16 ? element->m_pixelPermute : 0]) : nullptr;
            wxl::Log::Info("models: depth fade trace: {}{} batch of shader 0x{:X} (element index 0x{:X}), pass {}, material flags 0x{:X} "
                           "blend {} (state {}), element flags 0x{:X}, alpha {:.2f}, effect {} / {}: {}",
                           static_cast<const char*>(shared->m_fileName), element->m_model->m_attachParent ? " (attached)" : "",
                           static_cast<uint32_t>(element->m_batch->m_shader),
                           static_cast<uint32_t>(element->m_index), pass, material.m_flags, material.m_blendMode, state, element->m_flags,
                           element->m_alpha, vertex ? vertex : "?", pixel ? pixel : "?", verdict);
        }

        // --- The draw ---

        void PixelRows(uint32_t at, const float* rows, uint32_t count)
        {
            void* device = *reinterpret_cast<void**>(off::g_theGxDevicePtr);
            if (!device)
                return;
            reinterpret_cast<void(__fastcall*)(void*, void*, EGxShTarget, uint32_t, const float*, uint32_t)>(
                (*reinterpret_cast<void* const* const*>(device))[70])(device, nullptr, GxSh_Pixel, at, rows, count);
        }

        CGxDevice* Gx() { return *reinterpret_cast<CGxDevice**>(off::g_theGxDevicePtr); }

        /// The Direct3D texture of a client texture as CGxDeviceD3d::ISetTexture binds it (CGxTex +0x38), none while it
        /// waits to be made again after a Reset (+0x5B: +0x38 is then the device's default CGxTex, no Direct3D texture).
        IDirect3DBaseTexture9* D3dTexture(const void* texture)
        {
            const auto* bytes = static_cast<const uint8_t*>(texture);
            if (!bytes || bytes[off::CGxTex::fields::m_needsCreation])
                return nullptr;
            return *reinterpret_cast<IDirect3DBaseTexture9* const*>(bytes + off::CGxTex::fields::m_apiSpecificData);
        }

        /// The client's sent state of the depth's sampler.
        EGxRenderState DepthSamplerState() { return static_cast<EGxRenderState>(GxRs_Texture0 + wxl::d3d9::kSceneDepthSampler); }

        /// Whether the client's cache holds the depth's sampler's texture as sent (not waiting for the next draw).
        bool SlotSettled(CGxDevice* gx)
        {
            const EGxRenderState which = DepthSamplerState();
            const CGxAppRenderState& app = gx->m_appRenderStates.m_data[which];
            return !app.m_dirty && app.m_value.m_data.p == gx->m_hwRenderStates.m_data[which].m_data.p;
        }

        /// The depth's row at programs::kDepthRowRegister (through the client's device, whose cache of pixel rows then holds
        /// it) and, under Direct3D 9, the texture on the SDK's sampler. False, nothing bound, without a device or a texture,
        /// or when the client has a texture for that sampler not sent yet (left to it).
        bool BindDepth(const wxl::d3d9::SceneDepthReading& at)
        {
            CGxDevice* gx = Gx();
            auto* device = static_cast<IDirect3DDevice9*>(worldpass::Device());
            if (!gx || (device && !at.texture) || !SlotSettled(gx))
                return false;
            PixelRows(programs::kDepthRowRegister, at.row, 1);
            return !device || wxl::d3d9::BindSceneDepth(device, at.texture);
        }

        /// The depth's sampler given back as the client's cache holds it (Direct3D 9 only: the stream renderer binds its own).
        void GiveBackDepth()
        {
            CGxDevice* gx = Gx();
            auto* device = static_cast<IDirect3DDevice9*>(worldpass::Device());
            if (!gx || !device)
                return;
            // The texture the client's sent state names (a texture released before a Reset holds none: the slot left empty).
            const void* sent = gx->m_hwRenderStates.m_data[DepthSamplerState()].m_data.p;
            wxl::d3d9::GiveBackSampler(device, D3dTexture(sent), wxl::d3d9::ClientSamplerStates(gx));
        }

        void Skipped(Skip why) { ++g_minute.skipped[static_cast<uint32_t>(why)]; }

        void __fastcall DrawBatch(CM2SceneRender* self, void* edx)
        {
            M2Element* element = self->m_curElement;
            // A batch drawn seen from above into the ground conform's target (render/GroundConform.hpp) is no screen's.
            if (!g_on || !element || !element->m_model || !element->m_batch || !element->m_effect || groundconform::Offscreen())
                return g_drawBatch(self, edx);
            const uint64_t start = Now();
            const CM2Shared* shared = element->m_model->m_shared;
            const M2Data* data = shared ? shared->m_data : nullptr;
            const uint32_t materialIndex = element->m_batch->m_materialIndex;
            if (!data || materialIndex >= data->m_materials.m_count)
                return g_drawBatch(self, edx);
            // M2Array's offset is a pointer once the model is loaded (CM2SceneRender::DrawBatch's own read).
            const M2Material& material = reinterpret_cast<const M2Material*>(static_cast<uintptr_t>(data->m_materials.m_offset))[materialIndex];
            const uint32_t pass = static_cast<uint32_t>(self->m_pass);
            const uint32_t state = StateOf(pass, material.m_blendMode, blend::g_premultipliedState);
            Skip skip = Skip::Count;
            if (!Eligible(pass, material.m_flags, element->m_flags, state, skip)) {
                if (skip != Skip::Pass0 && skip != Skip::Opaque)
                    Skipped(skip);
                Trace(shared, element, material, pass, state,
                      skip == Skip::Pass0         ? "not faded: the opaque pass"
                      : skip == Skip::Opaque      ? "not faded: an opaque blend state"
                      : skip == Skip::WritesDepth ? "not faded: its material writes the depth (no flag 0x10)"
                                                  : "not faded: drawn without colour");
                g_minute.ticks += Now() - start;
                return g_drawBatch(self, edx);
            }
            // The models DepthFadeModels and DepthFadeAttached leave out (retail's choice is its processor's, not confirmed).
            if (!ModelFaded(g_models, KindOfModel(shared->m_fileName))) {
                Skipped(Skip::ModelKind);
                Trace(shared, element, material, pass, state, "not faded: a model kind DepthFadeModels leaves out");
                g_minute.ticks += Now() - start;
                return g_drawBatch(self, edx);
            }
            if (!g_attached && element->m_model->m_attachParent) {
                Skipped(Skip::Attached);
                Trace(shared, element, material, pass, state, "not faded: attached to another model (DepthFadeAttached off)");
                g_minute.ticks += Now() - start;
                return g_drawBatch(self, edx);
            }
            wxl::d3d9::SceneDepthReading at;
            bool world = false;
            const char* why = nullptr;
            if (!worldpass::ReadDepth(self->m_scene, at, world, why)) {
                // An interface model is no world batch: not counted.
                if (world)
                    Skipped(Skip::NoDepth);
                Trace(shared, element, material, pass, state, why);
                g_minute.ticks += Now() - start;
                return g_drawBatch(self, edx);
            }
            CShaderEffect* original = element->m_effect;
            const Twin* twin = TwinOf(original);
            if (!twin) {
                Skipped(Skip::NoTwin);
                Trace(shared, element, material, pass, state, "not faded: no program for its effect");
                g_minute.ticks += Now() - start;
                return g_drawBatch(self, edx);
            }
            if (!BindDepth(at)) {
                Skipped(Skip::SlotBusy);
                Trace(shared, element, material, pass, state, "not faded: sampler 13 busy");
                g_minute.ticks += Now() - start;
                return g_drawBatch(self, edx);
            }
            const Kind kind = KindOf(state);
            const float fade[4] = {g_scale, g_exponent, kind.alpha, kind.colour};
            const float neutral[4] = {kind.neutral, kind.neutral, kind.neutral, 0.0f};
            PixelRows(programs::kDepthFadeRegister, fade, 1);
            PixelRows(programs::kDepthNeutralRegister, neutral, 1);
            // Our programs carry the level cross-fade's test: a batch outside a cross-fade keeps every pixel (lod/Draw.cpp
            // writes the row of a cross-fade's batch before this).
            if (!twin->fading) {
                const float keepAll[4] = {0.0f, 0.0f, 0.0f, 0.0f};
                PixelRows(programs::kFadeRegister, keepAll, 1);
            }
            Trace(shared, element, material, pass, state, twin->fading ? "faded (a level cross-fade's batch)" : "faded");
            ++g_minute.faded;
            if (!g_firstTold) {
                g_firstTold = true;
                wxl::Log::Info("models: depth fade: first batch faded ({}, material flags 0x{:X}, blend {}, pass {}): the world's depth "
                               "read on sampler 13 ({:.3f} / (raw - {:.5f}) yd)",
                               static_cast<const char*>(shared->m_fileName), material.m_flags, material.m_blendMode, pass, at.row[0], at.row[1]);
            }
            element->m_effect = twin->effect;
            const uint64_t before = Now();
            g_drawBatch(self, edx);
            const uint64_t after = Now();
            element->m_effect = original;
            GiveBackDepth();
            g_minute.ticks += (before - start) + (Now() - after);
        }
    }

    void Configure(bool on, float scale, float exponent, const char* trace)
    {
        std::vector<std::string> names;
        for (const char* p = trace ? trace : ""; *p;) {
            std::string part;
            while (*p && *p != ',')
                part += static_cast<char>(std::tolower(static_cast<unsigned char>(*p++)));
            if (*p == ',')
                ++p;
            while (!part.empty() && part.front() == ' ')
                part.erase(part.begin());
            while (!part.empty() && part.back() == ' ')
                part.pop_back();
            if (!part.empty())
                names.push_back(part);
        }
        if (names != g_traceNames) {
            g_traceNames = names;
            g_traced.clear();
            g_traceLines = 0;
            if (!g_traceNames.empty())
                wxl::Log::Info("models: depth fade trace on for the models named \"{}\" (DepthFadeTrace): each batch once, at most {} lines",
                               trace, kTraceLines);
        }
        const bool changed = on != g_on || scale != g_scale || exponent != g_exponent;
        g_on = on;
        g_scale = std::max(scale, 0.001f);
        g_exponent = std::max(exponent, 0.01f);
        if (changed || !g_installed)
            wxl::Log::Info("models: depth fade {} (DepthFade; DepthFadeScale {:.2f} per yard: full at {:.2f} yd from what is behind; "
                           "DepthFadeExponent {:.2f}; retail's are chosen by its processor code, not confirmed)",
                           on ? "on: the blended batches that write no depth fade where they near the world behind them"
                              : "off: the blended batches cut where they enter the world",
                           g_scale, 1.0f / g_scale, g_exponent);
    }

    void ConfigureModels(int mode, bool attached)
    {
        if (g_modelsTold && mode == g_models && attached == g_attached)
            return;
        g_modelsTold = true;
        g_models = mode;
        g_attached = attached;
        wxl::Log::Info("models: depth fade on the batches of {}{} (DepthFadeModels {}, DepthFadeAttached {}; no field of the "
                       "data tells the batches retail fades)",
                       mode <= 0 ? "every world model" : mode == 1 ? "spell, particle and doodad models (spells\\, particles\\, world\\)"
                                                       : "spell and particle models (spells\\, particles\\)",
                       attached ? ", attached to a unit or not" : ", not attached to another model", mode, attached ? "on" : "off");
    }

    bool Install()
    {
        if (g_installed)
            return true;
        LARGE_INTEGER f;
        QueryPerformanceFrequency(&f);
        g_frequency = static_cast<uint64_t>(f.QuadPart);
        // Inside the level-of-detail draw (lod/Draw.cpp, -10: the level's buffers in place), outside the wide-index one.
        g_installed = g_drawBatch.Attach("CM2SceneRender::DrawBatch", &DrawBatch, -5);
        if (!g_installed)
            wxl::Log::Warn("models: CM2SceneRender::DrawBatch not followed: the blended batches are drawn without the depth fade");
        return g_installed;
    }

    void NewFrame()
    {
        if (!g_installed)
            return;
        const uint64_t now = Now();
        if (!g_minuteStart)
            g_minuteStart = now;
        ++g_minute.frames;
        if (g_frequency && now - g_minuteStart >= 60 * g_frequency) {
            Tell();
            g_minute = Counts{};
            g_minuteStart = now;
        }
    }
}
