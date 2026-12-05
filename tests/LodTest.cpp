// SPDX-License-Identifier: GPL-3.0-or-later
// Model levels of detail, device-free: the level rule (starts by distance and radius, the way up at once and down past
// the hysteresis band, the nearest ready level, corrected thresholds), the cross-fade rule and the level shown over made-up
// walks, the batches' tag, and LDV1 and distance skins read from made-up chunks and files (the level count, the particle
// mask, a distance skin held to its profile). The level blend itself (wxl/lod/Blend.hpp) is the SDK's and tested there.

#include "Check.hpp"

#include "format/Lod.hpp"
#include "lod/Fade.hpp"
#include "lod/FadeAlpha.hpp"
#include "lod/FadeSource.hpp"
#include "lod/Select.hpp"
#include "lod/Track.hpp"
#include "render/Combiner.hpp"
#include "render/DrawTag.hpp"
#include "render/Twin.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

namespace
{
    using namespace wxl_modern_m2;
    using namespace wxl_modern_m2::lod;
    using namespace wxl_modern_m2::render::combiner;
    using namespace wxl_modern_m2::render::drawtag;
    using ::wxl::m2::drawtag::LevelIndex;
    using ::wxl::m2::drawtag::LevelOfIndex;
    using namespace wxl_modern_m2::render::fadetwin;

    void Starts()
    {
        const Thresholds t;
        CHECK(Start(t, 1, 1.0f) == 40.0f && Start(t, 2, 1.0f) == 80.0f && Start(t, 3, 1.0f) == 140.0f);   // the yards
        CHECK(Start(t, 1, 4.0f) == 60.0f && Start(t, 2, 4.0f) == 120.0f && Start(t, 3, 4.0f) == 200.0f);  // the radii
        CHECK(Start(t, 1, 4.0f, 2.0f) == 120.0f);                                                          // the LDV1 scale
        CHECK(Start(t, 1, 4.0f, 0.0f) == 60.0f);                                                           // no scale: 1
        Thresholds fog = t;   // the fog's rule: shares of where the fog starts, the radii's term kept, none past the fog
        fog.fog = 490.0f, fog.view[0] = 0.08f, fog.view[1] = 0.16f, fog.view[2] = 0.29f;
        CHECK(std::fabs(Start(fog, 1, 1.0f) - 39.2f) < 0.01f && std::fabs(Start(fog, 3, 1.0f) - 142.1f) < 0.01f);
        CHECK(Start(fog, 1, 4.0f) == 60.0f && Start(fog, 3, 4.0f) == 200.0f && Start(fog, 3, 20.0f) == 490.0f);
    }

    void Levels()
    {
        const Thresholds t;
        CHECK(Select(t, 30.0f, 1.0f, 4, 0) == 0 && Select(t, 41.0f, 1.0f, 4, 0) == 1 && Select(t, 81.0f, 1.0f, 4, 0) == 2 &&
              Select(t, 141.0f, 1.0f, 4, 0) == 3);
        CHECK(Select(t, 500.0f, 1.0f, 3, 0) == 2 && Select(t, 500.0f, 1.0f, 1, 0) == 0);   // no level past the model's
        CHECK(Select(t, 150.0f, 1.0f, 4, 0) == 3);                                          // up several levels at once
        // Down: level 2 (start 80) kept down to 0.85 x 80 = 68.
        CHECK(Select(t, 70.0f, 1.0f, 4, 2) == 2 && Select(t, 67.0f, 1.0f, 4, 2) == 1);
        CHECK(Select(t, 35.0f, 1.0f, 4, 1) == 1 && Select(t, 33.0f, 1.0f, 4, 1) == 0);      // level 1 kept down to 34
        CHECK(Select(t, 50.0f, 4.0f, 4, 0) == 0 && Select(t, 61.0f, 4.0f, 4, 0) == 1);      // a bigger model starts later
        // The band: chosen `lead` yards earlier on the way out, the way back unchanged.
        Thresholds lead = t;
        lead.lead = 3.0f;   // the default band: inside the hysteresis' 6 yards at level 1's 40, so a level holds once chosen
        CHECK(Select(lead, 38.0f, 1.0f, 4, 0) == 1 && Select(lead, 36.0f, 1.0f, 4, 0) == 0);
        CHECK(Select(lead, 35.0f, 1.0f, 4, 1) == 1 && Select(lead, 33.0f, 1.0f, 4, 1) == 0);
    }

