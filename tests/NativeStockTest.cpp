// SPDX-License-Identifier: GPL-3.0-or-later
// The native model functions beside Wow.exe's own, through Wow.exe's entry points (each native laid over its
// function): load and parse, textures, skin names, skin set-up and effects. The client's models must give
// Wow.exe's results byte for byte; newer models (WXL_NEWER_MODELS, folders separated by ';' or '|') must load,
// relocate only pointer fields, keep their memory budget, and set up their skins.

#include "StockImage.hpp"
#include "gen/Types.gen.hpp"

#include "bind/FileNames.hpp"
#include "bind/ModelExtras.hpp"
#include "bind/ModelSide.hpp"
#include "bind/Skeleton.hpp"
#include "format/Walk.hpp"
#include "native/Natives.hpp"
#include "native/Records.hpp"
#include "character/CharacterGeosets.hpp"
#include "character/SheetCompose.hpp"
#include "character/SkinSheet.hpp"
#include "native/Skeletons.hpp"
#include "physics/Physics.hpp"
#include "native/Newer.hpp"
#include "render/Programs.hpp"
#include "SplitCheck.hpp"
#include "wxl/abi/Fdid.h"
#include "wxl/corpus/Corpus.hpp"
#include "wxl/offsets/AsyncFile.hpp"
#include "wxl/offsets/CCharacterComponent.hpp"
#include "wxl/offsets/CGxDevice.hpp"
#include "wxl/offsets/CGxTexFlags.hpp"
#include "wxl/offsets/CM2Model.hpp"
#include "wxl/offsets/CM2Shared.hpp"
#include "wxl/offsets/CShaderEffect.hpp"
#include "wxl/offsets/CShaderEffectManager.hpp"
#include "wxl/offsets/SFile.hpp"
#include "wxl/offsets/SIMD.hpp"
#include "wxl/offsets/free/A.hpp"
#include "wxl/offsets/free/C.hpp"
#include "wxl/offsets/free/G.hpp"
#include "wxl/offsets/free/H.hpp"
#include "wxl/offsets/free/M.hpp"
#include "wxl/offsets/free/S.hpp"
#include "wxl/offsets/free/T.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <map>
#include <set>
#include <memory>
#include <string>
#include <vector>

namespace
{
    namespace stock = wxl::stock;
    namespace off = wxl::offsets;
    using namespace wxl_modern_m2::gen;
    using stock::Check;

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
    void* __cdecl AllocA16(uint32_t size, const char*, int32_t)
    {
        ++g_liveA16;
        g_largestA16 = std::max(g_largestA16, size);
        return _aligned_malloc(size ? size : 1, 16);
    }
    void __cdecl FreeA16(void* p)
    {
        if (p)
            --g_liveA16, _aligned_free(p);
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
    /// "<base>NN.skin", as the client names a skin (its own uses its C runtime, not set up in a laid image).
    void __cdecl SkinName(const char* fileName, uint32_t profile, char* out)
    {
        std::string base = fileName;
        const size_t dot = base.find_last_of('.');
        if (dot != std::string::npos)
            base.resize(dot);
        std::snprintf(out, 260, "%s%02u.skin", base.c_str(), profile);
    }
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
        stock::Stub(off::MakeSkinFileName, reinterpret_cast<const void*>(&SkinName));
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
    };
    const Native kLoadGroup[] = {
        {off::CM2Shared::Load, reinterpret_cast<const void*>(&wxl_modern_m2::native::CM2Shared_Load)},
        {off::CM2Shared::FinishLoading, reinterpret_cast<const void*>(&wxl_modern_m2::native::CM2Shared_FinishLoading)},
        {off::CM2Shared::CancelAllDeferredSequences::CM2Shared::dtor, reinterpret_cast<const void*>(&wxl_modern_m2::native::CM2Shared_dtor)},
    };
    const Native kSkinGroup[] = {
        {off::CM2Shared::InitializeSkinProfile, reinterpret_cast<const void*>(&wxl_modern_m2::native::CM2Shared_InitializeSkinProfile)},
        {off::CM2Shared::SubstituteSimpleShaders, reinterpret_cast<const void*>(&wxl_modern_m2::native::CM2Shared_SubstituteSimpleShaders)},
        {off::CM2Shared::GetEffect_836C90, reinterpret_cast<const void*>(&wxl_modern_m2::native::CM2Shared_GetEffect_00836C90)},
        {off::CM2Shared::GetEffect, reinterpret_cast<const void*>(&wxl_modern_m2::native::CM2Shared_GetEffect_00836600)},
    };

    // A newer model's streamed sequences: Wow.exe's own loaded callback (0x0083D840) and FinishLoadingLowPrioritySequence
    // (0x0083CA90) around the native that parses one sequence's keys.
    const Native kSequenceGroup[] = {
        {off::CM2Shared::FinishLoadingLowPrioritySequence, reinterpret_cast<const void*>(&wxl_modern_m2::native::CM2Shared_FinishLoadingLowPrioritySequence)},
    };

