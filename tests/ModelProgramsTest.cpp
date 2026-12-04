// SPDX-License-Identifier: GPL-3.0-or-later
// The model programs: the family table, the compiled code's form and the cache on disk; then every family and
// permutation compiled from programs/*.hlsl as the extension compiles them (render/ProgramBuild.hpp) is a whole program
// whose sampler mask is its declarations, runs, and (given the client's own programs) gives the client's outputs
// wherever its edge fade is off and the edge fade's alpha where it is on; the level cross-fade's pixel programs are the
// client's combiners, colour, alpha and discard, in all 16 permutations, and keep the pixels the fade's rule gives their
// level.
//
//   wxl-modern-m2-programs [<the client's Shaders folder>]   (77: no shader compiler, or no client programs given)

#include "ProgramMachine.hpp"

#include "render/Combiner.hpp"
#include "render/DepthFadeRule.hpp"
#include "render/DrawTag.hpp"
#include "render/ProgramBuild.hpp"
#include "render/ProgramCache.hpp"
#include "render/ProgramCode.hpp"
#include "render/ProgramFamilies.hpp"
#include "lod/Fade.hpp"
#include "lod/FadeAlpha.hpp"

#include "wxl/d3d9/Programs.hpp"

#include <cmath>
#include <cstring>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <set>
#include <string>
#include <system_error>
#include <vector>

using namespace programs;
namespace mp = wxl_modern_m2::programs;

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

    /// Every family compiled (the tests' families too), made by Compiled().
    mp::Library g_library;

    /// A family of ours as compiled: each permutation's sampler mask and code, as the client's container holds them.
    Container Ours(const std::string& name)
    {
        Container c;
        const uint32_t index = mp::FamilyOf(name.c_str(), true);
        if (!g_library.Ready(index)) {
            c.error = "not compiled";
            return c;
        }
        for (uint32_t blob : g_library.blobOf[index]) {
            const mp::Blob& code = g_library.blobs[blob];
            Container::Program p;
            p.samplers = code.samplers;
            p.code.resize(code.code.size() / 4);
            std::memcpy(p.code.data(), code.code.data(), p.code.size() * 4);
            c.programs.push_back(std::move(p));
        }
        return c;
    }

    /// Every program of a family whole (its kind's version token, an end token last), its sampler mask (which the device
    /// is given) the samplers it declares.
    bool Whole(const Container& c, bool vertex)
    {
        bool whole = !c.programs.empty();
        for (const auto& p : c.programs) {
            Machine m(p.code);
            uint32_t declared = 0;
            for (const auto& sampler : m.Samplers())
                declared |= 1u << sampler.first;
            whole = whole && m.Valid() && m.Pixel() != vertex && !p.code.empty() && p.code.back() == 0x0000FFFFu && p.samplers == declared;
        }
        return whole;
    }

    /// A family the extension makes by that name (render/ProgramFamilies.hpp, not one of the tests').
    bool Named(const char* name) { return mp::FamilyOf(name) < mp::FamilyCount() && mp::FamilyAt(mp::FamilyOf(name)).use == mp::Use::Model; }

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

    void Families(const std::string& stock)
    {
        for (const Family& family : kFamilies) {
            const Container mine = Ours(family.ours);
            Check(mine.error.empty() && mine.programs.size() == 90, std::string(family.ours) + ": 90 permutations compiled");
            if (mine.programs.size() != 90)
                continue;

            Check(Whole(mine, true), std::string(family.ours) + ": every permutation a whole vs_3_0 program, its sampler mask its declarations");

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
    void Fade()
    {
        const Container mine = Ours("WxlModelEdgeFade_T1");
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

    /// Our combiners without the fade give the client's colour, alpha and discard in all 16 permutations; the fade
    /// programs are whole and keep the pixels the fade's rule gives their level.
    void Combiners(const std::string& stock)
    {
        for (const char* name : kCombiners) {
            const std::string fadeName = std::string("WxlModelFade_") + name, plainName = std::string("WxlModelCombiner_") + name;
            const Container fadeC = Ours(fadeName);
            const Container plain = Ours(plainName);
            Check(fadeC.programs.size() == 16 && plain.programs.size() == 16, fadeName + " and its plain copy: 16 permutations");
            if (fadeC.programs.size() != 16 || plain.programs.size() != 16)
                continue;
            Check(Named(fadeName.c_str()) && Whole(fadeC, false) && Whole(plain, false),
                  fadeName + ": a family of the extension, every permutation (and its plain copy's) a whole ps_3_0 program");

            // Found from the client's program keys: CGxDevice::ShaderCreate keys each permutation "<name>:<n>".
            bool found = true;
            for (uint32_t k = 0; k < 16; ++k) {
                char family[wxl_modern_m2::render::combiner::kCombinerNameSize];
                const std::string key = std::string("Combiners_") + name + ":" + std::to_string(k);
                found = found && wxl_modern_m2::render::combiner::FamilyOf(key.c_str(), family) && std::string("WxlModelFade_") + (family + 10) == fadeName;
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
                                    const wxl_modern_m2::render::drawtag::Role r = role ? wxl_modern_m2::render::drawtag::Role::kLeave : wxl_modern_m2::render::drawtag::Role::kEnter;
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
                                wrong += kept[0] != fade::KeepAlpha(wxl_modern_m2::render::drawtag::Role::kEnter, mix, t, mirrored, alpha) ||
                                         kept[1] != fade::KeepAlpha(wxl_modern_m2::render::drawtag::Role::kLeave, mix, t, mirrored, alpha);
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

#include "ModelProgramsBuild.inl"
#include "ModelProgramsEffects.inl"

int main(int argc, char** argv)
{
    const std::string stock = argc > 1 ? argv[1] : "";
    Table();
    Code();
    Cache();
    if (!wxl::d3d9::CompilerAvailable()) {
        std::printf("no shader compiler (d3dcompiler_47.dll): the compiled programs are skipped\n%d checks, %d failures\n", g_checks,
                    g_failures);
        return g_failures ? 1 : 77;
    }
    if (Compiled()) {
        Families(stock);
        Fade();
        Combiners(stock);
        Particles(stock);
        AddedLayer(stock);
        ViewPositions(stock);
        Depth();
        FirstSetTwice(stock);
        AddAlpha(stock);
        OpaqueAlpha(stock);
    }
    std::printf("%d checks, %d failures\n", g_checks, g_failures);
    return g_failures ? 1 : (stock.empty() ? 77 : 0);
}
