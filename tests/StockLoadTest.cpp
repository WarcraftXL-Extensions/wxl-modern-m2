// SPDX-License-Identifier: GPL-3.0-or-later
// The generated model parse functions against Wow.exe's own: FinishLoading (the whole model relocated in place),
// the readers of sequences, cameras and particles, and a streamed sequence's keys, on a made-up model and on
// the client's own models when WXL_STOCK_MODELS names a folder of them.

#include "StockImage.hpp"
#include "gen/Types.gen.hpp"

#include "wxl/corpus/Corpus.hpp"
#include "wxl/offsets/CM2Shared.hpp"
#include "wxl/offsets/free/M.hpp"
#include "wxl/offsets/free/S.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace wxl_modern_m2::gen
{
    int32_t __fastcall CM2Shared_FinishLoading(CM2Shared* self, void* edx);
    int32_t __fastcall CM2Shared_FinishLoadingLowPrioritySequence_0083C6E0(CM2Shared* self, void* edx, uint32_t sequenceIndex,
                                                                           uint8_t* buffer, uint32_t size);
    int32_t __cdecl M2Init_00835C70(uint8_t* base, uint32_t size, const M2Data& data, M2Array_M2Sequence& array);
    int32_t __cdecl M2Init_00839EF0(uint8_t* base, uint32_t size, const M2Data& data, M2Array_M2Camera& array);
    int32_t __cdecl M2Init_0083AF90(uint8_t* base, uint32_t size, const M2Data& data, M2Array_M2Particle& array);
}

namespace
{
    namespace stock = wxl::stock;
    namespace off = wxl::offsets;
    using namespace wxl_modern_m2::gen;
    using stock::Check;

    int g_initializeCalls = 0;
    const char* g_why = nullptr; // the first step of the last model that differed

    void* __stdcall Alloc(size_t size, const char*, int32_t, uint32_t) { return std::calloc(1, size ? size : 1); }
    int32_t __stdcall Free(void* p, const char*, int32_t, uint32_t) { return std::free(p), 1; }
    int32_t __fastcall Initialize(CM2Shared*, void*) { return ++g_initializeCalls, 1; }

    /// A 16-aligned copy of a file, as the client reads a model (SIMD::AllocA16).
    struct Buffer
    {
        uint8_t* data = nullptr;
        uint32_t size = 0;
        explicit Buffer(const std::vector<uint8_t>& bytes) : size(static_cast<uint32_t>(bytes.size()))
        {
            data = static_cast<uint8_t*>(_aligned_malloc(bytes.size() + 16, 16));
            std::memcpy(data, bytes.data(), bytes.size());
        }
        ~Buffer() { _aligned_free(data); }
        Buffer(const Buffer&) = delete;
        Buffer& operator=(const Buffer&) = delete;
    };

    /// Whether two buffers, filled alike then parsed one by Wow.exe and one here, are the same: every dword
    /// equal, or a pointer to the same offset of its own buffer or of one of the other pairs (`others`).
    bool Same(const Buffer& a, const Buffer& b, const std::vector<std::pair<const Buffer*, const Buffer*>>& others = {})
    {
        if (a.size != b.size)
            return false;
        const auto at = [](const Buffer& x) { return reinterpret_cast<uintptr_t>(x.data); };
        for (uint32_t i = 0; i + 4 <= a.size; i += 4)
        {
            uint32_t wa, wb;
            std::memcpy(&wa, a.data + i, 4);
            std::memcpy(&wb, b.data + i, 4);
            if (wa == wb)
                continue;
            // A relocated pointer: the two differ by exactly the distance between their buffers.
            bool moved = wa - wb == static_cast<uint32_t>(at(a) - at(b));
            for (const auto& [x, y] : others)
                moved = moved || (wa - at(*x) < x->size && wa - wb == static_cast<uint32_t>(at(*x) - at(*y)));
            if (!moved)
            {
                if (std::getenv("WXL_STOCK_VERBOSE"))
                    std::printf("  dword at 0x%X: %08X / %08X\n", i, wa, wb);
                return false;
            }
        }
        return std::memcmp(a.data + (a.size & ~3u), b.data + (b.size & ~3u), a.size & 3) == 0;
    }

    // ---- a made-up model in the client's own layout ----

    struct Writer
    {
        std::vector<uint8_t> b = std::vector<uint8_t>(0x130, 0);

