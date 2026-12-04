// SPDX-License-Identifier: GPL-3.0-or-later
// RibbonCurve: a ribbon drawn as retail draws it, a cubic between each two of its edges cut into steps
// (render/RibbonSpline.hpp), instead of the client's straight chords.
//
// The client's CRibbonEmitter::Render (Wow.exe 0x00980B70) streams the emitter's ring of edges (m_vertices, two an edge)
// and draws a strip from m_readPos to m_writePos. Followed here, for a ribbon drawn by CM2SceneRender::DrawRibbon
// (0x00820F40, the scope set by render/MultiTexture.cpp's link on it): the curve is built into our buffer, the emitter's
// ring is pointed at it for the client's Render (its materials, states and textures as they are) and given back when it
// returns. Nothing the emitter keeps is changed: its edges, ages and bounds are the client's.
// Off (RibbonCurve 0): the client's chords. Followed at once. A line every 20 s while ribbons are drawn gives their
// frames, edges and points, and the time of their draws (curve built and drawn) a frame: the same line with RibbonCurve
// 0 measures the client's chords.

#pragma once

#include <cstdint>

namespace wxl_modern_m2::client
{
    struct CM2Model;
    struct CM2Scene;
}

namespace wxl_modern_m2::render::ribboncurve
{
    /// Links CRibbonEmitter::Render; false when not in (logged by the caller: the client's chords).
    bool Install();
    /// RibbonCurve (0 off, 1 newer models' ribbons, 2 every ribbon) and RibbonCurveSteps (1 to 16).
    void Configure(int mode, int steps);

    /// A ribbon's draw (CM2SceneRender::DrawRibbon): the ribbon `index` of `model` in `scene`'s frame.
    class Scope
    {
    public:
        Scope(const client::CM2Model* model, const client::CM2Scene* scene, uint32_t index);
        ~Scope();
        Scope(const Scope&) = delete;
        Scope& operator=(const Scope&) = delete;
    };
}