    void Ready()
    {
        CHECK(Available(0, 0) == 0 && Available(3, 0b1111) == 3);
        CHECK(Available(3, 0b0011) == 1 && Available(2, 0b0101) == 2 && Available(2, 0b1001) == 0);
        Thresholds t;
        t.minimum[1] = 10.0f, t.factor[2] = -1.0f, t.hysteresis = 2.0f;
        CHECK(!Sanitize(t) && t.minimum[1] == t.minimum[0] && t.factor[2] == t.factor[1] && t.hysteresis == 1.0f);
        Thresholds same;
        CHECK(Sanitize(same));
    }

    void FadeRule()
    {
        // Every pixel of a 4x4 block kept by exactly one of the two draws, at every mix, mirrored or not; the entering
        // level's share follows the mix.
        for (bool mirrored : {false, true})
            for (float mix : {0.0f, 0.1f, 0.5f, 0.77f, 1.0f}) {
                uint32_t enter = 0;
                for (uint32_t y = 0; y < 4; ++y)
                    for (uint32_t x = 0; x < 4; ++x) {
                        const float th = fade::Bayer(x, y);
                        const bool a = fade::Keep(render::drawtag::Role::kEnter, mix, th, mirrored), b = fade::Keep(render::drawtag::Role::kLeave, mix, th, mirrored);
                        CHECK(a != b);
                        enter += a;
                        // The row the programs read keeps the same pixels.
                        const fade::Row ra = fade::RowOf(render::drawtag::Role::kEnter, mix, mirrored), rb = fade::RowOf(render::drawtag::Role::kLeave, mix, mirrored);
                        CHECK((ra.x * th + ra.y >= 0.0f) == a && (rb.x * th + rb.y >= 0.0f) == b);
                    }
                CHECK(std::fabs(enter / 16.0f - mix) <= 1.0f / 16.0f + 1e-6f);
            }
        CHECK(!fade::Draws(render::drawtag::Role::kEnter, 0.0f) && fade::Draws(render::drawtag::Role::kLeave, 0.0f) && !fade::Draws(render::drawtag::Role::kLeave, 1.0f));
        CHECK(fade::Advance(0.0f, 0.3f, 0.6f) == 0.5f && fade::Advance(0.9f, 1.0f, 0.6f) == 1.0f && fade::Advance(0.2f, 0.1f, 0.0f) == 1.0f);
    }

    void Tags()
    {
        CHECK(Tag(0, render::drawtag::Role::kNone, 1.0f, false) == 0 && !Untag(0).lod && !Untag(7).lod);   // untouched, a combined batch's key
        for (uint32_t level : {0u, 1u, 3u})
            for (render::drawtag::Role role : {render::drawtag::Role::kNone, render::drawtag::Role::kEnter, render::drawtag::Role::kLeave})
                for (bool mirrored : {false, true})
                    for (float mix : {0.0f, 0.3f, 1.0f}) {
                        const uint32_t tag = Tag(level, role, mix, mirrored);
                        if (!level && role == render::drawtag::Role::kNone)
                            continue;
                        const Tagged u = Untag(tag);
                        CHECK(u.lod && u.level == level && u.role == role && u.mirrored == mirrored && std::fabs(u.mix - mix) < 1.0f / 4000.0f &&
                              u.alpha == 1.0f);
                        for (float alpha : {0.0f, 0.37f, 0.99f}) {
                            const Tagged v = Untag(Tag(level, role, mix, mirrored, alpha));
                            CHECK(v.lod && v.level == level && v.role == role && v.mirrored == mirrored &&
                                  std::fabs(v.mix - mix) < 1.0f / 4000.0f && std::fabs(v.alpha - alpha) <= 0.5f / 63.0f + 1e-6f);
                        }
                    }
        // A model fading by its alpha in a cross-fade: the two levels keep disjoint pixels, a share alpha of them in all, and
        // each draw's row (x t + y >= 0 and z t + w >= 0) says the same as KeepAlpha; at alpha 1 it is RowOf's rule.
        for (bool mirrored : {false, true})
            for (float alpha : {0.25f, 0.5f, 0.736f, 1.0f})
                for (float mix : {0.0f, 0.3f, 0.5f, 1.0f}) {
                    uint32_t kept = 0;
                    for (uint32_t k = 0; k < 16; ++k) {
                        const float t = (static_cast<float>(k) + 0.5f) / 16.0f;
                        const bool e = fade::KeepAlpha(render::drawtag::Role::kEnter, mix, t, mirrored, alpha);
                        const bool l = fade::KeepAlpha(render::drawtag::Role::kLeave, mix, t, mirrored, alpha);
                        CHECK(!(e && l));
                        kept += e || l;
                        CHECK((e || l) == fade::KeepAlpha(render::drawtag::Role::kNone, mix, t, mirrored, alpha));
                        for (render::drawtag::Role role : {render::drawtag::Role::kEnter, render::drawtag::Role::kLeave, render::drawtag::Role::kNone}) {
                            const fade::Row r = fade::RowOfAlpha(role, mix, mirrored, alpha);
                            const bool byRow = r.x * t + r.y >= 0.0f && r.z * t + r.w >= 0.0f;
                            CHECK(byRow == fade::KeepAlpha(role, mix, t, mirrored, alpha));
                        }
                        if (alpha == 1.0f)
                            CHECK(e == fade::Keep(render::drawtag::Role::kEnter, mix, t, mirrored) && l == fade::Keep(render::drawtag::Role::kLeave, mix, t, mirrored));
                    }
                    CHECK(std::fabs(static_cast<float>(kept) / 16.0f - alpha) <= 1.0f / 16.0f);
                }
    }

