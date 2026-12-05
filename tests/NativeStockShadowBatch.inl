// SPDX-License-Identifier: GPL-3.0-or-later
// The native stock test's shadow batch draw: CM2Model::RenderBatchShadowMap (0x00829BA0), Wow.exe's own beside the
// native on a layered model set up by Wow.exe, the same instances of several models with bone matrices of their own,
// on an invented device whose draw is recorded. Wow.exe's AllocInstances, ShaderConstantsLock and ShaderConstantsUnlock
// run (through relays that note them); the texture, render state, buffer and default shader calls are recorded, each
// draw with the buffers the device holds (the binds put invented ones in the shared model and on the device). The same
// calls, bone constants and device memory are wanted where the native keeps the client's behaviour; then what the
// native alone gives where it departs from it (NativeStockShadowBinds.inl: the buffers each pass draws from).

#pragma once

    // ---- the shadow batch draw beside Wow.exe's ----

    constexpr uint32_t kShadowModels = 40, kShadowListAt = 3, kShadowDeviceBytes = 0x40000, kShadowDrawSlot = 42;
    constexpr uint32_t kBoneRegister = 31, kBoneRegisters = 256 - kBoneRegister;

    std::vector<std::string> g_shadowCalls; // what the recorders saw, one line a call
    float* g_shadowConstants = nullptr;     // the vertex constants Wow.exe's ShaderConstantsLock gives
    bool g_allocNone = false;               // AllocInstances gives 0 without Wow.exe's
    uint32_t g_allocGiven = 0;              // what AllocInstances gave last
    CGxBuf* g_shadowIndexBuf = nullptr;     // what the buffer binds put in the shared model and on the device
    CGxBuf* g_shadowVertexBuf = nullptr;
    bool g_shadowBindFails = false;         // the buffer binds answer 0 and bind nothing

    using ShadowFn = decltype(&wxl_modern_m2::native::CM2Model_RenderBatchShadowMap);
    using AllocFn = uint32_t(__fastcall*)(CM2Shared*, void*, uint32_t);
    using LockFn = float*(__fastcall*)(void*, void*, uint32_t);
    using UnlockFn = void(__fastcall*)(void*, void*, uint32_t, uint32_t, uint32_t);

    template <class... A>
    void ShadowNote(const char* format, A... args)
    {
        char line[200];
        std::snprintf(line, sizeof line, format, args...);
        g_shadowCalls.emplace_back(line);
    }

    /// FNV-1a of the bone constants (c31 to c255) as they stand.
    uint32_t BoneConstantsHash()
    {
        uint32_t h = 2166136261u;
        if (!g_shadowConstants)
            return h;
        const auto* bytes = reinterpret_cast<const uint8_t*>(g_shadowConstants + 4 * kBoneRegister);
        for (uint32_t i = 0; i < 16 * kBoneRegisters; ++i)
            h = (h ^ bytes[i]) * 16777619u;
        return h;
    }

    /// An invented texture: its first dword the CGxTex it gives (0: none).
    CGxTex* __cdecl ShadowGxTex(CTexture* texture, int32_t wait, void* status)
    {
        ShadowNote("gxtex %08X %d %08X", AddressOf(texture), wait, AddressOf(status));
        uint32_t gx = 0;
        std::memcpy(&gx, texture, 4);
        return reinterpret_cast<CGxTex*>(static_cast<uintptr_t>(gx));
    }
    void __fastcall ShadowRsSet(void* device, void*, uint32_t state, void* value)
    {
        ShadowNote("rs %08X %u %08X", AddressOf(device), state, AddressOf(value));
    }
    CGxDevice& ShadowDevice() { return **reinterpret_cast<CGxDevice**>(off::g_theGxDevicePtr); }
    uint32_t __fastcall ShadowSetIndices(CM2Shared* shared, void*)
    {
        ShadowNote("indices %08X", AddressOf(shared));
        if (g_shadowBindFails)
            return 0;
        shared->m_indexBuf = g_shadowIndexBuf;
        ShadowDevice().m_primIndexBuf = g_shadowIndexBuf;
        return 1;
    }
    uint32_t __fastcall ShadowSetVertices(CM2Shared* shared, void*, int32_t set)
    {
        ShadowNote("vertices %08X %d", AddressOf(shared), set);
        if (g_shadowBindFails)
            return 0;
        shared->m_vertexBuf = g_shadowVertexBuf;
        ShadowDevice().m_primVertexFormatBuf[0] = g_shadowVertexBuf;
        return 1;
    }
    void __cdecl ShadowDefaultShaders(uint32_t influences) { ShadowNote("shaders %u", influences); }
    uint32_t __fastcall ShadowAlloc(CM2Shared* shared, void* edx, uint32_t count)
    {
        g_allocGiven = g_allocNone ? 0
                                   : Unstubbed(off::CM2Shared::AllocInstances, reinterpret_cast<const void*>(&ShadowAlloc),
                                               [&] { return reinterpret_cast<AllocFn>(off::CM2Shared::AllocInstances)(shared, edx, count); });
        ShadowNote("alloc %08X %u -> %u, instances %u", AddressOf(shared), count, g_allocGiven, shared->m_instances);
        return g_allocGiven;
    }
    float* __fastcall ShadowLock(void* device, void* edx, uint32_t target)
    {
        float* constants = Unstubbed(off::CGxDevice::ShaderConstantsLock, reinterpret_cast<const void*>(&ShadowLock),
                                     [&] { return reinterpret_cast<LockFn>(off::CGxDevice::ShaderConstantsLock)(device, edx, target); });
        ShadowNote("lock %08X %u -> %08X", AddressOf(device), target, AddressOf(constants));
        return constants;
    }
    /// Its ecx is not read: not noted.
    void __fastcall ShadowUnlock(void* device, void* edx, uint32_t target, uint32_t first, uint32_t count)
    {
        ShadowNote("unlock %u %u %u", target, first, count);
        Unstubbed(off::CGxDevice::ShaderConstantsUnlock, reinterpret_cast<const void*>(&ShadowUnlock),
                  [&] { reinterpret_cast<UnlockFn>(off::CGxDevice::ShaderConstantsUnlock)(device, edx, target, first, count); });
    }
    /// The batch lies on its caller's stack: its address is not noted. The buffers the device holds are.
    void __fastcall ShadowDraw(void* device, void*, void* batch, int32_t indexed)
    {
        CGxBatch b;
        std::memcpy(&b, batch, sizeof b);
        const CGxDevice& gx = *static_cast<const CGxDevice*>(device);
        ShadowNote("draw %08X prim %u start %u count %u indices %u-%u indexed %d bones %08X ib %08X vb %08X", AddressOf(device),
                   static_cast<uint32_t>(b.m_primType), b.m_start, b.m_count, b.m_minIndex, b.m_maxIndex, indexed, BoneConstantsHash(),
                   AddressOf(gx.m_primIndexBuf), AddressOf(gx.m_primVertexFormatBuf[0]));
    }

    /// What the device holds when a batch's draw begins.
    enum class ShadowHeld
    {
        kCaller,     ///< a batch of one instance: the shared model's, as its caller binds them; else kForeign's
        kForeign,    ///< another model's buffers, its stream's base vertex past the shared model's vertices
        kZeroStride, ///< the shared model's index buffer, a stream of no item size
        kNone,       ///< no buffer
    };

    /// One draw's case: the list, the instances, the sections, the buffers the device holds at first.
    struct ShadowCase
    {
        int32_t untextured = 0;
        uint32_t total = 1, maxInstances = 64;
        const M2SkinSection* section = nullptr;
        const M2SkinSection* prev = nullptr;
        bool secondModelNull = false;
        ShadowHeld held = ShadowHeld::kCaller;
    };

    /// What one draw did: its calls, the vertex constants, the device's memory, the shared model's instances.
    struct ShadowOutcome
    {
        std::vector<std::string> calls;
        std::vector<uint32_t> constants;
        std::vector<uint8_t> device;
        uint32_t instances = 0;
        bool operator==(const ShadowOutcome&) const = default;
    };

    /// The layered model set up by Wow.exe, its instances, the list, an invented device.
    struct ShadowRig
    {
        Arena arena{0x20000};
        std::unique_ptr<uint8_t[]> device = std::make_unique<uint8_t[]>(kShadowDeviceBytes);
        void* table[64] = {};
        std::vector<uint8_t> deviceSaved, sharedSaved;
        CM2Shared* shared = nullptr;
        CM2Model* models[kShadowModels] = {};
        CModelBatchList* list = nullptr;
        M2Batch* batch = nullptr;
        M2SkinSection* sections = nullptr; ///< 0 and 1: the shared model's; from 2: changed copies
        CGxBuf* buffers = nullptr;         ///< the shared model's index and vertex buffers, another model's, one of no item size

        void Build(CM2Shared* s)
        {
            shared = s;
            std::memset(device.get(), 0, kShadowDeviceBytes);
            table[kShadowDrawSlot] = reinterpret_cast<void*>(&ShadowDraw);
            void** vtable = table;
            std::memcpy(device.get(), &vtable, sizeof vtable);
            // Texture 0 gives a CGxTex, texture 1 none.
            auto* gx = arena.New<uint32_t>(4);
            auto* textures = arena.New<uint32_t>(2);
            textures[0] = AddressOf(gx), textures[1] = 0;
            auto** slots = arena.New<CTexture*>(2);
            slots[0] = reinterpret_cast<CTexture*>(textures), slots[1] = reinterpret_cast<CTexture*>(textures + 1);
            for (uint32_t k = 0; k < kShadowModels; ++k)
            {
                CM2Model* m = models[k] = arena.New<CM2Model>();
                m->m_shared = s;
                m->m_textures = slots;
                // Every float its own: bone b's i-th 1000 k + 100 b + i + 0.5, the model's own 1000 k + 900 + i.
                m->m_boneMatrices = arena.New<C44Matrix>(2);
                auto* bones = reinterpret_cast<uint8_t*>(m->m_boneMatrices);
                auto* own = reinterpret_cast<uint8_t*>(&m->m_matrixF4);
                for (uint32_t i = 0; i < 32; ++i)
                {
                    const float bone = 1000.0f * k + 100.0f * (i / 16) + (i % 16) + 0.5f, mine = 1000.0f * k + 900.0f + (i % 16);
                    std::memcpy(bones + 4 * i, &bone, 4);
                    if (i < 16)
                        std::memcpy(own + 4 * i, &mine, 4);
                }
            }
            list = arena.New<CModelBatchList>();
            list->m_batches = arena.New<CModelBatch>(kShadowListAt + kShadowModels);
            list->m_count = list->m_maxCount = kShadowListAt + kShadowModels;
            batch = arena.New<M2Batch>();
            // Item sizes of an index and of M2Vertex; the foreign stream at base vertex 0x20000, past the shared model's.
            buffers = arena.New<CGxBuf>(5);
            buffers[0].m_itemSize = 2, buffers[0].m_itemCount = 0x40000;
            buffers[1].m_itemSize = 48, buffers[1].m_itemCount = 0x10000;
            buffers[2].m_itemSize = 2, buffers[2].m_itemCount = 0x40000;
            buffers[3].m_itemSize = 48, buffers[3].m_itemCount = 16, buffers[3].m_index = 48 * 0x20000;
            buffers[4].m_itemSize = 0, buffers[4].m_itemCount = 16, buffers[4].m_index = 96;
            g_shadowIndexBuf = &buffers[0];
            g_shadowVertexBuf = &buffers[1];
            sections = arena.New<M2SkinSection>(16);
            sections[0] = s->m_skinSections[0];
            sections[1] = s->m_skinSections[1];
            sharedSaved.assign(reinterpret_cast<const uint8_t*>(s), reinterpret_cast<const uint8_t*>(s) + sizeof(CM2Shared));
        }

        /// A copy of section `from` in slot `at`, to change.
        M2SkinSection* Copy(uint32_t at, uint32_t from)
        {
            sections[at] = sections[from];
            return &sections[at];
        }

        /// Puts the list, the shared model and the device back, the vertex constants dirty.
        void Reset(const ShadowCase& c)
        {
            std::memcpy(device.get(), deviceSaved.data(), kShadowDeviceBytes);
            std::memcpy(shared, sharedSaved.data(), sizeof(CM2Shared));
            shared->m_maxInstances = c.maxInstances;
            for (uint32_t i = 0; i < 4 * 256; ++i)
            {
                const uint32_t dirty = 0x7F7F0000u | i;
                std::memcpy(g_shadowConstants + i, &dirty, 4);
            }
            CModelBatch* entries = list->m_batches;
            std::memset(entries, 0, sizeof(CModelBatch) * (kShadowListAt + kShadowModels));
            entries[kShadowListAt].m_count = c.total;
            for (uint32_t k = 0; k < c.total && k < kShadowModels; ++k)
                entries[kShadowListAt + k].m_model = k == 1 && c.secondModelNull ? nullptr : models[k];
            Hold(c);
            g_shadowCalls.clear();
        }

        /// The buffers the device holds at first. For a batch of one instance the shared model has made its buffers
        /// and holds one instance (AllocInstances grows it no further, its buffers kept); its caller bound them, unless
        /// the case says otherwise. A batch of several instances finds kForeign's unless the case says otherwise.
        void Hold(const ShadowCase& c)
        {
            if (c.total == 1)
            {
                shared->m_instances = std::max(shared->m_instances, 1u);
                shared->m_indexBuf = &buffers[0];
                shared->m_vertexBuf = &buffers[1];
            }
            CGxBuf* const held[][2] = {{c.total == 1 ? &buffers[0] : &buffers[2], c.total == 1 ? &buffers[1] : &buffers[3]},
                                       {&buffers[2], &buffers[3]},
                                       {&buffers[0], &buffers[4]},
                                       {nullptr, nullptr}};
            CGxDevice& gx = *reinterpret_cast<CGxDevice*>(device.get());
            gx.m_primIndexBuf = held[static_cast<int>(c.held)][0];
            gx.m_primVertexFormatBuf[0] = held[static_cast<int>(c.held)][1];
        }

        ShadowOutcome Run(bool wow, const ShadowCase& c)
        {
            Reset(c);
            const ShadowFn draw = wow ? reinterpret_cast<ShadowFn>(off::CM2Model::RenderBatchShadowMap)
                                      : &wxl_modern_m2::native::CM2Model_RenderBatchShadowMap;
            draw(models[0], nullptr, c.untextured, batch, *list, kShadowListAt, const_cast<M2SkinSection*>(c.section),
                 const_cast<M2SkinSection*>(c.prev));
            ShadowOutcome o;
            o.calls = g_shadowCalls;
            o.constants.resize(4 * 256);
            std::memcpy(o.constants.data(), g_shadowConstants, 16 * 256);
            o.device.assign(device.get(), device.get() + kShadowDeviceBytes);
            o.instances = shared->m_instances;
            return o;
        }
    };

    void PrintCalls(const char* who, const ShadowOutcome& o)
    {
        std::printf("    %s:", who);
        for (const std::string& call : o.calls)
            std::printf(" [%s]", call.c_str());
        std::printf("\n");
    }

    /// Wow.exe's draw and the native's on the same case: the same calls, constants, device and instances.
    bool SameShadow(ShadowRig& r, const ShadowCase& c, const char* what, int& printed)
    {
        const ShadowOutcome wow = r.Run(true, c), mine = r.Run(false, c);
        const bool same = wow == mine;
        if (!same && printed++ < 4)
        {
            std::printf("  shadow batch, %s (%u instances, at most %u): %s%s%s differ\n", what, c.total, c.maxInstances,
                        wow.calls != mine.calls ? "calls " : "", wow.constants != mine.constants ? "constants " : "",
                        wow.device != mine.device || wow.instances != mine.instances ? "device or instances" : "");
            PrintCalls("Wow.exe", wow);
            PrintCalls("native", mine);
        }
        return same;
    }

    /// The bone constants a native run wrote (from the Unlock calls), the draws, the largest Unlock.
    struct ShadowTally
    {
        uint32_t registers = 0, draws = 0, locks = 0, largest = 0;
        std::vector<uint32_t> shaders;
    };
    ShadowTally Tally(const ShadowOutcome& o)
    {
        ShadowTally t;
        for (const std::string& call : o.calls)
        {
            uint32_t target, first, count;
            if (std::sscanf(call.c_str(), "unlock %u %u %u", &target, &first, &count) == 3)
                t.registers += count, t.largest = std::max(t.largest, count);
            t.draws += call.rfind("draw ", 0) == 0;
            t.locks += call.rfind("lock ", 0) == 0;
            if (std::sscanf(call.c_str(), "shaders %u", &count) == 1)
                t.shaders.push_back(count);
        }
        return t;
    }

    /// Whether c31 to c33 hold a matrix's first three columns, bit for bit.
    bool BoneAt(const ShadowOutcome& o, uint32_t bone, const C44Matrix& m)
    {
        const float columns[12] = {m.a0, m.b0, m.c0, m.d0, m.a1, m.b1, m.c1, m.d1, m.a2, m.b2, m.c2, m.d2};
        return std::memcmp(o.constants.data() + 4 * (kBoneRegister + 3 * bone), columns, sizeof columns) == 0;
    }

    void ShadowBinds(ShadowRig& r); // NativeStockShadowBinds.inl

    void ShadowBatches(CM2Cache* cache)
    {
        namespace nat = wxl_modern_m2::native;
        namespace bind = wxl_modern_m2::bind;
        const auto [bytes, skinFile] = LayeredModel({});
        Model m(cache, bytes, "made\\shadow.m2");
        const SkinRun set = m.parsed ? SetUpSkin(m, skinFile) : SkinRun{};
        if (!set.result)
        {
            Check(false, "the shadow batch's layered model set up by Wow.exe");
            m.Destroy();
            return;
        }
        auto rig = std::make_unique<ShadowRig>();
        ShadowRig& r = *rig;
        r.Build(m.shared);
        CGxDevice*& global = *reinterpret_cast<CGxDevice**>(off::g_theGxDevicePtr);
        CGxDevice* const was = global;
        global = reinterpret_cast<CGxDevice*>(r.device.get());
        g_shadowConstants = reinterpret_cast<LockFn>(off::CGxDevice::ShaderConstantsLock)(r.device.get(), nullptr, GxSh_Vertex);
        if (!g_shadowConstants)
        {
            Check(false, "Wow.exe's ShaderConstantsLock gives the vertex constants");
            global = was;
            m.Destroy();
            return;
        }
        r.deviceSaved.assign(r.device.get(), r.device.get() + kShadowDeviceBytes);
        stock::Stub(off::TextureGetGxTex, reinterpret_cast<const void*>(&ShadowGxTex));
        stock::Stub(off::CGxDevice::RsSet, reinterpret_cast<const void*>(&ShadowRsSet));
        stock::Stub(off::CM2Shared::SetIndices, reinterpret_cast<const void*>(&ShadowSetIndices));
        stock::Stub(off::CM2Shared::SetVertices, reinterpret_cast<const void*>(&ShadowSetVertices));
        stock::Stub(off::CShaderEffect::SetDefaultShaders, reinterpret_cast<const void*>(&ShadowDefaultShaders));
        stock::Stub(off::CM2Shared::AllocInstances, reinterpret_cast<const void*>(&ShadowAlloc));
        stock::Stub(off::CGxDevice::ShaderConstantsLock, reinterpret_cast<const void*>(&ShadowLock));
        stock::Stub(off::CGxDevice::ShaderConstantsUnlock, reinterpret_cast<const void*>(&ShadowUnlock));

        M2Data& data = *m.shared->m_data;
        uint16_t* textureCombos = reinterpret_cast<uint16_t*>(static_cast<uintptr_t>(data.m_textureCombos.m_offset));
        M2SkinSection* const s0 = &r.sections[0];
        M2SkinSection* const s1 = &r.sections[1];
        int printed = 0;
        bool same = true;

        // One instance: textured and untextured, the texture's misses, the previous section's bones and influences.
        same = SameShadow(r, {.section = s0}, "textured", printed) && same;
        same = SameShadow(r, {.untextured = 1, .section = s0}, "untextured", printed) && same;
        r.batch->m_textureComboIndex = 1;
        same = SameShadow(r, {.section = s0}, "a texture of no CGxTex", printed) && same;
        const uint16_t combo1 = textureCombos[1];
        textureCombos[1] = static_cast<uint16_t>(data.m_textures.m_count);
        same = SameShadow(r, {.section = s0}, "a texture index past the table", printed) && same;
        textureCombos[1] = combo1;
        r.batch->m_textureComboIndex = 0;
        CTexture* const texture0 = r.models[0]->m_textures[0];
        r.models[0]->m_textures[0] = nullptr;
        same = SameShadow(r, {.section = s0}, "no texture", printed) && same;
        r.models[0]->m_textures[0] = texture0;
        same = SameShadow(r, {.section = s0, .prev = s0}, "the previous section's bones and influences", printed) && same;
        same = SameShadow(r, {.section = s0, .prev = s1}, "other bones and influences before", printed) && same;
        M2SkinSection* otherCombo = r.Copy(2, 0);
        ++otherCombo->m_boneComboIndex;
        same = SameShadow(r, {.section = s0, .prev = otherCombo}, "other bones before", printed) && same;
        M2SkinSection* otherInfluences = r.Copy(3, 0);
        otherInfluences->m_boneInfluences = 1;
        same = SameShadow(r, {.section = s0, .prev = otherInfluences}, "other influences before", printed) && same;
        M2SkinSection* otherCount = r.Copy(4, 0);
        otherCount->m_boneCount = 1;
        same = SameShadow(r, {.section = s0, .prev = otherCount}, "a client model: the same bone combo, another bone count", printed) && same;
        Check(same, "a shadow batch of one instance as Wow.exe draws it: textured or not, its texture's misses, the previous "
                    "section's bones and influences (a client model's bone combo alone compared)");

        // Instances: 2 to 40 at most 1, 16 or 64 a buffer, sections of 2 and 1 bones (passes past 75 bones not compared).
        uint32_t compared = 0, sweepSame = 0, past = 0;
        for (const uint32_t most : {1u, 16u, 64u})
            for (uint32_t total = 2; total <= kShadowModels; ++total)
                for (const M2SkinSection* section : {s0, s1})
                {
                    const ShadowCase c{.total = total, .maxInstances = most, .section = section, .prev = s1};
                    r.Run(true, c); // what Wow.exe's AllocInstances gives
                    if (std::min(g_allocGiven, total) * section->m_boneCount > 75)
                    {
                        ++past;
                        continue;
                    }
                    ++compared;
                    sweepSame += SameShadow(r, c, "instanced", printed);
                }
        std::printf("shadow batches: %u instanced draws compared with Wow.exe's, %u same, %u past 75 bones a pass left out\n",
                    compared, sweepSame, past);
        Check(compared > 0 && sweepSame == compared, "instanced shadow batches (2 to 40 instances, buffers of 1, 16 and 64) as Wow.exe "
                                                     "draws them: the same passes, bone constants and draws");

        // A signalling NaN in a bone: copied as Wow.exe copies it.
        const uint32_t nan = 0x7F800001u;
        uint32_t wowBits = 0, myBits = 0;
        const float b0 = r.models[0]->m_boneMatrices[0].b0;
        std::memcpy(&r.models[0]->m_boneMatrices[0].b0, &nan, 4);
        const ShadowOutcome wowNan = r.Run(true, {.section = s0}), myNan = r.Run(false, {.section = s0});
        std::memcpy(&wowBits, wowNan.constants.data() + 4 * kBoneRegister + 1, 4);
        std::memcpy(&myBits, myNan.constants.data() + 4 * kBoneRegister + 1, 4);
        std::printf("shadow batches: a signalling NaN (%08X) sent by Wow.exe as %08X, by the native as %08X\n", nan, wowBits, myBits);
        Check(wowNan == myNan, "a signalling NaN in a bone matrix sent to the constants as Wow.exe sends it");
        r.models[0]->m_boneMatrices[0].b0 = b0;

        // Where the native departs: a section of no bone sends the model's root bone, else its own matrix.
        M2SkinSection* noBones = r.Copy(5, 0);
        noBones->m_boneCount = 0;
        const ShadowOutcome root = r.Run(false, {.section = noBones});
        C44Matrix* const bones0 = r.models[0]->m_boneMatrices;
        r.models[0]->m_boneMatrices = nullptr;
        const ShadowOutcome own = r.Run(false, {.section = noBones});
        r.models[0]->m_boneMatrices = bones0;
        const ShadowOutcome rootMany = r.Run(false, {.total = 3, .section = noBones});
        Check(Tally(root).registers == 3 && BoneAt(root, 0, bones0[0]) && Tally(own).registers == 3 &&
                  BoneAt(own, 0, r.models[0]->m_matrixF4) && Tally(rootMany).draws == 3 && Tally(rootMany).largest == 3,
              "a section of no bone: its model's root bone (its own matrix without bones), one instance a pass");

        // A newer model resends its bones when the previous section has the same combo but another bone count.
        const bool added = bind::AddModel(m.shared, nullptr, 0);
        const ShadowOutcome newerOther = r.Run(false, {.section = s0, .prev = otherCount});
        const ShadowOutcome newerSame = r.Run(false, {.section = s0, .prev = s0});
        const ShadowOutcome newerNone = r.Run(false, {.section = noBones, .prev = noBones});
        if (added)
            bind::RemoveModel(m.shared);
        Check(added && Tally(newerOther).locks == 1 && Tally(newerOther).registers == 6 && Tally(newerSame).locks == 0 &&
                  Tally(newerNone).registers == 3,
              "a newer model: bones resent for the same combo of another count (or of no bone), kept for the same section");

        // AllocInstances giving none: one instance a pass.
        g_allocNone = true;
        const ShadowOutcome none = r.Run(false, {.total = 3, .section = s1});
        g_allocNone = false;
        Check(Tally(none).draws == 3, "AllocInstances giving none: one instance a pass, each drawn");

        // A skin of no vertex: the largest index 0.
        const uint32_t vertices = m.shared->m_skinData->m_vertices.m_count;
        m.shared->m_skinData->m_vertices.m_count = 0;
        const ShadowOutcome empty = r.Run(false, {.untextured = 1, .section = s1});
        m.shared->m_skinData->m_vertices.m_count = vertices;
        Check(Tally(empty).draws == 1 && empty.calls.back().find("indices 0-0 ") != std::string::npos,
              "a skin of no vertex: its draw's largest index 0");

        // Influences past 4 held to 4; sections past the budget held to 75 bones a pass.
        M2SkinSection* many = r.Copy(6, 1);
        many->m_boneInfluences = 6;
        const ShadowTally influences = Tally(r.Run(false, {.section = many}));
        M2SkinSection* forty = r.Copy(7, 1);
        forty->m_boneCount = 40;
        const ShadowTally fortyTally = Tally(r.Run(false, {.total = 3, .section = forty}));
        M2SkinSection* hundred = r.Copy(8, 1);
        hundred->m_boneCount = 100;
        const ShadowTally hundredTally = Tally(r.Run(false, {.total = 2, .section = hundred}));
        Check(influences.shaders == std::vector<uint32_t>{4} && fortyTally.draws == 3 && fortyTally.largest == 120 &&
                  hundredTally.draws == 2 && hundredTally.largest == 225,
              "influences past 4 set as 4; one instance a pass past 37 bones, at most 75 bones (c31 to c255) a pass");

        // A null instance in the list: left out of the bones.
        const ShadowOutcome gap = r.Run(false, {.total = 2, .section = s1, .secondModelNull = true});
        Check(Tally(gap).registers == 3 && BoneAt(gap, 0, r.models[0]->m_boneMatrices[1]),
              "a null model in the list: its bones left out, the others sent");

        ShadowBinds(r);

        for (const uintptr_t at : {off::TextureGetGxTex, off::CGxDevice::RsSet, off::CM2Shared::SetIndices, off::CM2Shared::SetVertices,
                                   off::CShaderEffect::SetDefaultShaders, off::CM2Shared::AllocInstances,
                                   off::CGxDevice::ShaderConstantsLock, off::CGxDevice::ShaderConstantsUnlock})
            stock::Unstub(at);
        global = was;
        g_shadowConstants = nullptr;
        m.Destroy();
    }
