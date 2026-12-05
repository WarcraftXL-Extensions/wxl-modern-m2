// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Shared::SubstituteSimpleShaders: a newer skin's shader ids kept as the file gives them.

#include "bind/Newer.hpp"
#include "client/Types.hpp"
#include "native/Natives.hpp"

namespace wxl_modern_m2::native
{
    using namespace wxl_modern_m2::client;

    // CM2Shared::SubstituteSimpleShaders, Wow.exe 0x00836980 (thiscall): the client's own, but on a newer model.
    void __fastcall CM2Shared_SubstituteSimpleShaders(CM2Shared* self, void* /* edx */)
    {
        if (bind::Newer(self))
            return; // its coordinate combos are empty: nothing to compute them from
        g_original.substituteSimpleShaders(self, nullptr);
    }
}
