// SPDX-License-Identifier: GPL-3.0-or-later
// What every asset test shares: CHECK counts and prints failures, Fnv1a pins a whole output, ulp distances.

#pragma once

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

inline int g_failures = 0;

#define CHECK(cond) do { if (!(cond)) { std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); ++g_failures; } } while (0)

/// 64-bit FNV-1a of a byte range: one number that changes when any output byte does.
inline uint64_t Fnv1a(const void* data, size_t size)
{
    constexpr uint64_t kOffsetBasis = 0xCBF29CE484222325ull;
    constexpr uint64_t kPrime       = 0x100000001B3ull;
    uint64_t hash = kOffsetBasis;
    const auto* bytes = static_cast<const uint8_t*>(data);
    for (size_t i = 0; i < size; ++i)
        hash = (hash ^ bytes[i]) * kPrime;
    return hash;
}

/// Checks a hash against the pinned value, printing the actual one so a deliberate change can be re-pinned.
#define CHECK_HASH(data, size, expected)                                                                     \
    do {                                                                                                     \
        const uint64_t actual_ = Fnv1a((data), (size));                                                      \
        if (actual_ != (expected)) {                                                                         \
            std::printf("FAIL %s:%d hash 0x%016llXull\n", __FILE__, __LINE__, (unsigned long long)actual_); \
            ++g_failures;                                                                                    \
        }                                                                                                    \
    } while (0)

/// How many representable floats lie between a and b (same sign): 0 equal, 1 neighbours.
inline int32_t UlpDistance(float a, float b)
{
    int32_t ia, ib;
    std::memcpy(&ia, &a, sizeof a);
    std::memcpy(&ib, &b, sizeof b);
    return std::abs(ia - ib);
}
