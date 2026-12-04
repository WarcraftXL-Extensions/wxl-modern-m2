// SPDX-License-Identifier: GPL-3.0-or-later
// The "wxl.creation-outfit" service (wxl-modern-m2): which retail outfit the character creation screen's new character
// wears, as retail's C_CharacterCreation.SetSelectedPreviewGearType(Enum.NewCharGear) chooses it. Retail's screen asks
// Preview while the race and class are chosen and Start in the customization. wxl-modern-m2 dresses the character with
// the retail items of CharacterLoadout: Purpose 1 for Preview, 9 for Start (its setting RetailCreationOutfit: 0 keeps
// CharStartOutfit and refuses the mode). A consumer copies this header and asks for the service:
//     const wxl::Service<WXL_CreationOutfitApi> outfit;  ...  if (outfit) outfit->SetPreviewGearType(gear);

#ifndef WXL_CREATION_OUTFIT_API_H
#define WXL_CREATION_OUTFIT_API_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define WXL_CREATION_OUTFIT_API_VERSION 1

/// Enum.NewCharGear (12.1.7, CharacterCustomizationSharedDocumentation.lua).
#define WXL_NEW_CHAR_GEAR_START   0
#define WXL_NEW_CHAR_GEAR_PREVIEW 1

typedef struct WXL_CreationOutfitApi
{
    uint32_t structSize;
    uint32_t apiVersion;

    /// The outfit a new character wears on the creation screen (WXL_NEW_CHAR_GEAR_*); a character shown dressed is
    /// dressed again at once when it changes (CCharacterCreation's own dressing, which the other extensions follow).
    /// @return nonzero when taken; 0 for an unknown value, or when the retail outfit is off (logged).
    int(__cdecl* SetPreviewGearType)(uint32_t gear);

    /// The outfit asked last (WXL_NEW_CHAR_GEAR_*).
    uint32_t(__cdecl* GetPreviewGearType)(void);
} WXL_CreationOutfitApi;

#ifdef __cplusplus
}

#include <wxl/Service.hpp>

template <>
struct wxl::ServiceTraits<WXL_CreationOutfitApi>
{
    using Table = WXL_CreationOutfitApi;
    static constexpr const char* kName = "wxl.creation-outfit";
    static constexpr uint32_t kVersion = WXL_CREATION_OUTFIT_API_VERSION;
};
#endif

#endif // WXL_CREATION_OUTFIT_API_H
