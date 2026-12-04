// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Shared::SkinProfileLoadedCallback. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#include "gen/Types.gen.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/CM2Shared.hpp"
#include "wxl/offsets/free/A.hpp"

namespace wxl_modern_m2::gen
{
    namespace
    {
        namespace stock
        {
            inline const auto CM2Shared_FinishLoadingSkinProfile = reinterpret_cast<int32_t(__fastcall*)(CM2Shared*, void*, uint32_t)>(::wxl::offsets::CM2Shared::FinishLoadingSkinProfile);
            inline const auto AsyncFileReadDestroyObject = reinterpret_cast<void(__cdecl*)(CAsyncObject *)>(::wxl::offsets::AsyncFileReadDestroyObject);
        }
    }

    // CM2Shared::SkinProfileLoadedCallback, Wow.exe 0x0083CB10 (cdecl).
    void __cdecl CM2Shared_SkinProfileLoadedCallback(void * param)
    {
        CM2Shared* shared = static_cast<CM2Shared*>(param);
        stock::CM2Shared_FinishLoadingSkinProfile(shared, nullptr, shared->m_asyncObject->m_size);
        stock::AsyncFileReadDestroyObject(shared->m_asyncObject);
        shared->m_asyncObject = nullptr;
    }
}
