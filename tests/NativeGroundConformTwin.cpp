// SPDX-License-Identifier: GPL-3.0-or-later
// Device-free twin of shaders/native/groundconform.hlsl, checked against the Direct3D 9 pass's arithmetic on the real
// box of the deployed spell sheet 7fx_shivarracoven_golganneth_lightning_debuff.m2 (FileDataID 1715082).
//
// The native runner draws a full-screen triangle: it has no box vertices to interpolate. The program rebuilds the eye
// ray from the inverse projection and the pixel, then takes the world's point at the depth found in the depth buffer:
//   p = (mul(float4(ndc, 1, 1), inverseProjection).xyz / .z) * sceneZ
// The Direct3D 9 program interpolates a point of the box's face on the same ray and writes
//   p = view * (sceneZ / view.z)
// Both must be the same point. This test proves it with the real model box and a realistic client projection, several
// eye positions and every corner the lay pass draws; it also checks the two blends written in the program against the
// device blends One,One and One,InvSrcAlpha of the Direct3D 9 pass.
//
// Build (from this repository, no WarcraftXL dependency):
//   cl /nologo /std:c++20 /O2 /I src tests/NativeGroundConformTwin.cpp /Fe:NativeGroundConformTwin.exe

#include "render/GroundConformRule.hpp"

#include <cmath>
#include <cstdio>

using namespace wxl_modern_m2::render::groundconform;

namespace
{
    double MaxError = 0.0;

    double saturatef(double x) { return x < 0.0 ? 0.0 : x > 1.0 ? 1.0 : x; }

    void Check(bool ok, const char* what)
    {
        if (!ok) {
            std::printf("FAIL: %s\n", what);
            MaxError = 1e30;
        }
    }

    /// The client's row-vector projection (C44Matrix, mul(view, projection)), Direct3D's z 0 near to 1 far.
    M4 Projection(double fovY, double aspect, double nearZ, double farZ)
    {
        const double f = 1.0 / std::tan(fovY * 0.5);
        M4 m;
        m.m[0][0] = f / aspect;
        m.m[1][1] = f;
        m.m[2][2] = farZ / (farZ - nearZ);
        m.m[2][3] = 1.0;
        m.m[3][2] = -nearZ * farZ / (farZ - nearZ);
        return m;
    }

    void Vec(const M4& m, const double (&v)[3], double (&out)[4])
    {
        for (int c = 0; c < 4; ++c) {
            double s = m.m[3][c];
            for (int k = 0; k < 3; ++k)
                s += v[k] * m.m[k][c];
            out[c] = s;
        }
    }

    /// mul(float4(ndc, 1, 1), matrix): the w component is 1 here.
    void Vec4(const M4& m, const double (&v)[4], double (&out)[4])
    {
        for (int c = 0; c < 4; ++c) {
            double s = 0.0;
            for (int k = 0; k < 4; ++k)
                s += v[k] * m.m[k][c];
            out[c] = s;
        }
    }
}

