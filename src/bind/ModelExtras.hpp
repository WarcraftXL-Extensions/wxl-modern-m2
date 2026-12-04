// SPDX-License-Identifier: GPL-3.0-or-later
// What a newer model's particles read beside their records: the source height its EXP2 (or EXPT) chunk gives, and
// its compressed gravity keys read as the client's gravity (the vertical component the emitter takes).

#pragma once

#include "client/Types.hpp"

#include <cstdint>
#include <span>

namespace wxl_modern_m2::bind
{
    /// One particle's extras.
    struct ParticleExtra
    {
        float zSource = 0.0f;
        bool hasZSource = false;          ///< EXP2/EXPT gives the source height (the record's track is the old one)
        bool compressedGravity = false;   ///< flag 0x800000: `gravity` holds the keys read as the client's gravity
        bool sidewaysGravity = false;     ///< some key pulls sideways (dropped: the client's emitter has no such axis)
        client::M2Track_float gravity{};     ///< the record's timing, the keys' vertical gravity
    };

    /// A model's extras: one per particle, then the gravity keys they point to.
    struct ModelExtras
    {
        uint32_t particles = 0;
        ParticleExtra* particle = nullptr;
        uint32_t bytes = 0;               ///< what the extras take, for the memory budget
    };

    /// The client's gravity of one compressed key (int8 x, int8 y, int16 z): the vector's downward pull, and whether
    /// it has a sideways part.
    float CompressedGravity(uint32_t raw, bool& sideways);

    /// Builds a parsed newer model's extras (its particles' records at their stride, `file` its chunks), or null
    /// when its particles need none. One allocation, freed by FreeExtras.
    ModelExtras* BuildExtras(const client::M2Data& data, std::span<const uint8_t> file, uint32_t stride);

    /// A streamed sequence's compressed gravity keys, once its file is parsed: read as the client's gravity into the
    /// room BuildExtras kept for them.
    void FillStreamedGravity(ModelExtras* extras, const client::M2Data& data, uint32_t stride, uint32_t sequence);

    void FreeExtras(ModelExtras* extras);
}
