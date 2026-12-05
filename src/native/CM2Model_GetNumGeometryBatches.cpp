// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Model_GetNumGeometryBatches: how many of a model's batches are drawn this frame, once a model still loading is made
// ready (native/BatchSelection.hpp): the batches of its optimized geometry, or of its skin whose section is shown, that
// are not the client's merged-layer mark and are at least 0.0001 opaque. A newer model's shader 0x8000 is its effect 0,
// drawn, so counted.

#include "native/Natives.hpp"

#include "native/BatchSelection.hpp"

#include <cstdint>

namespace wxl_modern_m2::native
{
    uint32_t __fastcall CM2Model_GetNumGeometryBatches(client::CM2Model* self, void* /*edx*/)
    {
        batches::AwaitLoaded(self);
        uint32_t drawn = 0;
        batches::EachDrawn(self, batches::SourceOf(self), [&](const client::M2Batch&, uint32_t) { ++drawn; });
        return drawn;
    }
}
