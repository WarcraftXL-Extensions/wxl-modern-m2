// SPDX-License-Identifier: GPL-3.0-or-later
// The native stock test's newer camera reader: M2Init_NewerCameras on a newer block (records of 0x74 bytes, tracks at
// 0x0C, 0x2C, 0x4C and the field of view at 0x60) beside Wow.exe's M2Init<M2Camera> on the client's layout of the same
// cameras (0x64 bytes, tracks at 0x10, 0x30, 0x50), the sequences and track data at the same offsets in both blocks.
// The field of view track, laid out as the roll with its own data, is held to what Wow.exe makes of that data read as
// a roll (a second client block whose roll tracks are the field of view's).

#pragma once

    // ---- M2Init_NewerCameras beside M2Init<M2Camera> ----

    constexpr uint32_t kClientCameraStride = 0x64, kNewerCameraStride = 0x74, kCameraTrackSize = 0x14;
    constexpr uint32_t kClientCameraTracks[] = {0x10, 0x30, 0x50};       ///< positions, target, roll
    constexpr uint32_t kNewerCameraTracks[] = {0x0C, 0x2C, 0x4C, 0x60}; ///< positions, target, roll, field of view
    constexpr uint8_t kCameraFill = 0x5A;                                ///< every record byte outside the tracks
    constexpr uint32_t kVectorKey = 36, kFloatKey = 12;                  ///< a spline key of a C3Vector, of a float

    /// One camera's tracks as its file lays them (offsets from the block's start).
    struct CameraTracks
    {
        M2Track_M2SplineKey_C3Vector position{}, target{};
        M2Track_M2SplineKey_float roll{}, fov{};
    };

    /// The records' three layouts: the client's (Wow.exe reads), the client's with the field of view's track as its roll
    /// (Wow.exe's reference for that track), the newer one (ours reads).
    enum class CameraLayout
    {
        Client,
        ClientFov,
        Newer,
    };

    /// The sequences and track data of a case's cameras, then their records laid at any layout, last in the block.
    struct CameraBlock
    {
        FileBlock file;
        std::vector<CameraTracks> cameras;
        uint32_t fovFrom = 0, fovTo = 0; ///< where the field of view tracks' data lie (laid by Finish)

        /// A camera whose tracks follow `loop` over `sequences` sequences, two keys each.
        CameraTracks& Add(uint16_t loop, uint32_t sequences)
        {
            CameraTracks& c = cameras.emplace_back();
            file.Track(c.position, loop, sequences, 2, kVectorKey);
            file.Track(c.target, loop, sequences, 2, kVectorKey);
            file.Track(c.roll, loop, sequences, 2, kFloatKey);
            return c;
        }
        /// Each field of view track laid out as its roll (loop, arrays of times and of keys), its own data, last.
        void Finish()
        {
            fovFrom = static_cast<uint32_t>(file.bytes.size());
            for (CameraTracks& c : cameras)
                file.Track(c.fov, c.roll.m_loopIndex, c.roll.m_sequenceTimes.m_count, 2, kFloatKey, c.roll.m_sequenceKeys.m_count);
            fovTo = static_cast<uint32_t>(file.bytes.size());
        }
        /// The block with its records at `layout`; the header names them.
        FileBlock Laid(CameraLayout layout) const
        {
            FileBlock f = file;
            const bool newer = layout == CameraLayout::Newer;
            const uint32_t stride = newer ? kNewerCameraStride : kClientCameraStride;
            const auto count = static_cast<uint32_t>(cameras.size());
            const uint32_t at = f.Put(nullptr, stride * count);
            std::memset(f.bytes.data() + at, kCameraFill, stride * count);
            for (uint32_t i = 0; i < count; ++i)
            {
                const CameraTracks& c = cameras[i];
                const uint32_t* tracks = newer ? kNewerCameraTracks : kClientCameraTracks;
                const uint32_t record = at + stride * i;
                f.Set(record + tracks[0], c.position);
                f.Set(record + tracks[1], c.target);
                f.Set(record + tracks[2], layout == CameraLayout::ClientFov ? c.fov : c.roll);
                if (newer)
                    f.Set(record + tracks[3], c.fov);
            }
            f.Set(offsetof(M2Data, m_cameras), M2Array_unsignedint{count, at});
            return f;
        }
    };

    struct CameraRun
    {
        int32_t result = -1;
        std::vector<uint8_t> bytes;
    };

    using CameraInitFn = int32_t(__cdecl*)(uint8_t*, uint32_t, const M2Data&, M2Array_M2Camera&);

    /// One parse of `file` laid at `at` (its sequences and loops made addresses first): Wow.exe's reader, or ours. A
    /// streamed sequence's parse (`sequence` set) follows a full parse by the same reader (Wow.exe's cannot read the
    /// newer layout; ours is held to it by the full parses).
    CameraRun ParseCameras(const FileBlock& file, uint8_t* at, uint32_t size, bool native, uint32_t sequence = kFullParse,
                           uint8_t* sequenceData = nullptr)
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
        const CameraInitFn init = native ? &wxl_modern_m2::native::M2Init_NewerCameras : reinterpret_cast<CameraInitFn>(off::M2Init_M2Camera);
        if (sequence != kFullParse)
        {
            init(at, size, header, header.m_cameras);
            index = sequence;
            data = sequenceData;
        }
        CameraRun run;
        run.result = init(at, size, header, header.m_cameras);
        run.bytes.assign(at, at + file.bytes.size());
        index = indexWas;
        data = dataWas;
        return run;
    }

    /// What differs between ours on the newer block and Wow.exe on the client's (`client`, and `fov` for the field of
    /// view's data and track): empty when the result, every byte before the records, each track's 0x14 bytes and the
    /// records' other bytes (as the file has them) agree.
    std::string CameraDifference(const CameraBlock& b, const CameraRun& client, const CameraRun& fov, const CameraRun& newer)
    {
        if (newer.result != client.result || fov.result != client.result)
            return "results " + std::to_string(client.result) + " " + std::to_string(fov.result) + " " + std::to_string(newer.result);
        const uint32_t records = (static_cast<uint32_t>(b.file.bytes.size()) + 15) & ~15u; // where Laid puts them
        for (uint32_t i = 0; i < records && i < newer.bytes.size(); ++i)
        {
            const uint8_t expected = i >= b.fovFrom && i < b.fovTo ? fov.bytes[i] : client.bytes[i];
            if (newer.bytes[i] != expected)
                return "byte " + std::to_string(i) + " before the records";
        }
        for (uint32_t c = 0; c < b.cameras.size(); ++c)
        {
            const uint8_t* ours = newer.bytes.data() + records + kNewerCameraStride * c;
            const uint8_t* theirs = client.bytes.data() + records + kClientCameraStride * c;
            const uint8_t* theirsFov = fov.bytes.data() + records + kClientCameraStride * c;
            for (uint32_t t = 0; t < 4; ++t)
            {
                const uint8_t* expected = t < 3 ? theirs + kClientCameraTracks[t] : theirsFov + kClientCameraTracks[2];
                if (std::memcmp(ours + kNewerCameraTracks[t], expected, kCameraTrackSize) != 0)
                    return "camera " + std::to_string(c) + " track " + std::to_string(t);
            }
            for (uint32_t at = 0; at < kNewerCameraStride; ++at)
            {
                const bool inTrack = std::any_of(std::begin(kNewerCameraTracks), std::end(kNewerCameraTracks),
                                                 [&](uint32_t t) { return at >= t && at < t + kCameraTrackSize; });
                if (!inTrack && ours[at] != kCameraFill)
                    return "camera " + std::to_string(c) + " byte " + std::to_string(at) + " outside its tracks";
            }
        }
        return {};
    }

    void NewerCameraTests()
    {
        Arena buffer(0x8000);
        uint8_t* at = buffer.Base();
        uint8_t sequenceData[64] = {};
        int same = 0, cases = 0;
        // `change` edits each laid block alike (its header), `sizeChange` the size the readers are given.
        auto run = [&](const CameraBlock& b, int32_t expected, const std::string& what, int32_t sizeChange, uint32_t sequence,
                       const auto& change) {
            FileBlock client = b.Laid(CameraLayout::Client), fov = b.Laid(CameraLayout::ClientFov), newer = b.Laid(CameraLayout::Newer);
            change(client), change(fov), change(newer);
            auto sizeOf = [&](const FileBlock& f) { return static_cast<uint32_t>(static_cast<int64_t>(f.bytes.size()) + sizeChange); };
            const CameraRun w = ParseCameras(client, at, sizeOf(client), false, sequence, sequenceData);
            const CameraRun wf = ParseCameras(fov, at, sizeOf(fov), false, sequence, sequenceData);
            const CameraRun n = ParseCameras(newer, at, sizeOf(newer), true, sequence, sequenceData);
            const std::string why = CameraDifference(b, w, wf, n);
            ++cases;
            same += why.empty() && n.result == expected;
            if (!why.empty() || n.result != expected)
                std::printf("  camera parse %s: Wow.exe %d, native %d (expected %d): %s\n", what.c_str(), w.result, n.result, expected,
                            why.empty() ? "same" : why.c_str());
        };
        auto alike = [&](const CameraBlock& b, int32_t expected, const std::string& what, int32_t sizeChange = 0,
                         uint32_t sequence = kFullParse) { run(b, expected, what, sizeChange, sequence, [](FileBlock&) {}); };

        CameraBlock none;
        none.file.Sequences({0x20});
        none.Finish();
        alike(none, 1, "no record");

        CameraBlock one;
        one.file.Sequences({0x20});
        one.Add(0xFFFF, 1);
        one.Finish();
        alike(one, 1, "one record, one sequence of keys in the file");

        CameraBlock three; // tracks of 0, 1 and 2 of the model's sequences, the second without keys in the file
        three.file.Sequences({0x20, 0x00});
        three.Add(0xFFFF, 0), three.Add(0xFFFF, 1), three.Add(0xFFFF, 2);
        three.Finish();
        alike(three, 1, "three records of the model's sequences");

        CameraBlock fewerKeys; // two arrays of times, one of keys (the target's, and the roll's and so the field of view's)
        fewerKeys.file.Sequences({0x20, 0x20});
        {
            CameraTracks& c = fewerKeys.Add(0xFFFF, 2);
            fewerKeys.file.Track(c.target, 0xFFFF, 2, 2, kVectorKey, 1);
            fewerKeys.file.Track(c.roll, 0xFFFF, 2, 2, kFloatKey, 1);
        }
        fewerKeys.Finish();
        alike(fewerKeys, 1, "fewer arrays of keys than of times");

        CameraBlock global;
        global.file.Sequences({0x20});
        global.Add(0, 1), global.Add(0, 1), global.Add(0, 1);
        global.Finish();
        alike(global, 1, "global sequences' tracks");

        // The middle record's target times out of the block: the client's global sequence reader takes it (it does not
        // bound the inner arrays), so the parse succeeds as Wow.exe's does.
        CameraBlock outside = global;
        outside.file.Set(outside.cameras[1].target.m_sequenceTimes.m_offset + 4, static_cast<uint32_t>(outside.file.bytes.size() + 0x100));
        alike(outside, 1, "a global sequence's times out of the block, middle record");

        // The array at the block's end, of 0 then 1 record, then past it.
        const struct
        {
            uint32_t count, past;
            int32_t result;
            const char* what;
        } ends[] = {{0, 0, 1, "no record at the block's end"}, {1, 0, 0, "one record at the block's end"},
                    {0, 4, 0, "records past the block's end"}};
        for (const auto& e : ends)
            run(none, e.result, e.what, 0, kFullParse, [&](FileBlock& f) {
                f.Set(offsetof(M2Data, m_cameras), M2Array_unsignedint{e.count, static_cast<uint32_t>(f.bytes.size()) + e.past});
            });
        alike(one, 0, "records ending a byte past the block", -1);

        // Streamed sequences: k below and past the counts of times and keys.
        CameraBlock streamed;
        streamed.file.Sequences({0x20, 0x00});
        {
            CameraTracks& c = streamed.Add(0xFFFF, 2);
            streamed.file.Track(c.target, 0xFFFF, 2, 2, kVectorKey, 1);
        }
        streamed.Add(0xFFFF, 1);
        streamed.Finish();
        for (uint32_t k : {0u, 1u, 2u, 7u})
            alike(streamed, 1, "streamed sequence " + std::to_string(k), 0, k);
        Check(same == cases, "M2Init_NewerCameras at 0x74: Wow.exe's result, tracks and block at 0x64, byte for byte, in every case");

        // More arrays of times than the model has sequences: no flags past them, the extra inner arrays left offsets.
        CameraBlock past;
        past.file.Sequences({0x20});
        past.Add(0xFFFF, 2);
        past.Finish();
        {
            const FileBlock laid = past.Laid(CameraLayout::Newer);
            const CameraRun n = ParseCameras(laid, at, static_cast<uint32_t>(laid.bytes.size()), true);
            const uint32_t base = AddressOf(at), times = past.cameras[0].position.m_sequenceTimes.m_offset;
            uint32_t first, second, firstWas, secondWas; // the inner times arrays' offsets, parsed and as laid
            std::memcpy(&first, n.bytes.data() + times + 4, 4);
            std::memcpy(&second, n.bytes.data() + times + 12, 4);
            std::memcpy(&firstWas, laid.bytes.data() + times + 4, 4);
            std::memcpy(&secondWas, laid.bytes.data() + times + 12, 4);
            Check(n.result == 1 && first == base + firstWas && second == secondWas,
                  "a camera track of more times arrays than sequences: the arrays past the sequences left as offsets");
        }

        // A count whose 32-bit end wraps (0x74 x 0x0F72C235 is 4 modulo 2^32): refused, nothing written (Wow.exe not run).
        {
            FileBlock wraps = none.Laid(CameraLayout::Newer);
            wraps.Set(offsetof(M2Data, m_cameras), M2Array_unsignedint{0x0F72C235u, static_cast<uint32_t>(sizeof(M2Data))});
            const CameraRun w = ParseCameras(wraps, at, static_cast<uint32_t>(wraps.bytes.size()), true);
            std::vector<uint8_t> laid = wraps.bytes;
            reinterpret_cast<M2Data*>(laid.data())->m_sequences.m_offset += AddressOf(at);
            reinterpret_cast<M2Data*>(laid.data())->m_loops.m_offset += AddressOf(at);
            Check(w.result == 0 && w.bytes == laid, "a camera count whose end wraps past 2^32 refused, the block left as it was");
        }

        // The field of view bind::CameraAt reads: the first key of the first sequence whose keys are addresses once
        // parsed (in the file, or a global sequence's), never a streamed sequence's (its keys an offset into its .anim).
        auto fovOf = [&](std::initializer_list<uint32_t> flags, uint16_t loop, uint32_t sequences) {
            CameraBlock b;
            b.file.Sequences(flags);
            b.Add(loop, sequences);
            b.Finish();
            const float keys[] = {0.5f, 1.25f};
            for (uint32_t j = 0; j < sequences; ++j)
            {
                M2Array_unsignedint inner;
                std::memcpy(&inner, b.file.bytes.data() + b.cameras[0].fov.m_sequenceKeys.m_offset + 8 * j, sizeof inner);
                b.file.Set(inner.m_offset, keys[j]);
            }
            const FileBlock laid = b.Laid(CameraLayout::Newer);
            const CameraRun n = ParseCameras(laid, at, static_cast<uint32_t>(laid.bytes.size()), true);
            auto& header = *reinterpret_cast<M2Data*>(at);
            header.m_version = wxl_modern_m2::format::kFirstNewer;
            static CM2Shared shared{};
            M2Camera local{};
            const M2Camera* c = wxl_modern_m2::bind::CameraAt(&shared, &header, 0, local);
            return n.result == 1 ? c->m_fieldOfView : -1.0f;
        };
        Check(fovOf({0x00, 0x20}, 0xFFFF, 2) == 1.25f && fovOf({0x20, 0x20}, 0xFFFF, 2) == 0.5f &&
                  fovOf({0x00}, 0xFFFF, 1) == wxl_modern_m2::bind::kDefaultFov && fovOf({0x00}, 0, 1) == 0.5f,
              "bind::CameraAt: the field of view of the first sequence whose keys lie in the file (sequence 0 streamed: "
              "sequence 1's; none: the default), a global sequence's read as well");
    }
