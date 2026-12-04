// SPDX-License-Identifier: GPL-3.0-or-later
// The ground conform's rules and geometry, device-free (tests/GroundConformTest.cpp): which model is laid on the ground,
// which of its batches, and the matrices and box of its two passes.
//
// Everything is in the model scene's view space (CM2Scene::m_view: +x right, +y up, +z away, a left-handed base), where the client draws a model: its m_matrixF4 takes its own space to the view
// (CM2Model::AnimateMT 0x0082F0F0: m_worldTransform * m_view for a free model; for an attached one its place on the
// parent's bone in the view, CM2Model::AnimateAttachmentsMT 0x0082E550), its bones are in the view, and the client's
// vertex programs take a view position to the clip by the projection rows c2-c5 (CShaderEffect::UpdateProjMatrix
// 0x00872C10). So the offscreen pass changes those four rows alone, and nothing needs the world's large coordinates.
//
// Matrices are row-vector (v' = v * M, the client's C44Matrix: rows a, b, c, d; d the translation), in doubles.

#pragma once

#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace wxl_modern_m2::render::groundconform
{
    /// Why a spell model is not laid on the ground (told once a file).
    enum class Leave : uint8_t
    {
        None,
        NotFlat,      ///< its box is higher than GroundConformFlatness of its width
        TooSmall,     ///< its box is under kMinWidth yards wide in the world
        Tilted,       ///< its sheet is not level in the world (attached to a bone that turns it, a tilted effect)
        NotAtBase,    ///< attached to a parent at another attachment than its base
        Count
    };

    /// Why one of a laid model's batches is drawn flat (counted).
    enum class Flat : uint8_t
    {
        WritesDepth,  ///< its material writes the depth (flag 0x10 clear): an opaque part, drawn in place
        Blend,        ///< its blend is not one the target can carry over (opaque, alpha key, the modulations)
        NoColour,     ///< drawn without colour (element flag 1)
        ClipPlane,    ///< clipped by the water's plane (element flag 2): the plane is in the client's clip space
        NoDepth,      ///< wxl.scene has no readable depth now
        NoDevice,     ///< the target, its depth or the programs could not be made
        Count
    };

    /// The M2 attachment of a unit's base (attachment 19, "Base"; CGUnit_C's s_effectAttachmentIds[2] = 19,
    /// Wow.exe 0x00ADAA20, the spell kit's base effect).
    inline constexpr uint32_t kBaseAttachment = 19;
    /// The narrowest sheet laid on the ground, in world yards (chosen by measurement).
    inline constexpr double kMinWidth = 1.0;
    /// How level a sheet must be: the cosine between its up axis and the world's (chosen: about 11 degrees).
    inline constexpr double kLevelCosine = 0.98;
    /// The margin added about the box on each side, a share of its width (room for animated vertices).
    inline constexpr double kMargin = 0.08;
    /// The slope a wide sheet still reaches under and over its edge: tan(19 degrees) (chosen by measurement).
    inline constexpr double kSlope = 0.35;
    /// The reach over the sheet, a share of the reach under it (chosen so that what stands on the ground, a character's
    /// shoulders and head, stays out of it; the ground rising within the sheet is met by the slope's reach).
    inline constexpr double kUpShare = 0.4;

    /// Whether a model's file is a spell effect's: under spells\ (any case, either slash).
    inline bool IsSpell(const char* path)
    {
        if (!path)
            return false;
        static constexpr char kPrefix[] = "spells";
        for (size_t i = 0; i < sizeof kPrefix - 1; ++i)
            if (std::tolower(static_cast<unsigned char>(path[i])) != kPrefix[i])
                return false;
        return path[6] == '\\' || path[6] == '/';
    }

    /// The model's own box (M2 header bounds), as read.
    struct Box
    {
        double b[3] = {}, t[3] = {};
    };

    /// Its height over its width; false when it has no width.
    inline bool Flatness(const Box& box, double& ratio)
    {
        const double w = std::fmax(box.t[0] - box.b[0], box.t[1] - box.b[1]);
        if (!(w > 0.0))
            return ratio = 0.0, false;
        ratio = std::fabs(box.t[2] - box.b[2]) / w;
        return true;
    }

    struct M4
    {
        double m[4][4] = {};
        static M4 Identity()
        {
            M4 r;
            for (int i = 0; i < 4; ++i)
                r.m[i][i] = 1.0;
            return r;
        }
        /// From the client's C44Matrix (16 floats, rows a, b, c, d).
        static M4 FromFloats(const float* f)
        {
            M4 r;
            for (int i = 0; i < 16; ++i)
                r.m[i / 4][i % 4] = f[i];
            return r;
        }
    };

    inline M4 Mul(const M4& a, const M4& b)
    {
        M4 r;
        for (int i = 0; i < 4; ++i)
            for (int j = 0; j < 4; ++j) {
                double s = 0.0;
                for (int k = 0; k < 4; ++k)
                    s += a.m[i][k] * b.m[k][j];
                r.m[i][j] = s;
            }
        return r;
    }

    /// The point (x, y, z, 1) taken through `m`, divided by its w.
    inline void Point(const M4& m, const double (&p)[3], double (&out)[3])
    {
        double w = m.m[3][3];
        for (int k = 0; k < 3; ++k)
            w += p[k] * m.m[k][3];
        for (int j = 0; j < 3; ++j) {
            double s = m.m[3][j];
            for (int k = 0; k < 3; ++k)
                s += p[k] * m.m[k][j];
            out[j] = w != 0.0 ? s / w : s;
        }
    }

    /// The inverse by Gauss-Jordan with partial pivots; false (out left alone) for a singular matrix.
    inline bool Inverse(const M4& in, M4& out)
    {
        double a[4][8];
        for (int i = 0; i < 4; ++i)
            for (int j = 0; j < 4; ++j) {
                a[i][j] = in.m[i][j];
                a[i][j + 4] = i == j ? 1.0 : 0.0;
            }
        for (int c = 0; c < 4; ++c) {
            int pivot = c;
            for (int r = c + 1; r < 4; ++r)
                if (std::fabs(a[r][c]) > std::fabs(a[pivot][c]))
                    pivot = r;
            if (std::fabs(a[pivot][c]) < 1e-12)
                return false;
            if (pivot != c)
                for (int j = 0; j < 8; ++j) {
                    const double s = a[c][j];
                    a[c][j] = a[pivot][j];
                    a[pivot][j] = s;
                }
            const double inv = 1.0 / a[c][c];
            for (int j = 0; j < 8; ++j)
                a[c][j] *= inv;
            for (int r = 0; r < 4; ++r)
                if (r != c && a[r][c] != 0.0) {
                    const double f = a[r][c];
                    for (int j = 0; j < 8; ++j)
                        a[r][j] -= f * a[c][j];
                }
        }
        for (int i = 0; i < 4; ++i)
            for (int j = 0; j < 4; ++j)
                out.m[i][j] = a[i][j + 4];
        return true;
    }

    inline double RowLength(const M4& m, int row)
    {
        return std::sqrt(m.m[row][0] * m.m[row][0] + m.m[row][1] * m.m[row][1] + m.m[row][2] * m.m[row][2]);
    }

    /// The cosine between the model's up axis (row c of its matrix to the view) and the world's up in the view (row c of
    /// the scene's view: the world's +z taken to the view).
    inline double LevelCosine(const M4& toView, const M4& view)
    {
        const double a = RowLength(toView, 2), b = RowLength(view, 2);
        if (!(a > 0.0) || !(b > 0.0))
            return 0.0;
        return (toView.m[2][0] * view.m[2][0] + toView.m[2][1] * view.m[2][1] + toView.m[2][2] * view.m[2][2]) / (a * b);
    }

    /// Whether a model is laid on the ground, and why not. `ratio` and `width` (world yards) are told in the log.
    inline Leave Verdict(const Box& box, const M4& toView, const M4& view, bool attached, uint32_t attachment, double flatness,
                         double& ratio, double& width)
    {
        width = 0.0;
        if (!Flatness(box, ratio) || ratio > flatness)
            return Leave::NotFlat;
        width = std::fmax((box.t[0] - box.b[0]) * RowLength(toView, 0), (box.t[1] - box.b[1]) * RowLength(toView, 1));
        if (width < kMinWidth)
            return Leave::TooSmall;
        if (attached && attachment != kBaseAttachment)
            return Leave::NotAtBase;
        if (LevelCosine(toView, view) < kLevelCosine)
            return Leave::Tilted;
        return Leave::None;
    }

    /// How the target is laid over the scene, by the batch's device blend state (EGxBlend, render/BlendStates.cpp).
    enum class Lay : uint8_t
    {
        None,
        Add,      ///< Add (SrcAlpha, One) and NoAlphaAdd (One, One): the target holds what was added, laid One, One
        Over,     ///< Alpha (SrcAlpha, InvSrcAlpha): the target holds colour * alpha and alpha squared, laid One, InvSrcAlpha
        OverPre,  ///< premultiplied (One, InvSrcAlpha): the target holds the colour and the alpha, laid One, InvSrcAlpha
    };
    inline Lay LayOf(uint32_t state)
    {
        switch (state) {
        case 2: return Lay::Over;
        case 3:
        case 10: return Lay::Add;
        case 13: return Lay::OverPre;
        default: return Lay::None;   // opaque, alpha key, Mod (DestColor, Zero), Mod2x: they read the scene under them
        }
    }

    /// The two passes of one batch, all in the view.
    struct Passes
    {
        /// The offscreen pass's projection rows (c2-c5): the view to the model's space, then its sheet's box to the
        /// target (x, y across, z a constant 0.5: nothing is clipped by depth; D3D9's half-texel offset).
        float projection[4][4] = {};
        /// The lay pass's frame rows (pixel c1-c3): the view to u, v across the target and h the height over the sheet in
        /// reaches.
        float frame[3][4] = {};
        /// The sheet's up in the view (pixel c4.xyz).
        float up[3] = {};
        /// The box about the sheet in the view: the triangles of its faces seen from inside (36 corners at most).
        float corners[36][3] = {};
        uint32_t triangles = 0;
        /// The reaches used under and over the sheet, in world yards, and the sheet's size.
        double under = 0.0, over = 0.0, width = 0.0, depth = 0.0;
    };

    /// Builds the passes of a model whose box is `box`, taken to the view by `toView`, for a target of `size` texels and a
    /// reach of at least `minReach` yards. False when its matrix cannot be inverted.
    inline bool Build(const Box& box, const M4& toView, double minReach, uint32_t size, Passes& out)
    {
        M4 toModel;
        if (!Inverse(toView, toModel))
            return false;
        const double sx = RowLength(toView, 0), sy = RowLength(toView, 1), sz = RowLength(toView, 2);
        if (!(sx > 0.0) || !(sy > 0.0) || !(sz > 0.0))
            return false;
        const double wx = box.t[0] - box.b[0], wy = box.t[1] - box.b[1];
        const double margin = kMargin * std::fmax(wx, wy);
        const double cx = 0.5 * (box.b[0] + box.t[0]), cy = 0.5 * (box.b[1] + box.t[1]), cz = 0.5 * (box.b[2] + box.t[2]);
        const double hx = 0.5 * wx + margin, hy = 0.5 * wy + margin;
        out.width = 2.0 * hx * sx;
        out.depth = 2.0 * hy * sy;
        const double slope = kSlope * 0.5 * std::fmax(out.width, out.depth);
        out.under = std::fmax(minReach, slope);
        out.over = std::fmax(kUpShare * minReach, slope);
        // The reach in the model's own z: its middle and half its span (h runs -1 under to 1 over).
        const double hz = 0.5 * (out.under + out.over) / sz;
        const double mz = cz + 0.5 * (out.over - out.under) / sz;
        const double texel = size ? 1.0 / size : 0.0;

        // The model's space to the target: clip x = (x - cx) / hx, y = (y - cy) / hy, shifted by half a texel (a D3D9
        // pixel's centre sits on the integer), z = 0.5, w = 1.
        M4 toTarget;
        toTarget.m[0][0] = 1.0 / hx;
        toTarget.m[1][1] = 1.0 / hy;
        toTarget.m[3][0] = -cx / hx - texel;
        toTarget.m[3][1] = -cy / hy + texel;
        toTarget.m[3][2] = 0.5;
        toTarget.m[3][3] = 1.0;
        const M4 projection = Mul(toModel, toTarget);
        for (int i = 0; i < 4; ++i)
            for (int k = 0; k < 4; ++k)
                out.projection[i][k] = static_cast<float>(projection.m[k][i]);

        // The view to the frame: u = (x - cx + hx) / 2hx, v = (cy + hy - y) / 2hy (the target's rows run down), h = (z - mz)
        // / hz; each a column of toModel times the model's coefficients.
        const double coeffs[3][4] = {{1.0 / (2.0 * hx), 0.0, 0.0, (hx - cx) / (2.0 * hx)},
                                     {0.0, -1.0 / (2.0 * hy), 0.0, (cy + hy) / (2.0 * hy)},
                                     {0.0, 0.0, 1.0 / hz, -mz / hz}};
        for (int r = 0; r < 3; ++r)
            for (int i = 0; i < 4; ++i) {
                double s = 0.0;
                for (int k = 0; k < 4; ++k)
                    s += toModel.m[i][k] * coeffs[r][k];
                out.frame[r][i] = static_cast<float>(s);
            }
        for (int k = 0; k < 3; ++k)
            out.up[k] = static_cast<float>(toView.m[2][k] / sz);

        // The box's corners in the model's space, then the faces the eye is inside of (the eye is the view's origin; a
        // face is drawn when the eye lies on its inner side, so each pixel is covered once, from outside or inside).
        const double lo[3] = {cx - hx, cy - hy, mz - hz}, hi[3] = {cx + hx, cy + hy, mz + hz};
        double eye[3];
        Point(toModel, {0.0, 0.0, 0.0}, eye);
        double corner[8][3];
        for (int i = 0; i < 8; ++i) {
            const double p[3] = {(i & 1) ? hi[0] : lo[0], (i & 2) ? hi[1] : lo[1], (i & 4) ? hi[2] : lo[2]};
            Point(toView, p, corner[i]);
        }
        // A face by its axis and side: the four corners with that axis's bit at `side`, in a loop over the other two.
        out.triangles = 0;
        for (int axis = 0; axis < 3; ++axis)
            for (int side = 0; side < 2; ++side) {
                const bool inner = side ? eye[axis] < hi[axis] : eye[axis] > lo[axis];
                if (!inner)
                    continue;
                const int base = side << axis, b = 1 << ((axis + 1) % 3), c = 1 << ((axis + 2) % 3);
                const int at[4] = {base, base | b, base | b | c, base | c};
                const int tri[6] = {at[0], at[1], at[2], at[0], at[2], at[3]};
                for (int t = 0; t < 6; ++t)
                    for (int k = 0; k < 3; ++k)
                        out.corners[out.triangles * 3 + t][k] = static_cast<float>(corner[tri[t]][k]);
                out.triangles += 2;
            }
        return true;
    }

    /// The share of the screen the box covers, from its corners taken to the clip by the projection (rows as uploaded):
    /// 1 when a corner lies behind the eye. For the minute's line (the lay pass's pixels).
    inline double ScreenShare(const Passes& passes, const float (&projection)[4][4])
    {
        double x0 = 1e30, y0 = 1e30, x1 = -1e30, y1 = -1e30;
        for (uint32_t i = 0; i < passes.triangles * 3; ++i) {
            const float* v = passes.corners[i];
            double c[4];
            for (int r = 0; r < 4; ++r)
                c[r] = projection[r][0] * v[0] + projection[r][1] * v[1] + projection[r][2] * v[2] + projection[r][3];
            if (c[3] <= 1e-6)
                return 1.0;
            x0 = std::fmin(x0, c[0] / c[3]), x1 = std::fmax(x1, c[0] / c[3]);
            y0 = std::fmin(y0, c[1] / c[3]), y1 = std::fmax(y1, c[1] / c[3]);
        }
        if (!passes.triangles)
            return 0.0;
        const double w = std::fmax(0.0, std::fmin(x1, 1.0) - std::fmax(x0, -1.0));
        const double h = std::fmax(0.0, std::fmin(y1, 1.0) - std::fmax(y0, -1.0));
        return w * h / 4.0;
    }

    inline const char* LeaveName(Leave why)
    {
        switch (why) {
        case Leave::None: return "laid";
        case Leave::NotFlat: return "its box is not flat";
        case Leave::TooSmall: return "its sheet is under a yard wide";
        case Leave::Tilted: return "its sheet is not level";
        case Leave::NotAtBase: return "attached elsewhere than its base";
        default: return "?";
        }
    }
}
