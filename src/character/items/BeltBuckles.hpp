// SPDX-License-Identifier: GPL-3.0-or-later
// A retail belt's buckle: the model a waist item's ItemDisplayInfo names, attached to a retail character's
// model at its BeltBuckle attachment. The 3.3.5 client attaches no model to a belt (CCharacterComponent::AddItem,
// 0x004F2640: slot 4 takes its body textures alone).
//
// What says how:
//  - the 12.1.7 waist displays (ItemAppearance.DisplayType 4, 4 819 of them): 2 765 name a model of ModelType 0 in
//    their slot 0 (an attached model), 2 758 of these resources have one file and no ComponentModelFileData row (one
//    model for every race and sex); e.g. item 160734 -> ItemDisplayInfo 172337: ModelResourcesID 49404 (FileDataID
//    2055135, item\objectcomponents\waist\buckle_cloth_nazmirraid_d_01.m2, one bone), item 180560 -> 150710: 37863
//    (1309278, buckle_leather_raidroguemythic_q_01.m2, four bones). Their GeoBox lies around the origin: a model laid
//    at a point, not one that follows the character's bones;
//  - the documented M2 attachments: 53 is BeltBuckle (Mists on). Every HD skeleton of the deployment (its .skel, SKA1)
//    has attachment 53, at the front of the waist (e.g. humanmale_hd: bone 168, (0.2, 0, 1.134)); the model loader moves
//    SKA1 into the model's attachments (bind/Skeleton.cpp), so CM2Model::AttachToParent (0x00831630) finds it in the
//    lookup (count 75 > 53);
//  - CCharacterComponent::AddLink (0x004EAA70): CM2Scene::CreateModel, its object skin (texture type 2), the item's
//    visual, CM2Model::DetachAllChildrenById(link) then AttachToParent(link): the parent holds the one reference, so
//    DetachAllChildrenById (0x00827560) frees the model and the parent's own destruction frees it as it does a helm.
// A waist display whose slot 0 is no attached model but whose slot 1 is (32 displays) takes slot 1's at the same
// point (chosen, not confirmed against retail); a display with two (24) draws slot 0's alone. ModelType 1 models of a
// belt (595 displays) follow the bones (character/items/ItemCollections.hpp).
//
// A model of ModelType 0 is not always laid at a point. From the 12.1.7 tables and the deployed files read by
// collections::CapeRig's rule:
//  - ItemDisplayInfo 173880 (the belt of the dressed NPC outfit 142144) and 174049 name, in slot 1 and as ModelType 0,
//    resource 45576: collections_armor_kultirasnpccivilian_c_01_hu_f.m2 and its race files, the very file the outfit's
//    chest (173879, 173903) and boots (173904) name as ModelType 1. Its GeoBox spans z 0.11 to 1.74 (a whole outfit in
//    the character's space), its key bones have its SpineLow at a character's height; slot 0 names nothing;
//  - laid at BeltBuckle (53, z 1.13 on humanmale_hd) by AddLink, the whole file was drawn (AddLink shows every geoset,
//    RetailBuckleGeosets hides group 18's others alone) in its rest pose about the waist: the coat's tails at the
//    chest, its collar above the head, a second outfit over the one the chest's collection drew (displays
//    173879 173880 173437 163242 of outfit 142144);
//  - of the 308 deployed buckle files (objectcomponents\waist), none is skinned that way (300 without key bones, 8
//    with key bones about their origin); 9 622 of the collections' are.
// So a waist model of ModelType 0 whose file is skinned to the character (Rig::Follows) is no buckle: it is drawn as
// the belt's collection, group 18 alone (RetailBeltSkinnedModels). Not confirmed: that the retail client tells them
// apart by the file (its code is not read; any model of a slot without an attachment can be drawn as a collection).

#pragma once

#include "character/items/ItemAppearance.hpp"

#include <cstdint>

namespace wxl_modern_m2::character::items::buckles
{
    /// The character model's BeltBuckle attachment (the documented M2 attachment list, Mists on).
    inline constexpr uint32_t kLink = 53;
    /// CCharacterComponent's item slot of a belt (AddItemBySlot 0x004F2880: equipment slot 5 -> item slot 4).
    inline constexpr uint32_t kWaistSlot = 4;