    void Families()
    {
        // A program's key is "<family>:<permutation>" (CGxDevice::ShaderCreate, Wow.exe 0x006897C0).
        char f[kCombinerNameSize];
        CHECK(FamilyOf("Combiners_Opaque:0", f) && std::strcmp(f, "Combiners_Opaque") == 0);
        CHECK(FamilyOf("Combiners_Mod_Mod2x:15", f) && std::strcmp(f, "Combiners_Mod_Mod2x") == 0);
        CHECK(FamilyOf("Shaders\\Pixel\\Combiners_Add:3", f) && std::strcmp(f, "Combiners_Add") == 0);
        CHECK(FamilyOf("Combiners_Opaque", f) && std::strcmp(f, "Combiners_Opaque") == 0);
        CHECK(FamilyOf("a:b", f) && std::strcmp(f, "a:b") == 0);   // not a permutation number: kept
        CHECK(!FamilyOf(nullptr, f) && !FamilyOf(":3", f) && f[0] == 0);
    }

    /// A fade twin's hold on the programs it shares (render/Twin.hpp), against the client's own count: each effect's destructor
    /// gives each of its programs back once (CShaderEffect::~CShaderEffect), the last holder frees it (ShaderDestroy).
    void Twins()
    {
        struct Program
        {
            alignas(4) uint8_t bytes[0x58] = {};
            int released = 0;   // gives back past its holders: the double free the crash at World::Destroy was
        };
        Program vertex[2], pixel[2], ours[16];
        auto holders = [](Program& p) -> uint32_t& { return Holders(reinterpret_cast<client::CGxShader*>(p.bytes)); };
        auto release = [&](client::CGxShader** slot) {
            for (Program* set : {vertex, pixel})
                for (int k = 0; k < 2; ++k)
                    if (reinterpret_cast<client::CGxShader*>(set[k].bytes) == *slot)
                        (holders(set[k]) ? --holders(set[k]) : ++set[k].released);
            for (Program& p : ours)
                if (reinterpret_cast<client::CGxShader*>(p.bytes) == *slot)
                    (holders(p) ? --holders(p) : ++p.released);
        };
        client::CShaderEffect original{}, twin{};
        original.m_vertexShaders[0] = reinterpret_cast<client::CGxShader*>(vertex[0].bytes);
        original.m_vertexShaders[7] = reinterpret_cast<client::CGxShader*>(vertex[1].bytes);
        original.m_pixelShaders[0] = reinterpret_cast<client::CGxShader*>(pixel[0].bytes);
        original.m_pixelShaders[3] = reinterpret_cast<client::CGxShader*>(pixel[1].bytes);
        original.m_fixedFuncPassCount = 1;
        for (Program* p : {&vertex[0], &vertex[1], &pixel[0], &pixel[1]})
            holders(*p) = 1;   // the original's, made by ShaderCreate
        void* programs[16];
        for (int k = 0; k < 16; ++k)
            holders(ours[k]) = 1, programs[k] = ours[k].bytes;   // FadePixels' own
        CopyTwin(twin, original, programs);
        CHECK(twin.m_vertexShaders[7] == original.m_vertexShaders[7] && twin.m_pixelShaders[5] == reinterpret_cast<client::CGxShader*>(ours[5].bytes));
        CHECK(holders(vertex[0]) == 2 && holders(vertex[1]) == 2 && holders(pixel[0]) == 1 && holders(ours[0]) == 2);
        // World::Destroy destroys the original (the client's list), the world's end forgets the twin, in either order.
        auto destroyOriginal = [&] {
            for (client::CGxShader*& s : original.m_vertexShaders)
                if (s) release(&s), s = nullptr;
            for (client::CGxShader*& s : original.m_pixelShaders)
                if (s) release(&s), s = nullptr;
        };
        destroyOriginal();
        ReleaseTwin(twin, release);
        int extra = 0;
        for (Program* set : {vertex, pixel})
            for (int k = 0; k < 2; ++k)
                extra += set[k].released + static_cast<int>(holders(set[k]));
        for (Program& p : ours)
            extra += p.released + (holders(p) != 1);
        CHECK(extra == 0);   // every program given back as often as held; ours still held by FadePixels
        CHECK(twin.m_vertexShaders[0] == nullptr && twin.m_pixelShaders[0] == nullptr);
        // The pointers copied without a hold (as the twins were made before): one give-back too many.
        client::CShaderEffect bare{};
        holders(vertex[0]) = 1;
        bare.m_vertexShaders[0] = reinterpret_cast<client::CGxShader*>(vertex[0].bytes);
        original.m_vertexShaders[0] = bare.m_vertexShaders[0];
        destroyOriginal();
        ReleaseTwin(bare, release);
        CHECK(vertex[0].released == 1);
    }

