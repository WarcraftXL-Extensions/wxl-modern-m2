// SPDX-License-Identifier: GPL-3.0-or-later
// The draw of a batch listed at a level of detail or in a cross-fade (lod/Draw.cpp).

#pragma once

namespace wxl_modern_m2::lod
{
    /// The hook on CM2SceneRender::DrawBatch; false when the core refused it (LOD then stays off).
    bool InstallDraw();
}
