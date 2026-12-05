// SPDX-License-Identifier: GPL-3.0-or-later
// Flat spell effects laid on the ground's relief (render/GroundConform.hpp).

#include "render/GroundConform.hpp"

#include "render/BlendModes.hpp"
#include "render/Configuration.hpp"
#include "render/DepthFadeRule.hpp"
#include "render/GroundConformDevice.hpp"
#include "render/GroundConformRule.hpp"
#include "render/Programs.hpp"
#include "render/WorldPass.hpp"

#include "client/Types.hpp"

#include "wxl/GxNative.hpp"
#include "wxl/Hook.hpp"
#include "wxl/Intercept.hpp"
#include "wxl/Log.hpp"
#include "wxl/offsets/CGxDeviceD3d.hpp"
#include "wxl/offsets/CShaderEffect.hpp"
#include "wxl/offsets/free/G.hpp"

#include <windows.h>
#include <d3d9.h>

#include <algorithm>
#include <cstring>
#include <string>
#include <unordered_map>
#include <unordered_set>

namespace wxl_modern_m2::render::groundconform
{
    using namespace wxl_modern_m2::client;
    using namespace device_internal;

    namespace
    {
        namespace off = ::wxl::offsets;

        bool g_on = true;
        double g_flatness = 0.05, g_reach = 2.5;
        uint32_t g_size = 512;

        using DrawBatchFn = void(__fastcall*)(CM2SceneRender* self, void* edx);
        wxl::Hook<DrawBatchFn> g_drawBatch;
        wxl::Interception g_release;
        bool g_installed = false;
        bool g_offscreen = false;

        // --- What is told ---

        struct Counts
        {
            uint64_t models = 0;      ///< distinct laid models drawn (a model counted at its first laid batch of a frame)
            uint64_t batches = 0;     ///< batches laid (each two passes: offscreen and laid)
            uint64_t flat[static_cast<uint32_t>(Flat::Count)] = {};
            double share = 0.0;       ///< the screen's share the laid boxes cover, summed
            uint64_t ticks = 0;       ///< processor time of both passes, the client's offscreen draw included
            uint64_t frames = 0;
        };
        Counts g_minute;
        uint64_t g_minuteStart = 0, g_frequency = 0;
        const CM2Model* g_lastModel = nullptr;
        uint32_t g_lastFrame = 0, g_frame = 0;
        bool g_firstTold = false;

        /// The verdict of a model file (its box), told once; the instance's own (level, attachment) is read each draw.
        struct FileVerdict
        {
            std::string name;   ///< the file's (a shared model freed and another made at its address names another)
            bool spell = false;
            bool flat = false;
            double ratio = 0.0;
        };
        std::unordered_map<const CM2Shared*, FileVerdict> g_files;
        std::unordered_set<std::string> g_told;   ///< "file|what" told once

        bool TellOnce(const char* file, const char* what)
        {
            std::string key = file ? file : "?";
            key += '|';
            key += what;
            return g_told.insert(std::move(key)).second;
        }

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
            const double ms = g_frequency ? static_cast<double>(g_minute.ticks) * 1000.0 / static_cast<double>(g_frequency) / frames : 0.0;
            const auto per = [&](Flat f) { return static_cast<double>(g_minute.flat[static_cast<uint32_t>(f)]) / frames; };
            const double batches = static_cast<double>(g_minute.batches) / frames;
            wxl::Log::Info("models: ground conform: {:.2f} laid models a frame, {:.2f} batches a frame laid (each a {}x{} target cleared "
                           "and drawn, {:.2f} Mtexels a frame, then a box over {:.1f} % of the screen a frame), {:.3f} ms a frame of "
                           "processor time; their batches drawn flat a frame: {:.2f} writing depth, {:.2f} of a blend not carried, "
                           "{:.2f} without colour, {:.2f} under the water's plane, {:.2f} without the world's depth, {:.2f} without "
                           "our device objects ({:.0f} frames; GroundConformEffects {})",
                           static_cast<double>(g_minute.models) / frames, batches, g_size, g_size,
                           batches * g_size * g_size / 1e6, 100.0 * g_minute.share / frames, ms, per(Flat::WritesDepth),
                           per(Flat::Blend), per(Flat::NoColour), per(Flat::ClipPlane), per(Flat::NoDepth), per(Flat::NoDevice),
                           frames, g_on ? "on" : "off");
        }