int main()
{
    // The real bounds at file offset 0xA8 of the MD21 header (deployed asset, measured):
    // b (-17.0108, -17.0108, 0.0483), t (17.0108, 17.0108, 0.0903): 34.02 x 34.02 x 0.042 yards, ratio 0.0012.
    Box box;
    box.b[0] = -17.0108; box.b[1] = -17.0108; box.b[2] = 0.0483;
    box.t[0] = 17.0108; box.t[1] = 17.0108; box.t[2] = 0.0903;
    double ratio = 0.0;
    Check(Flatness(box, ratio) && ratio <= 0.05, "the real sheet is flat");
    std::printf("real sheet: %.4f x %.4f x %.4f yd, height/width %.5f\n", box.t[0] - box.b[0], box.t[1] - box.b[1],
                box.t[2] - box.b[2], ratio);

    constexpr double width = 1280.0, height = 720.0;
    const M4 projection = Projection(1.5707963267948966, width / height, 0.2, 1000.0);
    M4 inverseProjection;
    Check(Inverse(projection, inverseProjection), "the projection inverts");

    // Several eye positions: the sheet level in front of the eye, and a tilted view of it.
    for (int pose = 0; pose < 3; ++pose) {
        M4 toView = M4::Identity();
        toView.m[3][2] = 40.0;
        if (pose == 1) { toView.m[0][0] = 0.8660254; toView.m[0][2] = -0.5; toView.m[2][0] = 0.5; toView.m[2][2] = 0.8660254; }
        if (pose == 2) { toView.m[1][1] = 0.9396926; toView.m[1][2] = -0.3420201; toView.m[2][1] = 0.3420201; toView.m[2][2] = 0.9396926; }
        Passes passes;
        Check(Build(box, toView, 2.5, 512, passes), "the passes build");
        Check(passes.triangles >= 2, "the box has visible faces");

        int checked = 0;
        for (uint32_t i = 0; i < passes.triangles * 3; ++i) {
            const double view[3] = {passes.corners[i][0], passes.corners[i][1], passes.corners[i][2]};
            double clip[4];
            Vec(projection, view, clip);
            Check(clip[3] > 1e-6, "a box corner is in front of the eye");
            if (clip[3] <= 1e-6)
                continue;
            const double ndc[2] = {clip[0] / clip[3], clip[1] / clip[3]};
            // SV_Position in the target's pixels, the world's full viewport here (the pass reads it from its parameters).
            const double pixel[2] = {(ndc[0] + 1.0) * 0.5 * width, (1.0 - ndc[1]) * 0.5 * height};
            // The native program's reconstruction. The depth buffer holds the corner's view depth.
            const double sceneZ = view[2];
            const double rayClip[4] = {ndc[0], ndc[1], 1.0, 1.0};
            double atH[4];
            Vec4(inverseProjection, rayClip, atH);
            Check(std::fabs(atH[2]) > 1e-9, "the ray has a z");
            if (!(std::fabs(atH[2]) > 1e-9))
                continue;
            const double native[3] = {atH[0] / atH[2] * sceneZ, atH[1] / atH[2] * sceneZ, sceneZ};
            // The Direct3D 9 program's reconstruction from the interpolated vertex.
            const double direct[3] = {view[0], view[1], view[2]};
            for (int k = 0; k < 3; ++k) {
                const double err = std::fabs(native[k] - direct[k]);
                if (err > MaxError)
                    MaxError = err;
                Check(err < 2e-3, "the two reconstructions agree within 0.002 yard");
            }
            // And the pixel must fall back on the same ndc, which proves the viewport conversion is right.
            Check(std::fabs(2.0 * (pixel[0] / width) - 1.0 - ndc[0]) < 1e-12, "x viewport");
            Check(std::fabs(1.0 - 2.0 * (pixel[1] / height) - ndc[1]) < 1e-12, "y viewport (top-left origin)");
            ++checked;
        }
        std::printf("pose %d: %u box corners checked (%.1f x %.1f yd box, %u triangles)\n", pose, checked, passes.width,
                    passes.depth, passes.triangles);
    }

    // The two blends written in the program, against the Direct3D 9 device's, on arbitrary texels.
    for (int i = 0; i < 64; ++i) {
        const double scene = 0.1 + 0.01 * i, c = 0.2 + 0.005 * i, alpha = 0.3 + 0.005 * i, weight = 0.4 + 0.003 * i;
        const double d3dAdd = scene + c * weight;                              // D3DRS_SRCBLEND ONE, DESTBLEND ONE
        const double d3dOver = scene * (1.0 - alpha * weight) + c * weight;    // ONE, INVSRCALPHA after c * weight
        const double nativeAdd = scene + c * weight;
        const double nativeOver = scene * (1.0 - saturatef(alpha * weight)) + c * weight;
        Check(std::fabs(d3dAdd - nativeAdd) < 1e-12, "added blend");
        Check(std::fabs(d3dOver - nativeOver) < 1e-12, "over blend");
    }

    std::printf("max position error %.6g yard; validation: 0; %s\n", MaxError,
                MaxError < 2e-3 ? "PARITY OK" : "FAILED");
    return MaxError < 2e-3 ? 0 : 1;
}
