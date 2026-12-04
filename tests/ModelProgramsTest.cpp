// SPDX-License-Identifier: GPL-3.0-or-later
// The model programs: every family and permutation of the compiled containers (made by another step: nothing in this
// tree builds them) is in the container and in the embedded table byte for byte, runs, and (given the client's own
// programs) gives the client's outputs wherever its edge fade is off and the edge fade's alpha where it is on; the level
// cross-fade's pixel programs are the client's combiners, colour, alpha and discard, in all 16 permutations, and keep
// the pixels the fade's rule gives their level.
//
//   wxl-modern-m2-programs <our Shaders folder> [<the client's Shaders folder>]   (77: no client programs given)

#include "ProgramMachine.hpp"

#include "ModelPrograms.gen.hpp"
#include "lod/Combiner.hpp"
#include "lod/Fade.hpp"
#include "lod/FadeAlpha.hpp"

#include <cmath>
#include <cstring>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

using namespace programs;

namespace
{
    int g_checks = 0, g_failures = 0;

    void Check(bool ok, const std::string& what)
    {
        ++g_checks;
        if (!ok)
            ++g_failures;
        std::printf("%s %s\n", ok ? "ok  " : "FAIL", what.c_str());
    }

    Container Read(const std::string& path)
    {
        std::ifstream f(path, std::ios::binary);
        const std::vector<uint8_t> bytes = f ? std::vector<uint8_t>(std::istreambuf_iterator<char>(f), {}) : std::vector<uint8_t>{};
        Container c = ReadContainer(bytes);
        if (bytes.empty())
            c.error = "absent";
        return c;
    }

    struct Random
    {
        uint64_t s;
        uint32_t Next()
        {
            s ^= s << 13, s ^= s >> 7, s ^= s << 17;
            return static_cast<uint32_t>(s >> 11);
        }
        float Unit() { return static_cast<float>(Next() & 0xFFFFFF) / 16777216.0f; }
        float Range(float a, float b) { return a + (b - a) * Unit(); }
    };

    bool Near(float a, float b) { return std::fabs(a - b) <= 2e-3f * std::fmax(1.0f, std::fabs(a)); }

    struct Family
    {
        const char* ours;
        const char* stock;
    };
    const Family kFamilies[] = {{"WxlModelEdgeFade_T1", "Diffuse_T1"},
                                {"WxlModelEdgeFade_T1_T2", "Diffuse_T1_T2"},
                                {"WxlModelEdgeFade_T1_ENV", "Diffuse_T1_Env"}};

    // The inputs both programs are given, by their semantic: a position, a unit normal, bone weights and indices.
    void Feed(Machine& m, Random rng)
    {
        for (uint32_t usage : {kPosition, kBlendWeight, kBlendIndices, kNormal, kTexcoord})
            for (uint32_t index = 0; index < 2; ++index) {
                const int reg = m.Input(usage, index);
                Vec v{rng.Range(-2, 2), rng.Range(-2, 2), rng.Range(-2, 2), 1.0f};
                if (usage == kNormal) {
                    const float n = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
                    for (int k = 0; k < 3; ++k)
                        v[k] /= n;
                } else if (usage == kBlendWeight) {
                    const float a = rng.Range(0.1f, 1), b = rng.Range(0.1f, 1), c = rng.Range(0.1f, 1), d = rng.Range(0.1f, 1);
                    const float t = a + b + c + d;
                    v = {a / t, b / t, c / t, d / t};
                } else if (usage == kBlendIndices) {
                    v = {float(rng.Next() % 4), float(rng.Next() % 4), float(rng.Next() % 4), float(rng.Next() % 4)};
                }
                if (reg >= 0)
                    m.v[reg] = v;
            }
    }

    // The same constants for both: random rows, the fog row with a positive exponent.
    void Constants(Machine& m, Random rng)
    {
        for (uint32_t k = 0; k < 256; ++k)
            m.c[k] = {rng.Range(-1, 1), rng.Range(-1, 1), rng.Range(-1, 1), rng.Range(0.2f, 1)};
        m.c[30] = {rng.Range(0.01f, 0.1f), rng.Range(0.1f, 1.0f), rng.Range(0.5f, 1.5f), 0};
    }

    void Families(const std::string& ours, const std::string& stock)
    {
        for (const Family& family : kFamilies) {
            const Container mine = Read(ours + "/Vertex/vs_3_0/" + family.ours + ".bls");
            Check(mine.error.empty() && mine.programs.size() == 90, std::string(family.ours) + ": 90 permutations in the container");
            if (mine.programs.size() != 90)
                continue;

            // The embedded table holds the container's code.
            const wxl_modern_m2::programs::embedded::Family* embedded = nullptr;
            for (const auto& f : wxl_modern_m2::programs::embedded::kFamilies)
                if (std::string(f.name) == family.ours)
                    embedded = &f;
            bool same = embedded && embedded->count == 90 && embedded->vertex;
            for (uint32_t k = 0; same && k < 90; ++k) {
                const auto& blob = wxl_modern_m2::programs::embedded::kBlobs[embedded->blobs[k]];
                const auto& code = mine.programs[k].code;
                same = blob.size == code.size() * 4 && std::memcmp(blob.code, code.data(), blob.size) == 0 &&
                       blob.samplers == mine.programs[k].samplers;
            }
            Check(same, std::string(family.ours) + ": every embedded blob is its container's program");

            bool runs = true;
            for (uint32_t k = 0; k < 90; ++k) {
                Machine m(mine.programs[k].code);
                Feed(m, Random{k + 7});
                Constants(m, Random{k + 99});
                runs = runs && m.Valid() && !m.Pixel() && m.Run();
            }
            Check(runs, std::string(family.ours) + ": every permutation runs");

            if (stock.empty())
                continue;
            const Container theirs = Read(stock + "/vertex/vs_3_0/" + family.stock + ".bls");
            Check(theirs.error.empty() && theirs.programs.size() == 90, std::string(family.stock) + ": the client's 90 permutations read");
            if (theirs.programs.size() != 90)
                continue;

            int differing = 0, shown = 0;
            for (uint32_t k = 0; k < 90; ++k) {
                Machine a(theirs.programs[k].code), b(mine.programs[k].code);
                for (uint32_t trial = 0; trial < 6; ++trial) {
                    Feed(a, Random{k * 31 + trial + 1});
                    Feed(b, Random{k * 31 + trial + 1});
                    Constants(a, Random{k * 17 + trial + 5});
                    Constants(b, Random{k * 17 + trial + 5});
                    b.c[240] = {0.2f, 2.0f, 1.3f, 0.0f}; // an edge fade off: the client's alpha
                    if (!a.Run() || !b.Run()) {
                        ++differing;
                        continue;
                    }
                    bool ok = true;
                    for (uint32_t usage : {kPosition, kColor, kTexcoord, kFog})
                        for (uint32_t index = 0; index < 8; ++index) {
                            const int ra = a.Output(usage, index), rb = b.Output(usage, index);
                            if ((ra < 0) != (rb < 0)) {
                                ok = false;
                                continue;
                            }
                            if (ra < 0)
                                continue;
                            for (int c = 0; c < 4; ++c)
                                // A component the client's program leaves unwritten reads zero: compared only where it writes.
                                if (!Near(a.o[ra][c], b.o[rb][c]) && (a.o[ra][c] != 0.0f || usage == kPosition || usage == kColor))
                                    ok = false;
                        }
                    if (!ok && shown++ < 400)
                        std::printf("  %s permutation %u trial %u differs\n", family.ours, k, trial);
                    differing += !ok;
                }
            }
            Check(differing == 0, std::string(family.ours) + ": the client's outputs in all 90 permutations with the fade off");
        }
    }

