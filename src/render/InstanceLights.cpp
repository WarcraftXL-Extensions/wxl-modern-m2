// SPDX-License-Identifier: GPL-3.0-or-later
// Instanced doodads and their point lights (render/InstanceLights.hpp): the count of the models a run lights by another's.

#include "render/InstanceLights.hpp"

#include "render/DrawTag.hpp"

#include "wxl/Hook.hpp"
#include "wxl/Log.hpp"

#include <windows.h>

namespace wxl_modern_m2::render::instancelights
{
    using namespace wxl_modern_m2::client;

    namespace
    {
        /// The minute's runs: models drawn in runs, of them lit by another model's point lights (whose own differ), at the
        /// base and at a level of detail.
        struct Count
        {
            uint64_t runs[2] = {}, models[2] = {}, other[2] = {}, ownLost[2] = {};
        } g_count;
        uint64_t g_since = 0;

        void Tell()
        {
            const uint64_t now = GetTickCount64();
            if (!g_since)
                g_since = now;
            if (now - g_since < 60000)
                return;
            g_since = now;
            const Count c = g_count;
            g_count = {};
            if (!c.models[0] && !c.models[1])
                return;
            wxl::Log::Info("model instance lights: last minute: instanced runs at the base {} ({} models, {} lit by another model's "
                           "point lights, {} of them with lights of their own lost), at a level {} ({} models, {} by another's, {} "
                           "with their own lost); runs split by their models' point lights (MapLightInstances) {}",
                           c.runs[0], c.models[0], c.other[0], c.ownLost[0], c.runs[1], c.models[1], c.other[1], c.ownLost[1],
                           g_on ? "on" : "off");
        }

        using DrawBatchDoodadFn = void(__fastcall*)(CM2SceneRender* self, void* edx, M2Element* elements, uint32_t* indices);
        wxl::Hook<DrawBatchDoodadFn> g_drawBatchDoodad;

        void __fastcall DrawBatchDoodad(CM2SceneRender* self, void* edx, M2Element* elements, uint32_t* indices)
        {
            const M2Element* first = self ? self->m_curElement : nullptr;
            if (first && elements && indices && first->m_model) {
                const uint32_t total = first->m_count;
                const size_t at = wxl::m2::drawtag::LevelOfIndex(static_cast<uint32_t>(first->m_index)) ? 1 : 0;
                const CM2Lighting* lighting = first->m_model->m_currentLighting;
                ++g_count.runs[at];
                g_count.models[at] += total;
                for (uint32_t k = 1; k < total; ++k) {
                    const M2Element& e = elements[indices[k]];
                    const CM2Lighting* own = e.m_model ? e.m_model->m_currentLighting : nullptr;
                    if (!SameLights(own, lighting)) {
                        ++g_count.other[at];
                        g_count.ownLost[at] += own && own->m_lightCount ? 1 : 0;
                    }
                }
            }
            g_drawBatchDoodad(self, edx, elements, indices);
            Tell();
        }
    }

    bool Install()
    {
        // Outside the levels' draw hook (lod/Draw.cpp, -10): the run as the client lists it.
        return g_drawBatchDoodad.Attach("CM2SceneRender::DrawBatchDoodad", &DrawBatchDoodad, -20);
    }
}
