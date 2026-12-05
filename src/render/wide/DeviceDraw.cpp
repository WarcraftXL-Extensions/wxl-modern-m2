// SPDX-License-Identifier: GPL-3.0-or-later
// The device Draw routed through its vtable: one kept entry per vtable, written with the page made writable.

#include "DeviceDraw.hpp"

#include <windows.h>

namespace wxl_modern_m2::wide
{
    namespace
    {
        struct Kept
        {
            void**       vtable   = nullptr;
            DeviceDrawFn original = nullptr;
        };
        Kept g_kept[8];

        void** VtableOf(const void* device) { return *static_cast<void** const*>(device); }

        bool Write(void** at, void* value)
        {
            DWORD was = 0;
            if (!VirtualProtect(at, sizeof *at, PAGE_READWRITE, &was)) return false;
            *at = value;
            VirtualProtect(at, sizeof *at, was, &was);
            FlushInstructionCache(GetCurrentProcess(), at, sizeof *at);
            return true;
        }
    }

    Routed RouteDeviceDraw(void* device, uint32_t slot, uintptr_t d3d9Draw, DeviceDrawFn hook)
    {
        void** vtable = device ? VtableOf(device) : nullptr;
        if (!vtable) return Routed::Already;
        void* const entry = vtable[slot];
        if (reinterpret_cast<uintptr_t>(entry) == d3d9Draw || entry == reinterpret_cast<void*>(hook)) return Routed::Already;
        // A vtable seen before (a device made again in the same storage) keeps its record, with the entry it holds now.
        Kept* kept = nullptr;
        for (Kept& k : g_kept)
            if (k.vtable == vtable) kept = &k;
        for (Kept& k : g_kept)
            if (!kept && !k.vtable) kept = &k;
        if (!kept) return Routed::Failed;
        const Kept before = *kept;
        kept->vtable      = vtable;
        kept->original    = reinterpret_cast<DeviceDrawFn>(entry);
        if (Write(&vtable[slot], reinterpret_cast<void*>(hook))) return Routed::Now;
        *kept = before;
        return Routed::Failed;
    }

    DeviceDrawFn RoutedOriginal(const void* device)
    {
        void** vtable = device ? VtableOf(device) : nullptr;
        for (const Kept& k : g_kept)
            if (vtable && k.vtable == vtable) return k.original;
        return nullptr;
    }

    void UnrouteDeviceDraws(uint32_t slot, DeviceDrawFn hook)
    {
        for (Kept& k : g_kept)
        {
            if (k.vtable && k.vtable[slot] == reinterpret_cast<void*>(hook)) Write(&k.vtable[slot], reinterpret_cast<void*>(k.original));
            k = Kept{};
        }
    }
}
