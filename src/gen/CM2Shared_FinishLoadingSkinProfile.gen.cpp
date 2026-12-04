// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Shared::FinishLoadingSkinProfile. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#include "gen/Types.gen.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/CM2Model.hpp"
#include "wxl/offsets/CM2Shared.hpp"
#include "wxl/offsets/free/M.hpp"

namespace wxl_modern_m2::gen
{
    namespace
    {
        namespace stock
        {
            inline const auto M2Init_00835DF0 = reinterpret_cast<int32_t(__cdecl*)(uint8_t *, uint32_t, const M2Data &, M2Array_unsignedshort &)>(::wxl::offsets::M2Init_unsigned_short);
            inline const auto M2Init_00835C20 = reinterpret_cast<int32_t(__cdecl*)(uint8_t *, uint32_t, const M2Data &, M2Array_ubyte4 &)>(::wxl::offsets::M2Init_M2Loop);
            inline const auto M2Init_00835AE0 = reinterpret_cast<int32_t(__cdecl*)(uint8_t *, uint32_t, const M2Data &, M2Array_M2SkinSection &)>(::wxl::offsets::M2Init_M2Vertex);
            inline const auto M2Init_00835B30 = reinterpret_cast<int32_t(__cdecl*)(uint8_t *, uint32_t, const M2Data &, M2Array_M2Batch &)>(::wxl::offsets::M2Init);
            inline const auto CM2Shared_InitializeSkinProfile = reinterpret_cast<int32_t(__fastcall*)(CM2Shared*, void*)>(::wxl::offsets::CM2Shared::InitializeSkinProfile);
            inline const auto CM2Model_UnlinkFromCallbackList = reinterpret_cast<void(__fastcall*)(CM2Model*, void*)>(::wxl::offsets::CM2Model::UnlinkFromCallbackList);
            inline const auto CM2Model_InitializeLoaded = reinterpret_cast<int32_t(__fastcall*)(CM2Model*, void*)>(::wxl::offsets::CM2Model::InitializeLoaded);
        }
    }

    // CM2Shared::FinishLoadingSkinProfile, Wow.exe 0x00838490 (thiscall).
    int32_t __fastcall CM2Shared_FinishLoadingSkinProfile(CM2Shared* self, void* /* edx */, uint32_t size)
    {
        if (self->m_flags & 2) {
            return 1;
        }

        M2Data* data = self->m_data;
        M2SkinProfile* skinData = self->m_skinData;
        uint8_t* base = reinterpret_cast<uint8_t*>(skinData);

        if (!stock::M2Init_00835DF0(base, size, *data, skinData->m_vertices) || !stock::M2Init_00835DF0(base, size, *data, skinData->m_indices) || !stock::M2Init_00835C20(base, size, *data, skinData->m_bones) || !stock::M2Init_00835AE0(base, size, *data, skinData->m_skinSections) || !stock::M2Init_00835B30(base, size, *data, skinData->m_batches)) {
            (void)0;
            return 0;
        }

        if (!stock::CM2Shared_InitializeSkinProfile(self, nullptr)) {
            (void)0;
            return 0;
        }

        self->m_flags |= 2;

        while (self->m_callbackList) {
            CM2Model* model = self->m_callbackList;
            stock::CM2Model_UnlinkFromCallbackList(model, nullptr);
            stock::CM2Model_InitializeLoaded(model, nullptr);
        }

        return 1;
    }
}
