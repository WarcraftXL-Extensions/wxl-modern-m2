// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Model::GetCameraById. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#include "gen/Types.gen.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/CM2Model.hpp"
#include "wxl/offsets/free/A.hpp"

namespace wxl_modern_m2::gen
{
    namespace
    {
        namespace stock
        {
            inline const auto AsyncFileReadWait = reinterpret_cast<void(__cdecl*)(CAsyncObject *)>(::wxl::offsets::AsyncFileReadWait_);
            inline const auto CM2Model_InitializeLoaded = reinterpret_cast<int32_t(__fastcall*)(CM2Model*, void*)>(::wxl::offsets::CM2Model::InitializeLoaded);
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

    // M2Array<unsigned short>::Data, inlined in Wow.exe: a function of its own here.
    static unsigned short * __cdecl M2Array_unsigned_short_Data(M2Array_unsignedshort* self)
    {
        using T [[maybe_unused]] = unsigned short;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<unsigned short>::operator[], inlined in Wow.exe: a function of its own here.
    static unsigned short & __cdecl M2Array_unsigned_short_operator(M2Array_unsignedshort* self, uint32_t index)
    {
        using T [[maybe_unused]] = unsigned short;
        return M2Array_unsigned_short_Data(const_cast<M2Array_unsignedshort*>(self))[index];
    }

    // CM2Model::GetCameraById, Wow.exe 0x00827960 (thiscall).
    CCamera * __fastcall CM2Model_GetCameraById(CM2Model* self, void* /* edx */, uint32_t id)
    {
        if (!(self->m_fFlags & 1)) {
            CM2Model_WaitForLoad(self, nullptr);
        }

        M2Data* data = self->m_shared->m_data;

        if (id >= data->m_cameraIndicesById.m_count) {
            return nullptr;
        }

        uint16_t index = M2Array_unsigned_short_operator(&(data->m_cameraIndicesById), id);

        if (index == 0xFFFF) {
            return nullptr;
        }

        return self->m_cameras[index].m_camera;
    }
}