        void Put(size_t at, uint32_t v) { std::memcpy(b.data() + at, &v, 4); }
        uint32_t Data(const void* p, size_t n)
        {
            while (b.size() % 16)
                b.push_back(0);
            const uint32_t at = static_cast<uint32_t>(b.size());
            b.insert(b.end(), static_cast<const uint8_t*>(p), static_cast<const uint8_t*>(p) + n);
            return at;
        }
        uint32_t Zero(size_t n) { const std::vector<uint8_t> z(n, 0); return Data(z.data(), n); }
        void Array(size_t header, uint32_t count, uint32_t at) { Put(header, count), Put(header + 4, at); }

        /// A track of two sequences with `keys` keys of `valueSize` bytes, written at `track` (already in b): the
        /// first sequence's keys in the model, the second's at offsets of its .anim file.
        void Track(uint32_t track, uint32_t keys, uint32_t valueSize)
        {
            std::vector<uint32_t> times(keys);
            for (uint32_t i = 0; i < keys; ++i)
                times[i] = i * 100;
            const uint32_t timeData = Data(times.data(), 4 * keys);
            const uint32_t valueData = Zero(size_t(keys) * valueSize);
            const uint32_t inner[4] = {keys, timeData, keys, 0x10}, innerValues[4] = {keys, valueData, keys, 0x40};
            const uint32_t timesArray = Data(inner, 16), valuesArray = Data(innerValues, 16);
            Put(track, 0xFFFF0000);                     // linear, no global sequence
            Put(track + 4, 2), Put(track + 8, timesArray);
            Put(track + 12, 2), Put(track + 16, valuesArray);
        }
    };

    std::vector<uint8_t> MadeUpModel()
    {
        Writer w;
        w.Put(0, 0x3032444D);
        w.Put(4, 264);
        w.Array(0x08, 5, w.Data("test", 5));
        uint8_t sequences[2][0x40] = {};
        const uint32_t embedded = 0x20;
        std::memcpy(&sequences[0][0x0C], &embedded, 4); // the second sequence streams from a .anim file
        const uint16_t second = 1;
        std::memcpy(&sequences[1][0x00], &second, 2);
        w.Array(0x1C, 2, w.Data(sequences, sizeof sequences));
        const uint32_t bones = w.Zero(0x58);
        w.Array(0x2C, 1, bones);
        w.Track(bones + 0x10, 2, 12);   // translation, C3Vector keys
        w.Track(bones + 0x24, 2, 8);    // rotation, compressed quaternions
        const uint32_t camera = w.Zero(0x64);
        w.Array(0x110, 1, camera);
        w.Track(camera + 0x10, 2, 36);  // positions, spline keys
        w.Track(camera + 0x30, 2, 36);  // target
        w.Track(camera + 0x50, 2, 12);  // roll, spline keys of a float
        const uint32_t particle = w.Zero(0x1DC);
        w.Array(0x128, 1, particle);
        w.Track(particle + 0x34, 2, 4); // emission speed
        w.Track(particle + 0x84, 2, 12);// gravity
        w.Track(particle + 0x1C8, 2, 1);// enabled
        w.Array(0x50, 1, w.Zero(0x10)); // a texture
        return w.b;
    }

    // ---- Wow.exe's own beside the generated ----

    using FinishFn = int32_t(__fastcall*)(CM2Shared*, void*);
    using SequenceFn = int32_t(__fastcall*)(CM2Shared*, void*, uint32_t, uint8_t*, uint32_t);
    template <class A>
    using ReaderFn = int32_t(__cdecl*)(uint8_t*, uint32_t, const M2Data&, A&);

    struct Totals
    {
        int models = 0, loaded = 0, refused = 0, sequences = 0, differ = 0;
    };

