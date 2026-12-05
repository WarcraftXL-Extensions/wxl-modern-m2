// SPDX-License-Identifier: GPL-3.0-or-later
// The native stock test's newer models: one newer model through the natives, the models of a folder, a made-up model, and the entry points of the model runs.

#pragma once

    /// A newer model through the natives: loaded (or refused with a reason), only pointers relocated, its buffer
    /// within the file + 16 bytes, its skin set up, everything freed with it.
    void OneNewerModel(CM2Cache* cache, const std::string& path, const std::vector<uint8_t>& bytes, Totals& t)
    {
        ++t.models;
        const int64_t live = g_liveA16;
        g_largestA16 = 0;
        if (std::getenv("WXL_STOCK_TRACE"))
            std::printf("model %s\n", path.c_str());
        OfferFiles(path, std::span<const uint8_t>(bytes));
        Lay(kLoadGroup, true);
        Model m(cache, bytes, path.c_str());
        if (!m.parsed)
        {
            ++t.refused;
            m.Destroy();
            Lay(kLoadGroup, false);
            t.leaks += g_liveA16 != live;
            return;
        }
        ++t.loaded;
        t.fileBytes += bytes.size();
        t.keptBytes += g_largestA16;
        // The budget: the model's buffer (+ 16), or its skeleton file read as it is.
        const wxl_modern_m2::bind::ModelSide* skelSide = wxl_modern_m2::bind::FindModel(m.shared);
        const uint32_t skelLargest = [&] {
            uint32_t n = 0;
            for (uint32_t f = 0; skelSide && skelSide->skeleton && f < skelSide->skeleton->count; ++f)
                n = std::max(n, skelSide->skeleton->files[f].size);
            return n;
        }();
        // (A parent that could not be used was read whole, then handed back: the largest of such a model.)
        const bool parentUnused = skelSide && skelSide->skeleton && !skelSide->skeleton->ownSequences &&
                                  wxl_modern_m2::bind::ParentSkeletonId(skelSide->skeleton->files[0].File()) != 0;
        t.overBudget += g_largestA16 > bytes.size() + 16 && g_largestA16 != skelLargest && !parentUnused;
        if (!OnlyRelocated(bytes, *m.shared, skelSide && skelSide->skeleton, skelSide && skelSide->skeleton && skelSide->skeleton->ownSequences))
        {
            ++t.notRelocation;
            if (t.notRelocation <= 5)
                std::printf("NOT ONLY RELOCATED %s\n", path.c_str());
        }
        if (wxl_modern_m2::bind::ModelSide* side = wxl_modern_m2::bind::FindModel(m.shared))
            side->bones = 64; // the D3D9 device's budget: 256 vertex constants
        DigestModel(*m.shared, std::span<const uint8_t>(bytes));
        SkeletonAndSequences(m, bytes, t);
        t.keptBytes += [&] { const auto* s = wxl_modern_m2::bind::FindModel(m.shared); return s && s->extras ? s->extras->bytes : 0u; }();
        // Textures by TXID, the skin by SFID.
        ++t.textures;
        g_textures.clear();
        stock::Stub(off::CM2Shared::LoadSkinProfile, reinterpret_cast<const void*>(&NoSkin));
        const int init = WithoutDevice([&] { return NativeInitialize(m.shared); });
        stock::Unstub(off::CM2Shared::LoadSkinProfile);
        const std::span<const uint8_t> txid = [&] {
            wxl::formats::Chunk c;
            return wxl::formats::Chunks(std::span<const uint8_t>(bytes)).Find(wxl::formats::Tag("TXID", wxl::formats::TagOrder::AsRead), c)
                       ? c.data : std::span<const uint8_t>{};
        }();
        bool named = init == 1 && g_textures.size() == m.shared->m_data->m_textures.m_count;
        for (uint32_t i = 0; named && i < g_textures.size(); ++i)
        {
            uint32_t id = 0;
            if (txid.size() >= 4 * (i + 1))
                std::memcpy(&id, txid.data() + 4 * i, 4);
            named = g_textures[i] == (id ? "byid\\" + std::to_string(id) + ".blp" : "<solid 4294967295>");
        }
        t.texturesSame += named;
        if (wxl_modern_m2::bind::ModelSide* side = wxl_modern_m2::bind::FindModel(m.shared))
            side->bones = 64; // Initialize set it from the cache's flags; the test's cache has no device
        ++t.names;
        g_opened.clear();
        reinterpret_cast<LoadSkinFn>(off::CM2Shared::LoadSkinProfile)(m.shared, nullptr, 0); // its name's wrapper laid
        uint32_t sfid0 = 0;
        {
            wxl::formats::Chunk c;
            if (wxl::formats::Chunks(std::span<const uint8_t>(bytes)).Find(wxl::formats::Tag("SFID", wxl::formats::TagOrder::AsRead), c) &&
                c.data.size() >= 4)
                std::memcpy(&sfid0, c.data.data(), 4);
        }
        t.namesSame += g_opened.size() == 1 && g_opened[0] == "byid\\" + std::to_string(sfid0) + ".skin";
        const auto skinFile = ReadAll(path.substr(0, path.size() - 3) + "00.skin");
        if (!skinFile.empty())
        {
            ++t.skins;
            Lay(kSkinGroup, true);
            const SkinRun r = SetUpSkin(m, skinFile);
            Lay(kSkinGroup, false);
            if (!r.result)
                ++t.skinRefused;
            else
            {
                t.skinsSame += r.maxInstances >= 1 &&
                               std::count(r.effects.begin(), r.effects.end(), std::string("<none>")) == 0;
                // The palette split: each split section given back by its parts, none past the palette.
                if (const wxl_modern_m2::bind::ModelSide* side = wxl_modern_m2::bind::FindModel(m.shared); side && side->split)
                {
                    const uint8_t* file = skinFile.data();
                    auto fileArray = [&](uint32_t at) { uint32_t offset; std::memcpy(&offset, file + at + 4, 4); return file + offset; };
                    ++t.skinsSplit;
                    t.splitBytes += side->split->bytes;
                    for (uint32_t i = 0; i < side->split->sectionCount; ++i)
                        t.mostParts = std::max<uint64_t>(t.mostParts, side->split->sections[i].parts);
                    // Each batch of the split skin and the skin batch it stands for (the edge fade's ordinal): itself,
                    // or for a part's copy the batch it was copied from, equal but for its section (and, before
                    // version 274, its geoset index); a copy of an edge-fade batch (flags2 0x8) counted.
                    {
                        const auto* all = reinterpret_cast<const M2Batch*>(m.shared->m_skinData->m_batches.m_offset);
                        const uint32_t own = [&] { uint32_t n = 0; std::memcpy(&n, skinFile.data() + 0x24, 4); return n; }();
                        for (uint32_t i = own; i < m.shared->m_skinData->m_batches.m_count; ++i)
                        {
                            const M2Batch* origin = wxl_modern_m2::bind::OriginOf(side->split, all + i);
                            ++t.splitCopies;
                            M2Batch a = all[i], b = origin ? *origin : M2Batch{};
                            a.m_skinSectionIndex = b.m_skinSectionIndex;
                            if (m.shared->m_data->m_version < 274)
                                a.m_geosetIndex = b.m_geosetIndex;
                            t.copiesOfOrigin += origin && origin < all + own && std::memcmp(&a, &b, sizeof(M2Batch)) == 0;
                            t.fadeCopies += origin && (origin->m_geosetIndex & 0x8) && m.shared->m_data->m_version >= 274;
                        }
                    }
                    split_check::Check(*m.shared->m_data, *m.shared->m_skinData, *side->split,
                                       reinterpret_cast<const uint16_t*>(fileArray(0x04)), reinterpret_cast<const ubyte4*>(fileArray(0x14)),
                                       reinterpret_cast<const uint16_t*>(fileArray(0x0C)), reinterpret_cast<const M2SkinSection*>(fileArray(0x1C)),
                                       reinterpret_cast<const uint16_t*>(static_cast<uintptr_t>(side->split->originalCombos)), side->bones, t.split);
                }
                // Bone influences: the file's 0s given the vertices' own, in the skin and in the shared copy.
                const M2SkinProfile& skin = *m.shared->m_skinData;
                uint32_t zero = 0;
                for (uint32_t i = 0; i < skin.m_skinSections.m_count; ++i)
                {
                    // The file's own sections (a split adds its later parts after them).
                    uint32_t fileCount = 0, fileSections = 0;
                    std::memcpy(&fileCount, skinFile.data() + 0x1C, 4);
                    std::memcpy(&fileSections, skinFile.data() + 0x20, 4);
                    const uint16_t now = reinterpret_cast<const M2SkinSection*>(skin.m_skinSections.m_offset)[i].m_boneInfluences;
                    const uint16_t copy = m.shared->m_skinSections[i].m_boneInfluences;
                    t.sectionsLeftZero += now == 0 || copy == 0;
                    if (i >= fileCount)
                        continue;
                    uint16_t inFile = 0;
                    std::memcpy(&inFile, skinFile.data() + fileSections + 48 * i + 0x10, 2);
                    zero += inFile == 0;
                    t.sectionsFilled += inFile == 0 && now >= 1 && copy == now;
                }
                t.sectionsZero += zero;
                if (const wxl_modern_m2::bind::ModelSide* side = wxl_modern_m2::bind::FindModel(m.shared))
                    t.modelsTold += zero && (side->told & wxl_modern_m2::bind::kNoteInfluences);
                // Effect 0 (shader 0x8000): counted and shadowed by the natives where Wow.exe leaves it out.
                for (uint32_t i = 0; i < skin.m_batches.m_count; ++i)
                    t.effect0 += reinterpret_cast<const M2Batch*>(skin.m_batches.m_offset)[i].m_shader == 0x8000;
                // Projected decals (version 274, flags2 0x2): no more after the palette split than the file's sections
                // give (a part draws its section's batches, their flags kept); none where the file has none.
                {
                    uint32_t fileBatches = 0, fileBatchesAt = 0, inFile = 0, now = 0;
                    std::memcpy(&fileBatches, skinFile.data() + 0x24, 4);
                    std::memcpy(&fileBatchesAt, skinFile.data() + 0x28, 4);
                    for (uint32_t i = 0; i < fileBatches; ++i)
                        inFile += wxl_modern_m2::format::ProjectedDecal(*m.shared->m_data,
                                                                      reinterpret_cast<const M2Batch*>(skinFile.data() + fileBatchesAt)[i]);
                    for (uint32_t i = 0; i < skin.m_batches.m_count; ++i)
                        now += wxl_modern_m2::format::ProjectedDecal(*m.shared->m_data, reinterpret_cast<const M2Batch*>(skin.m_batches.m_offset)[i]);
                    t.decalsMade += inFile == 0 && now != 0;
                }
                // Each newer effect id and the effect the client was given for it.
                for (uint32_t i = 0; i < skin.m_batches.m_count && i < r.effects.size(); ++i)
                {
                    const uint16_t shader = reinterpret_cast<const M2Batch*>(skin.m_batches.m_offset)[i].m_shader;
                    if (shader & 0x8000)
                        ++t.effects[shader & 0x7FFFu][r.effects[i]];
                }
                // Edge and depth fades: left out while HideFadeEffects is on, drawn when it is off, told once.
                namespace bind = wxl_modern_m2::bind;
                uint32_t fades = 0;
                for (uint32_t i = 0; i < skin.m_batches.m_count; ++i)
                {
                    const uint16_t shader = reinterpret_cast<const M2Batch*>(skin.m_batches.m_offset)[i].m_shader;
                    fades += wxl_modern_m2::format::FadeEffect(shader);
                    t.fadeHidden += bind::HiddenFade(*m.shared->m_data, shader);
                    bind::g_switches.hideFadeEffects = false;
                    t.fadeHiddenWhenOff += bind::HiddenFade(*m.shared->m_data, shader);
                    bind::g_switches.hideFadeEffects = true;
                }
                t.fadeBatches += fades;
                t.fadeModels += fades != 0;
                if (const wxl_modern_m2::bind::ModelSide* side = wxl_modern_m2::bind::FindModel(m.shared))
                    t.fadeModelsTold += fades && (side->told & wxl_modern_m2::bind::kNoteFadeEffects);
                const Readers wow = RunReaders(m.shared, false), mine = RunReaders(m.shared, true);
                t.effect0Counted += mine.geometry - wow.geometry;
                // A retail character model: its geosets (goblinmale.m2, goblinfemale.m2).
                const std::string file = path.substr(path.find_last_of("/\\") + 1);
                if (_stricmp(file.c_str(), "goblinmale.m2") == 0 || _stricmp(file.c_str(), "goblinfemale.m2") == 0)
                    CharacterGeosets(m.shared, _stricmp(file.c_str(), "goblinfemale.m2") == 0 ? 1 : 0);
                    RaceComponent(m.shared);
                if (_stricmp(file.c_str(), "gnoll2.m2") == 0)
                    CreatureGeosets(m.shared);
                t.shadowChange += static_cast<int64_t>(mine.untextured + mine.textured) - static_cast<int64_t>(wow.untextured + wow.textured);
            }
        }
        if (g_largestA16 > t.largestBuffer)
        {
            t.largestBuffer = g_largestA16;
            t.largestModel = path;
        }
        m.Destroy();
        Lay(kLoadGroup, false);
        t.leaks += g_liveA16 != live;
    }

    bool IsModel(const std::string& p) { return p.size() > 3 && _stricmp(p.c_str() + p.size() - 3, ".m2") == 0; }

    template <class Fn>
    long EachModel(const char* folders, Fn&& fn)
    {
        long read = 0;
        const std::string roots = folders;
        for (size_t at = 0; at <= roots.size();)
        {
            const size_t end = std::min(roots.find_first_of(";|", at), roots.size());
            const std::string root = roots.substr(at, end - at);
            at = end + 1;
            if (root.empty())
                continue;
            const long n = wxl::corpus::Walk(root, IsModel, [&](const wxl::corpus::File& f) {
                if (f.bytes.size() >= 0x140)
                    fn(root + "/" + f.path, std::vector<uint8_t>(f.bytes.begin(), f.bytes.end()));
            });
            read += n > 0 ? n : 0;
        }
        return read;
    }

    /// A made-up client model with one texture by name and one solid, and its skin of one section and batch.
    std::pair<std::vector<uint8_t>, std::vector<uint8_t>> MadeUp(bool chunked)
    {
        std::vector<uint8_t> b(0x210, 0);
        auto put = [&](size_t at, uint32_t v) { std::memcpy(b.data() + at, &v, 4); };
        put(0, 0x3032444D);
        put(4, chunked ? 272 : 264);
        put(0x44, 1);
        put(0x50, 2), put(0x54, 0x140);             // two textures
        put(0x140 + 8, chunked ? 0 : 6), put(0x140 + 12, 0x200);
        std::memcpy(b.data() + 0x200, "a.blp", 6);
        put(0x70, 1), put(0x74, 0x170);             // one material
        put(0x88, 1), put(0x8C, 0x180);             // one coordinate combo (the client's)
        put(0x2C, 1), put(0x30, 0x190);             // one bone, its three tracks empty and of no global sequence
        put(0x190 + 0x10, 0xFFFF0000), put(0x190 + 0x24, 0xFFFF0000), put(0x190 + 0x38, 0xFFFF0000);
        std::vector<uint8_t> file;
        if (chunked)
        {
            auto chunk = [&](const char* tag, const std::vector<uint8_t>& data) {
                file.insert(file.end(), tag, tag + 4);
                const uint32_t n = static_cast<uint32_t>(data.size());
                file.insert(file.end(), reinterpret_cast<const uint8_t*>(&n), reinterpret_cast<const uint8_t*>(&n) + 4);
                file.insert(file.end(), data.begin(), data.end());
            };
            chunk("MD21", b);
            chunk("SFID", {0x39, 0x30, 0, 0});           // 12345
            chunk("TXID", {0x40, 0xE2, 0x01, 0, 0, 0, 0, 0}); // 123456, then 0
        }
        else
            file = b;
        std::vector<uint8_t> skin(0x40 + 2 + 6 + 4 + 0x30 + 0x18, 0);
        auto sput = [&](size_t at, uint32_t v) { std::memcpy(skin.data() + at, &v, 4); };
        sput(0, 0x4E494B53);
        sput(0x04, 1), sput(0x08, 0x40);                 // one vertex
        sput(0x0C, 3), sput(0x10, 0x42);                 // three indices
        sput(0x14, 1), sput(0x18, 0x48);                 // one vertex's bones
        sput(0x1C, 1), sput(0x20, 0x4C);                 // one section
        sput(0x24, 1), sput(0x28, 0x7C);                 // one batch
        sput(0x2C, chunked ? 0 : 64);                    // newer skins leave the budget 0
        skin[0x4C + 0x0C] = 1;                           // the section's one bone
        skin[0x7C + 0x0E] = 1;                           // the batch's one texture
        if (chunked)
            skin[0x7C + 0x03] = 0x80;                    // effect 0x8000|0
        return {file, skin};
    }

    /// The load, memory, particle, camera, bone influence and effect totals of the newer models.
    void ReportLoad(long read, const Totals& t)
    {
        std::printf("newer models: %ld read, %d loaded, %d refused (streamed sequences; particles or cameras with Records off), only pointers relocated in %d, "
                    "kept %.1f MB for %.1f MB of files, %d over file + 16 B; textures named %d / %d, skin names %d / %d; "
                    "skins %d set up of %d (%d refused, logged), %d leaks\n",
                    read, t.loaded, t.refused, t.loaded - t.notRelocation, static_cast<double>(t.keptBytes) / 1e6,
                    static_cast<double>(t.fileBytes) / 1e6, t.overBudget, t.texturesSame, t.textures, t.namesSame, t.names,
                    t.skinsSame, t.skins, t.skinRefused, t.leaks);
        // Their rigs (physics/Physics.hpp), read as each loaded (PFDC chunk or PFID .phys).
        const auto rigs = wxl_modern_m2::physics::Loaded();
        std::printf("physics: %u rigs read as their models loaded (%u bodies, %u moving), %u not simulated (no body to move, or "
                    "a file not read)\n", rigs.read, rigs.bodies, rigs.moving, rigs.refused);
        // Every buffer of a model is asked of the client's allocator (AllocA16, the test's own here): none of the arena.
        std::printf("largest buffer: %.1f MB asked of the client's allocator, by %s\n",
                    static_cast<double>(t.largestBuffer) / 1e6, t.largestModel.c_str());
        const Digest& d = g_digest;
        std::printf("particle digest: %llu particles (%llu records off their stride), %llu compressed gravity keys (%llu wrong, "
                    "%llu sideways), %llu EXP2 source heights (%llu wrong), %llu multi-texture, %llu texture indices out, "
                    "%llu blend 7 as additive; %llu cameras (%llu wrong, %llu with a field of view key); %llu sequences "
                    "(%llu blend times wrong); extras %.1f KB\n",
                    (unsigned long long)d.particles, (unsigned long long)d.recordsWrong, (unsigned long long)d.gravityKeys,
                    (unsigned long long)d.gravityWrong, (unsigned long long)d.sideways, (unsigned long long)d.zFromExp,
                    (unsigned long long)d.zWrong, (unsigned long long)d.multiTexture, (unsigned long long)d.texturesOut,
                    (unsigned long long)d.blend7, (unsigned long long)d.cameras, (unsigned long long)d.camerasWrong,
                    (unsigned long long)d.fovKeyed, (unsigned long long)d.sequences, (unsigned long long)d.blendWrong,
                    static_cast<double>(d.extrasBytes) / 1024.0);
        std::printf("bone influences: %llu sections of 0 in their files, %llu given their vertices' own, %llu left at 0, "
                    "%llu models told; effect 0: %llu batches, %llu counted by the natives where Wow.exe leaves them out, "
                    "shadow batches %+lld against Wow.exe\n",
                    (unsigned long long)t.sectionsZero, (unsigned long long)t.sectionsFilled, (unsigned long long)t.sectionsLeftZero,
                    (unsigned long long)t.modelsTold, (unsigned long long)t.effect0, (unsigned long long)t.effect0Counted,
                    (long long)t.shadowChange);
        // Effects past the client's three: the added-layer ones on the nearest program it has, 3 on its own 1.
        uint64_t standInWrong = 0;
        for (const auto& [id, drawn] : t.effects)
        {
            wxl_modern_m2::format::StandIn standIn{};
            const bool stood = wxl_modern_m2::format::StandInFor(id, standIn);
            const std::string want = id == 3 ? "Diffuse_T1_EnvCombiners_Opaque_Mod2xNA_Alpha"
                                   : stood ? std::string(standIn.vertex) + standIn.pixel : std::string();
            // Effects 5, 10, 14 and 29: the stand-in's program on our VS_Diffuse_T1_T1 when the device has it (FirstSetEffects).
            const std::string firstSet = stood && wxl_modern_m2::format::FirstSetEffect(id)
                                             ? std::string(wxl_modern_m2::programs::kFirstSetTwiceVertex) + standIn.pixel
                                             : std::string();
            for (const auto& [name, batches] : drawn)
            {
                const bool right = name == want || (!firstSet.empty() && name == firstSet);
                std::printf("effect %2u: %6llu batches drawn as %s%s\n", id, (unsigned long long)batches, name.c_str(),
                            want.empty() ? "" : (right ? "" : "  <- not the stand-in"));
                standInWrong += !want.empty() && !right ? batches : 0;
            }
        }
        Check(standInWrong == 0, "every added-layer effect on the client's nearest program, effect 3 on the client's own 1");
        Check(d.recordsWrong == 0 && d.gravityWrong == 0 && d.zWrong == 0 && d.texturesOut == 0 && d.camerasWrong == 0 &&
                  d.blendWrong == 0, "every particle, camera and blend time read as the file has it");
        Check(read > 0 && t.notRelocation == 0 && t.overBudget == 0 && t.leaks == 0 && t.texturesSame == t.textures &&
                  t.namesSame == t.names && t.skinsSame + t.skinRefused == t.skins,
              "every newer model loads or is refused with its reason, within its budget, its skin set up");
    }

    /// The palette split, split copy, fade effect and bone influence totals of the newer models.
    void ReportSkin(const Totals& t)
    {
        std::printf("palette split: %llu skins, %llu sections into %llu parts (at most %llu), %llu triangles, %llu sections "
                    "not given back, %llu parts or corners past the palette, %llu sections left past it, %llu sections not "
                    "where the client's fill puts them; %.1f KB beside\n",
                    (unsigned long long)t.skinsSplit, (unsigned long long)t.split.sections, (unsigned long long)t.split.parts,
                    (unsigned long long)t.mostParts, (unsigned long long)t.split.triangles, (unsigned long long)t.split.wrong,
                    (unsigned long long)t.split.overPalette, (unsigned long long)t.split.sectionsLeft,
                    (unsigned long long)t.split.misplaced, t.splitBytes / 1024.0);
        Check(t.decalsMade == 0, "no projected decal made by the palette split (a part keeps its batches' second flags)");
        std::printf("split copies: %llu batches drawn again on parts, %llu equal to the batch they stand for, %llu of an edge-fade "
                    "batch\n", (unsigned long long)t.splitCopies, (unsigned long long)t.copiesOfOrigin, (unsigned long long)t.fadeCopies);
        Check(t.copiesOfOrigin == t.splitCopies, "every part's batch stands for the skin batch it was copied from (bind::OriginOf)");
        Check(t.split.wrong == 0 && t.split.overPalette == 0 && t.split.sectionsLeft == 0,
              "every split section given back by its parts, triangles, weights and bones, none past the palette");
        Check(t.split.misplaced == 0, "every section of a split skin starts where the client's fill puts it (CM2Shared::SetIndices: "
                                      "one after the other), its level the high half");
        std::printf("fade effects: %llu batches in %llu models, %llu left out with HideFadeEffects on, %llu with it off, "
                    "%llu models told\n",
                    (unsigned long long)t.fadeBatches, (unsigned long long)t.fadeModels, (unsigned long long)t.fadeHidden,
                    (unsigned long long)t.fadeHiddenWhenOff, (unsigned long long)t.fadeModelsTold);
        Check(t.fadeHidden == t.fadeBatches && t.fadeHiddenWhenOff == 0 && t.fadeModelsTold == t.fadeModels,
              "every edge or depth fade left out with HideFadeEffects on, drawn with it off, told once per model");
        Check(t.sectionsFilled == t.sectionsZero && t.sectionsLeftZero == 0, "every section of 0 bone influences given its vertices' own");
        Check(t.effect0Counted == t.effect0, "every batch of effect 0 counted, none taken for the client's merged layer");
    }

    /// A made-up client model and a newer one through the natives.
    void MadeUpModels(CM2Cache* cache)
    {
        // A made-up client model and a newer one.
        const auto [client, clientSkin] = MadeUp(false);
        Totals t;
        const std::string name = "made\\up.m2";
        Check(OneClientModel(cache, name, client, t) && t.same == 1, "a made-up model through the natives as through Wow.exe");
        const auto [newer, newerSkin] = MadeUp(true);
        Totals n;
        const int64_t live = g_liveA16;
        Lay(kLoadGroup, true);
        {
            Model m(cache, newer, "made\\newer.m2");
            Check(m.parsed && wxl_modern_m2::bind::FindModel(m.shared) && OnlyRelocated(newer, *m.shared) &&
                      g_largestA16 <= newer.size() + 16, "a made-up chunked model loads 16-aligned, only pointers relocated");
            Check((reinterpret_cast<uintptr_t>(m.shared->m_data) & 15) == 0, "its MD20 block 16-aligned");
            g_textures.clear();
            stock::Stub(off::CM2Shared::LoadSkinProfile, reinterpret_cast<const void*>(&NoSkin));
            WithoutDevice([&] { return NativeInitialize(m.shared); });
            stock::Unstub(off::CM2Shared::LoadSkinProfile);
            Check(g_textures.size() == 2 && g_textures[0] == "byid\\123456.blp" && g_textures[1] == "<solid 4294967295>",
                  "its textures named by TXID, an id 0 white");
            g_opened.clear();
            reinterpret_cast<LoadSkinFn>(off::CM2Shared::LoadSkinProfile)(m.shared, nullptr, 0); // its name's wrapper laid
            Check(g_opened.size() == 1 && g_opened[0] == "byid\\12345.skin", "its skin named by SFID");
            wxl_modern_m2::bind::FindModel(m.shared)->bones = 64;
            Lay(kSkinGroup, true);
            const SkinRun r = SetUpSkin(m, newerSkin);
            Lay(kSkinGroup, false);
            Check(r.result == 1 && r.maxInstances == 64 && r.effects.size() == 1 &&
                      r.effects[0] == "Diffuse_T1_EnvCombiners_Opaque_Mod2xNA_Alpha",
                  "its skin instanced by the device's 64 bones, effect 0 the client's 0x8001");
            const M2SkinSection& section = *reinterpret_cast<const M2SkinSection*>(m.shared->m_skinData->m_skinSections.m_offset);
            Check(section.m_boneInfluences == 1 && m.shared->m_skinSections[0].m_boneInfluences == 1 &&
                      (wxl_modern_m2::bind::FindModel(m.shared)->told & wxl_modern_m2::bind::kNoteInfluences),
                  "its section of 0 bone influences given its vertex's one, in the skin and the shared copy, told");
            m.Destroy();
        }
        Lay(kLoadGroup, false);
        Check(g_liveA16 == live && wxl_modern_m2::bind::ModelCount() == 0, "everything it read freed with it");
    }

    /// Every client model of `folders` through the natives as through Wow.exe.
    void ClientModels(CM2Cache* cache, const char* folders)
    {
        Totals t;
        const long read = EachModel(folders, [&](const std::string& path, const std::vector<uint8_t>& bytes) {
            if (!OneClientModel(cache, path, bytes, t) && t.models - t.same <= 5)
                std::printf("DIFFER %s\n", path.c_str());
        });
        std::printf("client models: %ld read, %d same, skins %d / %d same, textures %d / %d, skin names %d / %d, "
                    "merged-layer readers %d / %d same, %llu batches left out as fades\n", read, t.same, t.skinsSame, t.skins,
                    t.texturesSame, t.textures, t.namesSame, t.names, t.readersSame, t.readers, (unsigned long long)t.clientHidden);
        Check(read > 0 && t.same == t.models && t.clientHidden == 0, "every client model through the natives as through Wow.exe");
    }

    /// Every newer model of `folders` through the natives, then the totals of each family.
    void NewerModels(CM2Cache* cache, const char* folders)
    {
        Totals t;
        IndexSkeletons(folders);
        // How far a bone's pivot may lie from its parent skeleton's (SkeletonParentPivots), to try the ones the
        // default leaves out.
        if (const char* slack = std::getenv("WXL_PARENT_PIVOTS"); slack && *slack)
            wxl_modern_m2::bind::g_switches.skeletonParentPivots = static_cast<float>(std::atof(slack));
        const long read = EachModel(folders, [&](const std::string& path, const std::vector<uint8_t>& bytes) {
            OneNewerModel(cache, path, bytes, t);
        });
        ReportLoad(read, t);
        ReportSkin(t);
        ReportSkeletons(t);
        ReportGeosets();
        ReportLooks();
        ReportRaceComponents();
    }
