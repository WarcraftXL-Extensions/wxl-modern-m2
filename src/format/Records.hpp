// SPDX-License-Identifier: GPL-3.0-or-later
// A newer model's header arrays read at the layout its file gives them: the block an array belongs to, the particles at
// their stride.

#pragma once

#include "format/Newer.hpp"
#include "client/Types.hpp"

#include <cstddef>
#include <cstdint>

namespace wxl_modern_m2::format
{
    /// The block a header array belongs to (the arrays are members of the MD20 header).
    template <class Array>
    const client::M2Data& BlockOf(const Array* array, size_t member)
    {
        return *reinterpret_cast<const client::M2Data*>(reinterpret_cast<const uint8_t*>(array) - member);
    }

    /// A model's particle stride: a newer block's 0x1EC, the client's own 0x1DC.
    inline uint32_t ParticleStrideOf(const client::M2Array_M2Particle* particles)
    {
        const client::M2Data& data = BlockOf(particles, offsetof(client::M2Data, m_particles));
        return data.m_version >= kFirstNewer ? kParticleStride : static_cast<uint32_t>(sizeof(client::M2Particle));
    }

    /// Particle i of a header's particles, at the model's stride.
    inline client::M2Particle& ParticleAt(client::M2Array_M2Particle* particles, uint32_t i)
    {
        auto* first = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(particles->m_offset));
        return *reinterpret_cast<client::M2Particle*>(first + static_cast<size_t>(ParticleStrideOf(particles)) * i);
    }
}
