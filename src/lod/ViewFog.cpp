// SPDX-License-Identifier: GPL-3.0-or-later
// The far clip and wxl-modern-adt's view fog, read for the levels' fog rule.

#include "lod/ViewFog.hpp"

#include "wxl/AllSettings.hpp"
#include "wxl/Service.hpp"
#include "wxl/offsets/World.hpp"

#include <cstdlib>
#include <cstring>

namespace wxl_modern_m2::lod::viewfog
{
    namespace
    {
        wxl::Service<wxl::AllSettings> g_settings;
        uint32_t g_calls = 0;
        float g_share = 0.7f;
        bool g_fromAdt = false;

        void ReadAdt()
        {
            bool found = false, on = true;
            float share = 0.7f;
            if (g_settings && g_settings->Listed())
                g_settings->Visit([&](const wxl::SettingView& v) {
                    if (std::strcmp(v.extension, "wxl-modern-adt") != 0)
                        return;
                    if (std::strcmp(v.key, "RetailViewFogStart") == 0)
                        share = static_cast<float>(std::atof(v.value)), found = true;
                    else if (std::strcmp(v.key, "RetailViewFog") == 0)
                        on = std::strcmp(v.value, "true") == 0 || std::strcmp(v.value, "1") == 0;
                });
            g_fromAdt = found;
            g_share = !found ? 0.7f : on ? (share > 0.0f && share < 1.0f ? share : 0.7f) : 1.0f;
        }
    }

    Reading Read()
    {
        if ((g_calls++ & 63) == 0)
            ReadAdt();
        Reading r;
        const float f = *reinterpret_cast<const float*>(::wxl::offsets::World::s_farClip);
        r.farClip = f > 1.0f && f < 100000.0f ? f : 0.0f;
        r.share = g_share, r.fromAdt = g_fromAdt;
        r.start = r.farClip * r.share;
        return r;
    }
}
