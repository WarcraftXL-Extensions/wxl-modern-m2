// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Model::OptimizeVisibleGeometry. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#include "gen/Types.gen.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/CGxDevice.hpp"
#include "wxl/offsets/CM2Model.hpp"
#include "wxl/offsets/CM2Shared.hpp"
#include "wxl/offsets/free/G.hpp"
#include "wxl/offsets/free/S.hpp"

namespace wxl_modern_m2::gen
{
    namespace
    {
        namespace stock
        {
            inline const auto SMemAlloc = reinterpret_cast<void *(__stdcall*)(size_t, const char *, int32_t, uint32_t)>(::wxl::offsets::SMemAlloc);
            inline const auto CM2Model_UnoptimizeVisibleGeometry = reinterpret_cast<void(__fastcall*)(CM2Model*, void*)>(::wxl::offsets::CM2Model::UnoptimizeVisibleGeometry);
            inline const auto CM2Shared_GetEffect_00836C90 = reinterpret_cast<CShaderEffect *(__fastcall*)(CM2Shared*, void*, M2Batch *)>(::wxl::offsets::CM2Shared::GetEffect_836C90);
            inline const auto CGxDevice_PoolCreate = reinterpret_cast<CGxPool *(__fastcall*)(CGxDevice*, void*, EGxPoolTarget, EGxPoolUsage, int32_t, EGxPoolHintBits, const char *)>(::wxl::offsets::CGxDevice::PoolCreate);
            inline const auto CGxDevice_BufCreate = reinterpret_cast<CGxBuf *(__stdcall*)(CGxPool *, uint32_t, uint32_t, uint32_t)>(::wxl::offsets::CGxDevice::BufCreate);
            inline auto& g_theGxDevicePtr = *reinterpret_cast<CGxDevice **>(::wxl::offsets::g_theGxDevicePtr);
        }
    }

    // operator new, inlined in Wow.exe: a function of its own here.
    static void * __cdecl operator_new(size_t bytes, const char * filename, int32_t linenumber)
    {
        return stock::SMemAlloc(bytes, filename, linenumber, 0);
    }

    // CM2ModelCall::CM2ModelCall, inlined in Wow.exe: a function of its own here.
    static void __cdecl CM2ModelCall_ctor(CM2ModelCall* self)
    {
        self->m_type = 0xFFFFFFFF;
    }

