// SPDX-License-Identifier: GPL-3.0-or-later
// The device's bone budget: the vertex constants the device gives (CGxDevice::m_caps.m_shaderConstants[0]) less those
// kept for the model program's own, three to a bone (a 3x4 matrix), at most 256.

#include "native/DeviceBones.hpp"

#include "wxl/offsets/free/G.hpp"

#include <cstdint>

namespace wxl_modern_m2::native
{
    namespace
    {
        using namespace client;
        namespace off = ::wxl::offsets;

        constexpr uint32_t kShaders = 0x8;          ///< CM2Cache::m_flags: the device runs vertex programs
        constexpr uint32_t kMostBones = 256;        ///< the budget's ceiling, and the budget without vertex programs
        constexpr uint32_t kWideDevice = 0xC0;      ///< vertex constants past which the larger reserve applies
        constexpr uint32_t kWideReserve = 64;       ///< constants kept past kWideDevice
        constexpr uint32_t kNarrowReserve = 32;     ///< constants kept up to kWideDevice
        constexpr uint32_t kConstantsPerBone = 3;   ///< a bone's 3x4 matrix
    }

    uint32_t DeviceBones(const CM2Shared* self)
    {
        if (!(self->m_cache->m_flags & kShaders))
            return kMostBones;
        const CGxDevice* device = *reinterpret_cast<const CGxDevice* const*>(off::g_theGxDevicePtr);
        const uint32_t constants = device->m_caps.m_shaderConstants[0];
        const uint32_t reserve = constants > kWideDevice ? kWideReserve : kNarrowReserve;
        // Unsigned on purpose: fewer constants than the reserve wrap past the ceiling, so the budget is the ceiling.
        const uint32_t bones = (constants - reserve) / kConstantsPerBone;
        return bones < kMostBones ? bones : kMostBones;
    }
}
