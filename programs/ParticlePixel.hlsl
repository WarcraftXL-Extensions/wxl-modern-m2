// SPDX-License-Identifier: GPL-3.0-or-later
// The pixel programs (ps_3_0) of a newer model's particles and ribbons of several textures (src/render/MultiTexture.cpp):
// their three textures multiplied as retail combines them, then the vertex colour, the alpha test and the fog of the
// client's Combiners_Mod (Shaders\Pixel\ps_3_0\Combiners_Mod.bls, permutations 0 and 8: alpha test
// texkill(v.a * t.a - c2.w), fog lerp(c2.rgb, colour, fog)).
//
// Retail's combine (12.1.7 pixel\particle_3colortex_3alphatex.bls, permutation 104, read from its bytecode):
//   colour = (bit 0 ? t0 * t1 * t2 : t0 * t1).rgb * (bit 0 ? 4 : 2)
//   alpha  = t0.a * t1.a * t2.a * (bit 1 ? 4 : 2)
// then the vertex colour, the alpha saturated last; its ribbons' (pixel\gpuribbon.bls, permutations 2 and 3):
// t0 * t1 * t2 * colour * 4, the alpha saturated. The row below carries the factors, made on the CPU per draw.
//
// Defines, from the client's pixel permutation (shadow value + 4 PCF + 8 alpha test): ALPHATEST. The shadow
// permutations draw as the unshadowed one (particles take no shadow here).

float4 FogColor : register(c2);
// x the colour's factor, y the alpha's, z 1 when the third texture colours too (0: it scales the alpha alone), w unused.
float4 Combine : register(c16);

sampler2D Texture0 : register(s0);
sampler2D Texture1 : register(s1);
sampler2D Texture2 : register(s2);

struct Input
{
    float4 color : COLOR0;
    float2 t0 : TEXCOORD0;
    float2 t1 : TEXCOORD1;
    float2 t2 : TEXCOORD2;
    float fog : FOG;
};

float4 main(Input i) : COLOR0
{
    float4 a = tex2D(Texture0, i.t0);
    float4 b = tex2D(Texture1, i.t1);
    float4 c = tex2D(Texture2, i.t2);
    float4 two = a * b;
    float3 colour = lerp(two.rgb, two.rgb * c.rgb, Combine.z) * Combine.x * i.color.rgb;
    float alpha = saturate(two.a * c.a * Combine.y * i.color.a);
#if ALPHATEST
    clip(alpha - FogColor.w);
#endif
    return float4(lerp(FogColor.rgb, colour, i.fog), alpha);
}
