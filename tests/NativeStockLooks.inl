// SPDX-License-Identifier: GPL-3.0-or-later
// The native stock test's retail character looks: the made-up wxl.appearance tables and the wxl.character-look service on a character's component.

#pragma once

    // ---- retail character geosets: the 16-bit section ids, and the retail branch of GeosRenderPrep ----

    struct GeosetTotals
    {
        uint64_t models = 0, levelSections = 0, levelMatched = 0, levelMissedByWow = 0, prepSame = 0, prepModels = 0;
        uint64_t monsterSame = 0, texturesRight = 0, creatures = 0, creaturesRight = 0;
        uint64_t npcRight = 0, bytesAfterForget = 0, fallbackRight = 0, fallbackOpenRight = 0;
        uint64_t earModels = 0, earsShown = 0;
        uint64_t lookModels = 0, looksRight = 0, lookChecks = 0;
    };
    GeosetTotals g_geo;

    void __fastcall NoOptimize(CM2Model*, void*) {}
    std::vector<std::pair<uint32_t, std::string>> g_replaced; // ReplaceTexture's slots and the texture names
    std::string g_lastTexture;
    CTexture* __cdecl NamedTexture(const char* name, CGxTexFlags, CStatus*, uint32_t)
    {
        g_lastTexture = name;
        return reinterpret_cast<CTexture*>(0x1000); // a handle the stubbed HandleClose leaves alone
    }
    void __fastcall RecordReplace(CM2Model*, void*, uint32_t type, CTexture*) { g_replaced.push_back({type, g_lastTexture}); }
    const uint8_t* __cdecl NoSections(void*, int32_t, int32_t, uint32_t, int32_t, int32_t, uint8_t*) { return nullptr; }

    // A made-up wxl.appearance: ChrModel 17 / 18 for goblins, the recipe of the hair style 1456 (geoset 19) and ears
    // 'Sharp' (702), the hair and ear groups governed; no texture.
    const uint16_t kShown[] = {19, 702};
    const uint16_t kGoverned[] = {0, 2, 3, 4, 19, 22, 702, 703, 711};
    uint32_t __cdecl StubRace(uint32_t race, uint32_t sex) { return race == 9 ? 17 + sex : 0; }
    uint32_t __cdecl StubCreatureModel(uint32_t id, uint32_t* race, uint32_t* sex)
    {
        if (id != 831 && id != 832)
            return 0;
        *race = 9, *sex = id - 831;
        return 17 + *sex;
    }
    uint32_t __cdecl StubResolve(uint32_t, uint32_t, uint32_t, const uint8_t*, const uint32_t*, uint32_t, uint32_t* out, uint32_t cap)
    {
        if (cap < 2)
            return 0;
        out[0] = 1456, out[1] = 1488;
        return 2;
    }
    // An NPC's extra row 156939 names two choices (CreatureDisplayInfoOption): Bald 1474 and ears Floppy 1494.
    uint32_t __cdecl StubResolveExtra(uint32_t extra, uint32_t, uint32_t, uint32_t, uint32_t* out, uint32_t cap, uint32_t* named)
    {
        if (named)
            *named = 0;
        if (extra != 156939 || cap < 2)
            return 0;
        out[0] = 1474, out[1] = 1494;
        if (named)
            *named = 2;
        return 2;
    }
    std::vector<uint32_t> g_builtChoices; // the choices the last BuildForCharacter was given
    int __cdecl StubBuild(uint32_t, uint32_t, const uint32_t* choices, uint32_t count, WXL_Recipe* out)
    {
        g_builtChoices.assign(choices, choices + count);
        *out = WXL_Recipe{};
        out->modelFileDataId = 1;
        out->geosets = kShown, out->geosetCount = 2;
        out->governedGeosets = kGoverned, out->governedCount = static_cast<uint32_t>(std::size(kGoverned));
        // The goblins' slots: the skin sheet (the component's), hair, eyes of two layers (colour, then an Eyesight
        // overlay of blend 9), jewelry.
        static const WXL_TextureLayer kLayers[] = {
            {1, 0, 1, 0xFFFF, 100}, {6, 1, 1, 0, 200}, {19, 0, 1, 0, 300}, {20, 0, 1, 0, 400}, {19, 11, 9, 0, 301},
        };
        out->layers = kLayers, out->layerCount = static_cast<uint32_t>(std::size(kLayers));
        return 1;
    }
    // Display 122080 (gnoll2.m2): its 13 CreatureDisplayInfoGeosetData rows, group GeosetIndex + 1 at GeosetValue.
    const uint16_t kCreatureGeosets[] = {102, 202, 303, 401, 502, 605, 702, 802, 903, 1001, 1102, 1201, 1302};
    int __cdecl StubCreature(uint32_t display, WXL_Recipe* out)
    {
        *out = WXL_Recipe{};
        if (display != 122080)
            return 0;
        out->modelFileDataId = 3886641;
        out->geosets = kCreatureGeosets, out->geosetCount = static_cast<uint32_t>(std::size(kCreatureGeosets));
        return 1;
    }

    // The made-up tables as wxl.appearance: three options (hair 100: 1456, 1474; ears 200: 1488, 1489, 1494;
    // earrings 300: 9153 none, 9158 that need the ears 1488; and an orc's stance 400: 438, 439 of the conditional
    // model 10882), and ResolveGivenChoices over the bytes' look (1456, 1488, 9153).
    struct StubOption
    {
        uint32_t id;
        std::vector<uint32_t> choices;
    };
    const std::vector<StubOption>& StubOptions()
    {
        static const std::vector<StubOption> options = {{100, {1456, 1474}}, {200, {1488, 1489, 1494}}, {300, {9153, 9158}}, {400, {438, 439}}};
        return options;
    }
    uint32_t StubOptionOf(uint32_t choice)
    {
        for (const StubOption& o : StubOptions())
            if (std::find(o.choices.begin(), o.choices.end(), choice) != o.choices.end())
                return o.id;
        return 0;
    }
    uint32_t __cdecl StubOptionCount(uint32_t model) { return model == 17 || model == 18 ? static_cast<uint32_t>(StubOptions().size()) : 0; }
    int __cdecl StubOptionAt(uint32_t, uint32_t i, WXL_ChrOption* out)
    {
        if (i >= StubOptions().size())
            return 0;
        *out = WXL_ChrOption{StubOptions()[i].id, 0, i, 0};
        return 1;
    }
    uint32_t __cdecl StubChoiceCount(uint32_t option)
    {
        for (const StubOption& o : StubOptions())
            if (o.id == option)
                return static_cast<uint32_t>(o.choices.size());
        return 0;
    }
    int __cdecl StubChoiceAt(uint32_t option, uint32_t i, WXL_ChrChoice* out)
    {
        for (const StubOption& o : StubOptions())
            if (o.id == option && i < o.choices.size())
            {
                *out = WXL_ChrChoice{o.choices[i], i, i, 0, 0};
                return 1;
            }
        return 0;
    }
    const char* __cdecl StubName(uint32_t) { return "stub"; }
    uint32_t g_givenCalls = 0;
    uint32_t __cdecl StubResolveGiven(uint32_t, uint32_t, uint32_t, const uint8_t*, WXL_GivenChoice* given, uint32_t count, uint32_t* out,
                                      uint32_t cap)
    {
        ++g_givenCalls;
        std::map<uint32_t, uint32_t> chosen = {{100, 1456}, {200, 1488}, {300, 9153}, {400, 438}};
        std::map<uint32_t, uint32_t> at;
        for (uint32_t i = 0; i < count; ++i)
        {
            const uint32_t of = StubOptionOf(given[i].choiceId);
            given[i].shownChoice = 0;
            if (!of)
            {
                given[i].fate = WXL_GIVEN_UNKNOWN_CHOICE;
                continue;
            }
            if (given[i].optionId && given[i].optionId != of)
            {
                given[i].fate = WXL_GIVEN_OPTION_MISMATCH;
                continue;
            }
            given[i].optionId = of;
            given[i].fate = WXL_GIVEN_KEPT;
            if (at.count(of))
                given[at[of]].fate = WXL_GIVEN_DUPLICATE_OPTION;
            at[of] = i;
            chosen[of] = given[i].choiceId;
        }
        if (chosen[300] == 9158 && chosen[200] != 1488)
        {
            chosen[300] = 9153;
            if (at.count(300))
                given[at[300]].fate = WXL_GIVEN_NEEDS_CHOICE;
        }
        for (uint32_t i = 0; i < count; ++i)
            if (given[i].optionId && chosen.count(given[i].optionId))
                given[i].shownChoice = chosen[given[i].optionId];
        uint32_t n = 0;
        for (const auto& [option, choice] : chosen)
            if (out && n < cap)
                out[n++] = choice;
        return n;
    }
    int __cdecl StubExtras(uint32_t, uint32_t, const uint32_t* choices, uint32_t count, WXL_LookExtras* out, uint32_t size)
    {
        WXL_LookExtras extras{};
        if (std::find(choices, choices + count, 439u) != choices + count)
            extras.condModelCreatureModelDataId = 10882, extras.elements[WXL_ELEMENT_COND_MODEL] = 1;
        std::memcpy(out, &extras, size < sizeof extras ? size : sizeof extras);
        return 1;
    }

    // The client's functions the look service calls on a character (character/looks/Looks.cpp): counted, not run.
    uint32_t g_prepAsked = 0;
    uint32_t __fastcall CountRenderPrep(uint8_t*, void*, int32_t)
    {
        ++g_prepAsked;
        return 1;
    }
    void* __cdecl NoObject(uint64_t, uint32_t, const char*, int32_t) { return nullptr; }
    uint64_t __cdecl NoActivePlayer() { return 0; }
    std::vector<std::pair<uint64_t, uint32_t>> g_looksShown;
    void __cdecl LookShown(uint64_t subject, uint32_t revision, void* user)
    {
        if (user == &g_looksShown)
            g_looksShown.push_back({subject, revision});
    }

    WXL_AppearanceApi StubAppearance()
    {
        WXL_AppearanceApi api{};
        api.structSize = sizeof(WXL_AppearanceApi);
        api.apiVersion = WXL_APPEARANCE_API_VERSION;
        api.ResolveExtraChoices = &StubResolveExtra;
        api.BuildForCreature = &StubCreature;
        api.ChrModelForRace = &StubRace;
        api.ChrModelForCreatureModel = &StubCreatureModel;
        api.ResolveChoices = &StubResolve;
        api.BuildForCharacter = &StubBuild;
        api.OptionCount = &StubOptionCount;
        api.OptionAt = &StubOptionAt;
        api.ChoiceCount = &StubChoiceCount;
        api.ChoiceAt = &StubChoiceAt;
        api.OptionName = &StubName;
        api.ChoiceName = &StubName;
        return api;
    }

    WXL_AppearanceApi StubAppearance9()
    {
        WXL_AppearanceApi api = StubAppearance();
        api.ExtrasForCharacter = &StubExtras;
        api.ResolveGivenChoices = &StubResolveGiven;
        return api;
    }

    /// The wxl.character-look service on a retail character's component (a goblin's, the made-up tables): a list
    /// set for its subject reaches the look its geosets are decided from, an entry's fate is read back in the call,
    /// the character is marked as the client marks a changed one, its look is whole once decided again (no composed
    /// sheet here), the listener is told; an equal list does nothing; a clear, the service off, tables without
    /// ResolveGivenChoices and a component of no subject are the bytes' look.
    void CharacterLooks(uint8_t* component, uint8_t* stranger)
    {
        namespace ch = wxl_modern_m2::character;
        namespace lk = wxl_modern_m2::character::looks;
        bool ok = true;
        const auto expect = [&](bool condition, const char* what) {
            ++g_geo.lookChecks;
            if (!condition)
                ok = false, std::printf("  look service: FAILED %s\n", what);
        };
        const auto flags = [&](size_t at) -> uint32_t& { return *reinterpret_cast<uint32_t*>(component + at); };
        const uint64_t player = 0x0000000000C0FFEEull;
        const std::vector<uint32_t> bytesLook = {1456, 1488};

        const WXL_AppearanceApi nine = StubAppearance9();
        ch::UseAppearance(&nine);
        lk::ResetForTest();
        lk::Configure(true, true);
        stock::Stub(off::CCharacterComponent::RenderPrep, reinterpret_cast<const void*>(&CountRenderPrep));
        stock::Stub(off::ClntObjMgrObjectPtr, reinterpret_cast<const void*>(&NoObject));
        stock::Stub(off::ClntObjMgrGetActivePlayer, reinterpret_cast<const void*>(&NoActivePlayer));
        const WXL_CharacterLookApi* api = lk::Table();
        g_looksShown.clear();
        const uint32_t token = api->Listen(&LookShown, &g_looksShown);
        expect(token != 0, "a listener added");

        // The component made for a player's unit, held by the client.
        lk::NextIsUnit(player);
        lk::Made(component);
        lk::NoNext();
        ch::DrawsForTest(component, *reinterpret_cast<void**>(component + 0x38));
        ch::DrawsForTest(stranger, *reinterpret_cast<void**>(stranger + 0x38));

        // No list: the bytes' look, whole once its geosets are decided; a subject never set is revision 0.
        WXL_LookState state{};
        ch::CCharacterComponent_GeosRenderPrep(component, nullptr);
        expect(g_builtChoices == bytesLook, "no list: the bytes' look");
        expect(api->GetState(player, &state, sizeof state) && state.revision == 0 && state.shownRevision == 0 && state.setCount == 0 &&
                   state.flags == (WXL_LOOK_STATE_CHARACTER | WXL_LOOK_STATE_RETAIL | WXL_LOOK_STATE_READY) && state.chrModel != 0 &&
                   state.race == 9 && state.classId == 1,
               "no list: a character, retail, ready at revision 0");
        expect(g_looksShown == (std::vector<std::pair<uint64_t, uint32_t>>{{player, 0}}), "the listener told of the first whole look");
        expect(api->GetSet(player, nullptr, 0) == 0, "no list to read back");

        // A list: ears 1489 and the earrings 9158 that need the ears 1488. Read back in the same call: one kept,
        // one left out with what its option shows; the character marked (geosets to prepare, every section dirty,
        // one RenderPrep), not ready until decided again.
        const WXL_LookChoice list[] = {{0, 1489}, {0, 9158}};
        g_prepAsked = 0;
        flags(0x08) = 0, flags(0x0C) = 0;
        const uint32_t first = api->Set(player, list, 2, "the test");
        WXL_LookEntry entries[4] = {};
        expect(first != 0 && api->GetSet(player, entries, 4) == 2 && entries[0].optionId == 200 && entries[0].choiceId == 1489 &&
                   entries[0].fate == WXL_LOOK_KEPT && entries[0].shownChoice == 1489 && entries[1].optionId == 300 &&
                   entries[1].choiceId == 9158 && entries[1].fate == WXL_LOOK_NEEDS_CHOICE && entries[1].shownChoice == 9153,
               "a list's fates read back in the call that set it");
        expect((flags(0x08) & 0x4) && flags(0x0C) == 0xFFFFFFFFu && g_prepAsked == 1,
               "the character marked as the client marks a changed one: geosets, every section, one RenderPrep");
        expect(api->GetState(player, &state, sizeof state) && state.revision == first && state.shownRevision == 0 &&
                   state.flags == (WXL_LOOK_STATE_SET | WXL_LOOK_STATE_CHARACTER | WXL_LOOK_STATE_RETAIL) && state.setCount == 2 &&
                   state.keptCount == 1,
               "set and not yet shown: not ready");
        WXL_LookChoice shown[8] = {};
        expect(api->GetShown(player, shown, 8) == 4 && shown[0].optionId == 100 && shown[0].choiceId == 1456 && shown[1].optionId == 200 &&
                   shown[1].choiceId == 1489 && shown[2].optionId == 300 && shown[2].choiceId == 9153,
               "the whole look read in the call, each choice with its option");
        ch::CCharacterComponent_GeosRenderPrep(component, nullptr);
        expect(g_builtChoices == (std::vector<uint32_t>{1456, 1489, 9153, 438}), "the list's look is the one drawn");
        expect(api->GetState(player, &state, sizeof state) && state.shownRevision == first && (state.flags & WXL_LOOK_STATE_READY),
               "ready once decided again");
        expect(g_looksShown.size() == 2 && g_looksShown.back() == std::make_pair(player, first), "the listener told of the list's look");

        // The same list again: the same revision, nothing marked, nothing told.
        g_prepAsked = 0;
        expect(api->Set(player, list, 2, "the test") == first && g_prepAsked == 0 && g_looksShown.size() == 2, "an equal list does nothing");

        // A component of no subject (an NPC's, a corpse's): the bytes' look, never a list's.
        ch::CCharacterComponent_GeosRenderPrep(stranger, nullptr);
        expect(g_builtChoices == bytesLook, "a component of no subject keeps its bytes' look");

        // A list that names another model (the stance 439): the conditional model of the subject, none of another's.
        const WXL_LookChoice upright[] = {{400, 439}, {0, 0x00FFFFFF}, {200, 1456}};
        const uint32_t second = api->Set(player, upright, 3, "the test");
        uint32_t model = 0;
        expect(second > first && lk::ConditionalModel(player, 9, 0, false, model) && model == 10882,
               "the conditional model of a subject's list");
        expect(!lk::ConditionalModel(player + 1, 9, 0, false, model), "a subject of no list has none of its own");
        expect(api->GetSet(player, entries, 4) == 3 && entries[0].fate == WXL_LOOK_KEPT && entries[1].fate == WXL_LOOK_UNKNOWN_CHOICE &&
                   entries[2].fate == WXL_LOOK_OPTION_MISMATCH && entries[2].optionId == 200,
               "an unknown choice and a wrong option left out, each with its reason");

        // Tables without ResolveGivenChoices: the list kept, not drawn, not judged.
        const WXL_AppearanceApi five = StubAppearance();
        ch::UseAppearance(&five);
        ch::CCharacterComponent_GeosRenderPrep(component, nullptr);
        expect(g_builtChoices == bytesLook && api->GetSet(player, entries, 4) == 3 && entries[0].fate == WXL_LOOK_NOT_JUDGED,
               "tables without ResolveGivenChoices: the bytes' look, the list not judged");
        ch::UseAppearance(&nine);

        // Cleared: the bytes' look again, a new revision, the listener told; a second clear does nothing.
        const uint32_t third = api->Clear(player, "the test");
        ch::CCharacterComponent_GeosRenderPrep(component, nullptr);
        expect(third > second && g_builtChoices == bytesLook && api->GetSet(player, nullptr, 0) == 0,
               "cleared: no entry kept");
        expect(api->GetState(player, &state, sizeof state) && state.revision == third && state.shownRevision == third &&
                   state.flags == (WXL_LOOK_STATE_CHARACTER | WXL_LOOK_STATE_RETAIL | WXL_LOOK_STATE_READY),
               "cleared and decided again: ready at the clear's revision");
        expect(api->Clear(player, "the test") == third, "a second clear changes nothing");

        // A list set before the character exists (another player's): kept, not judged, taken at its first look.
        const uint64_t later = player + 7;
        expect(api->Set(later, list, 2, "the test") != 0 && api->GetState(later, &state, sizeof state) &&
                   state.flags == WXL_LOOK_STATE_SET && state.setCount == 2 && api->GetSet(later, entries, 4) == 2 &&
                   entries[0].fate == WXL_LOOK_NOT_JUDGED && api->GetShown(later, shown, 8) == 0,
               "a list set before its character is drawn: kept, not judged");
        lk::Gone(component);
        lk::NextIsUnit(later);
        lk::Made(component);
        lk::NoNext();
        ch::CCharacterComponent_GeosRenderPrep(component, nullptr);
        expect(g_builtChoices == (std::vector<uint32_t>{1456, 1489, 9153, 438}) && api->GetState(later, &state, sizeof state) &&
                   (state.flags & WXL_LOOK_STATE_READY),
               "and it is the look its character is first drawn with");

        // The refusals and the service off: nothing set, the bytes' look.
        std::vector<WXL_LookChoice> many(WXL_LOOK_MAX_CHOICES + 1, WXL_LookChoice{0, 1489});
        expect(api->Set(later, many.data(), WXL_LOOK_MAX_CHOICES + 1, "the test") == 0 && api->Set(later, nullptr, 3, "the test") == 0 &&
                   api->GetSet(later, nullptr, 0) == 2,
               "a list past the maximum, or of no entries given, is refused and the one set kept");
        lk::Configure(false, true);
        ch::CCharacterComponent_GeosRenderPrep(component, nullptr);
        expect(g_builtChoices == bytesLook && api->Set(later, list, 1, "the test") == 0 && !api->GetState(later, &state, sizeof state),
               "the service off: the bytes' look, a list refused");
        lk::Configure(true, true);
        expect(api->ClearAll("the test") == 1, "every list cleared: one subject had one");
        api->Unlisten(token);

        ++g_geo.lookModels;
        g_geo.looksRight += ok;
        lk::ResetForTest();
        lk::Configure(false, true);
        ch::DrawsForTest(component, nullptr);
        ch::DrawsForTest(stranger, nullptr);
        stock::Unstub(off::ClntObjMgrGetActivePlayer);
        stock::Unstub(off::ClntObjMgrObjectPtr);
        stock::Unstub(off::CCharacterComponent::RenderPrep);
    }

    /// The NPC looks, ears and look service totals of the newer character models.
    void ReportLooks()
    {
        std::printf("NPC looks: %llu / %llu from their extra row, %llu from the bytes once forgotten; HD fallback: %llu / %llu, "
                    "%llu with the customization groups left shown\n", (unsigned long long)g_geo.npcRight,
                    (unsigned long long)g_geo.prepModels, (unsigned long long)g_geo.bytesAfterForget,
                    (unsigned long long)g_geo.fallbackRight, (unsigned long long)g_geo.prepModels, (unsigned long long)g_geo.fallbackOpenRight);
        std::printf("ears: %llu models of a 702, %llu showing it by default\n", (unsigned long long)g_geo.earModels,
                    (unsigned long long)g_geo.earsShown);
        Check(g_geo.earsShown == g_geo.earModels && g_geo.earModels > 0,
              "a look naming no ears shows 702, the client's default ears (trolls: 702 alone in group 7)");
        Check(g_geo.npcRight == g_geo.prepModels && g_geo.bytesAfterForget == g_geo.prepModels,
              "an NPC's component takes its extra row's choices (CreatureDisplayInfoOption), any other its bytes'");
        std::printf("look service: %llu / %llu models right, %llu checks\n", (unsigned long long)g_geo.looksRight,
                    (unsigned long long)g_geo.lookModels, (unsigned long long)g_geo.lookChecks);
        Check(g_geo.looksRight == g_geo.lookModels && g_geo.lookModels == g_geo.prepModels,
              "a list set through wxl.character-look is the look its character is drawn with, read back and told as the contract says");
        Check(g_geo.fallbackRight == g_geo.prepModels && g_geo.fallbackOpenRight == g_geo.prepModels,
              "a chunked character model of no ChrModel: the item groups past 2000 at x01, the rest past 2000 hidden (or left)");
    }