    /// FinishLoading by both on two copies: same result, same relocated model, same shared model fields.
    bool Finish(const std::vector<uint8_t>& file, Buffer& a, Buffer& b, CM2Shared& sa, CM2Shared& sb, int& result)
    {
        sa = {}, sb = {};
        sa.m_data = reinterpret_cast<M2Data*>(a.data), sa.m_fileSize = a.size;
        sb.m_data = reinterpret_cast<M2Data*>(b.data), sb.m_fileSize = b.size;
        const int ra = reinterpret_cast<FinishFn>(off::CM2Shared::FinishLoading)(&sa, nullptr);
        const int rb = CM2Shared_FinishLoading(&sb, nullptr);
        result = ra;
        const bool fields = sa.m_flags == sb.m_flags && sa.m_lowPrioritySequenceCapacity == sb.m_lowPrioritySequenceCapacity &&
                            sa.m_lowPrioritySequenceCount == sb.m_lowPrioritySequenceCount &&
                            !sa.m_lowPrioritySequenceBuffers == !sb.m_lowPrioritySequenceBuffers;
        (void)file;
        return ra == rb && fields && Same(a, b);
    }

    /// One reader of an array by both on two fresh copies.
    template <class A>
    bool Reader(const std::vector<uint8_t>& file, uintptr_t stockAddress, ReaderFn<A> ours, size_t header)
    {
        Buffer a(file), b(file);
        // Track readers look up each sequence's flags: the sequences relocated first, by Wow.exe's own reader.
        if (header != 0x1C)
            for (Buffer* x : {&a, &b})
                if (!reinterpret_cast<ReaderFn<M2Array_M2Sequence>>(off::M2Init_M2Sequence)(
                        x->data, x->size, *reinterpret_cast<M2Data*>(x->data), *reinterpret_cast<M2Array_M2Sequence*>(x->data + 0x1C)))
                    return true; // a model whose sequences Wow.exe refuses: nothing further to compare
        const int ra = reinterpret_cast<ReaderFn<A>>(stockAddress)(a.data, a.size, *reinterpret_cast<M2Data*>(a.data),
                                                                   *reinterpret_cast<A*>(a.data + header));
        const int rb = ours(b.data, b.size, *reinterpret_cast<M2Data*>(b.data), *reinterpret_cast<A*>(b.data + header));
        return ra == rb && Same(a, b);
    }

    /// Every streamed sequence of a loaded model through both, its keys from `anims` (index -> file); every key
    /// buffer kept to the end, as the client keeps them.
    bool Sequences(CM2Shared& sa, CM2Shared& sb, const Buffer& a, const Buffer& b,
                   const std::map<uint32_t, std::vector<uint8_t>>& anims, int& count)
    {
        bool same = true;
        std::vector<std::unique_ptr<Buffer>> kept;
        std::vector<std::pair<const Buffer*, const Buffer*>> pairs;
        for (const auto& [index, bytes] : anims)
        {
            kept.push_back(std::make_unique<Buffer>(bytes));
            kept.push_back(std::make_unique<Buffer>(bytes));
            Buffer& ka = *kept[kept.size() - 2];
            Buffer& kb = *kept.back();
            pairs.emplace_back(&ka, &kb);
            const int ra = reinterpret_cast<SequenceFn>(off::CM2Shared::FinishLoadingLowPrioritySequence)(
                &sa, nullptr, index, ka.data, ka.size);
            const int rb = CM2Shared_FinishLoadingLowPrioritySequence_0083C6E0(&sb, nullptr, index, kb.data, kb.size);
            const bool one = ra == rb && Same(a, b, pairs) && Same(ka, kb);
            if (!one && std::getenv("WXL_STOCK_VERBOSE"))
                std::printf("sequence %u: %d %d\n", index, ra, rb);
            same = same && one;
            ++count;
        }
        return same;
    }

    bool OneModel(const std::vector<uint8_t>& file, const std::map<uint32_t, std::vector<uint8_t>>& anims, Totals& t)
    {
        ++t.models;
        Buffer a(file), b(file);
        CM2Shared sa, sb;
        int result = 0;
        const auto step = [&](bool ok, const char* what) {
            if (!ok && !g_why)
                g_why = what;
            return ok;
        };
        g_why = nullptr;
        bool same = step(Finish(file, a, b, sa, sb, result), "FinishLoading");
        if (result)
        {
            ++t.loaded;
            same = step(Sequences(sa, sb, a, b, anims, t.sequences), "FinishLoadingLowPrioritySequence") && same;
        }
        else
            ++t.refused;
        std::free(sa.m_lowPrioritySequenceBuffers);
        std::free(sb.m_lowPrioritySequenceBuffers);
        same = step(Reader<M2Array_M2Sequence>(file, off::M2Init_M2Sequence, &M2Init_00835C70, 0x1C), "M2Init<M2Sequence>") && same;
        same = step(Reader<M2Array_M2Camera>(file, off::M2Init_M2Camera, &M2Init_00839EF0, 0x110), "M2Init<M2Camera>") && same;
        same = step(Reader<M2Array_M2Particle>(file, off::M2Init_M2Particle, &M2Init_0083AF90, 0x128), "M2Init<M2Particle>") && same;
        t.differ += !same;
        if (!same)
            std::printf("differs first at %s\n", g_why);
        return same;
    }

