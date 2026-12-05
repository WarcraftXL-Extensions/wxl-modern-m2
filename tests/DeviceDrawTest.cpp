// SPDX-License-Identifier: GPL-3.0-or-later
// A device Draw routed through its vtable: left alone on the D3D9 one, swapped and kept on another, given back.

#include "Check.hpp"

#include "render/wide/DeviceDraw.hpp"

#include <windows.h>

namespace
{
    using namespace wxl_modern_m2::wide;

    constexpr uint32_t kSlot = 42;
    int g_d3d9 = 0, g_other = 0, g_hooked = 0;

    void __fastcall D3d9Draw(void*, void*, void*, int32_t) { ++g_d3d9; }
    void __fastcall OtherDraw(void*, void*, void*, int32_t) { ++g_other; }
    void __fastcall Hooked(void* device, void* edx, void* batch, int32_t indexed)
    {
        ++g_hooked;
        if (const DeviceDrawFn original = RoutedOriginal(device)) original(device, edx, batch, indexed);
    }

    struct Device
    {
        void** vtable;
    };

    void Call(Device& d) { reinterpret_cast<DeviceDrawFn>(d.vtable[kSlot])(&d, nullptr, nullptr, 1); }

    void LeavesTheD3d9DrawAlone()
    {
        static void* table[64] = {};
        table[kSlot] = reinterpret_cast<void*>(&D3d9Draw);
        Device d{table};
        CHECK(RouteDeviceDraw(&d, kSlot, reinterpret_cast<uintptr_t>(&D3d9Draw), &Hooked) == Routed::Already);
        CHECK(table[kSlot] == reinterpret_cast<void*>(&D3d9Draw) && RoutedOriginal(&d) == nullptr);
    }

    void RoutesAnotherDevice()
    {
        static void* table[64] = {};
        table[kSlot] = reinterpret_cast<void*>(&OtherDraw);
        Device d{table};
        CHECK(RouteDeviceDraw(&d, kSlot, reinterpret_cast<uintptr_t>(&D3d9Draw), &Hooked) == Routed::Now);
        CHECK(RouteDeviceDraw(&d, kSlot, reinterpret_cast<uintptr_t>(&D3d9Draw), &Hooked) == Routed::Already);
        Call(d);
        CHECK(g_hooked == 1 && g_other == 1 && g_d3d9 == 0);

        // The same vtable filled again (a device made again in its storage): routed again, the new entry kept.
        table[kSlot] = reinterpret_cast<void*>(&D3d9Draw);
        CHECK(RouteDeviceDraw(&d, kSlot, reinterpret_cast<uintptr_t>(&OtherDraw), &Hooked) == Routed::Now);
        Call(d);
        CHECK(g_hooked == 2 && g_d3d9 == 1);

        UnrouteDeviceDraws(kSlot, &Hooked);
        CHECK(table[kSlot] == reinterpret_cast<void*>(&D3d9Draw) && RoutedOriginal(&d) == nullptr);
    }

    void RoutesAReadOnlyVtable()
    {
        void** table = static_cast<void**>(VirtualAlloc(nullptr, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
        table[kSlot] = reinterpret_cast<void*>(&OtherDraw);
        DWORD was = 0;
        VirtualProtect(table, 4096, PAGE_READONLY, &was);
        Device d{table};
        CHECK(RouteDeviceDraw(&d, kSlot, reinterpret_cast<uintptr_t>(&D3d9Draw), &Hooked) == Routed::Now);
        CHECK(table[kSlot] == reinterpret_cast<void*>(&Hooked));
        MEMORY_BASIC_INFORMATION m{};
        VirtualQuery(table, &m, sizeof m);
        CHECK(m.Protect == PAGE_READONLY);
        UnrouteDeviceDraws(kSlot, &Hooked);
        CHECK(table[kSlot] == reinterpret_cast<void*>(&OtherDraw));
        VirtualFree(table, 0, MEM_RELEASE);
    }
}

int main()
{
    LeavesTheD3d9DrawAlone();
    RoutesAnotherDevice();
    RoutesAReadOnlyVtable();
    std::printf("%d failure(s)\n", g_failures);
    return g_failures ? 1 : 0;
}
