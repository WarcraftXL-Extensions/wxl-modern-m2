// SPDX-License-Identifier: GPL-3.0-or-later
// The device's bone budget: how many bones one instance of a skin may use in the vertex program's constants.

#pragma once

#include "client/Types.hpp"

#include <cstdint>

namespace wxl_modern_m2::native
{
    /// The bones the device gives one instance of a skin of `self`, the rule by which the client picks a model's skin
    /// profile: 256 when `self`'s cache says the device has no vertex programs; else the device's vertex constants (N)
    /// less 64 when N is past 192 or 32 otherwise, three to a bone, at most 256 (an N below that reserve gives 256).
    /// Reads the global device's capabilities (CGxDevice::m_caps) when the cache says it has programs. Writes nothing.
    uint32_t DeviceBones(const client::CM2Shared* self);
}
