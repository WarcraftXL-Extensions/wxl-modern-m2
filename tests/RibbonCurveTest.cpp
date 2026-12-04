// SPDX-License-Identifier: GPL-3.0-or-later
// A ribbon's curve without the client (render/RibbonSpline.hpp): through every edge, straight and evenly spaced on a
// straight trail at an even rate, closer to a circle than the chords on a turning one, the colour and coordinates read
// linearly, the ring read across its end, edges of one time left uncut and never a number that is not one.

#include "Check.hpp"
#include "render/RibbonSpline.hpp"

#include <cmath>
#include <cstdio>
#include <vector>

namespace
{
    namespace rc = wxl_modern_m2::render::ribboncurve;

    /// A ring of `count` edges whose live ones start at `read`: edge k (oldest first) at `at(k)`, `age(k)`.
    template <class At, class Age>
    struct Made
    {
        std::vector<rc::Vertex> vertices;
        std::vector<float> ages;
        rc::Ring ring;
        Made(uint32_t count, uint32_t read, uint32_t live, At at, Age age)
            : vertices(2 * count), ages(count, 99.0f)
        {
            for (uint32_t k = 0; k < live; ++k) {
                const uint32_t i = (read + k) % count;
                float below[3], above[3];
                at(k, below, above);
                for (uint32_t a = 0; a < 3; ++a)
                    vertices[2 * i].p[a] = below[a], vertices[2 * i + 1].p[a] = above[a];
                for (uint32_t side = 0; side < 2; ++side) {
                    rc::Vertex& v = vertices[2 * i + side];
                    v.c[0] = static_cast<uint8_t>(10 * k), v.c[1] = 200, v.c[2] = static_cast<uint8_t>(255 - 10 * k), v.c[3] = 128;
                    v.tc[0] = 0.1f * static_cast<float>(k), v.tc[1] = static_cast<float>(side);
                }
                ages[i] = age(k);
            }
            ring.vertices = vertices.data(), ring.ages = ages.data(), ring.count = count;
            ring.read = read, ring.write = (read + live - 1) % count;
        }
    };

    bool Finite(const rc::Vertex& v) { return std::isfinite(v.p[0]) && std::isfinite(v.p[1]) && std::isfinite(v.p[2]); }
}

int main()
{
    // A straight trail at 20 m/s, 12 edges a second (the frostbolt's ribbons 3 and 4), its head just emitted.
    {
        const uint32_t live = 9;
        auto at = [](uint32_t k, float (&b)[3], float (&a)[3]) {
            const float x = 20.0f * static_cast<float>(k) / 12.0f;
            b[0] = x, b[1] = 0.0f, b[2] = -0.1f, a[0] = x, a[1] = 0.0f, a[2] = 0.1f;
        };
        auto age = [&](uint32_t k) { return static_cast<float>(live - 1 - k) / 12.0f; };
        Made<decltype(at), decltype(age)> m(12, 0, live, at, age);
        CHECK(m.ring.Edges() == live);
        std::vector<rc::Vertex> out(2 * rc::MostPoints(live, 4));
        const uint32_t n = rc::Subdivide(m.ring, 4, out.data());
        CHECK(n == (live - 1) * 4 + 1);
        for (uint32_t i = 0; i < n; ++i) {
            const float expected = 20.0f * static_cast<float>(i) / 48.0f;
            CHECK(std::fabs(out[2 * i].p[0] - expected) < 1e-4f);
            CHECK(std::fabs(out[2 * i].p[1]) < 1e-6f && std::fabs(out[2 * i + 1].p[2] - 0.1f) < 1e-6f);
        }
        // Through every edge, its colour and coordinates kept there; linear half way.
        for (uint32_t k = 0; k < live; ++k)
            for (uint32_t side = 0; side < 2; ++side) {
                const rc::Vertex& o = out[2 * (4 * k) + side];
                const rc::Vertex& e = m.vertices[2 * k + side];
                CHECK(o.p[0] == e.p[0] && o.p[2] == e.p[2] && o.c[0] == e.c[0] && o.c[2] == e.c[2] && o.tc[0] == e.tc[0]);
            }
        CHECK(out[2 * 2].c[0] == 5 && out[2 * 2].c[2] == 250 && std::fabs(out[2 * 2].tc[0] - 0.05f) < 1e-6f);
        CHECK(out[2 * 2 + 1].tc[1] == 1.0f);
    }

    // A turning trail (an edge every 30 degrees of a circle of radius 1.6): the curve stays by the circle where the
    // chords cut inside it; read across the ring's end.
    {
        const uint32_t live = 7, count = 10, read = 6;
        auto at = [](uint32_t k, float (&b)[3], float (&a)[3]) {
            const float t = 0.5235988f * static_cast<float>(k);
            b[0] = a[0] = 1.6f * std::cos(t), b[1] = a[1] = 1.6f * std::sin(t);
            b[2] = 0.0f, a[2] = 0.3f;
        };
        auto age = [&](uint32_t k) { return 0.01f * static_cast<float>(live - 1 - k); };
        Made<decltype(at), decltype(age)> m(count, read, live, at, age);
        CHECK(m.ring.Edges() == live && m.ring.write == 2);
        std::vector<rc::Vertex> out(2 * rc::MostPoints(live, 8));
        const uint32_t n = rc::Subdivide(m.ring, 8, out.data());
        CHECK(n == 6 * 8 + 1);
        float worstCurve = 0.0f;
        for (uint32_t i = 8; i < n - 8; ++i) {   // the inner segments (the ends' tangents are one-sided)
            const float r = std::hypot(out[2 * i].p[0], out[2 * i].p[1]);
            worstCurve = std::fmax(worstCurve, std::fabs(r - 1.6f));
        }
        const float chordGap = 1.6f * (1.0f - std::cos(0.2617994f));   // a chord's middle inside the circle
        std::printf("circle: the curve strays %.4f at most, a chord %.4f\n", worstCurve, chordGap);
        CHECK(worstCurve < 0.2f * chordGap);
        for (uint32_t i = 0; i < 2 * n; ++i)
            CHECK(Finite(out[i]));
    }

    // Edges of one time (two emitted in one update, the head of an emitter that stopped): no step cut, no tangent over
    // them, every number one; two live edges of one time; one live edge.
    {
        auto at = [](uint32_t k, float (&b)[3], float (&a)[3]) {
            b[0] = a[0] = static_cast<float>(k), b[1] = a[1] = 0.0f, b[2] = 0.0f, a[2] = 1.0f;
        };
        auto age = [](uint32_t k) { return k < 2 ? 0.5f : 0.0f; };
        Made<decltype(at), decltype(age)> m(8, 0, 4, at, age);
        std::vector<rc::Vertex> out(2 * rc::MostPoints(4, 4));
        const uint32_t n = rc::Subdivide(m.ring, 4, out.data());
        CHECK(n == 1 + 4 + 1 + 1);
        for (uint32_t i = 0; i < 2 * n; ++i)
            CHECK(Finite(out[i]));
        auto flat = [](uint32_t) { return 0.0f; };
        Made<decltype(at), decltype(flat)> two(4, 3, 2, at, flat);
        CHECK(rc::Subdivide(two.ring, 4, out.data()) == 2);
        Made<decltype(at), decltype(flat)> one(4, 1, 1, at, flat);
        CHECK(rc::Subdivide(one.ring, 4, out.data()) == 1);
        CHECK(rc::Subdivide(one.ring, 0, out.data()) == 1);
    }

    std::printf("%s (%d failure(s))\n", g_failures ? "FAILED" : "ok", g_failures);
    return g_failures ? 1 : 0;
}