    // The edge fade: alpha = the client's alpha * pow(saturate((|N.V| - start) * span), exponent), N and V in view space.
    void Fade(const std::string& ours)
    {
        const Container mine = Read(ours + "/Vertex/vs_3_0/WxlModelEdgeFade_T1.bls");
        if (mine.programs.size() != 90)
            return;
        // Permutation 0: no blending, no light, no shadow; the palette's first matrix is the identity.
        bool ok = true;
        for (uint32_t trial = 0; trial < 20; ++trial) {
            Machine off(mine.programs[0].code), on(mine.programs[0].code);
            for (Machine* m : {&off, &on}) {
                Feed(*m, Random{trial + 1});
                Constants(*m, Random{trial + 500});
                m->c[31] = {1, 0, 0, 0}, m->c[32] = {0, 1, 0, 0}, m->c[33] = {0, 0, 1, 0};
            }
            const Vec p = off.v[off.Input(kPosition, 0)], n = off.v[off.Input(kNormal, 0)];
            off.c[240] = {0.2f, 2.0f, 1.3f, 0.0f};
            on.c[240] = {0.2f, 2.0f, 1.3f, 1.0f};
            off.Run(), on.Run();
            const int color = on.Output(kColor, 0);
            const float length = std::sqrt(p[0] * p[0] + p[1] * p[1] + p[2] * p[2]);
            const float x = std::fabs((n[0] * p[0] + n[1] * p[1] + n[2] * p[2]) / length);
            const float t = std::fmin(std::fmax((x - 0.2f) * 2.0f, 0.0f), 1.0f);
            const float expected = off.o[color][3] * std::pow(t, 1.3f);
            ok = ok && Near(on.o[color][3], expected) && Near(on.o[color][0], off.o[color][0]);
        }
        Check(ok, "the edge fade scales the alpha by pow(saturate((|N.V| - start) * span), exponent), the colour alone");
    }
}

namespace
{
    namespace fade = wxl_modern_m2::lod::fade;

    /// The client's combiners (the order of the compiled containers' families).
    const char* const kCombiners[] = {"Opaque", "Mod", "Decal", "Add", "Mod2x", "Fade", "Mod_Add", "Mod_AddNA", "Mod_Mod", "Mod_Mod2x",
                                      "Mod_Mod2xNA", "Mod_Opaque", "Mod2x_Add", "Mod2x_Mod2x", "Mod2x_Opaque", "Opaque_Add",
                                      "Opaque_AddAlpha", "Opaque_AddAlpha_Alpha", "Opaque_AddNA", "Opaque_Mod", "Opaque_Mod2x",
                                      "Opaque_Mod2xNA", "Opaque_Mod2xNA_Alpha", "Opaque_Opaque", "Add_Add", "Add_Mod", "Add_Mod2x",
                                      "Add_Opaque"};

    /// A texture read: a texel of the coordinates' cell (8 x 8 cells a unit); a shadow map's depth in (0, 1).
    Vec Texel(uint32_t sampler, const Vec& at)
    {
        const int u = static_cast<int>(std::floor(at[0] * 8.0f)), v = static_cast<int>(std::floor(at[1] * 8.0f));
        Random r{(static_cast<uint64_t>(sampler) * 7919u + static_cast<uint32_t>(u * 131 + v * 977)) * 2654435761ull + 1};
        return {r.Unit(), r.Unit(), r.Unit(), r.Unit()};
    }

    /// One pixel's inputs, the same for both programs: the vertex colour, coordinates, the view position and normal, the
    /// shadow coordinates (some inside the maps, some out), the fog; the rows: fog colour and alpha reference, the shadow
    /// planes and taps.
    void FeedPixel(Machine& m, Random rng)
    {
        for (uint32_t usage : {kColor, kTexcoord, kFog})
            for (uint32_t index = 0; index < 8; ++index) {
                const int reg = m.Input(usage, index);
                if (reg < 0)
                    continue;
                Vec v{rng.Range(-1.2f, 1.2f), rng.Range(-1.2f, 1.2f), rng.Range(0, 1), rng.Range(-1.2f, 1.2f)};
                if (usage == kColor)
                    v = {rng.Unit(), rng.Unit(), rng.Unit(), rng.Unit()};
                else if (usage == kFog)
                    v = {rng.Unit(), 0, 0, 0};
                else if (index >= 1)
                    v[2] = rng.Range(-2, 20);   // a view depth on both sides of the client's 10-yard switch
                m.v[reg] = v;
            }
        for (uint32_t k = 0; k < 32; ++k)
            m.c[k] = {rng.Range(-0.05f, 0.05f), rng.Range(-0.05f, 0.05f), rng.Range(-1, 1), rng.Range(-1, 1)};
        m.c[2] = {rng.Unit(), rng.Unit(), rng.Unit(), rng.Range(0.0f, 0.9f)};
        m.c[3] = {rng.Range(-0.1f, 0.1f), rng.Range(-0.1f, 0.1f), rng.Range(-0.1f, 0.1f), rng.Range(-1, 1)};
        m.c[4] = {rng.Range(-1, 1), rng.Range(-1, 1), rng.Range(-1, 1), 0};
        m.sample = Texel;
    }

