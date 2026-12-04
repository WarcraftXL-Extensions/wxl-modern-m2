// SPDX-License-Identifier: GPL-3.0-or-later
// RetailSkinnedModels: a retail character's skinned models (ChrCustomizationSkinnedModel through wxl.appearance: a
// collection file and the geoset of it a choice shows: a mechagnome's arms, legs and head modifications, a demon
// hunter's horns and blindfold).
//
// Each collection file of a look is a model of its own, made as the client makes an item's (CM2Scene::CreateModel)
// and attached to the character's model at its root under a link id of ours (CM2Model::AttachToParent with
// attachToRoot: the client then draws it, lights it, fades it and frees it with the character, as a helmet). Its
// geosets are hidden but the look's, its texture slots bound as the character's are (the mechagnomes' slot 8, the
// elves' 9: plain slots of the recipe). Every frame the client animates it from the character's CM2Model::AnimateMT
// (AnimateAttachmentsMT); our native then gives it the character's bone matrices of that frame, each of its bones the
// character's bone of the same name (character/looks/SkinnedBones.hpp), so it moves as the character's own skin.
//
// The character's own geosets of a group a skinned model covers are hidden (the group's 1 to 99; not
// confirmed for the retail client). The table's Modifier (-1 or 1) and Flags are not read (not confirmed either).

#pragma once

#include "client/Types.hpp"

#include <cstdint>

namespace wxl_modern_m2::character
{
    struct Look;
}

namespace wxl_modern_m2::character::skinned
{
    /// The attachment ids of a character's skinned models (CM2Model m_attachmentId): past any id the client or a model
    /// names (the client's links are below 64, a model's attachment lookup below a few hundred), so the client's
    /// CM2Model::DetachAllChildrenById never takes one for an item's and no attachment is found for it.
    inline constexpr uint32_t kLinkBase = 0x5A00;
    /// Collection files a look may name at once (one in every 12.1.7 race).
    inline constexpr uint32_t kMaxLinks = 4;
    /// The attachment ids of a character's items' collection models (character/items/ItemCollections.hpp): one per item slot
    /// of CCharacterComponent (12), past the skinned models' and as far from any id the client or a model names.
    inline constexpr uint32_t kItemLinkBase = 0x5A10;
    inline constexpr uint32_t kItemLinks = 12;
    /// The link of a 3D cloak that follows its character's bones (ModelType 4 with key bones, character/items/ItemCollections.hpp),
    /// next to the slots' links: a cloak display never has a collection too (12.1.7: no display has ModelType 1 and 4).
    inline constexpr uint32_t kCapeLink = kItemLinkBase + kItemLinks;
    inline bool IsItemLink(uint32_t attachmentId) { return attachmentId - kItemLinkBase <= kItemLinks; }
    /// A model that follows its character's bones: a skinned model, an item's collection or a 3D cloak.
    inline bool IsLink(uint32_t attachmentId) { return attachmentId - kLinkBase < kMaxLinks || IsItemLink(attachmentId); }

    /// RetailSkinnedModels (at start).
    void Configure(bool on);
    bool On();

    /// The look's skinned models on a character's model whose geosets were just decided: the character's geosets of
    /// the groups they cover hidden, each collection file attached (the one already there kept when it is the same
    /// file), its geosets and textures set; a link the look no longer names detached. Main thread.
    void Apply(client::CM2Model* parent, const Look& look);

    /// From CM2Model::AnimateMT, once a skinned model's own bones are done (any thread): its matrices are its
    /// character's of this frame. An item's collection (IsItemLink) follows whether RetailSkinnedModels is on or not.
    void Follow(client::CM2Model* child, client::CM2Model* parent);

    /// Once a frame: the minute's "skinned models" line.
    void Frame();
}
