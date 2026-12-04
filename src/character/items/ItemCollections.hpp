// SPDX-License-Identifier: GPL-3.0-or-later
// A retail item's collection model (ItemDisplayInfo ModelType 1): a model of its own, one file per race and
// sex, skinned to the character's skeleton (a robe's skirt, a set's boots and trousers, a belt's straps), drawn on a
// retail character as its skinned customization models are (character/looks/SkinnedModels.hpp): attached at the
// character's root under a link id of ours, its bone matrices the character's of the same name each frame.
//
// What says how:
//  - the 12.1.7 tables: ModelType 1 models in 7 744 item appearances (DisplayType 0 head 311 in slot 1, 3 chest 1 925, 4 waist
//    595 in slot 1, 5 legs 1 606, 6 feet 1 472, 7 wrist 67, 8 hands 1 749, 9 back 19), never two in one display; a
//    resource has a file per race and sex (ComponentModelFileData: 49407 and 40207 have 37 each, races 1 to 86);
//  - the deployed files (patch-deployment, the source of the test client's packs): collections_cloth_nazmirraid_d_01
//    (161400's robe) and collections_leather_raidroguemythic_q_01 (180556, 180557, 180559): each of their 16 to 42
//    bones has the name CRC (M2CompBone +0x0C) of exactly one bone of the HD skeleton (.skel SKB1: humanmale_hd 216
//    bones, gnomemale_hd 200, gnomefemale_hd 211, mechagnomemale/female the gnomes' files through ChrRaces 37's model
//    fallback race 7), at the same pivot; texture types [2, 0] (the object skin: ModelMaterialResourcesID); their skin
//    sections are geosets of the character's groups (robe 401 1101 1301; rogue 401 501 1101), one file for a whole set;
//  - which of them an item shows (the documented slot-to-geoset-groups table): all its
//    geosets hidden, then for each group of the item's slot `group * 100 + 1 + AttachmentGeosetGroup[i]`: head 27 21,
//    chest 8 10 13 22 28, waist 18, legs 11 9 13, feet 5 20, hands 4 23, back 15. So the rogue's chest (180556) shows
//    none of its file, its trousers (180557) 1101, its boots (180559) 501; the priest's robe 1301.
// That table is applied to the retail client (not confirmed); a slot it has no row for (shoulders, shirt, tabard) shows
// the file's geosets as they are (none is hidden there).
//
// The wrist, which the table has no row for either, shows group 23 alone (`2301 + AttachmentGeosetGroup[0]`).
// What says so (the 12.1.7 tables and files):
//  - its 67 displays (ItemAppearance DisplayType 7 with a ModelType 1 model) all have GeosetGroup and
//    AttachmentGeosetGroup 0; their collection files are mostly a whole set's, shared with its chest, legs, feet and
//    hands displays: plate_raidwarriort2_d_01_glove (resource 75280: 224931's wrists, 224925's gloves, 224927's
//    legs) has 401, 501, 1101, 2001, 2201 and 2301, so the whole file is the set's gauntlets, boots, trousers, feet
//    and torso;
//  - 63 of the 67 files have 2301; the files made for a wrist alone have nothing else: a watch
//    (collections_armor_watch_a_01, 6 displays), bracelets (bracelete_armor_bracelet_c_01, 8;
//    collections_armor_flowerbracelet_b_01, 6), all 2301; their mesh lies at the wrist (human male, y -0.38 to -0.59,
//    z 0.95 to 1.12), where the set files' 2301 lies (75280: y -0.65 to 0.65, z 0.82 to 1.10);
//  - the 4 others (armor_summerswimsuit_c_02, resource 72985) have no 2301: their wrist shows none of the file.
// Not confirmed: that the retail client's wrist reads group 23 (no client read; the data allow no other group), and
// that it reads AttachmentGeosetGroup[0] for it (0 in all 67 displays, so the geoset is 2301 whatever the index).
// Gloves of the same file show 2301 too (their slot's second group): both drawn, the client's order between them not
// read.
//
// A 3D cloak (ItemDisplayInfo ModelType 4) is drawn by the same path. What says how:
//  - the 12.1.7 tables: 685 displays, the model always in slot 1 ([-1, 4] 670, [0, 4] 12, [5, 4] 3), 403 appearances,
//    all of DisplayType 9 (back; items of InventoryType 16 and 30); 134 resources, all of one file but two of three
//    and one of 33 (a race and sex each, ComponentModelFileData); the files are capes (532 displays), collections (97),
//    weapons (52, quivers), backpacks and quivers (13), helms (3);
//  - the 261 cape files of objectcomponents\cape (12.1.7): two kinds, told apart by their bones alone:
//     . 101 have no key bone (key_bone_id -1 everywhere) and no bone whose name CRC is one of the HD skeleton's
//       (humanmale_hd.skel's 216); their mesh is about their origin (x -0.9 to 0.5, z -1.1 to 1.1) and in geoset 0:
//       an attachment model, at the character's back (attachment 12, the documented attachment for the back
//       slot), its own bones its own (39 of them have physics, PFDC: the retail client moves them; here their one
//       sequence, 248 of the 261 files have only one);
//     . 160 have key bones (Root 26, ShoulderL/R, SpineLow, EXP_C1_Cape1 to Cape5: 36 to 40, ...), and exactly
//       these: every bone with a key has the name CRC of an HD skeleton's bone (261 of 261 files agree), at the pivots
//       of one race and sex's skeleton (cape_armor_legion_d_01_be_f.m2 bloodelffemale_hd, _gn_m gnomemale_hd, ...);
//       their mesh is in the character's space and in geoset 1501 (152) or 0 (8): skinned as a collection;
//  - 6 cape files (none with key bones) have attachments of their own, ids 0 to 4, on their own bones: what binds a
//    cloak is its bones, not those (what they carry: not confirmed, read nowhere here).
// The 261 files of objectcomponents\cape (12.1.7, read by script): the 160 with key bones are of two
// kinds, told apart by where their skeleton stands:
//     . 152 are skinned to the character: their Root (26) and SpineLow (4) at a race's heights (SpineLow at z 0.429,
//       the gnome and mechagnome females, to 1.809), their mesh in the character's space, in geoset 1501;
//     . 8 have a skeleton of their own about their origin (SpineLow at z 0 to 0.033, or none; Root at -0.059 to 0.22),
//       their mesh in geoset 0 alone and animated by their own bones: wings (cape_special_ulatek_d_01_red, item 276163,
//       62 bones: bone 0 scaled 0.5 in every sequence, 59 bones of their own with rotation keys, its 6 emitters on its
//       wing tips 56 to 61), a dragon's and a dreadlord's wings, a murloc and a chicken on the back (their own Head, Jaw,
//       arms), brinthe and tanariswasteland. Following the character, such a file had its geoset 0 hidden (only its
//       particles were drawn) and would have stood at the character's feet in its rest pose, its own animation and its
//       root's 0.5 scale replaced by the character's bones. They are drawn as a cloak without key bones: at the back
//       attachment, their own bones their own (RetailCapesOwnSkeleton).
// Not confirmed: the back attachment for a cloak without key bones (any back model goes there; the retail client's
// choice is not read); a single-file cloak with key bones on another race than its skeleton's (its mesh then keeps
// that race's proportions: no pivot correction is made); the physics of the cloaks' kinematic bones (flag 0x400) is
// not done (the 3.3.5 client has none).