    void Put16(std::vector<uint8_t>& b, size_t at, uint16_t v);

    void Draws()
    {
        // The level in the element's index: the batch in the low half, the level in the high one.
        CHECK(LevelIndex(5, 0) == 5 && LevelIndex(5, 2) == 0x20005 && LevelOfIndex(0x20005) == 2 && LevelOfIndex(5) == 0);
        // Ten copies of one doodad, one batch each, 4 instances a draw: 3 draws (4 + 4 + 2) in one group; at two levels
        // (6 at the profile, 4 at level 1): two groups, 2 + 1 draws; a lone batch of its key and the ones that cannot
        // combine one draw each.
        DrawTally t;
        for (int k = 0; k < 10; ++k)
            t.Add(LevelIndex(0, 0), 4, true);
        DrawTally::Result r = t.Count();
        CHECK(r.draws == 3 && r.groups == 1 && r.grouped == 10);
        t.Clear();
        for (int k = 0; k < 6; ++k)
            t.Add(LevelIndex(0, 0), 4, true);
        for (int k = 0; k < 4; ++k)
            t.Add(LevelIndex(0, 1), 8, true);
        t.Add(LevelIndex(1, 1), 8, true);
        t.Add(LevelIndex(2, 1), 8, false), t.Add(LevelIndex(2, 1), 8, false);
        r = t.Count();
        CHECK(r.draws == 2 + 1 + 1 + 2 && r.groups == 2 && r.grouped == 10);
        t.Clear();
        CHECK(t.Count().draws == 0);
        // The instances a skin holds: its 16-bit indices, and the bone budget over each section's bones (64 / 20 = 3).
        std::vector<uint8_t> sections(0x30 * 2, 0);
        Put16(sections, 12, 10), Put16(sections, 0x30 + 12, 20);
        CHECK(format::lod::MaxInstances(3000, sections.data(), 2, 64) == 3 && format::lod::MaxInstances(30000, sections.data(), 2, 64) == 2);
        CHECK(format::lod::MaxInstances(0, sections.data(), 0, 64) == 1 && format::lod::MaxInstances(70000, nullptr, 0, 64) == 1);
    }

    void Put16(std::vector<uint8_t>& b, size_t at, uint16_t v) { std::memcpy(b.data() + at, &v, 2); }
    void Put32(std::vector<uint8_t>& b, size_t at, uint32_t v) { std::memcpy(b.data() + at, &v, 4); }

