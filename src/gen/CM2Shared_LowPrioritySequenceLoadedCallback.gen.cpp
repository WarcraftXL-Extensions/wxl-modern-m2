// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Shared::LowPrioritySequenceLoadedCallback. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#include "gen/Types.gen.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/CM2Model.hpp"
#include "wxl/offsets/CM2SequenceLoad.hpp"
#include "wxl/offsets/CM2Shared.hpp"
#include "wxl/offsets/TSList.hpp"
#include "wxl/offsets/free/S.hpp"

#ifndef SLOG_OBJECT
#define SLOG_OBJECT (-2)
#endif

namespace wxl_modern_m2::gen
{
    namespace
    {
        namespace stock
        {
            inline const auto CM2SequenceLoad_dtor = reinterpret_cast<void(__fastcall*)(CM2SequenceLoad*, void*)>(::wxl::offsets::CM2SequenceLoad::dtor);
            inline const auto SMemFree = reinterpret_cast<int32_t(__stdcall*)(void *, const char *, int32_t, uint32_t)>(::wxl::offsets::SMemFree);
            inline const auto TSList_CM2SequenceLoad_TSGetLink_CM2SequenceLoad_Head = reinterpret_cast<CM2SequenceLoad *(__fastcall*)(TSList_CM2SequenceLoad_TSGetLink_CM2SequenceLoad*, void*)>(::wxl::offsets::TSList_T_TGetLink::Head);
            inline const auto CM2Shared_FinishLoadingLowPrioritySequence_0083CA90 = reinterpret_cast<int32_t(__fastcall*)(CM2Shared*, void*, uint32_t, CAsyncObject *)>(::wxl::offsets::CM2Shared::FinishLoadingLowPrioritySequence_83CA90);
            inline const auto TSList_CM2SequencePlayBack_TSGetLink_CM2SequencePlayBack_Head = reinterpret_cast<CM2SequencePlayBack *(__fastcall*)(TSList_CM2SequencePlayBack_TSGetLink_CM2SequencePlayBack*, void*)>(::wxl::offsets::TSList_T_TGetLink::Head);
            inline const auto TSList_CM2SequencePlayBack_TSGetLink_CM2SequencePlayBack_DeleteNode = reinterpret_cast<CM2SequencePlayBack *(__fastcall*)(TSList_CM2SequencePlayBack_TSGetLink_CM2SequencePlayBack*, void*, CM2SequencePlayBack *)>(::wxl::offsets::TSList_CM2SequencePlayBack_TSGetLink_CM2SequencePlayBack::DeleteNode);
            inline const auto CM2Model_OnSequenceInterrupted = reinterpret_cast<int32_t(__fastcall*)(CM2Model*, void*, uint32_t, uint16_t)>(::wxl::offsets::CM2Model::OnSequenceInterrupted);
            inline const auto CM2Model_SetPrimaryBoneSequence = reinterpret_cast<void(__fastcall*)(CM2Model*, void*, uint16_t, uint16_t, M2SequenceFallback, uint32_t, float, int32_t)>(::wxl::offsets::CM2Model::SetPrimaryBoneSequence);
            inline const auto CM2Model_SetSecondaryBoneSequence = reinterpret_cast<void(__fastcall*)(CM2Model*, void*, uint16_t, uint16_t, M2SequenceFallback, uint32_t, float)>(::wxl::offsets::CM2Model::SetSecondaryBoneSequence);
        }
    }

    // TSLink<CM2SequencePlayBack>::RawNext, inlined in Wow.exe: a function of its own here.
    static CM2SequencePlayBack * __cdecl TSLink_CM2SequencePlayBack_RawNext(TSLink_CM2SequencePlayBack* self)
    {
        using T [[maybe_unused]] = CM2SequencePlayBack;
        return self->m_next;
    }

    // TSGetLink<CM2SequencePlayBack>::Link, inlined in Wow.exe: a function of its own here.
    static TSLink_CM2SequencePlayBack * __cdecl TSGetLink_CM2SequencePlayBack_Link(CM2SequencePlayBack * nodeptr, ptrdiff_t linkoffset)
    {
        using T [[maybe_unused]] = CM2SequencePlayBack;
        return &static_cast<TSLinkedNode_CM2SequencePlayBack*>(nodeptr)->m_link;
    }

    // TSList<CM2SequencePlayBack, TSGetLink<CM2SequencePlayBack>>::Link, inlined in Wow.exe: a function of its own here.
    static TSLink_CM2SequencePlayBack * __cdecl TSList_CM2SequencePlayBack_TSGetLink_Link(TSList_CM2SequencePlayBack_TSGetLink_CM2SequencePlayBack* self, CM2SequencePlayBack * ptr)
    {
        using T [[maybe_unused]] = CM2SequencePlayBack;
        using TGetLink [[maybe_unused]] = TSGetLink_CM2SequencePlayBack;
        return ptr ? TSGetLink_CM2SequencePlayBack_Link(ptr, self->m_linkoffset) : &self->m_terminator;
    }

