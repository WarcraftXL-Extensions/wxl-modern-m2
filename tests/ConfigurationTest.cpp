// SPDX-License-Identifier: GPL-3.0-or-later
// The configuration the extension runs in (render/Configuration.hpp), through a made-up core whose services are
// made-up tables, one configuration a run (the first argument; a process settles once): "d3d9" no service, "host"
// wxl.host without wxl.gxnative, "host-gxnative" both with a renderer that does not draw the stream, "native" both with
// a renderer that draws it. Nothing is decided before the first device event, Available() is read there once, and a
// service published or a renderer changed after it changes nothing.

#include "Check.hpp"

#include "render/Configuration.hpp"

#include "wxl/Core.hpp"
#include "wxl/GxNative.hpp"
#include "wxl/Host.hpp"
#include "wxl/abi/Plugin.h"

#include <cstdarg>
#include <cstdio>
#include <cstring>

namespace
{
    using namespace wxl_modern_m2::render;
    using configuration::Kind;

    // The made-up services: published or not, and what the renderer answers.
    bool g_hostPublished = false;
    bool g_nativePublished = false;
    uint32_t g_available = 0;
    int g_availableCalls = 0;

    uint32_t __cdecl Available()
    {
        ++g_availableCalls;
        return g_available;
    }

    WXL_HostTerminalApi MakeHost()
    {
        WXL_HostTerminalApi host;
        std::memset(&host, 0, sizeof host);
        host.structSize = sizeof host;
        host.apiVersion = WXL_HOST_TERMINAL_API_VERSION;
        return host;
    }

    WXL_GxNativeApi MakeNative()
    {
        WXL_GxNativeApi native;
        std::memset(&native, 0, sizeof native);
        native.structSize = sizeof native;
        native.apiVersion = WXL_GX_NATIVE_API_VERSION;
        native.Available = &Available;
        return native;
    }

    const WXL_HostTerminalApi g_host = MakeHost();
    const WXL_GxNativeApi g_native = MakeNative();

    void __cdecl Log(int, const char* tag, const char* format, ...)
    {
        std::va_list args;
        va_start(args, format);
        std::printf("[%s] ", tag);
        std::vprintf(format, args);
        std::printf("\n");
        va_end(args);
    }

    void* __cdecl GetInterface(const char* name, uint32_t version)
    {
        if (g_hostPublished && !std::strcmp(name, WXL_HOST_TERMINAL_API_NAME) && version <= g_host.apiVersion)
            return const_cast<WXL_HostTerminalApi*>(&g_host);
        if (g_nativePublished && !std::strcmp(name, WXL_GX_NATIVE_API_NAME) && version <= g_native.apiVersion)
            return const_cast<WXL_GxNativeApi*>(&g_native);
        return nullptr;
    }

    WXL_Api MakeCore()
    {
        WXL_Api core;
        std::memset(&core, 0, sizeof core);
        core.structSize = sizeof core;
        core.apiVersion = WXL_API_VERSION;
        core.Log = &Log;
        core.GetInterface = &GetInterface;
        return core;
    }

    const WXL_Api g_core = MakeCore();

    struct Case
    {
        const char* name;
        bool host;
        bool native;
        uint32_t available;
        Kind kind;
    };

    constexpr Case kCases[] = {
        {"d3d9", false, false, 0, Kind::kD3d9},
        {"host", true, false, 0, Kind::kHostD3d9},
        {"host-gxnative", true, true, 0, Kind::kHostD3d9},
        {"native", true, true, 1, Kind::kNative},
    };

    void Run(const Case& c)
    {
        CHECK(wxl::Bind(&g_core, "wxl-modern-m2", "1.2.0"));

        // The extension starts: the services are published by the other extensions while every one loads.
        g_hostPublished = c.host;
        g_nativePublished = c.native;
        g_available = c.available;
        CHECK(!configuration::Settled() && configuration::Current() == Kind::kD3d9);

        // Every extension loaded (OnExtensionsLoaded): the services looked up, the renderer not asked yet.
        configuration::Resolve();
        CHECK(!configuration::Settled() && configuration::Current() == Kind::kD3d9);
        CHECK(!configuration::NativeRenderer() && configuration::Native() == nullptr);
        CHECK(g_availableCalls == 0);

        // The first device events (OnWorldRender, OnFrame): the renderer read once.
        configuration::Settle();
        configuration::Settle();
        CHECK(configuration::Settled() && configuration::Current() == c.kind);
        CHECK(g_availableCalls == (c.native ? 1 : 0));
        const bool native = c.kind == Kind::kNative;
        CHECK(configuration::NativeRenderer() == native);
        CHECK((configuration::Native() != nullptr) == native);
        if (native)
            CHECK(configuration::Native()->Table() == &g_native && configuration::Native()->ApiVersion() == WXL_GX_NATIVE_API_VERSION);
        CHECK(std::strlen(configuration::Name(configuration::Current())) > 0);

        // Afterwards: a renderer that changes its answer, a service published late, a resolve again; nothing moves.
        g_available = c.available ? 0 : 1;
        g_hostPublished = g_nativePublished = true;
        configuration::Resolve();
        configuration::Settle();
        CHECK(configuration::Current() == c.kind && configuration::NativeRenderer() == native);
        CHECK(g_availableCalls == (c.native ? 1 : 0));
    }
}

int main(int argc, char** argv)
{
    const char* name = argc > 1 ? argv[1] : "";
    for (const Case& c : kCases) {
        if (std::strcmp(c.name, name) != 0)
            continue;
        Run(c);
        std::printf("configuration %s: %d failure(s)\n", c.name, g_failures);
        return g_failures ? 1 : 0;
    }
    std::printf("no configuration named \"%s\" (d3d9, host, host-gxnative, native)\n", name);
    return 1;
}
