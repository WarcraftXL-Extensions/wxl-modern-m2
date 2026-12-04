// SPDX-License-Identifier: GPL-3.0-or-later
// A ribbon's edges joined by a cubic between each two, cut into steps, as retail draws its ribbons; no client code (the
// tests build it alone).
//
// The client (CRibbonEmitter::Render, Wow.exe 0x00980B70) draws a strip through the edges its Update kept: two vertices
// an edge (below, above), straight chords between them. Retail (12.1.7 vertex\gpuribbon.bls, permutation 0) draws each
// segment between two control points as a cubic polynomial of each side (cb1[seg*8+1..4] below, cb1[seg*8+5..8] above:
// c0 + c1 t + c2 t^2 + c3 t^3), sampled at t = step / steps (steps = cb1[0].y), and reads the u coordinate, the age and
// the drop of its control points (cb1[185+seg].xyz) linearly in t; its colour is lerp(cb0[12], cb0[11], age / life),
// linear in t too. The polynomials are made on retail's CPU (not readable), so which cubic is not confirmed. Here: a Hermite cubic of
// each side through the two edges, its tangents taken from the neighbouring edges over their ages (Catmull-Rom on the
// edges' times: (P[k+1] - P[k-1]) / (time[k+1] - time[k-1]), one-sided at the two ends), so the curve passes through
// every edge the client draws and a ribbon emitted at an even rate keeps its spacing. The colour and the coordinates are
// read linearly between the two edges, as retail reads them.

#pragma once

#include <cstdint>

namespace wxl_modern_m2::render::ribboncurve
{
    /// The client's ribbon vertex (CGxVertexPCT): position, colour (BGRA), texture coordinates.
    struct Vertex
    {
        float p[3];
        uint8_t c[4];
        float tc[2];
    };
    static_assert(sizeof(Vertex) == 24, "CGxVertexPCT is 24 bytes");

    /// Two edges closer in time than this are one point: no tangent is taken over them, no step is cut between them.
    inline constexpr float kSameTime = 1.0e-5f;

    /// The ring the client keeps its edges in (CRibbonEmitter: m_vertices two an edge, m_edgeAges, m_readPos the
    /// oldest, m_writePos the newest, its head, drawn too).
    struct Ring
    {
        const Vertex* vertices = nullptr;   ///< two an edge: below, above
        const float* ages = nullptr;        ///< an edge's age in seconds
        uint32_t count = 0;                 ///< the ring's edges
        uint32_t read = 0, write = 0;

        /// The edges drawn: from read to write, both in.
        uint32_t Edges() const { return count ? (write + count - read) % count + 1 : 0; }
        uint32_t At(uint32_t k) const { return (read + k) % count; }
    };

    /// The points a ring's curve takes at most (pairs of vertices): `steps` a segment and the newest edge.
    inline uint32_t MostPoints(uint32_t edges, uint32_t steps) { return edges ? (edges - 1) * steps + 1 : 0; }

    namespace detail
    {
        /// An edge's time: minus its age (the newest is the latest).
        inline float Time(const Ring& r, uint32_t k) { return -r.ages[r.At(k)]; }
        inline const float* Position(const Ring& r, uint32_t k, uint32_t side) { return r.vertices[2 * r.At(k) + side].p; }

        /// The tangent (per second) of a side at edge k: over its two neighbours, one-sided at the ends; none when they
        /// share a time.
        inline void Tangent(const Ring& r, uint32_t n, uint32_t k, uint32_t side, float (&out)[3])
        {
            const uint32_t a = k ? k - 1 : 0, b = k + 1 < n ? k + 1 : n - 1;
            const float span = Time(r, b) - Time(r, a);
            const float* pa = Position(r, a, side);
            const float* pb = Position(r, b, side);
            for (uint32_t i = 0; i < 3; ++i)
                out[i] = span > kSameTime ? (pb[i] - pa[i]) / span : 0.0f;
        }

        inline uint8_t Mix(uint8_t a, uint8_t b, float t)
        {
            const float v = static_cast<float>(a) + (static_cast<float>(b) - static_cast<float>(a)) * t + 0.5f;
            return static_cast<uint8_t>(v < 0.0f ? 0.0f : v > 255.0f ? 255.0f : v);
        }
    }

    /// Writes the ring's curve into `out` (room for 2 * MostPoints vertices), oldest first, two vertices a point;
    /// returns the points written. A segment of two edges of one time is not cut (its first edge alone).
    inline uint32_t Subdivide(const Ring& r, uint32_t steps, Vertex* out)
    {
        const uint32_t n = r.Edges();
        if (!n || !out)
            return 0;
        if (steps < 1)
            steps = 1;
        uint32_t points = 0;
        for (uint32_t k = 0; k + 1 < n; ++k) {
            const float h = detail::Time(r, k + 1) - detail::Time(r, k);
            const uint32_t cut = h > kSameTime ? steps : 1;
            const Vertex* v0 = &r.vertices[2 * r.At(k)];
            const Vertex* v1 = &r.vertices[2 * r.At(k + 1)];
            float m0[2][3] = {}, m1[2][3] = {};
            if (cut > 1)
                for (uint32_t side = 0; side < 2; ++side) {
                    detail::Tangent(r, n, k, side, m0[side]);
                    detail::Tangent(r, n, k + 1, side, m1[side]);
                }
            for (uint32_t s = 0; s < cut; ++s) {
                const float t = static_cast<float>(s) / static_cast<float>(cut);
                const float t2 = t * t, t3 = t2 * t;
                // Hermite: h00 P0 + h10 h M0 + h01 P1 + h11 h M1.
                const float h00 = 2.0f * t3 - 3.0f * t2 + 1.0f, h10 = (t3 - 2.0f * t2 + t) * h;
                const float h01 = -2.0f * t3 + 3.0f * t2, h11 = (t3 - t2) * h;
                for (uint32_t side = 0; side < 2; ++side) {
                    Vertex& o = out[2 * points + side];
                    const Vertex& a = v0[side];
                    const Vertex& b = v1[side];
                    for (uint32_t i = 0; i < 3; ++i)
                        o.p[i] = s ? h00 * a.p[i] + h10 * m0[side][i] + h01 * b.p[i] + h11 * m1[side][i] : a.p[i];
                    for (uint32_t i = 0; i < 4; ++i)
                        o.c[i] = s ? detail::Mix(a.c[i], b.c[i], t) : a.c[i];
                    for (uint32_t i = 0; i < 2; ++i)
                        o.tc[i] = a.tc[i] + (b.tc[i] - a.tc[i]) * t;
                }
                ++points;
            }
        }
        out[2 * points] = r.vertices[2 * r.At(n - 1)];
        out[2 * points + 1] = r.vertices[2 * r.At(n - 1) + 1];
        return points + 1;
    }
}
