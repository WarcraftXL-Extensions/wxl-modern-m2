// SPDX-License-Identifier: GPL-3.0-or-later
// A newer model's particle extras (bind/ModelExtras.hpp).

#include "bind/ModelExtras.hpp"

#include "wxl/formats/Chunks.hpp"

#include <cmath>
#include <cstdlib>
#include <cstring>
#include <new>

namespace wxl_modern_m2::bind
{
    namespace
    {
        constexpr uint32_t kCompressedGravity = 0x800000;
        constexpr uint32_t kZSourceTrack = 0xE8;
        constexpr uint32_t kGravityTrack = 0x84;

        uint32_t U32(const void* p)
        {
            uint32_t v;
            std::memcpy(&v, p, 4);
            return v;
        }

        /// Whether sequence j's keys lie in the model (flag 0x20), or j is a global loop's (a track of one).
        bool Embedded(const client::M2Data& data, uint32_t j, uint16_t loop)
        {
            if (loop != 0xFFFF || j >= data.m_sequences.m_count || !data.m_sequences.m_offset)
                return true;
            const auto* sequences = reinterpret_cast<const client::M2Sequence*>(static_cast<uintptr_t>(data.m_sequences.m_offset));
            return (sequences[j].m_flags & 0x20) != 0;
        }

        /// The source height of particle i from EXP2 (count and offset from the chunk, 0x1C records) or EXPT (12).
        bool ZSourceOf(std::span<const uint8_t> file, uint32_t i, float& z)
        {
            using wxl::formats::Tag;
            wxl::formats::Chunk c;
            const wxl::formats::Chunks chunks(file);
            if (chunks.Find(Tag("EXP2", wxl::formats::TagOrder::AsRead), c) && c.data.size() >= 8)
            {
                const uint32_t count = U32(c.data.data()), at = U32(c.data.data() + 4);
                if (i < count && at <= c.data.size() && (c.data.size() - at) / 0x1C > i)
                    return std::memcpy(&z, c.data.data() + at + 0x1C * i, 4), true;
                return false;
            }
            if (chunks.Find(Tag("EXPT", wxl::formats::TagOrder::AsRead), c) && c.data.size() / 12 > i)
                return std::memcpy(&z, c.data.data() + 12 * i, 4), true;
            return false;
        }
    }

    float CompressedGravity(uint32_t raw, bool& sideways)
    {
        const auto x = static_cast<int8_t>(raw & 0xFF), y = static_cast<int8_t>(raw >> 8 & 0xFF);
        const auto zq = static_cast<int16_t>(raw >> 16);
        const float dx = x / 128.0f, dy = y / 128.0f;
        float dz = std::sqrt(std::fmax(0.0f, 1.0f - (dx * dx + dy * dy)));
        float magnitude = zq * 0.04238648f;
        if (magnitude < 0)
            dz = -dz, magnitude = -magnitude;
        sideways = x || y;
        // The client's gravity g pulls along -z: g = -(the vector's z).
        return -(dz * magnitude);
    }

