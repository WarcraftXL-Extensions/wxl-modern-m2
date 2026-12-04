// SPDX-License-Identifier: GPL-3.0-or-later
// A newer model's particles and ribbons of several textures, drawn with their textures combined as retail combines them
// (programs/ParticleVertex.hlsl, programs/ParticlePixel.hlsl) instead of their first texture alone.

#pragma once

namespace wxl_modern_m2::render::multitexture
{
    /// Follows the client's particle and ribbon draws (CM2SceneRender::DrawParticle, DrawRibbon) and the particle vertex
    /// build (CParticleEmitter2::FillOutParticleVertex, BuildVertex); false when one is not followed (logged by the
    /// caller): such particles and ribbons then draw their first texture.
    bool Install();
}
