// SPDX-License-Identifier: GPL-3.0-or-later
// The model vertex programs (vs_3_0) of the edge-fade effects: the client's own Diffuse_T1, Diffuse_T1_T2 and
// Diffuse_T1_Env (skinning by 0, 1 or 4 bone influences, the sun's lighting, fog, shadow coordinates), with the
// batch's alpha scaled by an edge fade. The pixel programs are the client's.
//
// KIND 3 is retail's VS_Diffuse_T1_T1, which the client lacks: both textures on the first coordinate set, each through
// its own matrix (c6-c7, c8-c9), as Diffuse_T1_T2 with the vertex's first set in place of its second; no edge fade.
//
// Defines, from the client's permutation (vertex = lit + 2 * (local lights + 5 * (influences + 3 * shadow))):
//   KIND       0: one texture coordinate set, 1: two sets, 2: the second texture on the environment sphere, 3: the
//              first set twice (VS_Diffuse_T1_T1)
//   LIT        1: the sun lights the vertex by its normal
//   LIGHTS     0 to 4 local lights besides the sun (lit vertices only)
//   INFLUENCES 0, 1 or 2 (none, one bone index, four weights and indices)
//   SHADOW     0, 1 (one shadow map), 2 (three)

float4 Projection[4] : register(c2);
float4 TextureRows[4] : register(c6);
float4 Ambient : register(c10);       // the sun's ambient colour
float4 SunColor : register(c11);
float4 SunDirection : register(c12);
float4 LightColor[4] : register(c17);
float4 LightPosition[4] : register(c21);
float4 Attenuation0 : register(c25);  // a light's constant, linear and quadratic terms: one component each
float4 Attenuation1 : register(c26);
float4 Attenuation2 : register(c27);
float4 Diffuse : register(c28);
float4 Emissive : register(c29);
float4 FogRow : register(c30);
float4 Bones[192] : register(c31);    // three rows a bone
float4 ShadowRows[12] : register(c224);

// The edge fade of the batch being drawn, set by the extension: x the dot product the fade starts at, y one over
// the span to full opacity, z its exponent, w 1 when the batch has an edge fade (0 leaves the alpha alone).
float4 EdgeFade : register(c240);

// The first texture coordinate set after the textures': the shadow receiver's view position, view normal and shadow
// coordinates follow them, as the client's pixel programs read them.
#if KIND == 0
#define VIEW_POSITION TEXCOORD1
#define VIEW_NORMAL TEXCOORD2
#define SHADOW_0 TEXCOORD3
#define SHADOW_1 TEXCOORD4
#define SHADOW_2 TEXCOORD5
#else
#define VIEW_POSITION TEXCOORD2
#define VIEW_NORMAL TEXCOORD3
#define SHADOW_0 TEXCOORD4
#define SHADOW_1 TEXCOORD5
#define SHADOW_2 TEXCOORD6
#endif

struct VertexIn
{
    float4 position : POSITION;
#if INFLUENCES == 2
    float4 weights : BLENDWEIGHT;
#endif
#if INFLUENCES >= 1
    float4 indices : BLENDINDICES;
#endif
    float3 normal : NORMAL;
    float2 uv0 : TEXCOORD0;
#if KIND == 1
    float2 uv1 : TEXCOORD1;
#endif
};

struct VertexOut
{
    float4 position : POSITION;
    float4 color : COLOR0;
    float2 t0 : TEXCOORD0;
#if KIND >= 1
    float2 t1 : TEXCOORD1;
#endif
#if SHADOW >= 1
    float3 viewPosition : VIEW_POSITION;
    float3 viewNormal : VIEW_NORMAL;
#if SHADOW == 1
    float3 shadow : SHADOW_0;
#else
    float4 shadow0 : SHADOW_0;
    float4 shadow1 : SHADOW_1;
    float4 shadow2 : SHADOW_2;
#endif
#endif
    float fog : FOG;
};

