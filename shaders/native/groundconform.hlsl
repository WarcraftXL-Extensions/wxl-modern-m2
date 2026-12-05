// SPDX-License-Identifier: GPL-3.0-or-later
// The laid-over-the-relief pass of a flat spell sheet (programs/GroundConform.hlsl) as a native program of
// wxl.gxnative: "wxl-modern-m2/groundconform". Only the SECOND pass is here. The first pass (the batch drawn from above
// into a 512x512 target) is still a Direct3D 9 draw of the client's effect: the native runner has no geometry, no skin
// and no per-batch blend, so it cannot draw a model. This program replaces the box draw alone, over a full-screen
// triangle, when the renderer draws the client's GX stream itself.
//
// Compiled by DXC to SPIR-V (SM 6.6, Vulkan 1.3) when the extension is built (wxl_add_native_programs in CMakeLists.txt)
// into a file beside the DLL (shaders/groundconform.spv), never inside it.
//
// The runner's push constant (64 bytes, abi 1 of WXL_GxNativeFrame::abi) is redeclared here, as in wxl-modern-adt's
// native programs; no private header is included.
//   params   device address of GroundConformParams below
//   scene    a copy of the target made just before the pass (WXL_GX_NATIVE_READS_SCENE), sampled at the same pixel
//   depth    the window's depth (WXL_GX_NATIVE_READS_DEPTH): 0 near, 1 far, 1 where nothing was drawn
//   inputs0  the target the batch was drawn into from above (a CGxTex, linear clamp)
// SV_Position is in pixels of the whole target. The pass does NOT ask for WXL_GX_NATIVE_BLEND: the runner's fixed
// SRC_ALPHA/ONE_MINUS_SRC_ALPHA cannot make the Direct3D 9 pass's One,One (added) blend. The two blends are written in
// the program from the scene copy instead: added = scene + c.rgb * weight; over = scene * (1 - c.a * weight) + c.rgb *
// weight (the Direct3D 9 pass multiplies its output by the weight before One,InvSrcAlpha). The target's alpha is kept.

#define NO_SLOT 0xFFFFFFFFu
#define PARAM_ROWS 12

struct NativePush {
    uint64_t params;
    uint paramBytes;
    uint frame;
    float2 targetSize;
    uint scene;
    uint depth;
    uint inputs[8];
};

[[vk::push_constant]] NativePush g_push;
[[vk::binding(0, 0)]] Texture2D g_textures[];
[[vk::binding(1, 0)]] SamplerState g_samplers[];

// GroundConformParams (192 bytes, 12 rows of 4 floats), sent by render/GroundConform.cpp:
//   row 0     the depth's row (SceneDepth.hpp's RowOf): x / (raw - y) yards; z, w one over the target's width and height
//   rows 1-3  FrameU, FrameV, FrameH: the sheet's frame in VIEW space (u, v across the target, h over it in reaches)
//   row 4     the sheet's up in view space; w 1 for the over lay (its target alpha is square-rooted), 0 for added
//   row 5     the facing ramp's start and one over its span, the reach's end fade's span, 0 (ramps chosen by measurement)
//   rows 6-9  the inverse of the client's projection, four rows, VIEW space: view = mul(clip, inverseProjection)
//   row 10    the world's viewport in the target: x, y, width, height in pixels, origin top-left
//   row 11    unused (the block is a whole number of rows)
float4 Row(uint i) { return vk::RawBufferLoad<float4>(g_push.params + 16u * i, 16); }

float4 PsMain(float4 position : SV_Position) : SV_Target {
    if (g_push.params == 0 || g_push.paramBytes < PARAM_ROWS * 16 || g_push.depth == NO_SLOT || g_push.inputs[0] == NO_SLOT) {
        discard;
    }
    const float4 depthRow = Row(0);
    const float4 frameU = Row(1), frameV = Row(2), frameH = Row(3);
    const float4 up = Row(4), fades = Row(5);
    const float4 viewport = Row(10);

    // The world's point at this pixel. GroundConform.hlsl's VPOS is in the target's pixels too; its "view" comes from
    // the box's interpolated vertices, which lie on the very same eye ray. Reconstructing that ray from the inverse
    // projection gives the same point, with no geometry: p = ray * sceneZ, where ray.z is 1.
    const float2 uv = position.xy / g_push.targetSize;
    Texture2D sceneDepth = g_textures[NonUniformResourceIndex(g_push.depth & 0xFFFFu)];
    const float raw = sceneDepth.Load(int3(int2(position.xy), 0)).r;
    const float sceneZ = depthRow.x / (raw - depthRow.y);
    if (!(sceneZ > 0.0) || sceneZ >= 1.0e7 || raw >= 1.0) {
        discard;  // the sky, or a depth gone wrong: leave the target as it is
    }
    const float2 ndc = float2(2.0 * (uv.x - viewport.x) / viewport.z - 1.0,
                              1.0 - 2.0 * (uv.y - viewport.y) / viewport.w);
    const float4x4 inverseProjection = float4x4(Row(6), Row(7), Row(8), Row(9));
    const float4 atH = mul(float4(ndc, 1.0, 1.0), inverseProjection);
    if (!(atH.z != 0.0)) {
        discard;
    }
    const float3 at = atH.xyz / atH.z * sceneZ;

    // In the sheet's frame: inside the target and within the reach, or nothing.
    const float4 p = float4(at, 1.0);
    const float u = dot(frameU, p), v = dot(frameV, p), h = dot(frameH, p);
    if (u < 0.0 || v < 0.0 || u > 1.0 || v > 1.0 || abs(h) >= 1.0) {
        discard;
    }

    // Faded on what faces sideways (walls, the legs of what stands there) and toward the reach's ends (ramps chosen by measurement).
    const float3 n = normalize(cross(ddx(at), ddy(at)));
    const float facing = saturate((abs(dot(n, up.xyz)) - fades.x) * fades.y);
    const float ends = saturate((1.0 - abs(h)) / fades.z);
    const float weight = facing * ends;
    if (!(weight > 0.0)) {
        discard;
    }

    Texture2D target = g_textures[NonUniformResourceIndex(g_push.inputs[0] & 0xFFFFu)];
    SamplerState sampler = g_samplers[NonUniformResourceIndex(g_push.inputs[0] >> 16)];
    const float4 c = target.SampleLevel(sampler, float2(u, v), 0.0);
    const float alpha = up.w > 0.5 ? sqrt(c.a) : c.a;
    const float3 shaded = c.rgb * weight;
    const float3 scene = g_textures[NonUniformResourceIndex(g_push.scene & 0xFFFFu)]
                             .Load(int3(int2(position.xy), 0)).rgb;
    const float3 result = up.w > 0.5 ? scene * (1.0 - saturate(alpha * weight)) + shaded : scene + shaded;
    return float4(result, 1.0);
}
