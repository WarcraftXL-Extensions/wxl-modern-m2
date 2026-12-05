// SPDX-License-Identifier: GPL-3.0-or-later
// The world pass for the model batches that read the world's depth (the depth fade, the ground conform): the Direct3D 9
// device the pass draws with, whether a model scene is the world's, and the depth a batch reads now.
//
// Under Direct3D 9 the depth is the scene's (wxl.scene's INTZ, read and bound through wxl/d3d9/SceneDepth.hpp): bound as
// the device's depth buffer from the start of the world pass to its first liquid pass, while the client draws its models'
// blended batches (CGWorldFrame::OnWorldRender: the terrain and map objects, CM2Scene::Draw(M2PASS_0), then Draw(M2PASS_1)
// and Draw(M2PASS_2) around CWorldScene::RenderLiquidPass). A batch reads it only when it writes no depth
// (CM2SceneRender::SetupMaterial, Wow.exe 0x0081FE90: GxRs_DepthWrite = !(material flags & 0x10)).
//
// Under a stream renderer there is no Direct3D 9 device: the row comes from the client's device (its projection, depth
// range and window) and the renderer binds its own copy of the depth on wxl::d3d9::kSceneDepthSampler when the client
// leaves that sampler empty; the reading's texture is then null.

#pragma once

#include "wxl/d3d9/SceneDepth.hpp"

namespace wxl_modern_m2::client
{
    struct CM2Scene;
}

namespace wxl_modern_m2::render::worldpass
{
    /// At the start of the world pass (OnWorldRender): the device the pass draws with.
    void NewFrame(void* device);

    /// The Direct3D 9 device of the world pass (IDirect3DDevice9*, not AddRef'd); null before the first pass and under a
    /// stream renderer.
    void* Device();

    /// Whether `scene` is the world's model scene (CWorldScene::s_m2Scene).
    bool WorldScene(const client::CM2Scene* scene);

    /// The world's depth for a batch of `scene` now, in `at`. False when `scene` is not the world's (`world` false: no world
    /// batch) or the depth cannot be read (`world` true); `why` then says why.
    bool ReadDepth(const client::CM2Scene* scene, wxl::d3d9::SceneDepthReading& at, bool& world, const char*& why);
}