    /// The streamed sequences' key files of a model: "<base>IIII-VV.anim" beside it, by sequence index.
    std::map<uint32_t, std::vector<uint8_t>> AnimsOf(const std::string& path, const std::vector<uint8_t>& file)
    {
        std::map<uint32_t, std::vector<uint8_t>> out;
        if (file.size() < 0x24)
            return out;
        uint32_t count, at;
        std::memcpy(&count, file.data() + 0x1C, 4);
        std::memcpy(&at, file.data() + 0x20, 4);
        const std::string base = path.substr(0, path.size() - 3);
        for (uint32_t i = 0; i < count && at + 0x40 * (i + 1) <= file.size(); ++i)
        {
            uint16_t id, variation;
            uint32_t flags;
            std::memcpy(&id, file.data() + at + 0x40 * i, 2);
            std::memcpy(&variation, file.data() + at + 0x40 * i + 2, 2);
            std::memcpy(&flags, file.data() + at + 0x40 * i + 0x0C, 4);
            if (flags & 0x60)
                continue;
            char name[32];
            std::snprintf(name, sizeof name, "%04u-%02u.anim", id, variation);
            if (FILE* f = std::fopen((base + name).c_str(), "rb"))
            {
                std::fseek(f, 0, SEEK_END);
                std::vector<uint8_t> bytes(static_cast<size_t>(std::ftell(f)));
                std::fseek(f, 0, SEEK_SET);
                const size_t n = std::fread(bytes.data(), 1, bytes.size(), f);
                std::fclose(f);
                if (n == bytes.size() && !bytes.empty())
                    out[i] = std::move(bytes);
            }
        }
        return out;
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
    stock::Stub(off::SMemAlloc, reinterpret_cast<const void*>(&Alloc));
    stock::Stub(off::SMemFree, reinterpret_cast<const void*>(&Free));
    stock::Stub(off::CM2Shared::Initialize, reinterpret_cast<const void*>(&Initialize));

    // The made-up model, its streamed sequence's keys a block of zeros.
    Totals made;
    const std::vector<uint8_t> model = MadeUpModel();
    std::map<uint32_t, std::vector<uint8_t>> keys{{1u, std::vector<uint8_t>(512, 0)}};
    Check(OneModel(model, keys, made) && made.loaded == 1 && made.sequences == 1, "a made-up model: FinishLoading, its "
          "sequence keys and the readers of sequences, cameras and particles as Wow.exe's");
    Check(g_initializeCalls == 2, "FinishLoading goes on to Initialize, once each");
    std::vector<uint8_t> newer = model;
    const uint32_t version = 272;
    std::memcpy(newer.data() + 4, &version, 4);
    Totals refused;
    Check(OneModel(newer, {}, refused) && refused.refused == 1, "a version Wow.exe refuses is refused alike");

    if (const char* dir = std::getenv("WXL_STOCK_MODELS"); dir && *dir)
    {
        Totals t;
        const long read = wxl::corpus::Walk(
            dir, [](const std::string& p) { return p.size() > 3 && _stricmp(p.c_str() + p.size() - 3, ".m2") == 0; },
            [&](const wxl::corpus::File& f) {
                const std::vector<uint8_t> bytes(f.bytes.begin(), f.bytes.end());
                if (bytes.size() >= 0x130 && !OneModel(bytes, AnimsOf(std::string(dir) + "/" + f.path, bytes), t) && t.differ <= 5)
                    std::printf("DIFFER %s\n", f.path.c_str());
            });
        std::printf("%ld models read: %d loaded, %d refused, %d streamed sequences, %d differ\n", read, t.loaded, t.refused,
                    t.sequences, t.differ);
        Check(read > 0 && t.differ == 0, "every model of the folder parsed as Wow.exe parses it");
    }
    return stock::Result();
}
