// SPDX-License-Identifier: GPL-3.0-or-later
// The world pass for the batches that read the world's depth (render/WorldPass.hpp).

#include "render/WorldPass.hpp"

#include "client/Types.hpp"

#include "wxl/Scene.hpp"
#include "wxl/Service.hpp"
#include "wxl/offsets/World.hpp"
#include "wxl/offsets/free/G.hpp"

namespace wxl_modern_m2::render::worldpass
{
    using namespace wxl_modern_m2::client;

    namespace
    {
        namespace off = ::wxl::offsets;

        wxl::Service<wxl::Scene> g_scene;
        void* g_device = nullptr;

        /// Under a stream renderer: the row from the client's device. False (`why` says) without a device, while the client
        /// draws into a target of its own, or when its window, depth range or projection hold nothing sensible.
        bool StreamRow(wxl::d3d9::SceneDepthReading& at, const char*& why)
        {
            CGxDevice* gx = *reinterpret_cast<CGxDevice**>(off::g_theGxDevicePtr);
            if (!gx)
                return why = "no device", false;
            if (gx->m_textureTarget[0].m_texture || gx->m_textureTarget[1].m_texture)
                return why = wxl::d3d9::DepthMissName(wxl::d3d9::DepthMiss::NotBound), false;
            const uint32_t width = static_cast<uint32_t>(gx->m_defWindowRect.maxX - gx->m_defWindowRect.minX);
            const uint32_t height = static_cast<uint32_t>(gx->m_defWindowRect.maxY - gx->m_defWindowRect.minY);
            const float zMin = gx->m_viewport.m_z.m_l, zMax = gx->m_viewport.m_z.m_h;
            const C44Matrix& proj = gx->m_projNative;
            if (!width || !height || zMax <= zMin || proj.c2 == 0.0f)
                return why = wxl::d3d9::DepthMissName(wxl::d3d9::DepthMiss::NotValid), false;
            wxl::d3d9::DepthRow(proj.d2, proj.c2, zMin, zMax, width, height, at.row);
            at.frame = static_cast<uint32_t>(gx->m_frameCount);
            return true;
        }
    }

    void NewFrame(void* device) { g_device = device; }

    void* Device() { return g_device; }

    bool WorldScene(const CM2Scene* scene)
    {
        return scene && *reinterpret_cast<CM2Scene* const*>(off::World::s_m2Scene) == scene;
    }

    bool ReadDepth(const CM2Scene* scene, wxl::d3d9::SceneDepthReading& at, bool& world, const char*& why)
    {
        at = wxl::d3d9::SceneDepthReading{};
        world = WorldScene(scene);
        why = nullptr;
        if (!world)
            return why = "not the world's scene", false;
        if (!g_device)
            return StreamRow(at, why);
        if (!wxl::d3d9::Readable(g_scene.Get(), at))
            return why = wxl::d3d9::DepthMissName(at.miss), false;
        return true;
    }
}
