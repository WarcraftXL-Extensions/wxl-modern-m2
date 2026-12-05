// SPDX-License-Identifier: GPL-3.0-or-later
// The native stock test's client models: the merged-layer readers, one client model through Wow.exe's functions and through the natives, and the relocation check of a newer model's block.

#pragma once

    // ---- the readers of the merged-layer mark, on a model of a shared one with every section shown ----

    struct Readers
    {
        uint32_t geometry = 0, combinable = 0, primitives = 0, untextured = 0, textured = 0;
        bool operator==(const Readers&) const = default;
    };

    void __fastcall NoAnimateSM(CM2Model*, void*) {}
    uint32_t __cdecl BatchingCacheFlags() { return 0x28; } // shaders and doodad batching

    using CountFn = uint32_t(__fastcall*)(CM2Model*, void*);
    using GatherFn = void(__fastcall*)(CM2Model*, void*, CModelBatchList&, CModelBatchList&);

    /// The batch counters and the shadow gather on one model of `shared`: Wow.exe's own, or the natives.
    Readers RunReaders(CM2Shared* shared, bool native)
    {
        const M2Data& data = *shared->m_data;
        const M2SkinProfile& skin = *shared->m_skinData;
        uint32_t weightsUsed = data.m_textureWeights.m_count;
        for (uint32_t i = 0; i < data.m_textureWeightCombos.m_count; ++i)
            weightsUsed = std::max<uint32_t>(weightsUsed, reinterpret_cast<const uint16_t*>(data.m_textureWeightCombos.m_offset)[i] + 1u);
        std::vector<uint32_t> shown(skin.m_skinSections.m_count + 1, 1);
        std::vector<M2ModelColor> colors(data.m_colors.m_count + 1);
        for (M2ModelColor& c : colors)
            c.m_alphaTrack.m_currentValue = 1.0f;
        std::vector<M2ModelTrack_float> weights(weightsUsed + 1);
        for (M2ModelTrack_float& w : weights)
            w.m_currentValue = 1.0f;
        std::vector<M2ModelRibbon> ribbons(data.m_ribbons.m_count + 1);       // none shown
        std::vector<M2ModelParticle> particles(data.m_particles.m_count + 1); // none active
        auto memory = std::make_unique<uint8_t[]>(sizeof(CM2Model));
        std::memset(memory.get(), 0, sizeof(CM2Model));
        auto* model = reinterpret_cast<CM2Model*>(memory.get());
        model->m_fFlags = 0x11; // loaded, a doodad
        model->m_shared = shared;
        model->m_skinSections = shown.data();
        model->m_colors = colors.data();
        model->m_textureWeights = weights.data();
        model->m_ribbons = ribbons.data();
        model->m_particles = particles.data();
        model->m_alpha = 1.0f;
        model->m_effectiveAlpha = 1.0f;
        std::vector<CModelBatch> untextured(skin.m_batches.m_count + 1), textured(skin.m_batches.m_count + 1);
        CModelBatchList lists[2] = {{untextured.data(), 0, static_cast<uint32_t>(untextured.size())},
                                    {textured.data(), 0, static_cast<uint32_t>(textured.size())}};

        stock::Stub(off::CM2Model::AnimateSM, reinterpret_cast<const void*>(&NoAnimateSM));
        stock::Stub(off::M2GetCacheFlags, reinterpret_cast<const void*>(&BatchingCacheFlags));
        namespace nat = wxl_modern_m2::native;
        Readers r;
        r.geometry = native ? nat::CM2Model_GetNumGeometryBatches(model, nullptr)
                            : reinterpret_cast<CountFn>(off::CM2Model::GetNumGeometryBatches)(model, nullptr);
        r.combinable = native ? nat::CM2Model_GetNumCombinableDoodadBatches(model, nullptr)
                              : reinterpret_cast<CountFn>(off::CM2Model::GetNumCombinableDoodadBatches)(model, nullptr);
        r.primitives = native ? nat::CM2Model_GetNumPrimitives(model, nullptr)
                              : reinterpret_cast<CountFn>(off::CM2Model::GetNumPrimitives)(model, nullptr);
        if (native)
            nat::CM2Model_GatherModelBatchesShadowMap(model, nullptr, lists[0], lists[1]);
        else
            reinterpret_cast<GatherFn>(off::CM2Model::GatherModelBatchesShadowMap)(model, nullptr, lists[0], lists[1]);
        stock::Unstub(off::M2GetCacheFlags);
        stock::Unstub(off::CM2Model::AnimateSM);
        r.untextured = lists[0].m_count;
        r.textured = lists[1].m_count;
        return r;
    }

    /// A client's model through Wow.exe's functions and through the natives: the same in every respect.
    bool OneClientModel(CM2Cache* cache, const std::string& path, const std::vector<uint8_t>& bytes, Totals& t)
    {
        ++t.models;
        bool same = true;
        const auto skinFile = ReadAll(path.substr(0, path.size() - 3) + "00.skin");
        const bool verbose = std::getenv("WXL_STOCK_VERBOSE") != nullptr;

        Model a(cache, bytes, path.c_str());
        Lay(kLoadGroup, true);
        Model b(cache, bytes, path.c_str());
        Lay(kLoadGroup, false);
        if (verbose)
            std::printf("%s: loaded %d/%d parsed %d/%d\n", path.c_str(), a.loaded, b.loaded, a.parsed, b.parsed);
        same = same && a.loaded == b.loaded && a.parsed == b.parsed && SameFields(*a.shared, *b.shared) &&
               SameRelocated(reinterpret_cast<uint8_t*>(a.shared->m_data), reinterpret_cast<uint8_t*>(b.shared->m_data),
                             a.shared->m_fileSize);
        // Textures and the skin's name (Initialize leaves m_skinData null, then loads the skin).
        if (a.parsed && b.parsed)
        {
            ++t.textures;
            g_textures.clear();
            g_opened.clear();
            stock::Stub(off::CM2Shared::LoadSkinProfile, reinterpret_cast<const void*>(&NoSkin));
            stock::Unstub(off::CM2Shared::Initialize); // Wow.exe's own here; the parse above had the stand-in
            const int ia = WithoutDevice([&] { return reinterpret_cast<FinishFn>(off::CM2Shared::Initialize)(a.shared, nullptr); });
            stock::Stub(off::CM2Shared::Initialize, reinterpret_cast<const void*>(&InitializeStub));
            const auto texA = g_textures;
            if (verbose)
                std::printf("  stock Initialize %d, %zu textures\n", ia, texA.size());
            g_textures.clear();
            const int ib = WithoutDevice([&] { return NativeInitialize(b.shared); });
            stock::Unstub(off::CM2Shared::LoadSkinProfile);
            if (verbose)
                std::printf("  native Initialize %d, %zu textures\n", ib, g_textures.size());
            const bool texSame = ia == ib && texA == g_textures && SameFields(*a.shared, *b.shared);
            if (verbose)
                std::printf("  load same %d, textures same %d (%s | %s, %s | %s)\n", same, texSame, texA.empty() ? "" : texA.back().c_str(),
                            g_textures.empty() ? "" : g_textures.back().c_str(), texA.empty() ? "" : texA[0].c_str(),
                            g_textures.empty() ? "" : g_textures[0].c_str());
            t.texturesSame += texSame;
            same = same && texSame;
            // The skin name: Wow.exe's LoadSkinProfile asks the file layer for it with the client's name function, then
            // with its wrapper laid over it.
            ++t.names;
            g_opened.clear();
            reinterpret_cast<LoadSkinFn>(off::CM2Shared::LoadSkinProfile)(a.shared, nullptr, 0);
            Lay(kLoadGroup, true);
            const int nb = reinterpret_cast<LoadSkinFn>(off::CM2Shared::LoadSkinProfile)(b.shared, nullptr, 0);
            Lay(kLoadGroup, false);
            if (verbose)
                std::printf("  skin names %zu\n", g_opened.size());
            const bool nameSame = !nb && g_opened.size() == 2 && g_opened[0] == g_opened[1];
            t.namesSame += nameSame;
            same = same && nameSame;
        }
        if (a.parsed && b.parsed && !skinFile.empty())
        {
            ++t.skins;
            // Fixed function (the cache without shaders) rebuilds vertices; with shaders, effects.
            const SkinRun ra = SetUpSkin(a, skinFile);
            Lay(kSkinGroup, true);
            const SkinRun rb = SetUpSkin(b, skinFile);
            Lay(kSkinGroup, false);
            // The natives bound the instances by the skin's vertices too (an index shifted per instance stays within 16
            // bits): lower than Wow.exe's only for a skin of more vertices than indices.
            const uint32_t skinVertices = U32At(skinFile, 4);
            const uint32_t instances = skinVertices ? std::min(ra.maxInstances, std::max(1u, 0x10000u / skinVertices)) : ra.maxInstances;
            const bool skinSame = ra.result == rb.result && instances == rb.maxInstances && ra.effects == rb.effects &&
                                  ra.passes == rb.passes && SameSkin(ra, rb) && SameModel(*a.shared, *b.shared);
            if (verbose && !skinSame)
            {
                std::printf("  skin: result %d/%d instances %u/%u effects %zu/%zu passes %zu/%zu skin %d model %d\n", ra.result,
                            rb.result, ra.maxInstances, rb.maxInstances, ra.effects.size(), rb.effects.size(), ra.passes.size(),
                            rb.passes.size(), SameSkin(ra, rb),
                            SameModel(*a.shared, *b.shared));
                for (size_t i = 0; i < ra.effects.size() && i < rb.effects.size(); ++i)
                    if (ra.effects[i] != rb.effects[i])
                        std::printf("  effect %zu: %s / %s\n", i, ra.effects[i].c_str(), rb.effects[i].c_str());
                for (size_t i = 0; i < ra.passes.size() && i < rb.passes.size(); ++i)
                    if (ra.passes[i] != rb.passes[i])
                        std::printf("  pass %zu: %s / %s\n", i, ra.passes[i].c_str(), rb.passes[i].c_str());
            }
            t.skinsSame += skinSame;
            same = same && skinSame;
            if (ra.result)
            {
                ++t.readers;
                const M2SkinProfile& skin = *a.shared->m_skinData;
                for (uint32_t i = 0; i < skin.m_batches.m_count; ++i)
                    t.clientHidden += wxl_modern_m2::bind::HiddenFade(
                        *a.shared->m_data, reinterpret_cast<const M2Batch*>(skin.m_batches.m_offset)[i].m_shader);
                const bool readersSame = RunReaders(a.shared, false) == RunReaders(a.shared, true);
                if (verbose && !readersSame)
                    std::printf("  the merged-layer readers differ\n");
                t.readersSame += readersSame;
                same = same && readersSame;
            }
        }
        const int64_t live = g_liveA16;
        a.Destroy();
        Lay(kLoadGroup, true);
        b.Destroy();
        Lay(kLoadGroup, false);
        (void)live;
        t.same += same;
        return same;
    }

    /// Every dword of a newer model's block either the file's or the file's offset made a pointer into the block.
    bool OnlyRelocated(const std::vector<uint8_t>& file, const CM2Shared& s, bool skeleton = false, bool composed = false)
    {
        const std::span<const uint8_t> fromFile = wxl_modern_m2::format::ModelBlock(file);
        const auto* block = reinterpret_cast<const uint8_t*>(s.m_data);
        const auto base = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(block));
        uint32_t sequences, count;
        std::memcpy(&count, fromFile.data() + 0x1C, 4);
        std::memcpy(&sequences, fromFile.data() + 0x20, 4);
        const size_t sequencesEnd = sequences + static_cast<size_t>(count) * 0x40;
        // A model whose skeleton's parent gave it its sequences: each event's times table (0x1C in its record: count,
        // pointer) is its PEDC chunk's, past the block.
        uint32_t events, eventCount;
        std::memcpy(&eventCount, fromFile.data() + 0x100, 4);
        std::memcpy(&events, fromFile.data() + 0x104, 4);
        for (size_t i = 0; i + 4 <= fromFile.size(); i += 4)
        {
            uint32_t was, now;
            std::memcpy(&was, fromFile.data() + i, 4);
            std::memcpy(&now, block + i, 4);
            // The header's flags lose 0x20 and 0x40, the client's own bits, as on the client's own models; its
            // sequence reader sets 0x80 and clears 0x1 in a sequence's flags.
            if (i == 0x10 && now == (was & ~0x60u))
                continue;
            // The arrays a skeleton file holds (0 in the block): checked against its chunks by SkeletonRelocated.
            if (skeleton && was == 0 && ((i >= 0x14 && i < 0x3C) || (i >= 0xF0 && i < 0x100)))
                continue;
            if (composed && i >= events && i < events + static_cast<size_t>(eventCount) * 0x24 && (i - events) % 0x24 >= 0x1C)
                continue;
            if (i >= sequences && i < sequencesEnd && (i - sequences) % 0x40 == 0x0C && ((was ^ now) & ~0x81u) == 0)
                continue;
            if (was != now && now != base + was && now != 0)
            {
                if (std::getenv("WXL_STOCK_VERBOSE"))
                    std::printf("  dword 0x%zX: file %08X, parsed %08X (block %08X)\n", i, was, now, base);
                return false;
            }
        }
        // And every header array the readers meet is now the client's pointer into the block.
        bool arrays = true;
        wxl_modern_m2::format::Walk(wxl_modern_m2::format::FileKind::Model, std::span<const uint8_t>(file),
                                    [&](const wxl_modern_m2::format::Visit& v) {
            if (v.scope != wxl_modern_m2::format::Scope::Header || !v.handler)
                return;
            uint32_t offset, now;
            std::memcpy(&offset, fromFile.data() + v.tag + 4, 4);
            std::memcpy(&now, block + v.tag + 4, 4);
            arrays = arrays && now == base + offset;
        });
        return arrays;
    }
