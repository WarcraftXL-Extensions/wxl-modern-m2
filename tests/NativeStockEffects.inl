// SPDX-License-Identifier: GPL-3.0-or-later
// The native stock test's effect choices on invented shared models: CM2Shared::GetEffect of a texture count (0x00836600)
// and of a batch (0x00836C90), Wow.exe's own beside the natives on the same model (the same effect, the same programs
// and passes, the same calls to the effect manager), the 16-bit arguments given dirty high halves; then what the natives
// alone give a newer model: its one-texture coordinate set, its two-stage pass, and its named effects 0 to 40 under
// every switch, with the notes they leave.

#pragma once

    // ---- the effect choices beside Wow.exe's ----

    int g_effectLookups = 0, g_effectsMade = 0; // calls to the effect manager's GetEffect and CreateEffect

    CShaderEffect* __cdecl CountedGetEffect(const char* name)
    {
        ++g_effectLookups;
        return GetEffectStub(name);
    }
    CShaderEffect* __cdecl CountedCreateEffect(const char* name)
    {
        ++g_effectsMade;
        return CreateEffectStub(name);
    }

    /// Both functions called through slots of 32 bits each, whatever their declared widths.
    using CountSlotsFn = CShaderEffect*(__fastcall*)(CM2Shared*, void*, uint32_t, uint32_t, uint32_t);
    using BatchEffectFn = CShaderEffect*(__fastcall*)(CM2Shared*, void*, M2Batch*);

    /// What one effect call did: the name of the effect it gave ("<null>", "<other>" for one the manager did not
    /// make), the programs and passes made, the manager's calls.
    struct EffectRun
    {
        std::string result;
        std::vector<std::string> passes;
        int lookups = 0, made = 0;
        bool operator==(const EffectRun&) const = default;
    };

    std::string Describe(const EffectRun& r)
    {
        std::string s = r.result + " (" + std::to_string(r.lookups) + " looked up, " + std::to_string(r.made) + " made)";
        for (const std::string& p : r.passes)
            s += " [" + p + "]";
        return s;
    }

    /// `call` on an empty effect manager, or one holding the effect `present` already.
    template <class F>
    EffectRun RunEffect(F&& call, const char* present = nullptr)
    {
        g_effects.clear();
        g_effectNames.clear();
        if (present)
            CreateEffectStub(present);
        g_passes.clear();
        g_effectLookups = g_effectsMade = 0;
        CShaderEffect* effect = call();
        EffectRun r;
        const auto it = g_effectNames.find(effect);
        r.result = !effect ? "<null>" : it == g_effectNames.end() ? "<other>" : it->second;
        r.passes = g_passes;
        r.lookups = g_effectLookups;
        r.made = g_effectsMade;
        return r;
    }

    /// An invented shared model: no file, two coordinate combos (0, then 1: the second set).
    CM2Shared* InventedShared(Arena& arena, const char* name)
    {
        auto* data = arena.New<M2Data>();
        data->m_magic = 0x3032444D;
        data->m_version = wxl_modern_m2::format::kClientVersion;
        auto* combos = arena.New<uint16_t>(2);
        combos[0] = 0, combos[1] = 1;
        data->m_textureCoordCombos = {2, AddressOf(combos)};
        auto* shared = arena.New<CM2Shared>();
        shared->m_cache = g_cache;
        shared->m_flags = 0x3;
        shared->m_data = data;
        std::snprintf(shared->m_fileName, sizeof shared->m_fileName, "%s", name);
        return shared;
    }

    std::string Case(uint32_t textures, uint32_t shader, uint32_t combo)
    {
        char s[64];
        std::snprintf(s, sizeof s, "%u textures, shader 0x%04X, combo %u", textures, shader, combo);
        return s;
    }

    /// Counts the pairs that differ, the first few printed.
    struct Differences
    {
        const char* what;
        uint64_t compared = 0, differ = 0;
        /// `head` names the case (called only for a difference printed).
        template <class H>
        void Add(const EffectRun& wow, const EffectRun& mine, H&& head)
        {
            ++compared;
            if (wow == mine || ++differ > 5)
                return;
            std::printf("  %s, %s: Wow.exe %s, native %s\n", what, std::string(head()).c_str(), Describe(wow).c_str(),
                        Describe(mine).c_str());
        }
    };

    /// The counted effect beside Wow.exe's: every shader id below 0x8000 for 0 to 2 textures and both combos, the
    /// shader id and the combo index given high halves of 0 then 0xFFFF.
    void CountedEffects(CM2Shared* client, CM2Shared* newer)
    {
        namespace nat = wxl_modern_m2::native;
        namespace bind = wxl_modern_m2::bind;
        const auto wowCount = reinterpret_cast<CountSlotsFn>(off::CM2Shared::GetEffect);
        const auto myCount = reinterpret_cast<CountSlotsFn>(reinterpret_cast<uintptr_t>(&nat::CM2Shared_GetEffect_00836600));
        Differences plain{"counted effect"}, dirty{"counted effect, high halves 0xFFFF"};
        for (const uint32_t high : {0u, 0xFFFF0000u})
            for (uint32_t textures = 0; textures <= 2; ++textures)
                for (uint32_t combo = 0; combo < 2; ++combo)
                    for (uint32_t shader = 0; shader < 0x8000; ++shader)
                    {
                        const EffectRun wow = RunEffect([&] { return wowCount(client, nullptr, textures, high | shader, high | combo); });
                        const EffectRun mine = RunEffect([&] { return myCount(client, nullptr, textures, high | shader, high | combo); });
                        (high ? dirty : plain).Add(wow, mine, [&] { return Case(textures, shader, combo); });
                    }
        Check(plain.compared && plain.differ == 0, "the counted effect as Wow.exe's for every shader id, 0 to 2 textures, both combos");
        Check(dirty.compared && dirty.differ == 0,
              "the counted effect as Wow.exe's with the shader id's and the combo's high halves at 0xFFFF (both read as 16 bits)");

        const EffectRun wowFound = RunEffect([&] { return wowCount(client, nullptr, 2, 0x11, 0); }, "Diffuse_T1_T2Combiners_Mod_Mod");
        const EffectRun myFound = RunEffect([&] { return myCount(client, nullptr, 2, 0x11, 0); }, "Diffuse_T1_T2Combiners_Mod_Mod");
        Check(wowFound == myFound && myFound.lookups == 1 && myFound.made == 0 && myFound.passes.empty(),
              "an effect already made: found, neither made nor initialized again, as by Wow.exe");

        // Past two textures, a client model's as its two: the same names, a pass of two stages.
        Differences past{"counted effect past two textures"};
        for (const uint32_t textures : {3u, 4u, 9u})
            for (uint32_t shader = 0; shader < 0x8000; shader += 7)
            {
                const EffectRun two = RunEffect([&] { return wowCount(client, nullptr, 2, shader, 0); });
                const EffectRun mine = RunEffect([&] { return myCount(client, nullptr, textures, shader, 0); });
                past.Add(two, mine, [&] { return Case(textures, shader, 0); });
            }
        Check(past.compared && past.differ == 0, "more than two textures drawn with the first two: Wow.exe's two-texture effect and pass");

        // A newer model: two textures as the client's; one by its bit 0x4000 (the client's combo 1 or 0 gives the same).
        bind::ModelSide* side = bind::Newer(newer);
        Differences newerTwo{"newer counted effect"}, newerOne{"newer one-texture effect"};
        for (uint32_t shader = 0; shader < 0x8000; ++shader)
        {
            const EffectRun wowTwo = RunEffect([&] { return wowCount(client, nullptr, 2, shader, 0); });
            const EffectRun myTwo = RunEffect([&] { return myCount(newer, nullptr, 2, shader, 1); });
            newerTwo.Add(wowTwo, myTwo, [&] { return Case(2, shader, 1); });
            const uint32_t combo = (shader & 0x4000) ? 1 : 0;
            const EffectRun wowOne = RunEffect([&] { return wowCount(client, nullptr, 1, shader, combo); });
            const EffectRun myOne = RunEffect([&] { return myCount(newer, nullptr, 1, shader, 1 - combo); });
            newerOne.Add(wowOne, myOne, [&] { return Case(1, shader, 1 - combo); });
        }
        Check(newerTwo.differ == 0 && side && !(side->told & bind::kNoteTextures),
              "a newer model's two-texture effects as the client's, nothing told");
        Check(newerOne.differ == 0, "a newer model's one-texture effect on the second set by its shader's bit 0x4000, not its combo");
        const EffectRun three = RunEffect([&] { return myCount(newer, nullptr, 3, 0x11, 0); });
        Check(three.result == "Diffuse_T1_T2Combiners_Mod_Mod" && three.passes.size() == 2 && three.passes[1].rfind("pass 2 ", 0) == 0 &&
                  side && (side->told & bind::kNoteTextures),
              "a newer batch of three textures: its first two, a pass of two stages, told once");
    }

    /// The client's batch effect beside the native: every shader id below 0x8000 and 0x8000 to 0x8003, 0 to 2 textures
    /// (both combos for one), the counted effect `countLaid` the native on both sides, else Wow.exe's on both.
    void ClientBatchEffects(CM2Shared* client, M2Batch* batch, bool countLaid)
    {
        namespace nat = wxl_modern_m2::native;
        if (countLaid)
            stock::Stub(off::CM2Shared::GetEffect, reinterpret_cast<const void*>(&nat::CM2Shared_GetEffect_00836600));
        const auto wowBatch = reinterpret_cast<BatchEffectFn>(off::CM2Shared::GetEffect_836C90);
        Differences d{countLaid ? "batch effect (native count)" : "batch effect (Wow.exe's count)"};
        for (uint32_t shader = 0; shader < 0x8004; ++shader)
            for (uint32_t textures = 0; textures <= 2; ++textures)
                for (uint32_t combo = 0; combo < (textures == 1 ? 2u : 1u); ++combo)
                {
                    batch->m_shader = static_cast<uint16_t>(shader);
                    batch->m_textureCount = static_cast<uint16_t>(textures);
                    batch->m_textureCoordComboIndex = static_cast<uint16_t>(combo);
                    const EffectRun wow = RunEffect([&] { return wowBatch(client, nullptr, batch); });
                    const EffectRun mine = RunEffect([&] { return nat::CM2Shared_GetEffect_00836C90(client, nullptr, batch); });
                    d.Add(wow, mine, [&] { return Case(textures, shader, combo); });
                }
        batch->m_shader = 0x8001, batch->m_textureCount = 2, batch->m_textureCoordComboIndex = 0;
        const char* kFirst = "Diffuse_T1_EnvCombiners_Opaque_Mod2xNA_Alpha";
        const EffectRun wowFound = RunEffect([&] { return wowBatch(client, nullptr, batch); }, kFirst);
        const EffectRun myFound = RunEffect([&] { return nat::CM2Shared_GetEffect_00836C90(client, nullptr, batch); }, kFirst);
        stock::Unstub(off::CM2Shared::GetEffect);
        Check(d.compared && d.differ == 0 && wowFound == myFound && myFound.made == 0,
              countLaid ? "a client batch's effect as Wow.exe's, the native counted effect laid on both sides (0x8000 to 0x8003, "
                          "every shader id below, 0 to 2 textures; one already made)"
                        : "a client batch's effect as Wow.exe's, Wow.exe's counted effect on both sides");
    }

    /// The effect a newer model's named effect `n` should get, from the rules of its choice, and the notes it should
    /// leave; `made`: which of our programs the device has.
    struct Made
    {
        bool layer, addAlpha, opaqueAlpha, firstSet, model3;
        bool edge[3]; ///< programs::Ensure of each edge-fade vertex program (asked only with shader model 3)
    };
    struct Wanted
    {
        std::string vertex, pixel;
        uint32_t color = 0, alpha = 3;
        uint16_t notes = 0;
    };
    Wanted WantedNewer(uint32_t n, const wxl_modern_m2::bind::Switches& s, const Made& made)
    {
        namespace bind = wxl_modern_m2::bind;
        namespace format = wxl_modern_m2::format;
        namespace programs = wxl_modern_m2::programs;
        static const char* const kClient[] = {"Combiners_Opaque_Mod2xNA_Alpha", "Combiners_Opaque_AddAlpha",
                                              "Combiners_Opaque_AddAlpha_Alpha"};
        Wanted w;
        if (n <= 3)
            w.vertex = "Diffuse_T1_Env", w.pixel = kClient[n < 3 ? n : 0];
        const bool layer = n == 3 && made.layer;
        if (layer)
            w.pixel = programs::kAddedLayerPixel, w.notes |= bind::kNoteTextures;
        bool twice = false;
        const bool addAlpha = s.addAlphaEffects && format::AddAlphaEffect(n, twice) && made.addAlpha && (!twice || made.firstSet);
        if (addAlpha)
            w = {twice ? programs::kFirstSetTwiceVertex : "Diffuse_T1_Env", programs::kAddAlphaPixel, 0, 0,
                 static_cast<uint16_t>(w.notes | bind::kNoteEffects)};
        const bool opaqueAlpha = s.opaqueAlphaEffects && n == 23 && made.opaqueAlpha && made.firstSet;
        if (opaqueAlpha)
            w = {programs::kFirstSetTwiceVertex, programs::kOpaqueAlphaPixel, 0, 3, static_cast<uint16_t>(w.notes | bind::kNoteEffects)};
        format::StandIn standIn{};
        const bool stood = !addAlpha && format::StandInFor(n, standIn);
        if (stood)
        {
            const bool firstSet = s.firstSetEffects && format::FirstSetEffect(n) && made.firstSet;
            w = {firstSet ? programs::kFirstSetTwiceVertex : standIn.vertex, standIn.pixel, standIn.colorOp, standIn.alphaOp,
                 static_cast<uint16_t>(w.notes | (firstSet ? bind::kNoteEffects : 0))};
        }
        const bool fade = format::FadeEffect(static_cast<uint16_t>(0x8000 | n));
        wxl_modern_m2::render::edgefade::EdgeEffect edge{};
        const bool edgeFade = fade && !s.hideFadeEffects && wxl_modern_m2::render::edgefade::EdgeEffectFor(n, edge) && made.model3 &&
                              made.edge[static_cast<uint32_t>(edge.vertex)];
        if (edgeFade)
            w.vertex = programs::VertexName(edge.vertex), w.pixel = edge.pixel, w.color = 0, w.alpha = 0;
        if ((n == 3 && !layer) || stood)
            w.notes |= bind::kNoteStandIn;
        else if (n > 3 && !fade && !addAlpha && !opaqueAlpha)
            w.notes |= bind::kNoteEffects;
        if (fade)
            w.notes |= edgeFade ? bind::kNoteLegacyFade : bind::kNoteFadeEffects;
        return w;
    }

    /// A newer model's named effects 0 to 40 under every switch, through the native counted effect: each the effect
    /// its rules give (the fallback where none does) and the notes it leaves.
    void NewerBatchEffects(CM2Shared* newer, M2Batch* batch)
    {
        namespace nat = wxl_modern_m2::native;
        namespace bind = wxl_modern_m2::bind;
        namespace programs = wxl_modern_m2::programs;
        bind::ModelSide* side = bind::Newer(newer);
        if (!side)
        {
            Check(false, "the invented newer model has its side");
            return;
        }
        stock::Stub(off::CM2Shared::GetEffect, reinterpret_cast<const void*>(&nat::CM2Shared_GetEffect_00836600));
        // Which of our programs the device has: asked once here, as the native asks them (each made once).
        using programs::EdgeFade;
        Made made{programs::AddedLayerPixels(), programs::AddAlphaPixels(), programs::OpaqueAlphaPixels(),
                  programs::FirstSetTwiceVertices(), programs::DeviceRunsShaderModel3(), {}};
        if (made.model3)
            for (const EdgeFade e : {EdgeFade::T1, EdgeFade::T1_T2, EdgeFade::T1_Env})
                made.edge[static_cast<uint32_t>(e)] = programs::Ensure(e);
        const bind::Switches kept = bind::g_switches;
        uint64_t runs = 0, wrong = 0;
        for (uint32_t switches = 0; switches < 32; ++switches)
            for (uint32_t n = 0; n <= 40; ++n)
            {
                bind::Switches& s = bind::g_switches;
                s.addAlphaEffects = (switches & 1) != 0, s.opaqueAlphaEffects = (switches & 2) != 0;
                s.firstSetEffects = (switches & 4) != 0, s.hideFadeEffects = (switches & 8) != 0;
                s.legacyEdgeFade = (switches & 16) != 0;
                batch->m_shader = static_cast<uint16_t>(0x8000 | n);
                batch->m_textureCount = 2, batch->m_textureCoordComboIndex = 0, batch->m_geosetIndex = 0;
                side->told = 0;
                const Wanted w = WantedNewer(n, s, made);
                const EffectRun mine = RunEffect([&] { return nat::CM2Shared_GetEffect_00836C90(newer, nullptr, batch); });
                const bool named = !w.vertex.empty() && !w.pixel.empty();
                const std::string want = named ? w.vertex + w.pixel : "Diffuse_T1_T2Combiners_Mod_Mod";
                bool right = mine.result == want && side->told == w.notes;
                if (named)
                    right = right && mine.passes.size() == 2 && mine.passes[0] == "effect " + w.vertex + " " + w.pixel &&
                            mine.passes[1] == "pass 1 " + std::to_string(w.color) + "/" + std::to_string(w.alpha);
                ++runs;
                if (!right && ++wrong <= 5)
                    std::printf("  newer effect %u, switches %u: %s, told %u; wanted %s, told %u\n", n, switches, Describe(mine).c_str(),
                                side->told, want.c_str(), w.notes);
            }
        bind::g_switches = kept;

        // An ordinary batch of a newer model: the counted effect, its side neither read nor told.
        side->told = 0;
        batch->m_shader = 0x11, batch->m_textureCount = 2;
        const EffectRun ordinary = RunEffect([&] { return nat::CM2Shared_GetEffect_00836C90(newer, nullptr, batch); });
        stock::Unstub(off::CM2Shared::GetEffect);
        Check(runs == 41 * 32 && wrong == 0, "a newer model's named effects 0 to 40 under every switch: the effect its rules give, "
                                             "the fallback where none does, the notes it leaves");
        Check(ordinary.result == "Diffuse_T1_T2Combiners_Mod_Mod" && side->told == 0, "a newer model's ordinary batch: the counted effect, nothing told");
    }

    void EffectChoices()
    {
        namespace bind = wxl_modern_m2::bind;
        Lay(kSkinGroup, false);
        stock::Stub(off::CShaderEffectManager::GetEffect, reinterpret_cast<const void*>(&CountedGetEffect));
        stock::Stub(off::CShaderEffectManager::CreateEffect, reinterpret_cast<const void*>(&CountedCreateEffect));
        Arena arena{0x1000};
        CM2Shared* client = InventedShared(arena, "invented\\effects.m2");
        CM2Shared* newer = InventedShared(arena, "invented\\newer-effects.m2");
        newer->m_data->m_version = wxl_modern_m2::format::kLastNewer;
        auto* batch = arena.New<M2Batch>();
        const bool added = bind::AddModel(newer, nullptr, 0);
        Check(added, "the invented newer model's side added");
        if (added)
        {
            CountedEffects(client, newer);
            ClientBatchEffects(client, batch, true);
            ClientBatchEffects(client, batch, false);
            NewerBatchEffects(newer, batch);
            bind::RemoveModel(newer);
        }
        stock::Stub(off::CShaderEffectManager::GetEffect, reinterpret_cast<const void*>(&GetEffectStub));
        stock::Stub(off::CShaderEffectManager::CreateEffect, reinterpret_cast<const void*>(&CreateEffectStub));
        g_effects.clear();
        g_effectNames.clear();
        g_passes.clear();
    }
