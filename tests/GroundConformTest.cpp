// SPDX-License-Identifier: GPL-3.0-or-later
// The ground conform's rules and geometry, device-free (render/GroundConformRule.hpp): the spell sheets taken and left,
// the blends carried over, the offscreen projection and the lay frame against each other, and the box's faces covering
// each ray from the eye once.

#include "Check.hpp"

#include "render/GroundConformRule.hpp"

#include <cmath>
#include <cstdio>

using namespace wxl_modern_m2::render::groundconform;

namespace
{
    constexpr double kPi = 3.14159265358979323846;

    /// The client's look-at (GxuXformCreateLookAtSgCompat 0x006BFE60): rows (r.x, u.x, f.x), (r.y, u.y, f.y), (r.z, u.z,
    /// f.z), then the eye's translation; f forward, r = f x up, u = r x f.
    M4 LookAt(const double (&eye)[3], const double (&target)[3])
    {
        double f[3] = {target[0] - eye[0], target[1] - eye[1], target[2] - eye[2]};
        auto norm = [](double (&v)[3]) {
            const double l = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
            for (double& c : v)
                c /= l;
        };
        norm(f);
        const double up[3] = {0.0, 0.0, 1.0};
        double r[3] = {f[1] * up[2] - f[2] * up[1], f[2] * up[0] - f[0] * up[2], f[0] * up[1] - f[1] * up[0]};
        norm(r);
        double u[3] = {r[1] * f[2] - r[2] * f[1], r[2] * f[0] - r[0] * f[2], r[0] * f[1] - r[1] * f[0]};
        norm(u);
        M4 m = M4::Identity();
        for (int i = 0; i < 3; ++i) {
            m.m[i][0] = r[i];
            m.m[i][1] = u[i];
            m.m[i][2] = f[i];
        }
        for (int j = 0; j < 3; ++j)
            m.m[3][j] = -(eye[0] * m.m[0][j] + eye[1] * m.m[1][j] + eye[2] * m.m[2][j]);
        return m;
    }

    /// A model placed in the world: scale, turn about z (and a tilt about x), then translation.
    M4 Place(double scale, double yaw, double tilt, const double (&at)[3])
    {
        M4 s = M4::Identity();
        s.m[0][0] = s.m[1][1] = s.m[2][2] = scale;
        M4 z = M4::Identity();
        z.m[0][0] = std::cos(yaw), z.m[0][1] = std::sin(yaw), z.m[1][0] = -std::sin(yaw), z.m[1][1] = std::cos(yaw);
        M4 x = M4::Identity();
        x.m[1][1] = std::cos(tilt), x.m[1][2] = std::sin(tilt), x.m[2][1] = -std::sin(tilt), x.m[2][2] = std::cos(tilt);
        M4 m = Mul(Mul(s, x), z);
        for (int j = 0; j < 3; ++j)
            m.m[3][j] = at[j];
        return m;
    }

    /// The lightning sheet 1715082's box (-17, -17, 0.05)-(17, 17, 0.09).
    Box Sheet()
    {
        Box b;
        b.b[0] = -17.0, b.b[1] = -17.0, b.b[2] = 0.05;
        b.t[0] = 17.0, b.t[1] = 17.0, b.t[2] = 0.09;
        return b;
    }

    void Paths()
    {
        CHECK(IsSpell("spells\\7fx_shivarracoven_golganneth_lightning_debuff.m2"));
        CHECK(IsSpell("SPELLS/x.m2") && IsSpell("Spells\\Fire_Circle.m2"));
        CHECK(!IsSpell("spellsx\\a.m2") && !IsSpell("world\\spells\\a.m2") && !IsSpell("spell\\a.m2") && !IsSpell(nullptr) &&
              !IsSpell("") && !IsSpell("spells"));
    }

    void Blends()
    {
        CHECK(LayOf(2) == Lay::Over && LayOf(3) == Lay::Add && LayOf(10) == Lay::Add && LayOf(13) == Lay::OverPre);
        CHECK(LayOf(0) == Lay::None && LayOf(1) == Lay::None && LayOf(4) == Lay::None && LayOf(5) == Lay::None);
    }

