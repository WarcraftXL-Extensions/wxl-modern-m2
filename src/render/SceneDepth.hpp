// SPDX-License-Identifier: GPL-3.0-or-later
// The world's depth, readable by a model batch's pixel program while the world is drawn: wxl.scene's INTZ (published by
// wxl-modern-scene), bound on a sampler the client's model programs never bind for the one draw that reads it and given
// back as the client's cache holds it, and the row that makes its raw values yards along the view axis.
//
// Why it can be read there:
//   * wxl-modern-scene binds the INTZ as the device's depth buffer from the start of the world pass to its end
//     (OnWorldRender to OnWorldRenderEnd: its stage STARTED, then OPAQUE from the first liquid pass), and the client
//     draws its models' blended batches inside it: CGWorldFrame::OnWorldRender draws the terrain and map objects
//     (CWorld::Render), then the opaque models (CM2Scene::Draw(M2PASS_0)), then the blended ones (Draw(M2PASS_1) and
//     Draw(M2PASS_2), around CWorldScene::RenderLiquidPass), so the opaque world's depth is all there by then.
//   * A depth buffer read while bound is left undefined by Direct3D 9 unless nothing writes it: only a batch that writes
//     no depth reads it (CM2SceneRender::SetupMaterial, Wow.exe 0x0081FE90: GxRs_DepthWrite = !(material flags & 0x10)),
//     as wxl-modern-adt's fog volumes test against it and sample it in the same pass (src/fog/FogDevice.cpp).
//   * The sampler: 13, which no model program of the client's binds (its combiners read s0-s1, its shadows s4-s7; ours
//     s2), bound straight on the Direct3D device and given back after the draw as the client's cache holds it (the texture
//     its sent state names, its cached sampler states marked unknown), as wxl-modern-adt's water binds the scene
//     (src/water/RetailWater.cpp, WaterDevice.cpp). No state block.
//
// For any reader of the depth (the depth fade, render/DepthFade.hpp; a later reader projects onto it the same way):
//     scenedepth::Reading at;
//     if (scenedepth::Readable(self->m_scene, at) && scenedepth::Bind(at)) { ...the draw...; scenedepth::Restore(); }
// with the pixel row at kRowRegister (ModelPixel.hlsl's DepthRow) and the texture on kSampler (its SceneDepth).

#pragma once

#include <cstdint>

namespace wxl_modern_m2::client
{
    struct CM2Scene;
}

namespace wxl_modern_m2::render::scenedepth
{
    /// The sampler the depth goes on (s13; ModelPixel.hlsl's SceneDepth). wxl-modern-adt's water uses the same one for the
    /// same texture in its own draws, each giving it back.
    inline constexpr uint32_t kSampler = 13;
    /// The pixel constant register of the depth's row (c16; ModelPixel.hlsl's DepthRow).
    inline constexpr uint32_t kRowRegister = 16;

    /// Why the depth cannot be read now (counted by the reader, told in its log line).
    enum class Miss : uint8_t
    {
        None,
        NoService,  ///< wxl.scene not published (wxl-modern-scene not installed or off)
        NotWorld,   ///< not the world's model scene (an interface model) or no world pass running
        NotValid,   ///< the scene says the frame has no readable depth (multisampling, no INTZ, the first frame)
        NotBound,   ///< the world pass is not between its start and its end (the INTZ is not the depth buffer)
        NoDevice,   ///< no Direct3D device seen at the world pass's start
        SlotBusy,   ///< the client has a texture for sampler 13 not sent yet: left to it
        Count
    };
    const char* MissName(Miss miss);

    /// What one draw needs: the texture and the pixel row (x / (raw - y) yards; z, w one over the texture's size).
    struct Reading
    {
        void* texture = nullptr;   ///< IDirect3DTexture9* (INTZ), not AddRef'd
        float row[4] = {};
        uint32_t frame = 0;        ///< wxl.scene's frame counter
        Miss miss = Miss::None;
    };

    /// The row of a projection as wxl.scene gives it (viewZ = projA / (d - projB), d = (raw - zMin) / (zMax - zMin)):
    /// viewZ = row[0] / (raw - row[1]). Device-free (tested).
    inline void RowOf(float projA, float projB, float zMin, float zMax, uint32_t width, uint32_t height, float (&row)[4])
    {
        const float span = zMax - zMin;
        row[0] = projA * span;
        row[1] = zMin + projB * span;
        row[2] = width ? 1.0f / static_cast<float>(width) : 0.0f;
        row[3] = height ? 1.0f / static_cast<float>(height) : 0.0f;
    }

    /// At the start of the world pass (OnWorldRender): the device the pass draws with.
    void NewFrame(void* device);

    /// The Direct3D device the world pass draws with (IDirect3DDevice9*, not AddRef'd), null before the first pass.
    void* Device();

    /// Whether `scene` (a model scene being drawn) can read the world's depth now; `at` then holds what to bind. `at.miss`
    /// says why not.
    bool Readable(const client::CM2Scene* scene, Reading& at);

    /// The texture on kSampler (point, clamped) and the row at kRowRegister (through the client's device, whose cache of
    /// pixel rows then holds it). False (nothing bound) when the slot is busy (at.miss SlotBusy).
    bool Bind(Reading& at);

    /// kSampler given back as the client's cache holds it.
    void Restore();
}
