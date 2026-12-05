// SPDX-License-Identifier: GPL-3.0-or-later
// The doodads' fade distances brought to the view's end (lod/DoodadFadeScale.hpp).

#include "lod/DoodadFadeScale.hpp"

#include "lod/LodSettings.hpp"

#include "wxl/Log.hpp"
#include "wxl/offsets/CWorld.hpp"
#include "wxl/offsets/CWorldScene.hpp"
#include "wxl/offsets/CWorldView.hpp"
#include "wxl/offsets/World.hpp"

#include <cstdint>

namespace wxl_modern_m2::lod::doodadfade
{
    namespace
    {
        namespace off = ::wxl::offsets;

        /// CWorld::enables: objectFade (a doodad fades out over its band instead of popping).
        constexpr uint32_t kObjectFade = 0x4000;

        const ModernM2LodSettings* g_settings = nullptr;
        float g_client[kLevels] = {};      ///< the client's own fade ends, as it last wrote them
        float g_clientRange[kLevels] = {}; ///< the client's fade ranges (5, 10, 15, 20, 50), read once
        float g_written[kLevels] = {};     ///< our fade ends, as last written
        bool g_known = false;

        float* Floats(uintptr_t address) { return reinterpret_cast<float*>(address); }
    }

    void Install(const ModernM2LodSettings* settings)
    {
        g_settings = settings;
        wxl::Log::Info("doodad fade: the doodads' fade distances follow the far clip ((World::s_farClip / DoodadFadeFarClipReference) ^ "
                       "DoodadFadeExponent, at most 1), their fade over DoodadFadeBand of the distance, followed each world frame; the "
                       "CVars and WTF untouched");
    }

    void NewFrame()
    {
        if (!g_settings)
            return;
        // AddDoodadDefModelToModelScene (0x00791CB0) fades a doodad by 1 - (d - s_fadeDistMin) / s_fadeRangeDefault and
        // leaves it out past s_fadeDistSqr (the cull's and the fade's end): they are written together, the range as the
        // band asks.
        float* dist = Floats(off::CWorldScene::s_fadeDist);
        float* range = Floats(off::CWorldScene::s_fadeRangeDefault);
        // The client wrote them (its start, environmentDetail's callback): its values are taken again.
        bool ours = g_known;
        for (int k = 1; k < kLevels && ours; ++k)
            ours = dist[k] == g_written[k];
        if (!ours)
        {
            for (int k = 0; k < kLevels; ++k)
                g_client[k] = dist[k];
            if (!g_known)
                for (int k = 0; k < kLevels; ++k)
                    g_clientRange[k] = range[k];
            g_known = true;
            for (float& w : g_written)
                w = -1.0f;
        }
        const float farClip = *Floats(off::World::s_farClip);
        const float reference = g_settings->DoodadFadeFarClipReference;
        const Fade fade = Scale(g_client, g_clientRange, farClip, reference, g_settings->DoodadFadeExponent, g_settings->DoodadFadeBand);
        bool same = true;
        for (int k = 1; k < kLevels; ++k)
            same = same && std::fabs(fade.end[k] - dist[k]) < 0.01f && std::fabs(fade.band[k] - range[k]) < 0.01f;
        if (same)
        {
            for (int k = 1; k < kLevels; ++k)
                g_written[k] = dist[k];
            return;
        }
        float* distSqr = Floats(off::CWorldView::s_fadeDistSqr);
        float* distMin = Floats(off::CWorldScene::s_fadeDistMin);
        float* distMinSqr = Floats(off::CWorldScene::s_fadeDistMinSqr);
        for (int k = 1; k < kLevels; ++k)
        {
            range[k] = fade.band[k];
            dist[k] = fade.end[k];
            distSqr[k] = fade.end[k] * fade.end[k];
            const float start = fade.end[k] - fade.band[k];
            distMin[k] = start;
            distMinSqr[k] = start * start;
            g_written[k] = fade.end[k];
        }
        const bool objectFade = (*reinterpret_cast<const uint32_t*>(off::CWorld::enables) & kObjectFade) != 0;
        wxl::Log::Info("doodad fade: far clip {:.0f} yd, reference {:.0f}, exponent {:.2f}, band {:.2f} (DoodadFadeFarClipReference, "
                       "DoodadFadeExponent, DoodadFadeBand): factor {:.3f}; by size (up to 4 / 15 / 100 yd / larger) the doodads fade "
                       "out from {:.0f} / {:.0f} / {:.0f} / {:.0f} to {:.0f} / {:.0f} / {:.0f} / {:.0f} yd (the client's {:.0f} / {:.0f} "
                       "/ {:.0f} / {:.0f}, over {:.0f} / {:.0f} / {:.0f} / {:.0f}); up to 1 yd kept at {:.0f}; {}",
                       farClip, reference, fade.exponent, fade.share, fade.factor, fade.end[1] - fade.band[1], fade.end[2] - fade.band[2],
                       fade.end[3] - fade.band[3], fade.end[4] - fade.band[4], fade.end[1], fade.end[2], fade.end[3], fade.end[4],
                       g_client[1], g_client[2], g_client[3], g_client[4], g_clientRange[1], g_clientRange[2], g_clientRange[3],
                       g_clientRange[4], g_client[0], objectFade ? "objectFade on: a fade" : "objectFade off: they pop at the end");
    }
}
