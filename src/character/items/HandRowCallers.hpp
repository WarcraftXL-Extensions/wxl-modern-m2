// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// The client's reads of an ItemDisplayInfo row that gate AddHandItem on a display alone.
//
// Three calls of WowClientDB_RLE<ItemDisplayInfoRec>::GetRecord (0x004CFD90) read a weapon's row from its display id
// and draw nothing when the client's table has no row of it (`test` of the result, then a jump past
// CCharacterComponent::AddHandItem 0x004EACD0). From the bytes of Wow.exe (each call `mov ecx, 0x00AD3DDC`,
// g_itemDisplayInfoDB, then `call 0x004CFD90`; tests/HandRowCallersTest.cpp), in the character selection, the character
// creation and the dress-up model frame code. The world asks a weapon's display through VisibleItem_C::GetDisplayID,
// which a retail item answers with its tag: there, its weapon is drawn.

#include "wxl/offsets/WowClientDB_RLE.hpp"
#include "wxl/offsets/free/G.hpp"

#include <cstdint>

namespace wxl_modern_m2::character::items::hand_rows
{
    /// The caller of GetRecord, by the address its call returns to.
    struct Caller
    {
        uint32_t returnsTo; ///< the instruction after `call 0x004CFD90`
        const char* who;    ///< the screen it dresses, for the log
    };

    inline constexpr uint32_t kGetRecord = ::wxl::offsets::WowClientDB_RLE_ItemDisplayInfoRec::GetRecord;
    inline constexpr uint32_t kItemDisplayInfoDb = ::wxl::offsets::g_itemDisplayInfoDB;

    inline constexpr Caller kCallers[] = {
        // CCharacterSelection::ShowCharacter (0x004E3CD0), call at 0x004E3F8B: the selection screen's hands.
        {0x004E3F90, "the selection screen (CCharacterSelection::ShowCharacter)"},
        // CCharacterCreation::Dress (0x004E0FD0), call at 0x004E106A: an existing character dressed again on the
        // creation screen.
        {0x004E106F, "the creation screen (CCharacterCreation::Dress)"},
        // CGDressUpModelFrame::TryOnWithVisual (0x005980D0), call at 0x00598717: the hands of every DressUpModel.
        // CGDressUpModelFrame::SetModel (0x005989E0) tries each visible item on: the dressing room and the retail
        // character sheet, whose ModelScene actors are DressUpModels.
        {0x0059871C, "a DressUpModel (CGDressUpModelFrame::TryOnWithVisual: the dressing room, the character sheet)"},
    };

    /// The screen a GetRecord call dresses, null for any other caller.
    inline const char* CallerName(uint32_t returnsTo)
    {
        for (const Caller& c : kCallers)
            if (c.returnsTo == returnsTo)
                return c.who;
        return nullptr;
    }
}
