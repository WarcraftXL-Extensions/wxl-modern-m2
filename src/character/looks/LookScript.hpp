// SPDX-License-Identifier: GPL-3.0-or-later
// LookScript: a developer's script functions over the "wxl.character-look" service (character/looks/LookScript.cpp).

#pragma once

#include "wxl/abi/Lua.h"

namespace wxl_modern_m2::character::looks
{
    /// Adds WXL_SetCharacterLook, WXL_ClearCharacterLook, WXL_GetCharacterLook and WXL_ListCharacterLook to every
    /// script context through the core's wxl.lua service. False when not all four were added.
    bool RegisterScript(const WXL_LuaApi& lua);
}
