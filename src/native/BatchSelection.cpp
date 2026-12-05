// SPDX-License-Identifier: GPL-3.0-or-later
// The batch selection the native batch readers share: the wait for a model still loading, the batches a model draws from,
// a batch's opacity this frame.

#include "native/BatchSelection.hpp"

#include "native/Natives.hpp"

#include "wxl/offsets/AsyncFile.hpp"
#include "wxl/offsets/CM2Model.hpp"
#include "wxl/offsets/free/A.hpp"

#include <cstdint>

namespace wxl_modern_m2::native::batches
{
    namespace
    {
        using namespace client;
        namespace off = ::wxl::offsets;

        /// The waits for a shared model's read a loading model makes, at most.
        constexpr int kMostWaits = 2;

        using WaitFn = void(__cdecl*)(CAsyncObject* object);
        using InitializeLoadedFn = decltype(&CM2Model_InitializeLoaded);

        /// A relocated array's element `index` (its offset is the address of its first element).
        template <class T>
        const T& At(uint32_t address, uint32_t index)
        {
            return reinterpret_cast<const T*>(static_cast<uintptr_t>(address))[index];
        }
    }

    void AwaitLoaded(CM2Model* self)
    {
        if (self->m_fFlags & kReady)
            return;
        for (int wait = 0; wait < kMostWaits; ++wait)
        {
            CAsyncObject* object = self->m_shared->m_asyncObject;
            if (!object)
                break;
            reinterpret_cast<WaitFn>(off::AsyncFileReadWait_)(object);
        }
        if (self->m_flags & kLoadPending)
            reinterpret_cast<InitializeLoadedFn>(off::CM2Model::InitializeLoaded)(self, nullptr);
    }

    float Opacity(const CM2Model* self, const M2Batch& batch)
    {
        const M2Data& data = *self->m_shared->m_data;
        float opacity = self->m_alpha;
        if (batch.m_colorIndex < data.m_colors.m_count)
            opacity *= self->m_colors[batch.m_colorIndex].m_alphaTrack.m_currentValue;
        if (batch.m_textureCount != 0)
        {
            const uint16_t weight = At<uint16_t>(data.m_textureWeightCombos.m_offset, batch.m_textureWeightComboIndex);
            opacity *= self->m_textureWeights[weight].m_currentValue;
        }
        return opacity;
    }

    Source SourceOf(const CM2Model* self)
    {
        if (const M2ModelOptGeo* geo = self->m_optGeo)
            return {geo->m_batches, geo->m_batchCount, geo->m_skinSections, true};
        const CM2Shared* shared = self->m_shared;
        const M2SkinProfile* skin = shared->m_skinData;
        auto* batches = reinterpret_cast<M2Batch*>(static_cast<uintptr_t>(skin->m_batches.m_offset));
        return {batches, skin->m_batches.m_count, shared->m_skinSections, false};
    }
}
