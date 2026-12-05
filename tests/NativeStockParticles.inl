// SPDX-License-Identifier: GPL-3.0-or-later
// The native stock test's particle record readers, on invented models: M2Init_StridedParticles at the client's stride
// beside Wow.exe's M2Init<M2Particle>, CM2Model::ReplaceParticleColor and CM2Model::ReplaceTexture through Wow.exe's
// entry points, native laid over and taken off (the same calls, memory and deferred calls); then what a newer
// model's records give the natives alone.

#pragma once

    // ---- shared by the particle tests ----

    std::vector<std::string> g_partCalls; // what the recorders saw, one line a call

    template <class... A>
    void Note(const char* format, A... args)
    {
        char line[320];
        std::snprintf(line, sizeof line, format, args...);
        g_partCalls.emplace_back(line);
    }

    uint32_t Bits(float f)
    {
        uint32_t u;
        std::memcpy(&u, &f, 4);
        return u;
    }
    uint32_t Bits(const CImVector& c)
    {
        uint32_t u;
        std::memcpy(&u, &c, 4);
        return u;
    }
    uint32_t AddressOf(const void* p) { return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(p)); }

    struct ArenaFree
    {
        void operator()(uint8_t* p) const { ::operator delete[](p, std::align_val_t{16}); }
    };

    /// Memory laid out by hand, zeroed and 16-aligned, that never moves: a run is undone by restoring it whole.
    struct Arena
    {
        explicit Arena(uint32_t n) : bytes(static_cast<uint8_t*>(::operator new[](n, std::align_val_t{16}))), size(n)
        {
            std::memset(bytes.get(), 0, n);
        }
        std::unique_ptr<uint8_t[], ArenaFree> bytes;
        uint32_t size, used = 0;

        uint8_t* Base() const { return bytes.get(); }
        bool Holds(const void* p) const { return p >= Base() && p < Base() + size; }
        template <class T>
        T* New(uint32_t n = 1)
        {
            const uint32_t at = (used + 15) & ~15u;
            used = at + static_cast<uint32_t>(sizeof(T)) * n;
            if (used > size)
            {
                std::printf("FAIL the particle tests' arena is too small\n");
                std::abort();
            }
            return reinterpret_cast<T*>(Base() + at);
        }
        std::vector<uint8_t> Save() const { return {Base(), Base() + size}; }
        void Restore(const std::vector<uint8_t>& saved) { std::memcpy(Base(), saved.data(), size); }
    };

    constexpr uint32_t kClientStride = 0x1DC, kNewerStride = 0x1EC;
    void* g_emitterTable[16] = {}; // the invented emitters' virtual table (the setters' recorders in 6 to 10)

    /// An invented, initialized model of `particles` records at `stride` (a version 264 block, 272 at the newer stride),
    /// its shared model, instance states and emitters, all in one arena.
    struct Invented
    {
        Arena arena{0x20000};
        uint32_t stride;
        M2Data* data;
        CM2Shared* shared;
        CM2Model* model;
        CM2Model* children = nullptr; // the models its emitters carry (the placement tests')

        Invented(uint32_t particles, uint32_t recordStride) : stride(recordStride)
        {
            data = arena.New<M2Data>();
            data->m_magic = 0x3032444D;
            data->m_version = stride == kNewerStride ? 272 : 264;
            data->m_particles.m_count = particles;
            data->m_particles.m_offset = AddressOf(arena.New<uint8_t>(kNewerStride * particles + 16)); // the same arena at either stride
            shared = arena.New<CM2Shared>();
            shared->m_data = data;
            std::snprintf(shared->m_fileName, sizeof shared->m_fileName, "invented\\particles.m2");
            model = arena.New<CM2Model>();
            model->m_fFlags = 1;
            model->m_shared = shared;
            model->m_scene = arena.New<CM2Scene>();
            model->m_scene->m_time = 4321;
            model->m_modelCallTail = &model->m_modelCallList;
            model->m_particles = arena.New<M2ModelParticle>(particles + 1);
            model->m_particleEmitters = arena.New<CParticleEmitter2*>(particles + 1);
            for (uint32_t i = 0; i < particles; ++i)
            {
                CParticleEmitter2* e = arena.New<CParticleEmitter2>();
                e->vftable = g_emitterTable;
                model->m_particleEmitters[i] = e;
            }
        }
        M2Particle& Record(uint32_t i) const
        {
            return *reinterpret_cast<M2Particle*>(static_cast<uintptr_t>(data->m_particles.m_offset) + stride * i);
        }
        /// A record's track of `sequences` sequences of `keys` keys each, its arrays addresses (as parsed).
        template <class Track>
        void Keys(Track& t, uint32_t sequences, uint32_t keys)
        {
            t.m_loopIndex = 0xFFFF;
            auto* times = arena.New<M2Array_unsignedint>(sequences + 1);
            auto* values = arena.New<M2Array_unsignedint>(sequences + 1);
            for (uint32_t j = 0; j < sequences; ++j)
            {
                times[j] = {keys, keys ? AddressOf(arena.New<uint32_t>(keys)) : 0};
                values[j] = {keys, keys ? AddressOf(arena.New<uint32_t>(keys)) : 0};
            }
            t.m_sequenceTimes.m_count = t.m_sequenceKeys.m_count = sequences;
            t.m_sequenceTimes.m_offset = sequences ? AddressOf(times) : 0;
            t.m_sequenceKeys.m_offset = sequences ? AddressOf(values) : 0;
        }
        /// The model made a loading one, with `queued` deferred calls already in its list.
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
        /// A newer model's side (bind::Newer), with `extras` for its particles.
        void Side(wxl_modern_m2::bind::ModelExtras* extras = nullptr)
        {
            wxl_modern_m2::bind::AddModel(shared, nullptr, 0);
            wxl_modern_m2::bind::FindModel(shared)->extras = extras;
        }
        ~Invented()
        {
            wxl_modern_m2::bind::ModelExtras* extras = nullptr;
            wxl_modern_m2::bind::RemoveModel(shared, &extras);
        }
    };

    /// A loading model's deferred calls: each one's type, time and first `args` arguments, then whether the tail is the
    /// last link. The calls the run allocated are freed and the list left empty.
    std::vector<std::string> TakeQueue(const Invented& m, uint32_t args)
    {
        std::vector<std::string> out;
        CM2ModelCall** link = &m.model->m_modelCallList;
        for (CM2ModelCall* call = *link; call; call = *link)
        {
            std::string line = "call " + std::to_string(call->m_type) + " at " + std::to_string(call->m_time);
            for (uint32_t a = 0; a < args; ++a)
                line += " " + std::to_string(call->m_args[a]);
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

    /// A call through Wow.exe's entry point: its own function, or `native` laid over it for the call.
    template <class Fn, class... A>
    void Through(uintptr_t at, const void* native, A... args)
    {
        if (native)
            stock::Stub(at, native);
        reinterpret_cast<Fn>(at)(args...);
        if (native)
            stock::Unstub(at);
    }

    // ---- M2Init_StridedParticles beside M2Init<M2Particle> ----

    constexpr uint32_t kFullParse = 0xFFFFFFFF;

    /// A client-layout MD20 block as its file holds it (offsets from its start): sequences, track data, then records.
    struct FileBlock
    {
        std::vector<uint8_t> bytes = std::vector<uint8_t>(sizeof(M2Data), 0);

        uint32_t Put(const void* p, uint32_t n)
        {
            const uint32_t at = (static_cast<uint32_t>(bytes.size()) + 15) & ~15u;
            bytes.resize(at + n, 0);
            if (p)
                std::memcpy(bytes.data() + at, p, n);
            return at;
        }
        template <class T>
        void Set(uint32_t at, const T& v) { std::memcpy(bytes.data() + at, &v, sizeof v); }

        /// The model's sequences, of these flags (and one global sequence).
        void Sequences(std::initializer_list<uint32_t> flags)
        {
            const M2Loop loop{1000};
            Set(offsetof(M2Data, m_loops), M2Array_unsignedint{1, Put(&loop, sizeof loop)});
            std::vector<M2Sequence> s(flags.size());
            uint32_t j = 0;
            for (uint32_t f : flags)
                s[j++].m_flags = f;
            Set(offsetof(M2Data, m_sequences), M2Array_unsignedint{j, j ? Put(s.data(), j * sizeof(M2Sequence)) : 0});
        }
        /// A track of `sequences` arrays of times, `keyArrays` of keys (as many by default), `keys` each.
        template <class AnyTrack>
        void Track(AnyTrack& t, uint16_t loop, uint32_t sequences, uint32_t keys, uint32_t keySize, uint32_t keyArrays = ~0u)
        {
            keyArrays = keyArrays == ~0u ? sequences : keyArrays;
            std::vector<M2Array_unsignedint> times(sequences + 1), values(keyArrays + 1); // one zeroed past the end
            for (uint32_t j = 0; j < sequences; ++j)
                times[j] = {keys, keys ? Put(nullptr, 4 * keys) : 0};
            for (uint32_t j = 0; j < keyArrays; ++j)
                values[j] = {keys, keys ? Put(nullptr, keySize * keys) : 0};
            t.m_loopIndex = loop;
            t.m_sequenceTimes.m_count = sequences;
            t.m_sequenceTimes.m_offset = sequences ? Put(times.data(), 8 * (sequences + 1)) : 0;
            t.m_sequenceKeys.m_count = keyArrays;
            t.m_sequenceKeys.m_offset = keyArrays ? Put(values.data(), 8 * (keyArrays + 1)) : 0;
        }
        template <class Part>
        void PartTrack(Part& t, uint32_t valueSize)
        {
            t.m_times = {2, Put(nullptr, 4)};
            t.m_values = {2, Put(nullptr, 2 * valueSize)};
        }
        /// A record with every array set: tracks of `sequences` sequences (loop index `loop`), two keys each.
        M2Particle Record(uint16_t loop, uint32_t sequences)
        {
            M2Particle p{};
            p.m_geometryMdl = {5, Put("a.m2", 5)};
            for (M2Track_float* t : {&p.m_speedTrack, &p.m_variationTrack, &p.m_latitudeTrack, &p.m_longitudeTrack, &p.m_gravityTrack,
                                     &p.m_lifeTrack, &p.m_emissionRateTrack, &p.m_widthTrack, &p.m_lengthTrack, &p.m_zsourceTrack})
                Track(*t, loop, sequences, 2, 4);
            PartTrack(p.m_colorTrack, 12);
            PartTrack(p.m_alphaTrack, 2);
            PartTrack(p.m_scaleTrack, 8);
            PartTrack(p.m_headCellTrack, 2);
            PartTrack(p.m_tailCellTrack, 2);
            p.m_spline = {2, Put(nullptr, 24)};
            Track(p.m_visibilityTrack, loop, sequences, 2, 1);
            return p;
        }
        /// The records, last in the block, at `stride` (a newer record's 16 bytes past the client's filled with 0xA5).
        void Records(const std::vector<M2Particle>& records, uint32_t stride = kClientStride)
        {
            const auto count = static_cast<uint32_t>(records.size());
            const uint32_t at = Put(nullptr, stride * count);
            for (uint32_t i = 0; i < count; ++i)
            {
                Set(at + stride * i, records[i]);
                std::memset(bytes.data() + at + stride * i + kClientStride, 0xA5, stride - kClientStride);
            }
            Set(offsetof(M2Data, m_particles), M2Array_unsignedint{count, at});
        }
    };

    struct InitRun
    {
        int32_t result = -1;
        std::vector<uint8_t> bytes;
        bool operator==(const InitRun&) const = default;
    };

    using StockInitFn = int32_t(__cdecl*)(uint8_t*, uint32_t, const M2Data&, M2Array_M2Particle&);

    /// One parse of `file` laid at `at` (the sequences made an address first): Wow.exe's reader, or ours at `stride`.
    /// A streamed sequence's parse (`sequence` set) follows a full parse by Wow.exe's reader, the same for both.
    InitRun ParseParticles(const FileBlock& file, uint8_t* at, uint32_t size, bool native, uint32_t stride = kClientStride,
                           uint32_t sequence = kFullParse, uint8_t* sequenceData = nullptr)
    {
        auto& index = *reinterpret_cast<uint32_t*>(off::s_sequenceIndex);
        auto& data = *reinterpret_cast<uint8_t**>(off::s_sequenceData);
        const uint32_t indexWas = index;
        uint8_t* const dataWas = data;
        std::memcpy(at, file.bytes.data(), file.bytes.size());
        auto& header = *reinterpret_cast<M2Data*>(at);
        if (header.m_sequences.m_count)
            header.m_sequences.m_offset += AddressOf(at);
        if (header.m_loops.m_count)
            header.m_loops.m_offset += AddressOf(at);
        index = kFullParse;
        data = nullptr;
        const auto stockInit = reinterpret_cast<StockInitFn>(off::M2Init_M2Particle);
        if (sequence != kFullParse)
        {
            stockInit(at, size, header, header.m_particles);
            index = sequence;
            data = sequenceData;
        }
        InitRun run;
        run.result = native ? wxl_modern_m2::native::M2Init_StridedParticles(at, size, header, header.m_particles, stride)
                            : stockInit(at, size, header, header.m_particles);
        run.bytes.assign(at, at + file.bytes.size());
        index = indexWas;
        data = dataWas;
        return run;
    }

    void InitTests()
    {
        Arena buffer(0x8000);
        uint8_t* at = buffer.Base();
        uint8_t sequenceData[64] = {};
        int same = 0, cases = 0;
        auto alike = [&](const FileBlock& f, int32_t expected, const char* what, int32_t sizeChange = 0, uint32_t sequence = kFullParse) {
            const auto size = static_cast<uint32_t>(f.bytes.size() + sizeChange);
            const InitRun a = ParseParticles(f, at, size, false, kClientStride, sequence, sequenceData);
            const InitRun b = ParseParticles(f, at, size, true, kClientStride, sequence, sequenceData);
            ++cases;
            same += a == b && a.result == expected;
            if (!(a == b) || a.result != expected)
                std::printf("  particle parse %s: Wow.exe %d, native %d (expected %d), bytes %s\n", what, a.result, b.result, expected,
                            a.bytes == b.bytes ? "same" : "differ");
        };

        FileBlock none;
        none.Sequences({0x20});
        none.Records({});
        alike(none, 1, "no record");

        FileBlock one;
        one.Sequences({0x20});
        one.Records({one.Record(0xFFFF, 1)});
        alike(one, 1, "one record, one sequence of keys in the file");

        FileBlock three; // tracks of 0, 1 and 2 of the model's sequences, the second without keys in the file
        three.Sequences({0x20, 0x00});
        three.Records({three.Record(0xFFFF, 0), three.Record(0xFFFF, 1), three.Record(0xFFFF, 2)});
        alike(three, 1, "three records of the model's sequences");

        FileBlock unflagged;
        unflagged.Sequences({0x00, 0x00});
        unflagged.Records({unflagged.Record(0xFFFF, 2)});
        alike(unflagged, 1, "sequences without keys in the file");

        FileBlock fewerKeys; // two arrays of times, one of keys: the second keys array relocated past the first's end
        fewerKeys.Sequences({0x20, 0x20});
        M2Particle fewer = fewerKeys.Record(0xFFFF, 2);
        fewerKeys.Track(fewer.m_widthTrack, 0xFFFF, 2, 2, 4, 1);
        fewerKeys.Records({fewer});
        alike(fewerKeys, 1, "fewer arrays of keys than of times");

        FileBlock global;
        global.Sequences({0x20});
        global.Records({global.Record(0, 1), global.Record(0, 1), global.Record(0, 1)});
        alike(global, 1, "global sequences' tracks");

        // The middle record's life times out of the block: the state left as Wow.exe leaves it.
        FileBlock outside = global;
        {
            const uint32_t records = *reinterpret_cast<const uint32_t*>(outside.bytes.data() + offsetof(M2Data, m_particles) + 4);
            M2Particle middle;
            std::memcpy(&middle, outside.bytes.data() + records + kClientStride, sizeof middle);
            const uint32_t inner = middle.m_lifeTrack.m_sequenceTimes.m_offset;
            outside.Set(inner + 4, static_cast<uint32_t>(outside.bytes.size() + 0x100));
        }
        alike(outside, 0, "a global sequence's times out of the block, middle record");

        FileBlock atEnd = none;
        atEnd.Set(offsetof(M2Data, m_particles), M2Array_unsignedint{0, static_cast<uint32_t>(atEnd.bytes.size())});
        alike(atEnd, 1, "no record at the block's end");
        atEnd.Set(offsetof(M2Data, m_particles), M2Array_unsignedint{1, static_cast<uint32_t>(atEnd.bytes.size())});
        alike(atEnd, 0, "one record at the block's end");
        atEnd.Set(offsetof(M2Data, m_particles), M2Array_unsignedint{0, static_cast<uint32_t>(atEnd.bytes.size() + 4)});
        alike(atEnd, 0, "records past the block's end");
        alike(one, 0, "records ending a byte past the block", -1);

        // Streamed sequences: k below and past the counts of times and keys (a track of two times arrays, one of keys).
        FileBlock streamed;
        streamed.Sequences({0x20, 0x00});
        M2Particle record = streamed.Record(0xFFFF, 2);
        streamed.Track(record.m_lifeTrack, 0xFFFF, 2, 2, 4, 1);
        streamed.Records({record, streamed.Record(0xFFFF, 1)});
        for (uint32_t k : {0u, 1u, 2u, 7u})
            alike(streamed, 1, ("streamed sequence " + std::to_string(k)).c_str(), 0, k);
        Check(same == cases, "M2Init_StridedParticles at 0x1DC: Wow.exe's result and block, byte for byte, in every case");

        // A newer block: each record relocated at its 0x1EC stride, its 16 bytes past the client's left, nothing but
        // offsets made addresses.
        FileBlock newer;
        newer.Sequences({0x20, 0x00});
        newer.Records({newer.Record(0xFFFF, 2), newer.Record(0xFFFF, 1), newer.Record(0xFFFF, 2)}, kNewerStride);
        const InitRun n = ParseParticles(newer, at, static_cast<uint32_t>(newer.bytes.size()), true, kNewerStride);
        const uint32_t base = AddressOf(at);
        bool onlyOffsets = n.result == 1, strided = true, tails = true;
        for (size_t i = 0; i + 4 <= newer.bytes.size(); i += 4)
        {
            uint32_t was, now;
            std::memcpy(&was, newer.bytes.data() + i, 4);
            std::memcpy(&now, n.bytes.data() + i, 4);
            const bool header = i == offsetof(M2Data, m_sequences) + 4 || i == offsetof(M2Data, m_loops) + 4; // laid as parsed
            onlyOffsets = onlyOffsets && (now == was || now == base + was || header);
        }
        uint32_t records;
        std::memcpy(&records, newer.bytes.data() + offsetof(M2Data, m_particles) + 4, 4);
        for (uint32_t i = 0; i < 3; ++i)
        {
            M2Particle file, parsed;
            std::memcpy(&file, newer.bytes.data() + records + kNewerStride * i, sizeof file);
            std::memcpy(&parsed, n.bytes.data() + records + kNewerStride * i, sizeof parsed);
            strided = strided && parsed.m_speedTrack.m_sequenceTimes.m_offset == base + file.m_speedTrack.m_sequenceTimes.m_offset &&
                      parsed.m_visibilityTrack.m_sequenceKeys.m_offset == base + file.m_visibilityTrack.m_sequenceKeys.m_offset &&
                      parsed.m_geometryMdl.m_offset == base + file.m_geometryMdl.m_offset;
            for (uint32_t b = kClientStride; b < kNewerStride; ++b)
                tails = tails && n.bytes[records + kNewerStride * i + b] == 0xA5;
        }
        Check(onlyOffsets && strided && tails, "a newer block's particles relocated at 0x1EC, their 16 last bytes left, nothing else written");

        // A count whose 32-bit end wraps (0x1DC x 2^30 is 0 modulo 2^32): refused, nothing written (Wow.exe not run).
        FileBlock wraps = none;
        wraps.Set(offsetof(M2Data, m_particles), M2Array_unsignedint{0x40000000u, static_cast<uint32_t>(sizeof(M2Data))});
        const InitRun w = ParseParticles(wraps, at, static_cast<uint32_t>(wraps.bytes.size()), true);
        std::vector<uint8_t> laid = wraps.bytes;
        reinterpret_cast<M2Data*>(laid.data())->m_sequences.m_offset += base;
        reinterpret_cast<M2Data*>(laid.data())->m_loops.m_offset += base;
        Check(w.result == 0 && w.bytes == laid, "a particle count whose end wraps past 2^32 refused, the block left as it was");
    }
