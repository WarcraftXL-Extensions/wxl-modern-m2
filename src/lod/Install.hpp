// SPDX-License-Identifier: GPL-3.0-or-later
// The model levels of detail and the fade source: their hooks and switches from their settings.

#pragma once

struct ModernM2DiagnosticsSettings;
struct ModernM2LodSettings;

namespace wxl_modern_m2::lod
{
    /// Sets the fade source's switch (InvisibilityFadeBlend) and configures the levels, on only with their draw hook,
    /// installed once the native load is in (`loaded`). Logs the levels' rule.
    void Install(const ModernM2LodSettings& settings, bool loaded);

    /// Installs the observer of a unit's alpha (lod/FadeSource.hpp) and its trace (FadeSourceTraceModels).
    void InstallFadeSource(const ModernM2DiagnosticsSettings& diagnostics);

    /// Takes InvisibilityFadeBlend while the game runs; logs a change.
    void ConfigureFadeSource(const ModernM2LodSettings& settings);
}