    /// Our combiners without the fade give the client's colour, alpha and discard in all 16 permutations; the embedded
    /// fade programs are their containers' and keep the pixels the fade's rule gives their level.
    void Combiners(const std::string& ours, const std::string& stock)
    {
        for (const char* name : kCombiners) {
            const std::string fadeName = std::string("WxlModelFade_") + name, plainName = std::string("WxlModelCombiner_") + name;
            const Container fadeC = Read(ours + "/Pixel/ps_3_0/" + fadeName + ".bls");
            const Container plain = Read(ours + "/Pixel/ps_3_0/" + plainName + ".bls");
            Check(fadeC.programs.size() == 16 && plain.programs.size() == 16, fadeName + " and its plain copy: 16 permutations");
            if (fadeC.programs.size() != 16 || plain.programs.size() != 16)
                continue;
            const wxl_modern_m2::programs::embedded::Family* embedded = nullptr;
            for (const auto& f : wxl_modern_m2::programs::embedded::kFamilies)
                if (fadeName == f.name)
                    embedded = &f;
            bool same = embedded && embedded->count == 16 && !embedded->vertex;
            for (uint32_t k = 0; same && k < 16; ++k) {
                const auto& blob = wxl_modern_m2::programs::embedded::kBlobs[embedded->blobs[k]];
                same = blob.size == fadeC.programs[k].code.size() * 4 &&
                       std::memcmp(blob.code, fadeC.programs[k].code.data(), blob.size) == 0 && blob.samplers == fadeC.programs[k].samplers;
            }
            Check(same, fadeName + ": every embedded blob is its container's program");

            // Found from the client's program keys: CGxDevice::ShaderCreate keys each permutation "<name>:<n>".
            bool found = true;
            for (uint32_t k = 0; k < 16; ++k) {
                char family[wxl_modern_m2::lod::kCombinerNameSize];
                const std::string key = std::string("Combiners_") + name + ":" + std::to_string(k);
                found = found && wxl_modern_m2::lod::FamilyOf(key.c_str(), family) && std::string("WxlModelFade_") + (family + 10) == fadeName;
            }
            Check(found, fadeName + ": named from the keys of the client's 16 permutations of its combiner");

            // The fade: on a 16 x 16 block, the entering and the leaving draws keep complementary pixels as fade::Keep
            // says, at window positions given as integers and as centres, and a kept pixel is the plain program's.
            uint32_t wrong = 0, colour = 0;
            for (float alpha : {1.0f, 0.6f})
            for (bool centre : {false, true})
                for (bool mirrored : {false, true})
                    for (float mix : {0.0f, 0.25f, 0.5f, 0.53f, 1.0f})
                        for (uint32_t y = 0; y < 16; ++y)
                            for (uint32_t x = 0; x < 16; ++x) {
                                bool kept[2] = {};
                                for (int role = 0; role < 2; ++role) {
                                    Machine f(fadeC.programs[0].code), p(plain.programs[0].code);
                                    FeedPixel(f, Random{x * 131u + y + 1});
                                    FeedPixel(p, Random{x * 131u + y + 1});
                                    // At alpha 1 the runtime's rows (RowOf); under it a model fading too (lod/FadeAlpha.hpp).
                                    const fade::Role r = role ? fade::Role::kLeave : fade::Role::kEnter;
                                    const fade::Row row = alpha < 1.0f ? fade::RowOfAlpha(r, mix, mirrored, alpha) : fade::RowOf(r, mix, mirrored);
                                    f.c[15] = {row.x, row.y, row.z, row.w};
                                    const float half = centre ? 0.5f : 0.0f;
                                    f.vpos = {static_cast<float>(x) + half, static_cast<float>(y) + half, 0, 0};
                                    f.Run(), p.Run();
                                    kept[role] = !f.killed;
                                    if (kept[role])
                                        for (int c = 0; c < 4; ++c)
                                            colour += !Near(f.oc[0][c], p.oc[0][c]);
                                }
                                const float t = fade::Bayer(x, y);
                                wrong += kept[0] != fade::KeepAlpha(fade::Role::kEnter, mix, t, mirrored, alpha) ||
                                         kept[1] != fade::KeepAlpha(fade::Role::kLeave, mix, t, mirrored, alpha);
                            }
            Check(wrong == 0 && colour == 0, fadeName + ": the levels keep complementary pixels by the Bayer rule, the kept ones the combiner's");

            if (stock.empty())
                continue;
            const Container theirs = Read(stock + "/pixel/ps_3_0/Combiners_" + name + ".bls");
            Check(theirs.programs.size() == 16, std::string("Combiners_") + name + ": the client's 16 permutations read");
            if (theirs.programs.size() != 16)
                continue;
            int differing = 0, shown = 0, failed = 0;
            for (uint32_t k = 0; k < 16; ++k)
                for (uint32_t trial = 0; trial < 24; ++trial) {
                    Machine a(theirs.programs[k].code), b(plain.programs[k].code);
                    FeedPixel(a, Random{k * 977u + trial + 3});
                    FeedPixel(b, Random{k * 977u + trial + 3});
                    if (!a.Run() || !b.Run()) {
                        failed++;
                        if (shown++ < 8)
                            std::printf("  %s permutation %u: %s / %s\n", name, k, a.error.c_str(), b.error.c_str());
                        continue;
                    }
                    bool ok = a.killed == b.killed;
                    for (int c = 0; ok && !a.killed && c < 4; ++c)
                        ok = Near(a.oc[0][c], b.oc[0][c]);
                    if (!ok && shown++ < 8)
                        std::printf("  %s permutation %u trial %u: client (%g %g %g %g%s) ours (%g %g %g %g%s)\n", name, k, trial, a.oc[0][0],
                                    a.oc[0][1], a.oc[0][2], a.oc[0][3], a.killed ? " killed" : "", b.oc[0][0], b.oc[0][1], b.oc[0][2],
                                    b.oc[0][3], b.killed ? " killed" : "");
                    differing += !ok;
                }
            Check(differing == 0 && failed == 0, std::string("WxlModelCombiner_") + name + ": the client's colour, alpha and discard in all 16 permutations");
        }
    }
}

