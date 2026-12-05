// SPDX-License-Identifier: GPL-3.0-or-later
// The native stock test's harness: the client's layers stood in for and the natives laid over Wow.exe's functions.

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
        {off::CM2Shared::Load, reinterpret_cast<const void*>(&LoadRelay)},
        {off::CM2Shared::FinishLoading, reinterpret_cast<const void*>(&FinishLoadingRelay)},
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
    // parses one sequence's keys (a client model's through Wow.exe's own, given back).
    const Native kSequenceGroup[] = {
        {off::MakeAnimFileName, reinterpret_cast<const void*>(&AnimNameRelay), reinterpret_cast<const void*>(&AnimName)},
        {off::CM2Shared::FinishLoadingLowPrioritySequence, reinterpret_cast<const void*>(&FinishSequenceRelay)},
    };

    template <size_t N>
    void Lay(const Native (&group)[N], bool on)
    {
        for (const Native& n : group)
            on ? stock::Stub(n.at, n.with) : n.standIn ? stock::Stub(n.at, n.standIn) : stock::Unstub(n.at);
    }
