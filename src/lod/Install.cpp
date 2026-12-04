// SPDX-License-Identifier: GPL-3.0-or-later
// The model levels of detail and the fade source: their hooks and switches from their settings.

#include "lod/Install.hpp"

#include "bind/Newer.hpp"
#include "lod/Config.hpp"
#include "lod/Draw.hpp"
#include "lod/FadeSource.hpp"
#include "lod/LodSettings.hpp"
#include "render/DiagnosticsSettings.hpp"

#include "wxl/Log.hpp"

namespace wxl_modern_m2::lod
{
    void Install(const ModernM2LodSettings& s, bool loaded)
    {
        bind::g_switches.unitAlphaBlend = s.InvisibilityFadeBlend;
        // Newer models' distance skins, drawn through the client's batch draw (lod/Draw.cpp) and listed by the native scene animate.
        lod::Configure(s, loaded && lod::InstallDraw());
    }

    void InstallFadeSource(const ModernM2DiagnosticsSettings& diagnostics)
    {
        fadesource::Install();
        fadesource::ConfigureTrace(diagnostics.FadeSourceTraceModels.c_str());
    }

    void ConfigureFadeSource(const ModernM2LodSettings& s)
    {
        if (bind::g_switches.unitAlphaBlend != s.InvisibilityFadeBlend)
        {
            bind::g_switches.unitAlphaBlend = s.InvisibilityFadeBlend;
            wxl::Log::Info("fade source: a unit's alpha drawn {}", s.InvisibilityFadeBlend ? "blended, not screen-doored"
                                                                                         : "screen-doored as before (InvisibilityFadeBlend off)");
        }
    }
}
