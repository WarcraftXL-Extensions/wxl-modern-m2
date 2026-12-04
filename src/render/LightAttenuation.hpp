// SPDX-License-Identifier: GPL-3.0-or-later
// A newer model's point light, given the reach its file asks for.
//
// The client never reads an M2 light's attenuation start and end: every CM2Light keeps the constant, linear and
// quadratic terms its constructor sets, 0, 0.7 and 0.03 (CM2Light::CM2Light, Wow.exe 0x00834A40; CM2Model::AnimateMT
// animates the colours, intensities and visibility, never the attenuation tracks; the glue-screen models hardcode
// 0, 0.7, 0.03). Its vertex programs light a vertex by colour * max(N.L, 0) / (c + l*d + q*d^2)
// (Shaders\Vertex\vs_3_0\Diffuse_T1.bls, permutation 3: c25, c26, c27 from CShaderEffect::ComputeLocalLights,
// Wow.exe 0x00872900). So 20 yards away a light gives 1/(14 + 12) = 4 % of its colour, whatever its file says.
//
// Retail's background of the mechagnome's selection screen (interface/glues/models/ui_mechagnome) is lit by nine point
// lights and nothing else (no directional light, every ambient intensity 0), four of them reaching 84 yards at full
// strength and fading out at 95: under the client's terms its far half (the lamp post and the crates, 20 yards from the
// nearest of its four lights) drew black. Retail's falloff between start and end is not confirmed (its M2 lighting
// is in shaders not decoded here): the curve below is chosen as the only one the client's programs can draw (no cut-off),
// 1 / (1 + (d / m)^2), m the middle of start and end: whole at the light, half at the middle of its fade, a fifth at
// twice that (the end of a light fading from its centre; a light of start 84 and end 95 keeps 47 % at its end, and
// spills past it).

#pragma once

namespace wxl_modern_m2::render
{
    /// The client's terms of a light (its vertex programs' c25, c26, c27): colour / (c + l*d + q*d^2).
    struct Attenuation
    {
        float constant = 0.0f, linear = 0.7f, quadratic = 0.03f; ///< CM2Light::CM2Light's, Wow.exe 0x00834A40
    };

    /// The terms that give a light of the file's attenuation start and end (yards) the curve 1 / (1 + (d / m)^2), m their
    /// middle (see above). False, `out` untouched, for a reach the file does not give: an end not above zero,
    /// a start below zero or past the end, a middle under a hundredth of a yard, or a value that is not a number.
    inline bool FileAttenuation(float start, float end, Attenuation& out)
    {
        if (!(end > 0.0f) || !(start >= 0.0f) || !(start <= end))
            return false;
        const float middle = 0.5f * (start + end);
        if (!(middle >= 0.01f))
            return false;
        out.constant = 1.0f;
        out.linear = 0.0f;
        out.quadratic = 1.0f / (middle * middle);
        return true;
    }

    /// What the client's vertex programs make of the terms at `distance` yards (before N.L and the colour).
    inline float Falloff(const Attenuation& a, float distance)
    {
        const float d = a.constant + a.linear * distance + a.quadratic * distance * distance;
        return d > 0.0f ? 1.0f / d : 1.0e30f; // the client's lighting saturates

    }
}
