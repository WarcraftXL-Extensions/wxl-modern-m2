// SPDX-License-Identifier: GPL-3.0-or-later
// The mouse's sphere test of a scene's models kept off a model whose shared data cannot answer it (HitTestGuard).

#pragma once

struct ModernM2NativeSettings;

namespace wxl_modern_m2::native
{
    /// Hooks CM2Scene::SphereTestModels (0x0081CFF0), guarded while HitTestGuard is on. False when the hook is not in.
    bool InstallHitTestGuard(const ModernM2NativeSettings& settings);

    /// HitTestGuard changed while the game runs.
    void SetHitTestGuard(bool enabled);

    /// The models left out of the test so far.
    long HitTestRefused();
}