    // TSList<CM2SequencePlayBack, TSGetLink<CM2SequencePlayBack>>::RawNext, inlined in Wow.exe: a function of its own here.
    static CM2SequencePlayBack * __cdecl TSList_CM2SequencePlayBack_TSGetLink_RawNext(TSList_CM2SequencePlayBack_TSGetLink_CM2SequencePlayBack* self, CM2SequencePlayBack * ptr)
    {
        using T [[maybe_unused]] = CM2SequencePlayBack;
        using TGetLink [[maybe_unused]] = TSGetLink_CM2SequencePlayBack;
        return TSLink_CM2SequencePlayBack_RawNext(TSList_CM2SequencePlayBack_TSGetLink_Link(self, ptr));
    }

    // TSLink<CM2SequenceLoad>::Next, inlined in Wow.exe: a function of its own here.
    static CM2SequenceLoad * __cdecl TSLink_CM2SequenceLoad_Next(TSLink_CM2SequenceLoad* self)
    {
        using T [[maybe_unused]] = CM2SequenceLoad;
        return (reinterpret_cast<uintptr_t>(self->m_next) & 1) ? nullptr : self->m_next;
    }

    // TSGetLink<CM2SequenceLoad>::Link, inlined in Wow.exe: a function of its own here.
    static TSLink_CM2SequenceLoad * __cdecl TSGetLink_CM2SequenceLoad_Link(CM2SequenceLoad * nodeptr, ptrdiff_t linkoffset)
    {
        using T [[maybe_unused]] = CM2SequenceLoad;
        return &static_cast<TSLinkedNode_CM2SequenceLoad*>(nodeptr)->m_link;
    }

    // TSList<CM2SequenceLoad, TSGetLink<CM2SequenceLoad>>::Link, inlined in Wow.exe: a function of its own here.
    static TSLink_CM2SequenceLoad * __cdecl TSList_CM2SequenceLoad_TSGetLink_Link(TSList_CM2SequenceLoad_TSGetLink_CM2SequenceLoad* self, CM2SequenceLoad * ptr)
    {
        using T [[maybe_unused]] = CM2SequenceLoad;
        using TGetLink [[maybe_unused]] = TSGetLink_CM2SequenceLoad;
        return ptr ? TSGetLink_CM2SequenceLoad_Link(ptr, self->m_linkoffset) : &self->m_terminator;
    }

    // TSList<CM2SequenceLoad, TSGetLink<CM2SequenceLoad>>::Next, inlined in Wow.exe: a function of its own here.
    static CM2SequenceLoad * __cdecl TSList_CM2SequenceLoad_TSGetLink_Next(TSList_CM2SequenceLoad_TSGetLink_CM2SequenceLoad* self, CM2SequenceLoad * ptr)
    {
        using T [[maybe_unused]] = CM2SequenceLoad;
        using TGetLink [[maybe_unused]] = TSGetLink_CM2SequenceLoad;
        return TSLink_CM2SequenceLoad_Next(TSList_CM2SequenceLoad_TSGetLink_Link(self, ptr));
    }

    // TSList<CM2SequenceLoad, TSGetLink<CM2SequenceLoad>>::DeleteNode, inlined in Wow.exe: a function of its own here.
    static CM2SequenceLoad * __cdecl TSList_CM2SequenceLoad_TSGetLink_DeleteNode(TSList_CM2SequenceLoad_TSGetLink_CM2SequenceLoad* self, CM2SequenceLoad * ptr)
    {
        using T [[maybe_unused]] = CM2SequenceLoad;
        using TGetLink [[maybe_unused]] = TSGetLink_CM2SequenceLoad;
        T* next = TSList_CM2SequenceLoad_TSGetLink_Next(self, ptr);

        stock::CM2SequenceLoad_dtor(ptr, nullptr);
        stock::SMemFree(ptr, typeid(T).name(), SLOG_OBJECT, 0);

        return next;
    }

    // TSList<CM2SequenceLoad, TSGetLink<CM2SequenceLoad>>::Clear, inlined in Wow.exe: a function of its own here.
    static void __cdecl TSList_CM2SequenceLoad_TSGetLink_Clear(TSList_CM2SequenceLoad_TSGetLink_CM2SequenceLoad* self)
    {
        using T [[maybe_unused]] = CM2SequenceLoad;
        using TGetLink [[maybe_unused]] = TSGetLink_CM2SequenceLoad;
        T* node;

        while ((node = stock::TSList_CM2SequenceLoad_TSGetLink_CM2SequenceLoad_Head((TSList_CM2SequenceLoad_TSGetLink_CM2SequenceLoad*)(self), nullptr)) != nullptr) {
            TSList_CM2SequenceLoad_TSGetLink_DeleteNode(self, node);
        }
    }

