// SPDX-License-Identifier: GPL-3.0-or-later
// The model file readers on made-up files: handlers found by tag and version, layouts held to their counts.

#include "Check.hpp"

#include "format/Walk.hpp"

#include <string>
#include <vector>

namespace
{
    using namespace wxl_modern_m2::format;
    using wxl::formats::Tag;
    using wxl::formats::TagOrder;

    void Put32(std::vector<uint8_t>& b, size_t at, uint32_t v)
    {
        if (b.size() < at + 4)
            b.resize(at + 4);
        std::memcpy(b.data() + at, &v, 4);
    }

    /// An MD20 block of `version`: the header, then `textures` textures and `particles` particles.
    std::vector<uint8_t> Block(uint32_t version, uint32_t textures, uint32_t particles, uint32_t flags = 0)
    {
        std::vector<uint8_t> b(0x130, 0);
        Put32(b, 0, Tag("MD20", TagOrder::AsRead));
        Put32(b, 4, version);
        Put32(b, 0x10, flags);
        Put32(b, 0x44, 1);
        Put32(b, 0x50, textures);
        Put32(b, 0x54, 0x130);
        b.resize(0x130 + 0x10 * textures, 0);
        const uint32_t stride = version >= 272 || (flags & 0x200) ? 0x1EC : 0x1DC;
        Put32(b, 0x128, particles);
        Put32(b, 0x12C, static_cast<uint32_t>(b.size()));
        b.resize(b.size() + stride * particles, 0);
        return b;
    }

    void Chunk(std::vector<uint8_t>& out, const char (&tag)[5], const std::vector<uint8_t>& data, TagOrder order = TagOrder::AsRead)
    {
        const uint32_t head[2] = {Tag(tag, order), static_cast<uint32_t>(data.size())};
        out.insert(out.end(), reinterpret_cast<const uint8_t*>(head), reinterpret_cast<const uint8_t*>(head) + 8);
        out.insert(out.end(), data.begin(), data.end());
    }

    struct Seen
    {
        int chunks = 0, arrays = 0, unhandled = 0, problems = 0, client = 0, extension = 0;
        std::vector<std::string> names;
    };

    Seen Run(FileKind kind, const std::vector<uint8_t>& file, WalkResult* result = nullptr)
    {
        Seen s;
        const WalkResult r = Walk(kind, file, [&](const Visit& v) {
            (v.scope == Scope::Chunk ? s.chunks : s.arrays)++;
            if (!v.handler)
                return void(++s.unhandled);
            s.names.push_back(v.handler->name);
            (v.handler->destination == Destination::Client ? s.client : s.extension)++;
            if (v.problem)
                ++s.problems;
        });
        if (result)
            *result = r;
        return s;
    }

    bool Has(const Seen& s, const char* name)
    {
        for (const std::string& n : s.names)
            if (n == name)
                return true;
        return false;
    }

    void ChunkedModel()
    {
        std::vector<uint8_t> file;
        Chunk(file, "MD21", Block(274, 2, 1));
        Chunk(file, "SFID", std::vector<uint8_t>(8, 1)); // a skin and a distance skin
        Chunk(file, "TXID", std::vector<uint8_t>(8, 2));
        Chunk(file, "LDV1", std::vector<uint8_t>(16, 0));
        Chunk(file, "EXPT", std::vector<uint8_t>(12, 0));
        Chunk(file, "ZZZZ", std::vector<uint8_t>(4, 0));
        WalkResult r;
        const Seen s = Run(FileKind::Model, file, &r);
        CHECK(!r.error && r.version == 274);
        CHECK(s.chunks == 6 && s.unhandled == 1 && s.problems == 0);
        CHECK(Has(s, "ModelData") && Has(s, "SkinFileIds") && Has(s, "TextureFileIds") && Has(s, "LodData"));
        CHECK(s.arrays == 2 && Has(s, "Textures") && Has(s, "Particles"));
        CHECK(s.extension == 1); // LodData

        // A texture id short of the header's textures, a particle extra record too many.
        std::vector<uint8_t> bad;
        Chunk(bad, "MD21", Block(272, 2, 1));
        Chunk(bad, "SFID", std::vector<uint8_t>(4, 1));
        Chunk(bad, "TXID", std::vector<uint8_t>(4, 2));
        Chunk(bad, "EXPT", std::vector<uint8_t>(24, 0));
        CHECK(Run(FileKind::Model, bad).problems == 2);

        // Newer particles do not fit the client's stride: a block too short for 0x1EC records is caught.
        std::vector<uint8_t> shortBlock = Block(272, 0, 1);
        shortBlock.resize(shortBlock.size() - 0x10);
        std::vector<uint8_t> cut;
        Chunk(cut, "MD21", shortBlock);
        Chunk(cut, "SFID", std::vector<uint8_t>(4, 1));
        CHECK(Run(FileKind::Model, cut).problems == 1);

        // A chunk header naming more bytes than the file holds stops the walk.
        std::vector<uint8_t> trunc = file;
        Put32(trunc, trunc.size() - 8, 400);
        WalkResult t;
        Run(FileKind::Model, trunc, &t);
        CHECK(t.error != nullptr);
    }

