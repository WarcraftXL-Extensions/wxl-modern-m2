// SPDX-License-Identifier: GPL-3.0-or-later
// The model programs test's particles and ribbons of several textures: every permutation run, the vertex programs held
// to the client's particle programs and the pixel program to retail's combine of three textures.

#pragma once

namespace
{
    /// The programs of particles and ribbons of several textures: every permutation runs; the vertex programs give the
    /// client's particle programs' position, colour, first coordinates and fog (Color_T1 unlit, CDiffuse_T1 lit, its
    /// normal our constant c241), the second and third coordinates passed on; the pixel program is retail's combine of
    /// three textures with the client's vertex colour, alpha test and fog (Combiners_Mod).
    void Particles(const std::string& stock)
    {
        const Container particle = Ours("WxlParticleMulti");
        const Container ribbon = Ours("WxlRibbonMulti");
        const Container pixel = Ours("WxlParticleMultiPixel");
        Check(particle.programs.size() == 90 && ribbon.programs.size() == 90 && pixel.programs.size() == 16,
              "multi-texture particle programs: 90, 90 and 16 permutations");
        if (particle.programs.size() != 90 || ribbon.programs.size() != 90 || pixel.programs.size() != 16)
            return;
        bool runs = true;
        for (uint32_t k = 0; k < 90; ++k)
            for (const Container* c : {&particle, &ribbon}) {
                Machine m(c->programs[k].code);
                Feed(m, Random{k + 7});
                Constants(m, Random{k + 99});
                runs = runs && m.Valid() && !m.Pixel() && m.Run();
            }
        Check(runs, "multi-texture particle vertex programs: every permutation runs");

        // The extra coordinates: TEXCOORD1 from the vertex's TEXCOORD1, TEXCOORD2 from its normal (a particle); a ribbon's
        // three from its one set.
        {
            Machine m(particle.programs[0].code), r(ribbon.programs[0].code);
            Feed(m, Random{3}), Feed(r, Random{3});
            Constants(m, Random{4}), Constants(r, Random{4});
            m.Run(), r.Run();
            const Vec t1 = m.v[m.Input(kTexcoord, 1)], n = m.v[m.Input(kNormal, 0)];
            const int o1 = m.Output(kTexcoord, 1), o2 = m.Output(kTexcoord, 2);
            const int r0 = r.Output(kTexcoord, 0), r1 = r.Output(kTexcoord, 1), r2 = r.Output(kTexcoord, 2);
            Check(o1 >= 0 && o2 >= 0 && Near(m.o[o1][0], t1[0]) && Near(m.o[o1][1], t1[1]) && Near(m.o[o2][0], n[0]) &&
                      Near(m.o[o2][1], n[1]) && r0 >= 0 && r1 >= 0 && r2 >= 0 && Near(r.o[r1][0], r.o[r0][0]) &&
                      Near(r.o[r2][1], r.o[r0][1]),
                  "multi-texture particle vertex programs: the second and third coordinates passed on");
        }

        if (!stock.empty()) {
            const Container unlit = Read(stock + "/vertex/vs_3_0/Color_T1.bls");
            const Container lit = Read(stock + "/vertex/vs_3_0/CDiffuse_T1.bls");
            Check(unlit.programs.size() == 90 && lit.programs.size() == 90, "Color_T1 and CDiffuse_T1: the client's 90 permutations read");
            if (unlit.programs.size() == 90 && lit.programs.size() == 90) {
                int differing = 0, shown = 0;
                // Influences 0, shadow 0 (the particles' permutations): unlit ones against Color_T1, lit ones against
                // CDiffuse_T1, our normal the constant the client's vertices carry.
                for (uint32_t k = 0; k < 10; ++k)
                    for (const bool againstLit : {false, true}) {
                        if (!againstLit && (k & 1))
                            continue;   // Color_T1's lit permutations take no vertex colour: particles never draw with them
                        const Container& theirs = againstLit ? lit : unlit;
                        for (uint32_t trial = 0; trial < 6; ++trial) {
                            Machine a(theirs.programs[k].code), b(particle.programs[k].code);
                            Feed(a, Random{k * 31 + trial + 1});
                            Feed(b, Random{k * 31 + trial + 1});
                            Constants(a, Random{k * 17 + trial + 5});
                            Constants(b, Random{k * 17 + trial + 5});
                            if (a.Input(kNormal, 0) >= 0) {
                                const Vec n = a.v[a.Input(kNormal, 0)];
                                b.c[241] = {n[0], n[1], n[2], 0};
                            }
                            if (!a.Run() || !b.Run()) {
                                ++differing;
                                continue;
                            }
                            bool ok = true;
                            for (uint32_t usage : {kPosition, kColor, kTexcoord, kFog}) {
                                const int ra = a.Output(usage, 0), rb = b.Output(usage, 0);
                                if (ra < 0 || rb < 0) {
                                    ok = ok && ra < 0 && rb < 0;
                                    continue;
                                }
                                for (int c = 0; c < (usage == kTexcoord ? 2 : usage == kFog ? 1 : 4); ++c)
                                    ok = ok && Near(a.o[ra][c], b.o[rb][c]);
                            }
                            if (!ok && shown++ < 20)
                                std::printf("  WxlParticleMulti permutation %u (%s) trial %u differs\n", k, againstLit ? "CDiffuse_T1" : "Color_T1", trial);
                            differing += !ok;
                        }
                    }
                Check(differing == 0, "WxlParticleMulti: the client's particle programs' position, colour, coordinates and fog");
            }
        }

        // The pixel program: colour = (t0 t1 [t2]) * x * v, alpha = saturate(t0.a t1.a t2.a * y * v.a), killed below the
        // reference with the alpha test, fogged toward c2.
        int wrong = 0;
        for (uint32_t k : {0u, 8u})
            for (uint32_t trial = 0; trial < 40; ++trial) {
                Machine m(pixel.programs[k].code);
                FeedPixel(m, Random{k * 991u + trial + 1});
                const float x = trial % 2 ? 4.0f : 2.0f, y = trial % 4 < 2 ? 4.0f : 2.0f, z = trial % 3 ? 1.0f : 0.0f;
                m.c[16] = {x, y, z, 0};
                if (!m.Run()) {
                    ++wrong;
                    continue;
                }
                const Vec v = m.v[m.Input(kColor, 0)];
                const Vec a = Texel(0, m.v[m.Input(kTexcoord, 0)]), b = Texel(1, m.v[m.Input(kTexcoord, 1)]),
                          c = Texel(2, m.v[m.Input(kTexcoord, 2)]);
                const float fog = m.v[m.Input(kFog, 0)][0];
                const float alpha = std::fmin(std::fmax(a[3] * b[3] * c[3] * y * v[3], 0.0f), 1.0f);
                const bool killed = k == 8 && alpha - m.c[2][3] < 0.0f;
                bool ok = m.killed == killed;
                for (int ch = 0; ok && !killed && ch < 3; ++ch) {
                    const float two = a[ch] * b[ch];
                    const float colour = (z != 0.0f ? two * c[ch] : two) * x * v[ch];
                    ok = Near(m.oc[0][ch], m.c[2][ch] + fog * (colour - m.c[2][ch]));
                }
                ok = ok && (killed || Near(m.oc[0][3], alpha));
                wrong += !ok;
            }
        Check(wrong == 0, "WxlParticleMultiPixel: retail's combine of three textures, the vertex colour, the alpha test and the fog");
    }
}