    template <size_t N>
    void Lay(const Native (&group)[N], bool on)
    {
        for (const Native& n : group)
            on ? stock::Stub(n.at, n.with) : stock::Unstub(n.at);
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
        namespace native = wxl_modern_m2::native;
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
            M2Particle& p = native::ParticleAt(&data->m_particles, i);
            d.recordsWrong += reinterpret_cast<const uint8_t*>(&p) != parsed + rec;
            const uint32_t flags = U32At(block, rec + 4);
            // Compressed gravity: every key the client animates is the file's key read as its gravity.
            if (flags & 0x800000)
            {
                M2Track_float& g = native::GravityTrack(&shared, i, p);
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
                    const wxl_modern_m2::bind::ParticleExtra* e = native::ExtraOf(&shared, i);
                    ++d.zFromExp;
                    d.zWrong += !e || !e->hasZSource || e->zSource != z;
                }
            }
            d.multiTexture += (flags & 0x10000000) != 0;
            d.texturesOut += native::ParticleTexture(&shared, p) >= std::max<uint32_t>(1, data->m_textures.m_count);
            if (p.m_blendMode == 7)
                d.blend7 += native::ParticleBlend(&shared, 7) == 4;
        }
        // Cameras: the client's layout read from the newer record.
        const uint32_t cameras = U32At(block, 0x110), camerasAt = U32At(block, 0x114);
        for (uint32_t i = 0; i < cameras; ++i)
        {
            ++d.cameras;
            M2Camera local{};
            const M2Camera* c = native::CameraAt(&shared, data, i, local);
            const uint32_t rec = camerasAt + 0x74 * i;
            bool same = c == &local && std::memcmp(&c->m_farClip, parsed + rec + 4, 8) == 0 &&
                        std::memcmp(&c->m_positions, parsed + rec + 0x0C, 0x14) == 0 &&
                        std::memcmp(&c->m_targetPositions, parsed + rec + 0x2C, 0x14) == 0 &&
                        std::memcmp(&c->m_roll, parsed + rec + 0x4C, 0x14) == 0;
            d.camerasWrong += !same;
            d.fovKeyed += c->m_fieldOfView != native::kDefaultFov;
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
            d.blendWrong += native::BlendTime(*data, *s, prev) != std::max(in, out);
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

    // ---- the readers of the merged-layer mark, on a model of a shared one with every section shown ----

    struct Readers
    {
        uint32_t geometry = 0, combinable = 0, primitives = 0, untextured = 0, textured = 0;
        bool operator==(const Readers&) const = default;
    };

    void __fastcall NoAnimateSM(CM2Model*, void*) {}
    uint32_t __cdecl BatchingCacheFlags() { return 0x28; } // shaders and doodad batching

    using CountFn = uint32_t(__fastcall*)(CM2Model*, void*);
    using GatherFn = void(__fastcall*)(CM2Model*, void*, CModelBatchList&, CModelBatchList&);

    /// The batch counters and the shadow gather on one model of `shared`: Wow.exe's own, or the natives.
    Readers RunReaders(CM2Shared* shared, bool native)
    {
        const M2Data& data = *shared->m_data;
        const M2SkinProfile& skin = *shared->m_skinData;
        uint32_t weightsUsed = data.m_textureWeights.m_count;
        for (uint32_t i = 0; i < data.m_textureWeightCombos.m_count; ++i)
            weightsUsed = std::max<uint32_t>(weightsUsed, reinterpret_cast<const uint16_t*>(data.m_textureWeightCombos.m_offset)[i] + 1u);
        std::vector<uint32_t> shown(skin.m_skinSections.m_count + 1, 1);
        std::vector<M2ModelColor> colors(data.m_colors.m_count + 1);
        for (M2ModelColor& c : colors)
            c.m_alphaTrack.m_currentValue = 1.0f;
        std::vector<M2ModelTrack_float> weights(weightsUsed + 1);
        for (M2ModelTrack_float& w : weights)
            w.m_currentValue = 1.0f;
        std::vector<M2ModelRibbon> ribbons(data.m_ribbons.m_count + 1);       // none shown
        std::vector<M2ModelParticle> particles(data.m_particles.m_count + 1); // none active
        auto memory = std::make_unique<uint8_t[]>(sizeof(CM2Model));
        std::memset(memory.get(), 0, sizeof(CM2Model));
        auto* model = reinterpret_cast<CM2Model*>(memory.get());
        model->m_fFlags = 0x11; // loaded, a doodad
        model->m_shared = shared;
        model->m_skinSections = shown.data();
        model->m_colors = colors.data();
        model->m_textureWeights = weights.data();
        model->m_ribbons = ribbons.data();
        model->m_particles = particles.data();
        model->m_alpha = 1.0f;
        model->m_effectiveAlpha = 1.0f;
        std::vector<CModelBatch> untextured(skin.m_batches.m_count + 1), textured(skin.m_batches.m_count + 1);
        CModelBatchList lists[2] = {{untextured.data(), 0, static_cast<uint32_t>(untextured.size())},
                                    {textured.data(), 0, static_cast<uint32_t>(textured.size())}};

        stock::Stub(off::CM2Model::AnimateSM, reinterpret_cast<const void*>(&NoAnimateSM));
        stock::Stub(off::M2GetCacheFlags, reinterpret_cast<const void*>(&BatchingCacheFlags));
        namespace nat = wxl_modern_m2::native;
        Readers r;
        r.geometry = native ? nat::CM2Model_GetNumGeometryBatches(model, nullptr)
                            : reinterpret_cast<CountFn>(off::CM2Model::GetNumGeometryBatches)(model, nullptr);
        r.combinable = native ? nat::CM2Model_GetNumCombinableDoodadBatches(model, nullptr)
                              : reinterpret_cast<CountFn>(off::CM2Model::GetNumCombinableDoodadBatches)(model, nullptr);
        r.primitives = native ? nat::CM2Model_GetNumPrimitives(model, nullptr)
                              : reinterpret_cast<CountFn>(off::CM2Model::GetNumPrimitives)(model, nullptr);
        if (native)
            nat::CM2Model_GatherModelBatchesShadowMap(model, nullptr, lists[0], lists[1]);
        else
            reinterpret_cast<GatherFn>(off::CM2Model::GatherModelBatchesShadowMap)(model, nullptr, lists[0], lists[1]);
        stock::Unstub(off::M2GetCacheFlags);
        stock::Unstub(off::CM2Model::AnimateSM);
        r.untextured = lists[0].m_count;
        r.textured = lists[1].m_count;
        return r;
    }

    /// A client's model through Wow.exe's functions and through the natives: the same in every respect.
    bool OneClientModel(CM2Cache* cache, const std::string& path, const std::vector<uint8_t>& bytes, Totals& t)
    {
        ++t.models;
        bool same = true;
        const auto skinFile = ReadAll(path.substr(0, path.size() - 3) + "00.skin");
        const bool verbose = std::getenv("WXL_STOCK_VERBOSE") != nullptr;

        Model a(cache, bytes, path.c_str());
        Lay(kLoadGroup, true);
        Model b(cache, bytes, path.c_str());
        Lay(kLoadGroup, false);
        if (verbose)
            std::printf("%s: loaded %d/%d parsed %d/%d\n", path.c_str(), a.loaded, b.loaded, a.parsed, b.parsed);
        same = same && a.loaded == b.loaded && a.parsed == b.parsed && SameFields(*a.shared, *b.shared) &&
               SameRelocated(reinterpret_cast<uint8_t*>(a.shared->m_data), reinterpret_cast<uint8_t*>(b.shared->m_data),
                             a.shared->m_fileSize);
        // Textures and the skin's name (Initialize leaves m_skinData null, then loads the skin).
        if (a.parsed && b.parsed)
        {
            ++t.textures;
            g_textures.clear();
            g_opened.clear();
            stock::Stub(off::CM2Shared::LoadSkinProfile, reinterpret_cast<const void*>(&NoSkin));
            stock::Unstub(off::CM2Shared::Initialize); // Wow.exe's own here; the parse above had the stand-in
            const int ia = WithoutDevice([&] { return reinterpret_cast<FinishFn>(off::CM2Shared::Initialize)(a.shared, nullptr); });
            stock::Stub(off::CM2Shared::Initialize, reinterpret_cast<const void*>(&InitializeStub));
            const auto texA = g_textures;
            if (verbose)
                std::printf("  stock Initialize %d, %zu textures\n", ia, texA.size());
            g_textures.clear();
            const int ib = WithoutDevice([&] { return wxl_modern_m2::native::CM2Shared_Initialize(b.shared, nullptr); });
            stock::Unstub(off::CM2Shared::LoadSkinProfile);
            if (verbose)
                std::printf("  native Initialize %d, %zu textures\n", ib, g_textures.size());
            const bool texSame = ia == ib && texA == g_textures && SameFields(*a.shared, *b.shared);
            if (verbose)
                std::printf("  load same %d, textures same %d (%s | %s, %s | %s)\n", same, texSame, texA.empty() ? "" : texA.back().c_str(),
                            g_textures.empty() ? "" : g_textures.back().c_str(), texA.empty() ? "" : texA[0].c_str(),
                            g_textures.empty() ? "" : g_textures[0].c_str());
            t.texturesSame += texSame;
            same = same && texSame;
            // The skin name: Wow.exe's and the native's asked of the file layer.
            ++t.names;
            g_opened.clear();
            reinterpret_cast<LoadSkinFn>(off::CM2Shared::LoadSkinProfile)(a.shared, nullptr, 0);
            const int nb = wxl_modern_m2::native::CM2Shared_LoadSkinProfile(b.shared, nullptr, 0);
            if (verbose)
                std::printf("  skin names %zu\n", g_opened.size());
            const bool nameSame = !nb && g_opened.size() == 2 && g_opened[0] == g_opened[1];
            t.namesSame += nameSame;
            same = same && nameSame;
        }
        if (a.parsed && b.parsed && !skinFile.empty())
        {
            ++t.skins;
            // Fixed function (the cache without shaders) rebuilds vertices; with shaders, effects.
            const SkinRun ra = SetUpSkin(a, skinFile);
            Lay(kSkinGroup, true);
            const SkinRun rb = SetUpSkin(b, skinFile);
            Lay(kSkinGroup, false);
            const bool skinSame = ra.result == rb.result && ra.maxInstances == rb.maxInstances && ra.effects == rb.effects &&
                                  ra.passes == rb.passes && SameSkin(ra, rb) && SameModel(*a.shared, *b.shared);
            if (verbose && !skinSame)
            {
                std::printf("  skin: result %d/%d instances %u/%u effects %zu/%zu passes %zu/%zu skin %d model %d\n", ra.result,
                            rb.result, ra.maxInstances, rb.maxInstances, ra.effects.size(), rb.effects.size(), ra.passes.size(),
                            rb.passes.size(), SameSkin(ra, rb),
                            SameModel(*a.shared, *b.shared));
                for (size_t i = 0; i < ra.effects.size() && i < rb.effects.size(); ++i)
                    if (ra.effects[i] != rb.effects[i])
                        std::printf("  effect %zu: %s / %s\n", i, ra.effects[i].c_str(), rb.effects[i].c_str());
                for (size_t i = 0; i < ra.passes.size() && i < rb.passes.size(); ++i)
                    if (ra.passes[i] != rb.passes[i])
                        std::printf("  pass %zu: %s / %s\n", i, ra.passes[i].c_str(), rb.passes[i].c_str());
            }
            t.skinsSame += skinSame;
            same = same && skinSame;
            if (ra.result)
            {
                ++t.readers;
                const M2SkinProfile& skin = *a.shared->m_skinData;
                for (uint32_t i = 0; i < skin.m_batches.m_count; ++i)
                    t.clientHidden += wxl_modern_m2::native::HiddenFade(
                        *a.shared->m_data, reinterpret_cast<const M2Batch*>(skin.m_batches.m_offset)[i].m_shader);
                const bool readersSame = RunReaders(a.shared, false) == RunReaders(a.shared, true);
                if (verbose && !readersSame)
                    std::printf("  the merged-layer readers differ\n");
                t.readersSame += readersSame;
                same = same && readersSame;
            }
        }
        const int64_t live = g_liveA16;
        a.Destroy();
        Lay(kLoadGroup, true);
        b.Destroy();
        Lay(kLoadGroup, false);
        (void)live;
        t.same += same;
        return same;
    }

    /// Every dword of a newer model's block either the file's or the file's offset made a pointer into the block.
    bool OnlyRelocated(const std::vector<uint8_t>& file, const CM2Shared& s, bool skeleton = false, bool composed = false)
    {
        const std::span<const uint8_t> fromFile = wxl_modern_m2::format::ModelBlock(file);
        const auto* block = reinterpret_cast<const uint8_t*>(s.m_data);
        const auto base = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(block));
        uint32_t sequences, count;
        std::memcpy(&count, fromFile.data() + 0x1C, 4);
        std::memcpy(&sequences, fromFile.data() + 0x20, 4);
        const size_t sequencesEnd = sequences + static_cast<size_t>(count) * 0x40;
        // A model whose skeleton's parent gave it its sequences: each event's times table (0x1C in its record: count,
        // pointer) is its PEDC chunk's, past the block.
        uint32_t events, eventCount;
        std::memcpy(&eventCount, fromFile.data() + 0x100, 4);
        std::memcpy(&events, fromFile.data() + 0x104, 4);
        for (size_t i = 0; i + 4 <= fromFile.size(); i += 4)
        {
            uint32_t was, now;
            std::memcpy(&was, fromFile.data() + i, 4);
            std::memcpy(&now, block + i, 4);
            // The header's flags lose 0x20 and 0x40, the client's own bits, as on the client's own models; its
            // sequence reader sets 0x80 and clears 0x1 in a sequence's flags.
            if (i == 0x10 && now == (was & ~0x60u))
                continue;
            // The arrays a skeleton file holds (0 in the block): checked against its chunks by SkeletonRelocated.
            if (skeleton && was == 0 && ((i >= 0x14 && i < 0x3C) || (i >= 0xF0 && i < 0x100)))
                continue;
            if (composed && i >= events && i < events + static_cast<size_t>(eventCount) * 0x24 && (i - events) % 0x24 >= 0x1C)
                continue;
            if (i >= sequences && i < sequencesEnd && (i - sequences) % 0x40 == 0x0C && ((was ^ now) & ~0x81u) == 0)
                continue;
            if (was != now && now != base + was && now != 0)
            {
                if (std::getenv("WXL_STOCK_VERBOSE"))
                    std::printf("  dword 0x%zX: file %08X, parsed %08X (block %08X)\n", i, was, now, base);
                return false;
            }
        }
        // And every header array the readers meet is now the client's pointer into the block.
        bool arrays = true;
        wxl_modern_m2::format::Walk(wxl_modern_m2::format::FileKind::Model, std::span<const uint8_t>(file),
                                    [&](const wxl_modern_m2::format::Visit& v) {
            if (v.scope != wxl_modern_m2::format::Scope::Header || !v.handler)
                return;
            uint32_t offset, now;
            std::memcpy(&offset, fromFile.data() + v.tag + 4, 4);
            std::memcpy(&now, block + v.tag + 4, 4);
            arrays = arrays && now == base + offset;
        });
        return arrays;
    }

    /// Every dword of a skeleton file's SKS1, SKB1 and SKA1 either the file's or the file's offset made a pointer into
    /// its chunk (a sequence's flags take 0x80 from the client's sequence reader), and the model's seven arrays the
    /// chunks' own, made pointers into them.
    bool SkeletonRelocated(const CM2Shared& s, const wxl_modern_m2::bind::Skeleton& chain, const std::vector<uint8_t>& original)
    {
        namespace bind = wxl_modern_m2::bind;
        const auto* block = reinterpret_cast<const uint8_t*>(s.m_data);
        bool same = true;
        struct Moved
        {
            char tag[5];
            uint32_t inChunk[3], inBlock[3], count;
        };
        const Moved moved[] = {{"SKS1", {0, 8, 16}, {0x14, 0x1C, 0x24}, 3}, {"SKB1", {0, 8, 0}, {0x2C, 0x34, 0}, 2},
                               {"SKA1", {0, 8, 0}, {0xF0, 0xF8, 0}, 2}};
        for (const Moved& m : moved)
        {
            const std::span<const uint8_t> now = bind::SkeletonChunk(chain.files[0].File(), m.tag);
            const std::span<const uint8_t> was = bind::SkeletonChunk(std::span<const uint8_t>(original), m.tag);
            if (now.size() != was.size())
                return false;
            const auto base = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(now.data()));
            for (uint32_t k = 0; k < m.count; ++k)
            {
                const uint32_t count = U32At(was, m.inChunk[k]), offset = U32At(was, m.inChunk[k] + 4);
                uint32_t c, p;
                std::memcpy(&c, block + m.inBlock[k], 4);
                std::memcpy(&p, block + m.inBlock[k] + 4, 4);
                same = same && c == count && p == (count ? base + offset : 0);
            }
            for (size_t i = 0; i + 4 <= was.size(); i += 4)
            {
                const uint32_t a = U32At(was, i), b = U32At(now, i);
                if (a != b && b != base + a && b != 0 && ((a ^ b) & ~0x81u) != 0)
                {
                    if (std::getenv("WXL_STOCK_VERBOSE"))
                        std::printf("  %s dword 0x%zX: file %08X, parsed %08X (chunk %08X)\n", m.tag, i, a, b, base);
                    same = false;
                    break;
                }
            }
        }
        return same;
    }

    /// The key arrays of one sequence of the parsed bones: how many, and whether each lies inside `chunk`.
    bool BonesIn(const M2Data& data, uint32_t index, std::span<const uint8_t> chunk, uint64_t& arrays)
    {
        const auto* bones = reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(data.m_bones.m_offset));
        const uintptr_t lo = reinterpret_cast<uintptr_t>(chunk.data()), hi = lo + chunk.size();
        for (uint32_t b = 0; b < data.m_bones.m_count; ++b)
            for (uint32_t t : {0x10u, 0x24u, 0x38u})
                for (uint32_t a : {4u, 12u})
                {
                    const uint8_t* track = bones + 0x58 * b + t;
                    uint16_t loop;
                    std::memcpy(&loop, track + 2, 2);
                    uint32_t count, pointer;
                    std::memcpy(&count, track + a, 4);
                    std::memcpy(&pointer, track + a + 4, 4);
                    if (loop != 0xFFFF || index >= count)
                        continue;
                    const auto* entry = reinterpret_cast<const uint32_t*>(static_cast<uintptr_t>(pointer)) + 2 * index;
                    if (!entry[0])
                        continue;
                    ++arrays;
                    if (entry[1] < lo || entry[1] >= hi)
                        return false;
                }
        return true;
    }

    /// A model whose skeleton's parent (SKPD) gave it its sequences: its own first, at their indices, then the parent's
    /// its skeleton does not hold (by id and variation) in the parent's order; and every entry of every bone track's
    /// tables the entry of the file its sequence came from, made a pointer into that file's SKB1 chunk as the client's
    /// readers make it (left its offset for a streamed sequence). `ownFile` and `parentFile` are the two files as shipped.
    bool ComposedRight(const CM2Shared& s, const wxl_modern_m2::bind::Skeleton& chain, const std::vector<uint8_t>& ownFile,
                       const std::vector<uint8_t>& parentFile, uint64_t& parents, uint64_t& entries)
    {
        namespace bind = wxl_modern_m2::bind;
        const std::span<const uint8_t> file[2] = {std::span<const uint8_t>(ownFile), std::span<const uint8_t>(parentFile)};
        std::span<const uint8_t> sks[2], skb[2];
        uint32_t base[2], count[2], sequencesAt[2], bonesAt[2];
        for (int f = 0; f < 2; ++f)
        {
            sks[f] = bind::SkeletonChunk(file[f], "SKS1");
            skb[f] = bind::SkeletonChunk(file[f], "SKB1");
            base[f] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(bind::SkeletonChunk(chain.files[f].File(), "SKB1").data()));
            count[f] = U32At(sks[f], 8);
            sequencesAt[f] = U32At(sks[f], 12);
            bonesAt[f] = U32At(skb[f], 4);
        }
        auto record = [&](int f, uint32_t i) { return sks[f].data() + sequencesAt[f] + 0x40 * i; };
        auto key = [&](int f, uint32_t i) { return U32At(sks[f], sequencesAt[f] + 0x40 * i); }; // id and variation
        auto flags = [&](int f, uint32_t i) { return U32At(sks[f], sequencesAt[f] + 0x40 * i + 0x0C); };
        auto alias = [&](int f, uint32_t i) { return static_cast<uint32_t>(U32At(sks[f], sequencesAt[f] + 0x40 * i + 0x3C) >> 16); };
        // The sequence an alias (0x40) plays in its own file.
        auto plays = [&](int f, uint32_t i) {
            for (uint32_t steps = 0; steps < count[f] && i < count[f] && (flags(f, i) & 0x40); ++steps)
                i = alias(f, i);
            return i;
        };
        auto held = [&](uint32_t i) { // the model's own sequence of the parent's i (by id and variation), or its count
            for (uint32_t j = 0; j < count[0]; ++j)
                if (key(0, j) == key(1, i))
                    return j;
            return count[0];
        };
        // Where each sequence's record (id, variation) and where its keys come from: the model's own; then the
        // parent's the model has not, an alias among them whose source the model holds playing the model's own.
        std::vector<std::pair<int, uint32_t>> from, named;
        for (uint32_t j = 0; j < count[0]; ++j)
        {
            from.emplace_back(0, j);
            named.emplace_back(0, j);
        }
        for (uint32_t i = 0; i < count[1]; ++i)
        {
            if (held(i) != count[0])
                continue;
            named.emplace_back(1, i);
            const uint32_t own = (flags(1, i) & 0x40) && plays(1, i) < count[1] ? held(plays(1, i)) : count[0];
            if (own != count[0])
                from.emplace_back(0, plays(0, own));
            else
                from.emplace_back(1, i);
        }
        const M2Data& data = *s.m_data;
        if (data.m_sequences.m_count != from.size() || chain.ownSequences != count[0] || U32At(skb[0], 0) != U32At(skb[1], 0) ||
            data.m_bones.m_count != U32At(skb[0], 0))
            return false;
        // The parent's bone of each of the model's: the one of its name (M2CompBone +0x0C).
        std::vector<uint32_t> match(data.m_bones.m_count, 0xFFFFFFFFu);
        for (uint32_t b = 0; b < data.m_bones.m_count; ++b)
        {
            for (uint32_t i = 0; i < data.m_bones.m_count; ++i)
                if (U32At(skb[1], bonesAt[1] + 0x58 * i + 0x0C) == U32At(skb[0], bonesAt[0] + 0x58 * b + 0x0C) &&
                    (match[b] == 0xFFFFFFFFu || i == b))
                    match[b] = i;
            if (match[b] == 0xFFFFFFFFu)
                return false;
        }
        parents += from.size() - count[0];
        const auto* merged = reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(data.m_sequences.m_offset));
        for (size_t m = 0; m < from.size(); ++m)
            if (std::memcmp(merged + 0x40 * m, record(named[m].first, named[m].second), 4) != 0 || // id, variation
                std::memcmp(merged + 0x40 * m + 4, record(from[m].first, from[m].second) + 4, 4) != 0) // duration
                return false;
        // Every event that has a table has an entry per sequence: the client reads it by the sequence's index with no
        // look at the count (CM2Model::ProcessEventCallbacks 0x00830FB0).
        const auto* events = reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(data.m_events.m_offset));
        for (uint32_t e = 0; e < data.m_events.m_count; ++e)
        {
            uint16_t eventLoop;
            uint32_t eventTable;
            std::memcpy(&eventLoop, events + 0x24 * e + 0x18 + 2, 2);
            std::memcpy(&eventTable, events + 0x24 * e + 0x18 + 4, 4);
            if (eventLoop == 0xFFFF && eventTable && eventTable != from.size())
                return false;
        }
        const auto* bones =reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(data.m_bones.m_offset));
        for (uint32_t b = 0; b < data.m_bones.m_count; ++b)
            for (uint32_t t : {0x10u, 0x24u, 0x38u})
                for (uint32_t a : {4u, 12u})
                {
                    const uint8_t* now = bones + 0x58 * b + t;
                    uint16_t loop;
                    uint32_t tableCount, table;
                    std::memcpy(&loop, now + 2, 2);
                    std::memcpy(&tableCount, now + a, 4);
                    std::memcpy(&table, now + a + 4, 4);
                    uint32_t was[2], wasAt[2];
                    uint16_t wasLoop[2];
                    for (int f = 0; f < 2; ++f)
                    {
                        const size_t at = bonesAt[f] + 0x58 * (f ? match[b] : b) + t;
                        std::memcpy(&wasLoop[f], skb[f].data() + at + 2, 2);
                        was[f] = U32At(skb[f], at + a);
                        wasAt[f] = U32At(skb[f], at + a + 4);
                    }
                    // A global loop of the model's: kept; one only the parent has: the parent's.
                    if (wasLoop[0] != 0xFFFF || wasLoop[1] != 0xFFFF)
                    {
                        const int f = wasLoop[0] != 0xFFFF ? 0 : 1;
                        if (loop != wasLoop[f] || tableCount != was[f] || table != (was[f] ? base[f] + wasAt[f] : 0))
                            return false;
                        continue;
                    }
                    if (!was[0] && !was[1])
                    {
                        if (tableCount)
                            return false;
                        continue;
                    }
                    if (tableCount != from.size())
                        return false;
                    const auto* entry = reinterpret_cast<const uint32_t*>(static_cast<uintptr_t>(table));
                    for (size_t m = 0; m < from.size(); ++m)
                    {
                        const int f = from[m].first;
                        const uint32_t i = from[m].second;
                        uint32_t keys = 0, at = 0;
                        if (was[f])
                        {
                            keys = U32At(skb[f], wasAt[f] + 8 * i);
                            at = U32At(skb[f], wasAt[f] + 8 * i + 4);
                            // Its keys in the file (0x20): a pointer into its chunk, null without a key; else its offset.
                            if (U32At(sks[f], sequencesAt[f] + 0x40 * i + 0x0C) & 0x20)
                                at = keys ? base[f] + at : 0;
                        }
                        ++entries;
                        if (entry[2 * m] != keys || entry[2 * m + 1] != at)
                        {
                            if (std::getenv("WXL_STOCK_VERBOSE"))
                                std::printf("  bone %u track 0x%X table %u sequence %zu (file %d, %u): %u keys at %08X, wanted %u at %08X\n",
                                            b, t, a, m, f, i, entry[2 * m], entry[2 * m + 1], keys, at);
                            return false;
                        }
                    }
                }
        return true;
    }

    /// The models' skeleton files under `folders` by FileDataID (each model's SKID names "<model>.skel"): where a
    /// skeleton's parent (SKPD) is found.
    void IndexSkeletons(const char* folders)
    {
        const std::string roots = folders;
        for (size_t at = 0; at <= roots.size();)
        {
            const size_t end = std::min(roots.find_first_of(";|", at), roots.size());
            const std::string root = roots.substr(at, end - at);
            at = end + 1;
            std::error_code ec;
            if (root.empty() || !std::filesystem::is_directory(root, ec))
                continue;
            for (std::filesystem::recursive_directory_iterator it(root, ec), last; !ec && it != last; it.increment(ec))
            {
                const std::string path = it->path().string();
                if (path.size() < 4 || _stricmp(path.c_str() + path.size() - 3, ".m2") != 0)
                    continue;
                FILE* f = std::fopen(path.c_str(), "rb");
                if (!f)
                    continue;
                // The chunks' headers alone, to the SKID.
                for (uint32_t header[2]; std::fread(header, 4, 2, f) == 2;)
                {
                    if (header[0] == 0x44494B53) // "SKID"
                    {
                        uint32_t id = 0;
                        if (std::fread(&id, 4, 1, f) == 1 && id)
                            g_skeletonStems[id] = path.substr(0, path.size() - 3);
                        break;
                    }
                    if (std::fseek(f, static_cast<long>(header[1]), SEEK_CUR) != 0)
                        break;
                }
                std::fclose(f);
            }
        }
    }

    /// A newer model's skeleton file and its sequences' key files, from the model's folder ("<model>.skel",
    /// "<model>NNNN-VV.anim") under the names its FileDataIDs take here ("byid\<id>.<ext>").
    void OfferFiles(const std::string& path, std::span<const uint8_t> file)
    {
        g_files.clear();
        g_fakeFiles.clear();
        const std::string stem = path.substr(0, path.size() - 3);
        auto chunk = [&](std::span<const uint8_t> f, const char (&tag)[5]) {
            wxl::formats::Chunk c;
            return wxl::formats::Chunks(f).Find(wxl::formats::Tag(tag, wxl::formats::TagOrder::AsRead), c) ? c.data : std::span<const uint8_t>{};
        };
        auto anims = [&](std::span<const uint8_t> afid, const std::string& stem) {
            for (size_t at = 0; at + 8 <= afid.size(); at += 8)
            {
                uint16_t id, variation;
                uint32_t fdid;
                std::memcpy(&id, afid.data() + at, 2);
                std::memcpy(&variation, afid.data() + at + 2, 2);
                std::memcpy(&fdid, afid.data() + at + 4, 4);
                char name[64];
                std::snprintf(name, sizeof name, "%04u-%02u.anim", id, variation);
                std::vector<uint8_t> bytes = ReadAll(stem + name);
                if (fdid && !bytes.empty())
                    g_files["byid\\" + std::to_string(fdid) + ".anim"] = std::move(bytes);
            }
        };
        anims(chunk(file, "AFID"), stem);
        if (const std::span<const uint8_t> skid = chunk(file, "SKID"); skid.size() >= 4)
        {
            uint32_t id;
            std::memcpy(&id, skid.data(), 4);
            std::vector<uint8_t> skel = ReadAll(stem + ".skel");
            if (!skel.empty())
            {
                const std::string name = "byid\\" + std::to_string(id) + ".skel";
                g_files[name] = std::move(skel);
                anims(chunk(std::span<const uint8_t>(g_files[name]), "AFID"), stem);
                // Its parent (SKPD +8), found by the model whose SKID names it, with that model's key files.
                const std::span<const uint8_t> skpd = chunk(std::span<const uint8_t>(g_files[name]), "SKPD");
                uint32_t parent = 0;
                if (skpd.size() >= 12)
                    std::memcpy(&parent, skpd.data() + 8, 4);
                if (const auto it = g_skeletonStems.find(parent); parent && it != g_skeletonStems.end())
                {
                    std::vector<uint8_t> parentSkel = ReadAll(it->second + ".skel");
                    if (!parentSkel.empty())
                    {
                        const std::string parentName = "byid\\" + std::to_string(parent) + ".skel";
                        g_files[parentName] = std::move(parentSkel);
                        anims(chunk(std::span<const uint8_t>(g_files[parentName]), "AFID"), it->second);
                    }
                }
            }
        }
    }

    /// A newer model's skeleton and streamed sequences through the natives and Wow.exe's own callback.
    void SkeletonAndSequences(Model& m, const std::vector<uint8_t>& bytes, Totals& t)
    {
        namespace bind = wxl_modern_m2::bind;
        bind::ModelSide* side = bind::FindModel(m.shared);
        if (!side)
            return;
        wxl::formats::Chunk skid;
        if (wxl::formats::Chunks(std::span<const uint8_t>(bytes)).Find(wxl::formats::Tag("SKID", wxl::formats::TagOrder::AsRead), skid))
        {
            ++t.skeletons;
            uint32_t id = 0;
            std::memcpy(&id, skid.data.data(), 4);
            const auto it = g_files.find("byid\\" + std::to_string(id) + ".skel");
            if (side->skeleton && it != g_files.end())
            {
                ++t.skeletonsRead;
                t.skeletonBytes += side->skeleton->bytes;
                if (side->skeleton->ownSequences && side->skeleton->count >= 2)
                {
                    // Its parent's sequences its own too: checked against the two files as shipped.
                    ++t.composed;
                    const auto parent = g_files.find("byid\\" + std::to_string(side->skeleton->files[1].fileDataId) + ".skel");
                    const bool right = parent != g_files.end() &&
                                       ComposedRight(*m.shared, *side->skeleton, it->second, parent->second, t.parentSequences, t.composedEntries);
                    t.composedRight += right;
                    t.skeletonsRelocated += right;
                    if (!right)
                        std::printf("NOT COMPOSED RIGHT %s\n", m.shared->m_fileName);
                }
                else
                {
                    t.skeletonsRelocated += SkeletonRelocated(*m.shared, *side->skeleton, it->second);
                    if (bind::ParentSkeletonId(std::span<const uint8_t>(it->second)))
                    {
                        ++t.parentsUnused;
                        std::printf("PARENT NOT USED %s: %s\n", m.shared->m_fileName,
                                    wxl_modern_m2::native::g_parentUnused ? wxl_modern_m2::native::g_parentUnused : "(no reason kept)");
                    }
                }
            }
        }
        M2Data& data = *m.shared->m_data;
        const auto* sequences = reinterpret_cast<M2Sequence*>(static_cast<uintptr_t>(data.m_sequences.m_offset));
        {
            // CM2Model_HasSequenceId(M2Data*, id): its two arguments on the stack, `ret 8` (CM2Model::HasSequence calls it
            // at 0x00825F2F with ecx the model, unread).
            using HasIdFn = bool(__stdcall*)(const M2Data*, uint32_t);
            const auto hasId = reinterpret_cast<HasIdFn>(uintptr_t(0x00825E00));
            uint64_t past = 0, found = 0;
            for (uint32_t i = 0; i < data.m_sequences.m_count; ++i)
            {
                if (sequences[i].m_id <= 505 || sequences[i].m_variationIndex != 0)
                    continue;
                ++past;
                const bool f = hasId(&data, sequences[i].m_id);
                found += f;
                if (!f)
                    std::printf("SEQUENCE PAST 505 NOT FOUND %s: %u\n", m.shared->m_fileName, sequences[i].m_id);
            }
            t.retailIdModels += past != 0;
            t.retailIds += past;
            t.retailIdsFound += found;
            if (past && std::getenv("WXL_STOCK_TRACE"))
                std::printf("  %s: %llu sequences past 505, %llu found\n", m.shared->m_fileName, (unsigned long long)past, (unsigned long long)found);
        }
        Lay(kSequenceGroup, true);
        for (uint32_t i = 0; i < data.m_sequences.m_count; ++i)
        {
            if (sequences[i].m_flags & 0x30)
                continue; // embedded, or read with an alias already
            ++t.streamed;
            if (std::getenv("WXL_STOCK_TRACE"))
                std::printf("  sequence %u\n", i);
            CM2SequenceLoad* load = wxl_modern_m2::native::CM2Shared_LoadLowPrioritySequence(m.shared, nullptr, static_cast<uint16_t>(i));
            if (!load)
                continue;
            ++t.streamedNamed;
            // Its playbacks' list as Wow.exe makes it (CM2Shared::LoadLowPrioritySequence 0x0083DA5D-0x0083DA6B): link
            // offset 0, the terminator's previous link itself, its next itself | 1; CM2Model::SetBoneSequenceDeferred
            // reads the terminator to queue a playback (0x00831DB9).
            {
                uint32_t words[3];
                std::memcpy(words, reinterpret_cast<const uint8_t*>(load) + 0x14, 12);
                const auto terminator = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(load) + 0x18);
                t.loadListsRight += words[0] == 0 && words[1] == terminator && words[2] == (terminator | 1);
            }
            CAsyncObject* object = load->m_asyncObject;
            const uint32_t size = object->m_size;
            ReadObject(object, 0);
            uint8_t* buffer = static_cast<uint8_t*>(object->m_buffer);
            reinterpret_cast<CallbackFn>(object->m_userPostloadCallback)(object->m_userArg);
            if (!(sequences[i].m_flags & 0x20))
                continue;
            ++t.streamedParsed;
            t.parentStreamedParsed += side->skeleton && side->skeleton->ownSequences && i >= side->skeleton->ownSequences;
            const bind::AnimChunks chunks = bind::SplitAnim({buffer, size});
            t.streamedInChunk += BonesIn(data, i, chunks.bones, t.streamedArrays);
            // Compressed gravity: the sequence's keys read as the client's gravity once its file is parsed.
            for (uint32_t p = 0; side->extras && p < side->extras->particles; ++p)
            {
                const bind::ParticleExtra& e = side->extras->particle[p];
                if (!e.compressedGravity || i >= e.gravity.m_sequenceKeys.m_count)
                    continue;
                const M2Particle& record = wxl_modern_m2::native::ParticleAt(&data.m_particles, p);
                const auto& track = *reinterpret_cast<const M2Track_float*>(reinterpret_cast<const uint8_t*>(&record) + 0x84);
                const auto* inner = reinterpret_cast<const uint32_t*>(static_cast<uintptr_t>(track.m_sequenceKeys.m_offset));
                const auto* outer = reinterpret_cast<const uint32_t*>(static_cast<uintptr_t>(e.gravity.m_sequenceKeys.m_offset));
                ++t.streamedGravity;
                bool same = outer[2 * i] == inner[2 * i];
                const auto* raw = reinterpret_cast<const uint32_t*>(static_cast<uintptr_t>(inner[2 * i + 1]));
                const auto* got = reinterpret_cast<const float*>(static_cast<uintptr_t>(outer[2 * i + 1]));
                for (uint32_t k = 0; same && k < inner[2 * i]; ++k)
                {
                    bool sideways = false;
                    same = got[k] == bind::CompressedGravity(raw[k], sideways);
                }
                t.streamedGravityWrong += !same;
            }
        }
        Lay(kSequenceGroup, false);
    }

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

    // The client's functions the look service calls on a character (character/Looks.cpp): counted, not run.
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

    /// A newer model through the natives: loaded (or refused with a reason), only pointers relocated, its buffer
    /// within the file + 16 bytes, its skin set up, everything freed with it.
    void OneNewerModel(CM2Cache* cache, const std::string& path, const std::vector<uint8_t>& bytes, Totals& t)
    {
        ++t.models;
        const int64_t live = g_liveA16;
        g_largestA16 = 0;
        if (std::getenv("WXL_STOCK_TRACE"))
            std::printf("model %s\n", path.c_str());
        OfferFiles(path, std::span<const uint8_t>(bytes));
        Lay(kLoadGroup, true);
        Model m(cache, bytes, path.c_str());
        if (!m.parsed)
        {
            ++t.refused;
            m.Destroy();
            Lay(kLoadGroup, false);
            t.leaks += g_liveA16 != live;
            return;
        }
        ++t.loaded;
        t.fileBytes += bytes.size();
        t.keptBytes += g_largestA16;
        // The budget: the model's buffer (+ 16), or its skeleton file read as it is.
        const wxl_modern_m2::bind::ModelSide* skelSide = wxl_modern_m2::bind::FindModel(m.shared);
        const uint32_t skelLargest = [&] {
            uint32_t n = 0;
            for (uint32_t f = 0; skelSide && skelSide->skeleton && f < skelSide->skeleton->count; ++f)
                n = std::max(n, skelSide->skeleton->files[f].size);
            return n;
        }();
        // (A parent that could not be used was read whole, then handed back: the largest of such a model.)
        const bool parentUnused = skelSide && skelSide->skeleton && !skelSide->skeleton->ownSequences &&
                                  wxl_modern_m2::bind::ParentSkeletonId(skelSide->skeleton->files[0].File()) != 0;
        t.overBudget += g_largestA16 > bytes.size() + 16 && g_largestA16 != skelLargest && !parentUnused;
        if (!OnlyRelocated(bytes, *m.shared, skelSide && skelSide->skeleton, skelSide && skelSide->skeleton && skelSide->skeleton->ownSequences))
        {
            ++t.notRelocation;
            if (t.notRelocation <= 5)
                std::printf("NOT ONLY RELOCATED %s\n", path.c_str());
        }
        if (wxl_modern_m2::bind::ModelSide* side = wxl_modern_m2::bind::FindModel(m.shared))
            side->bones = 64; // the D3D9 device's budget: 256 vertex constants
        DigestModel(*m.shared, std::span<const uint8_t>(bytes));
        SkeletonAndSequences(m, bytes, t);
        t.keptBytes += [&] { const auto* s = wxl_modern_m2::bind::FindModel(m.shared); return s && s->extras ? s->extras->bytes : 0u; }();
        // Textures by TXID, the skin by SFID.
        ++t.textures;
        g_textures.clear();
        stock::Stub(off::CM2Shared::LoadSkinProfile, reinterpret_cast<const void*>(&NoSkin));
        const int init = WithoutDevice([&] { return wxl_modern_m2::native::CM2Shared_Initialize(m.shared, nullptr); });
        stock::Unstub(off::CM2Shared::LoadSkinProfile);
        const std::span<const uint8_t> txid = [&] {
            wxl::formats::Chunk c;
            return wxl::formats::Chunks(std::span<const uint8_t>(bytes)).Find(wxl::formats::Tag("TXID", wxl::formats::TagOrder::AsRead), c)
                       ? c.data : std::span<const uint8_t>{};
        }();
        bool named = init == 1 && g_textures.size() == m.shared->m_data->m_textures.m_count;
        for (uint32_t i = 0; named && i < g_textures.size(); ++i)
        {
            uint32_t id = 0;
            if (txid.size() >= 4 * (i + 1))
                std::memcpy(&id, txid.data() + 4 * i, 4);
            named = g_textures[i] == (id ? "byid\\" + std::to_string(id) + ".blp" : "<solid 4294967295>");
        }
        t.texturesSame += named;
        if (wxl_modern_m2::bind::ModelSide* side = wxl_modern_m2::bind::FindModel(m.shared))
            side->bones = 64; // Initialize set it from the cache's flags; the test's cache has no device
        ++t.names;
        g_opened.clear();
        wxl_modern_m2::native::CM2Shared_LoadSkinProfile(m.shared, nullptr, 0);
        uint32_t sfid0 = 0;
        {
            wxl::formats::Chunk c;
            if (wxl::formats::Chunks(std::span<const uint8_t>(bytes)).Find(wxl::formats::Tag("SFID", wxl::formats::TagOrder::AsRead), c) &&
                c.data.size() >= 4)
                std::memcpy(&sfid0, c.data.data(), 4);
        }
        t.namesSame += g_opened.size() == 1 && g_opened[0] == "byid\\" + std::to_string(sfid0) + ".skin";
        const auto skinFile = ReadAll(path.substr(0, path.size() - 3) + "00.skin");
        if (!skinFile.empty())
        {
            ++t.skins;
            Lay(kSkinGroup, true);
            const SkinRun r = SetUpSkin(m, skinFile);
            Lay(kSkinGroup, false);
            if (!r.result)
                ++t.skinRefused;
            else
            {
                t.skinsSame += r.maxInstances >= 1 &&
                               std::count(r.effects.begin(), r.effects.end(), std::string("<none>")) == 0;
                // The palette split: each split section given back by its parts, none past the palette.
                if (const wxl_modern_m2::bind::ModelSide* side = wxl_modern_m2::bind::FindModel(m.shared); side && side->split)
                {
                    const uint8_t* file = skinFile.data();
                    auto fileArray = [&](uint32_t at) { uint32_t offset; std::memcpy(&offset, file + at + 4, 4); return file + offset; };
                    ++t.skinsSplit;
                    t.splitBytes += side->split->bytes;
                    for (uint32_t i = 0; i < side->split->sectionCount; ++i)
                        t.mostParts = std::max<uint64_t>(t.mostParts, side->split->sections[i].parts);
                    // Each batch of the split skin and the skin batch it stands for (the edge fade's ordinal): itself,
                    // or for a part's copy the batch it was copied from, equal but for its section (and, before
                    // version 274, its geoset index); a copy of an edge-fade batch (flags2 0x8) counted.
                    {
                        const auto* all = reinterpret_cast<const M2Batch*>(m.shared->m_skinData->m_batches.m_offset);
                        const uint32_t own = [&] { uint32_t n = 0; std::memcpy(&n, skinFile.data() + 0x24, 4); return n; }();
                        for (uint32_t i = own; i < m.shared->m_skinData->m_batches.m_count; ++i)
                        {
                            const M2Batch* origin = wxl_modern_m2::bind::OriginOf(side->split, all + i);
                            ++t.splitCopies;
                            M2Batch a = all[i], b = origin ? *origin : M2Batch{};
                            a.m_skinSectionIndex = b.m_skinSectionIndex;
                            if (m.shared->m_data->m_version < 274)
                                a.m_geosetIndex = b.m_geosetIndex;
                            t.copiesOfOrigin += origin && origin < all + own && std::memcmp(&a, &b, sizeof(M2Batch)) == 0;
                            t.fadeCopies += origin && (origin->m_geosetIndex & 0x8) && m.shared->m_data->m_version >= 274;
                        }
                    }
                    split_check::Check(*m.shared->m_data, *m.shared->m_skinData, *side->split,
                                       reinterpret_cast<const uint16_t*>(fileArray(0x04)), reinterpret_cast<const ubyte4*>(fileArray(0x14)),
                                       reinterpret_cast<const uint16_t*>(fileArray(0x0C)), reinterpret_cast<const M2SkinSection*>(fileArray(0x1C)),
                                       reinterpret_cast<const uint16_t*>(static_cast<uintptr_t>(side->split->originalCombos)), side->bones, t.split);
                }
                // Bone influences: the file's 0s given the vertices' own, in the skin and in the shared copy.
                const M2SkinProfile& skin = *m.shared->m_skinData;
                uint32_t zero = 0;
                for (uint32_t i = 0; i < skin.m_skinSections.m_count; ++i)
                {
                    // The file's own sections (a split adds its later parts after them).
                    uint32_t fileCount = 0, fileSections = 0;
                    std::memcpy(&fileCount, skinFile.data() + 0x1C, 4);
                    std::memcpy(&fileSections, skinFile.data() + 0x20, 4);
                    const uint16_t now = reinterpret_cast<const M2SkinSection*>(skin.m_skinSections.m_offset)[i].m_boneInfluences;
                    const uint16_t copy = m.shared->m_skinSections[i].m_boneInfluences;
                    t.sectionsLeftZero += now == 0 || copy == 0;
                    if (i >= fileCount)
                        continue;
                    uint16_t inFile = 0;
                    std::memcpy(&inFile, skinFile.data() + fileSections + 48 * i + 0x10, 2);
                    zero += inFile == 0;
                    t.sectionsFilled += inFile == 0 && now >= 1 && copy == now;
                }
                t.sectionsZero += zero;
                if (const wxl_modern_m2::bind::ModelSide* side = wxl_modern_m2::bind::FindModel(m.shared))
                    t.modelsTold += zero && (side->told & wxl_modern_m2::bind::kNoteInfluences);
                // Effect 0 (shader 0x8000): counted and shadowed by the natives where Wow.exe leaves it out.
                for (uint32_t i = 0; i < skin.m_batches.m_count; ++i)
                    t.effect0 += reinterpret_cast<const M2Batch*>(skin.m_batches.m_offset)[i].m_shader == 0x8000;
                // Projected decals (version 274, flags2 0x2): no more after the palette split than the file's sections
                // give (a part draws its section's batches, their flags kept); none where the file has none.
                {
                    uint32_t fileBatches = 0, fileBatchesAt = 0, inFile = 0, now = 0;
                    std::memcpy(&fileBatches, skinFile.data() + 0x24, 4);
                    std::memcpy(&fileBatchesAt, skinFile.data() + 0x28, 4);
                    for (uint32_t i = 0; i < fileBatches; ++i)
                        inFile += wxl_modern_m2::native::ProjectedDecal(*m.shared->m_data,
                                                                      reinterpret_cast<const M2Batch*>(skinFile.data() + fileBatchesAt)[i]);
                    for (uint32_t i = 0; i < skin.m_batches.m_count; ++i)
                        now += wxl_modern_m2::native::ProjectedDecal(*m.shared->m_data, reinterpret_cast<const M2Batch*>(skin.m_batches.m_offset)[i]);
                    t.decalsMade += inFile == 0 && now != 0;
                }
                // Each newer effect id and the effect the client was given for it.
                for (uint32_t i = 0; i < skin.m_batches.m_count && i < r.effects.size(); ++i)
                {
                    const uint16_t shader = reinterpret_cast<const M2Batch*>(skin.m_batches.m_offset)[i].m_shader;
                    if (shader & 0x8000)
                        ++t.effects[shader & 0x7FFFu][r.effects[i]];
                }
                // Edge and depth fades: left out while HideFadeEffects is on, drawn when it is off, told once.
                namespace nat = wxl_modern_m2::native;
                uint32_t fades = 0;
                for (uint32_t i = 0; i < skin.m_batches.m_count; ++i)
                {
                    const uint16_t shader = reinterpret_cast<const M2Batch*>(skin.m_batches.m_offset)[i].m_shader;
                    fades += nat::FadeEffect(shader);
                    t.fadeHidden += nat::HiddenFade(*m.shared->m_data, shader);
                    nat::g_switches.hideFadeEffects = false;
                    t.fadeHiddenWhenOff += nat::HiddenFade(*m.shared->m_data, shader);
                    nat::g_switches.hideFadeEffects = true;
                }
                t.fadeBatches += fades;
                t.fadeModels += fades != 0;
                if (const wxl_modern_m2::bind::ModelSide* side = wxl_modern_m2::bind::FindModel(m.shared))
                    t.fadeModelsTold += fades && (side->told & wxl_modern_m2::bind::kNoteFadeEffects);
                const Readers wow = RunReaders(m.shared, false), mine = RunReaders(m.shared, true);
                t.effect0Counted += mine.geometry - wow.geometry;
                // A retail character model: its geosets (goblinmale.m2, goblinfemale.m2).
                const std::string file = path.substr(path.find_last_of("/\\") + 1);
                if (_stricmp(file.c_str(), "goblinmale.m2") == 0 || _stricmp(file.c_str(), "goblinfemale.m2") == 0)
                    CharacterGeosets(m.shared, _stricmp(file.c_str(), "goblinfemale.m2") == 0 ? 1 : 0);
                    RaceComponent(m.shared);
                if (_stricmp(file.c_str(), "gnoll2.m2") == 0)
                    CreatureGeosets(m.shared);
                t.shadowChange += static_cast<int64_t>(mine.untextured + mine.textured) - static_cast<int64_t>(wow.untextured + wow.textured);
            }
        }
        if (g_largestA16 > t.largestBuffer)
        {
            t.largestBuffer = g_largestA16;
            t.largestModel = path;
        }
        m.Destroy();
        Lay(kLoadGroup, false);
        t.leaks += g_liveA16 != live;
    }

    bool IsModel(const std::string& p) { return p.size() > 3 && _stricmp(p.c_str() + p.size() - 3, ".m2") == 0; }

    template <class Fn>
    long EachModel(const char* folders, Fn&& fn)
    {
        long read = 0;
        const std::string roots = folders;
        for (size_t at = 0; at <= roots.size();)
        {
            const size_t end = std::min(roots.find_first_of(";|", at), roots.size());
            const std::string root = roots.substr(at, end - at);
            at = end + 1;
            if (root.empty())
                continue;
            const long n = wxl::corpus::Walk(root, IsModel, [&](const wxl::corpus::File& f) {
                if (f.bytes.size() >= 0x140)
                    fn(root + "/" + f.path, std::vector<uint8_t>(f.bytes.begin(), f.bytes.end()));
            });
            read += n > 0 ? n : 0;
        }
        return read;
    }

    /// A made-up client model with one texture by name and one solid, and its skin of one section and batch.
    std::pair<std::vector<uint8_t>, std::vector<uint8_t>> MadeUp(bool chunked)
    {
        std::vector<uint8_t> b(0x210, 0);
        auto put = [&](size_t at, uint32_t v) { std::memcpy(b.data() + at, &v, 4); };
        put(0, 0x3032444D);
        put(4, chunked ? 272 : 264);
        put(0x44, 1);
        put(0x50, 2), put(0x54, 0x140);             // two textures
        put(0x140 + 8, chunked ? 0 : 6), put(0x140 + 12, 0x200);
        std::memcpy(b.data() + 0x200, "a.blp", 6);
        put(0x70, 1), put(0x74, 0x170);             // one material
        put(0x88, 1), put(0x8C, 0x180);             // one coordinate combo (the client's)
        put(0x2C, 1), put(0x30, 0x190);             // one bone, its three tracks empty and of no global sequence
        put(0x190 + 0x10, 0xFFFF0000), put(0x190 + 0x24, 0xFFFF0000), put(0x190 + 0x38, 0xFFFF0000);
        std::vector<uint8_t> file;
        if (chunked)
        {
            auto chunk = [&](const char* tag, const std::vector<uint8_t>& data) {
                file.insert(file.end(), tag, tag + 4);
                const uint32_t n = static_cast<uint32_t>(data.size());
                file.insert(file.end(), reinterpret_cast<const uint8_t*>(&n), reinterpret_cast<const uint8_t*>(&n) + 4);
                file.insert(file.end(), data.begin(), data.end());
            };
            chunk("MD21", b);
            chunk("SFID", {0x39, 0x30, 0, 0});           // 12345
            chunk("TXID", {0x40, 0xE2, 0x01, 0, 0, 0, 0, 0}); // 123456, then 0
        }
        else
            file = b;
        std::vector<uint8_t> skin(0x40 + 2 + 6 + 4 + 0x30 + 0x18, 0);
        auto sput = [&](size_t at, uint32_t v) { std::memcpy(skin.data() + at, &v, 4); };
        sput(0, 0x4E494B53);
        sput(0x04, 1), sput(0x08, 0x40);                 // one vertex
        sput(0x0C, 3), sput(0x10, 0x42);                 // three indices
        sput(0x14, 1), sput(0x18, 0x48);                 // one vertex's bones
        sput(0x1C, 1), sput(0x20, 0x4C);                 // one section
        sput(0x24, 1), sput(0x28, 0x7C);                 // one batch
        sput(0x2C, chunked ? 0 : 64);                    // newer skins leave the budget 0
        skin[0x4C + 0x0C] = 1;                           // the section's one bone
        skin[0x7C + 0x0E] = 1;                           // the batch's one texture
        if (chunked)
            skin[0x7C + 0x03] = 0x80;                    // effect 0x8000|0
        return {file, skin};
    }
}

