// SPDX-License-Identifier: GPL-3.0-or-later
// The client's model functions replaced whole by the native ones, group by group (low_level), and the native
// functions' own switches.

#pragma once

struct ModernM2NativeSettings;

namespace wxl_modern_m2::native
{
    /// Sets the native functions' switches (EmitterGuard, HideModels, SplitPalettes, the skeleton files), then replaces
    /// the record group and the load group; logs what it could not replace. True when the load group is in.
    bool Install(const ModernM2NativeSettings& settings);

    /// Replaces the geoset id reader and, last, CM2Shared::Load, when the load group is in. True when the native load is
    /// in: no newer model is read before then.
    bool InstallLoad(bool loadGroup);

    /// Logs whether chunked models are read natively.
    void TellLoad(bool loaded);

    /// Takes the settings that apply while the game runs (HitTestGuard, EmitterGuard, HideModels); logs a change.
    void Configure(const ModernM2NativeSettings& settings);
}
