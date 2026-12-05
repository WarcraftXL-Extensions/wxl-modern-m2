// SPDX-License-Identifier: GPL-3.0-or-later
// The model programs test's level cross-fade: the client's combiners, our combiners without the fade held to the
// client's colour, alpha and discard in all 16 permutations, and the fade programs keeping the pixels of their level.

#pragma once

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
