// SPDX-License-Identifier: GPL-3.0-or-later
// The configuration the extension runs in (render/Configuration.hpp).

#include "render/Configuration.hpp"

#include "wxl/GxNative.hpp"
#include "wxl/Host.hpp"
#include "wxl/Log.hpp"
#include "wxl/Service.hpp"

#include <atomic>

namespace wxl_modern_m2::render::configuration
{
    namespace
    {
        wxl::Service<wxl::Host>     g_host;
        wxl::Service<wxl::GxNative> g_native;

        bool g_resolved = false;
        bool g_hostFound = false;
        bool g_nativeFound = false;

        // Written once by Settle on the main thread; read by the sheet jobs' threads too.
        std::atomic<bool> g_settled{false};
        std::atomic<bool> g_nativeRenderer{false};
        std::atomic<Kind> g_kind{Kind::kD3d9};
    }

    void Resolve()
    {
        if (g_settled.load(std::memory_order_acquire))
            return;
        g_hostFound = static_cast<bool>(g_host);
        g_nativeFound = static_cast<bool>(g_native);
        g_resolved = true;
        wxl::Log::Info("configuration: wxl.host {}, wxl.gxnative {}", g_hostFound ? "found" : "absent",
                       g_nativeFound ? "found" : "absent");
    }

    void Settle()
    {
        if (g_settled.load(std::memory_order_acquire))
            return;
        if (!g_resolved)
            Resolve();
        // Available() once: the renderer draws the stream for the whole session or not at all.
        const bool native = g_nativeFound && g_native->Available();
        const Kind kind = native ? Kind::kNative : g_hostFound ? Kind::kHostD3d9 : Kind::kD3d9;
        g_nativeRenderer.store(native, std::memory_order_relaxed);
        g_kind.store(kind, std::memory_order_relaxed);
        g_settled.store(true, std::memory_order_release);
        if (native)
            wxl::Log::Info("configuration: {} (wxl.gxnative version {}): native passes, skin sheets composed by the renderer",
                           Name(kind), g_native->ApiVersion());
        else
            wxl::Log::Info("configuration: {}", Name(kind));
    }

    bool Settled() { return g_settled.load(std::memory_order_acquire); }

    Kind Current() { return Settled() ? g_kind.load(std::memory_order_relaxed) : Kind::kD3d9; }

    const char* Name(Kind kind)
    {
        switch (kind) {
        case Kind::kD3d9: return "Direct3D 9";
        case Kind::kHostD3d9: return "host and Direct3D 9";
        case Kind::kNative: return "native renderer";
        }
        return "unknown";
    }

    bool NativeRenderer() { return Settled() && g_nativeRenderer.load(std::memory_order_relaxed); }

    const wxl::GxNative* Native() { return NativeRenderer() ? g_native.Get() : nullptr; }
}
