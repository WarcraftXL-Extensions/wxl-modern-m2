// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Shared::FinishLoadingLowPrioritySequence. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#include "gen/Types.gen.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/CM2Shared.hpp"

namespace wxl_modern_m2::gen
{
    namespace
    {
        namespace stock
        {
            inline const auto CM2Shared_FinishLoadingLowPrioritySequence_0083C6E0 = reinterpret_cast<int32_t(__fastcall*)(CM2Shared*, void*, uint32_t, uint8_t *, uint32_t)>(::wxl::offsets::CM2Shared::FinishLoadingLowPrioritySequence);
        }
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

    // CM2Shared::FinishLoadingLowPrioritySequence, Wow.exe 0x0083CA90 (thiscall).
    int32_t __fastcall CM2Shared_FinishLoadingLowPrioritySequence_0083CA90(CM2Shared* self, void* /* edx */, uint32_t sequenceIndex, CAsyncObject * object)
    {
        M2Sequence* sequence = &M2Array_M2Sequence_operator(&(self->m_data->m_sequences), sequenceIndex);

        if (!stock::CM2Shared_FinishLoadingLowPrioritySequence_0083C6E0(self, nullptr, sequenceIndex, static_cast<uint8_t*>(object->m_buffer), object->m_size)) {
            return 0;
        }

        for (uint16_t* alias = &sequence->m_aliasNext; *alias != sequenceIndex; alias = &M2Array_M2Sequence_operator(&(self->m_data->m_sequences), *alias).m_aliasNext) {
            if (!stock::CM2Shared_FinishLoadingLowPrioritySequence_0083C6E0(self, nullptr, *alias, static_cast<uint8_t*>(object->m_buffer), object->m_size)) {
                return 0;
            }
        }

        return 1;
    }
}
