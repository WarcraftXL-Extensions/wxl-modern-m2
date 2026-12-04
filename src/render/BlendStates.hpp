// SPDX-License-Identifier: GPL-3.0-or-later
// The blend states added to the device (render/BlendStates.cpp) and the table the material setup reads its blend mode from.

#pragma once

namespace wxl_modern_m2
{
    /// Adds the blend states 12, 13 and 14 to the device's factor tables; false when the tables are not repointed.
    bool InstallBlendStates();

    /// Reads the material blend modes through a table of our own; `premultipliedState`: mode 7 maps to the premultiplied
    /// state. False when the table or its row stride is not patched.
    bool InstallBlendModes(bool premultipliedState);
}
