// SPDX-License-Identifier: GPL-3.0-or-later
// The native stock test's geosets: the sections shown by a model, a retail creature display's geosets and a newer character model's geosets.

#pragma once

    /// Which section ids a model shows (each section's 16 low bits).
    std::set<uint32_t> ShownIds(const CM2Model& model)
    {
        std::set<uint32_t> out;
        const M2SkinProfile& skin = *model.m_shared->m_skinData;
        const auto* sections = reinterpret_cast<const M2SkinSection*>(static_cast<uintptr_t>(skin.m_skinSections.m_offset));
        for (uint32_t i = 0; i < skin.m_skinSections.m_count; ++i)
            if (model.m_skinSections[i])
                out.insert(sections[i].m_skinSectionId & 0xFFFF);
        return out;
    }

    /// A retail creature display's geosets (gnoll2.m2, display 122080 of no extra row and no geoset nibbles): 1 to 899
    /// hidden, each row's group hidden and its geoset shown, any group; groups past 899 the rows do not name kept.
    void CreatureGeosets(CM2Shared* shared)
    {
        namespace ch = wxl_modern_m2::character;
        const M2SkinProfile& skin = *shared->m_skinData;
        const auto* sections = reinterpret_cast<const M2SkinSection*>(static_cast<uintptr_t>(skin.m_skinSections.m_offset));
        std::vector<uint32_t> shown(skin.m_skinSections.m_count + 1, 1);
        auto memory = std::make_unique<uint8_t[]>(sizeof(CM2Model));
        std::memset(memory.get(), 0, sizeof(CM2Model));
        auto* model = reinterpret_cast<CM2Model*>(memory.get());
        model->m_fFlags = 0x1;
        model->m_shared = shared;
        model->m_skinSections = shown.data();
        stock::Stub(off::CM2Model::UnoptimizeVisibleGeometry, reinterpret_cast<const void*>(&NoOptimize));
        stock::Stub(off::CM2Model::OptimizeVisibleGeometry, reinterpret_cast<const void*>(&NoOptimize));
        stock::Stub(off::CM2Model::SetGeometryVisible, reinterpret_cast<const void*>(&wxl_modern_m2::native::CM2Model_SetGeometryVisible));
        const WXL_AppearanceApi api = StubAppearance();
        ch::UseAppearance(&api);
        std::set<uint32_t> want;
        for (uint32_t i = 0; i < skin.m_skinSections.m_count; ++i)
        {
            const uint32_t id = sections[i].m_skinSectionId & 0xFFFF;
            const bool named = std::find(std::begin(kCreatureGeosets), std::end(kCreatureGeosets), id) != std::end(kCreatureGeosets);
            const bool groupNamed = std::any_of(std::begin(kCreatureGeosets), std::end(kCreatureGeosets), [&](uint16_t g) { return g / 100 == id / 100; });
            if (named || id == 0 || (id > 899 && !groupNamed))
                want.insert(id);
        }
        uint32_t display[16] = {122080, 12643};
        ch::CCharacterComponent_ApplyMonsterGeosets(model, display);
        ++g_geo.creatures;
        const std::set<uint32_t> got = ShownIds(*model);
        g_geo.creaturesRight += got == want;
        if (got != want)
        {
            std::printf("  creature geosets wanted:");
            for (uint32_t id : want) std::printf(" %u", id);
            std::printf("\n  shown:");
            for (uint32_t id : got) std::printf(" %u", id);
            std::printf("\n");
        }
        ch::UseAppearance(nullptr);
        stock::Unstub(off::CM2Model::SetGeometryVisible);
        stock::Unstub(off::CM2Model::OptimizeVisibleGeometry);
        stock::Unstub(off::CM2Model::UnoptimizeVisibleGeometry);
    }

    /// A newer character model's geosets: a section of level 1 found by its 16-bit id where Wow.exe's own misses it;
    /// GeosRenderPrep's retail branch on a component of race 9 (no item) and ApplyMonsterGeosets on display 6894's
    /// record show the made-up recipe over the group defaults, nothing else.
    void CharacterGeosets(CM2Shared* shared, uint32_t sex)
    {
        namespace ch = wxl_modern_m2::character;
        const M2SkinProfile& skin = *shared->m_skinData;
        const auto* sections = reinterpret_cast<const M2SkinSection*>(static_cast<uintptr_t>(skin.m_skinSections.m_offset));
        std::vector<uint32_t> shown(skin.m_skinSections.m_count + 1, 1);
        auto memory = std::make_unique<uint8_t[]>(sizeof(CM2Model));
        std::memset(memory.get(), 0, sizeof(CM2Model));
        auto* model = reinterpret_cast<CM2Model*>(memory.get());
        model->m_fFlags = 0x1; // loaded
        model->m_shared = shared;
        model->m_skinSections = shown.data();
        stock::Stub(off::CM2Model::UnoptimizeVisibleGeometry, reinterpret_cast<const void*>(&NoOptimize));
        stock::Stub(off::CM2Model::OptimizeVisibleGeometry, reinterpret_cast<const void*>(&NoOptimize));
        stock::Stub(off::ComponentGetSectionsRecord, reinterpret_cast<const void*>(&NoSections));
        ++g_geo.models;

        // Every section of a level: hidden by its id through the native, which Wow.exe's own leaves.
        using SetFn = void(__fastcall*)(CM2Model*, void*, uint32_t, uint32_t, int32_t);
        for (uint32_t i = 0; i < skin.m_skinSections.m_count; ++i)
        {
            if (!(sections[i].m_skinSectionId >> 16))
                continue;
            ++g_geo.levelSections;
            const uint32_t id = sections[i].m_skinSectionId & 0xFFFF;
            shown[i] = 1;
            reinterpret_cast<SetFn>(off::CM2Model::SetGeometryVisible)(model, nullptr, id, id, 0);
            g_geo.levelMissedByWow += shown[i] == 1;
            wxl_modern_m2::native::CM2Model_SetGeometryVisible(model, nullptr, id, id, 0);
            g_geo.levelMatched += shown[i] == 0;
            shown[i] = 1;
        }

        // The defaults ShowLook keeps for the ids this model has, then the recipe.
        std::set<uint32_t> want, ids;
        for (uint32_t i = 0; i < skin.m_skinSections.m_count; ++i)
            ids.insert(sections[i].m_skinSectionId & 0xFFFF);
        for (uint32_t id : ids)
        {
            const uint32_t group = id / 100;
            const bool byDefault = id == 0 || (id % 100 == 1 && id > 100 && group != 17 && group != 35 && group != 7) ||
                                   id == 702 || group == 32;
            const bool governed = std::find(std::begin(kGoverned), std::end(kGoverned), id) != std::end(kGoverned);
            const bool inRecipe = std::find(std::begin(kShown), std::end(kShown), id) != std::end(kShown);
            if (id == 0 || inRecipe || (byDefault && !governed)) // geoset 0, the body, always
                want.insert(id);
        }

        // GeosRenderPrep through the natives laid over Wow.exe's (SetGeometryVisible included): a component of race 9.
        const WXL_AppearanceApi api = StubAppearance();
        ch::UseAppearance(&api);
        stock::Stub(off::CM2Model::SetGeometryVisible, reinterpret_cast<const void*>(&wxl_modern_m2::native::CM2Model_SetGeometryVisible));
        auto component = std::make_unique<uint8_t[]>(0x530);
        std::memset(component.get(), 0, 0x530);
        auto put = [&](size_t at, uint32_t v) { std::memcpy(component.get() + at, &v, 4); };
        put(0x18, 9), put(0x1C, sex), put(0x20, 1);
        std::memcpy(component.get() + 0x38, &model, 4);
        g_replaced.clear();
        stock::Stub(off::TextureCreate_4B9760, reinterpret_cast<const void*>(&NamedTexture));
        stock::Stub(off::CM2Model::ReplaceTexture, reinterpret_cast<const void*>(&RecordReplace));
        ch::CCharacterComponent_GeosRenderPrep(component.get(), nullptr);
        stock::Stub(off::TextureCreate_4B9760, reinterpret_cast<const void*>(&TextureStub));
        stock::Unstub(off::CM2Model::ReplaceTexture);
        // Hair, eyes (their first layer: one composition pending), jewelry; never the skin sheet.
        const std::vector<std::pair<uint32_t, std::string>> slots = {{6, "mat\\200.blp"}, {19, "mat\\300.blp"}, {20, "mat\\400.blp"}};
        g_geo.texturesRight += g_replaced == slots;
        if (g_replaced != slots)
            for (const auto& [type, name] : g_replaced)
                std::printf("  slot %u: %s\n", type, name.c_str());
        const std::set<uint32_t> got = ShownIds(*model);
        ++g_geo.prepModels;
        g_geo.prepSame += got == want;
        if (got != want)
        {
            std::printf("  geosets wanted:");
            for (uint32_t id : want) std::printf(" %u", id);
            std::printf("\n  geosets shown:");
            for (uint32_t id : got) std::printf(" %u", id);
            std::printf("\n");
        }

        // ApplyMonsterGeosets on display 6894's record (model 831 or 832, no extra row): the same look.
        std::fill(shown.begin(), shown.end(), 1u);
        uint32_t display[16] = {6894u + sex, 831u + sex};
        ch::CCharacterComponent_ApplyMonsterGeosets(model, display);
        g_geo.monsterSame += ShownIds(*model) == want;

        // A look naming nothing (a troll's: no option of its ChrModel governs group 7): the ears at 702, the client's
        // default (ComponentData::InitGeosetDefaults), shown where the model has them; 701 left hidden.
        if (ids.count(702))
        {
            std::fill(shown.begin(), shown.end(), 0u);
            ch::ShowLook(model, ch::Look{});
            const std::set<uint32_t> bare = ShownIds(*model);
            ++g_geo.earModels;
            g_geo.earsShown += bare.count(702) && !bare.count(701);
        }

        // An NPC's component built from extra row 156939: the row's choices, not the bytes'; forgotten (the address
        // handed out again), the bytes' once more.
        ch::RememberNpcExtra(component.get(), 156939);
        ch::CCharacterComponent_GeosRenderPrep(component.get(), nullptr);
        g_geo.npcRight += g_builtChoices == std::vector<uint32_t>{1474, 1494};
        ch::RememberNpcExtra(component.get(), 0);
        ch::CCharacterComponent_GeosRenderPrep(component.get(), nullptr);
        g_geo.bytesAfterForget += g_builtChoices == std::vector<uint32_t>{1456, 1488};

        // The lists another module sets (wxl.character-look), on this component and on one of no subject.
        {
            auto stranger = std::make_unique<uint8_t[]>(0x530);
            std::memcpy(stranger.get(), component.get(), 0x530);
            CharacterLooks(component.get(), stranger.get());
            ch::UseAppearance(&api);
        }

        // The same model as a race of no ChrModel (1): the client's geosets below 2000 (none of its own: geoset 0, and
        // 901 of no boots nor pants), the item groups past 2000 at x01, the rest past 2000 hidden; with
        // RetailHdFallbackHideCustom off, only the item groups set, the rest past 2000 left shown.
        constexpr uint32_t kItemGroups[] = {20, 21, 22, 23, 26, 27, 28};
        auto item = [&](uint32_t group) { return std::find(std::begin(kItemGroups), std::end(kItemGroups), group) != std::end(kItemGroups); };
        put(0x18, 1);
        for (int hideCustom = 1; hideCustom >= 0; --hideCustom)
        {
            ch::ConfigureLooks(true, true, hideCustom != 0);
            std::fill(shown.begin(), shown.end(), 1u);
            std::set<uint32_t> fallbackWant;
            for (uint32_t id : ids)
                if (id == 0 || id == 901 || (id > 2000 && (item(id / 100) ? id % 100 == 1 : !hideCustom)))
                    fallbackWant.insert(id);
            ch::CCharacterComponent_GeosRenderPrep(component.get(), nullptr);
            const std::set<uint32_t> fallbackGot = ShownIds(*model);
            (hideCustom ? g_geo.fallbackRight : g_geo.fallbackOpenRight) += fallbackGot == fallbackWant;
            if (fallbackGot != fallbackWant)
            {
                std::printf("  fallback (hide custom %d) wanted:", hideCustom);
                for (uint32_t id : fallbackWant) std::printf(" %u", id);
                std::printf("\n  shown:");
                for (uint32_t id : fallbackGot) std::printf(" %u", id);
                std::printf("\n");
            }
        }
        ch::ConfigureLooks(true, true, true);

        ch::UseAppearance(nullptr);
        stock::Unstub(off::CM2Model::SetGeometryVisible);
        stock::Unstub(off::ComponentGetSectionsRecord);
        stock::Unstub(off::CM2Model::OptimizeVisibleGeometry);
        stock::Unstub(off::CM2Model::UnoptimizeVisibleGeometry);
    }

    /// The character and creature geosets totals of the newer models.
    void ReportGeosets()
    {
        std::printf("character geosets: %llu models, %llu sections of a level (%llu found by their 16-bit id, %llu missed by Wow.exe's own); "
                    "GeosRenderPrep's retail branch %llu / %llu as the recipe over the defaults, ApplyMonsterGeosets %llu\n",
                    (unsigned long long)g_geo.models, (unsigned long long)g_geo.levelSections, (unsigned long long)g_geo.levelMatched,
                    (unsigned long long)g_geo.levelMissedByWow, (unsigned long long)g_geo.prepSame, (unsigned long long)g_geo.prepModels,
                    (unsigned long long)g_geo.monsterSame);
        std::printf("creature geosets: %llu displays, %llu as their rows\n", (unsigned long long)g_geo.creatures, (unsigned long long)g_geo.creaturesRight);
        Check(g_geo.creaturesRight == g_geo.creatures, "a retail creature display shows the geosets of its rows, any group, 1 to 899 hidden first");
        Check(g_geo.texturesRight == g_geo.prepModels, "a retail character's hair, eyes and jewelry slots given their recipe's first layer, the skin sheet left to the component");
        Check(g_geo.levelMatched == g_geo.levelSections && g_geo.prepSame == g_geo.prepModels && g_geo.monsterSame == g_geo.prepModels,
              "every section found by its 16-bit geoset id; a retail character shows its recipe over the group defaults, nothing else");
    }
