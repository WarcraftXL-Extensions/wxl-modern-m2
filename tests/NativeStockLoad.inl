// SPDX-License-Identifier: GPL-3.0-or-later
// The native stock test's load edges: CM2Shared::Load through the natives beside Wow.exe's own on files no corpus holds
// (shorter than 16 bytes, an MD21 chunk that does not fit its file, the newer models' table full, the client's allocator
// or read object failing), and CM2Shared::FinishLoading's refusals of a newer model (Records, Skeletons and
// StreamedSequences off).

#pragma once

    // ---- one load, observed ----

    /// What one CM2Shared::Load left: its result, the shared model's fields, the read it started and what it read.
    struct LoadSeen
    {
        int32_t result = 0;
        uint32_t flags = 0, fileSize = 0;
        CAaBox box{};
        bool data = false, aligned = false;
        bool started = false;       // AsyncFileReadObject was called
        CAsyncObject object{};      // the read's object as AsyncFileReadObject got it
        bool objectOnFile = false, bufferIsData = false, argIsShared = false;
        std::vector<uint8_t> read;  // the buffer once read, the object's m_size bytes
        size_t fileAt = 0;          // where the file stands after the read
        uint32_t largest = 0;       // the largest AllocA16 asked
        int64_t kept = 0;           // AllocA16 blocks the load kept
        int64_t sides = 0;          // newer models' sides the load added
        bool freed = false;         // everything given back by the destructor
    };

    CAsyncObject g_startedObject{};
    bool g_startedRead = false;
    void __cdecl ObservedRead(CAsyncObject* o, int32_t priority)
    {
        g_startedObject = *o;
        g_startedRead = true;
        ReadObject(o, priority);
    }
    void* __cdecl NoAllocA16(uint32_t size, const char*, int32_t)
    {
        g_largestA16 = std::max(g_largestA16, size);
        return nullptr;
    }
    CAsyncObject* __cdecl NoReadObject() { return nullptr; }

    enum class Failing
    {
        None,
        Alloc,  // SIMD::AllocA16 gives null
        Object, // AsyncFileReadAllocObject gives null
    };

    CAaBox MakeBox(float b, float t)
    {
        const float v[6] = {b, b + 1.0f, b + 2.0f, t, t + 1.0f, t + 2.0f};
        CAaBox box;
        std::memcpy(&box, v, sizeof box);
        return box;
    }

    /// One load of `bytes` through Wow.exe's entry (`native`: the natives laid over it), then the model freed by its
    /// destructor (the read's object destroyed first, as the post-load callback does).
    LoadSeen OneLoad(CM2Cache* cache, const std::vector<uint8_t>& bytes, bool native, int32_t flags, const CAaBox* box,
                     Failing failing = Failing::None)
    {
        LoadSeen s;
        auto memory = std::make_unique<uint8_t[]>(sizeof(CM2Shared));
        std::memset(memory.get(), 0, sizeof(CM2Shared));
        auto* shared = reinterpret_cast<CM2Shared*>(memory.get());
        reinterpret_cast<CtorFn>(off::CM2Shared::ctor)(shared, nullptr, cache);
        std::snprintf(shared->m_fileName, sizeof shared->m_fileName, "%s", "made\\load.m2");
        FakeFile file;
        file.bytes = &bytes;
        CAaBox given{};
        if (box)
            given = *box;
        const int64_t live = g_liveA16;
        const int64_t sides = wxl_modern_m2::bind::ModelCount();
        g_largestA16 = 0;
        g_startedRead = false;
        stock::Stub(off::AsyncFileReadObject, reinterpret_cast<const void*>(&ObservedRead));
        if (failing == Failing::Alloc)
            stock::Stub(off::SIMD::AllocA16, reinterpret_cast<const void*>(&NoAllocA16));
        if (failing == Failing::Object)
            stock::Stub(off::AsyncFileReadAllocObject, reinterpret_cast<const void*>(&NoReadObject));
        if (native)
            Lay(kLoadGroup, true);
        s.result = reinterpret_cast<LoadFn>(off::CM2Shared::Load)(shared, nullptr, reinterpret_cast<SFileImpl*>(&file), flags,
                                                                  box ? &given : nullptr);
        if (native)
            Lay(kLoadGroup, false);
        stock::Stub(off::SIMD::AllocA16, reinterpret_cast<const void*>(&AllocA16));
        stock::Stub(off::AsyncFileReadAllocObject, reinterpret_cast<const void*>(&AllocObject));
        stock::Stub(off::AsyncFileReadObject, reinterpret_cast<const void*>(&ReadObject));

        s.flags = shared->m_flags;
        s.fileSize = shared->m_fileSize;
        s.box = shared->m_boundingBox;
        s.data = shared->m_data != nullptr;
        s.aligned = (reinterpret_cast<uintptr_t>(shared->m_data) & 15) == 0;
        s.started = g_startedRead;
        s.largest = g_largestA16;
        s.kept = g_liveA16 - live;
        s.sides = static_cast<int64_t>(wxl_modern_m2::bind::ModelCount()) - sides;
        s.fileAt = file.at;
        if (g_startedRead)
        {
            s.object = g_startedObject;
            s.objectOnFile = s.object.m_file == reinterpret_cast<SFileImpl*>(&file);
            s.bufferIsData = s.object.m_buffer == shared->m_data;
            s.argIsShared = s.object.m_userArg == shared;
            if (s.object.m_buffer)
                s.read.assign(static_cast<const uint8_t*>(s.object.m_buffer), static_cast<const uint8_t*>(s.object.m_buffer) + s.object.m_size);
        }

        if (shared->m_asyncObject)
        {
            DestroyObject(shared->m_asyncObject);
            shared->m_asyncObject = nullptr;
        }
        if (native)
            Lay(kLoadGroup, true);
        reinterpret_cast<FinishFn>(off::CM2Shared::CancelAllDeferredSequences::CM2Shared::dtor)(shared, nullptr);
        if (native)
            Lay(kLoadGroup, false);
        s.freed = g_liveA16 == live && static_cast<int64_t>(wxl_modern_m2::bind::ModelCount()) == sides;
        return s;
    }

    /// The fields the spec compares, the same on both sides.
    bool SameLoad(const LoadSeen& a, const LoadSeen& b)
    {
        return a.result == b.result && a.flags == b.flags && a.fileSize == b.fileSize &&
               std::memcmp(&a.box, &b.box, sizeof a.box) == 0 && a.data == b.data && a.started == b.started &&
               a.objectOnFile == b.objectOnFile && a.bufferIsData == b.bufferIsData && a.argIsShared == b.argIsShared &&
               a.object.m_size == b.object.m_size && a.object.m_userPostloadCallback == b.object.m_userPostloadCallback &&
               a.object.m_userPostUnloadCallback == b.object.m_userPostUnloadCallback && a.object.m_isRead == b.object.m_isRead &&
               a.object.m_isProcessed == b.object.m_isProcessed && a.object.m_priority == b.object.m_priority &&
               a.read == b.read && a.fileAt == b.fileAt && a.largest == b.largest && a.kept == b.kept && a.sides == b.sides;
    }

    // ---- made-up chunked files ----

    uint32_t U32Of(const std::vector<uint8_t>& b, size_t at)
    {
        uint32_t v = 0;
        if (at + 4 <= b.size())
            std::memcpy(&v, b.data() + at, 4);
        return v;
    }

    /// A chunked file: MD21 holding `block` (its chunk size `declared`, or the block's), then the chunks of `tail` as
    /// they are, then `extra`.
    std::vector<uint8_t> Chunked(const std::vector<uint8_t>& block, const std::vector<uint8_t>& tail,
                                 const std::vector<std::pair<std::string, std::vector<uint8_t>>>& extra = {},
                                 const uint32_t* declared = nullptr)
    {
        std::vector<uint8_t> file;
        auto chunk = [&](const char* tag, const std::vector<uint8_t>& data, uint32_t size) {
            file.insert(file.end(), tag, tag + 4);
            file.insert(file.end(), reinterpret_cast<const uint8_t*>(&size), reinterpret_cast<const uint8_t*>(&size) + 4);
            file.insert(file.end(), data.begin(), data.end());
        };
        chunk("MD21", block, declared ? *declared : static_cast<uint32_t>(block.size()));
        file.insert(file.end(), tail.begin(), tail.end());
        for (const auto& [tag, data] : extra)
            chunk(tag.c_str(), data, static_cast<uint32_t>(data.size()));
        return file;
    }

    /// The made-up newer model's MD20 block and the chunks after it.
    void SplitMadeUp(const std::vector<uint8_t>& file, std::vector<uint8_t>& block, std::vector<uint8_t>& tail)
    {
        const uint32_t size = U32Of(file, 4);
        block.assign(file.begin() + 8, file.begin() + 8 + size);
        tail.assign(file.begin() + 8 + size, file.end());
    }

    // ---- the checks ----

    /// Loads Wow.exe and the natives must leave alike.
    void SameLoads(CM2Cache* cache, const std::vector<uint8_t>& client, const std::vector<uint8_t>& newer)
    {
        const CAaBox box = MakeBox(-3.0f, 5.0f);
        bool same = true, freed = true;
        for (const int32_t flags : {0, 1})
            for (const CAaBox* b : {static_cast<const CAaBox*>(nullptr), &box})
            {
                const LoadSeen a = OneLoad(cache, client, false, flags, b), n = OneLoad(cache, client, true, flags, b);
                same = same && a.result == 1 && SameLoad(a, n);
                freed = freed && a.freed && n.freed;
            }
        Check(same, "a client model loads through the natives as through Wow.exe (flags 0 and 1, with and without a box)");

        // Shorter than 16 bytes, even when it starts as a chunked file: the client's load, nothing read first.
        bool shortSame = true;
        for (size_t n = 0; n < 16; ++n)
        {
            const std::vector<uint8_t> bytes(newer.begin(), newer.begin() + static_cast<std::ptrdiff_t>(std::min(n, newer.size())));
            const LoadSeen a = OneLoad(cache, bytes, false, 0, nullptr), b = OneLoad(cache, bytes, true, 0, nullptr);
            shortSame = shortSame && SameLoad(a, b) && b.sides == 0;
            freed = freed && a.freed && b.freed;
        }
        Check(shortSame, "a file of 0 to 15 bytes loads through the natives as through Wow.exe, never taken for a chunked one");

        // The client's allocator or read object failing: 0 on both sides, the client's model alike in every field.
        bool failSame = true;
        for (const Failing f : {Failing::Alloc, Failing::Object})
        {
            const LoadSeen a = OneLoad(cache, client, false, 1, &box, f), b = OneLoad(cache, client, true, 1, &box, f);
            failSame = failSame && a.result == 0 && SameLoad(a, b);
            const LoadSeen c = OneLoad(cache, newer, false, 1, &box, f), d = OneLoad(cache, newer, true, 1, &box, f);
            failSame = failSame && c.result == 0 && d.result == 0 && c.flags == d.flags && c.fileSize == d.fileSize &&
                       c.data == d.data && !d.started;
            freed = freed && a.freed && b.freed && c.freed && d.freed;
        }
        Check(failSame, "an allocation or a read object refused gives 0 through the natives as through Wow.exe, the size the file's");
        Check(freed, "every load above freed by the destructor, its side and buffers with it");
    }

    /// Where the natives part from Wow.exe: a chunked file read whole, its MD20 block 16-aligned, or refused.
    void ChunkedLoads(CM2Cache* cache, const std::vector<uint8_t>& newer)
    {
        std::vector<uint8_t> block, tail;
        SplitMadeUp(newer, block, tail);
        const uint32_t blockSize = static_cast<uint32_t>(block.size());

        const LoadSeen a = OneLoad(cache, newer, false, 0, nullptr), n = OneLoad(cache, newer, true, 0, nullptr);
        const std::vector<uint8_t> rest(newer.begin() + 8, newer.end());
        Check(a.result == 1 && a.fileSize == newer.size() && a.object.m_size == newer.size(),
              "Wow.exe reads a chunked file as a client one (it fails its parse later)");
        Check(n.result == 1 && n.data && n.aligned && n.fileSize == blockSize && n.object.m_size == newer.size() - 8 &&
                  n.bufferIsData && n.objectOnFile && n.argIsShared && n.object.m_isRead == 0 && n.object.m_isProcessed == 0 &&
                  n.object.m_userPostloadCallback == a.object.m_userPostloadCallback &&
                  n.object.m_userPostUnloadCallback == a.object.m_userPostUnloadCallback && n.read == rest &&
                  n.largest == newer.size() + 8 && n.kept == 1 && n.sides == 1 && n.freed,
              "a chunked file read whole after its first 8 bytes onto its 16-aligned MD20 block, its size the block's, its side added");

        // An MD21 chunk that fills the file to its end: taken.
        const std::vector<uint8_t> whole = Chunked(block, {});
        const LoadSeen w = OneLoad(cache, whole, true, 0, nullptr);
        Check(w.result == 1 && w.fileSize == blockSize && w.freed, "an MD21 chunk ending with its file is taken");

        // An MD21 chunk under 0x130 bytes, or past its file: 0, nothing allocated, logged (Wow.exe: 1).
        bool refused = true;
        for (const uint32_t declared : {0x12Fu, blockSize + 1, 0xFFFFFFFFu})
        {
            const std::vector<uint8_t> bytes = Chunked(block, {}, {}, &declared);
            const LoadSeen c = OneLoad(cache, bytes, false, 0, nullptr), r = OneLoad(cache, bytes, true, 0, nullptr);
            refused = refused && c.result == 1 && r.result == 0 && !r.data && !r.started && r.largest == 0 && r.kept == 0 &&
                      r.sides == 0 && r.fileSize == bytes.size() && r.freed;
        }
        Check(refused, "an MD21 chunk under 0x130 bytes or past its file refused: 0, nothing allocated, no side (Wow.exe 1)");

        // The table of newer models full: the buffer given back, 0, logged (Wow.exe: 1).
        const uint32_t before = wxl_modern_m2::bind::ModelCount();
        constexpr uint32_t kMost = 1u << 16;
        std::vector<uint8_t> keys(16 * static_cast<size_t>(kMost));
        uint32_t added = 0;
        while (added < kMost && wxl_modern_m2::bind::AddModel(keys.data() + 16 * static_cast<size_t>(added), nullptr, 0))
            ++added;
        const bool full = added < kMost;
        const LoadSeen c = OneLoad(cache, newer, false, 0, nullptr), r = OneLoad(cache, newer, true, 0, nullptr);
        for (uint32_t i = 0; i < added; ++i)
            wxl_modern_m2::bind::RemoveModel(keys.data() + 16 * static_cast<size_t>(i));
        Check(full && c.result == 1 && r.result == 0 && !r.data && !r.started && r.largest == newer.size() + 8 && r.kept == 0 &&
                  r.sides == 0 && r.freed && wxl_modern_m2::bind::ModelCount() == before,
              "the newer models' table full: the chunked file refused, its buffer given back (Wow.exe 1)");
    }

    /// One parse refused with `setting` off: 0 on both sides, the native's block left as offsets, no file opened,
    /// nothing kept. The setting is given back as it was.
    bool RefusedParse(CM2Cache* cache, const std::vector<uint8_t>& bytes, bool& setting, const char* name)
    {
        const int64_t live = g_liveA16;
        const uint32_t sides = wxl_modern_m2::bind::ModelCount();
        Model a(cache, bytes, name);
        const bool clientRefused = a.loaded == 1 && a.parsed == 0;
        a.Destroy();
        const bool was = setting;
        setting = false;
        g_opened.clear();
        Lay(kLoadGroup, true);
        bool refused = false;
        {
            Model m(cache, bytes, name);
            const uint8_t* block = reinterpret_cast<const uint8_t*>(m.shared->m_data);
            uint32_t textures = 0;
            if (block)
                std::memcpy(&textures, block + 0x54, 4);
            refused = m.loaded == 1 && m.parsed == 0 && !(m.shared->m_flags & 1) && textures == 0x140 && g_opened.empty();
            m.Destroy();
        }
        Lay(kLoadGroup, false);
        setting = was;
        return clientRefused && refused && g_liveA16 == live && wxl_modern_m2::bind::ModelCount() == sides;
    }

    void RefusedParses(CM2Cache* cache, const std::vector<uint8_t>& newer)
    {
        namespace bind = wxl_modern_m2::bind;
        std::vector<uint8_t> block, tail;
        SplitMadeUp(newer, block, tail);
        auto put = [](std::vector<uint8_t>& b, size_t at, uint32_t v) { std::memcpy(b.data() + at, &v, 4); };

        // A camera, the record readers not in.
        std::vector<uint8_t> camera = block;
        put(camera, 0x110, 1), put(camera, 0x114, 0x200);
        Check(RefusedParse(cache, Chunked(camera, tail), bind::g_switches.records, "made\\camera.m2"),
              "a newer model with a camera refused while the record readers are not in (Records), 0 as Wow.exe");

        // A skeleton file (SKID), Skeletons off: refused before it is opened.
        Check(RefusedParse(cache, Chunked(block, tail, {{"SKID", {0x09, 0x03, 0, 0}}}), bind::g_switches.skeletons, "made\\skid.m2"),
              "a newer model of a skeleton file refused with Skeletons off, the file not opened, 0 as Wow.exe");

        // A streamed sequence (flag 0x20 clear), StreamedSequences off.
        std::vector<uint8_t> streamed = block;
        const uint32_t at = static_cast<uint32_t>(streamed.size());
        streamed.resize(at + 0x40, 0);
        put(streamed, 0x1C, 1), put(streamed, 0x20, at);
        Check(RefusedParse(cache, Chunked(streamed, tail), bind::g_switches.streamedSequences, "made\\streamed.m2"),
              "a newer model of a streamed sequence refused with StreamedSequences off, 0 as Wow.exe");
    }

    /// The load's edges and the parse's refusals, the natives beside Wow.exe.
    void LoadEdges(CM2Cache* cache)
    {
        const auto client = MadeUp(false).first;
        const auto newer = MadeUp(true).first;
        SameLoads(cache, client, newer);
        ChunkedLoads(cache, newer);
        RefusedParses(cache, newer);
    }
