// SPDX-License-Identifier: GPL-3.0-or-later
// The native stock test's CCharacterComponent::GeosRenderPrep: Wow.exe's own at its entry point (the native not laid
// over it), then the native on the same state, over a made-up component of 0x530 bytes drawing a model whose skin has
// one section of each id 0 to 2000. CM2Model::SetGeometryVisible is a recorder that hands each call on to the native
// (a client model's sections as Wow.exe sets them), the optimize calls are noted, ComponentGetSectionsRecord gives a
// made-up row, and the item displays are rows laid in the image's ItemDisplayInfo table (g_clientDbPerformCompress
// at 0: Wow.exe's own reads the table inline). Compared: the section words, the component's flags, the calls in order,
// the asks for the face's row and the deferred calls of a loading model. Uses GeosetSkinModel, RecordGeosetUnoptimize
// and TakeGeosetQueue (NativeStockGeometryVisible.inl, included before) and Note.

#pragma once

    // ---- CCharacterComponent::GeosRenderPrep beside Wow.exe's ----

    void __fastcall RecordPrepShow(CM2Model* model, void* edx, uint32_t first, uint32_t last, int32_t visible)
    {
        Note("show %u to %u: %d", first, last, visible);
        wxl_modern_m2::native::CM2Model_SetGeometryVisible(model, edx, first, last, visible);
    }
    void __fastcall RecordPrepOptimize(CM2Model*, void*) { Note("optimize"); }

    std::vector<std::string> g_prepFaceAsks; // ComponentGetSectionsRecord's arguments, one line a call
    const uint8_t* g_prepFaceRow = nullptr;  // what it gives
    const uint8_t* __cdecl RecordPrepFace(void* vars, int32_t race, int32_t sex, uint32_t kind, int32_t face, int32_t skin, uint8_t* out)
    {
        char line[96];
        std::snprintf(line, sizeof line, "%p %d %d %u %d %d %p", vars, race, sex, kind, face, skin, static_cast<void*>(out));
        g_prepFaceAsks.emplace_back(line);
        return g_prepFaceRow;
    }

    /// The item displays: rows 101 to 107 laid in the image's ItemDisplayInfo table (ids 100 to 200), 150 a hole,
    /// 9000 past the table; the table's bounds and rows and the compress switch given back when done.
    struct PrepItemTable
    {
        static constexpr int32_t kMin = 100, kMax = 200;
        static constexpr uint32_t kNoRow = 150, kOutside = 9000;
        std::vector<std::vector<uint32_t>> rows;
        std::vector<const uint32_t*> byId = std::vector<const uint32_t*>(kMax - kMin + 1, nullptr);
        std::vector<uint8_t> saved;
        uint8_t savedCompress = 0;
        uint8_t* db = reinterpret_cast<uint8_t*>(off::g_itemDisplayInfoDB);

        PrepItemTable()
        {
            // Each row's three groups: 0, 1, 2, 3, 0xFFFFFFFF, then two mixes.
            const uint32_t groups[7][3] = {{0, 0, 0}, {1, 1, 1}, {2, 2, 2}, {3, 3, 3}, {0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF}, {1, 2, 3}, {3, 1, 2}};
            rows.resize(7);
            for (uint32_t r = 0; r < 7; ++r)
            {
                rows[r].assign(off::ItemDisplayInfoRec::fields::kSize / 4, 0);
                rows[r][0] = 101 + r;
                for (uint32_t k = 0; k < 3; ++k)
                    rows[r][off::ItemDisplayInfoRec::fields::m_geosetGroup / 4 + k] = groups[r][k];
                byId[101 + r - kMin] = rows[r].data();
            }
            namespace table = off::WowClientDB_T::fields;
            const size_t span = std::max({static_cast<size_t>(table::m_maxID), static_cast<size_t>(table::m_minID),
                                          static_cast<size_t>(table::m_recordsById)}) + 4;
            saved.assign(db, db + span);
            const int32_t min = kMin, max = kMax;
            const uint32_t* const* first = byId.data();
            std::memcpy(db + table::m_minID, &min, 4);
            std::memcpy(db + table::m_maxID, &max, 4);
            std::memcpy(db + table::m_recordsById, &first, sizeof first);
            auto* compress = reinterpret_cast<uint8_t*>(off::g_clientDbPerformCompress);
            savedCompress = *compress;
            *compress = 0;
        }
        ~PrepItemTable()
        {
            std::memcpy(db, saved.data(), saved.size());
            *reinterpret_cast<uint8_t*>(off::g_clientDbPerformCompress) = savedCompress;
        }
        PrepItemTable(const PrepItemTable&) = delete;
        PrepItemTable& operator=(const PrepItemTable&) = delete;

        /// Whether Wow.exe's own GetRecord reads the table so laid: row 106 whole, no row for 150 nor 9000.
        bool Read() const
        {
            using GetFn = int32_t(__fastcall*)(void*, void*, int32_t, void*);
            const auto get = reinterpret_cast<GetFn>(off::WowClientDB_RLE_ItemDisplayInfoRec::GetRecord);
            std::vector<uint32_t> out(off::ItemDisplayInfoRec::fields::kSize / 4 + 4, 0xCDCDCDCD);
            const bool found = get(db, nullptr, 106, out.data()) && std::equal(rows[5].begin(), rows[5].end(), out.begin());
            return found && !get(db, nullptr, kNoRow, out.data()) && !get(db, nullptr, kOutside, out.data());
        }
    };

    /// A component of 0x530 bytes drawing a model of one section an id (0 to 2000 unless given), all shown.
    struct PrepRig
    {
        GeosetSkinModel m;
        std::vector<uint8_t> component = std::vector<uint8_t>(0x530, 0);

        explicit PrepRig(const std::vector<uint32_t>& ids) : m(ids)
        {
            namespace f = off::CCharacterComponent::fields;
            // Race 1, sex 0, class 1, hair colour 2, skin 3, face 4, facial hair 5, hair style 6.
            for (uint32_t i = 0; i < 8; ++i)
                Put(f::m_data_m_preferences_m_raceID + 4 * i, i == 0 || i == 2 ? 1 : i == 1 ? 0 : i - 1);
            std::memcpy(component.data() + f::m_data_m_model, &m.model, sizeof m.model);
            for (uint32_t i = 0; i < 19; ++i)
                Put(f::m_data_m_geosets + 4 * i, i * 100 + 2);
            Put(f::m_flags, 0x4 | 0x1000);
        }
        void Put(size_t at, uint32_t v) { std::memcpy(component.data() + at, &v, 4); }
        void Item(uint32_t slot, uint32_t display) { Put(off::CCharacterComponent::fields::m_itemDisplayID + 4 * slot, display); }
        void Flags(uint32_t extra) { Put(off::CCharacterComponent::fields::m_flags, 0x4 | 0x1000 | extra); }
        void ForearmLayers(uint32_t mask) { Put(0x244, mask); } // m_section[1].m_layerMask
        void Class(uint32_t c) { Put(off::CCharacterComponent::fields::m_data_m_preferences_m_raceID + 8, c); }
        void Undress()
        {
            for (uint32_t slot = 0; slot < 12; ++slot)
                Item(slot, 0);
        }
    };

    std::vector<uint32_t> PrepSkinIds(uint32_t without = 0xFFFFFFFF)
    {
        std::vector<uint32_t> ids;
        for (uint32_t id = 0; id <= 2000; ++id)
            if (id != without)
                ids.push_back(id);
        return ids;
    }

    struct PrepRun
    {
        std::vector<std::string> calls, faceAsks, queue;
        std::string words;
        uint32_t flags = 0;
        bool operator==(const PrepRun&) const = default;
    };

    /// One prep from the rig's state: Wow.exe's own at its entry point, or the native.
    PrepRun RunPrep(PrepRig& r, bool native)
    {
        const std::vector<uint8_t> arena = r.m.arena.Save();
        const std::vector<uint8_t> component = r.component;
        g_partCalls.clear();
        g_prepFaceAsks.clear();
        if (native)
            wxl_modern_m2::character::CCharacterComponent_GeosRenderPrep(r.component.data(), nullptr);
        else
            reinterpret_cast<void(__fastcall*)(void*, void*)>(off::CCharacterComponent::GeosRenderPrep)(r.component.data(), nullptr);
        PrepRun run;
        run.calls = g_partCalls;
        run.faceAsks = g_prepFaceAsks;
        run.words = r.m.Words();
        std::memcpy(&run.flags, r.component.data() + off::CCharacterComponent::fields::m_flags, 4);
        run.queue = TakeGeosetQueue(r.m, 3); // SMemAlloc leaves the other arguments as it found them
        r.m.arena.Restore(arena);
        r.component = component;
        return run;
    }

    /// The same calls in another order: the same sets of show and optimize calls, as many unoptimize calls, the same
    /// deferred calls; the memory alike.
    bool SameInAnotherOrder(const PrepRun& a, const PrepRun& b)
    {
        struct Key
        {
            std::vector<std::string> calls, queue;
            size_t unoptimize = 0;
            bool operator==(const Key&) const = default;
        };
        auto key = [](const PrepRun& run) {
            Key k;
            for (const std::string& line : run.calls)
                if (line.rfind("unoptimize", 0) == 0)
                    ++k.unoptimize;
                else
                    k.calls.push_back(line);
            std::sort(k.calls.begin(), k.calls.end());
            k.queue = run.queue;
            std::sort(k.queue.begin(), k.queue.end());
            return k;
        };
        return key(a) == key(b) && a.words == b.words && a.flags == b.flags && a.faceAsks == b.faceAsks;
    }

    struct PrepTotals
    {
        int cases = 0, same = 0, bootsOrder = 0, differ = 0;
    };

    /// Wow.exe's prep and the native's from the rig's state: the same, or (boots of a group 0 worn) the same in
    /// another order.
    void PrepAlike(PrepRig& r, PrepTotals& t, bool bootsWorn, const char* what)
    {
        const PrepRun a = RunPrep(r, false);
        const PrepRun b = RunPrep(r, true);
        ++t.cases;
        if (a == b)
            ++t.same;
        else if (bootsWorn && SameInAnotherOrder(a, b))
            ++t.bootsOrder;
        else if (++t.differ <= 8)
        {
            std::printf("  GeosRenderPrep %s: Wow.exe and the native differ (flags %08X / %08X, words %s)\n", what, a.flags, b.flags,
                        a.words == b.words ? "alike" : "differ");
            for (size_t i = 0; i < std::max(a.calls.size(), b.calls.size()); ++i)
                std::printf("    %s | %s\n", i < a.calls.size() ? a.calls[i].c_str() : "-", i < b.calls.size() ? b.calls[i].c_str() : "-");
        }
    }

    /// Whether a display id is one of boots whose group 0 is set (the native shows 901 before hiding 501 to 599).
    bool PrepBootsWorn(uint32_t display) { return display >= 102 && display <= 107; }

    void GeosPrepTests()
    {
        namespace ch = wxl_modern_m2::character;
        PrepItemTable items;
        if (!items.Read())
        {
            Check(false, "GeosRenderPrep: Wow.exe's GetRecord reads the item rows laid in the image's table");
            return;
        }
        stock::Stub(off::CM2Model::SetGeometryVisible, reinterpret_cast<const void*>(&RecordPrepShow));
        stock::Stub(off::CM2Model::OptimizeVisibleGeometry, reinterpret_cast<const void*>(&RecordPrepOptimize));
        stock::Stub(off::CM2Model::UnoptimizeVisibleGeometry, reinterpret_cast<const void*>(&RecordGeosetUnoptimize));
        stock::Stub(off::ComponentGetSectionsRecord, reinterpret_cast<const void*>(&RecordPrepFace));
        uint8_t faceRow[0x40] = {};
        static_assert(off::CharSectionsRec::fields::m_flags + 4 <= sizeof faceRow);
        g_prepFaceRow = nullptr;

        PrepRig rig(PrepSkinIds());
        PrepTotals t;
        constexpr uint32_t kSlots[] = {0, 2, 3, 4, 5, 6, 8, 9, 10};
        // Empty, past the table, a hole, groups 0, 1, 2, 3 and 0xFFFFFFFF.
        constexpr uint32_t kVariants[] = {0, PrepItemTable::kOutside, PrepItemTable::kNoRow, 101, 102, 103, 104, 105};
        constexpr uint32_t kMixes[] = {102, 104, 106, 107};
        constexpr uint32_t kFlags[] = {0, 0x20, 0x40, 0x60};

        // Each slot alone.
        for (uint32_t slot : kSlots)
            for (uint32_t display : kVariants)
                for (uint32_t flags : kFlags)
                {
                    rig.Undress();
                    rig.Item(slot, display);
                    rig.Flags(flags);
                    PrepAlike(rig, t, slot == 6 && PrepBootsWorn(display), "of one item");
                }

        // Two slots.
        for (size_t i = 0; i < std::size(kSlots); ++i)
            for (size_t j = i + 1; j < std::size(kSlots); ++j)
                for (uint32_t a : kMixes)
                    for (uint32_t b : kMixes)
                        for (uint32_t flags : {0u, 0x60u})
                        {
                            rig.Undress();
                            rig.Item(kSlots[i], a);
                            rig.Item(kSlots[j], b);
                            rig.Flags(flags);
                            const bool boots = (kSlots[i] == 6 && PrepBootsWorn(a)) || (kSlots[j] == 6 && PrepBootsWorn(b));
                            PrepAlike(rig, t, boots, "of two items");
                        }

        // The forearm section's layers (none, bit 0, bit 1, bit 6, bit 7) under shirts, chests and gloves.
        rig.Flags(0);
        for (uint32_t mask : {0u, 0x1u, 0x2u, 0x40u, 0x80u})
            for (uint32_t shirt : {0u, 102u, 106u, 107u})
                for (uint32_t chest : {0u, 102u, 105u})
                    for (uint32_t gloves : {0u, 102u})
                    {
                        rig.Undress();
                        rig.ForearmLayers(mask);
                        rig.Item(2, shirt);
                        rig.Item(3, chest);
                        rig.Item(8, gloves);
                        PrepAlike(rig, t, false, "under forearm layers");
                    }
        rig.ForearmLayers(0);

        // Whole outfits: of each item slot, with every flag, a death knight, a face glowing by its row or not, no row.
        const uint32_t outfits[][9] = {
            {101, 102, 103, 104, 105, 106, 107, 102, 104}, {0, 107, 106, 105, 104, 103, 102, 101, 106},
            {104, 104, 104, 104, 104, 104, 104, 104, 104}, {0, 105, 0, 105, 105, 105, 105, 105, 105},
        };
        auto wear = [&](const uint32_t (&outfit)[9]) {
            rig.Undress();
            for (size_t s = 0; s < std::size(kSlots); ++s)
                rig.Item(kSlots[s], outfit[s]);
            return PrepBootsWorn(outfit[5]);
        };
        uint8_t* const flagWord = faceRow + off::CharSectionsRec::fields::m_flags;
        for (const auto& outfit : outfits)
            for (uint32_t flags : kFlags)
                for (int face = 0; face < 4; ++face)
                {
                    const bool boots = wear(outfit);
                    rig.Flags(flags);
                    rig.Class(face == 0 ? 6 : 1);
                    const uint32_t bits = face == 1 ? 0x4u : face == 2 ? 0x3u : 0u;
                    std::memcpy(flagWord, &bits, 4);
                    g_prepFaceRow = face == 3 ? nullptr : faceRow;
                    PrepAlike(rig, t, boots, face == 0 ? "of a death knight" : face == 1 ? "of a glowing face" : "of a face");
                }
        rig.Class(1);
        g_prepFaceRow = nullptr;

        // A loading model: every call queued, in order.
        rig.m.Loading(0);
        for (const auto& outfit : outfits)
            for (uint32_t flags : {0u, 0x60u})
            {
                const bool boots = wear(outfit);
                rig.Flags(flags);
                PrepAlike(rig, t, boots, "on a loading model");
            }
        rig.m.model->m_fFlags = 1;

        std::printf("GeosRenderPrep beside Wow.exe's: %d cases, %d alike, %d alike but for the boots' order, %d differ\n", t.cases, t.same,
                    t.bootsOrder, t.differ);
        Check(t.differ == 0 && t.same + t.bootsOrder == t.cases,
              "CCharacterComponent::GeosRenderPrep: Wow.exe's sections, flags, calls and deferred calls (the boots' 901 shown first)");

        // A skin of no 404: the gloves of group 3 leave group 4 as the body set it, where Wow.exe's own hides it.
        {
            PrepRig holed(PrepSkinIds(404));
            holed.Item(8, 104);
            const PrepRun a = RunPrep(holed, false);
            const PrepRun b = RunPrep(holed, true);
            const auto has = [](const PrepRun& run, const char* line) { return std::find(run.calls.begin(), run.calls.end(), line) != run.calls.end(); };
            Check(has(a, "show 401 to 499: 0") && !has(b, "show 401 to 499: 0") && a.words != b.words && b.calls.back() == "optimize" &&
                      b.flags == 0x1000,
                  "gloves whose geoset the skin lacks leave their group to the body (Wow.exe's own hides it)");
        }

        // A newer model: the native's fallback past 2000 where Wow.exe's own has none; retail characters off, as the client.
        {
            PrepRig newer(PrepSkinIds());
            newer.m.Newer();
            const uint32_t outfit[9] = {0, 0, 0, 0, 0, 102, 0, 0, 0};
            for (size_t s = 0; s < std::size(kSlots); ++s)
                newer.Item(kSlots[s], outfit[s]);
            const PrepRun a = RunPrep(newer, false);
            const PrepRun b = RunPrep(newer, true);
            Check(!(a == b) && !SameInAnotherOrder(a, b), "a newer model's prep differs from Wow.exe's own (its fallback past 2000)");
            ch::Configure(false);
            PrepTotals retailOff;
            PrepAlike(newer, retailOff, true, "on a newer model, retail characters off");
            ch::Configure(true);
            Check(retailOff.differ == 0, "retail characters off: a newer model's prep as Wow.exe's own but for the boots' order");
        }

        stock::Unstub(off::ComponentGetSectionsRecord);
        stock::Unstub(off::CM2Model::UnoptimizeVisibleGeometry);
        stock::Unstub(off::CM2Model::OptimizeVisibleGeometry);
        stock::Unstub(off::CM2Model::SetGeometryVisible);
    }
