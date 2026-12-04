// SPDX-License-Identifier: GPL-3.0-or-later
// The retail player model (PlayerHdModel): a player drawn by the display of its race and sex's ChrModel
// (ChrModel.DisplayID, wxl.appearance) instead of its race's stock display, chosen by the client alone; the server
// still sends the stock display.
//
// In the world: CGUnit_C +0x9D4 (m_displayId) is the client's own display of a unit while
// it is not morphed (UNIT_FIELD_NATIVEDISPLAYID == UNIT_FIELD_DISPLAYID): RefreshDataPointers (0x0072D940),
// DisplayInfoNeedsUpdate (0x0072A480), GetModelData (0x00717A20, the model's file through GetModelFileName 0x00717B20)
// and GetPortraitDisplayId (0x00616B10) all take it then; the client sets it for a shapeshift it suppresses
// (PreemptivelyCancelShapeshift 0x00721CF0: the native display) and a hostile critter's look (UpdateCritterDisplay
// 0x0072E270), and puts it back to 0. A player whose native display is its race's stock one (ChrRaces, through
// GetDisplayIdFromRaceAndGender 0x006D5C30) gets the retail display there, given again before each of the three readers
// (the client's 0, or its native display, taken as "not overridden"). A morph or a shapeshift (the descriptor's display
// not the native one) is drawn as before: the client reads the descriptor then. No table row is changed: other players
// of the race are left to the setting.
//
// The character selection and creation screens take their model from Player_C_GetModelName (0x006DC810, its only
// callers CCharacterCreation::RebuildCharacterModel and CCharacterSelection::SelectCharacter): the retail display's model
// there. GetDisplayIdFromRaceAndGender itself is left: CCharacterSelection::Shutdown keeps the stock display in
// CGPlayer_C::s_displayId, which InitializeActivePlayerComponent (0x0071CFA0) compares with the descriptor's (the
// stock display) to hand the selected character's model and component on to the world.
// The character frame, dress-up and inspect models (CGCharacterModelBase::SetUpModel 0x005975E0) duplicate the unit's own
// model (GetDuplicateUnitCharacterModel): the retail one.

#pragma once

#include <cstdint>

namespace wxl_modern_m2::character::player
{
    /// PlayerHdModel: 0 off, 1 the active player (and the selection and creation screens), 2 every player.
    void Configure(uint32_t mode);
    uint32_t Mode();

    /// The retail display of a race and sex: its ChrModel's (wxl.appearance), when it is not the stock one and the
    /// client's CreatureDisplayInfo holds it (with its CreatureModelData); 0 for none.
    uint32_t RetailDisplay(uint32_t race, uint32_t sex);

    /// Lays the hooks (false: not all in, every player drawn by its display).
    bool Install();

    /// The CreatureModelData row a unit's model is made from now (CGUnit_C::GetModelData through the native: its
    /// look's conditional model for a player drawn by its retail display); null when the natives are not in.
    const void* ModelRowOf(uint8_t* unit);

    /// The CreatureModelData row the selection or creation screen makes the model of a race and sex from: its retail
    /// display's model, or the conditional model of its look (the list set for `subject` when `hasSubject`,
    /// wxl.character-look; ForcedChoices); null when the race and sex have no retail display (the client's own).
    const uint8_t* ScreenModelRow(uint32_t race, uint32_t gender, bool hasSubject, uint64_t subject);

    // The natives.
    void __fastcall CGUnit_C_RefreshDataPointers(uint8_t* unit, void* edx);
    int32_t __fastcall CGUnit_C_DisplayInfoNeedsUpdate(uint8_t* unit, void* edx);
    void* __fastcall CGUnit_C_GetModelData(uint8_t* unit, void* edx);
    int32_t __fastcall CGUnit_C_CanEquipItemsInThisForm(uint8_t* unit, void* edx);
    void* __cdecl Player_C_GetModelName(uint32_t race, uint32_t gender);

    /// The display the client is to take for a unit (its m_displayId set or put back), for the tests.
    void Prime(uint8_t* unit);
}
