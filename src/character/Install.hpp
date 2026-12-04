// SPDX-License-Identifier: GPL-3.0-or-later
// The retail characters' hooks and switches from their settings: geosets, looks, skin sheets, player model and items.

#pragma once

struct ModernM2CharacterSettings;
struct ModernM2DiagnosticsSettings;

namespace wxl_modern_m2::character
{
    /// Configures the retail characters and installs their hooks once the native load is in (`loaded`): geosets, faces,
    /// skinned models, the skin sheet compositor, the player model, the belt buckles, the worn items and the looks
    /// service. Logs what each draws.
    void Install(const ModernM2CharacterSettings& settings, const ModernM2DiagnosticsSettings& diagnostics, bool loaded);

    /// Takes the settings that apply while the game runs (ForcedChoices, CharacterLooks, LookModelRebuild).
    void Configure(const ModernM2CharacterSettings& settings);
}
