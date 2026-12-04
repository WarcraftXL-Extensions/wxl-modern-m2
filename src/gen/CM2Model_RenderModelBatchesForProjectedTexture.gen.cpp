// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Model::RenderModelBatchesForProjectedTexture. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#include "gen/Types.gen.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/CM2Model.hpp"
#include "wxl/offsets/CM2Shared.hpp"
#include "wxl/offsets/free/A.hpp"
#include "wxl/offsets/free/G.hpp"

namespace wxl_modern_m2::gen
{
    namespace
    {
        namespace stock
        {
            inline const auto AsyncFileReadWait = reinterpret_cast<void(__cdecl*)(CAsyncObject *)>(::wxl::offsets::AsyncFileReadWait_);
            inline const auto CM2Model_InitializeLoaded = reinterpret_cast<int32_t(__fastcall*)(CM2Model*, void*)>(::wxl::offsets::CM2Model::InitializeLoaded);
            inline const auto CM2Shared_SetIndices = reinterpret_cast<int32_t(__fastcall*)(CM2Shared*, void*)>(::wxl::offsets::CM2Shared::SetIndices);
            inline const auto CM2Shared_SetVertices = reinterpret_cast<int32_t(__fastcall*)(CM2Shared*, void*, uint32_t)>(::wxl::offsets::CM2Shared::SetVertices);
            inline auto& g_theGxDevicePtr = *reinterpret_cast<CGxDevice **>(::wxl::offsets::g_theGxDevicePtr);
        }
    }

    // CM2Model::WaitForLoad, inlined in Wow.exe: a function of its own here.
    static void __cdecl CM2Model_WaitForLoad(CM2Model* self, const char * reason)
    {
        if (self->m_shared->m_asyncObject) {
            stock::AsyncFileReadWait(self->m_shared->m_asyncObject);
        }

        if (self->m_shared->m_asyncObject) {
            stock::AsyncFileReadWait(self->m_shared->m_asyncObject);
        }

        if (self->m_flags & 0x20) {
            stock::CM2Model_InitializeLoaded(self, nullptr);
        }
    }

    // M2Array<M2Batch>::Data, inlined in Wow.exe: a function of its own here.
    static M2Batch * __cdecl M2Array_M2Batch_Data(M2Array_M2Batch* self)
    {
        using T [[maybe_unused]] = M2Batch;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2Batch>::operator[], inlined in Wow.exe: a function of its own here.
    static M2Batch & __cdecl M2Array_M2Batch_operator(M2Array_M2Batch* self, uint32_t index)
    {
        using T [[maybe_unused]] = M2Batch;
        return M2Array_M2Batch_Data(const_cast<M2Array_M2Batch*>(self))[index];
    }

    // CM2Model::RenderModelBatchesForProjectedTexture, Wow.exe 0x00829AA0 (thiscall).
    void __fastcall CM2Model_RenderModelBatchesForProjectedTexture(CM2Model* self, void* /* edx */)
    {
        if (!(self->m_fFlags & 1)) {
            CM2Model_WaitForLoad(self, nullptr);
        }

        CM2Shared* shared = self->m_shared;
        uint32_t count = shared->m_skinData->m_batches.m_count;
        M2SkinProfile* skin = shared->m_skinData;

        if (!stock::CM2Shared_SetIndices(shared, nullptr) || !stock::CM2Shared_SetVertices(self->m_shared, nullptr, 0)) {
            return;
        }

        for (uint32_t i = 0; i < count; i++) {
            M2Batch* batch = &M2Array_M2Batch_operator(&(skin->m_batches), i);

            if (!batch->m_materialLayer && !(batch->m_flags & 0x20)) {
                M2SkinSection* section = &self->m_shared->m_skinSections[batch->m_skinSectionIndex];

                CGxBatch gxBatch;
                gxBatch.m_primType = GxPrim_Triangles;
                gxBatch.m_start = section->m_indexStart;
                gxBatch.m_count = section->m_indexCount;
                gxBatch.m_minIndex = 0;
                gxBatch.m_maxIndex = self->m_shared->m_skinData->m_vertices.m_count - 1;
                [&](void* wxl_o) { return reinterpret_cast<void(__fastcall*)(void*, void*, CGxBatch *, int32_t)>((*reinterpret_cast<void* const* const*>(wxl_o))[42])(wxl_o, nullptr, &gxBatch, 1); }(stock::g_theGxDevicePtr);
            }
        }
    }
}
