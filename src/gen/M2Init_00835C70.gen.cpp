// SPDX-License-Identifier: GPL-3.0-or-later
// M2Init<M2Sequence>. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#include "gen/Types.gen.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/free/S.hpp"

namespace wxl_modern_m2::gen
{
    namespace
    {
        namespace stock
        {
            inline auto& s_sequenceIndex = *reinterpret_cast<uint32_t*>(::wxl::offsets::s_sequenceIndex);
        }
    }

    // M2Array<M2Sequence>::Set, inlined in Wow.exe: a function of its own here.
    static void __cdecl M2Array_M2Sequence_Set(M2Array_M2Sequence* self, const M2Sequence * data)
    {
        using T [[maybe_unused]] = M2Sequence;
        self->m_offset = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(data));
    }

    // M2Array<M2Sequence>::Relocate, inlined in Wow.exe: a function of its own here.
    static void __cdecl M2Array_M2Sequence_Relocate(M2Array_M2Sequence* self, const void * base)
    {
        using T [[maybe_unused]] = M2Sequence;
        M2Array_M2Sequence_Set(self, self->m_count ? reinterpret_cast<const T*>(static_cast<const uint8_t*>(base) + self->m_offset) : nullptr);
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

    // M2Init<M2Sequence>, Wow.exe 0x00835C70 (cdecl).
    int32_t __cdecl M2Init_00835C70(uint8_t * base, uint32_t size, const M2Data & data, M2Array_M2Sequence & array)
    {
        if (stock::s_sequenceIndex == 0xFFFFFFFF) {
            if (array.m_offset > size || array.m_offset + sizeof(M2Sequence) * array.m_count > size) {
                return 0;
            }

            M2Array_M2Sequence_Relocate(&(array), base);
        }

        for (uint32_t i = 0; i < array.m_count; i++) {
            M2Sequence* sequence = &M2Array_M2Sequence_operator(&(array), i);

            if (sequence->m_flags & 1) {
                sequence->m_flags |= 0x80;
            }

            switch (sequence->m_id) {
                case 0:
                case 4:
                case 5:
                case 13:
                case 41:
                case 42:
                case 43:
                case 44:
                case 45:
                case 69:
                case 119:
                case 120:
                case 143:
                case 223:
                    sequence->m_flags &= ~1u;
                    break;
                default:
                    break;
            }
        }

        return 1;
    }
}