    void ClientModel()
    {
        // The client's own model: header arrays only; particles longer when the header says 0x200.
        WalkResult r;
        Seen s = Run(FileKind::Model, Block(264, 1, 2), &r);
        CHECK(!r.error && r.version == 264 && s.chunks == 0 && s.arrays == 2 && s.problems == 0);
        s = Run(FileKind::Model, Block(264, 0, 2, 0x200));
        CHECK(s.arrays == 1 && s.problems == 0);
        std::vector<uint8_t> wide = Block(264, 0, 2);
        Put32(wide, 0x10, 0x200);
        CHECK(Run(FileKind::Model, wide).problems == 1); // 0x1DC records read at 0x1EC run past the block
        Run(FileKind::Model, Block(268, 0, 0), &r);
        CHECK(r.error != nullptr); // no table holds 268
    }

    void Skins()
    {
        // The client's skin (header 0x30) and a newer one (shadow batches, data from 0x40).
        std::vector<uint8_t> old(0x30 + 6, 0);
        Put32(old, 0, Tag("SKIN", TagOrder::AsRead));
        Put32(old, 0x0C, 3);
        Put32(old, 0x10, 0x30);
        Seen s = Run(FileKind::Skin, old);
        CHECK(s.arrays == 1 && s.client == 1 && Has(s, "Indices") && s.problems == 0);

        std::vector<uint8_t> newer(0x40 + 6 + 0x0C, 0);
        Put32(newer, 0, Tag("SKIN", TagOrder::AsRead));
        Put32(newer, 0x0C, 3);
        Put32(newer, 0x10, 0x40);
        Put32(newer, 0x30, 1);
        Put32(newer, 0x34, 0x46); // one 12-byte shadow batch
        s = Run(FileKind::Skin, newer);
        CHECK(s.arrays == 2 && s.extension == 1 && Has(s, "ShadowBatches") && s.problems == 0);
        s = Run(FileKind::LodSkin, newer);
        CHECK(s.arrays == 2 && s.extension == 2 && Has(s, "LodIndices"));
    }

    void OtherFiles()
    {
        std::vector<uint8_t> raw(64, 7);
        Seen s = Run(FileKind::Anim, raw);
        CHECK(s.chunks == 1 && Has(s, "AnimKeys") && s.client == 1);
        std::vector<uint8_t> afm2;
        Chunk(afm2, "AFM2", raw);
        s = Run(FileKind::Anim, afm2);
        CHECK(s.chunks == 1 && Has(s, "ModelAnimKeys"));

        std::vector<uint8_t> phys;
        Chunk(phys, "PHYS", {2, 0}, TagOrder::Reversed);
        Chunk(phys, "PHYT", {0, 0, 0, 0}, TagOrder::Reversed);
        s = Run(FileKind::Phys, phys);
        CHECK(s.chunks == 2 && s.unhandled == 0 && s.extension == 2 && s.problems == 0);

        std::vector<uint8_t> skel;
        Chunk(skel, "SKL1", std::vector<uint8_t>(16, 0));
        Chunk(skel, "SKPD", std::vector<uint8_t>(16, 0));
        Chunk(skel, "AFID", std::vector<uint8_t>(16, 0));
        s = Run(FileKind::Skel, skel);
        CHECK(s.chunks == 3 && s.unhandled == 0 && s.client == 3 && s.problems == 0);

        std::vector<uint8_t> bone{1, 0, 0, 0};
        Chunk(bone, "BIDA", {1, 0, 2, 0});
        Chunk(bone, "BOMT", std::vector<uint8_t>(128, 0));
        s = Run(FileKind::Bone, bone);
        CHECK(s.chunks == 2 && s.unhandled == 0 && s.problems == 0);
    }

    void Kinds()
    {
        FileKind k;
        CHECK(KindOf("World\\a\\b.M2", k) && k == FileKind::Model);
        CHECK(KindOf("b00.skin", k) && k == FileKind::Skin);
        CHECK(KindOf("b_lod01.skin", k) && k == FileKind::LodSkin);
        CHECK(KindOf("b0001-00.anim", k) && k == FileKind::Anim);
        CHECK(KindOf("b.phys", k) && k == FileKind::Phys);
        CHECK(!KindOf("b.blp", k));
        // Every handler is unique for its kind, scope, tag and versions.
        int duplicates = 0;
        EachHandler([&](const Handler& h) {
            for (uint32_t v = h.version; v <= h.versionMax; ++v)
                duplicates += Find(h.kind, h.scope, h.tag, v) != &h;
        });
        CHECK(duplicates == 0);
    }
}

int main()
{
    ChunkedModel();
    ClientModel();
    Skins();
    OtherFiles();
    Kinds();
    std::printf("%s\n", g_failures ? "FAIL" : "ok");
    return g_failures ? 1 : 0;
}