    void Ldv1()
    {
        std::vector<uint8_t> c(16, 0);
        Put16(c, 0, 4), Put16(c, 2, 4);
        const float f = 185.0f;
        std::memcpy(c.data() + 4, &f, 4);
        c[8] = 0, c[9] = 0, c[10] = 1, c[11] = 2;
        Put32(c, 12, 0x100);
        format::lod::LodData d;
        CHECK(format::lod::ReadLodData(c, d) && d.flags == 4 && d.count == 4 && d.factor == 185.0f && d.particleBoneLod[3] == 2 && d.tail == 0x100);
        CHECK(!format::lod::ReadLodData(std::span<const uint8_t>(c.data(), 12), d));
        CHECK(format::lod::FileScale(d) == 4.0f);   // 740 / 185
        format::lod::LodData big = d, small = d, none = d;
        big.factor = 10000.0f, small.factor = 1.0f, none.factor = 0.0f;
        CHECK(format::lod::FileScale(big) == 0.5f && format::lod::FileScale(small) == 5.0f && format::lod::FileScale(none) == 1.0f);
        // Levels: the distance skins past the profiles, no more than LDV1 counts.
        CHECK(format::lod::LevelCount(&d, 4, 1) == 4 && format::lod::LevelCount(&d, 2, 1) == 2 && format::lod::LevelCount(nullptr, 3, 1) == 3);
        format::lod::LodData two = d;
        two.count = 2;
        CHECK(format::lod::LevelCount(&two, 4, 1) == 2 && format::lod::LevelCount(&d, 1, 1) == 1 && format::lod::LevelCount(&d, 7, 4) == 4);
        CHECK(format::lod::SkinIndex(1, 1) == 1 && format::lod::SkinIndex(4, 3) == 6);   // pandarenfemale: 4 profiles, _lod03 last
        // The particle mask: none at the base, 0x10000 << particleBoneLod[level].
        CHECK(format::lod::ParticleBoneMask(&d, 0) == 0 && format::lod::ParticleBoneMask(&d, 1) == 0x10000 &&
              format::lod::ParticleBoneMask(&d, 2) == 0x20000 && format::lod::ParticleBoneMask(&d, 3) == 0x40000);
        CHECK(format::lod::ParticleBoneMask(nullptr, 1) == 0x10000 && format::lod::ParticleBoneMask(nullptr, 3) == 0x40000);
    }

    /// A made-up skin: `sections` sections of geosets 0, 1..., each of `per` triangles over `per` vertices, `batches`
    /// batches (batch k on section k % sections, material k), `bones` bones a section.
    std::vector<uint8_t> Skin(uint32_t sections, uint32_t batches, uint32_t per, uint32_t bones = 4, uint32_t over = 0)
    {
        const uint32_t vertices = sections * per, indices = sections * per * 3;
        const uint32_t at = 0x40, vAt = at, iAt = vAt + 2 * vertices, bAt = iAt + 2 * indices, sAt = bAt + 4 * vertices,
                       baAt = sAt + 0x30 * sections, end = baAt + 0x18 * batches;
        std::vector<uint8_t> b(end, 0);
        std::memcpy(b.data(), "SKIN", 4);
        const uint32_t head[10] = {vertices, vAt, indices, iAt, vertices, bAt, sections, sAt, batches, baAt};
        std::memcpy(b.data() + 4, head, sizeof head);
        for (uint32_t j = 0; j < vertices; ++j)
            Put16(b, vAt + 2 * j, static_cast<uint16_t>(j));   // the lookup: the skin's vertex j is the model's vertex j
        for (uint32_t s = 0; s < sections; ++s) {
            const size_t o = sAt + 0x30 * s;
            Put16(b, o, static_cast<uint16_t>(s * 100)), Put16(b, o + 4, static_cast<uint16_t>(s * per)), Put16(b, o + 6, static_cast<uint16_t>(per));
            Put16(b, o + 8, static_cast<uint16_t>(s * per * 3)), Put16(b, o + 10, static_cast<uint16_t>(per * 3)), Put16(b, o + 12, static_cast<uint16_t>(bones));
        }
        for (uint32_t k = 0; k < batches; ++k) {
            const size_t o = baAt + 0x18 * k;
            Put16(b, o + 4, static_cast<uint16_t>(k % (over ? over : sections))), Put16(b, o + 0xA, static_cast<uint16_t>(k));
        }
        return b;
    }

