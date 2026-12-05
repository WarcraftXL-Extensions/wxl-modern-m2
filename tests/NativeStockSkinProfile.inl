// SPDX-License-Identifier: GPL-3.0-or-later
// The native stock test's skin profile set-up and streamed sequence keys: made-up models through the natives and
// through Wow.exe's own functions (the fixed pipeline's vertex rebuild and layer marks, the instance bounds, a client
// model's sequence keys, a newer model's key files refused or parsed from their chunks).

#pragma once

    // ---- made-up models ----

    void PutU32(std::vector<uint8_t>& b, size_t at, uint32_t v) { std::memcpy(b.data() + at, &v, 4); }
    void PutU16(std::vector<uint8_t>& b, size_t at, uint16_t v) { std::memcpy(b.data() + at, &v, 2); }
    void PutF32(std::vector<uint8_t>& b, size_t at, float v) { std::memcpy(b.data() + at, &v, 4); }

    /// A chunk: its tag, its size, its data.
    void PutChunk(std::vector<uint8_t>& file, const char* tag, const std::vector<uint8_t>& data)
    {
        file.insert(file.end(), tag, tag + 4);
        const uint32_t n = static_cast<uint32_t>(data.size());
        file.insert(file.end(), reinterpret_cast<const uint8_t*>(&n), reinterpret_cast<const uint8_t*>(&n) + 4);
        file.insert(file.end(), data.begin(), data.end());
    }

    /// The skin of a layered model: its vertices (4 to 8), indices (3 to 8), budget, and whether its first section
    /// names no bone.
    struct SkinShape
    {
        uint32_t vertices = 4, indices = 6, boneCountMax = 64;
        bool zeroBones = false;
    };

    /// A client model (264) of four vertices weighted to two bones and its skin: two sections, three batches, the
    /// first of two textures, the second a layer resting on it.
    std::pair<std::vector<uint8_t>, std::vector<uint8_t>> LayeredModel(const SkinShape& shape)
    {
        std::vector<uint8_t> b(0x300, 0);
        PutU32(b, 0, 0x3032444D);
        PutU32(b, 4, 264);
        PutU32(b, 0x44, 1);
        PutU32(b, 0x50, 2), PutU32(b, 0x54, 0x140); // two textures, the first named
        PutU32(b, 0x140 + 8, 6), PutU32(b, 0x140 + 12, 0x2F0);
        std::memcpy(b.data() + 0x2F0, "a.blp", 6);
        PutU32(b, 0x70, 2), PutU32(b, 0x74, 0x160); // two materials, the second blended
        PutU16(b, 0x164 + 2, 2);
        PutU32(b, 0x78, 2), PutU32(b, 0x7C, 0x168); // bone lookup: 0, 1
        PutU16(b, 0x16A, 1);
        PutU32(b, 0x80, 2), PutU32(b, 0x84, 0x16C); // texture lookup: 0, 1
        PutU16(b, 0x16E, 1);
        PutU32(b, 0x88, 2), PutU32(b, 0x8C, 0x170); // coordinate combos: 0, 0
        PutU32(b, 0x90, 2), PutU32(b, 0x94, 0x174); // weight combos: 0, 0
        PutU32(b, 0x98, 2), PutU32(b, 0x9C, 0x178); // transform combos: 0, 0
        PutU32(b, 0x2C, 2), PutU32(b, 0x30, 0x180); // two bones, their tracks empty and of no global sequence
        for (uint32_t k = 0; k < 2; ++k)
        {
            const size_t bone = 0x180 + 0x58 * k;
            PutU16(b, bone + 8, k ? 0 : 0xFFFF);
            PutU32(b, bone + 0x10, 0xFFFF0000), PutU32(b, bone + 0x24, 0xFFFF0000), PutU32(b, bone + 0x38, 0xFFFF0000);
        }
        PutU32(b, 0x3C, 4), PutU32(b, 0x40, 0x230); // four vertices
        for (uint32_t k = 0; k < 4; ++k)
        {
            const size_t v = 0x230 + 0x30 * k;
            PutF32(b, v, 1.0f + k), PutF32(b, v + 4, 2.0f * k), PutF32(b, v + 8, -1.0f * k);
            b[v + 0x0C] = k == 1 ? 128 : 255; // weights
            b[v + 0x0D] = k == 1 ? 127 : 0;
            b[v + 0x10] = 0xEE, b[v + 0x11] = 0xEE; // bone indices the rebuild replaces
            PutF32(b, v + 0x1C, 1.0f);              // normal z
            PutF32(b, v + 0x20, 0.25f * k);         // first texture coordinate
        }

        std::vector<uint8_t> s(0x130, 0);
        const uint32_t vertices = shape.vertices, indices = shape.indices;
        PutU32(s, 0, 0x4E494B53);
        PutU32(s, 0x04, vertices), PutU32(s, 0x08, 0x40); // vertex lookup: j % 4
        PutU32(s, 0x0C, indices), PutU32(s, 0x10, 0x50);
        PutU32(s, 0x14, vertices), PutU32(s, 0x18, 0x60); // each vertex's bones
        PutU32(s, 0x1C, 2), PutU32(s, 0x20, 0x80);
        PutU32(s, 0x24, 3), PutU32(s, 0x28, 0xE0);
        PutU32(s, 0x2C, shape.boneCountMax);
        for (uint32_t j = 0; j < vertices; ++j)
        {
            PutU16(s, 0x40 + 2 * j, static_cast<uint16_t>(j % 4));
            s[0x60 + 4 * j + 1] = j < 2 ? 1 : 0; // the first section's second influence on its second bone
        }
        for (uint32_t k = 0; k < indices; ++k)
            PutU16(s, 0x50 + 2 * k, static_cast<uint16_t>(k < 3 ? k % 2 : 2 + k % (vertices - 2)));
        // Section 0: vertices 0-1, two bones from lookup 0; section 1: the rest, one bone from lookup 1.
        PutU16(s, 0x80 + 0x06, 2), PutU16(s, 0x80 + 0x0A, 3);
        PutU16(s, 0x80 + 0x0C, shape.zeroBones ? 0 : 2), PutU16(s, 0x80 + 0x10, 2);
        PutU16(s, 0xB0 + 0x04, 2), PutU16(s, 0xB0 + 0x06, static_cast<uint16_t>(vertices - 2));
        PutU16(s, 0xB0 + 0x08, 3), PutU16(s, 0xB0 + 0x0A, static_cast<uint16_t>(indices - 3));
        PutU16(s, 0xB0 + 0x0C, 1), PutU16(s, 0xB0 + 0x0E, 1), PutU16(s, 0xB0 + 0x10, 1);
        // Batch 0: section 0, two textures; batch 1: a layer on batch 0; batch 2: section 1.
        for (uint32_t k = 0; k < 3; ++k)
        {
            const size_t batch = 0xE0 + 0x18 * k;
            PutU16(s, batch + 0x04, k == 2 ? 1 : 0);
            PutU16(s, batch + 0x08, 0xFFFF);
            PutU16(s, batch + 0x0A, k == 1 ? 1 : 0);
            PutU16(s, batch + 0x0C, k == 1 ? 1 : 0);
            PutU16(s, batch + 0x0E, k == 0 ? 2 : 1);
            PutU16(s, batch + 0x10, k == 1 ? 1 : 0);
        }
        return {b, s};
    }

    /// A model of two streamed sequences (flags 0) and one bone whose translation is keyed per sequence: two keys
    /// at 0 in its key data, their values at 8. Client (264) or chunked (272, MD21 then SFID).
    std::vector<uint8_t> StreamedModel(bool chunked)
    {
        std::vector<uint8_t> b(0x240, 0);
        PutU32(b, 0, 0x3032444D);
        PutU32(b, 4, chunked ? 272 : 264);
        PutU32(b, 0x44, 1);
        PutU32(b, 0x1C, 2), PutU32(b, 0x20, 0x140);
        for (uint32_t i = 0; i < 2; ++i)
        {
            const size_t sequence = 0x140 + 0x40 * i;
            PutU16(b, sequence, static_cast<uint16_t>(i));
            PutU32(b, sequence + 0x04, 1000);
            PutU32(b, sequence + 0x10, 0x7FFF);
            PutU32(b, sequence + 0x1C, 150);
            PutU16(b, sequence + 0x3C, 0xFFFF);
            PutU16(b, sequence + 0x3E, static_cast<uint16_t>(i));
        }
        PutU32(b, 0x2C, 1), PutU32(b, 0x30, 0x1C0);
        PutU16(b, 0x1C0 + 8, 0xFFFF);
        PutU32(b, 0x1C0 + 0x10, 0xFFFF0001); // linear, no global sequence
        PutU32(b, 0x1C0 + 0x14, 2), PutU32(b, 0x1C0 + 0x18, 0x218);
        PutU32(b, 0x1C0 + 0x1C, 2), PutU32(b, 0x1C0 + 0x20, 0x228);
        PutU32(b, 0x1C0 + 0x24, 0xFFFF0000), PutU32(b, 0x1C0 + 0x38, 0xFFFF0000);
        for (uint32_t i = 0; i < 2; ++i)
        {
            PutU32(b, 0x218 + 8 * i, 2), PutU32(b, 0x218 + 8 * i + 4, 0);
            PutU32(b, 0x228 + 8 * i, 2), PutU32(b, 0x228 + 8 * i + 4, 8);
        }
        if (!chunked)
            return b;
        std::vector<uint8_t> file;
        PutChunk(file, "MD21", b);
        PutChunk(file, "SFID", {0x39, 0x30, 0, 0});
        return file;
    }

    /// One sequence's keys as StreamedModel reads them: two times, two translations (32 bytes).
    std::vector<uint8_t> BoneKeys(uint32_t sequence)
    {
        std::vector<uint8_t> k(0x20, 0);
        PutU32(k, 4, 1000);
        for (uint32_t i = 0; i < 6; ++i)
            PutF32(k, 8 + 4 * i, static_cast<float>(sequence * 10 + i));
        return k;
    }

    // ---- the client's sequence globals ----

    struct SequenceGlobals
    {
        uint32_t index = 0xFFFFFFFFu;
        uint8_t* data = nullptr;
        uint32_t size = 0;
        bool operator==(const SequenceGlobals&) const = default;
    };

    SequenceGlobals ReadSequenceGlobals()
    {
        return {*reinterpret_cast<uint32_t*>(off::s_sequenceIndex), *reinterpret_cast<uint8_t**>(off::s_sequenceData),
                *reinterpret_cast<uint32_t*>(off::s_sequenceSize)};
    }

    void SetSequenceGlobals(const SequenceGlobals& g)
    {
        *reinterpret_cast<uint32_t*>(off::s_sequenceIndex) = g.index;
        *reinterpret_cast<uint8_t**>(off::s_sequenceData) = g.data;
        *reinterpret_cast<uint32_t*>(off::s_sequenceSize) = g.size;
    }

    using FinishSequenceFn = int32_t(__fastcall*)(CM2Shared*, void*, uint32_t, uint8_t*, uint32_t);

    /// FinishLoadingLowPrioritySequence through Wow.exe's entry (the native laid over it, or not), from the globals
    /// at rest; the size the sequence's key file has set as its caller would.
    int32_t FinishSequenceAt(CM2Shared* shared, uint32_t index, std::vector<uint8_t>& keys, uint32_t size)
    {
        SetSequenceGlobals({0xFFFFFFFFu, nullptr, size});
        return reinterpret_cast<FinishSequenceFn>(off::CM2Shared::FinishLoadingLowPrioritySequence)(shared, nullptr, index, keys.data(),
                                                                                                    size);
    }

    uint32_t SequenceFlags(const CM2Shared& shared, uint32_t index)
    {
        return reinterpret_cast<const M2Sequence*>(static_cast<uintptr_t>(shared.m_data->m_sequences.m_offset))[index].m_flags;
    }

    /// Two buffers parsed alike: dwords equal, or pointers to the same offset of the two blocks or of the two key files.
    bool SameTwice(const uint8_t* a, const uint8_t* b, size_t size, uint32_t blockDelta, uint32_t keysDelta)
    {
        for (size_t i = 0; i + 4 <= size; i += 4)
        {
            uint32_t wa, wb;
            std::memcpy(&wa, a + i, 4);
            std::memcpy(&wb, b + i, 4);
            if (wa != wb && wa - wb != blockDelta && wa - wb != keysDelta)
                return false;
        }
        return true;
    }

    uint32_t Delta(const void* a, const void* b)
    {
        return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(a) - reinterpret_cast<uintptr_t>(b));
    }

    /// One sequence's keys parsed on a client model by Wow.exe's function (`a`) and through the native (`b`), each
    /// on its own copy of `keys` cut to `size`: the same result, block, key file, flags and globals.
    bool SameClientSequence(Model& a, Model& b, uint32_t index, const std::vector<uint8_t>& keys, uint32_t size,
                            std::vector<std::vector<uint8_t>>& kept, int32_t* result = nullptr)
    {
        kept.push_back(keys);
        kept.push_back(keys);
        std::vector<uint8_t>& ka = kept[kept.size() - 2];
        std::vector<uint8_t>& kb = kept.back();
        const int32_t ra = FinishSequenceAt(a.shared, index, ka, size);
        const SequenceGlobals ga = ReadSequenceGlobals();
        Lay(kSequenceGroup, true);
        const int32_t rb = FinishSequenceAt(b.shared, index, kb, size);
        Lay(kSequenceGroup, false);
        const SequenceGlobals gb = ReadSequenceGlobals();
        if (result)
            *result = rb;
        const auto* blockA = reinterpret_cast<const uint8_t*>(a.shared->m_data);
        const auto* blockB = reinterpret_cast<const uint8_t*>(b.shared->m_data);
        const uint32_t blockDelta = Delta(blockA, blockB), keysDelta = Delta(ka.data(), kb.data());
        const bool same = ra == rb && ga == gb && ga == SequenceGlobals{} &&
                          SequenceFlags(*a.shared, index) == SequenceFlags(*b.shared, index) &&
                          SameTwice(blockA, blockB, a.shared->m_fileSize, blockDelta, keysDelta) &&
                          SameTwice(ka.data(), kb.data(), keys.size(), blockDelta, keysDelta);
        if (!same && std::getenv("WXL_STOCK_VERBOSE"))
            std::printf("  sequence %u: result %d/%d, flags %08X/%08X\n", index, ra, rb, SequenceFlags(*a.shared, index),
                        SequenceFlags(*b.shared, index));
        return same;
    }

    // ---- FinishLoadingLowPrioritySequence ----

    /// A client model's sequence keys through the native as through Wow.exe: two sequences in turn, then a key file
    /// cut short on a model of its own.
    void ClientSequenceKeys(CM2Cache* cache)
    {
        const std::vector<uint8_t> bytes = StreamedModel(false);
        std::vector<std::vector<uint8_t>> kept; // the key files stay while the models point into them
        {
            Model a(cache, bytes, "made\\streamed.m2"), b(cache, bytes, "made\\streamed.m2");
            Check(a.parsed && b.parsed, "a made-up client model of two streamed sequences parsed by Wow.exe");
            int32_t first = 0, second = 0;
            const bool same0 = SameClientSequence(a, b, 0, BoneKeys(0), 0x20, kept, &first);
            const bool same1 = SameClientSequence(a, b, 1, BoneKeys(1), 0x20, kept, &second);
            Check(same0 && same1, "a client model's two sequences in turn: the native as Wow.exe (result, block, keys, flags, globals)");
            Check(first == 1 && second == 1 && (SequenceFlags(*b.shared, 0) & 0x30) == 0x20 && (SequenceFlags(*b.shared, 1) & 0x30) == 0x20,
                  "each sequence parsed, marked as having its keys");
            a.Destroy();
            b.Destroy();
        }
        {
            Model a(cache, bytes, "made\\streamed.m2"), b(cache, bytes, "made\\streamed.m2");
            Check(a.parsed && b.parsed && SameClientSequence(a, b, 0, BoneKeys(0), 0x0C, kept),
                  "a client model's key file cut short: the native as Wow.exe");
            a.Destroy();
            b.Destroy();
        }
    }

    /// The client models of `folders` with their key files ("<model><id>-<variation>.anim"): every streamed sequence
    /// found, in turn, through the native as through Wow.exe.
    void ClientSequenceFiles(CM2Cache* cache, const char* folders)
    {
        uint64_t sequences = 0, same = 0;
        EachModel(folders, [&](const std::string& path, const std::vector<uint8_t>& bytes) {
            Model a(cache, bytes, path.c_str()), b(cache, bytes, path.c_str());
            if (a.parsed && b.parsed)
            {
                std::vector<std::vector<uint8_t>> kept;
                for (uint32_t i = 0; i < a.shared->m_data->m_sequences.m_count; ++i)
                {
                    const auto& sequence = reinterpret_cast<const M2Sequence*>(static_cast<uintptr_t>(a.shared->m_data->m_sequences.m_offset))[i];
                    if (sequence.m_flags & 0x60)
                        continue; // embedded, or an alias
                    char suffix[32];
                    std::snprintf(suffix, sizeof suffix, "%04u-%02u.anim", sequence.m_id, sequence.m_variationIndex);
                    const auto keys = ReadAll(path.substr(0, path.size() - 3) + suffix);
                    if (keys.empty())
                        continue;
                    ++sequences;
                    same += SameClientSequence(a, b, i, keys, static_cast<uint32_t>(keys.size()), kept);
                }
            }
            a.Destroy();
            b.Destroy();
        });
        std::printf("client streamed sequences: %llu key files, %llu parsed the same\n", (unsigned long long)sequences,
                    (unsigned long long)same);
        Check(same == sequences, "every client streamed sequence's keys through the native as through Wow.exe");
    }

    /// A newer model's key files: an empty one and one whose bone keys spill out of their chunk refused (0, globals
    /// and flags untouched); a chunked one parsed, the bones' keys from AFSB.
    void NewerSequenceKeys(CM2Cache* cache)
    {
        namespace nat = wxl_modern_m2::native;
        const std::vector<uint8_t> bytes = StreamedModel(true);
        const int64_t live = g_liveA16;
        Lay(kLoadGroup, true);
        {
            Model m(cache, bytes, "made\\streamednewer.m2");
            Check(m.parsed && wxl_modern_m2::bind::FindModel(m.shared), "a made-up chunked model of two streamed sequences loads");
            if (m.parsed)
            {
                const SequenceGlobals marked{7, reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(0x1000)), 5};
                const uint32_t flags = SequenceFlags(*m.shared, 0);
                std::vector<uint8_t> empty(4, 0);
                SetSequenceGlobals(marked);
                const int32_t emptyResult = nat::CM2Shared_FinishLoadingLowPrioritySequence(m.shared, nullptr, 0, empty.data(), 0);
                const bool emptyKept = ReadSequenceGlobals() == marked && SequenceFlags(*m.shared, 0) == flags;
                Check(emptyResult == 0 && emptyKept, "an empty key file refused: 0, the globals and the sequence's flags untouched");

                std::vector<uint8_t> spill;
                PutChunk(spill, "AFM2", std::vector<uint8_t>(4, 0));
                const std::vector<uint8_t> keys = BoneKeys(0);
                PutChunk(spill, "AFSB", std::vector<uint8_t>(keys.begin(), keys.begin() + 8));
                SetSequenceGlobals(marked);
                const int32_t spillResult = nat::CM2Shared_FinishLoadingLowPrioritySequence(m.shared, nullptr, 0, spill.data(),
                                                                                            static_cast<uint32_t>(spill.size()));
                const bool spillKept = ReadSequenceGlobals() == marked && SequenceFlags(*m.shared, 0) == flags;
                Check(spillResult == 0 && spillKept, "bone keys past their chunk refused: 0, the globals and the sequence's flags untouched");
                SetSequenceGlobals({});

                std::vector<uint8_t> chunked;
                PutChunk(chunked, "AFM2", std::vector<uint8_t>(4, 0));
                PutChunk(chunked, "AFSB", keys);
                SetSequenceGlobals({});
                const int32_t parsed = nat::CM2Shared_FinishLoadingLowPrioritySequence(m.shared, nullptr, 0, chunked.data(),
                                                                                       static_cast<uint32_t>(chunked.size()));
                const auto& bone = *reinterpret_cast<const M2CompBone*>(static_cast<uintptr_t>(m.shared->m_data->m_bones.m_offset));
                const auto* times = reinterpret_cast<const uint32_t*>(static_cast<uintptr_t>(bone.m_translationTrack.m_sequenceTimes.m_offset));
                const uint8_t* afsb = chunked.data() + 8 + 4 + 8; // AFM2's header and data, AFSB's header
                Check(parsed == 1 && SequenceFlags(*m.shared, 0) == ((flags & ~0x10u) | 0x20u) && ReadSequenceGlobals() == SequenceGlobals{} &&
                          times[1] == static_cast<uint32_t>(reinterpret_cast<uintptr_t>(afsb)),
                      "a chunked key file parsed: the bones' keys in AFSB, the sequence marked, the globals at rest");
            }
            m.Destroy();
        }
        Lay(kLoadGroup, false);
        Check(g_liveA16 == live && wxl_modern_m2::bind::ModelCount() == 0, "the streamed model freed whole");
    }

    // ---- InitializeSkinProfile ----

    struct SkinPair
    {
        SkinRun a, b;
        bool rest = false;     ///< everything but the instance bound the same
        uint32_t flagsA = 0, flagsB = 0;
    };

    /// The two shared models' set-up beside each other: flags, the sections' copies, the vertices (by content when
    /// the shared model owns them), the model, the skin.
    bool SameSetUp(const Model& a, const Model& b, const SkinRun& ra, const SkinRun& rb)
    {
        const CM2Shared& sa = *a.shared;
        const CM2Shared& sb = *b.shared;
        if (ra.result != rb.result || sa.m_flags != sb.m_flags || sa.m_instances != sb.m_instances || ra.effects != rb.effects ||
            ra.passes != rb.passes || !SameSkin(ra, rb))
            return false;
        if (!ra.result)
            return true;
        const uint32_t sections = sa.m_skinData->m_skinSections.m_count;
        if (std::memcmp(sa.m_skinSections, sb.m_skinSections, sections * sizeof(M2SkinSection)) != 0)
            return false;
        M2Array_M2Vertex& vb = sb.m_data->m_vertices;
        const M2Array_M2Vertex& va = sa.m_data->m_vertices;
        if (va.m_count != vb.m_count ||
            std::memcmp(reinterpret_cast<const void*>(static_cast<uintptr_t>(va.m_offset)),
                        reinterpret_cast<const void*>(static_cast<uintptr_t>(vb.m_offset)), va.m_count * sizeof(M2Vertex)) != 0)
            return false;
        if (!(sa.m_flags & 8))
            return SameModel(sa, sb);
        // Vertices the shared models own: their arrays agree, their pointers stand for each other.
        const uint32_t own = vb.m_offset;
        vb.m_offset = va.m_offset - Delta(sa.m_data, sb.m_data);
        const bool same = SameModel(sa, sb);
        vb.m_offset = own;
        return same;
    }

    /// A layered model's skin set up by Wow.exe's function and by the native, with shaders or in the fixed pipeline
    /// (the cache's flag 0x8 off for the set-up).
    SkinPair SkinBesideClient(CM2Cache* cache, const SkinShape& shape, bool fixed)
    {
        const auto [bytes, skin] = LayeredModel(shape);
        SkinPair p;
        Model a(cache, bytes, "made\\layered.m2"), b(cache, bytes, "made\\layered.m2");
        if (a.parsed && b.parsed)
        {
            const uint32_t flags = cache->m_flags;
            if (fixed)
                cache->m_flags &= ~8u;
            p.a = SetUpSkin(a, skin);
            Lay(kSkinGroup, true);
            p.b = SetUpSkin(b, skin);
            Lay(kSkinGroup, false);
            cache->m_flags = flags;
            p.rest = SameSetUp(a, b, p.a, p.b);
            p.flagsA = a.shared->m_flags;
            p.flagsB = b.shared->m_flags;
        }
        a.Destroy();
        b.Destroy();
        return p;
    }

    /// The batches' flags of a skin run (the layer marks), from its skin buffer.
    std::vector<uint8_t> BatchFlags(const SkinRun& r)
    {
        std::vector<uint8_t> out;
        uint32_t count = 0, at = 0;
        std::memcpy(&count, r.skin.data() + 0x24, 4);
        std::memcpy(&at, r.skin.data() + 0x28, 4);
        const uint32_t offset = at - static_cast<uint32_t>(r.at);
        for (uint32_t i = 0; i < count && offset + 0x18 * (i + 1) <= r.skin.size(); ++i)
            out.push_back(r.skin[offset + 0x18 * i]);
        return out;
    }

    void SkinProfiles(CM2Cache* cache)
    {
        // The same: skins of no more vertices than indices, every section with bones, with and without shaders.
        const SkinPair shaders = SkinBesideClient(cache, {}, false);
        Check(shaders.a.result == 1 && shaders.rest && shaders.a.maxInstances == shaders.b.maxInstances,
              "a client skin with shaders set up by the native as by Wow.exe");
        const SkinPair fixed = SkinBesideClient(cache, {}, true);
        const std::vector<uint8_t> marks = BatchFlags(fixed.b);
        Check(fixed.a.result == 1 && fixed.rest && fixed.a.maxInstances == fixed.b.maxInstances && !(fixed.flagsB & 8),
              "a client skin in the fixed pipeline: vertices rebuilt in place, the bone lookup and the layers as Wow.exe's");
        Check(marks.size() == 3 && (marks[0] & 0x40) && (marks[1] & 0x40) && !(marks[2] & 0x40),
              "the batch of two textures and the layer resting on it marked, the other not");
        const SkinPair owned = SkinBesideClient(cache, {.vertices = 5}, true);
        Check(owned.a.result == 1 && owned.rest && owned.a.maxInstances == owned.b.maxInstances && (owned.flagsB & 8),
              "a skin of more vertices than its model's in the fixed pipeline: the vertices the shared model's own, as Wow.exe's");

        // Expected differences: more skin vertices than indices bounds the instances lower; a section of no bone
        // bounds them to 1 (Wow.exe divides by zero: the native alone).
        const SkinPair wide = SkinBesideClient(cache, {.vertices = 8, .indices = 6, .boneCountMax = 0x40000}, false);
        Check(wide.a.result == 1 && wide.rest && wide.a.maxInstances == 0x10000 / 6 && wide.b.maxInstances == 0x10000 / 8,
              "a skin of more vertices than indices: its instances bounded by its vertices, the rest as Wow.exe's");
        const auto [bytes, skin] = LayeredModel({.zeroBones = true});
        Model m(cache, bytes, "made\\nobones.m2");
        if (m.parsed)
        {
            Lay(kSkinGroup, true);
            const SkinRun r = SetUpSkin(m, skin);
            Lay(kSkinGroup, false);
            Check(r.result == 1 && r.maxInstances == 1, "a section of no bone: one instance, no division by zero");
        }
        else
            Check(false, "a made-up client model with a section of no bone parsed by Wow.exe");
        m.Destroy();
    }
