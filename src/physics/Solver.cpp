// SPDX-License-Identifier: GPL-3.0-or-later
// The physics solver (physics/Solver.hpp): rigid bodies from a rig, stepped by extended position-based dynamics.

#include "physics/Solver.hpp"

#include <algorithm>
#include <cmath>

namespace wxl_modern_m2::physics
{
    namespace
    {
        constexpr float kPi = 3.14159265358979f;
        constexpr float kDegrees = kPi / 180.0f;

        V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
        V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
        V3 operator*(V3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
        float Dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
        V3 Cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
        float Length(V3 a) { return std::sqrt(Dot(a, a)); }
        V3 Unit(V3 a)
        {
            const float l = Length(a);
            return l > 1e-12f ? a * (1.0f / l) : V3{};
        }

        Q Mul(Q a, Q b)
        {
            return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
                    a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
        }
        Q Conj(Q q) { return {-q.x, -q.y, -q.z, q.w}; }

        /// q turned by the small rotation vector r: q + 0.5 (r, 0) q, normalised.
        Q Turn(Q q, V3 r)
        {
            // Past a tenth of a radian, the exact turn: a light link whose anchor lies far from its centre (a helmet's
            // chain) takes corrections of tens of degrees, which the first-order form shortens on
            // normalising, leaving its joints apart.
            const float a2 = r.x * r.x + r.y * r.y + r.z * r.z;
            if (a2 > 0.01f)
            {
                const float a = std::sqrt(a2), s = std::sin(a * 0.5f) / a;
                return Normalize(Mul({r.x * s, r.y * s, r.z * s, std::cos(a * 0.5f)}, q));
            }
            const Q d = Mul({r.x, r.y, r.z, 0.0f}, q);
            return Normalize({q.x + 0.5f * d.x, q.y + 0.5f * d.y, q.z + 0.5f * d.z, q.w + 0.5f * d.w});
        }

        /// The rotation vector of q (axis times angle), the shorter way.
        V3 RotationVector(Q q)
        {
            if (q.w < 0.0f)
                q = {-q.x, -q.y, -q.z, -q.w};
            const V3 v{q.x, q.y, q.z};
            const float s = Length(v);
            if (s < 1e-9f)
                return v * 2.0f;
            return v * (2.0f * std::atan2(s, q.w) / s);
        }

        /// The rotation vector of q for a small turn (2 v, the shorter way): a spring's pull, where the angle's last
        /// digits do not matter.
        V3 SmallRotation(Q q)
        {
            const float k = q.w < 0.0f ? -2.0f : 2.0f;
            return {q.x * k, q.y * k, q.z * k};
        }

        V3 Of(const format::phys::Vec3& v) { return {v.x, v.y, v.z}; }

        struct M3
        {
            float m[9] = {};
        };
        M3 Add(M3 a, const M3& b)
        {
            for (int i = 0; i < 9; ++i)
                a.m[i] += b.m[i];
            return a;
        }
        V3 Apply(const float* m, V3 v)
        {
            return {m[0] * v.x + m[1] * v.y + m[2] * v.z, m[3] * v.x + m[4] * v.y + m[5] * v.z, m[6] * v.x + m[7] * v.y + m[8] * v.z};
        }
        /// I = a Id + b u u^T.
        M3 AxisTensor(float a, float b, V3 u)
        {
            M3 t;
            const float c[3] = {u.x, u.y, u.z};
            for (int r = 0; r < 3; ++r)
                for (int k = 0; k < 3; ++k)
                    t.m[r * 3 + k] = (r == k ? a : 0.0f) + b * c[r] * c[k];
            return t;
        }
        /// Parallel axes: m (|d|^2 Id - d d^T).
        M3 Shift(float mass, V3 d) { return AxisTensor(mass * Dot(d, d), -mass, d); }
        bool Invert(const M3& a, float* out)
        {
            const float* m = a.m;
            const float c0 = m[4] * m[8] - m[5] * m[7], c1 = m[5] * m[6] - m[3] * m[8], c2 = m[3] * m[7] - m[4] * m[6];
            const float det = m[0] * c0 + m[1] * c1 + m[2] * c2;
            if (!(std::fabs(det) > 1e-30f))
                return false;
            const float i = 1.0f / det;
            out[0] = c0 * i, out[1] = (m[2] * m[7] - m[1] * m[8]) * i, out[2] = (m[1] * m[5] - m[2] * m[4]) * i;
            out[3] = c1 * i, out[4] = (m[0] * m[8] - m[2] * m[6]) * i, out[5] = (m[2] * m[3] - m[0] * m[5]) * i;
            out[6] = c2 * i, out[7] = (m[1] * m[6] - m[0] * m[7]) * i, out[8] = (m[0] * m[4] - m[1] * m[3]) * i;
            return true;
        }

        /// One shape's mass, centre (from the body's origin) and inertia about that centre. Sizes and the mass of a
        /// convex hull or box are approximations: a capsule as a cylinder its length plus a radius, a hull as half
        /// of its bounding box.
        bool ShapeMass(const format::phys::Rig& rig, const format::phys::Shape& s, float& mass, V3& centre, M3& inertia)
        {
            using format::phys::ShapeType;
            const float density = s.density > 0.0f ? s.density : 1000.0f;
            switch (static_cast<ShapeType>(s.type))
            {
                case ShapeType::Capsule:
                {
                    const auto& c = rig.capsules[s.index];
                    const V3 a = Of(c.a), b = Of(c.b);
                    const float r = std::max(c.radius, 0.005f), len = Length(b - a);
                    mass = density * (kPi * r * r * len + 4.0f / 3.0f * kPi * r * r * r);
                    centre = (a + b) * 0.5f;
                    const float l = len + r, along = mass * r * r * 0.5f, across = mass * (3.0f * r * r + l * l) / 12.0f;
                    inertia = AxisTensor(across, along - across, len > 1e-6f ? (b - a) * (1.0f / len) : V3{0, 0, 1});
                    return true;
                }
                case ShapeType::Sphere:
                {
                    const auto& c = rig.spheres[s.index];
                    const float r = std::max(c.radius, 0.005f);
                    mass = density * 4.0f / 3.0f * kPi * r * r * r;
                    centre = Of(c.centre);
                    inertia = AxisTensor(0.4f * mass * r * r, 0.0f, {});
                    return true;
                }
                case ShapeType::Box:
                {
                    const auto& c = rig.boxes[s.index];
                    const V3 e{std::fabs(c.c.x), std::fabs(c.c.y), std::fabs(c.c.z)};
                    mass = density * 8.0f * e.x * e.y * e.z;
                    centre = Of(c.frame.origin);
                    const V3 axes[3] = {Unit(Of(c.frame.x)), Unit(Of(c.frame.y)), Unit(Of(c.frame.z))};
                    const float d[3] = {mass * (e.y * e.y + e.z * e.z) / 3.0f, mass * (e.x * e.x + e.z * e.z) / 3.0f,
                                        mass * (e.x * e.x + e.y * e.y) / 3.0f};
                    inertia = {};
                    for (int k = 0; k < 3; ++k)
                        inertia = Add(inertia, AxisTensor(0.0f, d[k], axes[k]));
                    return mass > 0.0f;
                }
                case ShapeType::Polytope:
                {
                    const auto& p = rig.polytopes[s.index];
                    if (!p.count || p.first + p.count > rig.hullVertices.size())
                        return false;
                    V3 lo = Of(rig.hullVertices[p.first]), hi = lo, sum{};
                    for (uint32_t v = 0; v < p.count; ++v)
                    {
                        const V3 q = Of(rig.hullVertices[p.first + v]);
                        lo = {std::min(lo.x, q.x), std::min(lo.y, q.y), std::min(lo.z, q.z)};
                        hi = {std::max(hi.x, q.x), std::max(hi.y, q.y), std::max(hi.z, q.z)};
                        sum = sum + q;
                    }
                    const V3 e = (hi - lo) * 0.5f;
                    mass = density * 0.5f * 8.0f * std::max(e.x, 0.005f) * std::max(e.y, 0.005f) * std::max(e.z, 0.005f);
                    centre = sum * (1.0f / float(p.count));
                    inertia = {};
                    inertia.m[0] = mass * (e.y * e.y + e.z * e.z) / 3.0f;
                    inertia.m[4] = mass * (e.x * e.x + e.z * e.z) / 3.0f;
                    inertia.m[8] = mass * (e.x * e.x + e.y * e.y) / 3.0f;
                    return true;
                }
            }
            return false;
        }

        /// A body's inverse mass and world inverse inertia at a step (zero for a kinematic body).
        struct Inverse
        {
            float m = 0.0f;
            float i[9] = {};
        };

        Inverse InverseOf(const Body& b, const BodyState& s, float scale)
        {
            Inverse out;
            if (!b.dynamic)
                return out;
            out.m = b.invMass;
            // R I^-1 R^T, the inertia of a body `scale` times its size (its mass kept): over scale^2.
            const V3 c0 = Rotate(s.q, {1, 0, 0}), c1 = Rotate(s.q, {0, 1, 0}), c2 = Rotate(s.q, {0, 0, 1});
            const float r[9] = {c0.x, c1.x, c2.x, c0.y, c1.y, c2.y, c0.z, c1.z, c2.z};
            float t[9];
            for (int a = 0; a < 3; ++a)
                for (int k = 0; k < 3; ++k)
                    t[a * 3 + k] = r[a * 3 + 0] * b.invInertia[0 * 3 + k] + r[a * 3 + 1] * b.invInertia[1 * 3 + k] + r[a * 3 + 2] * b.invInertia[2 * 3 + k];
            const float k2 = 1.0f / std::max(scale * scale, 1e-6f);
            for (int a = 0; a < 3; ++a)
                for (int k = 0; k < 3; ++k)
                    out.i[a * 3 + k] = (t[a * 3 + 0] * r[k * 3 + 0] + t[a * 3 + 1] * r[k * 3 + 1] + t[a * 3 + 2] * r[k * 3 + 2]) * k2;
            return out;
        }

        /// Moves A's point at rA and B's at rB together by `d` (B's minus A's), weighted (XPBD positional correction),
        /// with `soft` (alpha tilde over the generalised inverse mass; 0: rigid).
        void Positional(BodyState& A, const Inverse& ia, BodyState& B, const Inverse& ib, V3 rA, V3 rB, V3 d, float soft)
        {
            const float c = Length(d);
            if (c < 1e-7f)
                return;
            const V3 n = d * (1.0f / c);
            const V3 ra = Cross(rA, n), rb = Cross(rB, n);
            const float wa = ia.m + Dot(ra, Apply(ia.i, ra)), wb = ib.m + Dot(rb, Apply(ib.i, rb)), w = wa + wb;
            if (w <= 0.0f)
                return;
            const V3 p = n * (c / (w * (1.0f + soft)));
            if (ia.m > 0.0f)
            {
                A.x = A.x + p * ia.m;
                A.q = Turn(A.q, Apply(ia.i, Cross(rA, p)));
            }
            if (ib.m > 0.0f)
            {
                B.x = B.x - p * ib.m;
                B.q = Turn(B.q, Apply(ib.i, Cross(rB, p)) * -1.0f);
            }
        }

        /// Turns B by `r` relative to A (axis times angle), shared by their inverse inertias, with `soft` as above.
        void Angular(BodyState& A, const Inverse& ia, BodyState& B, const Inverse& ib, V3 r, float soft)
        {
            const float th = Length(r);
            if (th < 1e-7f)
                return;
            const V3 n = r * (1.0f / th);
            const float wa = Dot(n, Apply(ia.i, n)), wb = Dot(n, Apply(ib.i, n)), w = wa + wb;
            if (w <= 0.0f)
                return;
            const V3 p = n * (th / (w * (1.0f + soft)));
            if (ia.m > 0.0f)
                A.q = Turn(A.q, Apply(ia.i, p) * -1.0f);
            if (ib.m > 0.0f)
                B.q = Turn(B.q, Apply(ib.i, p));
        }

        /// A spring of `hz` over a step of `h` as XPBD compliance over the generalised inverse mass: 1 / (omega h)^2.
        float Soft(float hz, float h)
        {
            const float o = 2.0f * kPi * hz * h;
            return 1.0f / std::max(o * o, 1e-12f);
        }

        /// Damps B's angular velocity relative to A's by `k` (0 to 1) of it, shared by their inverse inertias.
        void DampAngular(BodyState& A, const Inverse& ia, BodyState& B, const Inverse& ib, float k)
        {
            const V3 rel = B.w - A.w;
            const float l = Length(rel);
            if (l < 1e-7f || k <= 0.0f)
                return;
            const V3 n = rel * (1.0f / l);
            const float wa = Dot(n, Apply(ia.i, n)), wb = Dot(n, Apply(ib.i, n)), w = wa + wb;
            if (w <= 0.0f)
                return;
            const float dv = l * std::min(k, 1.0f);
            if (ia.m > 0.0f)
                A.w = A.w + n * (dv * wa / w);
            if (ib.m > 0.0f)
                B.w = B.w - n * (dv * wb / w);
        }

        void Interpolate(const Pose& a, const Pose& b, float t, Pose& out)
        {
            out.origin = a.origin + (b.origin - a.origin) * t;
            // A frame's turn is small: the normalised blend .
            Q b2 = b.rotation;
            if (a.rotation.x * b2.x + a.rotation.y * b2.y + a.rotation.z * b2.z + a.rotation.w * b2.w < 0.0f)
                b2 = {-b2.x, -b2.y, -b2.z, -b2.w};
            out.rotation = Normalize({a.rotation.x + (b2.x - a.rotation.x) * t, a.rotation.y + (b2.y - a.rotation.y) * t,
                                      a.rotation.z + (b2.z - a.rotation.z) * t, a.rotation.w + (b2.w - a.rotation.w) * t});
            out.scale = a.scale + (b.scale - a.scale) * t;
        }

        void Place(const Body& b, const Pose& pose, BodyState& s)
        {
            s.q = pose.rotation;
            s.x = pose.origin + Rotate(pose.rotation, b.com * pose.scale);
        }

        // ---- Collisions ----------------------------------------------------------------------------------------

        /// A shape's core in the simulation's space.
        struct Placed
        {
            bool box = false;
            V3 a, b, mid;
            V3 axis[3];
            float half[3] = {};
            float radius = 0.0f, bound = 0.0f;
        };

        Placed PlaceShape(const CollisionShape& c, const Body& body, const BodyState& st, float scale)
        {
            Placed o;
            o.box = c.box;
            o.radius = c.radius * scale;
            o.bound = c.bound * scale;
            o.a = st.x + Rotate(st.q, (c.a - body.com) * scale);
            if (c.box)
            {
                for (int k = 0; k < 3; ++k)
                    o.axis[k] = Rotate(st.q, c.axis[k]);
                o.half[0] = c.half.x * scale, o.half[1] = c.half.y * scale, o.half[2] = c.half.z * scale;
                o.mid = o.a;
            }
            else
            {
                o.b = st.x + Rotate(st.q, (c.b - body.com) * scale);
                o.mid = (o.a + o.b) * 0.5f;
            }
            return o;
        }

        Placed PlaceObstacle(const Obstacle& c)
        {
            Placed o;
            o.a = c.a, o.b = c.b, o.mid = (c.a + c.b) * 0.5f;
            o.radius = c.radius;
            o.bound = Length(c.b - c.a) * 0.5f + c.radius;
            return o;
        }

        V3 ClosestOnSegment(V3 a, V3 b, V3 p)
        {
            const V3 ab = b - a;
            const float l2 = Dot(ab, ab);
            return l2 > 1e-12f ? a + ab * std::clamp(Dot(p - a, ab) / l2, 0.0f, 1.0f) : a;
        }

        V3 Closest(const Placed& s, V3 p)
        {
            if (!s.box)
                return ClosestOnSegment(s.a, s.b, p);
            const V3 d = p - s.a;
            V3 out = s.a;
            for (int k = 0; k < 3; ++k)
                out = out + s.axis[k] * std::clamp(Dot(d, s.axis[k]), -s.half[k], s.half[k]);
            return out;
        }

        /// The closest points of segments p1 q1 and p2 q2 (Ericson, Real-Time Collision Detection, 5.1.9).
        void SegmentSegment(V3 p1, V3 q1, V3 p2, V3 q2, V3& c1, V3& c2)
        {
            const V3 d1 = q1 - p1, d2 = q2 - p2, r = p1 - p2;
            const float a = Dot(d1, d1), e = Dot(d2, d2), f = Dot(d2, r);
            float s = 0.0f, t = 0.0f;
            if (a <= 1e-12f && e <= 1e-12f)
            {
            }
            else if (a <= 1e-12f)
            {
                t = std::clamp(f / e, 0.0f, 1.0f);
            }
            else
            {
                const float c = Dot(d1, r);
                if (e <= 1e-12f)
                {
                    s = std::clamp(-c / a, 0.0f, 1.0f);
                }
                else
                {
                    const float b = Dot(d1, d2), denom = a * e - b * b;
                    s = denom > 1e-12f ? std::clamp((b * f - c * e) / denom, 0.0f, 1.0f) : 0.0f;
                    t = (b * s + f) / e;
                    if (t < 0.0f)
                        t = 0.0f, s = std::clamp(-c / a, 0.0f, 1.0f);
                    else if (t > 1.0f)
                        t = 1.0f, s = std::clamp((b - c) / a, 0.0f, 1.0f);
                }
            }
            c1 = p1 + d1 * s;
            c2 = p2 + d2 * t;
        }

        /// The closest points of two cores: two segments in closed form, a box by alternating projections (the closest
        /// point of one core to the other's, back and forth: they reach the closest pair of two convex sets).
        void Cores(const Placed& A, const Placed& B, V3& ca, V3& cb)
        {
            if (!A.box && !B.box)
            {
                SegmentSegment(A.a, A.b, B.a, B.b, ca, cb);
                return;
            }
            ca = A.mid;
            for (int i = 0; i < 6; ++i)
            {
                cb = Closest(B, ca);
                ca = Closest(A, cb);
            }
            cb = Closest(B, ca);
        }

        /// How deep two shapes cross (negative: the gap between them), and the direction from A to B.
        float Depth(const Placed& A, const Placed& B, V3& ca, V3& n)
        {
            const V3 mid = B.mid - A.mid;
            const float reach = A.bound + B.bound;
            if (Dot(mid, mid) > reach * reach)
                return -1.0f;
            // Then A's sphere against B's core (a long leg's sphere is a poor first test).
            const V3 near = Closest(B, A.mid) - A.mid;
            const float reachCore = A.bound + B.radius;
            if (Dot(near, near) > reachCore * reachCore)
                return -1.0f;
            V3 cb;
            Cores(A, B, ca, cb);
            const V3 d = cb - ca;
            const float l = Length(d);
            n = l > 1e-6f ? d * (1.0f / l) : Unit(mid);
            if (Length(n) < 0.5f)
                return -1.0f;
            return A.radius + B.radius - l;
        }

        /// Pushes two crossing shapes apart, their surfaces' deepest points along the cores' closest points (XPBD
        /// contact, with no friction nor restitution: a choice). Returns whether they crossed.
        bool Separate(BodyState& A, const Inverse& ia, const Placed& sa, BodyState& B, const Inverse& ib, const Placed& sb)
        {
            V3 ca, n;
            const float depth = Depth(sa, sb, ca, n);
            if (depth <= 0.0f)
                return false;
            const V3 pa = ca + n * sa.radius, pb = pa - n * depth; // B's surface, inside A's by `depth`
            Positional(A, ia, B, ib, pa - A.x, pb - B.x, pb - pa, 0.0f);
            return true;
        }

        /// The principal axes of points (Jacobi on their covariance): the columns of `axes`.
        void Principal(const std::vector<V3>& points, V3 axes[3])
        {
            double mean[3] = {};
            for (const V3& p : points)
                mean[0] += p.x, mean[1] += p.y, mean[2] += p.z;
            for (double& m : mean)
                m /= double(points.size());
            double a[3][3] = {}, v[3][3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
            for (const V3& p : points)
            {
                const double d[3] = {p.x - mean[0], p.y - mean[1], p.z - mean[2]};
                for (int r = 0; r < 3; ++r)
                    for (int c = 0; c < 3; ++c)
                        a[r][c] += d[r] * d[c];
            }
            for (int sweep = 0; sweep < 12; ++sweep)
                for (int p = 0; p < 2; ++p)
                    for (int q = p + 1; q < 3; ++q)
                    {
                        if (std::fabs(a[p][q]) < 1e-15)
                            continue;
                        const double theta = (a[q][q] - a[p][p]) / (2.0 * a[p][q]);
                        const double t = (theta >= 0 ? 1.0 : -1.0) / (std::fabs(theta) + std::sqrt(theta * theta + 1.0));
                        const double c = 1.0 / std::sqrt(t * t + 1.0), s = t * c;
                        for (int k = 0; k < 3; ++k)
                        {
                            const double akp = a[k][p], akq = a[k][q];
                            a[k][p] = c * akp - s * akq;
                            a[k][q] = s * akp + c * akq;
                        }
                        for (int k = 0; k < 3; ++k)
                        {
                            const double apk = a[p][k], aqk = a[q][k];
                            a[p][k] = c * apk - s * aqk;
                            a[q][k] = s * apk + c * aqk;
                        }
                        for (int k = 0; k < 3; ++k)
                        {
                            const double vkp = v[k][p], vkq = v[k][q];
                            v[k][p] = c * vkp - s * vkq;
                            v[k][q] = s * vkp + c * vkq;
                        }
                    }
            for (int k = 0; k < 3; ++k)
                axes[k] = Unit({float(v[0][k]), float(v[1][k]), float(v[2][k])});
        }

        /// A box core of points along their principal axes, rounded by its smallest half extent.
        void BoxOf(const std::vector<V3>& points, CollisionShape& out)
        {
            V3 axes[3];
            Principal(points, axes);
            float lo[3] = {1e30f, 1e30f, 1e30f}, hi[3] = {-1e30f, -1e30f, -1e30f};
            for (const V3& p : points)
                for (int k = 0; k < 3; ++k)
                {
                    const float d = Dot(p, axes[k]);
                    lo[k] = std::min(lo[k], d);
                    hi[k] = std::max(hi[k], d);
                }
            float half[3];
            out.a = {};
            for (int k = 0; k < 3; ++k)
            {
                half[k] = std::max(0.0f, (hi[k] - lo[k]) * 0.5f);
                out.a = out.a + axes[k] * ((hi[k] + lo[k]) * 0.5f);
                out.axis[k] = axes[k];
            }
            out.box = true;
            out.radius = std::min({half[0], half[1], half[2]});
            out.half = {half[0] - out.radius, half[1] - out.radius, half[2] - out.radius};
        }
    }

    V3 Rotate(const Q& q, const V3& v)
    {
        // v + 2 w (u x v) + 2 u x (u x v)
        const V3 u{q.x, q.y, q.z};
        const V3 t = Cross(u, v) * 2.0f;
        return v + t * q.w + Cross(u, t);
    }

    Q Normalize(Q q)
    {
        const float l = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
        if (!(l > 1e-12f))
            return {};
        const float i = 1.0f / l;
        return {q.x * i, q.y * i, q.z * i, q.w * i};
    }

    /// The rotation whose columns are the given axes (orthonormalised first).
    Q FromAxes(V3 x, V3 y, V3 z)
    {
        z = Unit(z);
        x = Unit(x - z * Dot(x, z));
        y = Cross(z, x);
        if (Length(x) < 0.5f)
            return {};
        // Row-major m[r][c], columns x, y, z.
        const float m00 = x.x, m01 = y.x, m02 = z.x, m10 = x.y, m11 = y.y, m12 = z.y, m20 = x.z, m21 = y.z, m22 = z.z;
        const float tr = m00 + m11 + m22;
        Q q;
        if (tr > 0.0f)
        {
            const float s = std::sqrt(tr + 1.0f) * 2.0f;
            q = {(m21 - m12) / s, (m02 - m20) / s, (m10 - m01) / s, 0.25f * s};
        }
        else if (m00 > m11 && m00 > m22)
        {
            const float s = std::sqrt(1.0f + m00 - m11 - m22) * 2.0f;
            q = {0.25f * s, (m01 + m10) / s, (m02 + m20) / s, (m21 - m12) / s};
        }
        else if (m11 > m22)
        {
            const float s = std::sqrt(1.0f + m11 - m00 - m22) * 2.0f;
            q = {(m01 + m10) / s, 0.25f * s, (m12 + m21) / s, (m02 - m20) / s};
        }
        else
        {
            const float s = std::sqrt(1.0f + m22 - m00 - m11) * 2.0f;
            q = {(m02 + m20) / s, (m12 + m21) / s, 0.25f * s, (m10 - m01) / s};
        }
        return Normalize(q);
    }

    const char* Prepare(const format::phys::Rig& rig, uint32_t boneCount, bool weightless, Prepared& out, bool idleMotors, float massRatio,
                        float inertiaFloor)
    {
        using namespace format::phys;
        out = Prepared{};
        std::vector<M3> tensors;   ///< each body's inertia about its centre, for the floor below
        std::vector<float> masses;
        if (const char* why = Check(rig, boneCount))
            return why;
        for (const format::phys::Body& fb : rig.bodies)
        {
            physics::Body b;
            b.bone = fb.bone;
            b.rest = Of(fb.position);
            // Dynamic: type 1 whose 0x24 is not 0 (with 0 the body takes its transform from its parent bone even if its
            // type says dynamic; not confirmed beyond that).
            b.dynamic = fb.type == 1 && (fb.unk1 != 0.0f || weightless);
            b.linearDamping = std::max(fb.drag, 0.0f);
            b.angularDamping = std::max(fb.unk1, 0.0f);
            float mass = 0.0f;
            V3 centre{};
            std::vector<std::pair<float, std::pair<V3, M3>>> parts;
            for (uint32_t k = 0; k < fb.shapeCount; ++k)
            {
                float m;
                V3 c;
                M3 i;
                if (ShapeMass(rig, rig.shapes[fb.shapeIndex + k], m, c, i) && m > 0.0f)
                {
                    parts.push_back({m, {c, i}});
                    mass += m;
                    centre = centre + c * m;
                }
            }
            M3 inertia;
            if (mass > 0.0f)
            {
                centre = centre * (1.0f / mass);
                for (const auto& [m, ci] : parts)
                    inertia = Add(inertia, Add(ci.second, Shift(m, ci.first - centre)));
            }
            else
            {
                // No shape: a small ball at the origin (a choice).
                mass = 1.0f;
                inertia = AxisTensor(0.4f * 0.05f * 0.05f, 0.0f, {});
            }
            b.com = centre;
            b.invMass = 1.0f / mass;
            if (!Invert(inertia, b.invInertia))
                b.dynamic = false;
            tensors.push_back(inertia);
            masses.push_back(mass);
            out.dynamicBodies += b.dynamic;
            out.bodies.push_back(b);
        }
        if (!out.dynamicBodies)
            return "no body moves (every body kinematic, or its weight 0)";

        for (const format::phys::Joint& fj : rig.joints)
        {
            physics::Joint j;
            j.a = static_cast<uint16_t>(fj.bodyA);
            j.b = static_cast<uint16_t>(fj.bodyB);
            auto frames = [&](const format::phys::Frame& a, const format::phys::Frame& b) {
                j.anchorA = Of(a.origin);
                j.anchorB = Of(b.origin);
                j.frameA = FromAxes(Of(a.x), Of(a.y), Of(a.z));
                j.frameB = FromAxes(Of(b.x), Of(b.y), Of(b.z));
            };
            switch (static_cast<JointType>(fj.type))
            {
                case JointType::Shoulder:
                {
                    const Shoulder& s = rig.shoulders[fj.index];
                    frames(s.a, s.b);
                    j.kind = Kind::Shoulder;
                    j.twistLo = s.lowerTwistAngle * kDegrees;
                    j.twistHi = s.upperTwistAngle * kDegrees;
                    j.cone = s.coneAngle * kDegrees;
                    j.cosCone = std::cos(j.cone);
                    // The motor's frequency and damping ratio, read as a spring toward the modelled pose, for a motor in
                    // position mode only (motorMode 1 is the position mode, with a frequency above 0; 2 is the velocity
                    // mode): a joint's spring (hertz, damping ratio) pulls whatever its motor's torque. Mode 0 (180940,
                    // 250104, the kelp elemental): no pull. What retail does beyond that is not confirmed.
                    if (s.motorMode == 1 || idleMotors)
                    {
                        j.angularHz = s.motorFrequencyHz;
                        j.angularDamping = s.motorDampingRatio;
                    }
                    break;
                }
                case JointType::Weld:
                {
                    const Weld& w = rig.welds[fj.index];
                    frames(w.a, w.b);
                    j.kind = Kind::Weld;
                    j.angularHz = w.angularFrequencyHz;
                    j.angularDamping = w.angularDampingRatio;
                    j.linearHz = w.linearFrequencyHz;
                    j.linearDamping = w.linearDampingRatio;
                    break;
                }
                case JointType::Revolute:
                {
                    const Revolute& r = rig.revolutes[fj.index];
                    frames(r.a, r.b);
                    j.kind = Kind::Hinge;
                    j.hingeLo = r.lowerAngle * kDegrees;
                    j.hingeHi = r.upperAngle * kDegrees;
                    j.limited = r.lowerAngle < r.upperAngle;
                    if (r.motorMode == 1 || idleMotors)
                    {
                        j.angularHz = r.motorFrequencyHz;
                        j.angularDamping = r.motorDampingRatio;
                    }
                    break;
                }
                case JointType::Prismatic:
                {
                    const Prismatic& r = rig.prismatics[fj.index];
                    frames(r.a, r.b);
                    j.kind = Kind::Weld; // held as a rigid weld (a stand-in)
                    ++out.standIns;
                    break;
                }
                case JointType::Spherical:
                {
                    const Spherical& s = rig.sphericals[fj.index];
                    j.anchorA = Of(s.anchorA);
                    j.anchorB = Of(s.anchorB);
                    j.kind = Kind::Ball;
                    break;
                }
                case JointType::Distance:
                {
                    const Distance& d = rig.distances[fj.index];
                    j.anchorA = Of(d.anchorA);
                    j.anchorB = Of(d.anchorB);
                    j.kind = Kind::Distance;
                    const V3 pa = out.bodies[j.a].rest + j.anchorA, pb = out.bodies[j.b].rest + j.anchorB;
                    j.length = Length(pb - pa);
                    ++out.standIns;
                    break;
                }
                default:
                    continue;
            }
            out.joints.push_back(j);
        }

        // A moving body's turn no easier than a rod's about its farthest anchor: inertia at least mass * r^2 / 3 about
        // the axes across the line from its centre to that anchor, r its length (inertiaFloor times), the axes that
        // swing the anchor; a long capsule hung from its end already has it (180940's pendants, 250104's strips: their
        // inertia unchanged). A helmet's link has its capsule's own, a fifth of that: its corrections at an anchor
        // 0.125 yd off its centre turned it by tens of degrees a pass, and its chain's joints never held (0.07 to 0.15
        // yd apart, cones of 45 degrees at 100 to 170). The floor is a choice (the files give shapes, not inertias).
        if (inertiaFloor > 0.0f)
        {
            std::vector<V3> reach(out.bodies.size());
            auto further = [](V3& r, V3 d) {
                if (Dot(d, d) > Dot(r, r))
                    r = d;
            };
            for (const physics::Joint& j : out.joints)
            {
                further(reach[j.a], j.anchorA - out.bodies[j.a].com);
                further(reach[j.b], j.anchorB - out.bodies[j.b].com);
            }
            for (size_t i = 0; i < out.bodies.size(); ++i)
            {
                physics::Body& b = out.bodies[i];
                const float r = Length(reach[i]);
                if (!b.dynamic || r <= 1e-4f)
                    continue;
                const float floor = inertiaFloor * masses[i] * r * r / 3.0f;
                const V3 d = reach[i] * (1.0f / r);
                // Two axes across d; the tensor's least inertia about them.
                const V3 e1 = Unit(std::fabs(d.z) < 0.9f ? Cross(d, {0, 0, 1}) : Cross(d, {1, 0, 0})), e2 = Cross(d, e1);
                M3 t = tensors[i];
                const float across = std::min(Dot(e1, Apply(t.m, e1)), Dot(e2, Apply(t.m, e2)));
                if (across >= floor)
                    continue;
                // Raised by (floor - across) about every axis across d: I + k (Id - d d^T).
                t = Add(t, AxisTensor(floor - across, -(floor - across), d));
                float inv[9];
                if (Invert(t, inv))
                    std::copy(inv, inv + 9, b.invInertia);
            }
        }

        // A moving body much lighter than a moving body it is joined to (a helmet's link of 4 between the rig's root and
        // an end of 19) is weighed up to massRatio times less than it: a chain solved joint by joint holds
        // then (a choice; the files' masses are density times volume). Repeated so a chain's light links all take it.
        if (massRatio > 0.0f)
        {
            for (int round = 0; round < 4; ++round)
                for (const Joint& j : out.joints)
                {
                    physics::Body& a = out.bodies[j.a];
                    physics::Body& b = out.bodies[j.b];
                    if (!a.dynamic || !b.dynamic)
                        continue;
                    for (int side = 0; side < 2; ++side)
                    {
                        physics::Body& light = side ? b : a;
                        const physics::Body& heavy = side ? a : b;
                        // invMass larger than massRatio times the other's: scale it (and its inertia) down.
                        if (light.invMass > heavy.invMass * massRatio)
                        {
                            const float k = heavy.invMass * massRatio / light.invMass;
                            light.invMass *= k;
                            for (float& v : light.invInertia)
                                v *= k;
                        }
                    }
                }
        }

        // The collision shapes: every body's, a kinematic body's too.
        for (uint32_t bi = 0; bi < rig.bodies.size(); ++bi)
        {
            const format::phys::Body& fb = rig.bodies[bi];
            for (uint32_t k = 0; k < fb.shapeCount; ++k)
            {
                const format::phys::Shape& fs = rig.shapes[fb.shapeIndex + k];
                CollisionShape c;
                c.body = static_cast<uint16_t>(bi);
                c.windFactor = std::isfinite(fs.x18) ? std::max(fs.x18, 0.0f) : 1.0f;
                switch (static_cast<ShapeType>(fs.type))
                {
                    case ShapeType::Capsule:
                    {
                        const auto& cap = rig.capsules[fs.index];
                        c.a = Of(cap.a), c.b = Of(cap.b), c.radius = std::max(cap.radius, 0.0f);
                        break;
                    }
                    case ShapeType::Sphere:
                    {
                        const auto& sp = rig.spheres[fs.index];
                        c.a = c.b = Of(sp.centre), c.radius = std::max(sp.radius, 0.0f);
                        break;
                    }
                    case ShapeType::Box:
                    {
                        // BOXS: its frame (rows: axes, then the centre) and its last vector, read as the half extents (not confirmed).
                        const auto& bx = rig.boxes[fs.index];
                        const V3 axes[3] = {Unit(Of(bx.frame.x)), Unit(Of(bx.frame.y)), Unit(Of(bx.frame.z))};
                        const V3 e{std::fabs(bx.c.x), std::fabs(bx.c.y), std::fabs(bx.c.z)};
                        std::vector<V3> corners;
                        for (int m = 0; m < 8; ++m)
                            corners.push_back(Of(bx.frame.origin) + axes[0] * ((m & 1) ? e.x : -e.x) + axes[1] * ((m & 2) ? e.y : -e.y) +
                                              axes[2] * ((m & 4) ? e.z : -e.z));
                        BoxOf(corners, c);
                        break;
                    }
                    case ShapeType::Polytope:
                    {
                        const auto& py = rig.polytopes[fs.index];
                        if (!py.count || py.first + py.count > rig.hullVertices.size())
                            continue;
                        std::vector<V3> points;
                        for (uint32_t v = 0; v < py.count; ++v)
                            points.push_back(Of(rig.hullVertices[py.first + v]));
                        BoxOf(points, c);
                        break;
                    }
                    default:
                        continue;
                }
                if (c.box)
                    c.bound = Length(c.half) + c.radius;
                else
                    c.bound = Length(c.b - c.a) * 0.5f + c.radius;
                if (out.bodies[bi].dynamic)
                    out.movingShapes.push_back(static_cast<uint16_t>(out.shapes.size()));
                out.shapes.push_back(c);
            }
        }

        // The body each moving body hangs from (its first joint as the joint's second body), for the wind's air.
        out.hangsFrom.assign(out.bodies.size(), int16_t(-1));
        for (const physics::Joint& j : out.joints)
            if (out.bodies[j.b].dynamic && out.hangsFrom[j.b] < 0 && j.a != j.b)
                out.hangsFrom[j.b] = static_cast<int16_t>(j.a);

        // The pairs kept apart, as the rig rests (every body at its file's place).
        auto joined = [&](uint16_t a, uint16_t b) {
            for (const physics::Joint& j : out.joints)
                if ((j.a == a && j.b == b) || (j.a == b && j.b == a))
                    return true;
            return false;
        };
        auto atRest = [&](uint16_t i) {
            const CollisionShape& c = out.shapes[i];
            const physics::Body& b = out.bodies[c.body];
            BodyState st;
            st.x = b.rest + b.com;
            return PlaceShape(c, b, st, 1.0f);
        };
        for (uint16_t i = 0; i < out.shapes.size(); ++i)
            for (uint16_t k = i + 1; k < out.shapes.size(); ++k)
            {
                const uint16_t a = out.shapes[i].body, b = out.shapes[k].body;
                if (a == b || (!out.bodies[a].dynamic && !out.bodies[b].dynamic) || joined(a, b))
                    continue;
                V3 ca, n;
                if (Depth(atRest(i), atRest(k), ca, n) > 0.0f)
                {
                    ++out.restOverlaps;
                    continue;
                }
                out.pairs.push_back({i, k});
            }
        return nullptr;
    }

    void Reset(const Prepared& p, State& s, const Pose* animated)
    {
        s.bodies.assign(p.bodies.size(), BodyState{});
        s.last.assign(animated, animated + p.bodies.size());
        for (size_t i = 0; i < p.bodies.size(); ++i)
        {
            BodyState& b = s.bodies[i];
            Place(p.bodies[i], animated[i], b);
            b.xPrev = b.x;
            b.qPrev = b.q;
            b.v = b.w = {};
        }
    }

    V3 WindForce(const CollisionShape& c, const Body& b, const BodyState& st, float scale, V3 wind, V3 carriedAtShape, float density,
                 float runDrag, V3* at, float* airSpeed)
    {
        // The shape's middle and its velocity (the body's motion carried to it).
        const V3 a = st.x + Rotate(st.q, (c.a - b.com) * scale);
        const V3 mid = c.box ? a : (a + (st.x + Rotate(st.q, (c.b - b.com) * scale))) * 0.5f;
        if (at)
            *at = mid;
        const V3 vShape = st.v + Cross(st.w, mid - st.x);
        // The relative air velocity = wind - drag x shapeVelocity, with the air carried by the body it hangs from
        // unless runDrag says the world's still air (a choice: the look validated without wind is the runDrag 0 one).
        const V3 u = wind * c.windFactor - (vShape - carriedAtShape * (1.0f - runDrag));
        const float speed = Length(u);
        if (airSpeed)
            *airSpeed = speed;
        if (speed < 1e-5f || !(density > 0.0f))
            return {};
        const V3 dir = u * (1.0f / speed);
        const float r = c.radius * scale;
        float area = kPi * r * r;
        if (c.box)
        {
            // A box's shadow along dir (4 x the sum of each face's area times |its normal . dir|), its core grown by r.
            V3 h{c.half.x * scale + r, c.half.y * scale + r, c.half.z * scale + r};
            const V3 n0 = Rotate(st.q, c.axis[0]), n1 = Rotate(st.q, c.axis[1]), n2 = Rotate(st.q, c.axis[2]);
            area = 4.0f * (std::fabs(Dot(n0, dir)) * h.y * h.z + std::fabs(Dot(n1, dir)) * h.x * h.z + std::fabs(Dot(n2, dir)) * h.x * h.y);
        }
        else
        {
            // A capsule: the 2D width "2 r + |d x dir|" made a shadow: its ends' disc and its side's rectangle.
            const V3 d = Rotate(st.q, (c.b - c.a) * scale);
            area += 2.0f * r * Length(Cross(d, dir));
        }
        return dir * (0.5f * density * area * speed * speed);
    }

    uint32_t Advance(const Prepared& p, State& s, const Pose* animated, float dt, const Params& params, const Obstacle* obstacles,
                     uint32_t obstacleCount, const V3* wind)
    {
        s.contacts = 0;
        if (s.bodies.size() != p.bodies.size())
        {
            Reset(p, s, animated);
            return 0;
        }
        dt = std::min(dt, params.maxFrame);
        if (!(dt > 0.0f))
            return 0;
        const float rate = std::max(params.stepHz, 15.0f);
        // At most kMaxSteps a frame: a slow frame takes longer steps rather than more of them (a choice).
        const uint32_t steps = std::min<uint32_t>(std::max<uint32_t>(1, static_cast<uint32_t>(std::ceil(dt * rate - 0.001f))), params.maxSteps ? params.maxSteps : kMaxSteps);
        const float h = dt / float(steps);
        const V3 gravity{0.0f, 0.0f, -params.gravity};
        const float damp = std::min(1.0f, params.damping * h);
        const size_t n = p.bodies.size();
        const bool collide = params.collisions && (!p.pairs.empty() || (obstacleCount && !p.movingShapes.empty()));
        const bool glide = s.obstacles.size() == obstacleCount;
        const V3 air = wind ? *wind : V3{};
        // The wind's push (WindForce), only with a density, and air moving or the run's drag asked: without both, every
        // step is the one validated before the wind.
        const bool blown = params.airDensity > 0.0f && !p.movingShapes.empty() && p.hangsFrom.size() == p.bodies.size() &&
                           (Dot(air, air) > 1e-8f || params.runDrag > 0.0f);
        thread_local std::vector<V3> pushes, turns;
        thread_local std::vector<Placed> placedObstacles;
        static const BodyState kStill{};
        static const Inverse kFixed{};

        for (uint32_t step = 0; step < steps; ++step)
        {
            const float t = float(step + 1) / float(steps);
            // The obstacles at this step: from their last places to the new ones.
            if (collide)
            {
                placedObstacles.resize(obstacleCount);
                for (uint32_t k = 0; k < obstacleCount; ++k)
                {
                    Obstacle o = obstacles[k];
                    if (glide)
                    {
                        const Obstacle& w = s.obstacles[k];
                        o.a = w.a + (o.a - w.a) * t;
                        o.b = w.b + (o.b - w.b) * t;
                    }
                    placedObstacles[k] = PlaceObstacle(o);
                }
            }
            // The wind: each moving shape's push at the step's start, summed on its body as an acceleration and a turn.
            if (blown)
            {
                pushes.assign(n, V3{});
                turns.assign(n, V3{});
                for (const uint16_t si : p.movingShapes)
                {
                    const CollisionShape& c = p.shapes[si];
                    const Body& b = p.bodies[c.body];
                    const BodyState& st = s.bodies[c.body];
                    const float scale = animated[c.body].scale;
                    V3 carried{};
                    const int16_t from = p.hangsFrom[c.body];
                    V3 mid;
                    if (from >= 0)
                    {
                        const BodyState& A = s.bodies[from];
                        const V3 a = st.x + Rotate(st.q, (c.a - b.com) * scale);
                        mid = c.box ? a : (a + (st.x + Rotate(st.q, (c.b - b.com) * scale))) * 0.5f;
                        carried = A.v + Cross(A.w, mid - A.x);
                    }
                    float speed = 0.0f;
                    V3 f = WindForce(c, b, st, scale, air, carried, params.airDensity, params.runDrag, &mid, &speed);
                    const Inverse inv = InverseOf(b, st, scale);
                    // Never more in a step than brings the shape to the air's speed (an explicit drag stays stable).
                    const float dv = Length(f) * inv.m * h;
                    if (dv > speed && dv > 0.0f)
                        f = f * (speed / dv);
                    pushes[c.body] = pushes[c.body] + f * inv.m;
                    turns[c.body] = turns[c.body] + Apply(inv.i, Cross(mid - st.x, f));
                }
            }
            // Integrate: the kinematic bodies to their pose at this step, the others by their velocities and gravity.
            for (size_t i = 0; i < n; ++i)
            {
                const Body& b = p.bodies[i];
                BodyState& st = s.bodies[i];
                st.xPrev = st.x;
                st.qPrev = st.q;
                if (!b.dynamic)
                {
                    Pose at;
                    Interpolate(s.last[i], animated[i], t, at);
                    Place(b, at, st);
                    continue;
                }
                st.v = st.v + gravity * h;
                if (blown)
                {
                    st.v = st.v + pushes[i] * h;
                    st.w = st.w + turns[i] * h;
                }
                st.x = st.x + st.v * h;
                st.q = Turn(st.q, st.w * h);
            }

            // The joints, in the file's order, params.iterations times.
            // The bodies' inverse inertias at this step's start (held through its passes).
            thread_local std::vector<Inverse> inverses;
            inverses.resize(n);
            for (size_t i = 0; i < n; ++i)
                inverses[i] = InverseOf(p.bodies[i], s.bodies[i], animated[i].scale);

            for (uint32_t pass = 0; pass < std::max(params.iterations, 1u); ++pass)
            {
            for (const Joint& j : p.joints)
            {
                BodyState& A = s.bodies[j.a];
                BodyState& B = s.bodies[j.b];
                const Body& ba = p.bodies[j.a];
                const Body& bb = p.bodies[j.b];
                const float sa = animated[j.a].scale, sb = animated[j.b].scale;
                const Inverse& ia = inverses[j.a];
                const Inverse& ib = inverses[j.b];
                if (ia.m <= 0.0f && ib.m <= 0.0f)
                    continue;
                // The springs and the angular limits on the first pass, the anchors on every pass.
                const bool springs = pass == 0 && params.restSpring > 0.0f;

                const Q fa = pass ? Q{} : Mul(A.q, j.frameA), fb = pass ? Q{} : Mul(B.q, j.frameB);
                if (pass)
                {
                }
                else if (j.kind == Kind::Weld)
                {
                    if (!(j.angularHz > 0.0f))
                        Angular(A, ia, B, ib, RotationVector(Mul(fa, Conj(fb))), 0.0f);
                    else if (springs)
                        Angular(A, ia, B, ib, SmallRotation(Mul(fa, Conj(fb))), Soft(j.angularHz * params.restSpring, h));
                }
                else if (j.kind == Kind::Shoulder || j.kind == Kind::Hinge)
                {
                    const V3 za = Rotate(fa, {0, 0, 1}), zb = Rotate(fb, {0, 0, 1});
                    const float c = std::clamp(Dot(za, zb), -1.0f, 1.0f);
                    if (j.kind == Kind::Hinge)
                    {
                        // The hinge's axis (its frames' z, a choice) held together.
                        if (c < 0.9999999f)
                            Angular(A, ia, B, ib, Unit(Cross(zb, za)) * std::acos(c), 0.0f);
                    }
                    else if (c < j.cosCone)
                    {
                        Angular(A, ia, B, ib, Unit(Cross(zb, za)) * (std::acos(c) - j.cone), 0.0f);
                    }
                    // The twist (or the hinge's angle) about the axes' mean, from A's x to B's x.
                    const bool turned = j.kind == Kind::Hinge ? c < 0.9999999f : c < j.cosCone;
                    const Q fa2 = turned ? Mul(A.q, j.frameA) : fa, fb2 = turned ? Mul(B.q, j.frameB) : fb;
                    const V3 axis = Unit(Rotate(fa2, {0, 0, 1}) + Rotate(fb2, {0, 0, 1}));
                    V3 xa = Rotate(fa2, {1, 0, 0}), xb = Rotate(fb2, {1, 0, 0});
                    xa = Unit(xa - axis * Dot(xa, axis));
                    xb = Unit(xb - axis * Dot(xb, axis));
                    const bool limited = j.kind == Kind::Shoulder || j.limited;
                    const float twist = limited ? std::atan2(Dot(Cross(xa, xb), axis), Dot(xa, xb)) : 0.0f;
                    const float lo = j.kind == Kind::Hinge ? j.hingeLo : j.twistLo, hi = j.kind == Kind::Hinge ? j.hingeHi : j.twistHi;
                    if (!params.twistLimits && j.kind == Kind::Shoulder)
                    {
                    }
                    else if (limited && twist < lo)
                        Angular(A, ia, B, ib, axis * (lo - twist), 0.0f);
                    else if (limited && twist > hi)
                        Angular(A, ia, B, ib, axis * (hi - twist), 0.0f);
                    // The spring toward the modelled pose (the joint's motor numbers).
                    if (j.angularHz > 0.0f && springs)
                    {
                        const bool limitedNow = limited && (twist < lo || twist > hi);
                        const V3 r = SmallRotation(turned || limitedNow ? Mul(Mul(A.q, j.frameA), Conj(Mul(B.q, j.frameB))) : Mul(fa2, Conj(fb2)));
                        Angular(A, ia, B, ib, r, Soft(j.angularHz * params.restSpring, h));
                    }
                }

                // The anchors.
                const V3 rA = Rotate(A.q, (j.anchorA - ba.com) * sa), rB = Rotate(B.q, (j.anchorB - bb.com) * sb);
                const V3 d = (B.x + rB) - (A.x + rA);
                if (j.kind == Kind::Distance)
                {
                    const float l = Length(d), want = j.length * sa;
                    if (l > 1e-6f)
                        Positional(A, ia, B, ib, rA, rB, d * ((l - want) / l), 0.0f);
                }
                else
                {
                    Positional(A, ia, B, ib, rA, rB, d, j.kind == Kind::Weld && j.linearHz > 0.0f ? Soft(j.linearHz, h) : 0.0f);
                }
            }

            // The contacts, after the joints of the last pass (once a step, as XPBD's substeps): the
            // pairs of the rig, then the moving shapes off the obstacles.
            if (collide && pass + 1 == std::max(params.iterations, 1u))
            {
                for (const auto& [i, k] : p.pairs)
                {
                    const CollisionShape& ci = p.shapes[i];
                    const CollisionShape& ck = p.shapes[k];
                    BodyState& A = s.bodies[ci.body];
                    BodyState& B = s.bodies[ck.body];
                    s.contacts += Separate(A, inverses[ci.body], PlaceShape(ci, p.bodies[ci.body], A, animated[ci.body].scale), B,
                                           inverses[ck.body], PlaceShape(ck, p.bodies[ck.body], B, animated[ck.body].scale));
                }
                for (const uint16_t i : p.movingShapes)
                {
                    const CollisionShape& c = p.shapes[i];
                    BodyState& B = s.bodies[c.body];
                    Placed placed = PlaceShape(c, p.bodies[c.body], B, animated[c.body].scale);
                    for (const Placed& o : placedObstacles)
                    {
                        BodyState still = kStill;
                        if (Separate(still, kFixed, o, B, inverses[c.body], placed))
                        {
                            ++s.contacts;
                            placed = PlaceShape(c, p.bodies[c.body], B, animated[c.body].scale);
                        }
                    }
                }
            }
            }

            // Velocities from the positions (the following bodies' too: the damping below takes them).
            for (size_t i = 0; i < n; ++i)
            {
                BodyState& st = s.bodies[i];
                st.v = (st.x - st.xPrev) * (1.0f / h);
                st.w = SmallRotation(Mul(st.q, Conj(st.qPrev))) * (1.0f / h); // a step's turn: small
            }

            // The damping (params.damping a second): a moving body's motion against its joint's other body's (A's
            // rigid motion carried to B's centre), never against the world's: damping against the world is a wind of
            // the character's own speed (at 7 yd/s and 1/s, the bench's pendant of 180940 held 33 degrees back, as
            // modelled, all along a run: a pose following its bone, not a weight).
            if (damp > 0.0f || params.bodyDamping > 0.0f)
            {
                for (const Joint& j : p.joints)
                {
                    const Body& bb = p.bodies[j.b];
                    if (!bb.dynamic)
                        continue;
                    const BodyState& A = s.bodies[j.a];
                    BodyState& B = s.bodies[j.b];
                    const V3 carried = A.v + Cross(A.w, B.x - A.x);
                    const float linear = std::min(1.0f, damp + params.bodyDamping * bb.linearDamping * h);
                    const float angular = std::min(1.0f, damp + params.bodyDamping * bb.angularDamping * h);
                    B.v = B.v - (B.v - carried) * linear;
                    B.w = B.w - (B.w - A.w) * angular;
                }
            }

            // The springs' damping ratios, on the relative angular velocities (2 zeta omega h a step).
            for (const Joint& j : p.joints)
            {
                if (!(j.angularHz > 0.0f) || !(j.angularDamping > 0.0f) || params.restSpring <= 0.0f)
                    continue;
                BodyState& A = s.bodies[j.a];
                BodyState& B = s.bodies[j.b];
                const Inverse ia = InverseOf(p.bodies[j.a], A, animated[j.a].scale), ib = InverseOf(p.bodies[j.b], B, animated[j.b].scale);
                DampAngular(A, ia, B, ib, 2.0f * j.angularDamping * 2.0f * kPi * j.angularHz * params.restSpring * h);
            }
        }

        s.last.assign(animated, animated + n);
        s.obstacles.assign(obstacles, obstacles + obstacleCount);
        return steps;
    }

    float Deepest(const Prepared& p, const State& s, const Pose* animated, const Obstacle* obstacles, uint32_t obstacleCount)
    {
        if (s.bodies.size() != p.bodies.size())
            return 0.0f;
        float deepest = 0.0f;
        V3 ca, n;
        auto placed = [&](uint16_t i) {
            const CollisionShape& c = p.shapes[i];
            return PlaceShape(c, p.bodies[c.body], s.bodies[c.body], animated[c.body].scale);
        };
        for (const auto& [i, k] : p.pairs)
            deepest = std::max(deepest, Depth(placed(i), placed(k), ca, n));
        for (const uint16_t i : p.movingShapes)
            for (uint32_t k = 0; k < obstacleCount; ++k)
                deepest = std::max(deepest, Depth(PlaceObstacle(obstacles[k]), placed(i), ca, n));
        return deepest;
    }

    Pose PoseOf(const Prepared& p, const State& s, uint32_t i, const Pose* animated)
    {
        if (!p.bodies[i].dynamic || i >= s.bodies.size())
            return animated[i];
        const BodyState& st = s.bodies[i];
        Pose out;
        out.rotation = st.q;
        out.scale = animated[i].scale;
        out.origin = st.x - Rotate(st.q, p.bodies[i].com * out.scale);
        return out;
    }
}