namespace
{
    /// The programs of particles and ribbons of several textures: every permutation runs; the vertex programs give the
    /// client's particle programs' position, colour, first coordinates and fog (Color_T1 unlit, CDiffuse_T1 lit, its
    /// normal our constant c241), the second and third coordinates passed on; the pixel program is retail's combine of
    /// three textures with the client's vertex colour, alpha test and fog (Combiners_Mod).
    void Particles(const std::string& ours, const std::string& stock)
    {
        const Container particle = Read(ours + "/Vertex/vs_3_0/WxlParticleMulti.bls");
        const Container ribbon = Read(ours + "/Vertex/vs_3_0/WxlRibbonMulti.bls");
        const Container pixel = Read(ours + "/Pixel/ps_3_0/WxlParticleMultiPixel.bls");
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

namespace
{
    /// Retail's effect 3 (Combiners_Opaque_Mod2xNA_Alpha_Add, ours): the client's Combiners_Opaque_Mod2xNA_Alpha, then
    /// the third texture (sampler 2, at the first coordinates) times its alpha added before the fog, in all 16
    /// permutations: the same discard and alpha, the colour the client's plus fog * t2.rgb * t2.a. Its fade copy embedded.
    void AddedLayer(const std::string& ours, const std::string& stock)
    {
        const Container mine = Read(ours + "/Pixel/ps_3_0/Combiners_Opaque_Mod2xNA_Alpha_Add.bls");
        const Container fadeC = Read(ours + "/Pixel/ps_3_0/WxlModelFade_Opaque_Mod2xNA_Alpha_Add.bls");
        Check(mine.programs.size() == 16 && fadeC.programs.size() == 16, "Combiners_Opaque_Mod2xNA_Alpha_Add and its fade copy: 16 permutations");
        if (mine.programs.size() != 16)
            return;
        bool samplers = true;
        for (const auto& p : mine.programs)
            samplers = samplers && (p.samplers & 7) == 7;
        Check(samplers, "Combiners_Opaque_Mod2xNA_Alpha_Add: every permutation reads samplers 0, 1 and 2");
        bool named = false;
        for (const auto& f : wxl_modern_m2::programs::embedded::kFamilies)
            named = named || std::string(f.name) == "Combiners_Opaque_Mod2xNA_Alpha_Add";
        Check(named, "Combiners_Opaque_Mod2xNA_Alpha_Add: embedded by retail's name");
        if (stock.empty())
            return;
        const Container theirs = Read(stock + "/pixel/ps_3_0/Combiners_Opaque_Mod2xNA_Alpha.bls");
        Check(theirs.programs.size() == 16, "Combiners_Opaque_Mod2xNA_Alpha: the client's 16 permutations read");
        if (theirs.programs.size() != 16)
            return;
        int differing = 0, shown = 0;
        for (uint32_t k = 0; k < 16; ++k)
            for (uint32_t trial = 0; trial < 24; ++trial) {
                Machine a(theirs.programs[k].code), b(mine.programs[k].code);
                FeedPixel(a, Random{k * 613u + trial + 11});
                FeedPixel(b, Random{k * 613u + trial + 11});
                if (!a.Run() || !b.Run()) {
                    ++differing;
                    continue;
                }
                const Vec t0 = b.v[b.Input(kTexcoord, 0)];
                const Vec t2 = Texel(2, t0);
                const float fog = b.v[b.Input(kFog, 0)][0];
                bool ok = a.killed == b.killed;
                for (int c = 0; ok && !a.killed && c < 3; ++c)
                    ok = Near(b.oc[0][c], a.oc[0][c] + fog * t2[c] * t2[3]);
                ok = ok && (a.killed || Near(b.oc[0][3], a.oc[0][3]));
                if (!ok && shown++ < 8)
                    std::printf("  added layer permutation %u trial %u: client (%g %g %g %g) ours (%g %g %g %g)\n", k, trial, a.oc[0][0],
                                a.oc[0][1], a.oc[0][2], a.oc[0][3], b.oc[0][0], b.oc[0][1], b.oc[0][2], b.oc[0][3]);
                differing += !ok;
            }
        Check(differing == 0, "Combiners_Opaque_Mod2xNA_Alpha_Add: the client's Opaque_Mod2xNA_Alpha plus t2.rgb * t2.a before the fog, in all 16 permutations");
    }
}

namespace
{
    /// The client's model vertex programs of shadow 1 and 2 write the view position (the bone rows times the position)
    /// at the texture coordinate set after their own sets: TEXCOORD1 after one, TEXCOORD2 after two (the depth fade's
    /// twins draw these permutations, render/DepthFadeRule.hpp ViewPermutation; its pixel programs read it there).
    void ViewPositions(const std::string& stock)
    {
        if (stock.empty())
            return;
        const struct
        {
            const char* name;
            uint32_t sets;
        } families[] = {{"Diffuse_T1", 1},    {"Diffuse_T2", 1},     {"Diffuse_Env", 1},    {"Diffuse_T1_T2", 2},
                        {"Diffuse_T1_Env", 2}, {"Diffuse_Env_T2", 2}, {"Diffuse_Env_Env", 2}};
        for (const auto& family : families) {
            const Container theirs = Read(stock + "/vertex/vs_3_0/" + family.name + ".bls");
            Check(theirs.programs.size() == 90, std::string(family.name) + ": the client's 90 permutations read");
            if (theirs.programs.size() != 90)
                continue;
            uint32_t wrong = 0, checked = 0, missing = 0;
            for (uint32_t k = 30; k < 90; ++k) {
                if ((k / 2 / 5) % 3 != 0)
                    continue;   // no bone influences: the rows are c31..c33
                Machine m(theirs.programs[k].code);
                Feed(m, Random{k + 11});
                Constants(m, Random{k + 23});
                if (!m.Run()) {
                    ++wrong;
                    continue;
                }
                const int position = m.Input(kPosition, 0), out = m.Output(kTexcoord, family.sets);
                if (position < 0 || out < 0) {
                    ++missing;
                    continue;
                }
                const Vec& p = m.v[position];
                for (int axis = 0; axis < 3; ++axis) {
                    const Vec& row = m.c[31 + axis];
                    const float expected = row[0] * p[0] + row[1] * p[1] + row[2] * p[2] + row[3] * p[3];
                    wrong += !Near(m.o[out][axis], expected);
                }
                ++checked;
            }
            Check(checked > 0 && wrong == 0 && missing == 0,
                  std::string(family.name) + ": shadow permutations write the view position at TEXCOORD" + std::to_string(family.sets));
        }
    }

    /// One pixel's inputs, every (usage, index) drawn whether the program declares it or not: two programs that declare
    /// different inputs get the same values for those they share.
    void FeedPixelAll(Machine& m, Random rng)
    {
        for (uint32_t usage : {kColor, kTexcoord, kFog})
            for (uint32_t index = 0; index < 8; ++index) {
                Vec v{rng.Range(-1.2f, 1.2f), rng.Range(-1.2f, 1.2f), rng.Range(0, 1), rng.Range(-1.2f, 1.2f)};
                if (usage == kColor)
                    v = {rng.Unit(), rng.Unit(), rng.Unit(), rng.Unit()};
                else if (usage == kFog)
                    v = {rng.Unit(), 0, 0, 0};
                else if (index >= 1)
                    v[2] = rng.Range(0.5f, 20);   // a view depth in front of the eye
                const int reg = m.Input(usage, index);
                if (reg >= 0)
                    m.v[reg] = v;
            }
        for (uint32_t k = 0; k < 32; ++k)
            m.c[k] = {rng.Range(-0.05f, 0.05f), rng.Range(-0.05f, 0.05f), rng.Range(-1, 1), rng.Range(-1, 1)};
        m.c[2] = {rng.Unit(), rng.Unit(), rng.Unit(), rng.Range(0.0f, 0.9f)};
        m.c[3] = {rng.Range(-0.1f, 0.1f), rng.Range(-0.1f, 0.1f), rng.Range(-0.1f, 0.1f), rng.Range(-1, 1)};
        m.c[4] = {rng.Range(-1, 1), rng.Range(-1, 1), rng.Range(-1, 1), 0};
    }

    /// The depth fade's programs (WxlModelDepth_*, WxlModelDepthV2_*): with the world far behind, the plain combiner's
    /// colour, alpha and discard in all 16 permutations; near it, the alpha (and the colour toward its neutral value, by
    /// the row's shares) scaled by pow(saturate((scene - view) * scale), exponent), the scene's depth read at the pixel
    /// through the row (x / (raw - y), the window position times z, w) and the view depth at TEXCOORD<VIEW_AT>.
    void Depth(const std::string& ours)
    {
        struct Case
        {
            std::string depth, plain;
            uint32_t viewAt;
            std::string fade;   ///< the level cross-fade's program of the same combiner
        };
        std::vector<Case> cases;
        for (const char* name : kCombiners) {
            const bool two = std::strchr(name, '_') != nullptr;
            const std::string fadeName = std::string("WxlModelFade_") + name;
            cases.push_back({std::string("WxlModelDepth_") + name, std::string("WxlModelCombiner_") + name, two ? 2u : 1u, fadeName});
            if (!two)
                cases.push_back({std::string("WxlModelDepthV2_") + name, std::string("WxlModelCombiner_") + name, 2u, fadeName});
        }
        cases.push_back({"WxlModelDepth_Opaque_Mod2xNA_Alpha_Add", "Combiners_Opaque_Mod2xNA_Alpha_Add", 2u,
                         "WxlModelFade_Opaque_Mod2xNA_Alpha_Add"});
        cases.push_back({"WxlModelDepth_Mod_AddAlpha", "Combiners_Mod_AddAlpha", 2u, "WxlModelFade_Mod_AddAlpha"});
        cases.push_back({"WxlModelDepth_Opaque_Alpha", "Combiners_Opaque_Alpha", 2u, "WxlModelFade_Opaque_Alpha"});
        for (const Case& c : cases) {
            const Container depth = Read(ours + "/Pixel/ps_3_0/" + c.depth + ".bls");
            const Container plain = Read(ours + "/Pixel/ps_3_0/" + c.plain + ".bls");
            Check(depth.programs.size() == 16 && plain.programs.size() == 16, c.depth + " and " + c.plain + ": 16 permutations");
            if (depth.programs.size() != 16 || plain.programs.size() != 16)
                continue;
            const wxl_modern_m2::programs::embedded::Family* embedded = nullptr;
            for (const auto& f : wxl_modern_m2::programs::embedded::kFamilies)
                if (c.depth == f.name)
                    embedded = &f;
            bool same = embedded && embedded->count == 16 && !embedded->vertex;
            for (uint32_t k = 0; same && k < 16; ++k) {
                const auto& blob = wxl_modern_m2::programs::embedded::kBlobs[embedded->blobs[k]];
                same = blob.size == depth.programs[k].code.size() * 4 &&
                       std::memcmp(blob.code, depth.programs[k].code.data(), blob.size) == 0 && blob.samplers == depth.programs[k].samplers;
            }
            Check(same, c.depth + ": every embedded blob is its container's program");
            Check((depth.programs[0].samplers & (1u << 13)) != 0, c.depth + ": reads sampler 13");

            int far = 0, near = 0, failed = 0, shown = 0;
            for (uint32_t k = 0; k < 16; ++k)
                for (uint32_t trial = 0; trial < 12; ++trial)
                    for (int nearCase = 0; nearCase < 2; ++nearCase) {
                        Machine a(plain.programs[k].code), b(depth.programs[k].code);
                        FeedPixelAll(a, Random{k * 733u + trial + 5});
                        FeedPixelAll(b, Random{k * 733u + trial + 5});
                        const int viewReg = b.Input(kTexcoord, c.viewAt);
                        if (viewReg < 0) {
                            ++failed;
                            continue;
                        }
                        const float view = b.v[viewReg][2];
                        // The row: scene = 2 / (raw - 0.5); the pixel (13, 7) of a 64 x 32 texture.
                        const float gap = nearCase ? 0.3f + 0.05f * static_cast<float>(trial) : 5000.0f;
                        const float scene = view + gap;
                        const float raw = 2.0f / scene + 0.5f;
                        const float scale = 1.5f, exponent = nearCase ? 2.0f : 1.0f;
                        const float colourShare = (trial & 1) ? 1.0f : 0.0f, neutral = 0.5f;
                        b.c[16] = {2.0f, 0.5f, 1.0f / 64.0f, 1.0f / 32.0f};
                        b.c[17] = {scale, exponent, 1.0f, colourShare};
                        b.c[18] = {neutral, neutral, neutral, 0.0f};
                        b.vpos = {13.0f, 7.0f, 0, 0};
                        b.c[15] = {0.0f, 0.0f, 0.0f, 0.0f};   // outside a level cross-fade: every pixel kept
                        bool sampledRight = true;
                        a.sample = Texel;
                        b.sample = [&](uint32_t sampler, const Vec& at) -> Vec {
                            if (sampler != 13)
                                return Texel(sampler, at);
                            sampledRight = sampledRight && static_cast<int>(at[0] * 64.0f) == 13 && static_cast<int>(at[1] * 32.0f) == 7;
                            return {raw, raw, raw, 1.0f};
                        };
                        if (!a.Run() || !b.Run()) {
                            ++failed;
                            if (shown++ < 8)
                                std::printf("  %s permutation %u: %s / %s\n", c.depth.c_str(), k, a.error.c_str(), b.error.c_str());
                            continue;
                        }
                        const float keep = nearCase ? std::pow(std::fmin(std::fmax(gap * scale, 0.0f), 1.0f), exponent) : 1.0f;
                        const float colourKeep = 1.0f + (keep - 1.0f) * colourShare;
                        bool ok = a.killed == b.killed && sampledRight;
                        for (int ch = 0; ok && !a.killed && ch < 3; ++ch)
                            ok = Near(b.oc[0][ch], neutral + (a.oc[0][ch] - neutral) * colourKeep);
                        ok = ok && (a.killed || Near(b.oc[0][3], a.oc[0][3] * keep));
                        if (!ok && shown++ < 8)
                            std::printf("  %s permutation %u trial %u %s: plain (%g %g %g %g%s) depth (%g %g %g %g%s) keep %g\n", c.depth.c_str(), k,
                                        trial, nearCase ? "near" : "far", a.oc[0][0], a.oc[0][1], a.oc[0][2], a.oc[0][3], a.killed ? " killed" : "",
                                        b.oc[0][0], b.oc[0][1], b.oc[0][2], b.oc[0][3], b.killed ? " killed" : "", keep);
                        (nearCase ? near : far) += !ok;
                    }
            Check(far == 0 && failed == 0, c.depth + ": the plain combiner's colour, alpha and discard with the world far behind");
            Check(near == 0, c.depth + ": near the world, the alpha and colour scaled by the fade, the depth read at the pixel");

            // In a level cross-fade (its row at c15, lod/Draw.cpp): the pixels the cross-fade's program keeps, the world far.
            const Container fadeC = Read(ours + "/Pixel/ps_3_0/" + c.fade + ".bls");
            Check(fadeC.programs.size() == 16, c.fade + ": 16 permutations");
            if (fadeC.programs.size() != 16)
                continue;
            int crossWrong = 0;
            for (uint32_t k = 0; k < 16; ++k)
                for (uint32_t y = 0; y < 4; ++y)
                    for (uint32_t x = 0; x < 4; ++x)
                        for (float mix : {0.25f, 0.5f, 0.75f}) {
                            Machine a(fadeC.programs[k].code), b(depth.programs[k].code);
                            FeedPixelAll(a, Random{k * 59u + y * 4u + x + 1});
                            FeedPixelAll(b, Random{k * 59u + y * 4u + x + 1});
                            const fade::Row row = fade::RowOf(fade::Role::kEnter, mix, false);
                            a.c[15] = b.c[15] = {row.x, row.y, row.z, row.w};
                            b.c[16] = {2.0f, 0.5f, 1.0f / 64.0f, 1.0f / 32.0f};
                            b.c[17] = {1.0f, 1.0f, 1.0f, 0.0f};
                            b.c[18] = {0.5f, 0.5f, 0.5f, 0.0f};
                            a.vpos = b.vpos = {static_cast<float>(x), static_cast<float>(y), 0, 0};
                            a.sample = Texel;
                            b.sample = [](uint32_t sampler, const Vec& at) -> Vec {
                                if (sampler != 13)
                                    return Texel(sampler, at);
                                return {0.5001f, 0.5001f, 0.5001f, 1.0f};   // 20 000 yards: the world far behind
                            };
                            if (!a.Run() || !b.Run()) {
                                ++crossWrong;
                                continue;
                            }
                            bool ok = a.killed == b.killed;
                            for (int ch = 0; ok && !a.killed && ch < 4; ++ch)
                                ok = Near(a.oc[0][ch], b.oc[0][ch]);
                            crossWrong += !ok;
                        }
            Check(crossWrong == 0, c.depth + ": in a level cross-fade, the pixels and colours of " + c.fade);
        }
    }
}

namespace
{
    /// A family of ours embedded byte for byte as its container holds it.
    bool Embedded(const Container& mine, const char* name, bool vertex)
    {
        const wxl_modern_m2::programs::embedded::Family* embedded = nullptr;
        for (const auto& f : wxl_modern_m2::programs::embedded::kFamilies)
            if (std::string(f.name) == name)
                embedded = &f;
        bool same = embedded && embedded->count == mine.programs.size() && embedded->vertex == vertex;
        for (uint32_t k = 0; same && k < mine.programs.size(); ++k) {
            const auto& blob = wxl_modern_m2::programs::embedded::kBlobs[embedded->blobs[k]];
            same = blob.size == mine.programs[k].code.size() * 4 && std::memcmp(blob.code, mine.programs[k].code.data(), blob.size) == 0 &&
                   blob.samplers == mine.programs[k].samplers;
        }
        return same;
    }

    /// Retail's VS_Diffuse_T1_T1 (WxlModelDiffuse_T1_T1, ours, effect 6): the client's Diffuse_T1_T2 given the vertex's
    /// first coordinate set as its second, in all 90 permutations (both sets through their own matrix), no edge fade.
    void FirstSetTwice(const std::string& ours, const std::string& stock)
    {
        const Container mine = Read(ours + "/Vertex/vs_3_0/WxlModelDiffuse_T1_T1.bls");
        Check(mine.error.empty() && mine.programs.size() == 90, "WxlModelDiffuse_T1_T1: 90 permutations in the container");
        if (mine.programs.size() != 90)
            return;
        Check(Embedded(mine, "WxlModelDiffuse_T1_T1", true), "WxlModelDiffuse_T1_T1: every embedded blob is its container's program");
        bool one = true;
        for (const auto& p : mine.programs) {
            Machine m(p.code);
            one = one && m.Input(kTexcoord, 0) >= 0 && m.Input(kTexcoord, 1) < 0;
        }
        Check(one, "WxlModelDiffuse_T1_T1: every permutation reads the vertex's first coordinate set alone");
        if (stock.empty())
            return;
        const Container theirs = Read(stock + "/vertex/vs_3_0/Diffuse_T1_T2.bls");
        Check(theirs.programs.size() == 90, "Diffuse_T1_T2: the client's 90 permutations read");
        if (theirs.programs.size() != 90)
            return;
        int differing = 0, shown = 0;
        for (uint32_t k = 0; k < 90; ++k)
            for (uint32_t trial = 0; trial < 6; ++trial) {
                Machine a(theirs.programs[k].code), b(mine.programs[k].code);
                Feed(a, Random{k * 37 + trial + 1});
                Feed(b, Random{k * 37 + trial + 1});
                for (uint32_t usage : {kPosition, kBlendWeight, kBlendIndices, kNormal})
                    if (a.Input(usage, 0) >= 0 && b.Input(usage, 0) >= 0)
                        a.v[a.Input(usage, 0)] = b.v[b.Input(usage, 0)];
                a.v[a.Input(kTexcoord, 0)] = b.v[b.Input(kTexcoord, 0)];
                a.v[a.Input(kTexcoord, 1)] = b.v[b.Input(kTexcoord, 0)];
                Constants(a, Random{k * 19 + trial + 5});
                Constants(b, Random{k * 19 + trial + 5});
                b.c[240] = {0.2f, 2.0f, 1.3f, 1.0f}; // an edge fade's row left on: ours has none
                if (!a.Run() || !b.Run()) {
                    ++differing;
                    continue;
                }
                bool ok = true;
                for (uint32_t usage : {kPosition, kColor, kTexcoord, kFog})
                    for (uint32_t index = 0; index < 8; ++index) {
                        const int ra = a.Output(usage, index), rb = b.Output(usage, index);
                        if ((ra < 0) != (rb < 0)) {
                            ok = false;
                            continue;
                        }
                        if (ra < 0)
                            continue;
                        for (int c = 0; c < 4; ++c)
                            if (!Near(a.o[ra][c], b.o[rb][c]) && (a.o[ra][c] != 0.0f || usage == kPosition || usage == kColor))
                                ok = false;
                    }
                if (!ok && shown++ < 20)
                    std::printf("  WxlModelDiffuse_T1_T1 permutation %u trial %u differs\n", k, trial);
                differing += !ok;
            }
        Check(differing == 0, "WxlModelDiffuse_T1_T1: the client's Diffuse_T1_T2 with the first set as the second, in all 90 permutations");
    }

    /// Retail's Combiners_Mod_AddAlpha (ours, effects 4 and 6; 12.1.7 combiners_uber_2_2 case 16): against the client's
    /// Combiners_Mod (t0 * v, alpha t0.a * a) in all 16 permutations, given the same pixel: the same discard and alpha,
    /// the colour the client's plus fog * t1.rgb * t1.a * v (v the lit, shadowed vertex colour, taken back from the
    /// client's colour). Its fade copy embedded.
    void AddAlpha(const std::string& ours, const std::string& stock)
    {
        const Container mine = Read(ours + "/Pixel/ps_3_0/Combiners_Mod_AddAlpha.bls");
        const Container fadeC = Read(ours + "/Pixel/ps_3_0/WxlModelFade_Mod_AddAlpha.bls");
        Check(mine.programs.size() == 16 && fadeC.programs.size() == 16, "Combiners_Mod_AddAlpha and its fade copy: 16 permutations");
        if (mine.programs.size() != 16 || fadeC.programs.size() != 16)
            return;
        Check(Embedded(mine, "Combiners_Mod_AddAlpha", false) && Embedded(fadeC, "WxlModelFade_Mod_AddAlpha", false),
              "Combiners_Mod_AddAlpha and WxlModelFade_Mod_AddAlpha: embedded by those names, byte for byte");
        bool samplers = true;
        for (const auto& p : mine.programs)
            samplers = samplers && (p.samplers & 3) == 3;
        Check(samplers, "Combiners_Mod_AddAlpha: every permutation reads samplers 0 and 1");
        if (stock.empty())
            return;
        const Container theirs = Read(stock + "/pixel/ps_3_0/Combiners_Mod.bls");
        Check(theirs.programs.size() == 16, "Combiners_Mod: the client's 16 permutations read");
        if (theirs.programs.size() != 16)
            return;
        int differing = 0, shown = 0, compared = 0;
        for (uint32_t k = 0; k < 16; ++k)
            for (uint32_t trial = 0; trial < 40; ++trial) {
                Machine a(theirs.programs[k].code), b(mine.programs[k].code);
                FeedPixel(a, Random{k * 421u + trial + 13});
                FeedPixel(b, Random{k * 421u + trial + 29});
                // The same pixel for both: ours reads its second coordinates at TEXCOORD1, the client's one-texture
                // program its view position, normal and shadow coordinates from there; ours from TEXCOORD2 on.
                for (uint32_t c = 0; c < 256; ++c)
                    b.c[c] = a.c[c];
                b.v[b.Input(kColor, 0)] = a.v[a.Input(kColor, 0)];
                b.v[b.Input(kTexcoord, 0)] = a.v[a.Input(kTexcoord, 0)];
                b.v[b.Input(kFog, 0)] = a.v[a.Input(kFog, 0)];
                for (uint32_t index = 1; index < 7; ++index)
                    if (a.Input(kTexcoord, index) >= 0 && b.Input(kTexcoord, index + 1) >= 0)
                        b.v[b.Input(kTexcoord, index + 1)] = a.v[a.Input(kTexcoord, index)];
                if (!a.Run() || !b.Run()) {
                    ++differing;
                    continue;
                }
                const Vec at0 = a.v[a.Input(kTexcoord, 0)], at1 = b.v[b.Input(kTexcoord, 1)];
                const Vec t0 = Texel(0, at0), t1 = Texel(1, at1);
                const float fog = a.v[a.Input(kFog, 0)][0];
                bool ok = a.killed == b.killed && (a.killed || Near(b.oc[0][3], a.oc[0][3]));
                if (ok && !a.killed && fog > 0.1f) {
                    for (int c = 0; ok && c < 3; ++c) {
                        if (t0[c] < 0.1f)
                            continue;
                        // The client's colour is fog * (t0 * v - F) + F: v taken back from it.
                        const float F = a.c[2][c];
                        const float lit = ((a.oc[0][c] - F) / fog + F) / t0[c];
                        ok = Near(b.oc[0][c], a.oc[0][c] + fog * t1[c] * t1[3] * lit);
                        ++compared;
                    }
                }
                if (!ok && shown++ < 8)
                    std::printf("  Mod_AddAlpha permutation %u trial %u: client (%g %g %g %g%s) ours (%g %g %g %g%s)\n", k, trial, a.oc[0][0],
                                a.oc[0][1], a.oc[0][2], a.oc[0][3], a.killed ? " killed" : "", b.oc[0][0], b.oc[0][1], b.oc[0][2],
                                b.oc[0][3], b.killed ? " killed" : "");
                differing += !ok;
            }
        Check(differing == 0 && compared > 500,
              "Combiners_Mod_AddAlpha: the client's Combiners_Mod plus t1.rgb * t1.a under the same light before the fog, the same alpha and "
              "discard, in all 16 permutations (" + std::to_string(compared) + " colours compared)");
    }
}

namespace
{
    /// Retail's Combiners_Opaque_Alpha (ours, effect 23; 12.1.7 combiners_uber_2_2 case 29): against the
    /// client's Combiners_Opaque (t0 * v, alpha a) in all 16 permutations, given the same pixel: the same discard and
    /// alpha, the colour fog * (lerp(t0, t1, t1.a) * v - F) + F (v the lit, shadowed vertex colour, taken back from the
    /// client's colour). Its fade copy embedded.
    void OpaqueAlpha(const std::string& ours, const std::string& stock)
    {
        const Container mine = Read(ours + "/Pixel/ps_3_0/Combiners_Opaque_Alpha.bls");
        const Container fadeC = Read(ours + "/Pixel/ps_3_0/WxlModelFade_Opaque_Alpha.bls");
        Check(mine.programs.size() == 16 && fadeC.programs.size() == 16, "Combiners_Opaque_Alpha and its fade copy: 16 permutations");
        if (mine.programs.size() != 16 || fadeC.programs.size() != 16)
            return;
        Check(Embedded(mine, "Combiners_Opaque_Alpha", false) && Embedded(fadeC, "WxlModelFade_Opaque_Alpha", false),
              "Combiners_Opaque_Alpha and WxlModelFade_Opaque_Alpha: embedded by those names, byte for byte");
        bool samplers = true;
        for (const auto& p : mine.programs)
            samplers = samplers && (p.samplers & 3) == 3;
        Check(samplers, "Combiners_Opaque_Alpha: every permutation reads samplers 0 and 1");
        if (stock.empty())
            return;
        const Container theirs = Read(stock + "/pixel/ps_3_0/Combiners_Opaque.bls");
        Check(theirs.programs.size() == 16, "Combiners_Opaque: the client's 16 permutations read");
        if (theirs.programs.size() != 16)
            return;
        int differing = 0, shown = 0, compared = 0;
        for (uint32_t k = 0; k < 16; ++k)
            for (uint32_t trial = 0; trial < 40; ++trial) {
                Machine a(theirs.programs[k].code), b(mine.programs[k].code);
                FeedPixel(a, Random{k * 421u + trial + 17});
                FeedPixel(b, Random{k * 421u + trial + 31});
                for (uint32_t c = 0; c < 256; ++c)
                    b.c[c] = a.c[c];
                b.v[b.Input(kColor, 0)] = a.v[a.Input(kColor, 0)];
                b.v[b.Input(kTexcoord, 0)] = a.v[a.Input(kTexcoord, 0)];
                b.v[b.Input(kFog, 0)] = a.v[a.Input(kFog, 0)];
                for (uint32_t index = 1; index < 7; ++index)
                    if (a.Input(kTexcoord, index) >= 0 && b.Input(kTexcoord, index + 1) >= 0)
                        b.v[b.Input(kTexcoord, index + 1)] = a.v[a.Input(kTexcoord, index)];
                if (!a.Run() || !b.Run()) {
                    ++differing;
                    continue;
                }
                const Vec at0 = a.v[a.Input(kTexcoord, 0)], at1 = b.v[b.Input(kTexcoord, 1)];
                const Vec t0 = Texel(0, at0), t1 = Texel(1, at1);
                const float fog = a.v[a.Input(kFog, 0)][0];
                bool ok = a.killed == b.killed && (a.killed || Near(b.oc[0][3], a.oc[0][3]));
                if (ok && !a.killed && fog > 0.1f) {
                    for (int c = 0; ok && c < 3; ++c) {
                        if (t0[c] < 0.1f)
                            continue;
                        const float F = a.c[2][c];
                        const float lit = ((a.oc[0][c] - F) / fog + F) / t0[c];
                        const float mixed = t0[c] + (t1[c] - t0[c]) * t1[3];
                        ok = Near(b.oc[0][c], fog * (mixed * lit - F) + F);
                        ++compared;
                    }
                }
                if (!ok && shown++ < 8)
                    std::printf("  Opaque_Alpha permutation %u trial %u: client (%g %g %g %g%s) ours (%g %g %g %g%s)\n", k, trial, a.oc[0][0],
                                a.oc[0][1], a.oc[0][2], a.oc[0][3], a.killed ? " killed" : "", b.oc[0][0], b.oc[0][1], b.oc[0][2],
                                b.oc[0][3], b.killed ? " killed" : "");
                differing += !ok;
            }
        Check(differing == 0 && compared > 500,
              "Combiners_Opaque_Alpha: lerp(t0, t1, t1.a) under the client's Combiners_Opaque light and fog, the same alpha and discard, "
              "in all 16 permutations (" + std::to_string(compared) + " colours compared)");
    }
}

int main(int argc, char** argv)
{
    if (argc < 2) {
        std::fprintf(stderr, "usage: wxl-modern-m2-programs <our Shaders folder> [<the client's Shaders folder>]\n");
        return 2;
    }
    const std::string stock = argc > 2 ? argv[2] : "";
    Families(argv[1], stock);
    Fade(argv[1]);
    Combiners(argv[1], stock);
    Particles(argv[1], stock);
    AddedLayer(argv[1], stock);
    ViewPositions(stock);
    Depth(argv[1]);
    FirstSetTwice(argv[1], stock);
    AddAlpha(argv[1], stock);
    OpaqueAlpha(argv[1], stock);
    std::printf("%d checks, %d failures\n", g_checks, g_failures);
    return g_failures ? 1 : (stock.empty() ? 77 : 0);
}
