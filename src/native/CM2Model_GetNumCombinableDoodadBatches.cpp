// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Model_GetNumCombinableDoodadBatches: how many of a model's batches drawn this frame (native/BatchSelection.hpp, as
// CM2Model_GetNumGeometryBatches selects them) the doodad batching may draw together: those CM2Model::IsBatchDoodadCompatible
// accepts, asked of each drawn batch in order with the batch's own address in its array (the optimized geometry's or the
// skin's). A newer model's shader 0x8000 is its effect 0, asked like any other.

#include "native/Natives.hpp"

#include "native/BatchSelection.hpp"

#include "wxl/offsets/CM2Model.hpp"

#include <cstdint>

namespace wxl_modern_m2::native
{
    namespace
    {
        using CompatibleFn = int32_t(__fastcall*)(client::CM2Model* self, void* edx, client::M2Batch* batch);
    }

    uint32_t __fastcall CM2Model_GetNumCombinableDoodadBatches(client::CM2Model* self, void* /*edx*/)
    {
        batches::AwaitLoaded(self);
        const auto compatible = reinterpret_cast<CompatibleFn>(::wxl::offsets::CM2Model::IsBatchDoodadCompatible);
        uint32_t combinable = 0;
        batches::EachDrawn(self, batches::SourceOf(self), [&](client::M2Batch& batch, uint32_t) {
            if (compatible(self, nullptr, &batch) != 0)
                ++combinable;
        });
        return combinable;
    }
}
