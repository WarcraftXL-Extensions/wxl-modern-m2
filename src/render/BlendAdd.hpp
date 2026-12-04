// SPDX-License-Identifier: GPL-3.0-or-later
// Blend add (retail's blend mode 7, One, InvSrcAlpha) for newer models' particles, and the alpha reference and fog the
// client gives mode 7 (render/BlendModes.hpp for the sources and the bytes).
//
// - A newer particle record of blend 7 keeps the premultiplied state (13) in its emitter's material
//   (CM2Model::InitializeLoaded, our native); ParticleBlendToM2Blend (Wow.exe 0x0081CA20) reads a table of ours that
//   gives it back as material mode 7 with ParticleBlendAdd, as mode 4 (the client's additive, as before) without.
// - CM2SceneRender::SetupMaterial's alpha reference and SetupLighting's fog mode read tables of ours: with BlendAddRule,
//   mode 7 (materials and particles) is not alpha-tested and is fogged toward black; without it, mode 7 keeps what the
//   client gave it (alpha tested at 1/255, unfogged: the dword past its fog table).
// - A premultiplied particle whose model fades (its emitter's alpha scale under 1) draws with state 14, its colour
//   scaled by the device's blend factor, set after SetupMaterial (BlendAddRule).

#pragma once

#include <cstdint>

namespace wxl_modern_m2::render::blendadd
{
    /// Puts the three reads in (once: `states` says states 13 and 14 and the material blend table are in), then
    /// Configure. False when they are not all in (the particles of blend 7 then draw additive, as before).
    bool Install(bool states, bool particleBlendAdd, bool rule);

    /// ParticleBlendAdd and BlendAddRule, followed while the game runs (tables of ours, read at each draw); logged when
    /// they change.
    void Configure(bool particleBlendAdd, bool rule);

    /// The material mode a particle's device state draws with, as the client's ParticleBlendToM2Blend once ours is in
    /// (MultiTexture's own draw reads it).
    uint32_t ParticleMode(uint32_t state);
}
