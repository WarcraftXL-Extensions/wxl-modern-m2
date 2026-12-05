// SPDX-License-Identifier: GPL-3.0-or-later
// A flat spell effect laid on the ground (src/render/GroundConform.cpp). The effect's batch was drawn seen from
// above into a target of its own (its sheet's box over the target); here a box about the sheet, reaching under and
// above it, is drawn over the scene: each pixel reads the world's depth (wxl.scene's INTZ), finds the point of the world
// it shows, takes that point into the sheet's frame and reads the target where the point lies under or over the sheet.
// The same as retail's screen-space decals (12.1.7 pixel\decal.bls: the scene's depth at the pixel, the point made
// again, taken into the decal's space, discarded outside its shape). Compiled to vs_3_0 and ps_3_0.
//
// Vertex rows: c0-c3 the client's projection (CShaderEffect::UpdateProjMatrix's rows: clip = dot(row, view)).
// Pixel rows: c0 the depth's row (viewZ = x / (raw - y); z, w one over the depth's width and height: wxl::d3d9::DepthRow);
// c1-c3 the sheet's frame from the view (u, v across the target, h the height over the sheet in reaches);
// c4 (xyz the sheet's up in the view, w 1 when the target's alpha was blended over itself: its square root is the
// coverage); c5 (the up-facing ramp's start and one over its span, the height fade's span in reaches, 0).
// Samplers: 0 the depth (point), 1 the target (linear, clamped).

#if VERTEX

float4 Projection[4] : register(c0);

struct VsIn
{
    float3 view : POSITION;
};

struct VsOut
{
    float4 position : POSITION;
    float3 view : TEXCOORD0;
};

VsOut main(VsIn i)
{
    VsOut o;
    const float4 v = float4(i.view, 1.0);
    o.position = float4(dot(Projection[0], v), dot(Projection[1], v), dot(Projection[2], v), dot(Projection[3], v));
    o.view = i.view;
    return o;
}

#else

float4 DepthRow : register(c0);
float4 FrameU : register(c1);
float4 FrameV : register(c2);
float4 FrameH : register(c3);
float4 Up : register(c4);
float4 Fades : register(c5);

sampler2D SceneDepth : register(s0);
sampler2D Target : register(s1);

float4 main(float2 vpos : VPOS, float3 view : TEXCOORD0) : COLOR0
{
    // The world's point at this pixel, along the ray through the box's own point.
    const float raw = tex2Dlod(SceneDepth, float4((vpos + 0.25) * DepthRow.zw, 0, 0)).x;
    const float sceneZ = DepthRow.x / (raw - DepthRow.y);
    clip(sceneZ);
    const float3 p = view * (sceneZ / view.z);

    // In the sheet's frame: inside the target and within the reach, or nothing.
    const float4 at = float4(p, 1.0);
    const float u = dot(FrameU, at), v = dot(FrameV, at), h = dot(FrameH, at);
    clip(float4(u, v, 1.0 - u, 1.0 - v));
    clip(1.0 - abs(h));

    // Faded on what faces sideways (walls, the legs of what stands there) and toward the reach's ends (ramps chosen by measurement).
    const float3 n = normalize(cross(ddx(p), ddy(p)));
    const float facing = saturate((abs(dot(n, Up.xyz)) - Fades.x) * Fades.y);
    const float ends = saturate((1.0 - abs(h)) / Fades.z);
    const float weight = facing * ends;

    float4 c = tex2Dlod(Target, float4(u, v, 0, 0));
    c.a = Up.w > 0.5 ? sqrt(c.a) : c.a;
    return c * weight;
}

#endif
