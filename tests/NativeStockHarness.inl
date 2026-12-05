// SPDX-License-Identifier: GPL-3.0-or-later
// The native stock test's harness: the client's layers stood in for, the natives laid over Wow.exe's functions, the shared model, the digest and the skin set-up.

#pragma once

    // ---- the client's layers stood in for ----

    struct FakeFile
    {
        const std::vector<uint8_t>* bytes = nullptr;
        size_t at = 0;
    };

    int64_t g_liveA16 = 0;         // AllocA16 blocks not freed
    uint32_t g_largestA16 = 0;     // the largest AllocA16 asked since the last reset
    std::map<std::string, std::vector<uint8_t>> g_skins; // skin files OpenEx finds, by name
    std::vector<std::string> g_opened;                   // names OpenEx was asked
    std::vector<std::string> g_textures;                 // TextureCreate's names, "<solid>" for a solid one
    std::map<std::string, std::unique_ptr<uint8_t[]>> g_effects;
    std::map<const void*, std::string> g_effectNames;
    std::vector<std::string> g_passes;                   // InitEffect and InitFixedFuncPass calls
    int g_initializeCalls = 0;
    CM2Cache* g_cache = nullptr; // Initialize reads the device's caps only when the cache says shaders: not here

    /// Initialize as the client makes it without a device (the cache's shader flag off for the call).
    template <class F>
    int32_t WithoutDevice(F&& call)
    {
        const uint32_t flags = g_cache->m_flags;
        g_cache->m_flags &= ~8u;
        const int32_t r = call();
        g_cache->m_flags = flags;
        return r;
    }

    void* __stdcall SMemAllocStub(size_t size, const char*, int32_t, uint32_t flags)
    {
        void* p = std::malloc(size ? size : 1);
        if (p && (flags & 8))
            std::memset(p, 0, size);
        return p;
    }
    int32_t __stdcall SMemFreeStub(void* p, const char*, int32_t, uint32_t) { return std::free(p), 1; }
    /// A 16-aligned block as the client's allocator lays it out: the byte before the block holds its distance to the
    /// allocation, which frees from there (a newer model's destructor moves that distance in front of its MD20 block).
    void* __cdecl AllocA16(uint32_t size, const char*, int32_t)
    {
        ++g_liveA16;
        g_largestA16 = std::max(g_largestA16, size);
        auto* p = static_cast<uint8_t*>(std::malloc(size + 16));
        if (!p)
            return nullptr;
        const uint8_t pad = static_cast<uint8_t>(16 - (reinterpret_cast<uintptr_t>(p) & 15));
        p += pad;
        p[-1] = pad;
        return p;
    }
    void __cdecl FreeA16(void* p)
    {
        if (p)
            --g_liveA16, std::free(static_cast<uint8_t*>(p) - static_cast<uint8_t*>(p)[-1]);
    }
    uint32_t __stdcall FileSize(SFileImpl* f, uint32_t* high)
    {
        if (high)
            *high = 0;
        return static_cast<uint32_t>(reinterpret_cast<FakeFile*>(f)->bytes->size());
    }
    int32_t __stdcall ReadFile(SFileImpl* f, void* to, uint32_t size, uint32_t* read, void*, uint32_t)
    {
        FakeFile& file = *reinterpret_cast<FakeFile*>(f);
        const size_t n = std::min<size_t>(size, file.bytes->size() - file.at);
        std::memcpy(to, file.bytes->data() + file.at, n);
        file.at += n;
        if (read)
            *read = static_cast<uint32_t>(n);
        return n == size;
    }
    uint32_t __stdcall SetPointer(SFileImpl* f, int32_t distance, uint32_t*, uint32_t)
    {
        reinterpret_cast<FakeFile*>(f)->at = static_cast<size_t>(distance);
        return static_cast<uint32_t>(distance);
    }
    std::map<std::string, std::vector<uint8_t>> g_files;   // skeleton and sequence key files OpenEx finds, by name
    std::map<uint32_t, std::string> g_skeletonStems;       // a skeleton file's FileDataID: the path of its model, less ".m2"
    std::vector<std::unique_ptr<FakeFile>> g_fakeFiles;
    int32_t __stdcall OpenEx(SArchive*, const char* name, uint32_t, SFileImpl** out)
    {
        g_opened.emplace_back(name);
        *out = nullptr;
        if (auto it = g_files.find(name); it != g_files.end())
        {
            g_fakeFiles.push_back(std::make_unique<FakeFile>());
            g_fakeFiles.back()->bytes = &it->second;
            *out = reinterpret_cast<SFileImpl*>(g_fakeFiles.back().get());
            return 1;
        }
        return 0; // the skin's name is what is held; its bytes come in through FinishLoadingSkinProfile
    }
    int32_t __stdcall CloseFile(SFileImpl*) { return 1; }
    int32_t __stdcall FileThere(const char* name) { return g_files.count(name) != 0; }
    CAsyncObject* __cdecl AllocObject() { return static_cast<CAsyncObject*>(std::calloc(1, sizeof(CAsyncObject))); }
    void __cdecl DestroyObject(CAsyncObject* o) { std::free(o); }
    /// The read is made at once, from where the file stands.
    void __cdecl ReadObject(CAsyncObject* o, int32_t)
    {
        uint32_t got = 0;
        ReadFile(o->m_file, o->m_buffer, o->m_size, &got, nullptr, 0);
        o->m_isRead = 1;
    }
    int32_t __fastcall InitializeStub(CM2Shared*, void*) { return ++g_initializeCalls, 1; }
    /// The native Initialize, the client's own (stood in for by InitializeStub while models are parsed) given back for it.
    int32_t NativeInitialize(CM2Shared* shared)
    {
        return Unstubbed(off::CM2Shared::Initialize, reinterpret_cast<const void*>(&InitializeStub),
                         [&] { return wxl_modern_m2::native::CM2Shared_Initialize(shared, nullptr); });
    }
    void __fastcall NoBuffers(CM2Shared*, void*) {}
    /// The texture flags as given (the client's reads the device's anisotropy).
    void* __fastcall TexFlagsStub(void* self, void*, uint32_t filter, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t,
                                  uint32_t, uint32_t, uint32_t, uint32_t)
    {
        const uint32_t v = filter & 7;
        std::memcpy(self, &v, 4);
        return self;
    }
    int32_t __fastcall NoSkin(CM2Shared*, void*, uint32_t) { return 1; }
    void __cdecl NoClose(HOBJECT__*) {}
    CTexture* __cdecl TextureStub(const char* name, CGxTexFlags, CStatus*, uint32_t)
    {
        g_textures.emplace_back(name);
        return nullptr; // nothing to close at the end
    }
    CTexture* __cdecl SolidStub(const CImVector& color)
    {
        uint32_t c;
        std::memcpy(&c, &color, 4);
        g_textures.push_back("<solid " + std::to_string(c) + ">");
        return nullptr;
    }
    CShaderEffect* __cdecl GetEffectStub(const char* name)
    {
        auto it = g_effects.find(name);
        return it == g_effects.end() ? nullptr : reinterpret_cast<CShaderEffect*>(it->second.get());
    }
    CShaderEffect* __cdecl CreateEffectStub(const char* name)
    {
        auto& slot = g_effects[name];
        slot = std::make_unique<uint8_t[]>(0x100);
        std::memset(slot.get(), 0, 0x100);
        g_effectNames[slot.get()] = name;
        return reinterpret_cast<CShaderEffect*>(slot.get());
    }
    void __fastcall InitEffectStub(CShaderEffect*, void*, const char* vs, const char* ps)
    {
        g_passes.push_back(std::string("effect ") + (vs ? vs : "?") + " " + (ps ? ps : "?"));
    }
    void __fastcall FixedPassStub(CShaderEffect*, void*, const EGxTexOp* color, const EGxTexOp* alpha, uint32_t n)
    {
        std::string s = "pass " + std::to_string(n);
        for (uint32_t i = 0; i < n && i < 2; ++i)
            s += " " + std::to_string(color[i]) + "/" + std::to_string(alpha[i]);
        g_passes.push_back(s);
    }

    /// The names a newer model's FileDataIDs take: "byid\<id>.<ext>".
    const char* __cdecl NameById(uint32_t) { return nullptr; }
    int __cdecl NameOrById(uint32_t id, const char* ext, char* out, uint32_t size)
    {
        std::snprintf(out, size, "byid\\%u.%s", id, ext);
        return 1;
    }
    /// A material's texture: "mat\\<id>.blp" (the character geosets' made-up recipe names its layers so).
    const char* __cdecl NoMaterial(uint32_t id, uint32_t)
    {
        static char name[32];
        std::snprintf(name, sizeof name, "mat\\%u.blp", id);
        return name;
    }
    const WXL_FdidApi kNames{sizeof(WXL_FdidApi), WXL_FDID_API_VERSION, NoMaterial, NameById, NameOrById};

    void StubLayers()
    {
        stock::Stub(off::SMemAlloc, reinterpret_cast<const void*>(&SMemAllocStub));
        stock::Stub(off::SMemFree, reinterpret_cast<const void*>(&SMemFreeStub));
        stock::Stub(off::SIMD::AllocA16, reinterpret_cast<const void*>(&AllocA16));
        stock::Stub(off::SIMD::FreeA16, reinterpret_cast<const void*>(&FreeA16));
        stock::Stub(off::SFileGetFileSize, reinterpret_cast<const void*>(&FileSize));
        stock::Stub(off::SFileReadFile, reinterpret_cast<const void*>(&ReadFile));
        stock::Stub(off::SFile::SetFilePointer, reinterpret_cast<const void*>(&SetPointer));
        stock::Stub(off::SFile::OpenEx, reinterpret_cast<const void*>(&OpenEx));
        stock::Stub(off::SFileCloseFile, reinterpret_cast<const void*>(&CloseFile));
        stock::Stub(off::SFile::FileExists, reinterpret_cast<const void*>(&FileThere));
        stock::Stub(off::MakeSkinFileName, reinterpret_cast<const void*>(&SkinName));
        stock::Stub(off::MakeAnimFileName, reinterpret_cast<const void*>(&AnimName));
        stock::Stub(off::AsyncFileReadAllocObject, reinterpret_cast<const void*>(&AllocObject));
        stock::Stub(off::AsyncFileReadObject, reinterpret_cast<const void*>(&ReadObject));
        stock::Stub(off::AsyncFileReadDestroyObject, reinterpret_cast<const void*>(&DestroyObject));
        stock::Stub(off::CM2Shared::DestroyBuffers, reinterpret_cast<const void*>(&NoBuffers));
        stock::Stub(off::CGxTexFlags::ctor, reinterpret_cast<const void*>(&TexFlagsStub));
        stock::Stub(off::HandleClose, reinterpret_cast<const void*>(&NoClose));
        stock::Stub(off::TextureCreate_4B9760, reinterpret_cast<const void*>(&TextureStub));
        stock::Stub(off::TextureCreateSolid, reinterpret_cast<const void*>(&SolidStub));
        stock::Stub(off::CShaderEffectManager::GetEffect, reinterpret_cast<const void*>(&GetEffectStub));
        stock::Stub(off::CShaderEffectManager::CreateEffect, reinterpret_cast<const void*>(&CreateEffectStub));
        stock::Stub(off::CShaderEffect::InitEffect, reinterpret_cast<const void*>(&InitEffectStub));
        stock::Stub(off::CShaderEffect::InitFixedFuncPass, reinterpret_cast<const void*>(&FixedPassStub));
    }

    // ---- the natives laid over Wow.exe's functions, or taken off ----

    struct Native
    {
        uintptr_t at;
        const void* with;
        const void* standIn = nullptr; ///< laid back when taken off, for a client function the laid image cannot run
    };
    const Native kLoadGroup[] = {
        {off::CM2Shared::Load, reinterpret_cast<const void*>(&wxl_modern_m2::native::CM2Shared_Load)},
        {off::CM2Shared::FinishLoading, reinterpret_cast<const void*>(&wxl_modern_m2::native::CM2Shared_FinishLoading)},
        {off::CM2Shared::CancelAllDeferredSequences::CM2Shared::dtor, reinterpret_cast<const void*>(&DtorRelay)},
        {off::MakeSkinFileName, reinterpret_cast<const void*>(&SkinNameRelay), reinterpret_cast<const void*>(&SkinName)},
    };
    const Native kSkinGroup[] = {
        {off::CM2Shared::InitializeSkinProfile, reinterpret_cast<const void*>(&wxl_modern_m2::native::CM2Shared_InitializeSkinProfile)},
        {off::CM2Shared::SubstituteSimpleShaders, reinterpret_cast<const void*>(&SimpleShadersRelay)},
        {off::CM2Shared::GetEffect_836C90, reinterpret_cast<const void*>(&wxl_modern_m2::native::CM2Shared_GetEffect_00836C90)},
        {off::CM2Shared::GetEffect, reinterpret_cast<const void*>(&wxl_modern_m2::native::CM2Shared_GetEffect_00836600)},
    };

    // A newer model's streamed sequences: Wow.exe's own LoadLowPrioritySequence around the wrapper that names their key
    // files, its loaded callback (0x0083D840) and FinishLoadingLowPrioritySequence (0x0083CA90) around the native that
    // parses one sequence's keys.
    const Native kSequenceGroup[] = {
        {off::MakeAnimFileName, reinterpret_cast<const void*>(&AnimNameRelay), reinterpret_cast<const void*>(&AnimName)},
        {off::CM2Shared::FinishLoadingLowPrioritySequence, reinterpret_cast<const void*>(&wxl_modern_m2::native::CM2Shared_FinishLoadingLowPrioritySequence)},
    };

    template <size_t N>
    void Lay(const Native (&group)[N], bool on)
    {
        for (const Native& n : group)
            on ? stock::Stub(n.at, n.with) : n.standIn ? stock::Stub(n.at, n.standIn) : stock::Unstub(n.at);
    }

    using LoadFn = int32_t(__fastcall*)(CM2Shared*, void*, SFileImpl*, int32_t, CAaBox*);
    using FinishFn = int32_t(__fastcall*)(CM2Shared*, void*);
    using CtorFn = void(__fastcall*)(CM2Shared*, void*, CM2Cache*);
    using SkinFn = int32_t(__fastcall*)(CM2Shared*, void*, uint32_t);
    using LoadSkinFn = int32_t(__fastcall*)(CM2Shared*, void*, uint32_t);
    using CallbackFn = void(__cdecl*)(void*);

    /// One shared model as CM2Cache::CreateShared makes it, loaded and parsed through Wow.exe's entry points.
    struct Model
    {
        std::unique_ptr<uint8_t[]> memory = std::make_unique<uint8_t[]>(sizeof(CM2Shared));
        CM2Shared* shared = reinterpret_cast<CM2Shared*>(memory.get());
        FakeFile file;
        int loaded = 0, parsed = 0;

        Model(CM2Cache* cache, const std::vector<uint8_t>& bytes, const char* name)
        {
            std::memset(memory.get(), 0, sizeof(CM2Shared));
            reinterpret_cast<CtorFn>(off::CM2Shared::ctor)(shared, nullptr, cache);
            file.bytes = &bytes;
            loaded = reinterpret_cast<LoadFn>(off::CM2Shared::Load)(shared, nullptr, reinterpret_cast<SFileImpl*>(&file), 0, nullptr);
            std::snprintf(shared->m_fileName, sizeof shared->m_fileName, "%s", name);
            if (loaded && shared->m_asyncObject)
            {
                // The read is done: the client's post-load callback (destroys the read, parses).
                auto* object = shared->m_asyncObject;
                reinterpret_cast<CallbackFn>(object->m_userPostloadCallback)(object->m_userArg);
                parsed = (shared->m_flags & 1) != 0;
            }
        }
        void Destroy() { reinterpret_cast<FinishFn>(off::CM2Shared::CancelAllDeferredSequences::CM2Shared::dtor)(shared, nullptr); }
    };

    /// Whether two buffers parsed alike are the same: dwords equal, or pointers to the same offset of each.
    bool SameRelocated(const uint8_t* a, const uint8_t* b, uint32_t size, uint32_t delta)
    {
        for (uint32_t i = 0; i + 4 <= size; i += 4)
        {
            uint32_t wa, wb;
            std::memcpy(&wa, a + i, 4);
            std::memcpy(&wb, b + i, 4);
            if (wa != wb && wa - wb != delta)
                return false;
        }
        return std::memcmp(a + (size & ~3u), b + (size & ~3u), size & 3) == 0;
    }

    /// The same, for buffers compared where they were parsed.
    bool SameRelocated(const uint8_t* a, const uint8_t* b, uint32_t size)
    {
        return SameRelocated(a, b, size, static_cast<uint32_t>(reinterpret_cast<uintptr_t>(a) - reinterpret_cast<uintptr_t>(b)));
    }

    /// Two parsed models the same, the combos the skin set-up moved into arrays of their own (model flags 0x20,
    /// 0x40) compared by content.
    bool SameModel(const CM2Shared& sa, const CM2Shared& sb)
    {
        const auto* a = reinterpret_cast<const uint8_t*>(sa.m_data);
        const auto* b = reinterpret_cast<const uint8_t*>(sb.m_data);
        std::vector<uint8_t> copy(b, b + sb.m_fileSize);
        const uint32_t flags = sa.m_data->m_flags;
        if (flags != sb.m_data->m_flags)
            return false;
        for (const auto& [flag, at] : {std::pair<uint32_t, uint32_t>{0x20, 0x80}, {0x40, 0x98}})
        {
            if (!(flags & flag))
                continue;
            uint32_t count, pa, pb;
            std::memcpy(&count, a + at, 4);
            std::memcpy(&pa, a + at + 4, 4);
            std::memcpy(&pb, b + at + 4, 4);
            if (std::memcmp(reinterpret_cast<const void*>(static_cast<uintptr_t>(pa)),
                            reinterpret_cast<const void*>(static_cast<uintptr_t>(pb)), 2 * count) != 0)
                return false;
            std::memcpy(copy.data() + at + 4, &pa, 4); // the arrays agree: their pointers stand for each other
        }
        const uint32_t delta = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(a) - reinterpret_cast<uintptr_t>(b));
        for (uint32_t i = 0; i + 4 <= sa.m_fileSize; i += 4)
        {
            uint32_t wa, wb;
            std::memcpy(&wa, a + i, 4);
            std::memcpy(&wb, copy.data() + i, 4);
            if (wa != wb && wa - wb != delta)
                return false;
        }
        return true;
    }

    bool SameFields(const CM2Shared& a, const CM2Shared& b)
    {
        return a.m_flags == b.m_flags && a.m_fileSize == b.m_fileSize && a.m_lowPrioritySequenceCapacity ==
               b.m_lowPrioritySequenceCapacity && a.m_billboardBoneCount == b.m_billboardBoneCount &&
               a.m_maxInstances == b.m_maxInstances && a.m_instances == b.m_instances;
    }

    std::vector<uint8_t> ReadAll(const std::string& path)
    {
        std::vector<uint8_t> out;
        if (FILE* f = std::fopen(path.c_str(), "rb"))
        {
            std::fseek(f, 0, SEEK_END);
            out.resize(static_cast<size_t>(std::ftell(f)));
            std::fseek(f, 0, SEEK_SET);
            if (std::fread(out.data(), 1, out.size(), f) != out.size())
                out.clear();
            std::fclose(f);
        }
        return out;
    }

    /// The particle and camera digest of a newer model: what the natives read, against the file read here.
    struct Digest
    {
        uint64_t particles = 0, recordsWrong = 0, gravityKeys = 0, gravityWrong = 0, sideways = 0, zFromExp = 0,
                 zWrong = 0, multiTexture = 0, texturesOut = 0, blend7 = 0, cameras = 0, camerasWrong = 0, fovKeyed = 0,
                 sequences = 0, blendWrong = 0, extrasBytes = 0;
    };
    Digest g_digest;

    uint32_t U32At(std::span<const uint8_t> b, size_t at)
    {
        uint32_t v = 0;
        if (at + 4 <= b.size())
            std::memcpy(&v, b.data() + at, 4);
        return v;
    }

    /// Checks every particle, camera and sequence of a parsed newer model against its file (`block` the file's
    /// MD20 block, offsets).
    void DigestModel(const CM2Shared& shared, std::span<const uint8_t> file)
    {
        namespace bind = wxl_modern_m2::bind;
        Digest& d = g_digest;
        const std::span<const uint8_t> block = wxl_modern_m2::format::ModelBlock(file);
        M2Data* data = shared.m_data;
        const auto* parsed = reinterpret_cast<const uint8_t*>(data);
        const wxl_modern_m2::bind::ModelSide* side = wxl_modern_m2::bind::FindModel(&shared);
        if (side && side->extras)
            d.extrasBytes += side->extras->bytes;
        wxl::formats::Chunk exp2;
        const bool hasExp2 = wxl::formats::Chunks(file).Find(wxl::formats::Tag("EXP2", wxl::formats::TagOrder::AsRead), exp2);
        const uint32_t particles = U32At(block, 0x128), at = U32At(block, 0x12C);
        for (uint32_t i = 0; i < particles; ++i)
        {
            ++d.particles;
            const uint32_t rec = at + 0x1EC * i;
            M2Particle& p = wxl_modern_m2::format::ParticleAt(&data->m_particles, i);
            d.recordsWrong += reinterpret_cast<const uint8_t*>(&p) != parsed + rec;
            const uint32_t flags = U32At(block, rec + 4);
            // Compressed gravity: every key the client animates is the file's key read as its gravity.
            if (flags & 0x800000)
            {
                M2Track_float& g = bind::GravityTrack(&shared, i, p);
                const uint32_t outer = U32At(block, rec + 0x84 + 12), outerAt = U32At(block, rec + 0x84 + 16);
                d.gravityWrong += g.m_sequenceKeys.m_count != outer;
                const auto* values = reinterpret_cast<const uint32_t*>(static_cast<uintptr_t>(g.m_sequenceKeys.m_offset));
                const auto* sequenceList = reinterpret_cast<const M2Sequence*>(static_cast<uintptr_t>(data->m_sequences.m_offset));
                for (uint32_t j = 0; j < outer && j < g.m_sequenceKeys.m_count; ++j)
                {
                    // A streamed sequence's keys come with its file: none until then (checked after it is read).
                    if (j < data->m_sequences.m_count && !(sequenceList[j].m_flags & 0x20) && g.m_loopIndex == 0xFFFF)
                    {
                        d.gravityWrong += values[2 * j] != 0;
                        continue;
                    }
                    const uint32_t keys = U32At(block, outerAt + 8 * j), keysAt = U32At(block, outerAt + 8 * j + 4);
                    const auto* got = reinterpret_cast<const float*>(static_cast<uintptr_t>(values[2 * j + 1]));
                    d.gravityWrong += values[2 * j] != keys;
                    for (uint32_t k = 0; k < keys && values[2 * j] == keys; ++k)
                    {
                        const uint32_t raw = U32At(block, keysAt + 4 * k);
                        const float x = static_cast<int8_t>(raw & 0xFF) / 128.0f, y = static_cast<int8_t>(raw >> 8 & 0xFF) / 128.0f;
                        float z = std::sqrt(std::max(0.0f, 1.0f - x * x - y * y)), m = static_cast<int16_t>(raw >> 16) * 0.04238648f;
                        if (m < 0)
                            z = -z, m = -m;
                        ++d.gravityKeys;
                        d.sideways += (raw & 0xFFFF) != 0;
                        d.gravityWrong += std::fabs(got[k] - (-z * m)) > 1e-5f * (1.0f + std::fabs(m));
                    }
                }
            }
            // The source height: EXP2's entry when the model has the chunk.
            if (hasExp2)
            {
                const uint32_t count = U32At(exp2.data, 0), entries = U32At(exp2.data, 4);
                if (i < count)
                {
                    float z;
                    std::memcpy(&z, exp2.data.data() + entries + 0x1C * i, 4);
                    const wxl_modern_m2::bind::ParticleExtra* e = bind::ExtraOf(&shared, i);
                    ++d.zFromExp;
                    d.zWrong += !e || !e->hasZSource || e->zSource != z;
                }
            }
            d.multiTexture += (flags & 0x10000000) != 0;
            d.texturesOut += bind::ParticleTexture(&shared, p) >= std::max<uint32_t>(1, data->m_textures.m_count);
            if (p.m_blendMode == 7)
                d.blend7 += bind::ParticleBlend(&shared, 7) == 4;
        }
        // Cameras: the client's layout read from the newer record.
        const uint32_t cameras = U32At(block, 0x110), camerasAt = U32At(block, 0x114);
        for (uint32_t i = 0; i < cameras; ++i)
        {
            ++d.cameras;
            M2Camera local{};
            const M2Camera* c = bind::CameraAt(&shared, data, i, local);
            const uint32_t rec = camerasAt + 0x74 * i;
            bool same = c == &local && std::memcmp(&c->m_farClip, parsed + rec + 4, 8) == 0 &&
                        std::memcmp(&c->m_positions, parsed + rec + 0x0C, 0x14) == 0 &&
                        std::memcmp(&c->m_targetPositions, parsed + rec + 0x2C, 0x14) == 0 &&
                        std::memcmp(&c->m_roll, parsed + rec + 0x4C, 0x14) == 0;
            d.camerasWrong += !same;
            d.fovKeyed += c->m_fieldOfView != bind::kDefaultFov;
        }
        // Blend times: in and out from the file's two halves.
        const uint32_t sequences = U32At(block, 0x1C), sequencesAt = U32At(block, 0x20);
        for (uint32_t i = 0; i < sequences; ++i)
        {
            ++d.sequences;
            const uint32_t in = U32At(block, sequencesAt + 0x40 * i + 0x1C) & 0xFFFF;
            const auto* s = reinterpret_cast<const M2Sequence*>(parsed + sequencesAt) + i;
            const uint32_t prev = i ? i - 1 : 0xFFFF;
            const uint32_t out = i ? U32At(block, sequencesAt + 0x40 * (i - 1) + 0x1E) & 0xFFFF : 0;
            d.blendWrong += bind::BlendTime(*data, *s, prev) != std::max(in, out);
        }
    }

    struct Totals
    {
        int models = 0, same = 0, loaded = 0, refused = 0, skins = 0, skinsSame = 0, skinRefused = 0, overBudget = 0;
        int notRelocation = 0, leaks = 0, textures = 0, texturesSame = 0, names = 0, namesSame = 0;
        int readers = 0, readersSame = 0;                     // the merged-layer readers on a client model
        uint64_t effect0 = 0, effect0Counted = 0; // newer batches of shader 0x8000
        int64_t shadowChange = 0; // shadow batches the natives gather less Wow.exe's (effect 0 in, hidden fades out)
        uint64_t sectionsZero = 0, sectionsFilled = 0, sectionsLeftZero = 0, modelsTold = 0; // bone influences
        uint64_t fadeBatches = 0, fadeHidden = 0, fadeHiddenWhenOff = 0, fadeModels = 0, fadeModelsTold = 0; // fades
        uint64_t clientHidden = 0; // client batches HideFadeEffects would leave out (none)
        uint64_t skinsSplit = 0, splitBytes = 0, mostParts = 0; // the palette split
        std::map<uint32_t, std::map<std::string, uint64_t>> effects; // newer effect n -> the effect drawn, batches
        split_check::Totals split;
        uint64_t fileBytes = 0, keptBytes = 0;
        uint32_t largestBuffer = 0; // the largest buffer a newer model asked of the client's allocator (AllocA16)
        std::string largestModel;   // and the model that asked
        // Skeleton files (SKID) and streamed sequences (.anim by AFID).
        uint64_t skeletons = 0, skeletonsRead = 0, skeletonsRelocated = 0, skeletonBytes = 0;
        // Skeletons whose parent (SKPD) gave the model its sequences: how many, how many with every sequence and every
        // table entry the one of its file, the sequences and entries looked at, the parent's streamed ones parsed.
        uint64_t composed = 0, composedRight = 0, parentSequences = 0, composedEntries = 0, parentStreamedParsed = 0;
        uint64_t parentsUnused = 0; // skeletons naming a parent that was not used (each printed with its reason)
        uint64_t streamed = 0, streamedNamed = 0, streamedParsed = 0, streamedInChunk = 0, streamedArrays = 0;
        uint64_t streamedGravity = 0, streamedGravityWrong = 0, loadListsRight = 0, decalsMade = 0;
        uint64_t splitCopies = 0, copiesOfOrigin = 0, fadeCopies = 0;
        // Sequences past the client's 505 (retail's AnimationData ids): the models holding some, the sequences
        // (first variations), and those Wow.exe's own lookup finds (CM2Model_HasSequenceId 0x00825E00, what
        // CM2Model::HasSequence and CM2Model::SequenceFallbackById ask before any fallback).
        uint64_t retailIdModels = 0, retailIds = 0, retailIdsFound = 0;
    };

    /// The skin set-up by Wow.exe's FinishLoadingSkinProfile on a parsed model: its result, the skin and model
    /// buffers, and the effects each batch got (by name).
    struct SkinRun
    {
        int result = 0;
        std::vector<uint8_t> skin;
        std::vector<std::string> effects, passes;
        uint32_t maxInstances = 0;
        uintptr_t at = 0; // where the skin was parsed
    };

    /// Two skin runs' buffers, compared as parsed where they were.
    bool SameSkin(const SkinRun& a, const SkinRun& b)
    {
        return a.skin.size() == b.skin.size() &&
               SameRelocated(a.skin.data(), b.skin.data(), static_cast<uint32_t>(a.skin.size()), static_cast<uint32_t>(a.at - b.at));
    }

    SkinRun SetUpSkin(Model& m, const std::vector<uint8_t>& skinFile)
    {
        SkinRun run;
        g_passes.clear();
        g_effects.clear(); // each run makes its effects anew, as a fresh client would
        g_effectNames.clear();
        uint8_t* skin = static_cast<uint8_t*>(AllocA16(static_cast<uint32_t>(skinFile.size()), nullptr, 0));
        std::memcpy(skin, skinFile.data(), skinFile.size());
        m.shared->m_skinData = reinterpret_cast<M2SkinProfile*>(skin);
        run.result = reinterpret_cast<SkinFn>(off::CM2Shared::FinishLoadingSkinProfile)(m.shared, nullptr,
                                                                                      static_cast<uint32_t>(skinFile.size()));
        run.skin.assign(skin, skin + skinFile.size());
        run.at = reinterpret_cast<uintptr_t>(skin);
        run.maxInstances = m.shared->m_maxInstances;
        if (run.result && m.shared->m_effects)
            for (uint32_t i = 0; i < m.shared->m_skinData->m_batches.m_count; ++i)
            {
                const auto it = g_effectNames.find(m.shared->m_effects[i]);
                run.effects.push_back(it == g_effectNames.end() ? "<none>" : it->second);
            }
        run.passes = g_passes;
        return run;
    }