        void Drawn(Flat why) { ++g_minute.flat[static_cast<uint32_t>(why)]; }

        // --- The draw ---

        /// The file's verdict (spell, flat), made once a shared model.
        const FileVerdict& VerdictOf(const CM2Shared* shared, const M2Data* data)
        {
            auto it = g_files.find(shared);
            if (it != g_files.end() && it->second.name == shared->m_fileName)
                return it->second;
            FileVerdict v;
            v.name = shared->m_fileName;
            v.spell = IsSpell(shared->m_fileName);
            if (v.spell) {
                Box box;
                const CAaBox& e = data->m_bounds.m_extent;
                box.b[0] = e.b.x, box.b[1] = e.b.y, box.b[2] = e.b.z;
                box.t[0] = e.t.x, box.t[1] = e.t.y, box.t[2] = e.t.z;
                v.flat = Flatness(box, v.ratio) && v.ratio <= g_flatness;
            }
            return g_files.insert_or_assign(shared, std::move(v)).first->second;
        }

        void __fastcall DrawBatch(CM2SceneRender* self, void* edx)
        {
            M2Element* element = self->m_curElement;
            if (!g_on || g_offscreen || !element || !element->m_model || !element->m_batch || !element->m_effect ||
                static_cast<uint32_t>(self->m_pass) == 0)
                return g_drawBatch(self, edx);
            CM2Model* model = element->m_model;
            const CM2Shared* shared = model->m_shared;
            const M2Data* data = shared ? shared->m_data : nullptr;
            if (!data || !IsSpell(shared->m_fileName))
                return g_drawBatch(self, edx);
            const uint64_t start = Now();
            const FileVerdict& file = VerdictOf(shared, data);
            const char* name = shared->m_fileName;
            if (!file.flat) {
                if (TellOnce(name, "notflat"))
                    wxl::Log::Info("models: ground conform: {} left: {} (height over width {:.4f}, more than GroundConformFlatness {:.4f})",
                                   name, LeaveName(Leave::NotFlat), file.ratio, g_flatness);
                g_minute.ticks += Now() - start;
                return g_drawBatch(self, edx);
            }
            const auto* scene = self->m_scene;
            Box box;
            const CAaBox& e = data->m_bounds.m_extent;
            box.b[0] = e.b.x, box.b[1] = e.b.y, box.b[2] = e.b.z;
            box.t[0] = e.t.x, box.t[1] = e.t.y, box.t[2] = e.t.z;
            const M4 toView = M4::FromFloats(&model->m_matrixF4.a0);
            const M4 view = M4::FromFloats(&scene->m_view.a0);
            double ratio = 0.0, width = 0.0;
            const Leave leave = Verdict(box, toView, view, model->m_attachParent != nullptr, model->m_attachmentId, g_flatness, ratio, width);
            if (leave != Leave::None) {
                if (TellOnce(name, LeaveName(leave)))
                    wxl::Log::Info("models: ground conform: {} left: {} (height over width {:.4f}, {:.1f} yd wide, {}, level cosine {:.3f})",
                                   name, LeaveName(leave), ratio, width,
                                   model->m_attachParent ? "attached at " + std::to_string(model->m_attachmentId) : std::string("free"),
                                   LevelCosine(toView, view));
                g_minute.ticks += Now() - start;
                return g_drawBatch(self, edx);
            }

            // The batch: blended, no depth written, colour drawn, no water plane.
            const uint32_t materialIndex = element->m_batch->m_materialIndex;
            if (materialIndex >= data->m_materials.m_count) {
                g_minute.ticks += Now() - start;
                return g_drawBatch(self, edx);
            }
            const M2Material& material = reinterpret_cast<const M2Material*>(static_cast<uintptr_t>(data->m_materials.m_offset))[materialIndex];
            const uint32_t state = depthfade::StateOf(static_cast<uint32_t>(self->m_pass), material.m_blendMode, blend::g_premultipliedState);
            const Lay lay = LayOf(state);
            Flat flat = Flat::Count;
            if (!(material.m_flags & 0x10))
                flat = Flat::WritesDepth;
            else if (lay == Lay::None)
                flat = Flat::Blend;
            else if (element->m_flags & 1)
                flat = Flat::NoColour;
            else if (element->m_flags & 2)
                flat = Flat::ClipPlane;
            if (flat != Flat::Count) {
                Drawn(flat);
                if (TellOnce(name, flat == Flat::WritesDepth ? "b-depth" : flat == Flat::Blend ? "b-blend" : "b-other"))
                    wxl::Log::Info("models: ground conform: {}: a batch drawn flat (submesh {}, material flags 0x{:X}, blend {}, device state "
                                   "{}, element flags 0x{:X}): {}",
                                   name, element->m_index, material.m_flags, material.m_blendMode, state, element->m_flags,
                                   flat == Flat::WritesDepth ? "it writes the depth"
                                   : flat == Flat::Blend     ? "its blend reads the scene under it (not carried over by the target)"
                                   : flat == Flat::NoColour  ? "drawn without colour"
                                                             : "clipped by the water's plane");
                g_minute.ticks += Now() - start;
                return g_drawBatch(self, edx);
            }

            wxl::d3d9::SceneDepthReading at;
            bool world = false;
            const char* missing = nullptr;
            if (!worldpass::ReadDepth(scene, at, world, missing)) {
                if (world)
                    Drawn(Flat::NoDepth);
                g_minute.ticks += Now() - start;
                return g_drawBatch(self, edx);
            }
            auto* device = static_cast<IDirect3DDevice9*>(worldpass::Device());
            CGxDevice* gx = Gx();
            const bool nativeMode = !device && configuration::NativeRenderer();
            const char* why = nullptr;
            Passes passes;
            if (!gx || !programs::DeviceRunsShaderModel3() ||
                (nativeMode ? !EnsureNative(gx, g_size, why) : (!device || !Ensure(device, g_size, why))) ||
                !Build(box, toView, g_reach, g_size, passes)) {
                Drawn(Flat::NoDevice);
                if (why && TellOnce("", why))
                    wxl::Log::Warn("models: ground conform: {}: the spell sheets are drawn flat", why);
                g_minute.ticks += Now() - start;
                return g_drawBatch(self, edx);
            }

            const CGxDevice* g = gx;
            const C44Matrix& p = g->m_projNative;
            const float projection[4][4] = {{p.a0, p.b0, p.c0, p.d0}, {p.a1, p.b1, p.c1, p.d1}, {p.a2, p.b2, p.c2, p.d2}, {p.a3, p.b3, p.c3, p.d3}};
            uint64_t before = 0, after = 0;
            bool laid = false;

            if (nativeMode) {
                using SetRtFn = void(__fastcall*)(void*, void*, uint32_t, CGxTex*, uint32_t);
                using ClearFn = void(__fastcall*)(void*, void*, uint32_t, uint32_t);
                const auto setRt = reinterpret_cast<SetRtFn>((*reinterpret_cast<void* const* const*>(gx))[23]);
                const auto clear = reinterpret_cast<ClearFn>((*reinterpret_cast<void* const* const*>(gx))[39]);
                CGxTex* const savedColor = gx->m_textureTarget[0].m_texture;
                const uint32_t savedPlane = gx->m_textureTarget[0].m_plane;
                const CBoundingBox savedVp = gx->m_viewport;
                gx->m_viewport = {{0.0f, 1.0f}, {0.0f, 1.0f}, {0.0f, 1.0f}};
                setRt(gx, nullptr, 0, g_dev.gxTarget, 0);
                clear(gx, nullptr, 3, 0);
                VertexRows(2, &passes.projection[0][0], 4);
                g_offscreen = true;
                before = Now();
                g_drawBatch(self, edx);
                after = Now();
                g_offscreen = false;
                gx->m_viewport = savedVp;
                setRt(gx, nullptr, 0, savedColor, savedPlane);
                gx->m_scissorRectDirty = 1;
                reinterpret_cast<off::CShaderEffect::UpdateProjMatrixFn>(off::CShaderEffect::UpdateProjMatrix)();

                M4 invProj{};
                if (Inverse(M4::FromFloats(&gx->m_projNative.a0), invProj)) {
                    float params[12][4] = {
                        {at.row[0], at.row[1], at.row[2], at.row[3]},
                        {passes.frame[0][0], passes.frame[0][1], passes.frame[0][2], passes.frame[0][3]},
                        {passes.frame[1][0], passes.frame[1][1], passes.frame[1][2], passes.frame[1][3]},
                        {passes.frame[2][0], passes.frame[2][1], passes.frame[2][2], passes.frame[2][3]},
                        {passes.up[0], passes.up[1], passes.up[2], lay == Lay::Over ? 1.0f : 0.0f},
                        {0.3f, 1.0f / 0.25f, 0.25f, 0.0f},
                        {}, {}, {}, {},
                        {gx->m_viewport.m_x.m_l, 1.0f - gx->m_viewport.m_y.m_h,
                         gx->m_viewport.m_x.m_h - gx->m_viewport.m_x.m_l,
                         gx->m_viewport.m_y.m_h - gx->m_viewport.m_y.m_l},
                        {0.0f, 0.0f, 0.0f, 0.0f}
                    };
                    for (int r = 0; r < 4; ++r)
                        for (int c = 0; c < 4; ++c)
                            params[6 + r][c] = static_cast<float>(invProj.m[r][c]);
                    const WXL_GxNativeInput input = {WXL_GX_NATIVE_INPUT_GX_TEXTURE, WXL_GX_NATIVE_SAMPLER_LINEAR_CLAMP, g_dev.gxTarget, 0};
                    WXL_GxNativePass pass = wxl::GxNative::Make("wxl-modern-m2/groundconform", params, sizeof params);
                    pass.flags = WXL_GX_NATIVE_READS_SCENE | WXL_GX_NATIVE_READS_DEPTH;
                    pass.inputs = &input;
                    pass.inputCount = 1;
                    laid = configuration::Native()->Pass(pass) == WXL_GX_NATIVE_OK;
                }
            } else {
                // 1. Offscreen: the client's draw of the batch into our target, seen from above. A viewport the client has not
                // sent yet is sent first: its draw sends a dirty one (CGxDeviceD3d::IStateSync 0x006A5940), which would leave
                // our target's.
                if (gx->m_viewportDirty)
                    reinterpret_cast<void(__fastcall*)(void*, void*)>(kIXformSetViewport)(gx, nullptr);
                IDirect3DSurface9* savedTarget = nullptr;
                IDirect3DSurface9* savedDepth = nullptr;
                device->GetRenderTarget(0, &savedTarget);
                device->GetDepthStencilSurface(&savedDepth);
                device->SetRenderTarget(0, g_dev.targetSurface);
                device->SetDepthStencilSurface(g_dev.depth);
                device->Clear(0, nullptr, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, 0, 1.0f, 0);
                VertexRows(2, &passes.projection[0][0], 4);
                g_offscreen = true;
                before = Now();
                g_drawBatch(self, edx);
                after = Now();
                g_offscreen = false;
                device->SetRenderTarget(0, savedTarget);
                device->SetDepthStencilSurface(savedDepth);
                if (savedTarget)
                    savedTarget->Release();
                if (savedDepth)
                    savedDepth->Release();
                // SetRenderTarget set the viewport and the scissor to the whole target: the client's sent again (its scissor at
                // its next draw), its projection rows written again into its cache (sent at its next draw).
                reinterpret_cast<void(__fastcall*)(void*, void*)>(kIXformSetViewport)(gx, nullptr);
                gx->m_scissorRectDirty = 1;
                reinterpret_cast<off::CShaderEffect::UpdateProjMatrixFn>(off::CShaderEffect::UpdateProjMatrix)();

                // 2. Laid over the scene: our box, between a captured and applied state block.
                if (SUCCEEDED(g_dev.block->Capture())) {
                    device->SetRenderState(D3DRS_ZENABLE, FALSE);
                    device->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
                    device->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
                    device->SetRenderState(D3DRS_STENCILENABLE, FALSE);
                    device->SetRenderState(D3DRS_SCISSORTESTENABLE, FALSE);
                    device->SetRenderState(D3DRS_FOGENABLE, FALSE);
                    device->SetRenderState(D3DRS_SRGBWRITEENABLE, FALSE);
                    device->SetRenderState(D3DRS_CLIPPLANEENABLE, 0);
                    device->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
                    device->SetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID);
                    device->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
                    device->SetRenderState(D3DRS_SEPARATEALPHABLENDENABLE, FALSE);
                    device->SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
                    device->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_ONE);
                    device->SetRenderState(D3DRS_DESTBLEND, lay == Lay::Add ? D3DBLEND_ONE : D3DBLEND_INVSRCALPHA);
                    device->SetRenderState(D3DRS_COLORWRITEENABLE, D3DCOLORWRITEENABLE_RED | D3DCOLORWRITEENABLE_GREEN | D3DCOLORWRITEENABLE_BLUE);
                    device->SetVertexDeclaration(g_dev.decl);
                    device->SetVertexShader(g_dev.vs);
                    device->SetPixelShader(g_dev.ps);
                    device->SetVertexShaderConstantF(0, &projection[0][0], 4);
                    // Ramps chosen by measurement: full on what faces up past 0.55 (57 degrees of slope), none under 0.3 (72);
                    // the last quarter of the reach fades out.
                    const float rows[6][4] = {{at.row[0], at.row[1], at.row[2], at.row[3]},
                                              {passes.frame[0][0], passes.frame[0][1], passes.frame[0][2], passes.frame[0][3]},
                                              {passes.frame[1][0], passes.frame[1][1], passes.frame[1][2], passes.frame[1][3]},
                                              {passes.frame[2][0], passes.frame[2][1], passes.frame[2][2], passes.frame[2][3]},
                                              {passes.up[0], passes.up[1], passes.up[2], lay == Lay::Over ? 1.0f : 0.0f},
                                              {0.3f, 1.0f / 0.25f, 0.25f, 0.0f}};
                    device->SetPixelShaderConstantF(0, &rows[0][0], 6);
                    device->SetTexture(0, at.texture);
                    device->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
                    device->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
                    device->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_POINT);
                    device->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
                    device->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
                    device->SetSamplerState(0, D3DSAMP_SRGBTEXTURE, FALSE);
                    device->SetTexture(1, g_dev.target);
                    device->SetSamplerState(1, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
                    device->SetSamplerState(1, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
                    device->SetSamplerState(1, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
                    device->SetSamplerState(1, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
                    device->SetSamplerState(1, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
                    device->SetSamplerState(1, D3DSAMP_SRGBTEXTURE, FALSE);
                    laid = SUCCEEDED(device->DrawPrimitiveUP(D3DPT_TRIANGLELIST, passes.triangles, passes.corners, sizeof passes.corners[0]));
                    device->SetTexture(0, nullptr);
                    device->SetTexture(1, nullptr);
                    g_dev.block->Apply();
                }
            }

            ++g_minute.batches;
            if (model != g_lastModel || g_lastFrame != g_frame) {
                ++g_minute.models;
                g_lastModel = model;
                g_lastFrame = g_frame;
            }
            g_minute.share += ScreenShare(passes, projection);
            g_minute.ticks += (Now() - start);
            if (TellOnce(name, "laid"))
                wxl::Log::Info("models: ground conform: {} laid on the ground (box {:.1f} x {:.1f} yd, height over width {:.4f}, {}, level "
                               "cosine {:.3f}, reach {:.1f} yd under and {:.1f} over; first batch: submesh {}, material flags 0x{:X}, blend {}, device state {}, "
                               "laid {}){}",
                               name, passes.width, passes.depth, ratio,
                               model->m_attachParent ? "attached at its base (" + std::to_string(model->m_attachmentId) + ")" : std::string("free"),
                               LevelCosine(toView, view), passes.under, passes.over, element->m_index, material.m_flags, material.m_blendMode, state,
                               lay == Lay::Add ? "added" : "over", laid ? "" : " - the lay draw was refused");
            if (!g_firstTold) {
                g_firstTold = true;
                wxl::Log::Info("models: ground conform: first batch laid: offscreen {:.3f} ms (the client's draw into a {}x{} target), the "
                               "box {} triangles; the world's depth {:.3f} / (raw - {:.5f}) yd",
                               g_frequency ? static_cast<double>(after - before) * 1000.0 / static_cast<double>(g_frequency) : 0.0,
                               g_size, g_size, passes.triangles, at.row[0], at.row[1]);
            }
        }
    }

    void Configure(bool on, float flatness, float reach, int resolution)
    {
        const uint32_t size = static_cast<uint32_t>(std::clamp(resolution, 128, 2048));
        const bool changed = on != g_on || flatness != g_flatness || reach != g_reach || size != g_size;
        g_on = on;
        g_flatness = std::clamp(static_cast<double>(flatness), 0.0001, 1.0);
        g_reach = std::clamp(static_cast<double>(reach), 0.1, 50.0);
        g_size = size;
        if (changed || !g_installed) {
            g_files.clear();   // the flatness may have changed
            wxl::Log::Info("models: ground conform {} (GroundConformEffects; GroundConformFlatness {:.4f}, GroundConformReach {:.1f} yd, "
                           "GroundConformResolution {}; not confirmed: which models retail lays on the ground, the reach, the ramps)",
                           on ? "on: the flat spell sheets at a unit's feet or base are laid over the ground's relief"
                              : "off: the flat spell sheets are drawn flat, as the client draws them",
                           g_flatness, g_reach, g_size);
        }
    }

    bool Install()
    {
        if (g_installed)
            return true;
        LARGE_INTEGER f;
        QueryPerformanceFrequency(&f);
        g_frequency = static_cast<uint64_t>(f.QuadPart);
        // Inside the level-of-detail draw (lod/Draw.cpp, -10: the level's buffers in place), outside the depth fade (-5):
        // the offscreen draw passes through the depth fade, which leaves it alone (Offscreen).
        g_installed = g_drawBatch.Attach("CM2SceneRender::DrawBatch", &DrawBatch, -7);
        if (!g_installed) {
            wxl::Log::Warn("models: CM2SceneRender::DrawBatch not followed: the flat spell sheets are drawn flat");
            return false;
        }
        // The client releases its device resources before a Reset (CGxDeviceD3d::IReleaseD3dResources): ours go first.
        g_release = wxl::Intercept<off::CGxDeviceD3d::IReleaseD3dResourcesFn, off::CGxDeviceD3d::IReleaseD3dResources>().Before(
            [](auto&) { DeviceLost(); });
        if (!g_release)
            wxl::Log::Warn("models: ground conform: CGxDeviceD3d::IReleaseD3dResources not intercepted: the target goes at OnDeviceLost only");
        return true;
    }

    void NewFrame()
    {
        if (!g_installed)
            return;
        ++g_frame;
        const uint64_t now = Now();
        if (!g_minuteStart)
            g_minuteStart = now;
        ++g_minute.frames;
        if (g_frequency && now - g_minuteStart >= 60 * g_frequency) {
            if (g_minute.batches || g_on)
                Tell();
            g_minute = Counts{};
            g_minuteStart = now;
        }
    }

    bool Offscreen() { return g_offscreen; }

    void DeviceLost() { ReleaseDefault(); }
}
