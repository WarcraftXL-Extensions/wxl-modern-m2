// SPDX-License-Identifier: GPL-3.0-or-later
// Any model's particle emitters, as the client arms and sizes them: the pool budget (ParticleBudget) and the z source
// (ParticleZSource). Both hooks go in at the extension's start, whatever Enabled.

#pragma once

namespace wxl_modern_m2::render::particles
{
    /// Hooks CParticleEmitter2::Sync: after the client's own sizing, which rounds a pool to nearest and so leaves one slot
    /// to an emitter under about 1.3 particles (its replacement then waits for the live one, and the effect blinks), the
    /// pool is raised to the budget's (render/particles/Budget.hpp), a child's by its parent's, and an emitter the
    /// falloff would leave under one particle ignores the distance. False when the hook is refused.
    bool InstallEmitterBudget();

    /// Hooks CParticleEmitter2::SetZsource: 255, the source content's "no point source", armed as the client's 0. Read
    /// literally, 255 is a far point the particles are pushed away from. Translated where the emitter is armed, so the
    /// model's bytes stay as the file has them. False when the hook is refused.
    bool InstallZSource();
}