    void Verdicts()
    {
        const Box sheet = Sheet();
        double ratio = 0.0, width = 0.0;
        CHECK(Flatness(sheet, ratio) && std::fabs(ratio - 0.04 / 34.0) < 1e-9);
        const double eye[3] = {-8000.0, 1200.0, 140.0}, target[3] = {-7990.0, 1205.0, 128.0};
        const M4 view = LookAt(eye, target);
        const double feet[3] = {-7988.0, 1206.0, 128.0};
        const M4 free = Mul(Place(0.4, 0.7, 0.0, feet), view);
        CHECK(Verdict(sheet, free, view, false, 0, 0.05, ratio, width) == Leave::None);
        CHECK(std::fabs(width - 13.6) < 1e-6);   // 34 yards at 0.4 (SpellVisualEffectName 60002's scale)
        CHECK(Verdict(sheet, free, view, true, kBaseAttachment, 0.05, ratio, width) == Leave::None);
        CHECK(Verdict(sheet, free, view, true, 1, 0.05, ratio, width) == Leave::NotAtBase);
        CHECK(Verdict(sheet, free, view, false, 0, 0.001, ratio, width) == Leave::NotFlat);
        const M4 tiny = Mul(Place(0.02, 0.0, 0.0, feet), view);
        CHECK(Verdict(sheet, tiny, view, false, 0, 0.05, ratio, width) == Leave::TooSmall);
        const M4 tilted = Mul(Place(0.4, 0.0, 30.0 * kPi / 180.0, feet), view);
        CHECK(Verdict(sheet, tilted, view, false, 0, 0.05, ratio, width) == Leave::Tilted);
        const M4 slight = Mul(Place(0.4, 0.0, 5.0 * kPi / 180.0, feet), view);
        CHECK(Verdict(sheet, slight, view, false, 0, 0.05, ratio, width) == Leave::None);
        Box tall = sheet;
        tall.t[2] = 10.0;
        CHECK(Verdict(tall, free, view, false, 0, 0.05, ratio, width) == Leave::NotFlat);
    }

    double Dot4(const float* row, const double (&v)[3]) { return row[0] * v[0] + row[1] * v[1] + row[2] * v[2] + row[3]; }

    /// The offscreen projection and the lay frame name the same texel for any point of the sheet, and the frame's height is
    /// the world's height over the sheet in reaches.
    void Frames()
    {
        const Box sheet = Sheet();
        const double eye[3] = {100.0, -40.0, 30.0}, target[3] = {110.0, -35.0, 12.0};
        const M4 view = LookAt(eye, target);
        const double feet[3] = {108.0, -36.0, 12.0};
        const M4 place = Place(0.4, 1.1, 0.0, feet);
        const M4 toView = Mul(place, view);
        Passes p;
        CHECK(Build(sheet, toView, 2.5, 512, p));
        CHECK(std::fabs(p.under - std::fmax(2.5, kSlope * 0.5 * p.width)) < 1e-9);
        CHECK(std::fabs(p.over - std::fmax(kUpShare * 2.5, kSlope * 0.5 * p.width)) < 1e-9);
        const double texel = 1.0 / 512.0;
        int bad = 0;
        for (int i = 0; i <= 10; ++i)
            for (int j = 0; j <= 10; ++j) {
                const double local[3] = {-17.0 + 3.4 * i, -17.0 + 3.4 * j, 0.07};
                double v[3];
                Point(toView, local, v);
                // The offscreen pass: the client's programs take the view position through c2-c5.
                double clip[4];
                for (int r = 0; r < 4; ++r)
                    clip[r] = Dot4(p.projection[r], v);
                const double u = Dot4(p.frame[0], v), w = Dot4(p.frame[1], v), h = Dot4(p.frame[2], v);
                // Its target coordinates: u = (x + 1) / 2, v = (1 - y) / 2 of the clip before the half-texel shift.
                const double tu = (clip[0] / clip[3] + texel + 1.0) / 2.0, tv = (1.0 - (clip[1] / clip[3] - texel)) / 2.0;
                // The sheet's own level within the reach: h = (down - up) / (down + up).
                const double level = (p.under - p.over) / (p.under + p.over);
                if (std::fabs(tu - u) > 1e-4 || std::fabs(tv - w) > 1e-4 || std::fabs(h - level) > 0.02 || u < 0.0 || u > 1.0 || w < 0.0 || w > 1.0)
                    ++bad;
                if (std::fabs(clip[2] / clip[3] - 0.5) > 1e-5)
                    ++bad;
            }
        CHECK(bad == 0);
        // A point the upper reach above the sheet's middle in the world: h = 1; the lower reach under it: h = -1.
        const double centre[3] = {0.0, 0.0, 0.07};
        double world[3];
        Point(place, centre, world);
        const double above[3] = {world[0], world[1], world[2] + p.over}, below[3] = {world[0], world[1], world[2] - p.under};
        double v[3];
        Point(view, above, v);
        CHECK(std::fabs(Dot4(p.frame[2], v) - 1.0) < 1e-4);
        Point(view, below, v);
        CHECK(std::fabs(Dot4(p.frame[2], v) + 1.0) < 1e-4);
        // The sheet's up in the view is the world's up there.
        const double len = std::sqrt(view.m[2][0] * view.m[2][0] + view.m[2][1] * view.m[2][1] + view.m[2][2] * view.m[2][2]);
        CHECK(std::fabs(p.up[0] - view.m[2][0] / len) < 1e-5 && std::fabs(p.up[1] - view.m[2][1] / len) < 1e-5 &&
              std::fabs(p.up[2] - view.m[2][2] / len) < 1e-5);
    }