    // TSList<CM2SequencePlayBack, TSGetLink<CM2SequencePlayBack>>::IsEnd, inlined in Wow.exe: a function of its own here.
    static int32_t __cdecl TSList_CM2SequencePlayBack_TSGetLink_IsEnd(CM2SequencePlayBack * ptr)
    {
        using T [[maybe_unused]] = CM2SequencePlayBack;
        using TGetLink [[maybe_unused]] = TSGetLink_CM2SequencePlayBack;
        return (reinterpret_cast<uintptr_t>(ptr) & 1) || !ptr;
    }

    // M2Array<M2CompBone>::Data, inlined in Wow.exe: a function of its own here.
    static M2CompBone * __cdecl M2Array_M2CompBone_Data(M2Array_M2CompBone* self)
    {
        using T [[maybe_unused]] = M2CompBone;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2CompBone>::operator[], inlined in Wow.exe: a function of its own here.
    static M2CompBone & __cdecl M2Array_M2CompBone_operator(M2Array_M2CompBone* self, uint32_t index)
    {
        using T [[maybe_unused]] = M2CompBone;
        return M2Array_M2CompBone_Data(const_cast<M2Array_M2CompBone*>(self))[index];
    }

    // M2Array<M2Sequence>::Data, inlined in Wow.exe: a function of its own here.
    static M2Sequence * __cdecl M2Array_M2Sequence_Data(M2Array_M2Sequence* self)
    {
        using T [[maybe_unused]] = M2Sequence;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2Sequence>::operator[], inlined in Wow.exe: a function of its own here.
    static M2Sequence & __cdecl M2Array_M2Sequence_operator(M2Array_M2Sequence* self, uint32_t index)
    {
        using T [[maybe_unused]] = M2Sequence;
        return M2Array_M2Sequence_Data(const_cast<M2Array_M2Sequence*>(self))[index];
    }

    // CM2Shared::LowPrioritySequenceLoadedCallback, Wow.exe 0x0083D840 (cdecl).
    void __cdecl CM2Shared_LowPrioritySequenceLoadedCallback(void * param)
    {
        CM2SequenceLoad* load = static_cast<CM2SequenceLoad*>(param);
        CM2Shared* shared = load->m_shared;

        shared->m_flags |= 0x10;
        stock::CM2Shared_FinishLoadingLowPrioritySequence_0083CA90(shared, nullptr, load->m_sequenceIndex, load->m_asyncObject);

        CM2SequencePlayBack* playback = stock::TSList_CM2SequencePlayBack_TSGetLink_CM2SequencePlayBack_Head((TSList_CM2SequencePlayBack_TSGetLink_CM2SequencePlayBack*)(&(load->m_playbacks)), nullptr);

        while (!TSList_CM2SequencePlayBack_TSGetLink_IsEnd(playback)) {
            CM2SequencePlayBack* next = TSList_CM2SequencePlayBack_TSGetLink_RawNext(&(load->m_playbacks), playback);

            if (playback->m_flags & 8) {
                stock::TSList_CM2SequencePlayBack_TSGetLink_CM2SequencePlayBack_DeleteNode((TSList_CM2SequencePlayBack_TSGetLink_CM2SequencePlayBack*)(&(load->m_playbacks)), nullptr, playback);
                playback = next;
                continue;
            }

            CM2Model* model = playback->m_model;

            if (stock::CM2Model_OnSequenceInterrupted(model, nullptr, M2Array_M2CompBone_operator(&(shared->m_data->m_bones), playback->m_boneIndex).m_boneId, playback->m_boneIndex)) {
                uint16_t boneIndex = playback->m_boneIndex;
                M2ModelBone* bone = &model->m_bones[boneIndex];

                if (playback->m_flags & 2) {
                    M2Sequence* sequence = &M2Array_M2Sequence_operator(&(shared->m_data->m_sequences), load->m_sequenceIndex);
                    bone->m_sequenceId = sequence->m_id;
                    bone->m_variationIndex = sequence->m_variationIndex;
                    stock::CM2Model_SetPrimaryBoneSequence(model, nullptr, load->m_sequenceIndex, playback->m_boneIndex, playback->m_fallback, playback->m_time, playback->m_speed, playback->m_flags & 1);
                    bone->m_sequence.m_pickRandomVariation = playback->m_flags & 4;
                } else {
                    stock::CM2Model_SetSecondaryBoneSequence(model, nullptr, load->m_sequenceIndex, boneIndex, playback->m_fallback, playback->m_time, playback->m_speed);
                    bone->m_secondarySequence.m_pickRandomVariation = playback->m_flags & 4;
                }

                playback->m_model = nullptr;
            }

            playback = next;
        }

        if (shared->m_flags & 0x20) {
            TSList_CM2SequenceLoad_TSGetLink_Clear(&(shared->m_sequenceLoads));
            shared->m_flags &= ~0x30u;
        } else {
            stock::CM2SequenceLoad_dtor(load, nullptr);
            stock::SMemFree(load, typeid(CM2SequenceLoad).name(), SLOG_OBJECT, 0);
            shared->m_flags &= ~0x10u;
        }
    }
}
