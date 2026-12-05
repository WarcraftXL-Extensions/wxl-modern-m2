// SPDX-License-Identifier: GPL-3.0-or-later
// A device whose Draw is not the D3D9 device's own function (D3D9Ex's, another renderer's): its vtable entry routed.

#pragma once

#include <cstdint>

namespace wxl_modern_m2::wide
{
    using DeviceDrawFn = void(__fastcall*)(void* device, void* edx, void* batch, int32_t indexed);

    enum class Routed
    {
        Already, ///< the entry is @p d3d9Draw (hooked where it is) or the hook
        Now,     ///< the entry was swapped for the hook, the one it held kept
        Failed,  ///< the entry could not be written, or no room is left to keep it
    };

    /// Points slot @p slot of @p device's vtable at @p hook unless it holds @p d3d9Draw or the hook already.
    Routed RouteDeviceDraw(void* device, uint32_t slot, uintptr_t d3d9Draw, DeviceDrawFn hook);

    /// The entry @p device's vtable held before it was routed; null for a vtable never routed.
    DeviceDrawFn RoutedOriginal(const void* device);

    /// Every routed entry that still holds @p hook given back what it held.
    void UnrouteDeviceDraws(uint32_t slot, DeviceDrawFn hook);
}
