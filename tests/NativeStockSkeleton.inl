// SPDX-License-Identifier: GPL-3.0-or-later
// The native stock test's skeletons: skeleton files, a skeleton's parent's sequences, the streamed sequences of a newer model and their totals.

#pragma once

    /// Every dword of a skeleton file's SKS1, SKB1 and SKA1 either the file's or the file's offset made a pointer into
    /// its chunk (a sequence's flags take 0x80 from the client's sequence reader), and the model's seven arrays the
    /// chunks' own, made pointers into them.
    bool SkeletonRelocated(const CM2Shared& s, const wxl_modern_m2::bind::Skeleton& chain, const std::vector<uint8_t>& original)
    {
        namespace bind = wxl_modern_m2::bind;
        const auto* block = reinterpret_cast<const uint8_t*>(s.m_data);
        bool same = true;
        struct Moved
        {
            char tag[5];
            uint32_t inChunk[3], inBlock[3], count;
        };
        const Moved moved[] = {{"SKS1", {0, 8, 16}, {0x14, 0x1C, 0x24}, 3}, {"SKB1", {0, 8, 0}, {0x2C, 0x34, 0}, 2},
                               {"SKA1", {0, 8, 0}, {0xF0, 0xF8, 0}, 2}};
        for (const Moved& m : moved)
        {
            const std::span<const uint8_t> now = bind::SkeletonChunk(chain.files[0].File(), m.tag);
            const std::span<const uint8_t> was = bind::SkeletonChunk(std::span<const uint8_t>(original), m.tag);
            if (now.size() != was.size())
                return false;
            const auto base = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(now.data()));
            for (uint32_t k = 0; k < m.count; ++k)
            {
                const uint32_t count = U32At(was, m.inChunk[k]), offset = U32At(was, m.inChunk[k] + 4);
                uint32_t c, p;
                std::memcpy(&c, block + m.inBlock[k], 4);
                std::memcpy(&p, block + m.inBlock[k] + 4, 4);
                same = same && c == count && p == (count ? base + offset : 0);
            }
            for (size_t i = 0; i + 4 <= was.size(); i += 4)
            {
                const uint32_t a = U32At(was, i), b = U32At(now, i);
                if (a != b && b != base + a && b != 0 && ((a ^ b) & ~0x81u) != 0)
                {
                    if (std::getenv("WXL_STOCK_VERBOSE"))
                        std::printf("  %s dword 0x%zX: file %08X, parsed %08X (chunk %08X)\n", m.tag, i, a, b, base);
                    same = false;
                    break;
                }
            }
        }
        return same;
    }

    /// The key arrays of one sequence of the parsed bones: how many, and whether each lies inside `chunk`.
    bool BonesIn(const M2Data& data, uint32_t index, std::span<const uint8_t> chunk, uint64_t& arrays)
    {
        const auto* bones = reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(data.m_bones.m_offset));
        const uintptr_t lo = reinterpret_cast<uintptr_t>(chunk.data()), hi = lo + chunk.size();
        for (uint32_t b = 0; b < data.m_bones.m_count; ++b)
            for (uint32_t t : {0x10u, 0x24u, 0x38u})
                for (uint32_t a : {4u, 12u})
                {
                    const uint8_t* track = bones + 0x58 * b + t;
                    uint16_t loop;
                    std::memcpy(&loop, track + 2, 2);
                    uint32_t count, pointer;
                    std::memcpy(&count, track + a, 4);
                    std::memcpy(&pointer, track + a + 4, 4);
                    if (loop != 0xFFFF || index >= count)
                        continue;
                    const auto* entry = reinterpret_cast<const uint32_t*>(static_cast<uintptr_t>(pointer)) + 2 * index;
                    if (!entry[0])
                        continue;
                    ++arrays;
                    if (entry[1] < lo || entry[1] >= hi)
                        return false;
                }
        return true;
    }

    /// A model whose skeleton's parent (SKPD) gave it its sequences: its own first, at their indices, then the parent's
    /// its skeleton does not hold (by id and variation) in the parent's order; and every entry of every bone track's
    /// tables the entry of the file its sequence came from, made a pointer into that file's SKB1 chunk as the client's
    /// readers make it (left its offset for a streamed sequence). `ownFile` and `parentFile` are the two files as shipped.
    bool ComposedRight(const CM2Shared& s, const wxl_modern_m2::bind::Skeleton& chain, const std::vector<uint8_t>& ownFile,
                       const std::vector<uint8_t>& parentFile, uint64_t& parents, uint64_t& entries)
    {
        namespace bind = wxl_modern_m2::bind;
        const std::span<const uint8_t> file[2] = {std::span<const uint8_t>(ownFile), std::span<const uint8_t>(parentFile)};
        std::span<const uint8_t> sks[2], skb[2];
        uint32_t base[2], count[2], sequencesAt[2], bonesAt[2];
        for (int f = 0; f < 2; ++f)
        {
            sks[f] = bind::SkeletonChunk(file[f], "SKS1");
            skb[f] = bind::SkeletonChunk(file[f], "SKB1");
            base[f] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(bind::SkeletonChunk(chain.files[f].File(), "SKB1").data()));
            count[f] = U32At(sks[f], 8);
            sequencesAt[f] = U32At(sks[f], 12);
            bonesAt[f] = U32At(skb[f], 4);
        }
        auto record = [&](int f, uint32_t i) { return sks[f].data() + sequencesAt[f] + 0x40 * i; };
        auto key = [&](int f, uint32_t i) { return U32At(sks[f], sequencesAt[f] + 0x40 * i); }; // id and variation
        auto flags = [&](int f, uint32_t i) { return U32At(sks[f], sequencesAt[f] + 0x40 * i + 0x0C); };
        auto alias = [&](int f, uint32_t i) { return static_cast<uint32_t>(U32At(sks[f], sequencesAt[f] + 0x40 * i + 0x3C) >> 16); };
        // The sequence an alias (0x40) plays in its own file.
        auto plays = [&](int f, uint32_t i) {
            for (uint32_t steps = 0; steps < count[f] && i < count[f] && (flags(f, i) & 0x40); ++steps)
                i = alias(f, i);
            return i;
        };
        auto held = [&](uint32_t i) { // the model's own sequence of the parent's i (by id and variation), or its count
            for (uint32_t j = 0; j < count[0]; ++j)
                if (key(0, j) == key(1, i))
                    return j;
            return count[0];
        };
        // Where each sequence's record (id, variation) and where its keys come from: the model's own; then the
        // parent's the model has not, an alias among them whose source the model holds playing the model's own.
        std::vector<std::pair<int, uint32_t>> from, named;
        for (uint32_t j = 0; j < count[0]; ++j)
        {
            from.emplace_back(0, j);
            named.emplace_back(0, j);
        }
        for (uint32_t i = 0; i < count[1]; ++i)
        {
            if (held(i) != count[0])
                continue;
            named.emplace_back(1, i);
            const uint32_t own = (flags(1, i) & 0x40) && plays(1, i) < count[1] ? held(plays(1, i)) : count[0];
            if (own != count[0])
                from.emplace_back(0, plays(0, own));
            else
                from.emplace_back(1, i);
        }
        const M2Data& data = *s.m_data;
        if (data.m_sequences.m_count != from.size() || chain.ownSequences != count[0] || U32At(skb[0], 0) != U32At(skb[1], 0) ||
            data.m_bones.m_count != U32At(skb[0], 0))
            return false;
        // The parent's bone of each of the model's: the one of its name (M2CompBone +0x0C).
        std::vector<uint32_t> match(data.m_bones.m_count, 0xFFFFFFFFu);
        for (uint32_t b = 0; b < data.m_bones.m_count; ++b)
        {
            for (uint32_t i = 0; i < data.m_bones.m_count; ++i)
                if (U32At(skb[1], bonesAt[1] + 0x58 * i + 0x0C) == U32At(skb[0], bonesAt[0] + 0x58 * b + 0x0C) &&
                    (match[b] == 0xFFFFFFFFu || i == b))
                    match[b] = i;
            if (match[b] == 0xFFFFFFFFu)
                return false;
        }
        parents += from.size() - count[0];
        const auto* merged = reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(data.m_sequences.m_offset));
        for (size_t m = 0; m < from.size(); ++m)
            if (std::memcmp(merged + 0x40 * m, record(named[m].first, named[m].second), 4) != 0 || // id, variation
                std::memcmp(merged + 0x40 * m + 4, record(from[m].first, from[m].second) + 4, 4) != 0) // duration
                return false;
        // Every event that has a table has an entry per sequence: the client reads it by the sequence's index with no
        // look at the count (CM2Model::ProcessEventCallbacks 0x00830FB0).
        const auto* events = reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(data.m_events.m_offset));
        for (uint32_t e = 0; e < data.m_events.m_count; ++e)
        {
            uint16_t eventLoop;
            uint32_t eventTable;
            std::memcpy(&eventLoop, events + 0x24 * e + 0x18 + 2, 2);
            std::memcpy(&eventTable, events + 0x24 * e + 0x18 + 4, 4);
            if (eventLoop == 0xFFFF && eventTable && eventTable != from.size())
                return false;
        }
        const auto* bones =reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(data.m_bones.m_offset));
        for (uint32_t b = 0; b < data.m_bones.m_count; ++b)
            for (uint32_t t : {0x10u, 0x24u, 0x38u})
                for (uint32_t a : {4u, 12u})
                {
                    const uint8_t* now = bones + 0x58 * b + t;
                    uint16_t loop;
                    uint32_t tableCount, table;
                    std::memcpy(&loop, now + 2, 2);
                    std::memcpy(&tableCount, now + a, 4);
                    std::memcpy(&table, now + a + 4, 4);
                    uint32_t was[2], wasAt[2];
                    uint16_t wasLoop[2];
                    for (int f = 0; f < 2; ++f)
                    {
                        const size_t at = bonesAt[f] + 0x58 * (f ? match[b] : b) + t;
                        std::memcpy(&wasLoop[f], skb[f].data() + at + 2, 2);
                        was[f] = U32At(skb[f], at + a);
                        wasAt[f] = U32At(skb[f], at + a + 4);
                    }
                    // A global loop of the model's: kept; one only the parent has: the parent's.
                    if (wasLoop[0] != 0xFFFF || wasLoop[1] != 0xFFFF)
                    {
                        const int f = wasLoop[0] != 0xFFFF ? 0 : 1;
                        if (loop != wasLoop[f] || tableCount != was[f] || table != (was[f] ? base[f] + wasAt[f] : 0))
                            return false;
                        continue;
                    }
                    if (!was[0] && !was[1])
                    {
                        if (tableCount)
                            return false;
                        continue;
                    }
                    if (tableCount != from.size())
                        return false;
                    const auto* entry = reinterpret_cast<const uint32_t*>(static_cast<uintptr_t>(table));
                    for (size_t m = 0; m < from.size(); ++m)
                    {
                        const int f = from[m].first;
                        const uint32_t i = from[m].second;
                        uint32_t keys = 0, at = 0;
                        if (was[f])
                        {
                            keys = U32At(skb[f], wasAt[f] + 8 * i);
                            at = U32At(skb[f], wasAt[f] + 8 * i + 4);
                            // Its keys in the file (0x20): a pointer into its chunk, null without a key; else its offset.
                            if (U32At(sks[f], sequencesAt[f] + 0x40 * i + 0x0C) & 0x20)
                                at = keys ? base[f] + at : 0;
                        }
                        ++entries;
                        if (entry[2 * m] != keys || entry[2 * m + 1] != at)
                        {
                            if (std::getenv("WXL_STOCK_VERBOSE"))
                                std::printf("  bone %u track 0x%X table %u sequence %zu (file %d, %u): %u keys at %08X, wanted %u at %08X\n",
                                            b, t, a, m, f, i, entry[2 * m], entry[2 * m + 1], keys, at);
                            return false;
                        }
                    }
                }
        return true;
    }

    /// The models' skeleton files under `folders` by FileDataID (each model's SKID names "<model>.skel"): where a
    /// skeleton's parent (SKPD) is found.
    void IndexSkeletons(const char* folders)
    {
        const std::string roots = folders;
        for (size_t at = 0; at <= roots.size();)
        {
            const size_t end = std::min(roots.find_first_of(";|", at), roots.size());
            const std::string root = roots.substr(at, end - at);
            at = end + 1;
            std::error_code ec;
            if (root.empty() || !std::filesystem::is_directory(root, ec))
                continue;
            for (std::filesystem::recursive_directory_iterator it(root, ec), last; !ec && it != last; it.increment(ec))
            {
                const std::string path = it->path().string();
                if (path.size() < 4 || _stricmp(path.c_str() + path.size() - 3, ".m2") != 0)
                    continue;
                FILE* f = std::fopen(path.c_str(), "rb");
                if (!f)
                    continue;
                // The chunks' headers alone, to the SKID.
                for (uint32_t header[2]; std::fread(header, 4, 2, f) == 2;)
                {
                    if (header[0] == 0x44494B53) // "SKID"
                    {
                        uint32_t id = 0;
                        if (std::fread(&id, 4, 1, f) == 1 && id)
                            g_skeletonStems[id] = path.substr(0, path.size() - 3);
                        break;
                    }
                    if (std::fseek(f, static_cast<long>(header[1]), SEEK_CUR) != 0)
                        break;
                }
                std::fclose(f);
            }
        }
    }

    /// A newer model's skeleton file and its sequences' key files, from the model's folder ("<model>.skel",
    /// "<model>NNNN-VV.anim") under the names its FileDataIDs take here ("byid\<id>.<ext>").
    void OfferFiles(const std::string& path, std::span<const uint8_t> file)
    {
        g_files.clear();
        g_fakeFiles.clear();
        const std::string stem = path.substr(0, path.size() - 3);
        auto chunk = [&](std::span<const uint8_t> f, const char (&tag)[5]) {
            wxl::formats::Chunk c;
            return wxl::formats::Chunks(f).Find(wxl::formats::Tag(tag, wxl::formats::TagOrder::AsRead), c) ? c.data : std::span<const uint8_t>{};
        };
        auto anims = [&](std::span<const uint8_t> afid, const std::string& stem) {
            for (size_t at = 0; at + 8 <= afid.size(); at += 8)
            {
                uint16_t id, variation;
                uint32_t fdid;
                std::memcpy(&id, afid.data() + at, 2);
                std::memcpy(&variation, afid.data() + at + 2, 2);
                std::memcpy(&fdid, afid.data() + at + 4, 4);
                char name[64];
                std::snprintf(name, sizeof name, "%04u-%02u.anim", id, variation);
                std::vector<uint8_t> bytes = ReadAll(stem + name);
                if (fdid && !bytes.empty())
                    g_files["byid\\" + std::to_string(fdid) + ".anim"] = std::move(bytes);
            }
        };
        anims(chunk(file, "AFID"), stem);
        if (const std::span<const uint8_t> skid = chunk(file, "SKID"); skid.size() >= 4)
        {
            uint32_t id;
            std::memcpy(&id, skid.data(), 4);
            std::vector<uint8_t> skel = ReadAll(stem + ".skel");
            if (!skel.empty())
            {
                const std::string name = "byid\\" + std::to_string(id) + ".skel";
                g_files[name] = std::move(skel);
                anims(chunk(std::span<const uint8_t>(g_files[name]), "AFID"), stem);
                // Its parent (SKPD +8), found by the model whose SKID names it, with that model's key files.
                const std::span<const uint8_t> skpd = chunk(std::span<const uint8_t>(g_files[name]), "SKPD");
                uint32_t parent = 0;
                if (skpd.size() >= 12)
                    std::memcpy(&parent, skpd.data() + 8, 4);
                if (const auto it = g_skeletonStems.find(parent); parent && it != g_skeletonStems.end())
                {
                    std::vector<uint8_t> parentSkel = ReadAll(it->second + ".skel");
                    if (!parentSkel.empty())
                    {
                        const std::string parentName = "byid\\" + std::to_string(parent) + ".skel";
                        g_files[parentName] = std::move(parentSkel);
                        anims(chunk(std::span<const uint8_t>(g_files[parentName]), "AFID"), it->second);
                    }
                }
            }
        }
    }

    /// A newer model's skeleton and streamed sequences through the natives and Wow.exe's own callback.
    void SkeletonAndSequences(Model& m, const std::vector<uint8_t>& bytes, Totals& t)
    {
        namespace bind = wxl_modern_m2::bind;
        bind::ModelSide* side = bind::FindModel(m.shared);
        if (!side)
            return;
        wxl::formats::Chunk skid;
        if (wxl::formats::Chunks(std::span<const uint8_t>(bytes)).Find(wxl::formats::Tag("SKID", wxl::formats::TagOrder::AsRead), skid))
        {
            ++t.skeletons;
            uint32_t id = 0;
            std::memcpy(&id, skid.data.data(), 4);
            const auto it = g_files.find("byid\\" + std::to_string(id) + ".skel");
            if (side->skeleton && it != g_files.end())
            {
                ++t.skeletonsRead;
                t.skeletonBytes += side->skeleton->bytes;
                if (side->skeleton->ownSequences && side->skeleton->count >= 2)
                {
                    // Its parent's sequences its own too: checked against the two files as shipped.
                    ++t.composed;
                    const auto parent = g_files.find("byid\\" + std::to_string(side->skeleton->files[1].fileDataId) + ".skel");
                    const bool right = parent != g_files.end() &&
                                       ComposedRight(*m.shared, *side->skeleton, it->second, parent->second, t.parentSequences, t.composedEntries);
                    t.composedRight += right;
                    t.skeletonsRelocated += right;
                    if (!right)
                        std::printf("NOT COMPOSED RIGHT %s\n", m.shared->m_fileName);
                }
                else
                {
                    t.skeletonsRelocated += SkeletonRelocated(*m.shared, *side->skeleton, it->second);
                    if (bind::ParentSkeletonId(std::span<const uint8_t>(it->second)))
                    {
                        ++t.parentsUnused;
                        std::printf("PARENT NOT USED %s: %s\n", m.shared->m_fileName,
                                    wxl_modern_m2::native::g_parentUnused ? wxl_modern_m2::native::g_parentUnused : "(no reason kept)");
                    }
                }
            }
        }
        M2Data& data = *m.shared->m_data;
        const auto* sequences = reinterpret_cast<M2Sequence*>(static_cast<uintptr_t>(data.m_sequences.m_offset));
        {
            // CM2Model_HasSequenceId(M2Data*, id): its two arguments on the stack, `ret 8` (CM2Model::HasSequence calls it
            // at 0x00825F2F with ecx the model, unread).
            using HasIdFn = bool(__stdcall*)(const M2Data*, uint32_t);
            const auto hasId = reinterpret_cast<HasIdFn>(uintptr_t(0x00825E00));
            uint64_t past = 0, found = 0;
            for (uint32_t i = 0; i < data.m_sequences.m_count; ++i)
            {
                if (sequences[i].m_id <= 505 || sequences[i].m_variationIndex != 0)
                    continue;
                ++past;
                const bool f = hasId(&data, sequences[i].m_id);
                found += f;
                if (!f)
                    std::printf("SEQUENCE PAST 505 NOT FOUND %s: %u\n", m.shared->m_fileName, sequences[i].m_id);
            }
            t.retailIdModels += past != 0;
            t.retailIds += past;
            t.retailIdsFound += found;
            if (past && std::getenv("WXL_STOCK_TRACE"))
                std::printf("  %s: %llu sequences past 505, %llu found\n", m.shared->m_fileName, (unsigned long long)past, (unsigned long long)found);
        }
        using LoadSequenceFn = CM2SequenceLoad*(__fastcall*)(CM2Shared*, void*, uint16_t);
        const auto loadSequence = reinterpret_cast<LoadSequenceFn>(off::CM2Shared::CancelAllDeferredSequences::CM2Shared::LoadLowPrioritySequence);
        Lay(kSequenceGroup, true);
        for (uint32_t i = 0; i < data.m_sequences.m_count; ++i)
        {
            if (sequences[i].m_flags & 0x30)
                continue; // embedded, or read with an alias already
            ++t.streamed;
            if (std::getenv("WXL_STOCK_TRACE"))
                std::printf("  sequence %u\n", i);
            CM2SequenceLoad* load = loadSequence(m.shared, nullptr, static_cast<uint16_t>(i));
            if (!load)
                continue;
            ++t.streamedNamed;
            // Its playbacks' list as Wow.exe makes it (CM2Shared::LoadLowPrioritySequence 0x0083DA5D-0x0083DA6B): link
            // offset 0, the terminator's previous link itself, its next itself | 1; CM2Model::SetBoneSequenceDeferred
            // reads the terminator to queue a playback (0x00831DB9).
            {
                uint32_t words[3];
                std::memcpy(words, reinterpret_cast<const uint8_t*>(load) + 0x14, 12);
                const auto terminator = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(load) + 0x18);
                t.loadListsRight += words[0] == 0 && words[1] == terminator && words[2] == (terminator | 1);
            }
            CAsyncObject* object = load->m_asyncObject;
            const uint32_t size = object->m_size;
            ReadObject(object, 0);
            uint8_t* buffer = static_cast<uint8_t*>(object->m_buffer);
            reinterpret_cast<CallbackFn>(object->m_userPostloadCallback)(object->m_userArg);
            if (!(sequences[i].m_flags & 0x20))
                continue;
            ++t.streamedParsed;
            t.parentStreamedParsed += side->skeleton && side->skeleton->ownSequences && i >= side->skeleton->ownSequences;
            const bind::AnimChunks chunks = bind::SplitAnim({buffer, size});
            t.streamedInChunk += BonesIn(data, i, chunks.bones, t.streamedArrays);
            // Compressed gravity: the sequence's keys read as the client's gravity once its file is parsed.
            for (uint32_t p = 0; side->extras && p < side->extras->particles; ++p)
            {
                const bind::ParticleExtra& e = side->extras->particle[p];
                if (!e.compressedGravity || i >= e.gravity.m_sequenceKeys.m_count)
                    continue;
                const M2Particle& record = wxl_modern_m2::format::ParticleAt(&data.m_particles, p);
                const auto& track = *reinterpret_cast<const M2Track_float*>(reinterpret_cast<const uint8_t*>(&record) + 0x84);
                const auto* inner = reinterpret_cast<const uint32_t*>(static_cast<uintptr_t>(track.m_sequenceKeys.m_offset));
                const auto* outer = reinterpret_cast<const uint32_t*>(static_cast<uintptr_t>(e.gravity.m_sequenceKeys.m_offset));
                ++t.streamedGravity;
                bool same = outer[2 * i] == inner[2 * i];
                const auto* raw = reinterpret_cast<const uint32_t*>(static_cast<uintptr_t>(inner[2 * i + 1]));
                const auto* got = reinterpret_cast<const float*>(static_cast<uintptr_t>(outer[2 * i + 1]));
                for (uint32_t k = 0; same && k < inner[2 * i]; ++k)
                {
                    bool sideways = false;
                    same = got[k] == bind::CompressedGravity(raw[k], sideways);
                }
                t.streamedGravityWrong += !same;
            }
        }
        Lay(kSequenceGroup, false);
    }

    /// The skeleton, parent and streamed sequence totals of the newer models, each held to its rule.
    void ReportSkeletons(const Totals& t)
    {
        std::printf("skeletons: %llu models of a SKID, %llu read with them (%.1f MB), %llu with only pointers relocated into their "
                    "chunks; streamed sequences: %llu, %llu named by AFID, %llu parsed, %llu with every bone key array (%llu) in "
                    "their file's bone chunk\n",
                    (unsigned long long)t.skeletons, (unsigned long long)t.skeletonsRead, t.skeletonBytes / 1e6,
                    (unsigned long long)t.skeletonsRelocated, (unsigned long long)t.streamed, (unsigned long long)t.streamedNamed,
                    (unsigned long long)t.streamedParsed, (unsigned long long)t.streamedInChunk, (unsigned long long)t.streamedArrays);
        Check(t.skeletonsRelocated == t.skeletonsRead, "every skeleton read relocated only its pointers, the model's arrays its chunks'");
        std::printf("skeleton parents (SKPD): %llu models given their parent's sequences, %llu with every sequence and every bone "
                    "table entry (%llu) the one of its file; %llu sequences of a parent, %llu of them streamed and parsed from the "
                    "parent's key files; %llu skeletons whose parent was not used\n",
                    (unsigned long long)t.composed, (unsigned long long)t.composedRight, (unsigned long long)t.composedEntries,
                    (unsigned long long)t.parentSequences, (unsigned long long)t.parentStreamedParsed, (unsigned long long)t.parentsUnused);
        Check(t.composedRight == t.composed, "every model given its skeleton's parent's sequences holds each file's own entries");
        std::printf("sequences past 505: %llu models hold some, %llu sequences (first variations), %llu found by Wow.exe's own lookup "
                    "(CM2Model_HasSequenceId)\n",
                    (unsigned long long)t.retailIdModels, (unsigned long long)t.retailIds, (unsigned long long)t.retailIdsFound);
        Check(t.retailIdsFound == t.retailIds, "every sequence past 505 of a newer model is found by Wow.exe's lookup, as RetailAnimationIds asks it");
        std::printf("streamed compressed gravity: %llu particle tracks read once their sequence's file is, %llu wrong\n",
                    (unsigned long long)t.streamedGravity, (unsigned long long)t.streamedGravityWrong);
        Check(t.streamedGravityWrong == 0, "every streamed sequence's compressed gravity read as the client's once its file is");
        Check(t.loadListsRight == t.streamedNamed, "every sequence load's playbacks list made empty as Wow.exe makes it");
        Check(t.streamedParsed == t.streamedNamed && t.streamedInChunk == t.streamedParsed,
              "every streamed sequence named by AFID parsed, its bones' keys inside its file's bone chunk");
    }
