// SPDX-License-Identifier: GPL-3.0-or-later
// The model LOD config from the settings.

#include "lod/Config.hpp"

#include "lod/LodSettings.hpp"
#include "lod/ViewFog.hpp"

#include "wxl/Log.hpp"

#include <cmath>

#include <algorithm>
#include <string>

namespace wxl_modern_m2::lod
{
    namespace
    {
        // The distances a level starts at, as max(min yards, k x radius), and the levels' pace: fixed, not settings.
        constexpr float kLodMin[3] = {40.0f, 80.0f, 140.0f};
        constexpr float kLodK[3] = {15.0f, 30.0f, 50.0f};
        constexpr float kLodHysteresis = 0.850000024f;
        constexpr float kLodFadeSeconds = 0.600000024f;
        constexpr float kLodFadeBand = 3.0f;
        constexpr float kLodFadeShare = 0.150000006f;
        constexpr float kLodOrbitFall = 8.32999992f;
        constexpr float kLodOrbitRise = 8.32999992f;
        constexpr float kLodOrbitMax = 50.0f;
        constexpr float kLodSnapUnseen = 0.300000012f;
        constexpr float kLodPreloadYards = 10.0f;

        Config g_config;
        const ModernM2LodSettings* g_live = nullptr;   // the settings as /wxl set changes them (LodDistanceMode, LodFog followed at once)
        float g_toldFog = -100.0f;
        int g_toldMode = -1, g_toldPosition = -1;

        void TellPosition()
        {
            const int position = g_config.positionFromView ? 1 : 0;
            if (position == g_toldPosition)
                return;
            g_toldPosition = position;
            if (position)
                wxl::Log::Info("model LOD: a model's place read where it is drawn, its centre in the view taken back by the scene's inverse "
                               "view (LodPositionFromView): a model attached to another (a worn item) is where its parent's bone puts "
                               "it, not at its own transform, which is its place on the attachment");
            else
                wxl::Log::Info("model LOD: a model's place read from its own transform (LodPositionFromView off): a model attached to "
                               "another is read at its place on the attachment taken as a world place");
        }

        /// The fog's rule (LodDistanceMode 1): its shares, made safe as Sanitize would, and where the fog starts (read from
        /// the client in a frame only: at start, the fixed rule until the first frame).
        void FogOf(const ModernM2LodSettings& s, Thresholds& t, bool frame)
        {
            const bool fog = s.LodDistanceMode == 1;
            const float shares[3] = {s.LodFog1, s.LodFog2, s.LodFog3};
            for (uint32_t k = 0; k < 3; ++k) {
                t.view[k] = fog ? std::clamp(shares[k], 0.0f, 1.0f) : 0.0f;
                if (k && t.view[k] < t.view[k - 1])
                    t.view[k] = t.view[k - 1];
            }
            t.fog = fog && frame ? viewfog::Read().start : 0.0f;
        }
    }

