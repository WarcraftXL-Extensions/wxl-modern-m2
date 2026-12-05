// SPDX-License-Identifier: GPL-3.0-or-later
// The native stock test's model scene: CM2Scene::Animate of Wow.exe and the native CM2Scene_Animate on the same scene of
// client models, the scene rebuilt alike between the two calls (the animation list empty, IsDrawable,
// ComputeElementShaders, CRibbonEmitter::IsDead and the arrays' ReallocData stood in for alike on both sides,
// InstancedRuns 1, MapLightInstances, DitherFade, HideModels and the levels of detail off). The scene, its elements
// (but the draw tag of the elements that are not combinable), its passes, the models, s_doodadHash and s_optFlags must
// match. Then the native's own differences: InstancedRuns 2, MapLightInstances, DitherFade with the levels on.

#pragma once

    // ---- the stand-ins both calls share ----

    std::set<const CM2Model*> g_notDrawable;
    int32_t __fastcall SceneIsDrawable(CM2Model* model, void*, int32_t, int32_t) { return g_notDrawable.count(model) ? 0 : 1; }
    void __stdcall SceneShaders(M2Element* e)
    {
        e->m_vertexPermute = static_cast<uint32_t>(e->m_index) * 3u + static_cast<uint32_t>(e->m_type);
        e->m_pixelPermute = e->m_flags ^ 0x55u;
        e->m_shadowValue = static_cast<uint32_t>(e->m_type) + 7u;
    }
    /// A made-up ribbon emitter is dead when its reference count is negative.
    int32_t __fastcall SceneRibbonDead(CRibbonEmitter* e, void*) { return e->m_refCount < 0 ? 1 : 0; }
    struct RawArray
    {
        uint32_t alloc, count;
        uint8_t* data;
    };
    /// ReallocData as both calls see it: the storage moved to `count` items, the new ones filled with one pattern.
    template <uint32_t Size>
    void __fastcall SceneRealloc(RawArray* a, void*, uint32_t count)
    {
        auto* data = static_cast<uint8_t*>(std::realloc(a->data, std::max<size_t>(static_cast<size_t>(count) * Size, 1)));
        if (data && count > a->alloc)
            std::memset(data + static_cast<size_t>(a->alloc) * Size, 0xC3, static_cast<size_t>(count - a->alloc) * Size);
        a->data = data;
        a->alloc = count;
    }
    void SceneStubs(bool on)
    {
        const std::pair<uintptr_t, const void*> stubs[] = {
            {off::CM2Model::IsDrawable, reinterpret_cast<const void*>(&SceneIsDrawable)},
            {off::CM2Scene::ComputeElementShaders, reinterpret_cast<const void*>(&SceneShaders)},
            {off::CRibbonEmitter::IsDead, reinterpret_cast<const void*>(&SceneRibbonDead)},
            {off::TSFixedArray_M2Element::ReallocData, reinterpret_cast<const void*>(&SceneRealloc<sizeof(M2Element)>)},
            {off::TSFixedArray_unsigned_int::ReallocData, reinterpret_cast<const void*>(&SceneRealloc<4>)},
            {off::CM2Model::AnimateSM, reinterpret_cast<const void*>(&NoAnimateSM)},
            {off::M2GetCacheFlags, reinterpret_cast<const void*>(&BatchingCacheFlags)},
        };
        for (const auto& [at, with] : stubs)
            on ? stock::Stub(at, with) : stock::Unstub(at);
    }

    // ---- the models and their instances ----

    struct SceneModel
    {
        std::vector<uint8_t> bytes;
        std::unique_ptr<Model> model;
    };
    std::vector<std::unique_ptr<uint8_t[]>> g_sceneEffects; // the effects of every set-up kept alive

    /// 16-aligned room for `n` matrices (the client's matrix functions get aligned matrices, as from its allocator).
    struct Matrices
    {
        std::vector<uint8_t> raw;
        C44Matrix* at = nullptr;
        void Make(size_t n)
        {
            raw.assign(n * sizeof(C44Matrix) + 16, 0);
            at = reinterpret_cast<C44Matrix*>((reinterpret_cast<uintptr_t>(raw.data()) + 15) & ~uintptr_t(15));
        }
    };

    C44Matrix Placed(float x, float y, float z, float scale)
    {
        C44Matrix m{};
        m.a0 = scale, m.b1 = scale, m.c2 = scale, m.d3 = 1.0f;
        m.d0 = x, m.d1 = y, m.d2 = z;
        return m;
    }

    /// One model of a shared model, as the scene meets it.
    struct Instance
    {
        std::vector<uint8_t> memory = std::vector<uint8_t>(sizeof(CM2Model), 0), pristine;
        std::vector<uint8_t> lighting = std::vector<uint8_t>(sizeof(CM2Lighting), 0);
        std::vector<uint32_t> shown;
        std::vector<M2ModelColor> colors;
        std::vector<M2ModelTrack_float> weights;
        std::vector<M2ModelRibbon> ribbons;
        std::vector<M2ModelParticle> particles;
        std::vector<std::vector<uint8_t>> emitterMemory;
        std::vector<CRibbonEmitter*> ribbonEmitters;
        std::vector<CParticleEmitter2*> particleEmitters;
        Matrices bones;
        std::vector<M2Batch> optBatches;
        M2ModelOptGeo optGeo{};
        CM2Model* Get() { return reinterpret_cast<CM2Model*>(memory.data()); }
        CM2Lighting* Light() { return reinterpret_cast<CM2Lighting*>(lighting.data()); }
    };

    /// Variant `k` of a model of `shared`: water sides, alphas of 0, 0.5, 1 and NaN, live and dead ribbons, a callback,
    /// optimized geometry, hidden sections, depth sorting. `plain`: opaque and whole, above the water, fogged at `fog`.
    std::unique_ptr<Instance> MakeInstance(CM2Shared* shared, uint32_t k, bool plain, float fog)
    {
        auto in = std::make_unique<Instance>();
        const M2Data& data = *shared->m_data;
        const M2SkinProfile& skin = *shared->m_skinData;
        const float nan = std::nanf("");
        const float alphas[4] = {1.0f, 0.5f, 0.0f, nan};
        auto pick = [&](uint32_t i) { return plain || k % 4 == 0 ? 1.0f : alphas[(i + k) % 4]; };
        uint32_t weightsUsed = data.m_textureWeights.m_count;
        for (uint32_t i = 0; i < data.m_textureWeightCombos.m_count; ++i)
            weightsUsed = std::max<uint32_t>(weightsUsed, reinterpret_cast<const uint16_t*>(data.m_textureWeightCombos.m_offset)[i] + 1u);
        in->shown.assign(skin.m_skinSections.m_count + 1, 1);
        if (!plain && k % 5 == 3)
            in->shown[0] = 0;
        in->colors.resize(data.m_colors.m_count + 1);
        for (uint32_t i = 0; i < in->colors.size(); ++i)
            in->colors[i].m_alphaTrack.m_currentValue = pick(i);
        in->weights.resize(weightsUsed + 1);
        for (uint32_t i = 0; i < in->weights.size(); ++i)
            in->weights[i].m_currentValue = pick(i + 1);
        in->ribbons.resize(data.m_ribbons.m_count + 1);
        const float ribbonAlphas[3] = {1.0f, 0.5f, nan};
        for (uint32_t i = 0; i < in->ribbons.size(); ++i)
        {
            in->ribbons[i].m_alphaTrack.m_currentValue = ribbonAlphas[(i + k) % 3];
            in->emitterMemory.emplace_back(sizeof(CRibbonEmitter), 0);
            in->ribbonEmitters.push_back(reinterpret_cast<CRibbonEmitter*>(in->emitterMemory.back().data()));
            in->ribbonEmitters.back()->m_refCount = (i + k) % 2 ? -1 : 1;
        }
        // Particles: each left out before CM2Scene::AddParticleElement (inactive, or an emitter's flag says so).
        in->particles.resize(data.m_particles.m_count + 1);
        for (uint32_t i = 0; i < in->particles.size(); ++i)
        {
            in->particles[i].m_active = (i + k) % 2 ? 1 : 0;
            in->emitterMemory.emplace_back(sizeof(CParticleEmitter2), 0);
            const uint32_t flags = i % 2 ? 0x2000000u : 0x200u;
            std::memcpy(in->emitterMemory.back().data() + 0x134, &flags, 4);
            in->particleEmitters.push_back(reinterpret_cast<CParticleEmitter2*>(in->emitterMemory.back().data()));
        }
        // Room for every bone a section's sort centre names, past the model's bones if need be.
        uint32_t bones = data.m_bones.m_count;
        for (uint32_t i = 0; i < skin.m_skinSections.m_count; ++i)
            bones = std::max<uint32_t>(bones, shared->m_skinSections[i].m_centerBoneIndex + 1u);
        in->bones.Make(bones + 1);
        for (uint32_t i = 0; i <= bones; ++i)
            in->bones.at[i] = Placed(1.0f + 0.25f * i, -2.0f + k, 6.0f + 0.5f * i + k, 1.0f + 0.1f * (i % 3));

        CM2Lighting& light = *in->Light();
        const uint32_t sides[5] = {0x20, 0x40, 0x60, 0x00, 0x60};
        const float planes[5] = {-10.0f, 8.0f, -9.5f, 0.0f, nan};
        light.m_flags = plain ? 0x20u : sides[k % 5];
        light.m_liquidPlane = {{0.0f, 0.0f, 1.0f}, plain ? 0.0f : planes[k % 5]};
        light.m_fogStart = fog;
        light.m_fogEnd = fog + 100.0f;
        light.m_fogScale = 1.0f;
        light.m_sunDiffuse = {0.5f, 0.5f, 0.5f};

        CM2Model& m = *in->Get();
        m.m_fFlags = 0x11u | 0x2000u;
        if (!plain)
            m.m_fFlags |= (k % 3 == 1 ? 0x40u : 0u) | (k % 6 == 5 ? 0x20u : 0u) | (k % 9 == 8 ? 0x4000u : 0u);
        m.m_flags = !plain && k % 4 == 2 ? 1u : 0u;
        m.m_shared = shared;
        m.m_skinSections = in->shown.data();
        m.m_colors = in->colors.data();
        m.m_textureWeights = in->weights.data();
        m.m_ribbons = in->ribbons.data();
        m.m_ribbonEmitters = in->ribbonEmitters.data();
        m.m_particles = in->particles.data();
        m.m_particleEmitters = in->particleEmitters.data();
        m.m_boneMatrices = in->bones.at;
        m.m_currentLighting = in->Light();
        m.m_alpha = plain ? 1.0f : k % 7 == 6 ? nan : k % 2 ? 0.5f : 1.0f;
        m.m_effectiveAlpha = plain ? 1.0f : ribbonAlphas[k % 3];
        m.m_scaleSq = 4.0f + static_cast<float>(k);
        m.m_matrixF4 = Placed(static_cast<float>(k), 1.0f, 10.0f + static_cast<float>(k), 1.0f);
        if (!plain && k % 4 == 1)
            m.m_drawCallback = reinterpret_cast<void*>(&SceneShaders); // never called by the scene's frame
        if (!plain && k % 6 == 4)
        {
            const uint32_t n = std::min<uint32_t>(skin.m_batches.m_count, 4);
            const auto* batches = reinterpret_cast<const M2Batch*>(skin.m_batches.m_offset);
            in->optBatches.assign(batches, batches + n);
            in->optGeo.m_batches = in->optBatches.data();
            in->optGeo.m_batchCount = n;
            in->optGeo.m_skinSections = shared->m_skinSections;
            in->optGeo.m_effects = shared->m_effects;
            m.m_optGeo = &in->optGeo;
        }
        if (!plain && k % 11 == 10)
            g_notDrawable.insert(&m);
        in->pristine = in->memory;
        return in;
    }

    // ---- one call on a scene made afresh ----

    struct SceneSetup
    {
        uint32_t cacheFlags = 0x8B; // depth sort, both sides, effects, additive sort; no threads
        uint32_t liquidType = 0;
        bool project = false;       // a projection callback
        uint32_t capacity = 4096;   // the arrays' storage before the call (0: none)
    };

    struct SceneRun
    {
        int32_t result = 0;
        std::vector<uint8_t> scene, elements, models, hash;
        std::vector<uint32_t> lists[4]; // the doodad list, then the passes
        uint32_t optFlags = 0;
        uint32_t count = 0;
    };

    struct SceneWorld
    {
        std::vector<uint8_t> device = std::vector<uint8_t>(sizeof(CGxDevice), 0);
        std::vector<uint8_t> other = std::vector<uint8_t>(sizeof(CM2Scene), 0);
        std::vector<uint8_t> cache = std::vector<uint8_t>(sizeof(CM2Cache), 0);
        void* deviceWas = nullptr;
        void* worldWas = nullptr;
        SceneWorld()
        {
            auto* gx = reinterpret_cast<CGxDevice*>(device.data());
            CGxMatrixStack& view = gx->m_xforms[GxXform_View];
            view.m_level = 1;
            view.m_mtx[0] = Placed(0.0f, 0.0f, 0.0f, 1.0f);
            view.m_mtx[1] = {0.0f, 0.0f, -1.0f, 0.0f, -1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f};
            deviceWas = std::exchange(*reinterpret_cast<void**>(off::g_theGxDevicePtr), device.data());
            worldWas = std::exchange(*reinterpret_cast<void**>(off::World::s_m2Scene), other.data());
        }
        ~SceneWorld()
        {
            *reinterpret_cast<void**>(off::g_theGxDevicePtr) = deviceWas;
            *reinterpret_cast<void**>(off::World::s_m2Scene) = worldWas;
        }
    };

    template <class Array>
    void MakeArray(Array& a, uint32_t capacity, size_t item)
    {
        a.m_alloc = capacity;
        a.m_count = 0;
        a.m_chunk = 0;
        a.m_data = static_cast<decltype(a.m_data)>(std::malloc(std::max<size_t>(capacity * item, 1)));
        std::memset(a.m_data, 0xA5, capacity * item);
    }

    void Chain(CM2Model*& head, std::vector<std::unique_ptr<Instance>>& in, CM2Model** CM2Model::*prev, CM2Model* CM2Model::*next)
    {
        CM2Model** at = &head;
        for (auto& i : in)
        {
            CM2Model* m = i->Get();
            m->*prev = at;
            *at = m;
            at = &(m->*next);
        }
        *at = nullptr;
    }

    using SceneAnimateFn = int32_t(__fastcall*)(CM2Scene*, void*, const C3Vector&);

    SceneRun RunScene(SceneWorld& w, std::vector<std::unique_ptr<Instance>>& in, const SceneSetup& s, bool native)
    {
        for (auto& i : in)
            std::memcpy(i->memory.data(), i->pristine.data(), sizeof(CM2Model));
        auto* cache = reinterpret_cast<CM2Cache*>(w.cache.data());
        cache->m_flags = s.cacheFlags;
        std::vector<uint8_t> memory(sizeof(CM2Scene), 0);
        auto* scene = reinterpret_cast<CM2Scene*>(memory.data());
        scene->m_refCount = 1;
        scene->m_cache = cache;
        scene->m_frameStamp = 41;
        scene->m_liquidTypeId = s.liquidType;
        scene->m_projectTextureCallback = s.project ? reinterpret_cast<void*>(&SceneShaders) : nullptr;
        MakeArray(scene->m_elements, s.capacity, sizeof(M2Element));
        MakeArray(scene->m_doodadElements, s.capacity, 4);
        for (auto& pass : scene->m_passElements)
            MakeArray(pass, s.capacity, 4);
        Chain(scene->m_drawList, in, &CM2Model::m_drawPrev, &CM2Model::m_drawNext);
        Chain(scene->m_particleList, in, &CM2Model::m_particlePrev, &CM2Model::m_particleNext);
        auto* hash = reinterpret_cast<uint32_t*>(off::s_doodadHash);
        std::fill(hash, hash + 251, 0x5A5A5A5Au);
        auto& optFlags = *reinterpret_cast<uint32_t*>(off::CM2Scene::s_optFlags);
        optFlags = 0xABCDu;

        const C3Vector camera{3.0f, -2.0f, 1.5f};
        SceneRun r;
        if (native)
            r.result = wxl_modern_m2::native::CM2Scene_Animate(scene, nullptr, camera);
        else
            r.result = reinterpret_cast<SceneAnimateFn>(off::CM2Scene::Animate)(scene, nullptr, camera);

        r.count = scene->m_elements.m_count;
        const auto* e = reinterpret_cast<const uint8_t*>(scene->m_elements.m_data);
        r.elements.assign(e, e + static_cast<size_t>(scene->m_elements.m_alloc) * sizeof(M2Element));
        TSGrowableArray_unsignedint* lists[4] = {&scene->m_doodadElements, &scene->m_passElements[0], &scene->m_passElements[1],
                                                 &scene->m_passElements[2]};
        for (int i = 0; i < 4; ++i)
            r.lists[i].assign(lists[i]->m_data, lists[i]->m_data + lists[i]->m_count);
        r.hash.assign(reinterpret_cast<uint8_t*>(hash), reinterpret_cast<uint8_t*>(hash + 251));
        r.optFlags = optFlags;
        std::free(scene->m_elements.m_data);
        scene->m_elements.m_data = nullptr;
        for (TSGrowableArray_unsignedint* l : lists)
            std::free(l->m_data), l->m_data = nullptr;
        scene->m_cache = nullptr;
        r.scene = memory;
        for (auto& i : in)
            r.models.insert(r.models.end(), i->memory.begin(), i->memory.end());
        return r;
    }

    /// The two runs alike: everything but the draw tag of the elements that are not combinable (the native writes it,
    /// 0 outside a fade; the client leaves what the buffer held).
    bool SameRun(const SceneRun& a, const SceneRun& b, const char* what)
    {
        bool elements = a.count == b.count && a.elements.size() == b.elements.size();
        for (size_t i = 0; elements && i < a.elements.size(); ++i)
        {
            const size_t item = i / sizeof(M2Element), at = i % sizeof(M2Element);
            int32_t type = 0;
            std::memcpy(&type, a.elements.data() + item * sizeof(M2Element), 4);
            const bool tag = at >= offsetof(M2Element, m_doodadKey) && at < offsetof(M2Element, m_doodadKey) + 4;
            if (item < a.count && tag && type != 2)
                continue;
            if (a.elements[i] != b.elements[i])
            {
                std::printf("  %s: element %zu differs at 0x%zX (type %d)\n", what, item, at, type);
                elements = false;
            }
        }
        const bool lists = a.lists[0] == b.lists[0] && a.lists[1] == b.lists[1] && a.lists[2] == b.lists[2] && a.lists[3] == b.lists[3];
        const bool same = a.result == b.result && a.scene == b.scene && elements && lists && a.models == b.models && a.hash == b.hash &&
                          a.optFlags == b.optFlags;
        if (!same)
            std::printf("  %s: result %d/%d, scene %d, elements %u/%u %d, lists %d, models %d, s_doodadHash %d, s_optFlags %X/%X\n", what,
                        a.result, b.result, a.scene == b.scene, a.count, b.count, elements, lists, a.models == b.models,
                        a.hash == b.hash, a.optFlags, b.optFlags);
        return same;
    }

    /// Whether a run of the doodad list holds elements of two models.
    bool RunsMixModels(const SceneRun& r)
    {
        auto at = [&](uint32_t index) { return reinterpret_cast<const M2Element*>(r.elements.data()) + index; };
        for (size_t k = 1; k < r.lists[0].size(); ++k)
            if (at(r.lists[0][k])->m_doodadKey == at(r.lists[0][k - 1])->m_doodadKey &&
                at(r.lists[0][k])->m_model != at(r.lists[0][k - 1])->m_model)
                return true;
        return false;
    }

    bool SideBySide(SceneWorld& w, std::vector<std::unique_ptr<Instance>>& in, const SceneSetup& s, const char* what)
    {
        stock::Unstub(off::CM2Scene::Animate);
        const SceneRun client = RunScene(w, in, s, false);
        const SceneRun ours = RunScene(w, in, s, true);
        std::printf("scene %s: %u elements, %zu combinable, passes %zu / %zu / %zu\n", what, client.count, client.lists[0].size(),
                    client.lists[1].size(), client.lists[2].size(), client.lists[3].size());
        return SameRun(client, ours, what);
    }

    // ---- the scenes ----

    /// The scene's frame of Wow.exe and the native's, then the native's own differences, on client models of `folders`.
    void ClientScenes(CM2Cache* cache, const char* folders)
    {
        namespace lights = wxl_modern_m2::render::instancelights;
        auto& sw = wxl_modern_m2::bind::g_switches;
        std::vector<std::unique_ptr<SceneModel>> loaded;
        uint32_t withRibbons = 0;
        EachModel(folders, [&](const std::string& path, const std::vector<uint8_t>& bytes) {
            if (loaded.size() >= 8)
                return;
            const auto skinFile = ReadAll(path.substr(0, path.size() - 3) + "00.skin");
            if (skinFile.empty())
                return;
            auto m = std::make_unique<SceneModel>();
            m->bytes = bytes;
            m->model = std::make_unique<Model>(cache, m->bytes, path.c_str());
            const bool ribbons = m->model->parsed && m->model->shared->m_data->m_ribbons.m_count;
            if (!m->model->parsed || (loaded.size() >= 6 && !ribbons) || (ribbons && withRibbons >= 2 && loaded.size() >= 6))
            {
                m->model->Destroy();
                return;
            }
            stock::Stub(off::CM2Shared::LoadSkinProfile, reinterpret_cast<const void*>(&NoSkin));
            stock::Unstub(off::CM2Shared::Initialize);
            WithoutDevice([&] { return reinterpret_cast<FinishFn>(off::CM2Shared::Initialize)(m->model->shared, nullptr); });
            stock::Stub(off::CM2Shared::Initialize, reinterpret_cast<const void*>(&InitializeStub));
            stock::Unstub(off::CM2Shared::LoadSkinProfile);
            const SkinRun run = SetUpSkin(*m->model, skinFile);
            for (auto& [name, effect] : g_effects)
                g_sceneEffects.push_back(std::move(effect));
            g_effects.clear();
            if (!run.result || !m->model->shared->m_skinData->m_batches.m_count)
            {
                m->model->Destroy();
                return;
            }
            withRibbons += ribbons;
            loaded.push_back(std::move(m));
        });
        Check(!loaded.empty(), "scene: client models loaded with their skins");
        if (loaded.empty())
            return;

        // The first batch of the first model projected (0x4): a projected batch with and without the scene's callback.
        auto* firstBatch = reinterpret_cast<M2Batch*>(loaded[0]->model->shared->m_skinData->m_batches.m_offset);
        firstBatch->m_flags |= 0x4;

        const bool wasDither = sw.ditherFade, wasHide = sw.hideModels;
        const int wasRuns = lights::Runs();
        const bool wasLights = lights::On();
        sw.ditherFade = false;
        sw.hideModels = false;
        lights::ConfigureRuns(1);
        lights::Configure(false);
        SceneStubs(true);
        {
            SceneWorld w;
            std::vector<std::unique_ptr<Instance>> none, mixed, many, lit;
            for (uint32_t k = 0; k < 4 * loaded.size(); ++k)
                mixed.push_back(MakeInstance(loaded[k % loaded.size()]->model->shared, k, false, 20.0f));
            // More keys than the client's 251 slots: pairs alike, each pair fogged apart.
            for (uint32_t k = 0; k < 600; ++k)
                many.push_back(MakeInstance(loaded[0]->model->shared, k, true, 10.0f + static_cast<float>(k / 2)));
            for (uint32_t k = 0; k < 2; ++k)
                lit.push_back(MakeInstance(loaded[0]->model->shared, k, true, 30.0f));

            Check(SideBySide(w, none, SceneSetup{}, "empty"), "scene: an empty draw list as Wow.exe");
            Check(SideBySide(w, mixed, SceneSetup{}, "mixed"), "scene: client models of every side, alpha and ribbon as Wow.exe");
            Check(SideBySide(w, mixed, SceneSetup{0x89, 1, true, 0}, "mixed, one side, projected, grown"),
                  "scene: one water side, projected batches, the arrays grown from nothing, as Wow.exe");
            Check(SideBySide(w, many, SceneSetup{0x8B, 0, false, 8}, "past 251 keys"),
                  "scene: more combinable keys than s_doodadHash's slots as Wow.exe");

            // InstancedRuns 2: s_doodadHash untouched, every key in a table of its own, at least the client's runs.
            const SceneRun one = RunScene(w, many, SceneSetup{}, true);
            lights::ConfigureRuns(2);
            const SceneRun two = RunScene(w, many, SceneSetup{}, true);
            lights::ConfigureRuns(1);
            const std::vector<uint8_t> untouched(251 * 4, 0x5A);
            std::printf("scene runs: combinable kept %zu (InstancedRuns 1) / %zu (2)\n", one.lists[0].size(), two.lists[0].size());
            Check(two.hash == untouched && two.lists[0].size() >= one.lists[0].size() && two.count == one.count,
                  "scene: InstancedRuns 2 keeps s_doodadHash and at least the client's runs");

            // MapLightInstances: two models alike but for their point lights share no key.
            std::vector<uint8_t> lightMemory(sizeof(CM2Light), 0);
            lit[1]->Light()->m_lights[0] = reinterpret_cast<CM2Light*>(lightMemory.data());
            lit[1]->Light()->m_lightCount = 1;
            const SceneRun shared = RunScene(w, lit, SceneSetup{}, true);
            lights::Configure(true);
            const SceneRun apart = RunScene(w, lit, SceneSetup{}, true);
            lights::Configure(false);
            std::printf("scene lights: runs of two models %d without MapLightInstances, %d with\n", RunsMixModels(shared), RunsMixModels(apart));
            Check(!RunsMixModels(apart) && apart.count == shared.count, "scene: MapLightInstances keys apart models of other point lights");

            // DitherFade with the levels on: a client model has no distance skin, and without a device no effect has a
            // fade twin, so its batches faded by its alpha stay blended: the same lists as without.
            static const ModernM2LodSettings lodSettings{};
            int32_t& shaders = *reinterpret_cast<int32_t*>(off::CShaderEffect::s_enableShaders);
            const int32_t shadersWere = std::exchange(shaders, 0);
            const SceneRun plain = RunScene(w, mixed, SceneSetup{}, true);
            wxl_modern_m2::lod::Configure(lodSettings, true);
            sw.ditherFade = true;
            const SceneRun faded = RunScene(w, mixed, SceneSetup{}, true);
            sw.ditherFade = false;
            wxl_modern_m2::lod::Configure(lodSettings, false);
            shaders = shadersWere;
            Check(SameRun(plain, faded, "dither fade, levels on"), "scene: DitherFade with the levels on and no twin leaves the lists as they were");
        }
        SceneStubs(false);
        lights::ConfigureRuns(wasRuns);
        lights::Configure(wasLights);
        sw.ditherFade = wasDither;
        sw.hideModels = wasHide;
        firstBatch->m_flags &= ~0x4;
        g_notDrawable.clear();
        for (auto& m : loaded)
            m->model->Destroy();
    }
