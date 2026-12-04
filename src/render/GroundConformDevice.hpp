// SPDX-License-Identifier: GPL-3.0-or-later
// The device side of GroundConform (render/GroundConform.cpp): the Direct3D 9 render target, depth surface, state block
// and programs, or the stream renderer's CGxTex target and wxl.gxnative pass ("wxl-modern-m2/groundconform").

#pragma once

#include "api/GxNative.hpp"
#include "client/Types.hpp"
#include "render/GroundConformRule.hpp"
#include "render/Programs.hpp"
#include "render/SceneDepth.hpp"

#include "wxl/offsets/CGxDeviceD3d.hpp"
#include "wxl/offsets/CGxDeviceD3d9Ex.hpp"
#include "wxl/offsets/CGxTexFlags.hpp"
#include "wxl/offsets/CShaderEffect.hpp"
#include "wxl/offsets/free/G.hpp"

#include <windows.h>
#include <d3d9.h>

#include <cstring>

namespace wxl_modern_m2::render::groundconform::device_internal
{
    using namespace wxl_modern_m2::client;
    namespace off = ::wxl::offsets;

    constexpr uintptr_t kIXformSetViewport = off::CGxDeviceD3d::IXformSetViewport;

    struct Device
    {
        IDirect3DDevice9* device = nullptr;
        IDirect3DTexture9* target = nullptr;
        IDirect3DSurface9* targetSurface = nullptr;
        IDirect3DSurface9* depth = nullptr;
        IDirect3DStateBlock9* block = nullptr;
        IDirect3DVertexShader9* vs = nullptr;
        IDirect3DPixelShader9* ps = nullptr;
        IDirect3DVertexDeclaration9* decl = nullptr;
        CGxTex* gxTarget = nullptr;
        uint32_t size = 0;
        bool broken = false;
    };

    inline Device g_dev;
    inline wxl::Service<GxNative> g_native;

    template <class T>
    void SafeRelease(T*& p)
    {
        if (p)
            p->Release();
        p = nullptr;
    }

    inline CGxDevice* Gx() { return *reinterpret_cast<CGxDevice**>(off::g_theGxDevicePtr); }

    inline void VertexRows(uint32_t at, const float* rows, uint32_t count)
    {
        void* device = Gx();
        if (!device)
            return;
        reinterpret_cast<void(__fastcall*)(void*, void*, EGxShTarget, uint32_t, const float*, uint32_t)>(
            (*reinterpret_cast<void* const* const*>(device))[off::CGxDeviceD3d::vftable_slot::ShaderConstantsSet])(
            device, nullptr, GxSh_Vertex, at, rows, count);
    }

    inline void ReleaseDefault()
    {
        SafeRelease(g_dev.targetSurface);
        SafeRelease(g_dev.target);
        SafeRelease(g_dev.depth);
        SafeRelease(g_dev.block);
        if (g_dev.gxTarget) {
            if (void* gx = *reinterpret_cast<void**>(off::g_theGxDevicePtr)) {
                reinterpret_cast<void(__fastcall*)(void*, void*, CGxTex*)>(
                    (*reinterpret_cast<void* const* const*>(gx))[58])(gx, nullptr, g_dev.gxTarget);
            }
            g_dev.gxTarget = nullptr;
        }
        g_dev.size = 0;
    }

    inline void ReleaseAll()
    {
        ReleaseDefault();
        SafeRelease(g_dev.vs);
        SafeRelease(g_dev.ps);
        SafeRelease(g_dev.decl);
        g_dev.device = nullptr;
        g_dev.broken = false;
    }