    void Configure(const ModernM2LodSettings& s, bool drawHook)
    {
        Config c;
        c.enabled = drawHook;
        c.thresholds.minimum[0] = kLodMin[0], c.thresholds.minimum[1] = kLodMin[1], c.thresholds.minimum[2] = kLodMin[2];
        c.thresholds.factor[0] = kLodK[0], c.thresholds.factor[1] = kLodK[1], c.thresholds.factor[2] = kLodK[2];
        c.thresholds.hysteresis = kLodHysteresis;
        c.thresholds.lead = 0.0f;   // the band is wxl/lod/Blend.hpp's now: a level comes in across it, not chosen earlier
        FogOf(s, c.thresholds, false);
        c.fadeSeconds = kLodFadeSeconds;
        c.bandYards = kLodFadeBand, c.bandShare = kLodFadeShare;
        c.orbit = true, c.orbitFall = kLodOrbitFall, c.orbitRise = kLodOrbitRise, c.orbitMax = kLodOrbitMax;
        c.positionFromView = true;
        c.snapUnseen = kLodSnapUnseen;
        c.preloadYards = kLodPreloadYards;
        c.openBudgetMs = std::max(s.LodOpenBudget, 0.0f);
        c.particleFade = true;
        c.fileScale = s.LodFileScale;
        c.particles = true;
        c.forceLevel = std::clamp(s.LodForceLevel, -1, 3);
        c.logSeconds = static_cast<uint32_t>(std::max(s.LodLogSeconds, 0));
        if (!Sanitize(c.thresholds))
            wxl::Log::Warn("model LOD: distances corrected to min {} / {} / {}, factors {} / {} / {}, hysteresis {} "
                           "(each level starts no earlier than the one below, none negative, the hysteresis in (0, 1])",
                           c.thresholds.minimum[0], c.thresholds.minimum[1], c.thresholds.minimum[2], c.thresholds.factor[0],
                           c.thresholds.factor[1], c.thresholds.factor[2], c.thresholds.hysteresis);
        g_config = c;
        g_live = &s;
        if (!drawHook)
            wxl::Log::Warn("model LOD: off, its draw hook is not in");
        else if (c.enabled)
            wxl::Log::Info("model LOD: levels from max(min, k x radius) yards: 1 at {} / {}, 2 at {} / {}, 3 at {} / {}; hysteresis {}, "
                           "cross-fade {} s, band {} yards or {} of the start; distance {}; unseen {} s: taken at once; levels asked for {} yd ahead; LDV1 scale {}, "
                           "particles by LDV1 {} (faded {}){}",
                           c.thresholds.minimum[0], c.thresholds.factor[0], c.thresholds.minimum[1], c.thresholds.factor[1],
                           c.thresholds.minimum[2], c.thresholds.factor[2], c.thresholds.hysteresis, c.fadeSeconds, c.bandYards, c.bandShare,
                           c.orbit ? "from the camera's target less the camera's orbit (held, " + std::to_string(c.orbitFall) + " yd/s down, " +
                                         std::to_string(c.orbitRise) + " up, up to " +
                                         std::to_string(c.orbitMax) + " yd)"
                                   : std::string("the nearer of the camera and the player"),
                           c.snapUnseen, c.preloadYards, c.fileScale ? "on" : "off", c.particles ? "on" : "off", c.particleFade ? "on" : "off",
                           c.forceLevel >= 0 ? " (debug: every model forced to level " + std::to_string(c.forceLevel) + ")" : std::string());
    }

    const Config& Current() { return g_config; }

    namespace
    {
        float g_toldBudget = -1.0f;

        void TellBudget()
        {
            if (g_toldBudget == g_config.openBudgetMs)
                return;
            g_toldBudget = g_config.openBudgetMs;
            if (g_config.openBudgetMs > 0.0f)
                wxl::Log::Info("model LOD: distance skins' files opened within {} ms of a frame (LodOpenBudget), the others the frames "
                               "after: one a frame at least, the level a model needs first", g_config.openBudgetMs);
            else
                wxl::Log::Info("model LOD: distance skins' files all opened in the frame that asks for them (LodOpenBudget 0)");
        }
    }

    void Refresh()
    {
        if (!g_live || !g_config.enabled)
            return;
        g_config.openBudgetMs = std::max(g_live->LodOpenBudget, 0.0f);
        TellBudget();
        g_config.positionFromView = true;
        TellPosition();
        Thresholds& t = g_config.thresholds;
        FogOf(*g_live, t, true);
        const int mode = t.fog > 0.0f ? 1 : 0;
        // Told at a change of rule, and when the fog's start moved by 10 yards since it was last told.
        if (mode != g_toldMode || (mode && std::fabs(t.fog - g_toldFog) >= 10.0f)) {
            g_toldMode = mode, g_toldFog = t.fog;
            const viewfog::Reading r = viewfog::Read();
            wxl::Log::Info("model LOD: levels by {} (LodDistanceMode {}; far clip {:.0f} yd, the view's fog from {:.2f} of it{}): a "
                           "1-yard model's level 1 from {:.0f} yd, level 2 from {:.0f}, level 3 from {:.0f} (the radii's term if larger{})",
                           mode ? "the view's fog" : "fixed yards", g_live->LodDistanceMode, r.farClip, r.share,
                           r.fromAdt ? ", wxl-modern-adt's RetailViewFogStart" : ", the default: wxl-modern-adt's not read",
                           Start(t, 1, 1.0f), Start(t, 2, 1.0f), Start(t, 3, 1.0f), mode ? ", none past the fog's start" : "");
        }
    }
}
