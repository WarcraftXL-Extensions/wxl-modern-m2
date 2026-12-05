// SPDX-License-Identifier: GPL-3.0-or-later
// The three ways the extension runs, told apart when it loads, never when it is built: alone on the client's Direct3D 9
// device, beside the x64 host (wxl.host) on that device, or under a renderer that draws the client's GX stream itself
// (wxl.gxnative available). The services are looked up once every extension has loaded; whether the renderer draws the
// stream is read once, at the first device event (the renderer's device exists only once it is made).

#pragma once

#include <cstdint>

namespace wxl
{
    class GxNative;
}

namespace wxl_modern_m2::render::configuration
{
    enum class Kind : uint8_t
    {
        kD3d9,     ///< the client's Direct3D 9 device, no host
        kHostD3d9, ///< the x64 host beside the client's Direct3D 9 device
        kNative,   ///< a renderer that draws the GX stream itself: native passes, skin sheets composed by the renderer
    };

    /// Looks up wxl.host and wxl.gxnative (OnExtensionsLoaded); a later call looks them up again until Settle.
    void Resolve();

    /// Reads once whether wxl.gxnative's renderer draws the stream (Available()) and logs the configuration; resolves
    /// the services first when Resolve has not run. Called at every device event, it acts at the first only.
    void Settle();

    /// True once Settle has run.
    bool Settled();

    /// The configuration; kD3d9 before Settle, whatever the services.
    Kind Current();

    /// The configuration's name in the log.
    const char* Name(Kind kind);

    /// True once settled under a renderer that draws the GX stream itself.
    bool NativeRenderer();

    /// wxl.gxnative while NativeRenderer(), else null.
    const wxl::GxNative* Native();
}
