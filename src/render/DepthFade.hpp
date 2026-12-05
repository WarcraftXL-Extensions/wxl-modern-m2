// SPDX-License-Identifier: GPL-3.0-or-later
// The depth fade (DepthFade): a model's blended batch fades where it nears the world behind it, as retail's
// model combiners fade it (12.1.7 combiners_uber_2_2, combiners_mod, combiners_opaque, combiners_mod_depth: 256 of their
// 1 536 permutations read the scene's depth). An effect that enters the ground, a wall or another model then fades
// into it instead of being cut along a hard line.
//
// At CM2SceneRender::DrawBatch (Wow.exe 0x008203B0) of the world's model scene, in the blended passes (CM2Scene::Draw 1
// and 2), a batch whose material writes no depth (flag 0x10) and whose blend state is blended is drawn by a twin of its
// effect: the client's vertex programs of shadow 1 (they write the view position after the texture coordinates) and our
// pixel programs (programs/ModelPixel.hlsl, DEPTH: the client's combiner, then the fade), with the world's depth on
// sampler 13 for that draw (wxl/d3d9/SceneDepth.hpp, render/WorldPass.hpp). Every other batch is drawn as before.
//
// Not confirmed (retail's processor code that picks the batches and the values is not readable): which batches retail
// fades, the fade's span and exponent (its cb0[25].xy, DepthFadeScale and DepthFadeExponent), cb0[6].x (1 here), and
// the colour's neutral value for the modulating blends (render/DepthFadeRule.hpp, KindOf).

#pragma once

#include <cstdint>

namespace wxl_modern_m2::render::depthfade
{
    /// DepthFade, DepthFadeScale (one over the yards the fade spans), DepthFadeExponent, DepthFadeTrace (comma-separated
    /// parts of model file names whose batches are told once each). Followed live.
    void Configure(bool on, float scale, float exponent, const char* trace);

    /// DepthFadeModels (0 every model, 1 spells, particles and doodads, 2 spells and particles) and DepthFadeAttached (the
    /// models attached to another, a unit's spell auras for one, faded too). Followed live.
    void ConfigureModels(int mode, bool attached);

    /// The hook on CM2SceneRender::DrawBatch; false when the core refused it.
    bool Install();

    /// At the start of the world pass (OnWorldRender, after render::worldpass::NewFrame): the frame's counts, the minute's
    /// line.
    void NewFrame();
}