    void DistanceSkins()
    {
        using format::lod::Match;
        using format::lod::Mismatch;
        const std::vector<uint8_t> base = Skin(3, 4, 30), level = Skin(3, 4, 12);
        format::lod::SkinArrays a;
        CHECK(format::lod::ReadSkin(base, a) && a.sections == 3 && a.batches == 4 && a.indices == 270);
        CHECK(Match(base, level, 64) == Mismatch::None);                       // fewer triangles, the same batches
        CHECK(Match(base, Skin(2, 4, 12), 64) == Mismatch::Sections);
        CHECK(Match(base, Skin(3, 5, 12), 64) == Mismatch::Batches);
        format::lod::SkinArrays la;
        CHECK(format::lod::ReadSkin(level, la));
        std::vector<uint8_t> material = level;
        Put16(material, la.batchesAt + 0x18 * 2 + 0xA, 9);                    // another material: not the profile's lighting
        CHECK(Match(base, material, 64) == Mismatch::Batches);
        std::vector<uint8_t> geoset = level;
        Put16(geoset, la.sectionsAt + 0x30, 501);                             // another geoset at section 1
        CHECK(Match(base, geoset, 64) == Mismatch::Sections);
        CHECK(Match(base, Skin(3, 4, 12, 80), 64) == Mismatch::Palette && Match(base, Skin(3, 4, 12, 80), 0) == Mismatch::None);
        std::vector<uint8_t> past = level;
        Put16(past, la.sectionsAt + 0x30 * 2 + 10, 999);                     // triangles past its indices
        CHECK(Match(base, past, 64) == Mismatch::Ranges);
        // A distance skin's vertices follow the profile's in the model (header 0x2C): held inside the model.
        std::vector<uint8_t> offset = level;
        Put32(offset, 0x2C, 90);   // the profile's 90 vertices first
        format::lod::SkinArrays oa;
        CHECK(format::lod::ReadSkin(offset, oa) && oa.vertexOffset == 90);
        CHECK(Match(base, offset, 64, 90 + 36) == Mismatch::None && Match(base, offset, 64, 90 + 20) == Mismatch::Ranges &&
              Match(base, offset, 64, 0) == Mismatch::None);
        std::vector<uint8_t> cut(level.begin(), level.begin() + level.size() / 2);
        CHECK(Match(base, cut, 64) == Mismatch::Unreadable);
        // A profile split to the palette keeps its own records first: the level is held to those.
        const std::vector<uint8_t> splitBase = Skin(4, 6, 30, 4, 3);   // as if one section and two batches were appended
        format::lod::SkinArrays s;
        format::lod::ReadSkin(splitBase, s);
        format::lod::SkinArrays l;
        format::lod::ReadSkin(level, l);
        const format::lod::Records first{splitBase.data() + s.sectionsAt, 3, splitBase.data() + s.batchesAt, 4, s.vertices, s.indices, s.bones};
        const format::lod::Records mine{level.data() + l.sectionsAt, l.sections, level.data() + l.batchesAt, l.batches, l.vertices, l.indices, l.bones};
        CHECK(format::lod::MatchRecords(first, mine, 64) == Mismatch::None);
    }

    /// A doodad's distance fade keeps the screen door; a unit's invisibility alpha does not when the setting
    /// is on, and does when it is off (the two ways can be compared). The levels' cross-fade is a different rule.
    void AlphaSource()
    {
        using fadesource::NonDoodadPath;
        using fadesource::ScreenDoor;
        CHECK(ScreenDoor(false, true) && !ScreenDoor(true, true));
        CHECK(ScreenDoor(false, false) && ScreenDoor(true, false));   // setting off: the old behaviour
        CHECK(NonDoodadPath("Creature\\Murloc\\Murloc.m2") && NonDoodadPath("character/human/male/humanmale_hd.m2"));
        CHECK(NonDoodadPath("Item\\ObjectComponents\\Head\\Helm.m2") && NonDoodadPath("Spells\\Ghost_Aura.m2"));
        CHECK(!NonDoodadPath("World\\Expansion02\\Doodads\\Dalaran\\Lamp.m2") && !NonDoodadPath(nullptr));
        // The screen door's own pixels are still complementary at any alpha (unchanged by the source rule).
        for (uint32_t k = 0; k < 16; ++k) {
            const float t = (static_cast<float>(k) + 0.5f) / 16.0f;
            const float a = 0.35f;
            CHECK(fade::KeepAlpha(render::drawtag::Role::kNone, 1.0f, t, false, a) == (t < a));
            CHECK(fade::KeepAlpha(render::drawtag::Role::kEnter, 0.5f, t, false, a) == (t < a * 0.5f));
            CHECK(fade::KeepAlpha(render::drawtag::Role::kLeave, 0.5f, t, false, a) == (t >= a * 0.5f && t < a));
        }
    }
}

int main()
{
    AlphaSource();
    Starts();
    Levels();
    Ready();
    FadeRule();
    Tags();
    Families();
    Draws();
    Twins();
    Ldv1();
    DistanceSkins();
    std::printf("%s\n", g_failures ? "FAILED" : "ok");
    return g_failures ? 1 : 0;
}
