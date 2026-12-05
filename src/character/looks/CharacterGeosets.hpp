// SPDX-License-Identifier: GPL-3.0-or-later
// Retail character models' geosets, decided where the client decides a character's (CCharacterComponent::
// GeosRenderPrep, Wow.exe 0x004ED900) and a creature's (CCharacterComponent::ApplyMonsterGeosets, 0x004E7790).
//
// A character whose race and sex wxl.appearance (wxl-db2) pairs with a ChrModel and whose model is a newer
// one shows its customization recipe: its choices from the client's five appearance bytes (ChrCustomizationConversion),
// its class's eyes and the requirements between choices, every option without one given its first choice; the
// geosets those choices show, the ones their options govern hidden, the others at their group's default. Its equipment
// then sets its geosets as the client sets them. Any other character, the client's own.
//
// The look of one character (`Look`) is what a later step (the 2048x1024 skin sheet composed from the recipe's
// texture layers: CCharacterComponent::CreateBaseTexture, PrepSections) takes too: it is built once per prep from
// the same choices.

#pragma once

#include "character/looks/Looks.hpp"
#include "client/Types.hpp"

#include "wxl/abi/Appearance.h"

#include <cstdint>
#include <vector>

namespace wxl_modern_m2::character
{
    /// One retail character's appearance: its ChrModel, choices and the geosets they decide.
    struct Look
    {
        uint32_t chrModel = 0;
        std::vector<uint32_t> choices;
        std::vector<uint16_t> shown;    ///< the recipe's geosets
        std::vector<uint16_t> governed; ///< every geoset its options decide (shown only when in `shown`)
        std::vector<WXL_TextureLayer> layers; ///< the recipe's texture layers, by paint order (ChrModelTextureLayer)
        uint32_t extra = 0; ///< the NPC's CreatureDisplayInfoExtra row its choices came from, 0 when from the bytes
        uint32_t named = 0; ///< how many choices that row names (CreatureDisplayInfoOption)

        /// What the choices name beside the recipe (ExtrasForCharacter); `extras` false without it.
        bool extras = false;
        uint32_t elements[WXL_ELEMENT_KINDS] = {}; ///< the look's elements by target (WXL_ELEMENT_*)
        uint32_t missingRows = 0;                  ///< elements whose target row the set lacks
        std::vector<WXL_AttachedModel> attached;   ///< its skinned models: a collection file and a geoset of it each
        std::vector<WXL_BoneSet> boneSets;         ///< its faces' bone sets (character/looks/FaceBones.hpp)
        std::vector<WXL_ItemGeoModify> itemGeoModifies; ///< its changes to its items' geosets
        uint32_t condModel = 0;                    ///< the CreatureModelData a choice draws it with instead, or 0
        uint32_t condModelFile = 0;                ///< that model's FileDataID

        /// The choices ForcedChoices put in (the choice, and the one it replaced or 0): empty for any other look.
        struct Forced
        {
            uint32_t choice, replaced;
        };
        std::vector<Forced> forced;

        /// The subject the look was built for (character/looks/Looks.hpp: the creation screen's character, a player's
        /// GUID) and the revision of its list then; `hasSubject` false for a character of none (an NPC, a corpse).
        bool hasSubject = false;
        uint64_t subject = 0;
        uint32_t revision = 0;
        /// The subject's list as it was set, each entry with what the look made of it (ResolveGivenChoices:
        /// WXL_GIVEN_*; 255 when the service lacks it, the list then unused).
        /// Empty when no list is set.
        std::vector<WXL_GivenChoice> given;
    };

    /// Binds a look's texture slots the client's component leaves without a texture: every slot but the skin sheet
    /// (type 1, the component's own composition), each from its recipe's layers. A slot of one layer takes that
    /// layer's texture (ChrCustomizationMaterial -> TextureFileData, named by wxl.fdid); a slot of several is the
    /// composition's (not made yet: its first layer bound, logged). Through the client's CM2Model::ReplaceTexture
    /// (kept for later when the model is not loaded); the textures are the client's own BLP textures, made again by
    /// it after a device reset.
    void BindLookTextures(client::CM2Model* model, const Look& look);

    /// The client's five appearance bytes as ChrCustomizationConversion names them (OptionID 1 to 5).
    struct LegacyBytes
    {
        uint8_t skin, face, hairStyle, hairColor, facialHair;
    };

