// SPDX-License-Identifier: GPL-3.0-or-later
// The native stock test's race components: an NPC of a race CharSections has no row for.

#pragma once

    // ---- an NPC of a race CharSections has no row for (a race wxl-db2 adds to ChrRaces: 32) ----

    uint64_t g_raceStockRefused = 0, g_raceReady = 0, g_raceModels = 0, g_raceOutside = 0;
    uint64_t g_mirrorZeroed = 0, g_mirrorHeld = 0, g_mirrorCtorFlags = 0, g_mirrorReady = 0, g_mirrorOff = 0;
    uint32_t __cdecl StubLayout(uint32_t chrModel) { return chrModel == 90 || chrModel == 91 ? 141 + (chrModel - 90) : 0; }
    /// The deployed conversion's values for a Kul Tiran man (race 32, ChrCustomizationConversion Data): skin 0-6,
    /// face 0-6, hair style 0-5, hair colour 0-7, facial hair 0-11.
    uint32_t __cdecl StubLegacyValues(uint32_t race, uint32_t sex, uint32_t, uint32_t byteIndex, uint8_t* out, uint32_t capacity)
    {
        static constexpr uint32_t kCount[5] = {7, 7, 6, 8, 12};
        if (race != 32 || sex != 0 || byteIndex > 4)
            return 0;
        for (uint32_t v = 0; v < kCount[byteIndex] && v < capacity; ++v)
            out[v] = static_cast<uint8_t>(v);
        return kCount[byteIndex];
    }
    CTexture* __cdecl BakedTexture(const char* name, CGxTexFlags, CStatus*, uint32_t)
    {
        g_lastTexture = name;
        return reinterpret_cast<CTexture*>(0x1000);
    }
    uint32_t __cdecl StubRaceWith32(uint32_t race, uint32_t sex) { return race == 32 ? 90 + sex : StubRace(race, sex); }

    /// Wow.exe's own Init (0x004F24D0) on the ComponentData of a Kul Tiran NPC (race 32, a baked skin) refuses it: its
    /// CharSections check finds no base skin. FinishPastSections then makes it ready from its baked skin and its
    /// ChrModel, every variation read inside the race's slots of arrays sized as CCharacterComponent::Initialize sizes
    /// them, (ChrRaces' largest id + 1) * 2, each slot empty (no CharSections row): the bytes around them untouched.

    void RaceComponent(CM2Shared* shared)
    {
        namespace ch = wxl_modern_m2::character;
        ++g_raceModels;
        std::vector<uint32_t> shown(shared->m_skinData->m_skinSections.m_count + 1, 1);
        auto memory = std::make_unique<uint8_t[]>(sizeof(CM2Model));
        std::memset(memory.get(), 0, sizeof(CM2Model));
        auto* model = reinterpret_cast<CM2Model*>(memory.get());
        model->m_fFlags = 0x1;
        model->m_shared = shared;
        model->m_skinSections = shown.data();

        // ChrRaces up to 32 (WowClientDB<ChrRacesRec> 0x00AD3428), the variation arrays of 66 slots between guards.
        constexpr int32_t kMax = 32;
        constexpr size_t kSlots = (kMax + 1) * 2, kGuard = 64;
        std::vector<uint8_t> races(0x54 * (kMax + 1), 0);
        std::vector<uint8_t*> byId(kMax + 1, nullptr);
        for (int32_t r = 1; r <= kMax; ++r)
            byId[r] = races.data() + 0x54 * r, std::memcpy(byId[r], &r, 4);
        std::vector<uint8_t> vars(kGuard + kSlots * 0x28 + kGuard, 0xCD), facial(kGuard + kSlots * 4 + kGuard, 0xCD);
        std::memset(vars.data() + kGuard, 0, kSlots * 0x28);
        std::memset(facial.data() + kGuard, 0, kSlots * 4);
        const std::vector<uint8_t> varsBefore = vars, facialBefore = facial;
        auto* db = reinterpret_cast<uint8_t*>(off::g_chrRacesDB);
        uint8_t saved[0x24];
        std::memcpy(saved, db, sizeof saved);
        const int32_t one = 1, max = kMax;
        std::memcpy(db + 0x04, &one, 4);
        std::memcpy(db + 0x0C, &max, 4);
        std::memcpy(db + 0x10, &one, 4);
        uint8_t** rowsById = byId.data() + 1;
        std::memcpy(db + 0x20, &rowsById, 4);
        void* varArray = vars.data() + kGuard;
        void* facialList = facial.data() + kGuard;
        uint32_t savedVar, savedFacial;
        std::memcpy(&savedVar, reinterpret_cast<void*>(off::CCharacterComponent::s_chrVarArray), 4);
        std::memcpy(&savedFacial, reinterpret_cast<void*>(0x00B6B860), 4);
        std::memcpy(reinterpret_cast<void*>(off::CCharacterComponent::s_chrVarArray), &varArray, 4);
        std::memcpy(reinterpret_cast<void*>(0x00B6B860), &facialList, 4); // s_characterFacialHairStylesList
        // The texture name buffer SkinNpc copies the baked name into: g_textureNameBuf2 (0x00B6B4F0), which
        // CCharacterComponent::Initialize points at g_textureNameBuf (0x00B6B600, Wow.exe 0x004F1A6C) and the stock
        // image leaves null.
        uint32_t savedNameBuf;
        const uint32_t nameBuf = 0x00B6B600;
        std::memcpy(&savedNameBuf, reinterpret_cast<void*>(0x00B6B4F0), 4);
        std::memcpy(reinterpret_cast<void*>(0x00B6B4F0), &nameBuf, 4);

        stock::Stub(off::TextureCreate_4B9760, reinterpret_cast<const void*>(&BakedTexture));
        stock::Stub(off::CM2Model::ReplaceTexture, reinterpret_cast<const void*>(&RecordReplace));
        // TextureRelease is HandleClose (0x0047BF30), stubbed for the whole run (NoClose): left so.
        WXL_AppearanceApi api = StubAppearance();
        api.ChrModelForRace = &StubRaceWith32;
        ch::UseAppearance(&api);

        // ComponentData (0x178 bytes, CGUnit_C::BuildComponentObject): race 32, sex 0, warrior; the model; baked.
        uint8_t data[0x178] = {};
        auto put = [&](size_t at, uint32_t v) { std::memcpy(data + at, &v, 4); };
        put(0x00, 32), put(0x04, 0), put(0x08, 1);
        std::memcpy(data + 0x20, &model, 4);
        put(0x24, 1);
        std::strcpy(reinterpret_cast<char*>(data + 0x28), "Textures\\BakedNpcTextures\\creaturedisplayextra-157981_hd.blp");
        auto component = std::make_unique<uint8_t[]>(0x530);
        std::memset(component.get(), 0, 0x530);
        // Its result in al alone (0x004F2625 / 0x004F262E).
        const auto stockInit = reinterpret_cast<bool(__fastcall*)(void*, void*, const void*, uint32_t)>(off::CCharacterComponent::Init);
        g_replaced.clear();
        const bool stockReady = stockInit(component.get(), nullptr, data, 0);
        g_raceStockRefused += !stockReady;
        uint32_t flags = 0;
        std::memcpy(&flags, component.get() + 0x08, 4);
        const bool ready = ch::FinishPastSections(component.get(), 0);
        std::memcpy(&flags, component.get() + 0x08, 4);
        uint32_t baked = 0;
        std::memcpy(&baked, component.get() + 0x3C, 4);
        g_raceReady += ready && (flags & 5) == 5 && (baked & 1) && !g_replaced.empty() && g_replaced[0].first == 1;
        g_raceOutside += vars != varsBefore || facial != facialBefore;

        // A mirror image of the same race: a skin not baked, its five bytes from the server (2, 1, 3, 4, 2 in
        // ChrCustomizationConversion's order). Wow.exe's ValidateComponentData (context 1, as
        // OnReceiveMirrorImageDataFromServer calls it) puts all five to 0, finding no CharSections value; held to the
        // conversion's values after it (RetailRaceComposed). Wow.exe's Init then refuses it; on a component as its
        // constructor leaves it (flags 7, dirty -1) and with old bits 0x10 and 0x40 left by a previous use of its memory,
        // FinishPastSections makes it ready as Init would (flags 0x10 and 0x40 cleared, 5 set, the race's flag 0x10 from
        // ChrRaces), no skin bound (SkinNpc not called: the sheet is the compositor's); off, it is left as it was.
        {
            api.LayoutForModel = &StubLayout;
            api.LegacyValues = &StubLegacyValues;
            ch::UseAppearance(&api);
            uint8_t mirror[0x178] = {};
            auto put2 = [&](size_t at, uint32_t v) { std::memcpy(mirror + at, &v, 4); };
            put2(0x00, 32), put2(0x04, 0), put2(0x08, 1);
            put2(0x10, 2), put2(0x14, 1), put2(0x1C, 3), put2(0x0C, 4), put2(0x18, 2);
            std::memcpy(mirror + 0x20, &model, 4);
            const int32_t given[5] = {2, 1, 3, 4, 2};
            const auto stockValidate = reinterpret_cast<void(__cdecl*)(void*, int32_t)>(off::CCharacterComponent::ValidateComponentData);
            stockValidate(mirror, 1);
            auto at = [&](size_t off) { int32_t v; std::memcpy(&v, mirror + off, 4); return v; };
            g_mirrorZeroed += at(0x10) == 0 && at(0x14) == 0 && at(0x1C) == 0 && at(0x0C) == 0 && at(0x18) == 0;
            ch::ComposedRacesForTest(true);
            const bool held = ch::HoldRaceBytes(reinterpret_cast<int32_t*>(mirror), given, 1);
            // The stub's values: skin 0-6, face 0-6, hair style 0-5, hair colour 0-7, facial hair 0-11 (the deployed
            // conversion's for a Kul Tiran man): all five kept.
            g_mirrorHeld += held && at(0x10) == 2 && at(0x14) == 1 && at(0x1C) == 3 && at(0x0C) == 4 && at(0x18) == 2;
            // A byte past its values becomes its first.
            put2(0x10, 9);
            const int32_t past[5] = {9, 1, 3, 4, 2};
            ch::HoldRaceBytes(reinterpret_cast<int32_t*>(mirror), past, 1);
            g_mirrorHeld += at(0x10) == 0;
            put2(0x10, 2);

            for (int on = 1; on >= 0; --on)
            {
                ch::ComposedRacesForTest(on != 0);
                auto mc = std::make_unique<uint8_t[]>(0x530);
                std::memset(mc.get(), 0, 0x530);
                const auto ctor = reinterpret_cast<void*(__fastcall*)(void*, void*)>(0x004EFBE0); // CCharacterComponent ctor
                const uint32_t old = 0x10 | 0x40;
                std::memcpy(mc.get() + 0x08, &old, 4);
                ctor(mc.get(), nullptr);
                uint32_t f = 0;
                std::memcpy(&f, mc.get() + 0x08, 4);
                g_mirrorCtorFlags += (f & 0x57) == 0x57; // its 7 and the old bits
                g_replaced.clear();
                const bool refused = !stockInit(mc.get(), nullptr, mirror, 0);
                const bool madeReady = ch::FinishPastSections(mc.get(), 0);
                std::memcpy(&f, mc.get() + 0x08, 4);
                int32_t dirty = 0;
                std::memcpy(&dirty, mc.get() + 0x0C, 4);
                int32_t skin = 0;
                std::memcpy(&skin, mc.get() + 0x18 + 0x10, 4);
                if (on)
                    g_mirrorReady += refused && madeReady && (f & 0x55) == 5 && dirty == -1 && g_replaced.empty() && skin == 2;
                else
                    g_mirrorOff += refused && !madeReady && (f & 0x57) == 0x57;
            }
            ch::ComposedRacesForTest(false);
            g_raceOutside += vars != varsBefore || facial != facialBefore;
        }

        ch::UseAppearance(nullptr);
        stock::Unstub(off::CM2Model::ReplaceTexture);
        stock::Stub(off::TextureCreate_4B9760, reinterpret_cast<const void*>(&TextureStub));
        std::memcpy(reinterpret_cast<void*>(off::CCharacterComponent::s_chrVarArray), &savedVar, 4);
        std::memcpy(reinterpret_cast<void*>(0x00B6B860), &savedFacial, 4);
        std::memcpy(reinterpret_cast<void*>(0x00B6B4F0), &savedNameBuf, 4);
        std::memcpy(db, saved, sizeof saved);
    }

    /// The race component and mirror image totals of the newer character models.
    void ReportRaceComponents()
    {
        std::printf("race components: %llu models, Wow.exe's Init refused %llu, ready past the check %llu, %llu writes to the "
                    "variation arrays\n", (unsigned long long)g_raceModels, (unsigned long long)g_raceStockRefused,
                    (unsigned long long)g_raceReady, (unsigned long long)g_raceOutside);
        Check(g_raceStockRefused == g_raceModels && g_raceReady == g_raceModels && g_raceOutside == 0,
              "an NPC of a race of no CharSections row: Wow.exe's Init refuses it, made ready from its baked skin past the check, "
              "nothing written to the variation arrays");
        std::printf("mirror images of a race of no CharSections row: %llu bytes put to 0 by Wow.exe's ValidateComponentData, %llu "
                    "held to the conversion's values, %llu constructors leaving flags 7 and old bits, %llu made ready unbaked, "
                    "%llu left so with RetailRaceComposed off\n", (unsigned long long)g_mirrorZeroed, (unsigned long long)g_mirrorHeld,
                    (unsigned long long)g_mirrorCtorFlags, (unsigned long long)g_mirrorReady, (unsigned long long)g_mirrorOff);
        Check(g_mirrorZeroed == g_raceModels && g_mirrorHeld == 2 * g_raceModels && g_mirrorCtorFlags == 2 * g_raceModels &&
                  g_mirrorReady == g_raceModels && g_mirrorOff == g_raceModels,
              "a mirror image of a race of no CharSections row: its five bytes kept, its component made ready past Init's check "
              "without a baked skin");
    }