#pragma once

#include "character/items/ItemAppearance.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace wxl_modern_m2::client
{
    struct CM2Model;
}

namespace wxl_modern_m2::character::items::collections
{
    enum class Kind : uint32_t
    {
        None,   ///< the display names no model of ModelType 1
        Found,  ///< `fdid` (and its object skin `skin`, 0 for none) for the wearer
        NoFile, ///< a collection named, no file of its resource fits the wearer
    };

    struct Choice
    {
        Kind kind = Kind::None;
        uint32_t modelIndex = 0;
        uint32_t fdid = 0, skin = 0;
        /// Its runtime textures past the object skin (types 3, 4, 24...), by type, for the wearer: what its display's
        /// ItemDisplayInfoModelMatRes gives the model (ModelTextures).
        std::vector<Model::Texture> runtime;
    };

    /// The collection model of a display for a wearer: its model slot of ModelType `modelType` (1 a collection, 4 a 3D
    /// cloak), the file ComponentModelFileData picks for the race and sex (ChooseModel: the race's model fallback after
    /// the race), the object skin its textures give (ModelTexture, type 2), its other textures (`runtime`).
    ///
    /// From the 12.1.7 tables and files: a collection's batches draw runtime textures besides the object
    /// skin, which only the display's ItemDisplayInfoModelMatRes gives. Item 228851 (ItemDisplayInfo 690537,
    /// plate_raiddeathknightgoblin_d_01_boot_hu_f) gives types 2, 3 (6024522) and 4 (6153603); its torso (geoset 2201)
    /// draws a batch of shader 0x8015 (effect 21, Combiners_Mod_Mod, additive, 108 triangles: the emblem's eyes) of
    /// type 4 twice. Unbound, a runtime texture is the shared model's solid white (CM2Shared::Initialize:
    /// TextureCreateSolid 0xFFFFFFFF): white squares on the emblem. Of the 8 140 retail displays with a collection or
    /// 3D cloak model (human male files, the slot's geosets), 839 draw a runtime type in a layer drawn whole (a batch
    /// of one or two textures, or the first two of three) and their display gives it; 53 draw one their display does
    /// not give (white still: what retail draws there is not read); 600 more gain effect 3's added layer.
    Choice Choose(Source& source, const Display& display, const Wearer& wearer, int32_t modelType = 1);

