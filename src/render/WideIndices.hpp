// SPDX-License-Identifier: GPL-3.0-or-later
// The wide-index hooks (render/WideIndices.cpp): submesh starts past 65,535 read, filled, drawn and picked.

#pragma once

namespace wxl_modern_m2
{
    /// Attaches the index and vertex fills, the draws and the picking hook; false when one is not in.
    bool InstallWideIndices();

    /// Gives a device's vtable routed through the draw hook its Draw back (the extension's stop).
    void StopWideIndices();
}