    /// The look of a race and sex's ChrModel for those bytes (null: none, each option's first choice) and class
    /// (6: the death knight's eyes; 0: none). False when the service or the ChrModel is absent.
    /// An NPC component's `extraId` (its CreatureDisplayInfoExtra row; 0 for none) whose row names its look
    /// (CreatureDisplayInfoOption) takes those choices as they are, the bytes unused.
    /// With `force`, the choices of ForcedChoices that belong to an option of the ChrModel replace that option's.
    /// `given`: the subject the character is of and its list (character/looks/Looks.hpp), whose kept entries stand for
    /// their options over the bytes; unused for an NPC whose row names its look.
    bool BuildLook(uint32_t race, uint32_t sex, uint32_t classId, const LegacyBytes* bytes, Look& out, uint32_t extraId = 0,
                   bool force = false, const looks::Given* given = nullptr);

    /// The option of a ChrModel a choice is a choice of, 0 when it is none of that model's (kept once asked).
    uint32_t OptionOf(uint32_t chrModel, uint32_t choice);

    /// Whether a component is one the client holds now (from its Init to its FreeComponent).
    bool Drawn(const void* component);
    /// The component a model is drawn by (CCharacterComponent::Init to FreeComponent), null for any other model.
    const void* ComponentOfModel(const void* model);

    /// Whether a component is an NPC's (built from its CreatureDisplayInfoExtra row; known with RetailNpcLooks or
    /// wxl.character-look, which lay CGUnit_C::BuildComponentObject's hook).
    bool NpcComponent(const void* component);

    /// Whether a component's character is drawn by its race and sex's retail model (a body of a ChrModel): a race
    /// and sex wxl.appearance pairs with a ChrModel, not an NPC's, and a player PlayerHdModel draws so (2: every
    /// one; 1: the active player and the interface's characters, not another unit's).
    bool RetailBody(const void* component);

    /// A harness: a component held as CCharacterComponent::Init records it (a null model: let go).
    void DrawsForTest(const void* component, const void* model);

    /// Bumped at each change of ForcedChoices.
    uint32_t ForcedGeneration();

    /// The wxl.appearance table the looks are built from (null: not published).
    const WXL_AppearanceApi* AppearanceTable();

    /// ForcedChoices (developer, followed live): ChrCustomizationChoice ids, separated by spaces or commas, put in
    /// the look of the active player and of the interface's character models (selection, creation, paper doll,
    /// dress-up) in place of their option's choice, whatever their requirements; the other options keep theirs. No
    /// other unit's look changes. Empty: nothing is forced. A look is built when its character's geosets are decided:
    /// a change shows at the character's next one (an item put on or taken off, a new login).
    void SetForcedChoices(const char* text);

    /// The look of a component drawing a retail ChrModel (its model chunked, a ChrModel for its race and sex, its class's
    /// eyes as GeosRenderPrep decides them), built as GeosRenderPrep builds it and not logged; false for any other.
    bool ComponentLook(const void* component, Look& look);

    /// Shows a look on a model whose geosets are all hidden: geoset 0; each group's x01 except eye effects (17)
    /// and earrings (35), the ears (7) at 702 as the client's defaults have them; every geoset of group 32; then the
    /// governed ones hidden and the recipe's shown. Calls the client's CM2Model::SetGeometryVisible (kept for later when
    /// the model is not loaded yet).
    void ShowLook(client::CM2Model* model, const Look& look);

    /// An item's geoset `geoset` shown in place of the geosets `first` to `last` (its group), as the client's
    /// GeosRenderPrep does; but on a loaded model whose skin lacks the geoset (a retail mechagnome's heavy belt, 1802),
    /// nothing changed: the group stays as the look set it (not confirmed what retail does there;
    /// items::ItemGeosetTakesGroup), told once a model and geoset. False when the geoset was left out.
    bool ShowItemGeoset(client::CM2Model* model, uint32_t first, uint32_t last, uint32_t geoset);

    /// The table BuildLook asks instead of the published wxl.appearance (a harness hands its own; null: the service).
    void UseAppearance(const WXL_AppearanceApi* table);

    /// Whether retail characters are on (RetailCharacters) and the natives are in.
    void Configure(bool on, bool textures = true, bool creatures = true);

    /// A retail creature display's geosets (CreatureDisplayInfoGeosetData through wxl.appearance): 1 to 899 hidden,
    /// then each row's group hidden and its geoset shown. False when the display has none (left to the client).
    bool ShowCreatureGeosets(client::CM2Model* model, uint32_t displayId);
    bool On();

    /// The CreatureDisplayInfoExtra row an NPC component was built from (CGUnit_C::BuildComponentObject); 0 forgets
    /// it (CCharacterComponent::AllocComponent handing the address out again). Only the address is kept, never read.
    void RememberNpcExtra(const void* component, uint32_t extraId);

