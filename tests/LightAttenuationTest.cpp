// SPDX-License-Identifier: GPL-3.0-or-later
// A newer model's point light given its file's reach (render/LightAttenuation.hpp): the terms the client's
// vertex programs are handed, what they make of them, the reaches refused; the mechagnome's selection background's
// lamp post under its own lights, before and after.

#include "render/LightAttenuation.hpp"

#include "Check.hpp"

#include <cmath>

using namespace wxl_modern_m2::render;

namespace
{
    bool Near(float a, float b, float tolerance = 1e-4f) { return std::fabs(a - b) <= tolerance; }
}

int main()
{
    // The client's terms (CM2Light::CM2Light, Wow.exe 0x00834A40): 4 % of the light 20 yards away.
    const Attenuation client;
    CHECK(client.constant == 0.0f && client.linear == 0.7f && client.quadratic == 0.03f);
    CHECK(Near(Falloff(client, 20.0f), 1.0f / 26.0f));

    // A fill light of ui_mechagnome.m2 (its lights 0, 1, 3, 4: start 84.1, end 95.3): whole at the light, half at the
    // middle of its fade, 47 % at its end (no cut-off: the client's programs have none), 95 % 20 yards away.
    Attenuation fill;
    CHECK(FileAttenuation(84.0992f, 95.2933f, fill));
    CHECK(fill.constant == 1.0f && fill.linear == 0.0f);
    const float middle = 0.5f * (84.0992f + 95.2933f);
    CHECK(Near(Falloff(fill, 0.0f), 1.0f));
    CHECK(Near(Falloff(fill, middle), 0.5f));
    CHECK(Falloff(fill, 95.2933f) > 0.46f && Falloff(fill, 95.2933f) < 0.48f);
    CHECK(Falloff(fill, 20.0f) > 0.95f);

    // A short light (its light 2, start 0, end 16.2): half at 8.1 yards, a fifth at its end.
    Attenuation lamp;
    CHECK(FileAttenuation(0.0f, 16.1999f, lamp));
    CHECK(Near(Falloff(lamp, 8.09995f), 0.5f));
    CHECK(Near(Falloff(lamp, 16.1999f), 0.2f));

    // Reaches the file does not give: untouched, the client's kept.
    Attenuation kept;
    CHECK(!FileAttenuation(0.0f, 0.0f, kept));
    CHECK(!FileAttenuation(5.0f, 2.0f, kept));
    CHECK(!FileAttenuation(-1.0f, 3.0f, kept));
    CHECK(!FileAttenuation(0.0f, 0.01f, kept));
    CHECK(!FileAttenuation(std::nanf(""), 3.0f, kept));
    CHECK(!FileAttenuation(0.0f, std::nanf(""), kept));
    CHECK(kept.constant == 0.0f && kept.linear == 0.7f && kept.quadratic == 0.03f);

    // The lamp post (ui_mechagnome.m2 batch 5, about 21.3 yards from light 4, the brightest of the four the client keeps):
    // under the client's terms 1/26 of the light, under its file's 95 %.
    CHECK(Falloff(client, 21.29f) < 0.04f);
    CHECK(Falloff(fill, 21.29f) > 0.94f);

    if (g_failures)
        std::printf("%d failure(s)\n", g_failures);
    else
        std::printf("light attenuation: ok\n");
    return g_failures ? 1 : 0;
}