int main(int argc, char** argv)
{
    const char* exe = stock::ExePath(argc, argv);
    if (!exe)
    {
        std::printf("no Wow.exe (WXL_WOW_EXE): skipped\n");
        return stock::kSkipped;
    }
    std::string why;
    if (!stock::Map(exe, why))
    {
        std::printf("FAIL %s\n", why.c_str());
        return 1;
    }
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    {
        // The stand-ins are programs the client names itself: each name is a string of Wow.exe.
        const std::vector<uint8_t> image = ReadAll(exe);
        const std::string bytes(image.begin(), image.end());
        bool all = !image.empty();
        for (uint32_t id = 0; id < 64; ++id)
        {
            wxl_modern_m2::native::StandIn standIn{};
            if (wxl_modern_m2::native::StandInFor(id, standIn))
                all = all && bytes.find(std::string(standIn.vertex) + '\0') != std::string::npos &&
                      bytes.find(std::string(standIn.pixel) + '\0') != std::string::npos;
        }
        Check(all, "every stand-in vertex and pixel program is one Wow.exe names");
    }
    StubLayers();
    stock::Stub(off::CM2Shared::Initialize, reinterpret_cast<const void*>(&InitializeStub));
    wxl_modern_m2::bind::UseNames(&kNames);
    auto cacheMemory = std::make_unique<uint8_t[]>(sizeof(CM2Cache));
    std::memset(cacheMemory.get(), 0, sizeof(CM2Cache));
    auto* cache = reinterpret_cast<CM2Cache*>(cacheMemory.get());
    g_cache = cache;
    cache->m_flags = 8; // shaders: effects, no vertex rebuild

    {
        // A made-up client model and a newer one.
        const auto [client, clientSkin] = MadeUp(false);
        Totals t;
        const std::string name = "made\\up.m2";
        Check(OneClientModel(cache, name, client, t) && t.same == 1, "a made-up model through the natives as through Wow.exe");
        const auto [newer, newerSkin] = MadeUp(true);
        Totals n;
        const int64_t live = g_liveA16;
        Lay(kLoadGroup, true);
        {
            Model m(cache, newer, "made\\newer.m2");
            Check(m.parsed && wxl_modern_m2::bind::FindModel(m.shared) && OnlyRelocated(newer, *m.shared) &&
                      g_largestA16 <= newer.size() + 16, "a made-up chunked model loads 16-aligned, only pointers relocated");
            Check((reinterpret_cast<uintptr_t>(m.shared->m_data) & 15) == 0, "its MD20 block 16-aligned");
            g_textures.clear();
            stock::Stub(off::CM2Shared::LoadSkinProfile, reinterpret_cast<const void*>(&NoSkin));
            WithoutDevice([&] { return wxl_modern_m2::native::CM2Shared_Initialize(m.shared, nullptr); });
            stock::Unstub(off::CM2Shared::LoadSkinProfile);
            Check(g_textures.size() == 2 && g_textures[0] == "byid\\123456.blp" && g_textures[1] == "<solid 4294967295>",
                  "its textures named by TXID, an id 0 white");
            g_opened.clear();
            wxl_modern_m2::native::CM2Shared_LoadSkinProfile(m.shared, nullptr, 0);
            Check(g_opened.size() == 1 && g_opened[0] == "byid\\12345.skin", "its skin named by SFID");
            wxl_modern_m2::bind::FindModel(m.shared)->bones = 64;
            Lay(kSkinGroup, true);
            const SkinRun r = SetUpSkin(m, newerSkin);
            Lay(kSkinGroup, false);
            Check(r.result == 1 && r.maxInstances == 64 && r.effects.size() == 1 &&
                      r.effects[0] == "Diffuse_T1_EnvCombiners_Opaque_Mod2xNA_Alpha",
                  "its skin instanced by the device's 64 bones, effect 0 the client's 0x8001");
            const M2SkinSection& section = *reinterpret_cast<const M2SkinSection*>(m.shared->m_skinData->m_skinSections.m_offset);
            Check(section.m_boneInfluences == 1 && m.shared->m_skinSections[0].m_boneInfluences == 1 &&
                      (wxl_modern_m2::bind::FindModel(m.shared)->told & wxl_modern_m2::bind::kNoteInfluences),
                  "its section of 0 bone influences given its vertex's one, in the skin and the shared copy, told");
            m.Destroy();
        }
        Lay(kLoadGroup, false);
        Check(g_liveA16 == live && wxl_modern_m2::bind::ModelCount() == 0, "everything it read freed with it");
    }

    {
        // A retail skin sheet's texture through a device reset, as CGxDeviceD3d drives it: ITexUpload (0x006A2D80) a Lock,
        // a Latch per level, an Unlock; ITexForceRecreation (0x006A2AA0) a Recreate; ITexUpload again. Every Latch hands
        // the CPU copy's level and its stride (UpdateBaseTexture's rule); the Recreate composes nothing and reads no file.
        namespace skin = wxl_modern_m2::character::skin;
        alignas(16) static uint8_t component[0x530] = {};
        for (const uint32_t format : {0u, 1u, 2u})
        {
            Check(skin::AdoptForTest(component, 2048, 1024, format), "a 2048x1024 sheet adopted");
            auto upload = [&](std::vector<const void*>& seen, std::vector<uint32_t>& strides) {
                uint32_t stride = 0;
                const void* texels = nullptr;
                skin::UpdateSheetTexture(0, 2048, 1024, 0, 0, component, stride, texels);
                for (uint32_t level = 0, w = 2048, h = 1024; level < 12; ++level, w = std::max(w / 2, 1u), h = std::max(h / 2, 1u))
                {
                    texels = nullptr;
                    skin::UpdateSheetTexture(1, w, h, 0, level, component, stride, texels);
                    seen.push_back(texels);
                    strides.push_back(stride);
                }
                skin::UpdateSheetTexture(2, 2048, 1024, 0, 0, component, stride, texels);
            };
            const skin::Counters before = skin::Seen();
            std::vector<const void*> first, second;
            std::vector<uint32_t> s1, s2;
            upload(first, s1);
            uint32_t stride = 0;
            const void* texels = nullptr;
            skin::UpdateSheetTexture(3, 2048, 1024, 0, 0, component, stride, texels); // Recreate
            upload(second, s2);
            const skin::Counters after = skin::Seen();
            const uint32_t block = format == 0 ? 0 : format == 1 ? 8 : 16;
            bool levels = true;
            for (uint32_t level = 0, w = 2048; level < 12; ++level, w = std::max(w / 2, 1u))
                levels = levels && first[level] && s1[level] == (block ? std::max(block * (w >> 2), block) : 4 * w);
            Check(levels && first == second && s1 == s2, "every Latch hands its level of the CPU copy, the same after a Recreate");
            Check(after.recreates == before.recreates + 1 && after.composed == before.composed && after.fileReads == before.fileReads &&
                      after.latches == before.latches + 24,
                  "a Recreate composes nothing and reads no file");
            texels = nullptr;
            skin::UpdateSheetTexture(1, 4096, 4096, 0, 12, component, stride, texels);
            Check(!texels, "a level past the sheet's: no texels (ITexUpload skips it)");
            skin::ForgetForTest(component);
            texels = &stride;
            skin::UpdateSheetTexture(1, 2048, 1024, 0, 0, component, stride, texels);
            Check(!texels, "a component gone: no texels, nothing read through its address");
        }
        // A model hidden before its first sheet by the bits UpdateModelStreamingState (0x004E6AE0) clears, then shown
        // again with only the bits it had.
        alignas(16) static uint8_t model[0x400] = {};
        auto flags = [&]() -> uint32_t& { return *reinterpret_cast<uint32_t*>(model + 0x10); };
        flags() = 0x10008u | 0x4u;
        const uint32_t cleared = skin::HideModel(model);
        Check(cleared == 0x10008u && flags() == 0x4u, "a model hidden: 0x8 and 0x10000 cleared, the rest kept");
        skin::ShowModel(model, cleared);
        Check(flags() == 0x1000Cu, "shown again: the same bits");
        *reinterpret_cast<void**>(model + 0x48) = model; // attached to a parent
        flags() = 0x20080u | 0x8u;
        Check(skin::HideModel(model) == 0x20080u && flags() == 0x8u, "an attached model: 0x80 and 0x20000 cleared");
    }

    if (const char* dir = std::getenv("WXL_STOCK_MODELS"); dir && *dir)
    {
        Totals t;
        const long read = EachModel(dir, [&](const std::string& path, const std::vector<uint8_t>& bytes) {
            if (!OneClientModel(cache, path, bytes, t) && t.models - t.same <= 5)
                std::printf("DIFFER %s\n", path.c_str());
        });
        std::printf("client models: %ld read, %d same, skins %d / %d same, textures %d / %d, skin names %d / %d, "
                    "merged-layer readers %d / %d same, %llu batches left out as fades\n", read, t.same, t.skinsSame, t.skins,
                    t.texturesSame, t.textures, t.namesSame, t.names, t.readersSame, t.readers, (unsigned long long)t.clientHidden);
        Check(read > 0 && t.same == t.models && t.clientHidden == 0, "every client model through the natives as through Wow.exe");
    }
    if (const char* dir = std::getenv("WXL_NEWER_MODELS"); dir && *dir)
    {
        Totals t;
        IndexSkeletons(dir);
        // How far a bone's pivot may lie from its parent skeleton's (SkeletonParentPivots), to try the ones the
        // default leaves out.
        if (const char* slack = std::getenv("WXL_PARENT_PIVOTS"); slack && *slack)
            wxl_modern_m2::native::g_switches.skeletonParentPivots = static_cast<float>(std::atof(slack));
        const long read = EachModel(dir, [&](const std::string& path, const std::vector<uint8_t>& bytes) {
            OneNewerModel(cache, path, bytes, t);
        });
        std::printf("newer models: %ld read, %d loaded, %d refused (streamed sequences; particles or cameras with Records off), only pointers relocated in %d, "
                    "kept %.1f MB for %.1f MB of files, %d over file + 16 B; textures named %d / %d, skin names %d / %d; "
                    "skins %d set up of %d (%d refused, logged), %d leaks\n",
                    read, t.loaded, t.refused, t.loaded - t.notRelocation, static_cast<double>(t.keptBytes) / 1e6,
                    static_cast<double>(t.fileBytes) / 1e6, t.overBudget, t.texturesSame, t.textures, t.namesSame, t.names,
                    t.skinsSame, t.skins, t.skinRefused, t.leaks);
        // Their rigs (physics/Physics.hpp), read as each loaded (PFDC chunk or PFID .phys).
        const auto rigs = wxl_modern_m2::physics::Loaded();
        std::printf("physics: %u rigs read as their models loaded (%u bodies, %u moving), %u not simulated (no body to move, or "
                    "a file not read)\n", rigs.read, rigs.bodies, rigs.moving, rigs.refused);
        // Every buffer of a model is asked of the client's allocator (AllocA16, the test's own here): none of the arena.
        std::printf("largest buffer: %.1f MB asked of the client's allocator, by %s\n",
                    static_cast<double>(t.largestBuffer) / 1e6, t.largestModel.c_str());
        const Digest& d = g_digest;
        std::printf("particle digest: %llu particles (%llu records off their stride), %llu compressed gravity keys (%llu wrong, "
                    "%llu sideways), %llu EXP2 source heights (%llu wrong), %llu multi-texture, %llu texture indices out, "
                    "%llu blend 7 as additive; %llu cameras (%llu wrong, %llu with a field of view key); %llu sequences "
                    "(%llu blend times wrong); extras %.1f KB\n",
                    (unsigned long long)d.particles, (unsigned long long)d.recordsWrong, (unsigned long long)d.gravityKeys,
                    (unsigned long long)d.gravityWrong, (unsigned long long)d.sideways, (unsigned long long)d.zFromExp,
                    (unsigned long long)d.zWrong, (unsigned long long)d.multiTexture, (unsigned long long)d.texturesOut,
                    (unsigned long long)d.blend7, (unsigned long long)d.cameras, (unsigned long long)d.camerasWrong,
                    (unsigned long long)d.fovKeyed, (unsigned long long)d.sequences, (unsigned long long)d.blendWrong,
                    static_cast<double>(d.extrasBytes) / 1024.0);
        std::printf("bone influences: %llu sections of 0 in their files, %llu given their vertices' own, %llu left at 0, "
                    "%llu models told; effect 0: %llu batches, %llu counted by the natives where Wow.exe leaves them out, "
                    "shadow batches %+lld against Wow.exe\n",
                    (unsigned long long)t.sectionsZero, (unsigned long long)t.sectionsFilled, (unsigned long long)t.sectionsLeftZero,
                    (unsigned long long)t.modelsTold, (unsigned long long)t.effect0, (unsigned long long)t.effect0Counted,
                    (long long)t.shadowChange);
        // Effects past the client's three: the added-layer ones on the nearest program it has, 3 on its own 1.
        uint64_t standInWrong = 0;
        for (const auto& [id, drawn] : t.effects)
        {
            wxl_modern_m2::native::StandIn standIn{};
            const bool stood = wxl_modern_m2::native::StandInFor(id, standIn);
            const std::string want = id == 3 ? "Diffuse_T1_EnvCombiners_Opaque_Mod2xNA_Alpha"
                                   : stood ? std::string(standIn.vertex) + standIn.pixel : std::string();
            // Effects 5, 10, 14 and 29: the stand-in's program on our VS_Diffuse_T1_T1 when the device has it (FirstSetEffects).
            const std::string firstSet = stood && wxl_modern_m2::native::FirstSetEffect(id)
                                             ? std::string(wxl_modern_m2::programs::kFirstSetTwiceVertex) + standIn.pixel
                                             : std::string();
            for (const auto& [name, batches] : drawn)
            {
                const bool right = name == want || (!firstSet.empty() && name == firstSet);
                std::printf("effect %2u: %6llu batches drawn as %s%s\n", id, (unsigned long long)batches, name.c_str(),
                            want.empty() ? "" : (right ? "" : "  <- not the stand-in"));
                standInWrong += !want.empty() && !right ? batches : 0;
            }
        }
        Check(standInWrong == 0, "every added-layer effect on the client's nearest program, effect 3 on the client's own 1");
        std::printf("palette split: %llu skins, %llu sections into %llu parts (at most %llu), %llu triangles, %llu sections "
                    "not given back, %llu parts or corners past the palette, %llu sections left past it, %llu sections not "
                    "where the client's fill puts them; %.1f KB beside\n",
                    (unsigned long long)t.skinsSplit, (unsigned long long)t.split.sections, (unsigned long long)t.split.parts,
                    (unsigned long long)t.mostParts, (unsigned long long)t.split.triangles, (unsigned long long)t.split.wrong,
                    (unsigned long long)t.split.overPalette, (unsigned long long)t.split.sectionsLeft,
                    (unsigned long long)t.split.misplaced, t.splitBytes / 1024.0);
        std::printf("skeletons: %llu models of a SKID, %llu read with them (%.1f MB), %llu with only pointers relocated into their "
                    "chunks; streamed sequences: %llu, %llu named by AFID, %llu parsed, %llu with every bone key array (%llu) in "
                    "their file's bone chunk\n",
                    (unsigned long long)t.skeletons, (unsigned long long)t.skeletonsRead, t.skeletonBytes / 1e6,
                    (unsigned long long)t.skeletonsRelocated, (unsigned long long)t.streamed, (unsigned long long)t.streamedNamed,
                    (unsigned long long)t.streamedParsed, (unsigned long long)t.streamedInChunk, (unsigned long long)t.streamedArrays);
        Check(t.skeletonsRelocated == t.skeletonsRead, "every skeleton read relocated only its pointers, the model's arrays its chunks'");
        std::printf("skeleton parents (SKPD): %llu models given their parent's sequences, %llu with every sequence and every bone "
                    "table entry (%llu) the one of its file; %llu sequences of a parent, %llu of them streamed and parsed from the "
                    "parent's key files; %llu skeletons whose parent was not used\n",
                    (unsigned long long)t.composed, (unsigned long long)t.composedRight, (unsigned long long)t.composedEntries,
                    (unsigned long long)t.parentSequences, (unsigned long long)t.parentStreamedParsed, (unsigned long long)t.parentsUnused);
        Check(t.composedRight == t.composed, "every model given its skeleton's parent's sequences holds each file's own entries");
        std::printf("sequences past 505: %llu models hold some, %llu sequences (first variations), %llu found by Wow.exe's own lookup "
                    "(CM2Model_HasSequenceId)\n",
                    (unsigned long long)t.retailIdModels, (unsigned long long)t.retailIds, (unsigned long long)t.retailIdsFound);
        Check(t.retailIdsFound == t.retailIds, "every sequence past 505 of a newer model is found by Wow.exe's lookup, as RetailAnimationIds asks it");
        std::printf("character geosets: %llu models, %llu sections of a level (%llu found by their 16-bit id, %llu missed by Wow.exe's own); "
                    "GeosRenderPrep's retail branch %llu / %llu as the recipe over the defaults, ApplyMonsterGeosets %llu\n",
                    (unsigned long long)g_geo.models, (unsigned long long)g_geo.levelSections, (unsigned long long)g_geo.levelMatched,
                    (unsigned long long)g_geo.levelMissedByWow, (unsigned long long)g_geo.prepSame, (unsigned long long)g_geo.prepModels,
                    (unsigned long long)g_geo.monsterSame);
        std::printf("creature geosets: %llu displays, %llu as their rows\n", (unsigned long long)g_geo.creatures, (unsigned long long)g_geo.creaturesRight);
        Check(g_geo.creaturesRight == g_geo.creatures, "a retail creature display shows the geosets of its rows, any group, 1 to 899 hidden first");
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
        Check(g_geo.texturesRight == g_geo.prepModels, "a retail character's hair, eyes and jewelry slots given their recipe's first layer, the skin sheet left to the component");
        Check(g_geo.levelMatched == g_geo.levelSections && g_geo.prepSame == g_geo.prepModels && g_geo.monsterSame == g_geo.prepModels,
              "every section found by its 16-bit geoset id; a retail character shows its recipe over the group defaults, nothing else");
        std::printf("streamed compressed gravity: %llu particle tracks read once their sequence's file is, %llu wrong\n",
                    (unsigned long long)t.streamedGravity, (unsigned long long)t.streamedGravityWrong);
        Check(t.streamedGravityWrong == 0, "every streamed sequence's compressed gravity read as the client's once its file is");
        Check(t.decalsMade == 0, "no projected decal made by the palette split (a part keeps its batches' second flags)");
        std::printf("split copies: %llu batches drawn again on parts, %llu equal to the batch they stand for, %llu of an edge-fade "
                    "batch\n", (unsigned long long)t.splitCopies, (unsigned long long)t.copiesOfOrigin, (unsigned long long)t.fadeCopies);
        Check(t.copiesOfOrigin == t.splitCopies, "every part's batch stands for the skin batch it was copied from (bind::OriginOf)");
        Check(t.loadListsRight == t.streamedNamed, "every sequence load's playbacks list made empty as Wow.exe makes it");
        Check(t.streamedParsed == t.streamedNamed && t.streamedInChunk == t.streamedParsed,
              "every streamed sequence named by AFID parsed, its bones' keys inside its file's bone chunk");
        Check(t.split.wrong == 0 && t.split.overPalette == 0 && t.split.sectionsLeft == 0,
              "every split section given back by its parts, triangles, weights and bones, none past the palette");
        Check(t.split.misplaced == 0, "every section of a split skin starts where the client's fill puts it (CM2Shared::SetIndices: "
                                      "one after the other), its level the high half");
        std::printf("fade effects: %llu batches in %llu models, %llu left out with HideFadeEffects on, %llu with it off, "
                    "%llu models told\n",
                    (unsigned long long)t.fadeBatches, (unsigned long long)t.fadeModels, (unsigned long long)t.fadeHidden,
                    (unsigned long long)t.fadeHiddenWhenOff, (unsigned long long)t.fadeModelsTold);
        Check(t.fadeHidden == t.fadeBatches && t.fadeHiddenWhenOff == 0 && t.fadeModelsTold == t.fadeModels,
              "every edge or depth fade left out with HideFadeEffects on, drawn with it off, told once per model");
        Check(t.sectionsFilled == t.sectionsZero && t.sectionsLeftZero == 0, "every section of 0 bone influences given its vertices' own");
        Check(t.effect0Counted == t.effect0, "every batch of effect 0 counted, none taken for the client's merged layer");
        Check(d.recordsWrong == 0 && d.gravityWrong == 0 && d.zWrong == 0 && d.texturesOut == 0 && d.camerasWrong == 0 &&
                  d.blendWrong == 0, "every particle, camera and blend time read as the file has it");
        Check(read > 0 && t.notRelocation == 0 && t.overBudget == 0 && t.leaks == 0 && t.texturesSame == t.textures &&
                  t.namesSame == t.names && t.skinsSame + t.skinRefused == t.skins,
              "every newer model loads or is refused with its reason, within its budget, its skin set up");
    }
    return stock::Result();
}