    /// Ray-triangle test (barycentric): the distance along the ray to the triangle, or -1.
    double Hit(const double (&o)[3], const double (&d)[3], const float* a, const float* b, const float* c)
    {
        const double e1[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]}, e2[3] = {c[0] - a[0], c[1] - a[1], c[2] - a[2]};
        const double q[3] = {d[1] * e2[2] - d[2] * e2[1], d[2] * e2[0] - d[0] * e2[2], d[0] * e2[1] - d[1] * e2[0]};
        const double det = e1[0] * q[0] + e1[1] * q[1] + e1[2] * q[2];
        if (std::fabs(det) < 1e-12)
            return -1.0;
        const double s[3] = {o[0] - a[0], o[1] - a[1], o[2] - a[2]};
        const double uu = (s[0] * q[0] + s[1] * q[1] + s[2] * q[2]) / det;
        const double r[3] = {s[1] * e1[2] - s[2] * e1[1], s[2] * e1[0] - s[0] * e1[2], s[0] * e1[1] - s[1] * e1[0]};
        const double vv = (d[0] * r[0] + d[1] * r[1] + d[2] * r[2]) / det;
        if (uu < 0.0 || vv < 0.0 || uu + vv > 1.0)
            return -1.0;
        return (e2[0] * r[0] + e2[1] * r[1] + e2[2] * r[2]) / det;
    }

    /// From the eye (the view's origin), each ray that meets the box crosses the drawn faces once: from above it, beside
    /// it, under it and inside it.
    void Faces()
    {
        const Box sheet = Sheet();
        const double feet[3] = {50.0, 50.0, 10.0};
        const M4 place = Place(0.2, 0.0, 0.0, feet);   // unturned: the cases name the faces by the world axes
        struct Case
        {
            double eye[3];
            uint32_t triangles;
        };
        const Case cases[] = {
            {{50.0, 48.0, 30.0}, 10},    // above, over the sheet: every face but the top
            {{50.5, 49.0, 10.5}, 12},    // inside the box: all six
            {{20.0, 50.0, 25.0}, 8},     // above and to one side: neither the top nor the near side
            {{51.0, 49.0, -20.0}, 10},   // under it (a camera under the ground): every face but the bottom
        };
        for (const Case& c : cases) {
            const double target[3] = {50.0, 50.0, 10.0};
            const M4 view = LookAt(c.eye, target);
            Passes p;
            CHECK(Build(sheet, Mul(place, view), 2.0, 256, p));
            CHECK(p.triangles == c.triangles);
            int once = 0, other = 0;
            for (int i = 0; i < 400; ++i) {
                // Rays toward points spread over the box's middle level.
                const double local[3] = {-15.0 + 30.0 * ((i * 37) % 400) / 400.0, -15.0 + 30.0 * ((i * 91) % 400) / 400.0, 0.07};
                double v[3];
                Point(Mul(place, view), local, v);
                const double o[3] = {0.0, 0.0, 0.0};
                int crossings = 0;
                for (uint32_t t = 0; t < p.triangles; ++t)
                    if (Hit(o, v, p.corners[t * 3], p.corners[t * 3 + 1], p.corners[t * 3 + 2]) > 0.0)
                        ++crossings;
                // A ray through a shared edge meets both of its triangles: only clean rays are held to one.
                if (crossings == 1)
                    ++once;
                else if (crossings == 0 || crossings > 2)
                    ++other;
            }
            CHECK(other == 0 && once >= 390);
        }
    }

    void Inverses()
    {
        const double at[3] = {-1234.5, 678.25, 42.0};
        const M4 m = Place(0.37, 2.1, 0.2, at);
        M4 inv;
        CHECK(Inverse(m, inv));
        const M4 id = Mul(m, inv);
        double worst = 0.0;
        for (int i = 0; i < 4; ++i)
            for (int j = 0; j < 4; ++j)
                worst = std::fmax(worst, std::fabs(id.m[i][j] - (i == j ? 1.0 : 0.0)));
        CHECK(worst < 1e-9);
        M4 zero;
        CHECK(!Inverse(zero, inv));
    }

    void Shares()
    {
        const Box sheet = Sheet();
        const double eye[3] = {0.0, -20.0, 15.0}, target[3] = {0.0, 0.0, 0.0};
        const M4 view = LookAt(eye, target);
        const double feet[3] = {0.0, 0.0, 0.0};
        Passes p;
        CHECK(Build(sheet, Mul(Place(0.2, 0.0, 0.0, feet), view), 2.0, 256, p));
        // A projection of 90 degrees: rows x, y, z, w = z.
        const float projection[4][4] = {{1.0f, 0.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f, -0.1f}, {0.0f, 0.0f, 1.0f, 0.0f}};
        const double share = ScreenShare(p, projection);
        CHECK(share > 0.0 && share <= 1.0);
        Passes none;
        CHECK(ScreenShare(none, projection) == 0.0);
    }
}

int main()
{
    Paths();
    Blends();
    Verdicts();
    Frames();
    Faces();
    Inverses();
    Shares();
    if (g_failures)
        std::printf("%d failure(s)\n", g_failures);
    else
        std::printf("ground conform: all checks passed\n");
    return g_failures ? 1 : 0;
}
