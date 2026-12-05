// SPDX-License-Identifier: GPL-3.0-or-later
// The native stock test's CM2Model::SetGeometryVisible through Wow.exe's entry point (its own function, then the
// native laid over it), on made-up models of the client's and on the first skin of every client model of
// WXL_STOCK_MODELS: the section words, CM2Model::UnoptimizeVisibleGeometry's calls (and what the sections showed then),
// SMemAlloc's asks and the deferred calls; then what a newer model's sections of a level give each. Uses the particle
// tests' Arena, Note, AddressOf and Through.

#pragma once

    // ---- CM2Model::SetGeometryVisible ----

    /// A made-up model whose skin has one section a given id, its shared model, scene and section words in one arena;
    /// loaded, every section shown (1).
    struct GeosetSkinModel
    {
        Arena arena;
        uint32_t count;
        CM2Shared* shared = nullptr;
        M2SkinSection* sections = nullptr;
        CM2Model* model = nullptr;
        bool newer = false;

        static uint32_t ArenaSize(size_t n)
        {
            return static_cast<uint32_t>(sizeof(CM2Shared) + sizeof(M2SkinProfile) + sizeof(CM2Model) + sizeof(CM2Scene) +
                                         (n + 1) * (sizeof(M2SkinSection) + sizeof(uint32_t)) + 16 * 8);
        }
        explicit GeosetSkinModel(const std::vector<uint32_t>& ids) : arena(ArenaSize(ids.size())), count(static_cast<uint32_t>(ids.size()))
        {
            shared = arena.New<CM2Shared>();
            std::snprintf(shared->m_fileName, sizeof shared->m_fileName, "invented\\geosets.m2");
            auto* skin = arena.New<M2SkinProfile>();
            sections = arena.New<M2SkinSection>(count + 1);
            skin->m_skinSections.m_count = count;
            skin->m_skinSections.m_offset = AddressOf(sections);
            for (uint32_t i = 0; i < count; ++i)
                sections[i].m_skinSectionId = ids[i];
            shared->m_skinData = skin;
            model = arena.New<CM2Model>();
            model->m_fFlags = 1;
            model->m_shared = shared;
            model->m_scene = arena.New<CM2Scene>();
            model->m_scene->m_time = 4321;
            model->m_modelCallTail = &model->m_modelCallList;
            model->m_skinSections = arena.New<uint32_t>(count + 1);
            for (uint32_t i = 0; i < count; ++i)
                model->m_skinSections[i] = 1;
        }
        GeosetSkinModel(const GeosetSkinModel&) = delete;
        GeosetSkinModel& operator=(const GeosetSkinModel&) = delete;

        /// A newer model's side (bind::Newer).
        void Newer()
        {
            wxl_modern_m2::bind::AddModel(shared, nullptr, 0);
            newer = true;
        }
        /// The model made a loading one, with `queued` deferred calls already in its list (type 99).
        void Loading(uint32_t queued)
        {
            model->m_fFlags = 0;
            for (uint32_t i = 0; i < queued; ++i)
            {
                CM2ModelCall* call = arena.New<CM2ModelCall>();
                call->m_type = 99;
                *model->m_modelCallTail = call;
                model->m_modelCallTail = &call->m_next;
            }
        }
        /// The section words, one line.
        std::string Words() const
        {
            std::string line = "sections";
            for (uint32_t i = 0; i < count; ++i)
                line += " " + std::to_string(model->m_skinSections[i]);
            return line;
        }
        ~GeosetSkinModel()
        {
            if (newer)
                wxl_modern_m2::bind::RemoveModel(shared);
        }
    };

    /// A loading model's deferred calls: each one's type, time and first `args` arguments (every one by default), then
    /// whether the tail is the last link. The calls the run allocated are freed and the list left empty.
    std::vector<std::string> TakeGeosetQueue(const GeosetSkinModel& m, uint32_t args = 17)
    {
        std::vector<std::string> out;
        CM2ModelCall** link = &m.model->m_modelCallList;
        for (CM2ModelCall* call = *link; call; call = *link)
        {
            char head[64];
            std::snprintf(head, sizeof head, "call %u at %u:", call->m_type, call->m_time);
            std::string line = head;
            for (uint32_t a = 0; a < args && a < 17; ++a)
            {
                char arg[16];
                std::snprintf(arg, sizeof arg, " %08X", static_cast<uint32_t>(call->m_args[a]));
                line += arg;
            }
            out.push_back(line);
            link = &call->m_next;
        }
        out.emplace_back(m.model->m_modelCallTail == link ? "tail on the last link" : "tail elsewhere");
        for (CM2ModelCall* call = m.model->m_modelCallList; call;)
        {
            CM2ModelCall* next = call->m_next;
            if (!m.arena.Holds(call))
                std::free(call);
            call = next;
        }
        m.model->m_modelCallList = nullptr;
        m.model->m_modelCallTail = &m.model->m_modelCallList;
        return out;
    }

    bool g_geosetAllocFails = false; // SMemAlloc's recorder gives null

    /// SMemAlloc's asks noted; the block filled with 0xCD (zeroed for flag 8), so that a word left unwritten shows.
    void* __stdcall RecordGeosetAlloc(size_t size, const char* name, int32_t line, uint32_t flags)
    {
        Note("SMemAlloc %u \"%s\" line %d flags %u", static_cast<uint32_t>(size), name ? name : "(null)", line, flags);
        if (g_geosetAllocFails)
            return nullptr;
        void* p = std::malloc(size ? size : 1);
        if (p)
            std::memset(p, flags & 8 ? 0 : 0xCD, size);
        return p;
    }

    /// CM2Model::UnoptimizeVisibleGeometry noted, with how many sections the model shows then.
    void __fastcall RecordGeosetUnoptimize(CM2Model* model, void*)
    {
        uint32_t shown = 0;
        const M2SkinProfile* skin = model->m_shared ? model->m_shared->m_skinData : nullptr;
        for (uint32_t i = 0; skin && i < skin->m_skinSections.m_count; ++i)
            shown += model->m_skinSections[i] != 0;
        Note("unoptimize, %u shown", shown);
    }

    using GeometryVisibleFn = void(__fastcall*)(CM2Model*, void*, uint32_t, uint32_t, int32_t);

    struct GeosetAsk
    {
        uint32_t first, last;
        int32_t visible;
    };

    /// What `asks` in turn do from the arena's `start`: the calls noted, the section words, the deferred calls.
    std::vector<std::string> AskGeosets(GeosetSkinModel& m, const std::vector<uint8_t>& start, bool native, const std::vector<GeosetAsk>& asks)
    {
        m.arena.Restore(start);
        g_partCalls.clear();
        for (const GeosetAsk& a : asks)
            Through<GeometryVisibleFn>(off::CM2Model::SetGeometryVisible,
                                       native ? reinterpret_cast<const void*>(&wxl_modern_m2::native::CM2Model_SetGeometryVisible) : nullptr,
                                       m.model, nullptr, a.first, a.last, a.visible);
        std::vector<std::string> out = g_partCalls;
        out.push_back(m.Words());
        for (std::string& line : TakeGeosetQueue(m))
            out.push_back(std::move(line));
        return out;
    }

    /// The ids of a skin file's sections (M2SkinProfile: m_skinSections at 0x1C, 0x30 bytes a section, its id first);
    /// empty when the file holds none or is cut short.
    std::vector<uint32_t> SkinFileSectionIds(const std::vector<uint8_t>& skin)
    {
        std::vector<uint32_t> ids;
        if (skin.size() < 0x24)
            return ids;
        uint32_t n = 0, at = 0;
        std::memcpy(&n, skin.data() + 0x1C, 4);
        std::memcpy(&at, skin.data() + 0x20, 4);
        if (static_cast<uint64_t>(at) + static_cast<uint64_t>(n) * sizeof(M2SkinSection) > skin.size())
            return ids;
        for (uint32_t i = 0; i < n; ++i)
        {
            uint32_t id = 0;
            std::memcpy(&id, skin.data() + at + static_cast<size_t>(i) * sizeof(M2SkinSection), 4);
            ids.push_back(id);
        }
        return ids;
    }

    void GeometryVisibleTests()
    {
        stock::Stub(off::CM2Model::UnoptimizeVisibleGeometry, reinterpret_cast<const void*>(&RecordGeosetUnoptimize));
        stock::Stub(off::SMemAlloc, reinterpret_cast<const void*>(&RecordGeosetAlloc));
        int same = 0, cases = 0;
        auto alike = [&](GeosetSkinModel& m, const std::vector<GeosetAsk>& asks, const char* what) {
            const std::vector<uint8_t> start = m.arena.Save();
            const auto a = AskGeosets(m, start, false, asks);
            const auto b = AskGeosets(m, start, true, asks);
            m.arena.Restore(start);
            ++cases;
            same += a == b;
            if (a != b)
            {
                std::printf("  SetGeometryVisible %s: Wow.exe and the native differ\n", what);
                for (size_t i = 0; i < std::max(a.size(), b.size()); ++i)
                    std::printf("    %s | %s\n", i < a.size() ? a[i].c_str() : "-", i < b.size() ? b[i].c_str() : "-");
            }
            return b;
        };

        // A model of the client's: two sections of 101, an id past 16 bits, the largest id; then the same model with
        // words of 0, 1 and 7 to begin with.
        const std::vector<uint32_t> ids = {0, 1, 101, 102, 101, 199, 201, 0x10065, 0xFFFFFFFF, 1703, 2000};
        const std::vector<std::pair<std::vector<GeosetAsk>, const char*>> asks = {
            {{{5, 4, 0}}, "of first past last"},
            {{{201, 101, 1}}, "of first past last, shown"},
            {{{101, 101, 1}}, "of sections already shown"},
            {{{101, 101, 0}}, "of one id on two sections"},
            {{{0, 0xFFFFFFFF, 0}}, "of every id"},
            {{{100, 199, 0}, {100, 199, 5}, {100, 199, 1}}, "of 0, then 5, then 1 (5 kept)"},
            {{{0x65, 0x65, 0}}, "of an id whose 16 low bits only are another's"},
            {{{0x10065, 0x10065, 0}}, "of an id past 16 bits"},
            {{{0, 2000, 0}, {0, 2000, 0}}, "of the same range twice"},
            {{{1, 1, -1}}, "of a negative visible"},
            {{{0xFFFFFFFF, 0xFFFFFFFF, 0}}, "of the largest id"},
            {{{1700, 1799, 0}, {1703, 1703, 1}}, "of a group hidden, one shown"},
        };
        {
            GeosetSkinModel m(ids);
            for (const auto& [list, what] : asks)
                alike(m, list, what);
            GeosetSkinModel mixed(ids);
            for (uint32_t i = 0; i < mixed.count; ++i)
                mixed.model->m_skinSections[i] = i % 3 == 0 ? 0 : i % 3 == 1 ? 1 : 7;
            for (const auto& [list, what] : asks)
                alike(mixed, list, what);
            GeosetSkinModel bare(std::vector<uint32_t>{});
            alike(bare, {{0, 0xFFFFFFFF, 0}}, "of a skin of no section");
        }

        // A loading model: each ask queued (type 1, the scene's time, first, last, visible), behind a call already
        // there; none when SMemAlloc gives null.
        {
            GeosetSkinModel loading(ids);
            loading.Loading(0);
            alike(loading, {{101, 101, 0}}, "on a loading model");
            alike(loading, {{5, 4, 1}, {0, 0xFFFFFFFF, -1}, {7, 7, 5}}, "three times on a loading model");
            GeosetSkinModel queued(ids);
            queued.Loading(1);
            alike(queued, {{1703, 1703, 1}}, "on a loading model with a call queued");
            g_geosetAllocFails = true;
            const auto none = alike(queued, {{1703, 1703, 1}}, "on a loading model, SMemAlloc giving null");
            g_geosetAllocFails = false;
            Check(none.size() == 4 && none[2].rfind("call 99 ", 0) == 0, "a failed allocation queues nothing");

            // The native alone reads neither the shared model nor the section words of a loading model.
            queued.model->m_shared = nullptr;
            queued.model->m_skinSections = nullptr;
            g_partCalls.clear();
            wxl_modern_m2::native::CM2Model_SetGeometryVisible(queued.model, nullptr, 3, 9, 1);
            const auto q = TakeGeosetQueue(queued);
            Check(q.size() == 3 && q[1].rfind("call 1 at 4321: 00000003 00000009 00000001 CDCDCDCD", 0) == 0,
                  "a loading model's ask queued without its skin read");
        }

        // A newer model whose sections are all of level 0: as the client's.
        {
            GeosetSkinModel flat({0, 101, 102, 702, 1703, 0xFFFF});
            flat.Newer();
            alike(flat, {{101, 101, 0}}, "on a newer model of level 0");
            alike(flat, {{0, 0xFFFFFFFF, 0}, {700, 799, 5}}, "on a newer model of level 0, every id");
        }
        Check(same == cases, "CM2Model::SetGeometryVisible: Wow.exe's section words, unoptimize calls, allocations and deferred calls");

        // A newer model's sections of a level (101 at level 1, 702 at level 2): found by their 16-bit id by the native
        // alone.
        {
            GeosetSkinModel levels({101, 0x10000 | 101, 0x20000 | 702});
            levels.Newer();
            const std::vector<uint8_t> start = levels.arena.Save();
            const auto wow101 = AskGeosets(levels, start, false, {{101, 101, 0}});
            const auto ours101 = AskGeosets(levels, start, true, {{101, 101, 0}});
            const auto wow702 = AskGeosets(levels, start, false, {{702, 702, 0}});
            const auto ours702 = AskGeosets(levels, start, true, {{702, 702, 0}});
            levels.arena.Restore(start);
            const std::string tail = "tail on the last link";
            Check(wow101 == std::vector<std::string>{"unoptimize, 2 shown", "sections 0 1 1", tail} &&
                      ours101 == std::vector<std::string>{"unoptimize, 1 shown", "sections 0 0 1", tail},
                  "a newer section of level 1 hidden by its 16-bit id by the native, left by Wow.exe's own");
            Check(wow702 == std::vector<std::string>{"sections 1 1 1", tail} &&
                      ours702 == std::vector<std::string>{"unoptimize, 2 shown", "sections 1 1 0", tail},
                  "a newer section of level 2 found by the native alone, one unoptimize call after the writes");
        }

        // The first skin of every client model.
        if (const char* dir = std::getenv("WXL_STOCK_MODELS"); dir && *dir)
        {
            int skins = 0, skinsSame = 0;
            EachModel(dir, [&](const std::string& path, const std::vector<uint8_t>&) {
                const std::vector<uint32_t> skinIds = SkinFileSectionIds(ReadAll(path.substr(0, path.size() - 3) + "00.skin"));
                if (skinIds.empty())
                    return;
                GeosetSkinModel m(skinIds);
                std::vector<GeosetAsk> each = {{0, 0xFFFFFFFF, 0}, {0, 0xFFFF, 5}, {0, 0xFFFF, 1}};
                std::set<uint32_t> distinct(skinIds.begin(), skinIds.end());
                for (uint32_t id : distinct)
                    if (each.size() < 64)
                        each.push_back({id, id, 0});
                each.push_back({1, 0, 1});
                const int before = same;
                alike(m, {{0, 0xFFFFFFFF, 0}}, path.c_str());
                alike(m, each, path.c_str());
                ++skins;
                skinsSame += same - before == 2;
            });
            std::printf("SetGeometryVisible on client skins: %d / %d as Wow.exe\n", skinsSame, skins);
            Check(skins > 0 && skinsSame == skins, "CM2Model::SetGeometryVisible on every client skin as Wow.exe");
        }

        stock::Stub(off::SMemAlloc, reinterpret_cast<const void*>(&SMemAllocStub));
        stock::Unstub(off::CM2Model::UnoptimizeVisibleGeometry);
    }
