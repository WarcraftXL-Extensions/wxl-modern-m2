// SPDX-License-Identifier: GPL-3.0-or-later
// The model programs test's retail effects: the added layer, the view positions, the depth fade, the first set used twice, the added alpha and the opaque alpha.

#pragma once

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
                            const fade::Row row = fade::RowOf(wxl_modern_m2::render::drawtag::Role::kEnter, mix, false);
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
