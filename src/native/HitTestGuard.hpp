// SPDX-License-Identifier: GPL-3.0-or-later
// The mouse's sphere test of a scene's models kept off a model whose shared data cannot answer it (HitTestGuard).

#pragma once

namespace wxl_modern_m2::native
{
    /// Hooks CM2Scene::SphereTestModels (0x0081CFF0); `enabled` is HitTestGuard. False when the hook is not in.
    bool InstallHitTestGuard(bool enabled);

    /// HitTestGuard changed while the game runs.
    void SetHitTestGuard(bool enabled);

    /// The models left out of the test so far.
    long HitTestRefused();
}