    /// RetailRaceNpcs: an NPC of a race CharSections has no row for (a race wxl-db2 adds to ChrRaces), drawn by a
    /// chunked model of a ChrModel, its skin baked: its component made ready in CCharacterComponent::Init as the
    /// client makes one, past the CharSections check (the calls after it find no variation and do nothing).
    void ConfigureRaces(bool raceNpcs);

    /// RetailRaceComposed (after Install, once the skin sheet compositor is known to be in): a character of such a race
    /// whose skin is not baked (a mirror image, CGUnit_C::OnReceiveMirrorImageDataFromServer 0x00730290) has its five
    /// appearance bytes held to ChrCustomizationConversion's values in
    /// CCharacterComponent::ValidateComponentData, which puts them to 0 for a race of no CharSections row, and its
    /// component made ready past Init's check (FinishPastSections), its sheet the compositor's. True when on.
    bool ConfigureComposedRaces(bool on);

    /// Whether CCharacterComponent::FreeComponent is hooked (after Install): the skin sheet's before and after run.
    bool FreeSeen();

    /// What ValidateComponentData's detour does after the client's (RetailRaceComposed): a ComponentData (int32 fields)
    /// of a race of no CharSections base skin and of a ChrModel has its five bytes given back held to
    /// ChrCustomizationConversion's values (`given`: the five as they were before the client's validation, in the
    /// conversion's order: skin, face, hair style, hair colour, facial hair). False when the race is not such a race.
    bool HoldRaceBytes(int32_t* data, const int32_t* given, int32_t context);
    /// A harness: RetailRaceComposed without its hooks.
    void ComposedRacesForTest(bool on);

    /// The rest of CCharacterComponent::Init past its CharSections check, for a component the client's Init left
    /// unready (`priority` Init's second argument): done when its race is in ChrRaces with a ChrModel and its model
    /// chunked, its skin baked and that skin made (RetailRaceNpcs), or its skin not baked and its ChrModel of a sheet
    /// layout (RetailRaceComposed). True when the component is ready.
    bool FinishPastSections(void* component, uint32_t priority);

    /// RetailNpcLooks (an NPC's choices from its extra row), RetailHdFallback (a chunked character model of no ChrModel:
    /// the item groups past 2000 at x01) and RetailHdFallbackHideCustom (and every other geoset past 2000 hidden).
    void ConfigureLooks(bool npcLooks, bool hdFallback, bool hideCustom);

    /// RetailGeosetGroups: a geoset a look's choice shows sets its whole group (the group's other geosets hidden, its
    /// default x01 included), as a creature display's geoset data does. RetailHairColorTextures: the client's
    /// CharSections hair texture (CCharacterComponent::ReplaceHairTexture: a hair colour or a beard set) is never
    /// bound to a retail model, the look's texture slots are bound instead.
    void ConfigureFixes(bool geosetGroups, bool hairColorTextures);

    /// RetailConditionalModels: the CreatureModelData a player of a race and sex is drawn with instead of its
    /// ChrModel's display's model: the conditional model its look's choices name (ChrCustomizationCondModel: an orc
    /// man's "Upright" choice names 10882, orcmaleupright.m2), 0 for none. The look is the one of no appearance
    /// bytes (no byte decides a conditional model: the option is not one of the client's five), with ForcedChoices
    /// when `forced` (the active player, the selection and creation screens). Kept per race, sex and `forced` until
    /// ForcedChoices changes: asked at every unit update.
    uint32_t ConditionalModel(uint32_t race, uint32_t sex, bool forced);
    void ConfigureConditionalModels(bool on);

    /// RetailItemGeosetChanges: a look's changes to its items' geosets (ChrCustItemGeoModify: in a geoset group, an
    /// item's value shown as another), applied where the client shows the item's geoset. Asked for the cloak (group
    /// 15), the only group the 12.1.7 table names (an undead's "Mottled" or "Fresh" skin: 1502 to 1510 shown as 1511
    /// to 1519).
    void ConfigureItemGeosets(bool on);

    /// Lays the native over CCharacterComponent::GeosRenderPrep and the wrapper over ApplyMonsterGeosets (false: not all in).
    bool Install();

    // The native and the wrapper.
    void __fastcall CCharacterComponent_GeosRenderPrep(void* self, void* edx);
    void __cdecl CCharacterComponent_ApplyMonsterGeosets(client::CM2Model* model, const void* displayRec);
}
