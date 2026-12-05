// SPDX-License-Identifier: GPL-3.0-or-later
// The native stock test's batch readers on invented models: CM2Model::GetNumGeometryBatches, GetNumCombinableDoodadBatches,
// GetNumPrimitives and GatherModelBatchesShadowMap, Wow.exe's own beside the natives on the same model (the same results,
// the same calls to the stubs in the same order, the same memory after each); then what the natives alone give a newer
// model's effect 0 and fades, and a static model of several bones behind its scene.

#pragma once

    // ---- the batch readers beside Wow.exe's, on invented models ----

    constexpr uint8_t kStubIncompatible = 0x10; ///< M2Batch::m_flags bit the stub of IsBatchDoodadCompatible refuses
    constexpr uint32_t kRigSections = 3, kRigColors = 2, kRigWeights = 2, kRigMaterials = 6, kRigEmitters = 3;
    constexpr uint32_t kRigBones = 4, kRigBatches = 12, kRigListRoom = 32;

    bool g_waitEndsRead = false;        ///< the stub of AsyncFileReadWait ends the read of g_waitShared
    CM2Shared* g_waitShared = nullptr;

    int32_t __cdecl RecordWait(CAsyncObject* object)
    {
        Note("wait %08X", AddressOf(object));
        if (g_waitEndsRead && g_waitShared)
            g_waitShared->m_asyncObject = nullptr;
        return 1;
    }
    int32_t __fastcall RecordInitializeLoaded(CM2Model* m, void*)
    {
        Note("initialize %08X", AddressOf(m));
        return 1;
    }
    void __fastcall RecordAnimateSM(CM2Model* m, void*) { Note("animate %08X", AddressOf(m)); }
    int32_t __fastcall RecordCompatible(CM2Model* m, void*, const M2Batch* batch)
    {
        Note("compatible %08X %08X", AddressOf(m), AddressOf(batch));
        return (batch->m_flags & kStubIncompatible) ? 0 : 1;
    }
    /// An invented emitter's triangles: its first dword.
    uint32_t EmitterValue(const void* emitter)
    {
        uint32_t v;
        std::memcpy(&v, emitter, 4);
        return v;
    }
    uint32_t __fastcall RecordRibbonCount(CRibbonEmitter* e, void*)
    {
        Note("ribbon %08X", AddressOf(e));
        return EmitterValue(e);
    }
    uint32_t __fastcall RecordParticleCount(CParticleEmitter2* e, void*)
    {
        Note("particle %08X", AddressOf(e));
        return EmitterValue(e);
    }

    /// One invented model of a rig, its block, skin, shared model and instance in the rig's arena.
    struct BatchModel
    {
        M2Data* data = nullptr;
        M2SkinProfile* skin = nullptr;
        CM2Shared* shared = nullptr;
        CM2Model* model = nullptr;
        M2Batch* batches = nullptr;
        M2SkinSection* sections = nullptr; ///< the shared model's copy, the one counted
        uint32_t* shown = nullptr;
    };

    /// Invented models in one arena, and the two lists the shadow gather fills (room for kRigListRoom each).
    struct BatchRig
    {
        Arena arena{0x10000};
        BatchModel main;
        CModelBatchList* lists = nullptr; ///< untextured, textured

        explicit BatchRig(uint32_t version = wxl_modern_m2::format::kClientVersion)
        {
            main = Make(version, kRigBatches);
            CModelBatch* entries = arena.New<CModelBatch>(2 * kRigListRoom);
            lists = arena.New<CModelBatchList>(2);
            lists[0] = {entries, 0, kRigListRoom};
            lists[1] = {entries + kRigListRoom, 0, kRigListRoom};
        }
        void Capacity(uint32_t n) { lists[0].m_maxCount = lists[1].m_maxCount = n; }

        /// A ready model of `batchCount` batches over three sections, one bone, every material kind in turn, every
        /// batch textured at weight 1, its sections shown, its colours and weights at 1, ribbons hidden, particles idle.
        BatchModel Make(uint32_t version, uint32_t batchCount)
        {
            BatchModel m;
            m.data = arena.New<M2Data>();
            m.data->m_magic = 0x3032444D;
            m.data->m_version = version;
            m.data->m_colors = {kRigColors, AddressOf(arena.New<M2Color>(kRigColors))};
            auto* combos = arena.New<uint16_t>(kRigWeights);
            combos[0] = 1, combos[1] = 0;
            m.data->m_textureWeightCombos = {kRigWeights, AddressOf(combos)};
            auto* materials = arena.New<M2Material>(kRigMaterials);
            const M2Material kinds[kRigMaterials] = {{0, 0}, {0, 1}, {0, 2}, {0x80, 2}, {0x40, 0}, {0x80, 4}};
            std::copy(std::begin(kinds), std::end(kinds), materials);
            m.data->m_materials = {kRigMaterials, AddressOf(materials)};
            m.data->m_bones = {1, AddressOf(arena.New<M2CompBone>(kRigBones))};
            m.data->m_ribbons = {0, AddressOf(arena.New<M2Ribbon>(kRigEmitters))};
            m.data->m_particles = {0, AddressOf(arena.New<uint8_t>(kClientStride * kRigEmitters))};

            auto* skinSections = arena.New<M2SkinSection>(kRigSections);
            m.sections = arena.New<M2SkinSection>(kRigSections);
            for (uint32_t s = 0; s < kRigSections; ++s)
            {
                skinSections[s].m_indexCount = static_cast<uint16_t>(30 + s);  // the skin's own: never counted
                m.sections[s].m_indexCount = static_cast<uint16_t>(60 + 5 * s); // 60, 65, 70: thirds 20, 21, 23
            }
            m.batches = arena.New<M2Batch>(batchCount + 1);
            for (uint32_t i = 0; i < batchCount; ++i)
            {
                M2Batch& b = m.batches[i];
                b.m_skinSectionIndex = static_cast<uint16_t>(i % kRigSections);
                b.m_colorIndex = 0xFFFF;
                b.m_materialIndex = static_cast<uint16_t>(i % kRigMaterials);
                b.m_textureCount = 1;
                b.m_textureWeightComboIndex = 1; // weight 0
                b.m_flags = i % 4 == 3 ? kStubIncompatible : 0;
            }
            m.skin = arena.New<M2SkinProfile>();
            m.skin->m_skinSections = {kRigSections, AddressOf(skinSections)};
            m.skin->m_batches = {batchCount, AddressOf(m.batches)};

            m.shared = arena.New<CM2Shared>();
            m.shared->m_cache = g_cache;
            m.shared->m_flags = 0x3; // read and parsed
            m.shared->m_data = m.data;
            m.shared->m_skinData = m.skin;
            m.shared->m_skinSections = m.sections;
            std::snprintf(m.shared->m_fileName, sizeof m.shared->m_fileName, "invented\\batches.m2");

            CM2Model& model = *(m.model = arena.New<CM2Model>());
            model.m_fFlags = 0x11; // ready, a doodad
            model.m_shared = m.shared;
            m.shown = arena.New<uint32_t>(kRigSections);
            for (uint32_t s = 0; s < kRigSections; ++s)
                m.shown[s] = 1;
            model.m_skinSections = m.shown;
            model.m_colors = arena.New<M2ModelColor>(kRigColors + 1);
            for (uint32_t c = 0; c <= kRigColors; ++c) // one past the colours at 0: it hides a batch if ever read
                model.m_colors[c].m_alphaTrack.m_currentValue = c < kRigColors ? 1.0f : 0.0f;
            model.m_textureWeights = arena.New<M2ModelTrack_float>(kRigWeights);
            for (uint32_t w = 0; w < kRigWeights; ++w)
                model.m_textureWeights[w].m_currentValue = 1.0f;
            model.m_alpha = model.m_effectiveAlpha = 1.0f;
            model.m_ribbons = arena.New<M2ModelRibbon>(kRigEmitters);
            model.m_ribbonEmitters = arena.New<CRibbonEmitter*>(kRigEmitters);
            model.m_particles = arena.New<M2ModelParticle>(kRigEmitters);
            model.m_particleEmitters = arena.New<CParticleEmitter2*>(kRigEmitters);
            for (uint32_t e = 0; e < kRigEmitters; ++e)
            {
                auto* ribbon = arena.New<uint32_t>(4);
                auto* particle = arena.New<uint32_t>(4);
                ribbon[0] = 100 + e, particle[0] = 1000 + 10 * e;
                model.m_ribbonEmitters[e] = reinterpret_cast<CRibbonEmitter*>(ribbon);
                model.m_particleEmitters[e] = reinterpret_cast<CParticleEmitter2*>(particle);
            }
            model.m_boneMatrices = arena.New<C44Matrix>(kRigBones);
            auto* floats = reinterpret_cast<float*>(model.m_boneMatrices);
            for (uint32_t f = 0; f < 16 * kRigBones; ++f)
                floats[f] = static_cast<float>(f + 1);
            return m;
        }

        /// `count` ready children attached to the main model, in order.
        void Children(uint32_t count)
        {
            CM2Model** link = &main.model->m_attachList;
            for (uint32_t c = 0; c < count; ++c)
            {
                CM2Model* child = Make(wxl_modern_m2::format::kClientVersion, 5 + c).model;
                child->m_attachParent = main.model;
                child->m_attachPrev = link;
                *link = child;
                link = &child->m_attachNext;
            }
        }

        /// The main model's optimized geometry: a copy of its first batches over sections of their own, section 1 of
        /// the skin hidden (the optimized batches pay it no heed).
        M2ModelOptGeo* Optimized()
        {
            auto* geo = arena.New<M2ModelOptGeo>();
            geo->m_batchCount = kRigBatches - 2;
            geo->m_batches = arena.New<M2Batch>(geo->m_batchCount);
            std::memcpy(geo->m_batches, main.batches, sizeof(M2Batch) * geo->m_batchCount);
            geo->m_skinSections = arena.New<M2SkinSection>(kRigSections);
            geo->m_skinSectionCount = kRigSections;
            for (uint32_t s = 0; s < kRigSections; ++s)
                geo->m_skinSections[s].m_indexCount = static_cast<uint16_t>(90 + 7 * s); // thirds 30, 32, 34
            main.model->m_optGeo = geo;
            main.shown[1] = 0;
            return geo;
        }

        /// The main model's ribbons and particles: ribbons 0 and 2 shown, particles 0 and 1 active.
        void Emitters()
        {
            main.data->m_ribbons.m_count = main.data->m_particles.m_count = kRigEmitters;
            main.model->m_ribbons[0].m_visibilityTrack.m_currentValue = 1;
            main.model->m_ribbons[2].m_visibilityTrack.m_currentValue = 1;
            main.model->m_particles[0].m_active = 1;
            main.model->m_particles[1].m_active = 1;
        }

        /// The main model still loading: kReady clear, its own initialization pending or not, its shared model's read
        /// pending or not.
        void Loading(bool pending, bool read)
        {
            main.model->m_fFlags = 0x10;
            main.model->m_flags = pending ? 0x20 : 0;
            main.shared->m_asyncObject = read ? arena.New<CAsyncObject>() : nullptr;
            g_waitShared = main.shared;
        }
    };

    /// What the four readers did on a rig, each from the same start: its result, the stubs' calls, the arena after.
    struct BatchRun
    {
        uint32_t geometry = 0, combinable = 0, primitives = 0;
        std::vector<std::string> calls[4];
        std::vector<uint8_t> after[4];
    };

    BatchRun RunBatchReaders(BatchRig& rig, const std::vector<uint8_t>& start, bool native)
    {
        namespace nat = wxl_modern_m2::native;
        CM2Model* model = rig.main.model;
        BatchRun r;
        auto step = [&](int k, auto&& call) {
            rig.arena.Restore(start);
            g_partCalls.clear();
            call();
            r.calls[k] = g_partCalls;
            r.after[k] = rig.arena.Save();
        };
        step(0, [&] {
            r.geometry = native ? nat::CM2Model_GetNumGeometryBatches(model, nullptr)
                                : reinterpret_cast<CountFn>(off::CM2Model::GetNumGeometryBatches)(model, nullptr);
        });
        step(1, [&] {
            r.combinable = native ? nat::CM2Model_GetNumCombinableDoodadBatches(model, nullptr)
                                  : reinterpret_cast<CountFn>(off::CM2Model::GetNumCombinableDoodadBatches)(model, nullptr);
        });
        step(2, [&] {
            r.primitives = native ? nat::CM2Model_GetNumPrimitives(model, nullptr)
                                  : reinterpret_cast<CountFn>(off::CM2Model::GetNumPrimitives)(model, nullptr);
        });
        // The gather through the client's entry, the native laid over it: the children go the same way.
        step(3, [&] {
            if (native)
                stock::Stub(off::CM2Model::GatherModelBatchesShadowMap,
                            reinterpret_cast<const void*>(&nat::CM2Model_GatherModelBatchesShadowMap));
            reinterpret_cast<GatherFn>(off::CM2Model::GatherModelBatchesShadowMap)(model, nullptr, rig.lists[0], rig.lists[1]);
            if (native)
                stock::Unstub(off::CM2Model::GatherModelBatchesShadowMap);
        });
        rig.arena.Restore(start);
        return r;
    }

    /// Two runs alike; what differs printed.
    bool SameBatchRuns(const BatchRun& a, const BatchRun& b, const char* what)
    {
        static const char* const kReaders[] = {"geometry", "combinable", "primitives", "shadow gather"};
        bool same = a.geometry == b.geometry && a.combinable == b.combinable && a.primitives == b.primitives;
        if (!same)
            std::printf("  %s: Wow.exe %u %u %u, native %u %u %u\n", what, a.geometry, a.combinable, a.primitives, b.geometry,
                        b.combinable, b.primitives);
        for (int k = 0; k < 4; ++k)
        {
            if (a.calls[k] != b.calls[k])
            {
                same = false;
                std::printf("  %s, %s: %zu calls by Wow.exe, %zu by the native\n", what, kReaders[k], a.calls[k].size(), b.calls[k].size());
                Differ(kReaders[k], a.calls[k], b.calls[k]);
            }
            const auto at = std::mismatch(a.after[k].begin(), a.after[k].end(), b.after[k].begin(), b.after[k].end());
            if (at.first != a.after[k].end())
            {
                same = false;
                std::printf("  %s, %s: memory differs from arena byte 0x%zX\n", what, kReaders[k],
                            static_cast<size_t>(at.first - a.after[k].begin()));
            }
        }
        return same;
    }

    struct BatchCase
    {
        const char* name;
        void (*setup)(BatchRig&);
    };

    const float kNaN = std::nanf("");

    const BatchCase kBatchCases[] = {
        {"materials 0x40, 0x80 with modes 2 and 4, modes 0, 1 and 2; batches marked 0x4 or of a second layer", [](BatchRig& r) {
             r.main.batches[6].m_flags |= 0x4;
             r.main.batches[7].m_materialLayer = 1;
         }},
        {"a colour at 0", [](BatchRig& r) {
             r.main.batches[1].m_colorIndex = 0;
             r.main.model->m_colors[0].m_alphaTrack.m_currentValue = 0.0f;
         }},
        {"a colour index past the colours", [](BatchRig& r) { r.main.batches[2].m_colorIndex = kRigColors; }},
        {"a texture weight NaN, a batch without textures", [](BatchRig& r) {
             r.main.batches[5].m_textureWeightComboIndex = 0; // weight 1
             r.main.batches[0].m_textureCount = 0;
             r.main.batches[0].m_textureWeightComboIndex = 0;
             r.main.model->m_textureWeights[1].m_currentValue = kNaN;
         }},
        {"the model's alpha 0", [](BatchRig& r) { r.main.model->m_alpha = 0.0f; }},
        {"the model's alpha at 0.0001", [](BatchRig& r) { r.main.model->m_alpha = 0.0001f; }},
        {"the model's alpha just under 0.0001", [](BatchRig& r) { r.main.model->m_alpha = std::nextafter(0.0001f, 0.0f); }},
        {"the model's alpha 0.5", [](BatchRig& r) { r.main.model->m_alpha = 0.5f; }},
        {"the model's alpha at 0.55", [](BatchRig& r) { r.main.model->m_alpha = 0.55f; }},
        {"the model's alpha NaN", [](BatchRig& r) { r.main.model->m_alpha = kNaN; }},
        {"the model's alpha +infinity", [](BatchRig& r) { r.main.model->m_alpha = HUGE_VALF; }},
        {"the model's alpha -infinity", [](BatchRig& r) { r.main.model->m_alpha = -HUGE_VALF; }},
        {"a section hidden", [](BatchRig& r) { r.main.shown[1] = 0; }},
        {"the optimized geometry, a section hidden", [](BatchRig& r) { r.Optimized(); }},
        {"the client's merged-layer mark", [](BatchRig& r) { r.main.batches[3].m_shader = 0x8000; }},
        {"a full list", [](BatchRig& r) { r.Capacity(2); }},
        {"no room in the lists", [](BatchRig& r) { r.Capacity(0); }},
        {"no batches", [](BatchRig& r) { r.main.skin->m_batches.m_count = 0; }},
        {"not ready, its read pending at both waits, initializable", [](BatchRig& r) { r.Loading(true, true); }},
        {"not ready, its read ended by the first wait", [](BatchRig& r) {
             r.Loading(true, true);
             g_waitEndsRead = true;
         }},
        {"not ready, no read, its initialization not pending", [](BatchRig& r) { r.Loading(false, false); }},
        {"not ready, its shared model read but not parsed", [](BatchRig& r) {
             r.Loading(true, false);
             r.main.shared->m_flags = 0x1;
         }},
        {"ribbons shown and particles active", [](BatchRig& r) { r.Emitters(); }},
        {"particles active, the effective alpha 0", [](BatchRig& r) {
             r.Emitters();
             r.main.model->m_effectiveAlpha = 0.0f;
         }},
        {"particles active, the effective alpha at 0.0001", [](BatchRig& r) {
             r.Emitters();
             r.main.model->m_effectiveAlpha = 0.0001f;
         }},
        {"particles active, the effective alpha NaN", [](BatchRig& r) {
             r.Emitters();
             r.main.model->m_effectiveAlpha = kNaN;
         }},
        {"a parent of two children", [](BatchRig& r) { r.Children(2); }},
        {"a parent without batches, one child", [](BatchRig& r) {
             r.Children(1);
             r.main.skin->m_batches.m_count = 0;
         }},
        {"three bones, animated this frame", [](BatchRig& r) {
             r.main.data->m_bones.m_count = 3;
             r.main.model->m_scene = r.arena.New<CM2Scene>();
             r.main.model->m_scene->m_frameStamp = r.main.model->m_frameStamp = 7;
         }},
        {"three bones, no scene", [](BatchRig& r) { r.main.data->m_bones.m_count = 3; }},
    };

    /// The natives alone: a newer model's effect 0 drawn, counted, asked and shadowed, its fade drawn and counted but
    /// casting no shadow; the optimized batches asked by their own addresses; a static model's bones aligned.
    void BatchReaderDifferences()
    {
        namespace nat = wxl_modern_m2::native;
        stock::Stub(off::CM2Model::GatherModelBatchesShadowMap, reinterpret_cast<const void*>(&nat::CM2Model_GatherModelBatchesShadowMap));
        {
            BatchRig r(wxl_modern_m2::format::kFirstNewer);
            for (uint32_t i = 0; i < kRigBatches; ++i)
                r.main.batches[i].m_materialIndex = 0, r.main.batches[i].m_flags = 0; // opaque, compatible
            r.main.batches[0].m_shader = 0x8000;
            r.main.batches[1].m_shader = 0x8000 | 19;
            CM2Model* model = r.main.model;
            g_partCalls.clear();
            const uint32_t geometry = nat::CM2Model_GetNumGeometryBatches(model, nullptr);
            const uint32_t combinable = nat::CM2Model_GetNumCombinableDoodadBatches(model, nullptr);
            bool asked = g_partCalls.size() == kRigBatches;
            for (uint32_t i = 0; asked && i < kRigBatches; ++i)
            {
                char line[64];
                std::snprintf(line, sizeof line, "compatible %08X %08X", AddressOf(model), AddressOf(&r.main.batches[i]));
                asked = g_partCalls[i] == line;
            }
            const uint32_t primitives = nat::CM2Model_GetNumPrimitives(model, nullptr);
            reinterpret_cast<GatherFn>(off::CM2Model::GatherModelBatchesShadowMap)(model, nullptr, r.lists[0], r.lists[1]);
            bool shadows = r.lists[0].m_count == kRigBatches - 1 && r.lists[1].m_count == 0;
            for (uint32_t k = 0; shadows && k < r.lists[0].m_count; ++k)
                shadows = r.lists[0].m_batches[k].m_model == model && r.lists[0].m_batches[k].m_batchIndex == (k ? k + 1 : 0);
            Check(geometry == kRigBatches && combinable == kRigBatches && asked && primitives == 4 * (20 + 21 + 23),
                  "a newer model's effect 0 and fade drawn, counted, asked of IsBatchDoodadCompatible, their triangles counted");
            Check(shadows, "a newer model's effect 0 casts a shadow, its fade none");
        }
        {
            BatchRig r;
            const M2ModelOptGeo* geo = r.Optimized();
            g_partCalls.clear();
            nat::CM2Model_GetNumCombinableDoodadBatches(r.main.model, nullptr);
            bool inside = !g_partCalls.empty();
            for (const std::string& call : g_partCalls)
            {
                const uint32_t batch = static_cast<uint32_t>(std::strtoul(call.c_str() + call.rfind(' ') + 1, nullptr, 16));
                inside = inside && batch >= AddressOf(geo->m_batches) && batch < AddressOf(geo->m_batches + geo->m_batchCount) &&
                         (batch - AddressOf(geo->m_batches)) % sizeof(M2Batch) == 0;
            }
            Check(inside, "the optimized geometry's batches asked of IsBatchDoodadCompatible by their own addresses");
        }
        for (const bool behind : {true, false})
        {
            BatchRig r;
            CM2Model* model = r.main.model;
            r.main.data->m_bones.m_count = 3;
            model->m_scene = r.arena.New<CM2Scene>();
            model->m_scene->m_frameStamp = 8;
            model->m_frameStamp = behind ? 7 : 8;
            const std::vector<uint8_t> before = r.arena.Save();
            reinterpret_cast<GatherFn>(off::CM2Model::GatherModelBatchesShadowMap)(model, nullptr, r.lists[0], r.lists[1]);
            const C44Matrix* bones = model->m_boneMatrices;
            const bool aligned = std::memcmp(&bones[1], &bones[0], sizeof(C44Matrix)) == 0 &&
                                 std::memcmp(&bones[2], &bones[0], sizeof(C44Matrix)) == 0 &&
                                 std::memcmp(&model->m_matrixF4, &bones[0], sizeof(C44Matrix)) == 0;
            // The fourth matrix lies past the model's bones: never written.
            const size_t fourth = reinterpret_cast<const uint8_t*>(&bones[3]) - r.arena.Base();
            const bool past = std::memcmp(before.data() + fourth, &bones[3], sizeof(C44Matrix)) == 0;
            const size_t first = reinterpret_cast<const uint8_t*>(&bones[1]) - r.arena.Base();
            const bool untouched = std::memcmp(before.data() + first, &bones[1], 2 * sizeof(C44Matrix)) == 0;
            if (behind)
                Check(aligned && past, "a static model of three bones behind its scene: its matrix and bones its first bone's");
            else
                Check(untouched && past, "a static model of three bones animated this frame: its bones untouched");
        }
        stock::Unstub(off::CM2Model::GatherModelBatchesShadowMap);
    }

    void BatchReaders()
    {
        stock::Stub(off::AsyncFileReadWait_, reinterpret_cast<const void*>(&RecordWait));
        stock::Stub(off::CM2Model::InitializeLoaded, reinterpret_cast<const void*>(&RecordInitializeLoaded));
        stock::Stub(off::CM2Model::AnimateSM, reinterpret_cast<const void*>(&RecordAnimateSM));
        stock::Stub(off::CM2Model::IsBatchDoodadCompatible, reinterpret_cast<const void*>(&RecordCompatible));
        stock::Stub(off::CRibbonEmitter::GetNumPrimitives, reinterpret_cast<const void*>(&RecordRibbonCount));
        stock::Stub(off::CParticleEmitter2::GetNumPrimitives, reinterpret_cast<const void*>(&RecordParticleCount));
        int same = 0;
        for (const BatchCase& c : kBatchCases)
        {
            g_waitEndsRead = false;
            g_waitShared = nullptr;
            BatchRig rig;
            c.setup(rig);
            const std::vector<uint8_t> start = rig.arena.Save();
            const BatchRun wow = RunBatchReaders(rig, start, false);
            const BatchRun mine = RunBatchReaders(rig, start, true);
            const bool alike = SameBatchRuns(wow, mine, c.name);
            if (std::getenv("WXL_STOCK_VERBOSE") || !alike)
                std::printf("  batch readers, %s: %u drawn, %u combinable, %u triangles (Wow.exe), %s\n", c.name, wow.geometry,
                            wow.combinable, wow.primitives, alike ? "the same" : "DIFFER");
            same += alike;
        }
        std::printf("batch readers: %d of %zu invented models the same as Wow.exe's\n", same, std::size(kBatchCases));
        Check(same == static_cast<int>(std::size(kBatchCases)),
              "the batch readers on invented models: Wow.exe's results, calls and memory, case by case");
        BatchReaderDifferences();
        g_waitShared = nullptr;
        stock::Unstub(off::CParticleEmitter2::GetNumPrimitives);
        stock::Unstub(off::CRibbonEmitter::GetNumPrimitives);
        stock::Unstub(off::CM2Model::IsBatchDoodadCompatible);
        stock::Unstub(off::CM2Model::AnimateSM);
        stock::Unstub(off::CM2Model::InitializeLoaded);
        stock::Unstub(off::AsyncFileReadWait_);
    }
