// SPDX-License-Identifier: GPL-3.0-or-later
// The client's model functions replaced whole by the native ones, by setting group.

#pragma once

#include "ModernM2Settings.hpp"

namespace wxl_modern_m2
{
    /// Replaces the functions of every group the settings turn on (low_level); logs what it could not replace.
    void InstallNative(const ModernM2Settings& settings);

    /// Takes the settings that apply while the game runs (HideFadeEffects); logs a change.
    void FollowSettings(const ModernM2Settings& settings);
}