    /// Whether a model file (FileDataID) is skinned to its character (Rig::Follows of its bytes): the client's part
    /// reads the file, a test makes it up.
    using SkinnedFile = bool (*)(void* context, uint32_t fdid);

    /// A belt's collection named as ModelType 0 (character/items/BeltBuckles.hpp): its first model slot of ModelType 0
    /// whose file, chosen for the wearer as a collection's (ChooseModel), `skinned` says follows the character's bones;
    /// its object skin and runtime textures as Choose gives them. Kind::None when no such slot.
    Choice ChooseSkinnedAttached(Source& source, const Display& display, const Wearer& wearer, SkinnedFile skinned, void* context);

    /// The geosets an item of a CCharacterComponent item slot (0 head ... 10 cloak) shows of its collection file
    /// (the documented slot-to-geoset-groups table, 1 + AttachmentGeosetGroup; the wrist's group 23 with `wristRow`,
    /// RetailItemsWristGeosets). False: the slot has no row, all are shown.
    bool Geosets(uint32_t itemSlot, const Display& display, std::vector<uint16_t>& out, bool wristRow = true);

    /// One geoset group of an attached item model and the geoset of it shown (0: none of the group).
    struct GroupChoice
    {
        uint16_t group = 0;
        uint16_t shown = 0;
    };

    /// The geoset groups an item's attached model (ModelType 0: the helm at link 11) takes from its display: the same
    /// slot table as a collection's (head 27 then 21), `group * 100 + 1 + AttachmentGeosetGroup[i]` shown and the
    /// group's other geosets hidden; its other geosets (0, groups not named) left as they are. False: the slot has no
    /// row. From the 12.1.7 tables and files: 3 251 displays of a helm whose file has group 27 geosets, 406 of
    /// them a file with both 2701 and 2702 (alternatives a display must choose between); 2 091 name a file of 2702 alone
    /// with AttachmentGeosetGroup[0] 0 and no texture of type 24, the texture that geoset draws additive
    /// (helm_plate_raidwarriorprimalist_d_02: ItemDisplayInfo 660087 at 0, its sibling 660096 at 1 with type 24 given).
    /// Not confirmed: the retail client's code is not read; the rule is the collection rule applied to the attachment.
    bool AttachedGeosets(uint32_t itemSlot, const Display& display, std::vector<GroupChoice>& out);

