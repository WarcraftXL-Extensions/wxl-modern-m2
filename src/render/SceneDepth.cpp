// SPDX-License-Identifier: GPL-3.0-or-later
// The world's depth read by a model batch's pixel program (render/SceneDepth.hpp).

#include "render/SceneDepth.hpp"

#include "client/Types.hpp"

#include "wxl/Scene.hpp"
#include "wxl/Service.hpp"
#include "wxl/offsets/CGxDeviceD3d.hpp"
#include "wxl/offsets/CGxTex.hpp"
#include "wxl/offsets/World.hpp"
#include "wxl/offsets/free/G.hpp"

#include <d3d9.h>

namespace wxl_modern_m2::render::scenedepth
{
    using namespace wxl_modern_m2::client;

    namespace
    {
        namespace off = ::wxl::offsets;

        wxl::Service<wxl::Scene> g_scene;
        IDirect3DDevice9* g_device = nullptr;

        /// The client's cache of sampler states (CGxDeviceD3d::DsSet 0x006A3C40: DWORDs at +0x3BC4, checked before each
        /// SetSamplerState) and the entries of a sampler that its texture binding sets (CGxDeviceD3d::ISetTexture
        /// 0x006A4900: slot + 0x02, 0x12, 0x22, 0x32, 0x42, 0x5A); wxl-modern-adt's src/water/WaterDevice.hpp reads the same.
        constexpr uintptr_t kSamplerCacheOffset = off::CGxDeviceD3d::fields::m_deviceStates;
        constexpr uint32_t kSamplerEntries[6] = {0x02, 0x12, 0x22, 0x32, 0x42, 0x5A};
        constexpr uint32_t kUnknown = 0xFFFFFFFFu;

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

        /// Whether the client's cache holds sampler kSampler's texture as sent (not waiting for the next draw).
        bool SlotSettled(CGxDevice* gx)
        {
            const auto which = static_cast<EGxRenderState>(GxRs_Texture0 + kSampler);
            const CGxAppRenderState& app = gx->m_appRenderStates.m_data[which];
            return !app.m_dirty && app.m_value.m_data.p == gx->m_hwRenderStates.m_data[which].m_data.p;
        }

        /// The client's device's pixel rows (its slot 70, ShaderConstantsSet, as lod/Draw.cpp writes the fade's row).
        void PixelRows(uint32_t at, const float* rows, uint32_t count)
        {
            void* device = Gx();
            if (!device)
                return;
            reinterpret_cast<void(__fastcall*)(void*, void*, EGxShTarget, uint32_t, const float*, uint32_t)>(
                (*reinterpret_cast<void* const* const*>(device))[70])(device, nullptr, GxSh_Pixel, at, rows, count);
        }
    }

    const char* MissName(Miss miss)
    {
        switch (miss) {
        case Miss::None: return "none";
        case Miss::NoService: return "no wxl.scene";
        case Miss::NotWorld: return "not the world's scene";
        case Miss::NotValid: return "no readable depth this frame";
        case Miss::NotBound: return "outside the world pass";
        case Miss::NoDevice: return "no device";
        case Miss::SlotBusy: return "sampler 13 busy";
        default: return "?";
        }
    }

    void NewFrame(void* device) { g_device = static_cast<IDirect3DDevice9*>(device); }

    void* Device() { return g_device; }

    bool Readable(const CM2Scene* scene, Reading& at)
    {
        at = Reading{};
        if (!scene || *reinterpret_cast<CM2Scene* const*>(off::World::s_m2Scene) != scene)
            return at.miss = Miss::NotWorld, false;
        if (!g_device) {
            // Stream-based renderer without a Direct3D 9 device: the projection and depth range live on CGxDevice,
            // and the renderer binds its sampled scene depth copy on sampler 13 when GxRs_Texture13 is empty.
            CGxDevice* gx = Gx();
            if (!gx)
                return at.miss = Miss::NoDevice, false;
            if (gx->m_textureTarget[0].m_texture || gx->m_textureTarget[1].m_texture)
                return at.miss = Miss::NotBound, false;
            const uint32_t width = static_cast<uint32_t>(gx->m_defWindowRect.maxX - gx->m_defWindowRect.minX);
            const uint32_t height = static_cast<uint32_t>(gx->m_defWindowRect.maxY - gx->m_defWindowRect.minY);
            const float zMin = gx->m_viewport.m_z.m_l, zMax = gx->m_viewport.m_z.m_h;
            const C44Matrix& proj = gx->m_projNative;
            if (!width || !height || zMax <= zMin || proj.c2 == 0.0f)
                return at.miss = Miss::NotValid, false;
            RowOf(proj.d2, proj.c2, zMin, zMax, width, height, at.row);
            at.frame = static_cast<uint32_t>(gx->m_frameCount);
            return true;
        }
        if (!g_scene)
            return at.miss = Miss::NoService, false;
        const WXL_SceneFrame frame = g_scene->Frame();
        if (!frame.valid || !frame.width || !frame.height || frame.zMax <= frame.zMin)
            return at.miss = Miss::NotValid, false;
        // STARTED and OPAQUE: the INTZ is the bound depth buffer (wxl-modern-scene's Runtime: set at the world pass's start
        // once bound, COMPLETE from the end of the world scene, before it is unbound).
        if (frame.stage != WXL_SCENE_STAGE_STARTED && frame.stage != WXL_SCENE_STAGE_OPAQUE)
            return at.miss = Miss::NotBound, false;
        at.texture = g_scene->DepthTexture();
        if (!at.texture)
            return at.miss = Miss::NotValid, false;
        RowOf(frame.projA, frame.projB, frame.zMin, frame.zMax, frame.width, frame.height, at.row);
        at.frame = frame.frame;
        return true;
    }

    bool Bind(Reading& at)
    {
        CGxDevice* gx = Gx();
        if (!gx || (g_device && !at.texture))
            return at.miss = Miss::NoDevice, false;
        if (!SlotSettled(gx))
            return at.miss = Miss::SlotBusy, false;
        PixelRows(kRowRegister, at.row, 1);
        if (!g_device)
            return true;
        g_device->SetTexture(kSampler, static_cast<IDirect3DBaseTexture9*>(at.texture));
        g_device->SetSamplerState(kSampler, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
        g_device->SetSamplerState(kSampler, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
        g_device->SetSamplerState(kSampler, D3DSAMP_MINFILTER, D3DTEXF_POINT);
        g_device->SetSamplerState(kSampler, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
        g_device->SetSamplerState(kSampler, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
        return true;
    }

    void Restore()
    {
        CGxDevice* gx = Gx();
        if (!gx || !g_device)
            return;
        // The texture the client's sent state names (a texture released before a Reset holds none: the slot left empty).
        const void* sent = gx->m_hwRenderStates.m_data[GxRs_Texture0 + kSampler].m_data.p;
        g_device->SetTexture(kSampler, D3dTexture(sent));
        auto* cache = reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(gx) + kSamplerCacheOffset);
        for (uint32_t entry : kSamplerEntries)
            cache[kSampler + entry] = kUnknown;
    }
}