    inline bool Ensure(IDirect3DDevice9* device, uint32_t targetSize, const char*& why)
    {
        if (device != g_dev.device) {
            ReleaseAll();
            g_dev.device = device;
        }
        if (g_dev.broken) {
            why = "the programs were refused on this device";
            return false;
        }
        if (g_dev.size != targetSize)
            ReleaseDefault();
        if ((!g_dev.target || !g_dev.depth || !g_dev.block) && device->TestCooperativeLevel() != D3D_OK) {
            why = "the device is lost";
            return false;
        }
        if (!g_dev.vs || !g_dev.ps || !g_dev.decl) {
            // The pass's programs (programs/GroundConform.hlsl, compiled at start) and its vertex: the view position alone.
            const programs::Blob* vertex = programs::PassProgram(programs::kGroundConformVertex);
            const programs::Blob* pixel = programs::PassProgram(programs::kGroundConformPixel);
            if (!vertex || !pixel) {
                g_dev.broken = true;
                why = "the pass's programs did not compile";
                return false;
            }
            const D3DVERTEXELEMENT9 elements[] = {{0, 0, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0}, D3DDECL_END()};
            if (FAILED(device->CreateVertexShader(reinterpret_cast<const DWORD*>(vertex->code.data()), &g_dev.vs)) ||
                FAILED(device->CreatePixelShader(reinterpret_cast<const DWORD*>(pixel->code.data()), &g_dev.ps)) ||
                FAILED(device->CreateVertexDeclaration(elements, &g_dev.decl))) {
                SafeRelease(g_dev.vs);
                SafeRelease(g_dev.ps);
                SafeRelease(g_dev.decl);
                g_dev.broken = true;
                why = "the programs were refused on this device";
                return false;
            }
        }
        if (!g_dev.target) {
            if (FAILED(device->CreateTexture(targetSize, targetSize, 1, D3DUSAGE_RENDERTARGET, D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &g_dev.target, nullptr))) {
                g_dev.target = nullptr;
                why = "the target could not be made";
                return false;
            }
            if (FAILED(g_dev.target->GetSurfaceLevel(0, &g_dev.targetSurface))) {
                g_dev.targetSurface = nullptr;
                SafeRelease(g_dev.target);
                why = "the target has no surface";
                return false;
            }
            g_dev.size = targetSize;
        }
        if (!g_dev.depth && FAILED(device->CreateDepthStencilSurface(targetSize, targetSize, D3DFMT_D16, D3DMULTISAMPLE_NONE, 0, TRUE, &g_dev.depth, nullptr))) {
            g_dev.depth = nullptr;
            why = "the target's depth could not be made";
            return false;
        }
        if (!g_dev.block && FAILED(device->CreateStateBlock(D3DSBT_ALL, &g_dev.block))) {
            g_dev.block = nullptr;
            why = "CreateStateBlock refused";
            return false;
        }
        return true;
    }

    inline bool EnsureNative(CGxDevice* gx, uint32_t targetSize, const char*& why)
    {
        if (!gx || !g_native || !g_native->Available()) {
            why = "no Direct3D 9 device and wxl.gxnative is not active";
            return false;
        }
        if (g_dev.size != targetSize && g_dev.gxTarget)
            ReleaseDefault();
        if (!g_dev.gxTarget) {
            CGxTexFlags flags{};
            reinterpret_cast<void(__fastcall*)(CGxTexFlags*, void*, EGxTexFilter, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t)>(
                off::CGxTexFlags::ctor)(&flags, nullptr, GxTex_Linear, 1, 1, 0, 0, 1, 1, 0, 0, 0);
            using TexCreateFn = int32_t(__fastcall*)(void*, void*, EGxTexTarget, uint32_t, uint32_t, uint32_t, EGxTexFormat, EGxTexFormat, CGxTexFlags, void*, void*, const char*, CGxTex*&);
            const auto create = reinterpret_cast<TexCreateFn>((*reinterpret_cast<void* const* const*>(gx))[57]);
            if (!create(gx, nullptr, GxTex_2d, targetSize, targetSize, 1, GxTex_Argb8888, GxTex_Argb8888, flags, nullptr, nullptr, "wxl-groundconform", g_dev.gxTarget) || !g_dev.gxTarget) {
                g_dev.gxTarget = nullptr;
                why = "the GX render target could not be made";
                return false;
            }
            g_dev.size = targetSize;
        }
        return true;
    }
}