    // M2BatchRange::M2BatchRange, inlined in Wow.exe: a function of its own here.
    static void __cdecl M2BatchRange_ctor(M2BatchRange* self)
    {
        self->m_first = 0;
        self->m_last = 0;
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

    // M2Array<M2SkinSection>::Data, inlined in Wow.exe: a function of its own here.
    static M2SkinSection * __cdecl M2Array_M2SkinSection_Data(M2Array_M2SkinSection* self)
    {
        using T [[maybe_unused]] = M2SkinSection;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2SkinSection>::operator[], inlined in Wow.exe: a function of its own here.
    static M2SkinSection & __cdecl M2Array_M2SkinSection_operator(M2Array_M2SkinSection* self, uint32_t index)
    {
        using T [[maybe_unused]] = M2SkinSection;
        return M2Array_M2SkinSection_Data(const_cast<M2Array_M2SkinSection*>(self))[index];
    }

    // BatchesMatch, Wow.exe passes it its arguments in registers: a function of its own here.
    static int32_t __cdecl BatchesMatch(const M2Batch * a, const M2Batch * b, const M2SkinSection * sectionA, const M2SkinSection * sectionB)
    {
        return a->m_colorIndex == b->m_colorIndex && a->m_materialIndex == b->m_materialIndex && a->m_textureComboIndex == b->m_textureComboIndex && a->m_textureWeightComboIndex == b->m_textureWeightComboIndex && a->m_textureTransformComboIndex == b->m_textureTransformComboIndex && sectionA->m_boneComboIndex == sectionB->m_boneComboIndex;
    }

    // CM2Model::OptimizeVisibleGeometry, Wow.exe 0x0082C970 (thiscall).
    void __fastcall CM2Model_OptimizeVisibleGeometry(CM2Model* self, void* /* edx */)
    {
        if (!(self->m_fFlags & 1)) {
            CM2ModelCall* call = [&]() -> CM2ModelCall* { void* wxl_m = operator_new(sizeof(CM2ModelCall), ".\\M2Model.cpp", 0); return wxl_m ? (CM2ModelCall_ctor(static_cast<CM2ModelCall*>(wxl_m)), static_cast<CM2ModelCall*>(wxl_m)) : nullptr; }();

            if (call) {
                call->m_type = 3;
                call->m_next = nullptr;
                call->m_time = self->m_scene->m_time;
                *self->m_modelCallTail = call;
                self->m_modelCallTail = &call->m_next;
            }

            return;
        }

        stock::CM2Model_UnoptimizeVisibleGeometry(self, nullptr);
        self->m_fFlags &= ~0x10u;

        CM2Shared* shared = self->m_shared;
        uint32_t cacheFlags = shared->m_cache->m_flags;
        M2SkinProfile* skin = shared->m_skinData;
        M2Batch* prevBatch = nullptr;
        M2SkinSection* prevSection = nullptr;
        uint32_t batchCount = 0;
        uint32_t sectionCount = 0;
        uint32_t visibleCount = 0;
        int32_t keepVertices = (cacheFlags & 8) || (shared->m_data->m_bones.m_count == 1 && (cacheFlags & 0x40));

        for (uint32_t i = 0; i < skin->m_batches.m_count; i++) {
            M2Batch* batch = &M2Array_M2Batch_operator(&(skin->m_batches), i);
            uint16_t sectionIndex = batch->m_skinSectionIndex;

            if (self->m_skinSections[sectionIndex]) {
                visibleCount++;
                M2SkinSection* section = &M2Array_M2SkinSection_operator(&(skin->m_skinSections), sectionIndex);

                if (!prevBatch || !BatchesMatch(batch, prevBatch, section, prevSection)) {
                    batchCount++;
                    sectionCount++;
                    prevBatch = batch;
                    prevSection = section;
                }
            }
        }

        if (visibleCount <= batchCount) {
            return;
        }

        M2ModelOptGeo* optGeo = static_cast<M2ModelOptGeo*>(stock::SMemAlloc((sizeof(M2Batch) + sizeof(CShaderEffect*)) * batchCount + (sizeof(M2SkinSection) + sizeof(M2BatchRange)) * sectionCount + sizeof(M2ModelOptGeo), ".\\M2Model.cpp", 0, 0));

        if (!optGeo) {
            return;
        }

        optGeo->m_batches = reinterpret_cast<M2Batch*>(optGeo + 1);
        optGeo->m_skinSections = reinterpret_cast<M2SkinSection*>(optGeo->m_batches + batchCount);
        optGeo->m_batchRanges = nullptr;
        optGeo->m_indexBuf = nullptr;
        optGeo->m_indexPool = nullptr;

        M2BatchRange* ranges = reinterpret_cast<M2BatchRange*>(optGeo->m_skinSections + sectionCount);

        for (uint32_t i = 0; i < sectionCount; i++) {
            new (&optGeo->m_skinSections[i]) M2SkinSection();
        }

        optGeo->m_batchRanges = ranges;
        CShaderEffect** effects = reinterpret_cast<CShaderEffect**>(ranges + sectionCount);

        for (uint32_t i = 0; i < sectionCount; i++) {
            [&]() -> M2BatchRange* { M2BatchRange* wxl_p = static_cast<M2BatchRange*>(&optGeo->m_batchRanges[i]); if (wxl_p) M2BatchRange_ctor(wxl_p); return wxl_p; }();
        }

        optGeo->m_effects = effects;
        self->m_optGeo = optGeo;

        M2Batch* lastBatch = nullptr;
        M2SkinSection* lastSection = nullptr;
        M2SkinSection* target = nullptr;
        M2BatchRange* range = nullptr;
        uint32_t indexCount = 0;
        batchCount = 0;
        sectionCount = 0;

        int32_t* indexStarts = static_cast<int32_t*>(alloca(sizeof(int32_t) * skin->m_skinSections.m_count));

        if (skin->m_skinSections.m_count) {
            memset(indexStarts, 0xFF, sizeof(int32_t) * skin->m_skinSections.m_count);
        }

        for (uint32_t i = 0; i < skin->m_batches.m_count; i++) {
            M2Batch* batch = &M2Array_M2Batch_operator(&(skin->m_batches), i);
            uint16_t sectionIndex = batch->m_skinSectionIndex;

            if (!self->m_skinSections[sectionIndex]) {
                continue;
            }

            M2SkinSection* section = &M2Array_M2SkinSection_operator(&(skin->m_skinSections), sectionIndex);

            if (lastBatch && BatchesMatch(batch, lastBatch, section, lastSection)) {
                if (keepVertices) {
                    if (target->m_vertexStart > section->m_vertexStart) {
                        target->m_vertexCount += target->m_vertexStart - section->m_vertexStart;
                        target->m_vertexStart = section->m_vertexStart;
                    }

                    if (target->m_vertexCount + target->m_vertexStart < section->m_vertexStart + section->m_vertexCount) {
                        target->m_vertexCount = section->m_vertexStart + section->m_vertexCount - target->m_vertexStart;
                    }
                } else {
                    target->m_vertexCount += section->m_vertexCount;
                }

                target->m_indexCount += section->m_indexCount;

                if (target->m_boneCount < section->m_boneCount) {
                    target->m_boneCount = section->m_boneCount;
                }

                if (target->m_boneInfluences < section->m_boneInfluences) {
                    target->m_boneInfluences = section->m_boneInfluences;
                }

                range->m_last = i;
            } else {
                M2Batch* newBatch = &optGeo->m_batches[batchCount];
                target = &optGeo->m_skinSections[sectionCount];
                range = &optGeo->m_batchRanges[sectionCount];
                *newBatch = *batch;
                newBatch->m_skinSectionIndex = sectionCount;
                lastSection = section;
                *target = *section;
                target->m_skinSectionId = sectionCount;
                lastBatch = batch;

                int32_t indexStart = indexStarts[batch->m_skinSectionIndex];

                if (indexStart < 0) {
                    indexStart = static_cast<uint16_t>(indexCount);
                    indexStarts[batch->m_skinSectionIndex] = indexCount;
                }

                target->m_indexStart = indexStart;

                if (!keepVertices) {
                    target->m_vertexStart = 0;
                }

                range->m_last = i;
                range->m_first = i;
                batchCount++;
                sectionCount++;
            }

            indexCount += section->m_indexCount;
        }

        optGeo->m_batchCount = batchCount;
        optGeo->m_skinSectionCount = sectionCount;

        for (uint32_t i = 0; i < batchCount; i++) {
            optGeo->m_effects[i] = stock::CM2Shared_GetEffect_00836C90(self->m_shared, nullptr, &optGeo->m_batches[i]);
        }

        optGeo->m_indexPool = stock::CGxDevice_PoolCreate(stock::g_theGxDevicePtr, nullptr, GxPoolTarget_Index, GxPoolUsage_Static, sizeof(uint16_t) * indexCount, GxPoolHintBit_Unk0, self->m_shared->m_fileNameWithoutPath);
        optGeo->m_indexBuf = stock::CGxDevice_BufCreate(optGeo->m_indexPool, sizeof(uint16_t), indexCount, 0);

        if (!optGeo->m_indexPool || !optGeo->m_indexBuf) {
            stock::CM2Model_UnoptimizeVisibleGeometry(self, nullptr);
        }
    }
}
