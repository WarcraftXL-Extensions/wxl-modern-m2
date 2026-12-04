// SPDX-License-Identifier: GPL-3.0-or-later
// The "wxl.character-look" service (wxl-modern-m2) in C++: `Service<CharacterLook> looks;`. A consumer keeps a copy
// of this file and of CharacterLookApi.h.

#pragma once

#include "CharacterLookApi.h"

#include <wxl/Service.hpp>

/// One character's retail customization choices, set and read by subject (CharacterLookApi.h).
class CharacterLook
{
public:
    CharacterLook() = default;
    explicit CharacterLook(const WXL_CharacterLookApi* api) : m_api(api) {}

    const WXL_CharacterLookApi* operator->() const { return m_api; }

private:
    const WXL_CharacterLookApi* m_api = nullptr;
};

template <>
struct wxl::ServiceTraits<CharacterLook>
{
    using Table                           = WXL_CharacterLookApi;
    static constexpr const char* kName    = "wxl.character-look";
    static constexpr uint32_t    kVersion = 1;
};