    ModelExtras* BuildExtras(const client::M2Data& data, std::span<const uint8_t> file, uint32_t stride)
    {
        const uint32_t n = data.m_particles.m_count;
        if (!n)
            return nullptr;
        const auto* records = reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(data.m_particles.m_offset));
        // Room: the extras, then per compressed gravity track its inner arrays and decoded keys.
        size_t bytes = sizeof(ModelExtras) + sizeof(ParticleExtra) * n;
        for (uint32_t i = 0; i < n; ++i)
        {
            const uint8_t* rec = records + stride * i;
            if (!(U32(rec + 4) & kCompressedGravity))
                continue;
            const auto& track = *reinterpret_cast<const client::M2Track_float*>(rec + kGravityTrack);
            bytes += 8 * track.m_sequenceKeys.m_count;
            const auto* inner = reinterpret_cast<const uint32_t*>(static_cast<uintptr_t>(track.m_sequenceKeys.m_offset));
            for (uint32_t j = 0; j < track.m_sequenceKeys.m_count; ++j)
                bytes += 4 * inner[2 * j];
        }
        auto* memory = static_cast<uint8_t*>(std::calloc(1, bytes));
        if (!memory)
            return nullptr;
        auto* extras = new (memory) ModelExtras{n, reinterpret_cast<ParticleExtra*>(memory + sizeof(ModelExtras)),
                                                static_cast<uint32_t>(bytes)};
        uint8_t* cursor = memory + sizeof(ModelExtras) + sizeof(ParticleExtra) * n;
        for (uint32_t i = 0; i < n; ++i)
        {
            ParticleExtra& e = *new (&extras->particle[i]) ParticleExtra{};
            const uint8_t* rec = records + stride * i;
            e.hasZSource = ZSourceOf(file, i, e.zSource);
            if (!(U32(rec + 4) & kCompressedGravity))
                continue;
            // The record's timing as it is; its keys read as the client's gravity, into arrays of their own.
            const auto& track = *reinterpret_cast<const client::M2Track_float*>(rec + kGravityTrack);
            e.compressedGravity = true;
            std::memcpy(&e.gravity, &track, sizeof track);
            auto* outer = reinterpret_cast<uint32_t*>(cursor);
            cursor += 8 * track.m_sequenceKeys.m_count;
            e.gravity.m_sequenceKeys.m_offset = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(outer));
            const auto* inner = reinterpret_cast<const uint32_t*>(static_cast<uintptr_t>(track.m_sequenceKeys.m_offset));
            for (uint32_t j = 0; j < track.m_sequenceKeys.m_count; ++j)
            {
                const uint32_t keys = inner[2 * j];
                auto* values = reinterpret_cast<float*>(cursor);
                cursor += 4 * keys;
                // A streamed sequence's keys lie in its own file (the array still its offset there): room kept, no key
                // until it is read (FillStreamedGravity).
                if (!Embedded(data, j, track.m_loopIndex))
                {
                    outer[2 * j] = 0;
                    outer[2 * j + 1] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(values));
                    continue;
                }
                const auto* raw = reinterpret_cast<const uint32_t*>(static_cast<uintptr_t>(inner[2 * j + 1]));
                for (uint32_t k = 0; k < keys && raw; ++k)
                {
                    bool sideways = false;
                    values[k] = CompressedGravity(raw[k], sideways);
                    e.sidewaysGravity = e.sidewaysGravity || sideways;
                }
                outer[2 * j] = keys;
                outer[2 * j + 1] = keys && raw ? static_cast<uint32_t>(reinterpret_cast<uintptr_t>(values)) : 0;
            }
        }
        return extras;
    }

    void FillStreamedGravity(ModelExtras* extras, const client::M2Data& data, uint32_t stride, uint32_t sequence)
    {
        if (!extras)
            return;
        const auto* records = reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(data.m_particles.m_offset));
        for (uint32_t i = 0; i < extras->particles && i < data.m_particles.m_count; ++i)
        {
            ParticleExtra& e = extras->particle[i];
            if (!e.compressedGravity)
                continue;
            const auto& track = *reinterpret_cast<const client::M2Track_float*>(records + stride * i + kGravityTrack);
            if (sequence >= track.m_sequenceKeys.m_count || sequence >= e.gravity.m_sequenceKeys.m_count)
                continue;
            const auto* inner = reinterpret_cast<const uint32_t*>(static_cast<uintptr_t>(track.m_sequenceKeys.m_offset));
            auto* outer = reinterpret_cast<uint32_t*>(static_cast<uintptr_t>(e.gravity.m_sequenceKeys.m_offset));
            const uint32_t keys = inner[2 * sequence];
            const auto* raw = reinterpret_cast<const uint32_t*>(static_cast<uintptr_t>(inner[2 * sequence + 1]));
            auto* values = reinterpret_cast<float*>(static_cast<uintptr_t>(outer[2 * sequence + 1]));
            if (!keys || !raw || !values || outer[2 * sequence])
                continue;
            for (uint32_t k = 0; k < keys; ++k)
            {
                bool sideways = false;
                values[k] = CompressedGravity(raw[k], sideways);
                e.sidewaysGravity = e.sidewaysGravity || sideways;
            }
            outer[2 * sequence] = keys; // the count last: a reader sees no key, or all of them
        }
    }

    void FreeExtras(ModelExtras* extras) { std::free(extras); }
}