    /// The CCharacterComponent item slot of the cloak, and the character's attachment a cloak without key bones takes
    /// (12, Back: in every deployed HD skeleton).
    inline constexpr uint32_t kCloakSlot = 10;
    inline constexpr uint32_t kBackAttachment = 12;

    /// How a 3D cloak's file is bound to its character.
    enum class Rig : uint32_t
    {
        Unreadable, ///< not an M2 this reads (no MD20 block, its bones past the file)
        AtBack,      ///< no key bone: an attachment model at the back
        Follows,     ///< key bones at the character's heights: skinned to the character's bones, at its root
        OwnSkeleton, ///< key bones of a skeleton of its own, about its origin: at the back, as AtBack
    };

    /// The height (z, yards) a cloak's SpineLow bone (key 4) stands at least at when the cloak is skinned to its character
    /// (OwnSkeleton below it). Chosen as any value between the 12.1.7 files' 0.033 (own skeletons) and 0.429 (skinned).
    inline constexpr float kSkinnedSpineHeight = 0.2f;

    /// A cloak's rig from its file's bytes (an MD21 chunked file or a bare MD20 block): AtBack when no bone has a key
    /// (M2CompBone +0x00 -1); with key bones, Follows when its SpineLow (key 4) stands at kSkinnedSpineHeight or higher
    /// (pivot z, M2CompBone +0x54) or when `ownSkeleton` is false (RetailCapesOwnSkeleton off), else OwnSkeleton.
    /// The same rule tells a waist model of ModelType 0 skinned to the character from a buckle (on the
    /// deployed files, 0 of the 308 buckle files of objectcomponents\waist are Follows, 9 622 of the collections' are).
    Rig CapeRig(const uint8_t* bytes, size_t size, bool ownSkeleton = true);

    /// The rig of a model file through the client's files (CapeRig with `ownSkeleton` true), read once a file;
    /// Unreadable when it is not in the client's files.
    Rig FileRig(uint32_t fdid);

    /// FileRig(fdid) is Follows (a SkinnedFile: `context` unused).
    bool SkinnedToCharacter(void* context, uint32_t fdid);

    /// The geosets a 3D cloak shows: one that follows its character, the cloak slot's (1501 + AttachmentGeosetGroup[0],
    /// as a collection; its files are in 1501); one at the back, all of its file (none is filtered there).
    /// False: all are shown.
    bool CapeGeosets(Rig rig, const Display& display, std::vector<uint16_t>& out);

