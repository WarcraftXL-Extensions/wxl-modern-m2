// SPDX-License-Identifier: GPL-3.0-or-later
// Flat spell effects laid on the ground's relief (GroundConformEffects; experimental, its choice of models is not
// confirmed: no retail data marks a flat model as glued to the ground).
//
// A model under spells\ whose box is a flat level sheet (GroundConformFlatness), free (a kit's attachment -1: placed at
// the unit's feet, CGObject_C::PlaySpellVisualKit -> CEffect::InitFromUnit) or attached at its unit's base (attachment
// 19), has each of its blended batches that write no depth drawn in two passes at CM2SceneRender::DrawBatch (Wow.exe
// 0x008203B0), in the client's own order:
//   1. offscreen: the client's own draw of the batch (its effect, textures, texture matrices, colours, animation) into a
//      target of ours, seen from above: only the projection rows c2-c5 change (render/GroundConformRule.hpp), the target
//      and its depth bound straight on the device and given back, the client's viewport sent again
//      (CGxDeviceD3d::IXformSetViewport 0x006A99E0) and its projection rows written again
//      (CShaderEffect::UpdateProjMatrix 0x00872C10);
//   2. laid: a box about the sheet reaching GroundConformReach under and above it, drawn over the scene by our programs
//      (programs/GroundConform.hlsl): each pixel reads the world's depth (wxl.scene's INTZ, render/WorldPass.hpp), finds the
//      world's point there, and reads the target where that point lies over or under the sheet; faded on what faces
//      sideways and toward the reach's ends (ramps chosen by measurement). As retail's screen-space decals (12.1.7 pixel\decal.bls).
//      Drawn between a captured and applied state block (CreateStateBlock D3DSBT_ALL, Capture, Apply; no
//      BeginStateBlock), as wxl-modern-adt's volumetric fog.
// Every other batch, and every batch when the world's depth cannot be read, is drawn as before.

#pragma once

#include <cstdint>

namespace wxl_modern_m2::render::groundconform
{
    /// GroundConformEffects, GroundConformFlatness, GroundConformReach, GroundConformResolution. Followed live.
    void Configure(bool on, float flatness, float reach, int resolution);

    /// The hook on CM2SceneRender::DrawBatch and the release before a Reset; false when the core refused the hook.
    bool Install();

    /// At the start of the world pass: the minute's line.
    void NewFrame();

    /// Whether a batch is being drawn into the offscreen target now (the depth fade leaves it alone then).
    bool Offscreen();

    /// The default-pool objects released (the client releases its own before a Reset; OnDeviceLost).
    void DeviceLost();
}