VertexOut main(VertexIn input)
{
    VertexOut o;

    // The bone matrix's three rows, blended by the vertex's influences.
    float4 rowX, rowY, rowZ;
#if INFLUENCES == 0
    rowX = Bones[0];
    rowY = Bones[1];
    rowZ = Bones[2];
#elif INFLUENCES == 1
    int3 at = (int3)(input.indices.x * 3.0 + float3(0, 1, 2));
    rowX = Bones[at.x];
    rowY = Bones[at.y];
    rowZ = Bones[at.z];
#else
    int4 at = (int4)(input.indices * 3.0);
    rowX = input.weights.x * Bones[at.x] + input.weights.y * Bones[at.y] + input.weights.z * Bones[at.z] + input.weights.w * Bones[at.w];
    rowY = input.weights.x * Bones[at.x + 1] + input.weights.y * Bones[at.y + 1] + input.weights.z * Bones[at.z + 1] + input.weights.w * Bones[at.w + 1];
    rowZ = input.weights.x * Bones[at.x + 2] + input.weights.y * Bones[at.y + 2] + input.weights.z * Bones[at.z + 2] + input.weights.w * Bones[at.w + 2];
#endif

    float4 view = float4(dot(rowX, input.position), dot(rowY, input.position), dot(rowZ, input.position), 1.0);
    o.position = float4(dot(Projection[0], view), dot(Projection[1], view), dot(Projection[2], view), dot(Projection[3], view));

    float3 normal = normalize(float3(dot(rowX.xyz, input.normal), dot(rowY.xyz, input.normal), dot(rowZ.xyz, input.normal)));

    // The client's lighting: the sun's ambient and diffuse, or the material's colour alone.
#if LIT
    float3 light = saturate(dot(-SunDirection.xyz, normal)) * Ambient.xyz + SunColor.xyz;
    float attenuation0[4] = {Attenuation0.x, Attenuation0.y, Attenuation0.z, Attenuation0.w};
    float attenuation1[4] = {Attenuation1.x, Attenuation1.y, Attenuation1.z, Attenuation1.w};
    float attenuation2[4] = {Attenuation2.x, Attenuation2.y, Attenuation2.z, Attenuation2.w};
    [unroll] for (int i = 0; i < LIGHTS; ++i)
    {
        float3 toLight = LightPosition[i].xyz - view.xyz;
        float squared = dot(toLight, toLight);
        float inverse = rsqrt(squared);
        float strength = 1.0 / (attenuation0[i] + attenuation1[i] * squared * inverse + attenuation2[i] * squared);
        light += LightColor[i].xyz * (strength * max(dot(toLight, normal) * inverse, 0.0));
    }
    light = saturate(light);
    o.color = saturate(Diffuse * float4(light, 1.0) + Emissive);
#else
    o.color = saturate(Diffuse + Emissive);
#endif

#if KIND != 3
    // The edge fade: the angle between the surface and the eye, ramped from the start to full opacity.
    float3 toEye = -normalize(view.xyz);
    float edge = pow(saturate((abs(dot(normal, toEye)) - EdgeFade.x) * EdgeFade.y), EdgeFade.z);
    o.color.w *= lerp(1.0, edge, EdgeFade.w);
#endif

    float3 coords0 = float3(input.uv0, 1.0);
    o.t0 = float2(dot(TextureRows[0].xyw, coords0), dot(TextureRows[1].xyw, coords0));
#if KIND == 1
    float3 coords1 = float3(input.uv1, 1.0);
    o.t1 = float2(dot(TextureRows[2].xyw, coords1), dot(TextureRows[3].xyw, coords1));
#elif KIND == 3
    o.t1 = float2(dot(TextureRows[2].xyw, coords0), dot(TextureRows[3].xyw, coords0));
#elif KIND == 2
    float3 fromEye = normalize(view.xyz);
    float3 mirrored = 2.0 * dot(-fromEye, normal) * -normal - fromEye;
    mirrored.z += 1.0;
    o.t1 = mirrored.xy * rsqrt(dot(mirrored, mirrored)) * 0.5 + 0.5;
#endif

    o.fog = min(pow(max(view.z * FogRow.x + FogRow.y, 0.0), FogRow.z), 1.0);

#if SHADOW >= 1
    o.viewPosition = view.xyz;
    o.viewNormal = normal;
#if SHADOW == 1
    o.shadow = float3(dot(view, ShadowRows[0]), dot(view, ShadowRows[1]), dot(view, ShadowRows[2]));
#else
    o.shadow0 = float4(dot(view, ShadowRows[0]), dot(view, ShadowRows[1]), dot(view, ShadowRows[2]), dot(view, ShadowRows[9]));
    o.shadow1 = float4(dot(view, ShadowRows[3]), dot(view, ShadowRows[4]), dot(view, ShadowRows[5]), dot(view, ShadowRows[10]));
    o.shadow2 = float4(dot(view, ShadowRows[6]), dot(view, ShadowRows[7]), dot(view, ShadowRows[8]), dot(view, ShadowRows[11]));
#endif
#endif
    return o;
}
