// SPDX-License-Identifier: GPL-3.0-or-later
// The native stock test's parsed models: the client's entry points, one shared model loaded and parsed through them,
// the buffers compared as relocated, a newer model's particle and camera digest, the totals and the skin set-up.

#pragma once

    using LoadFn = int32_t(__fastcall*)(CM2Shared*, void*, SFileImpl*, int32_t, CAaBox*);
    using FinishFn = int32_t(__fastcall*)(CM2Shared*, void*);
    using CtorFn = void(__fastcall*)(CM2Shared*, void*, CM2Cache*);
    using SkinFn = int32_t(__fastcall*)(CM2Shared*, void*, uint32_t);
    using LoadSkinFn = int32_t(__fastcall*)(CM2Shared*, void*, uint32_t);
    using CallbackFn = void(__cdecl*)(void*);

    /// One shared model as CM2Cache::CreateShared makes it, loaded and parsed through Wow.exe's entry points.
    struct Model
    {
        std::unique_ptr<uint8_t[]> memory = std::make_unique<uint8_t[]>(sizeof(CM2Shared));
        CM2Shared* shared = reinterpret_cast<CM2Shared*>(memory.get());
        FakeFile file;
        int loaded = 0, parsed = 0;

        Model(CM2Cache* cache, const std::vector<uint8_t>& bytes, const char* name)
        {
            std::memset(memory.get(), 0, sizeof(CM2Shared));
            reinterpret_cast<CtorFn>(off::CM2Shared::ctor)(shared, nullptr, cache);
            file.bytes = &bytes;
            loaded = reinterpret_cast<LoadFn>(off::CM2Shared::Load)(shared, nullptr, reinterpret_cast<SFileImpl*>(&file), 0, nullptr);
            std::snprintf(shared->m_fileName, sizeof shared->m_fileName, "%s", name);
            if (loaded && shared->m_asyncObject)
            {
                // The read is done: the client's post-load callback (destroys the read, parses).
                auto* object = shared->m_asyncObject;
                reinterpret_cast<CallbackFn>(object->m_userPostloadCallback)(object->m_userArg);
                parsed = (shared->m_flags & 1) != 0;
            }
        }
        void Destroy() { reinterpret_cast<FinishFn>(off::CM2Shared::CancelAllDeferredSequences::CM2Shared::dtor)(shared, nullptr); }
    };

    /// Whether two buffers parsed alike are the same: dwords equal, or pointers to the same offset of each.
    bool SameRelocated(const uint8_t* a, const uint8_t* b, uint32_t size, uint32_t delta)
    {
        for (uint32_t i = 0; i + 4 <= size; i += 4)
        {
            uint32_t wa, wb;
            std::memcpy(&wa, a + i, 4);
            std::memcpy(&wb, b + i, 4);
            if (wa != wb && wa - wb != delta)
                return false;
        }
        return std::memcmp(a + (size & ~3u), b + (size & ~3u), size & 3) == 0;
    }

    /// The same, for buffers compared where they were parsed.
    bool SameRelocated(const uint8_t* a, const uint8_t* b, uint32_t size)
    {
        return SameRelocated(a, b, size, static_cast<uint32_t>(reinterpret_cast<uintptr_t>(a) - reinterpret_cast<uintptr_t>(b)));
    }

    /// Two parsed models the same, the combos the skin set-up moved into arrays of their own (model flags 0x20,
    /// 0x40) compared by content.
    bool SameModel(const CM2Shared& sa, const CM2Shared& sb)
    {
        const auto* a = reinterpret_cast<const uint8_t*>(sa.m_data);
        const auto* b = reinterpret_cast<const uint8_t*>(sb.m_data);
        std::vector<uint8_t> copy(b, b + sb.m_fileSize);
        const uint32_t flags = sa.m_data->m_flags;
        if (flags != sb.m_data->m_flags)
            return false;
        for (const auto& [flag, at] : {std::pair<uint32_t, uint32_t>{0x20, 0x80}, {0x40, 0x98}})
        {
            if (!(flags & flag))
                continue;
            uint32_t count, pa, pb;
            std::memcpy(&count, a + at, 4);
            std::memcpy(&pa, a + at + 4, 4);
            std::memcpy(&pb, b + at + 4, 4);
            if (std::memcmp(reinterpret_cast<const void*>(static_cast<uintptr_t>(pa)),
                            reinterpret_cast<const void*>(static_cast<uintptr_t>(pb)), 2 * count) != 0)
                return false;
            std::memcpy(copy.data() + at + 4, &pa, 4); // the arrays agree: their pointers stand for each other
        }
        const uint32_t delta = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(a) - reinterpret_cast<uintptr_t>(b));
        for (uint32_t i = 0; i + 4 <= sa.m_fileSize; i += 4)
        {
            uint32_t wa, wb;
            std::memcpy(&wa, a + i, 4);
            std::memcpy(&wb, copy.data() + i, 4);
            if (wa != wb && wa - wb != delta)
                return false;
        }
        return true;
    }

    bool SameFields(const CM2Shared& a, const CM2Shared& b)
    {
        return a.m_flags == b.m_flags && a.m_fileSize == b.m_fileSize && a.m_lowPrioritySequenceCapacity ==
               b.m_lowPrioritySequenceCapacity && a.m_billboardBoneCount == b.m_billboardBoneCount &&
               a.m_maxInstances == b.m_maxInstances && a.m_instances == b.m_instances;
    }

    std::vector<uint8_t> ReadAll(const std::string& path)
    {
        std::vector<uint8_t> out;
        if (FILE* f = std::fopen(path.c_str(), "rb"))
        {
            std::fseek(f, 0, SEEK_END);
            out.resize(static_cast<size_t>(std::ftell(f)));
            std::fseek(f, 0, SEEK_SET);
            if (std::fread(out.data(), 1, out.size(), f) != out.size())
                out.clear();
            std::fclose(f);
        }
        return out;
    }

    /// The particle and camera digest of a newer model: what the natives read, against the file read here.
    struct Digest
    {
        uint64_t particles = 0, recordsWrong = 0, gravityKeys = 0, gravityWrong = 0, sideways = 0, zFromExp = 0,
                 zWrong = 0, multiTexture = 0, texturesOut = 0, blend7 = 0, cameras = 0, camerasWrong = 0, fovKeyed = 0,
                 sequences = 0, blendWrong = 0, extrasBytes = 0;
    };
    Digest g_digest;

    uint32_t U32At(std::span<const uint8_t> b, size_t at)
    {
        uint32_t v = 0;
        if (at + 4 <= b.size())
            std::memcpy(&v, b.data() + at, 4);
        return v;
    }

    /// Checks every particle, camera and sequence of a parsed newer model against its file (`block` the file's
    /// MD20 block, offsets).
    void DigestModel(const CM2Shared& shared, std::span<const uint8_t> file)
    {
        namespace bind = wxl_modern_m2::bind;
        Digest& d = g_digest;
        const std::span<const uint8_t> block = wxl_modern_m2::format::ModelBlock(file);
        M2Data* data = shared.m_data;
        const auto* parsed = reinterpret_cast<const uint8_t*>(data);
        const wxl_modern_m2::bind::ModelSide* side = wxl_modern_m2::bind::FindModel(&shared);
        if (side && side->extras)
            d.extrasBytes += side->extras->bytes;
        wxl::formats::Chunk exp2;
        const bool hasExp2 = wxl::formats::Chunks(file).Find(wxl::formats::Tag("EXP2", wxl::formats::TagOrder::AsRead), exp2);
        const uint32_t particles = U32At(block, 0x128), at = U32At(block, 0x12C);
        for (uint32_t i = 0; i < particles; ++i)
        {
            ++d.particles;
            const uint32_t rec = at + 0x1EC * i;
            M2Particle& p = wxl_modern_m2::format::ParticleAt(&data->m_particles, i);
            d.recordsWrong += reinterpret_cast<const uint8_t*>(&p) != parsed + rec;
            const uint32_t flags = U32At(block, rec + 4);
            // Compressed gravity: every key the client animates is the file's key read as its gravity.
            if (flags & 0x800000)
            {
                M2Track_float& g = bind::GravityTrack(&shared, i, p);
                const uint32_t outer = U32At(block, rec + 0x84 + 12), outerAt = U32At(block, rec + 0x84 + 16);
                d.gravityWrong += g.m_sequenceKeys.m_count != outer;
                const auto* values = reinterpret_cast<const uint32_t*>(static_cast<uintptr_t>(g.m_sequenceKeys.m_offset));
                const auto* sequenceList = reinterpret_cast<const M2Sequence*>(static_cast<uintptr_t>(data->m_sequences.m_offset));
                for (uint32_t j = 0; j < outer && j < g.m_sequenceKeys.m_count; ++j)
                {
                    // A streamed sequence's keys come with its file: none until then (checked after it is read).
                    if (j < data->m_sequences.m_count && !(sequenceList[j].m_flags & 0x20) && g.m_loopIndex == 0xFFFF)
                    {
                        d.gravityWrong += values[2 * j] != 0;
                        continue;
                    }
                    const uint32_t keys = U32At(block, outerAt + 8 * j), keysAt = U32At(block, outerAt + 8 * j + 4);
                    const auto* got = reinterpret_cast<const float*>(static_cast<uintptr_t>(values[2 * j + 1]));
                    d.gravityWrong += values[2 * j] != keys;
                    for (uint32_t k = 0; k < keys && values[2 * j] == keys; ++k)
                    {
                        const uint32_t raw = U32At(block, keysAt + 4 * k);
                        const float x = static_cast<int8_t>(raw & 0xFF) / 128.0f, y = static_cast<int8_t>(raw >> 8 & 0xFF) / 128.0f;
                        float z = std::sqrt(std::max(0.0f, 1.0f - x * x - y * y)), m = static_cast<int16_t>(raw >> 16) * 0.04238648f;
                        if (m < 0)
                            z = -z, m = -m;
                        ++d.gravityKeys;
                        d.sideways += (raw & 0xFFFF) != 0;
                        d.gravityWrong += std::fabs(got[k] - (-z * m)) > 1e-5f * (1.0f + std::fabs(m));
                    }
                }
            }
            // The source height: EXP2's entry when the model has the chunk.
            if (hasExp2)
            {
                const uint32_t count = U32At(exp2.data, 0), entries = U32At(exp2.data, 4);
                if (i < count)
                {
                    float z;
                    std::memcpy(&z, exp2.data.data() + entries + 0x1C * i, 4);
                    const wxl_modern_m2::bind::ParticleExtra* e = bind::ExtraOf(&shared, i);
                    ++d.zFromExp;
                    d.zWrong += !e || !e->hasZSource || e->zSource != z;
                }
            }
            d.multiTexture += (flags & 0x10000000) != 0;
            d.texturesOut += bind::ParticleTexture(&shared, p) >= std::max<uint32_t>(1, data->m_textures.m_count);
            if (p.m_blendMode == 7)
                d.blend7 += bind::ParticleBlend(&shared, 7) == 4;
        }
        // Cameras: the client's layout read from the newer record.
        const uint32_t cameras = U32At(block, 0x110), camerasAt = U32At(block, 0x114);
        for (uint32_t i = 0; i < cameras; ++i)
        {
            ++d.cameras;
            M2Camera local{};
            const M2Camera* c = bind::CameraAt(&shared, data, i, local);
            const uint32_t rec = camerasAt + 0x74 * i;
            bool same = c == &local && std::memcmp(&c->m_farClip, parsed + rec + 4, 8) == 0 &&
                        std::memcmp(&c->m_positions, parsed + rec + 0x0C, 0x14) == 0 &&
                        std::memcmp(&c->m_targetPositions, parsed + rec + 0x2C, 0x14) == 0 &&
                        std::memcmp(&c->m_roll, parsed + rec + 0x4C, 0x14) == 0;
            d.camerasWrong += !same;
            d.fovKeyed += c->m_fieldOfView != bind::kDefaultFov;
        }
        // Blend times: in and out from the file's two halves.
        const uint32_t sequences = U32At(block, 0x1C), sequencesAt = U32At(block, 0x20);
        for (uint32_t i = 0; i < sequences; ++i)
        {
            ++d.sequences;
            const uint32_t in = U32At(block, sequencesAt + 0x40 * i + 0x1C) & 0xFFFF;
            const auto* s = reinterpret_cast<const M2Sequence*>(parsed + sequencesAt) + i;
            const uint32_t prev = i ? i - 1 : 0xFFFF;
            const uint32_t out = i ? U32At(block, sequencesAt + 0x40 * (i - 1) + 0x1E) & 0xFFFF : 0;
            d.blendWrong += bind::BlendTime(*data, *s, prev) != std::max(in, out);
        }
    }

    struct Totals
    {
        int models = 0, same = 0, loaded = 0, refused = 0, skins = 0, skinsSame = 0, skinRefused = 0, overBudget = 0;
        int notRelocation = 0, leaks = 0, textures = 0, texturesSame = 0, names = 0, namesSame = 0;
        int readers = 0, readersSame = 0;                     // the merged-layer readers on a client model
        uint64_t effect0 = 0, effect0Counted = 0; // newer batches of shader 0x8000
        int64_t shadowChange = 0; // shadow batches the natives gather less Wow.exe's (effect 0 in, hidden fades out)
        uint64_t sectionsZero = 0, sectionsFilled = 0, sectionsLeftZero = 0, modelsTold = 0; // bone influences
        uint64_t fadeBatches = 0, fadeHidden = 0, fadeHiddenWhenOff = 0, fadeModels = 0, fadeModelsTold = 0; // fades
        uint64_t clientHidden = 0; // client batches HideFadeEffects would leave out (none)
        uint64_t skinsSplit = 0, splitBytes = 0, mostParts = 0; // the palette split
        std::map<uint32_t, std::map<std::string, uint64_t>> effects; // newer effect n -> the effect drawn, batches
        split_check::Totals split;
        uint64_t fileBytes = 0, keptBytes = 0;
        uint32_t largestBuffer = 0; // the largest buffer a newer model asked of the client's allocator (AllocA16)
        std::string largestModel;   // and the model that asked
        // Skeleton files (SKID) and streamed sequences (.anim by AFID).
        uint64_t skeletons = 0, skeletonsRead = 0, skeletonsRelocated = 0, skeletonBytes = 0;
        // Skeletons whose parent (SKPD) gave the model its sequences: how many, how many with every sequence and every
        // table entry the one of its file, the sequences and entries looked at, the parent's streamed ones parsed.
        uint64_t composed = 0, composedRight = 0, parentSequences = 0, composedEntries = 0, parentStreamedParsed = 0;
        uint64_t parentsUnused = 0; // skeletons naming a parent that was not used (each printed with its reason)
        uint64_t streamed = 0, streamedNamed = 0, streamedParsed = 0, streamedInChunk = 0, streamedArrays = 0;
        uint64_t streamedGravity = 0, streamedGravityWrong = 0, loadListsRight = 0, decalsMade = 0;
        uint64_t splitCopies = 0, copiesOfOrigin = 0, fadeCopies = 0;
        // Sequences past the client's 505 (retail's AnimationData ids): the models holding some, the sequences
        // (first variations), and those Wow.exe's own lookup finds (CM2Model_HasSequenceId 0x00825E00, what
        // CM2Model::HasSequence and CM2Model::SequenceFallbackById ask before any fallback).
        uint64_t retailIdModels = 0, retailIds = 0, retailIdsFound = 0;
    };

    /// The skin set-up by Wow.exe's FinishLoadingSkinProfile on a parsed model: its result, the skin and model
    /// buffers, and the effects each batch got (by name).
    struct SkinRun
    {
        int result = 0;
        std::vector<uint8_t> skin;
        std::vector<std::string> effects, passes;
        uint32_t maxInstances = 0;
        uintptr_t at = 0; // where the skin was parsed
    };

    /// Two skin runs' buffers, compared as parsed where they were.
    bool SameSkin(const SkinRun& a, const SkinRun& b)
    {
        return a.skin.size() == b.skin.size() &&
               SameRelocated(a.skin.data(), b.skin.data(), static_cast<uint32_t>(a.skin.size()), static_cast<uint32_t>(a.at - b.at));
    }

    SkinRun SetUpSkin(Model& m, const std::vector<uint8_t>& skinFile)
    {
        SkinRun run;
        g_passes.clear();
        g_effects.clear(); // each run makes its effects anew, as a fresh client would
        g_effectNames.clear();
        uint8_t* skin = static_cast<uint8_t*>(AllocA16(static_cast<uint32_t>(skinFile.size()), nullptr, 0));
        std::memcpy(skin, skinFile.data(), skinFile.size());
        m.shared->m_skinData = reinterpret_cast<M2SkinProfile*>(skin);
        run.result = reinterpret_cast<SkinFn>(off::CM2Shared::FinishLoadingSkinProfile)(m.shared, nullptr,
                                                                                      static_cast<uint32_t>(skinFile.size()));
        run.skin.assign(skin, skin + skinFile.size());
        run.at = reinterpret_cast<uintptr_t>(skin);
        run.maxInstances = m.shared->m_maxInstances;
        if (run.result && m.shared->m_effects)
            for (uint32_t i = 0; i < m.shared->m_skinData->m_batches.m_count; ++i)
            {
                const auto it = g_effectNames.find(m.shared->m_effects[i]);
                run.effects.push_back(it == g_effectNames.end() ? "<none>" : it->second);
            }
        run.passes = g_passes;
        return run;
    }