    enum class Kind : uint32_t
    {
        None,       ///< the display names no attached model (a belt of textures alone, or one of ModelType 1 alone)
        Attached,   ///< `model` is the buckle
        NoFile,     ///< an attached model named, no file of its resource fits the wearer
    };

    struct Choice
    {
        Kind kind = Kind::None;
        uint32_t modelIndex = 0;  ///< the display's model slot drawn
        bool otherLeft = false;   ///< the other slot names an attached model too, not drawn
        Model model;
        int32_t skinnedIndex = -1; ///< a slot of ModelType 0 left out, its file skinned to the character
        uint32_t skinnedFile = 0;  ///< that slot's file
    };

    /// Whether a model file (FileDataID) is skinned to its character (collections::Rig::Follows): the client's part
    /// reads the file, a test makes it up.
    using SkinnedFile = bool (*)(void* context, uint32_t fdid);

    /// The buckle of a waist display for a wearer: its first model slot of ModelType 0 with a resource (slot 1 only when
    /// slot 0 has none; not confirmed against retail), its file and textures as AttachedModel picks them. With
    /// `skinned`, a slot whose file it says is skinned to the character is left out (`skinnedIndex`): the belt's
    /// collection, not its buckle.
    Choice Choose(Source& source, const Display& display, const Wearer& wearer, SkinnedFile skinned = nullptr, void* context = nullptr);

    /// The geoset of group 18 a buckle shows, the group's others hidden (RetailBuckleGeosets): 1801 + its
    /// display's GeosetGroupOverride, or + AttachmentGeosetGroup[0] when the override is 0; 0 (an override of -1, or past
    /// 1899) is none of the group. In the 12.1.7 references, waist displays of a ModelType 0 model: 48 displays name a
    /// buckle file with both 1801 and 1802 (belt_plate_raidwarriorgoblin_d_01: the same 114 vertices twice, 1801 the
    /// metal alone, 1802 the metal with its emissive third layer and two additive glows; the demon hunter's
    /// belt_leather_raiddemonhuntermidnight_d_01: a glow of 12 triangles or of 40), 24 with GeosetGroupOverride 0 and
    /// 24 with 1, in pairs whose every other field and texture is the same (item 228873: modifier 0, 1, 4 -> 0,
    /// modifier 3, its mythic look, -> 1); 182 name a file with 1802 alone, 95 of override 0 and 87 of 1, its 1802
    /// an additive glow in 16 of 17 files; AttachmentGeosetGroup[0] is 0 on every one but one (override 1, a file of
    /// 1802 alone). Not confirmed: that the client shows 1801 + the override, as AttachmentGeosetGroup is read on a
    /// collection (the retail client's code is not read).
    uint16_t ShownGeoset(const Display& display);

    /// RetailBuckleTextures (a buckle's textures past its object skin bound from its display), RetailBuckleGeosets
    /// (its group 18 by ShownGeoset) and RetailBeltSkinnedModels (a waist model of ModelType 0 skinned to the character
    /// drawn as the belt's collection); read at start.
    void Configure(bool textures, bool geosets, bool skinnedModels);

    /// RetailBeltSkinnedModels.
    bool SkinnedModels();

    /// From CCharacterComponent::AddItem, once the client has done (main thread): the slot's buckle laid again (the
    /// former one detached, the new item's attached when it is a retail belt on a retail body), logged once a case.
    void AfterAddItem(uint8_t* component, int32_t slot, int32_t visual);

    /// Lays the CCharacterComponent::RemoveItem hook (a belt taken off: its buckle detached). False: not in (logged).
    bool Install();

    void __fastcall CCharacterComponent_RemoveItem(uint8_t* self, void* edx, int32_t slot);

    /// CCharacterComponent::RemoveItemBySlot (0x004EE6D0) and RemoveItemByType (0x004EEB30), with
    /// RetailItemsEmptiedSlots: RemoveItem inlined for item slots 2 to 10, so the slots they empty lose their retail
    /// models after the client.
    void __fastcall CCharacterComponent_RemoveItemBySlot(uint8_t* self, void* edx, uint32_t invSlot);
    void __fastcall CCharacterComponent_RemoveItemByType(uint8_t* self, void* edx, uint32_t invType);

    /// The minute's item slots emptied by RemoveItemBySlot/ByType and the retail models taken off with them, then zeroed.
    void TakeEmptiedCounts(uint32_t& slots, uint32_t& models);
}