    // ---- The animation of a 3D cloak of a skeleton of its own ----
    //
    // What says how:
    //  - the 8 such files of 12.1.7 and their sequences (AnimationData ids, 3.3.5 names): the wings ulatek_d_01_red,
    //    dragon_d_02, dreadlordsregalia_c_01: Stand 2 667 ms, CustomSpell01 (213) 1 334 ms, CustomSpell03 (215) 1 333 ms;
    //    murlocbackpack_d_01: Stand x4, Run, Death, Dead, CustomSpell01 to 03; chickenbackpack_c_01: Stand x3, Run;
    //    brinthe_d_01, brinthe_d_02, tanariswasteland_c_01: Stand alone. None has JumpStart, Jump, JumpEnd or Fall. The
    //    wings' 213 is their Stand at twice its speed (the same poses at half the times); their 215 opens them (wing tips
    //    0.24 yd further out, 0.25 yd higher, read by script);
    //  - ItemDisplayInfo flag 0x40, "inherit some (helm/shoulder/belt) animation" (the documented
    //    ItemDisplayInfo layout; the retail client's CCharacterComponent::UpdateInheritAnim, not readable here; the 3.3.5
    //    client has no such code: AddLink 0x004EAA70 attaches and nothing more): of the 12.1.7 displays of these files, it is on the murloc's (8 of 12) and
    //    the chicken's (2 of 2), the two with a Run; never on the wings' (ulatek 3 of 3 at 0xC00000);
    //  - a sequence a model lacks: CM2Model::SetBoneSequence (0x00832AB0) asks CM2Model::SequenceFallbackById
    //    (0x00826350), which walks AnimationData's Fallback until the model has one, else Stand;
    //  - the creatures' AnimReplacement sets give CustomSpell01 and 03 for a movement: set 70 Run and Sprint -> 213,
    //    set 72 Walk -> 213 and Run -> 214, set 104 JumpStart -> 215, Jump -> 214, JumpEnd -> 213.
    // Not confirmed: whether retail moves the wings at all (no 0x40 on their displays: perhaps only Stand); the
    // substitutes below follow the creature sets: in the air (JumpStart, Jump, Fall) 215, moving (Walk, Run, Sprint, shuffles,
    // backwards, JumpEnd, JumpLandRun) 213, for a file without the character's sequence that has them.

    /// How a cloak of a skeleton of its own takes its character's animation (RetailCapesAnimations).
    enum class CapeAnim : uint32_t
    {
        Stand,      ///< its Stand alone, as the client starts any model (CM2Model::InitializeLoaded)
        Inherit,    ///< its character's animation by id, the client's AnimationData fallback where the file lacks it
        Substitute, ///< as Inherit, a file lacking the id taking 215 in the air and 213 moving when it has them (not confirmed)
    };

    /// The mode of a cloak of a skeleton of its own: `setting` 0 Stand, 1 Inherit, 2 Inherit for a display of flag 0x40
    /// and Substitute for any other.
    CapeAnim CapeAnimOf(uint32_t setting, uint32_t displayFlags);

    /// The sequence id such a cloak asks for while its character plays `anim` (`ids`: the file's sequence ids). Stand
    /// mode: 0.
    uint32_t CapeSequence(uint32_t anim, CapeAnim mode, const uint16_t* ids, size_t count);

    /// From CM2Model::AnimateMT of a model attached at its parent's back attachment, before its bones (any thread):
    /// a registered cloak of a skeleton of its own asks its character's animation (CM2Model::SetBoneSequence, blended
    /// by its sequence's blend time) when it changes.
    void FollowAnimation(client::CM2Model* child, client::CM2Model* parent);

    /// The minute's sequences asked by FollowAnimation, then zeroed.
    uint32_t TakeAnimChanges();

    /// From CM2Model::AnimateMT of a model at a back attachment, once its bones are done (any thread): for the first 32
    /// sequences FollowAnimation asked, a line ("items: trace:") 1, 10 and 40 frames later with what the cloak plays.
    void TraceAnimation(client::CM2Model* child);

    /// From CCharacterComponent::AddItem, once the client has done (main thread): the slot's collection laid again (the
    /// former one detached unless it is the same file, the new item's attached when it is a retail item on a retail
    /// body), logged once a case.
    void AfterAddItem(uint8_t* component, int32_t slot);

    /// From CCharacterComponent::RemoveItem, before the client, and from RemoveItemBySlot and RemoveItemByType, after
    /// the client, for each slot they emptied (character/items/BeltBuckles.cpp): the slot's collection detached, and the
    /// cloak slot's 3D cloak. The count of models detached.
    uint32_t BeforeRemoveItem(uint8_t* component, int32_t slot);

    /// On with RetailItems (the RemoveItem hook is character/items/BeltBuckles.cpp's).
    void Install();

    /// The minute's 3D cloaks attached (main thread), then zeroed: at the back, following their character.
    void TakeCapeCounts(uint32_t& atBack, uint32_t& following);
}
