// SPDX-License-Identifier: GPL-3.0-or-later
// The "wxl.character-look" service (api/CharacterLookApi.h): the retail customization choices of one character, set
// and read by another module, and what draws them.
//
// Where a character's look is decided (from Wow.exe 3.3.5):
//  - a look is built from the component's race, sex, class and five appearance bytes each time one of these asks
//    (character/looks/CharacterGeosets.cpp, RetailLookOf): CCharacterComponent::GeosRenderPrep (0x004ED900: geosets,
//    texture slots, face bones, skinned models), the skin sheet's job (character/sheet/SkinSheet.cpp, BuildJob) and
//    CCharacterComponent::ReplaceHairTexture (0x004EA150). Nothing of a look is kept between two of them;
//  - GeosRenderPrep runs when the component's flag 0x4 is set (CCharacterComponent::RenderPrep 0x004F1520), at once
//    when no section of the sheet is dirty, else with the sheet, when its request is finished
//    (ProcessFinishedRequest 0x004F0E80);
//  - the client sets those marks itself when an item or an appearance byte changes (its setters, SetDirtySections
//    0x004E8E20), and a unit's component is asked every frame it may be drawn (CGUnit_C::ShouldRender), the screens'
//    when they change it (CGlueLoading::StartLoad 0x004E6AE0).
// So a list set on a character already drawn needs exactly the client's own marks: flag 0x4, every section dirty,
// and one RenderPrep to queue the component. Its geosets are then decided with its next sheet, never before.
//
// The model is another matter: it is chosen when it is made (CGUnit_C::GetModelData 0x00717A20 in the world,
// Player_C_GetModelName 0x006DC810 on the screens), so a list that names another model (a conditional model) has
// the model made again, through the client's own functions, at the next frame (LookModelRebuild):
//  - in the world, CGUnit_C::UpdateDisplayInfo(1) (0x0073E410), what SMSG_FORCE_DISPLAY_UPDATE's handler
//    (0x00716CD0) calls: the model made from GetModelFileName, the component freed and built again;
//  - on the creation screen, CCharacterCreation::InitCharacterComponents (0x004E13A0) with the character's own
//    race, sex, class and bytes, then CGlueLoading::StartLoad, as SetSelectedSex (0x004E1540) does;
//  - on the selection screen, nothing: the look's model is the one of the list set when the character is shown.
//
// Which subject a component is the character of:
//  - the creation screen's (CCharacterCreation::m_character, 0x00B6B1A0): WXL_LOOK_SUBJECT_CREATION;
//  - a selection screen's (CCharacterSelection::s_characterList, 0x00B6B238: count +0x04, rows of 0x198 bytes at
//    +0x08, each a CHARACTER_INFO whose GUID is at +0x00 and its component at +0x188): that character's GUID. The
//    selected one's component is handed on to the world as the active player's (CCharacterSelection::Shutdown,
//    CGUnit_C::InitializeActivePlayerComponent 0x0071CFA0): it keeps its subject, the same GUID;
//  - a player unit's (CGUnit_C::BuildComponentObject 0x0071D010 with a player): the unit's GUID;
//  - a dress-up frame's (CGDressUpModelFrame::SetModel 0x005989E0: its unit's GUID at +0x368, a player's): that GUID.
// Any other component (an NPC's, a corpse's, a mirror image's) has no subject: its bytes, as before.
//
// Main thread only: every call, every map here.

#pragma once

#include "api/CharacterLookApi.h"

#include <cstdint>
#include <vector>

namespace wxl_modern_m2::character
{
    struct Look;
}

namespace wxl_modern_m2::character::looks
{
    /// CharacterLooks (the lists drawn; off: every character its bytes' look, Set refused) and LookModelRebuild.
    /// Followed live: a change of the first decides every drawn character of a list again.
    void Configure(bool on, bool modelRebuild);
    bool On();

    /// The list a component's character is given.
    struct Given
    {
        uint64_t subject = 0;
        uint32_t revision = 0;                               ///< the subject's (0: never set)
        const std::vector<WXL_LookChoice>* choices = nullptr; ///< null: no list set
    };

    /// The subject of a component and its list; false for a component of no subject, or with the service off.
    bool For(const void* component, Given& out);

    /// The component the client is about to make (CCharacterComponent::AllocComponent) is a player unit's or a
    /// dress-up frame's of that GUID; `Made` is called with each component made, `NoNext` once the maker returns.
    void NextIsUnit(uint64_t guid);
    void NextIsFrame(uint64_t guid);
    void NoNext();
    void Made(const void* component);

    /// A component freed, or its address handed out again: forgotten.
    void Gone(const void* component);

    /// A component's geosets were decided from that look (the retail branch of GeosRenderPrep). `sheetFollows`:
    /// its skin sheet is the compositor's (SheetShown tells when it is on); else the look is whole now.
    void GeosetsDecided(const void* component, const Look& look, bool sheetFollows);

    /// A component's composed sheet, made from the look of that revision, is on its model.
    void SheetShown(const void* component, uint32_t revision);

    /// The CreatureModelData a player of that subject is drawn with instead of its display's model (its look's
    /// conditional model), for the race and sex its model is made for; false when the subject has no list (the
    /// caller's own rule then). `forced`: with ForcedChoices.
    bool ConditionalModel(uint64_t subject, uint32_t race, uint32_t sex, bool forced, uint32_t& model);

    /// The subject whose model the selection or creation screen is making now (Player_C_GetModelName): the
    /// creation screen's while CCharacterCreation::InitCharacterComponents runs, else the selected character's
    /// GUID when its race and sex are those asked; false for neither.
    bool ScreenSubject(uint32_t race, uint32_t sex, uint64_t& subject);

    /// Lays the hooks the subjects need (the creation screen's model being made, a dress-up frame's unit), starts
    /// the frame's work and publishes the service. False when the service is not published.
    bool Install();

    /// The service's table (also for a harness).
    const WXL_CharacterLookApi* Table();

    /// Once a frame (the Update event): the models to make again, the minute's line. Nothing of the client is read
    /// unless a list was set or the client entered a world.
    void Frame();

    /// The client entered or left a world: the active player's model is checked against its look once it exists.
    void WorldEntered();
    void WorldLeft();

    /// A harness: every list, component and listener forgotten.
    void ResetForTest();
}
