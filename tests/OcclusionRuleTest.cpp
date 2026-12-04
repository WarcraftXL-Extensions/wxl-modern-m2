// SPDX-License-Identifier: GPL-3.0-or-later
// Which doodads may be left out of the frame, device-free: the verdict over every state a doodad can be in (a model
// with particles, ribbons or lights, one not read yet, one found seen not long ago is drawn whatever the test says), the
// misses kept for a while, the box of a bounding sphere, and the client's camera.

#include "occlusion/Rule.hpp"

#include <cmath>
#include <cstdio>

using namespace wxl_modern_m2::occlusion;

namespace
{
    int g_failures = 0;

    void Check(bool ok, const char* what)
    {
        std::printf("%s %s\n", ok ? "ok  " : "FAIL", what);
        if (!ok) ++g_failures;
    }

    bool Near(float a, float b, float tolerance = 2e-3f) { return std::fabs(a - b) <= tolerance; }
}

int main()
{
    Inputs all;
    all.enabled = all.ready = all.model = all.hidden = true;
    Check(Decide(all) == Verdict::Hidden && Testable(all), "a doodad nothing keeps, said hidden: left out");
    Inputs seen = all;
    seen.hidden = false;
    Check(Decide(seen) == Verdict::Seen, "said seen: drawn");
    struct Case
    {
        void (*set)(Inputs&);
        Verdict expected;
        const char* what;
    };
    const Case cases[] = {
        { [](Inputs& i) { i.enabled = false; }, Verdict::Off, "the occlusion off: drawn, not tested" },
        { [](Inputs& i) { i.ready = false; }, Verdict::Unknown, "no occlusion this frame: drawn, not tested" },
        { [](Inputs& i) { i.model = false; }, Verdict::NoModel, "no model: passed on, not tested" },
        { [](Inputs& i) { i.effects = true; }, Verdict::Effects, "particles, ribbons or lights (they show past the bounds): drawn, not tested" },
        { [](Inputs& i) { i.missed = true; }, Verdict::Missed, "found seen not long ago: drawn, not tested" },
    };
    for (const Case& c : cases)
    {
        Inputs in = all;
        c.set(in);
        Check(Decide(in) == c.expected && !Testable(in), c.what);
    }

    Missed missed;
    missed.Note(3, 10);
    Check(missed.Has(3, 10 + Missed::kFrames - 1) && !missed.Has(3, 10 + Missed::kFrames), "a miss keeps its doodad drawn for its frames");
    missed.Expire(10 + Missed::kFrames);
    Check(missed.Size() == 0, "then it is forgotten");

    const float centre[3] = { -8000.0f, 2300.0f, 40.0f };
    float mn[3], mx[3];
    SphereBox(centre, 2.0f, 0.25f, mn, mx);
    Check(Near(mn[0], -8002.25f) && Near(mx[2], 42.25f), "a sphere's box, with the margin");
    SphereBox(centre, -1.0f, 0.25f, mn, mx);
    Check(Near(mx[1] - mn[1], 0.5f), "a negative radius counts as none");

    const float view[16] = { 0, 0, 1, 0, -1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1 };
    float w2v[16];
    WorldToView(view, centre, w2v);
    const float p[3] = { -7990.0f, 2301.0f, 42.0f };
    float v[3];
    for (int c = 0; c < 3; ++c) v[c] = p[0] * w2v[c] + p[1] * w2v[4 + c] + p[2] * w2v[8 + c] + w2v[12 + c];
    Check(Near(v[2], 10.0f) && Near(v[0], -1.0f) && Near(v[1], 2.0f), "the camera: a point 10 ahead, 1 left, 2 up lands there");

    std::printf("%s (%d failure%s)\n", g_failures ? "FAILED" : "PASSED", g_failures, g_failures == 1 ? "" : "s");
    return g_failures ? 1 : 0;
}
