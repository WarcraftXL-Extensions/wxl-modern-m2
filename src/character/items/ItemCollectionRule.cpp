// SPDX-License-Identifier: GPL-3.0-or-later
// An item's collection model and the geosets it shows (character/items/ItemCollections.hpp), without the client.

#include "character/items/ItemCollections.hpp"

#include <algorithm>
#include <cstring>
#include <iterator>

namespace wxl_modern_m2::character::items::collections
{
    namespace
    {
        /// The file a display's model slot `m` takes for a wearer as a collection (ChooseModel, the race's model fallback
        /// after the race); 0 for none.
        uint32_t CollectionFile(Source& source, const Display& display, uint32_t m, const Wearer& wearer)
        {
            std::vector<FileInfo> files;
            source.Models(display.modelRes[m], files);
            uint32_t modelRace = 0, textureRace = 0;
            source.Fallbacks(wearer.race, wearer.sex, modelRace, textureRace);
            return ChooseModel(files, wearer.race, wearer.sex, modelRace);
        }

        /// Slot `m` as the collection, its file `fdid` (0: none fits), with its textures.
        Choice Take(Source& source, const Display& display, uint32_t m, uint32_t fdid, const Wearer& wearer)
        {
            Choice out;
            out.modelIndex = m;
            out.fdid = fdid;
            out.skin = out.fdid ? ModelTexture(source, display, m, 2, wearer) : 0;
            if (out.fdid)
            {
                ModelTextures(source, display, m, wearer, out.runtime);
                out.runtime.erase(std::remove_if(out.runtime.begin(), out.runtime.end(), [](const Model::Texture& t) { return t.type == 2; }),
                                  out.runtime.end());
            }
            out.kind = out.fdid ? Kind::Found : Kind::NoFile;
            return out;
        }
    }

    Choice Choose(Source& source, const Display& display, const Wearer& wearer, int32_t modelType)
    {
        for (uint32_t m = 0; m < 2; ++m)
            if (display.modelRes[m] && display.modelType[m] == modelType)
                return Take(source, display, m, CollectionFile(source, display, m, wearer), wearer);
        return {};
    }

    Choice ChooseSkinnedAttached(Source& source, const Display& display, const Wearer& wearer, SkinnedFile skinned, void* context)
    {
        if (!skinned)
            return {};
        for (uint32_t m = 0; m < 2; ++m)
            if (display.modelRes[m] && display.modelType[m] == 0)
                if (const uint32_t fdid = CollectionFile(source, display, m, wearer); fdid && skinned(context, fdid))
                    return Take(source, display, m, fdid, wearer);
        return {};
    }

    namespace
    {
        /// The documented slot-to-geoset-groups table, by its equipment slot (1 head, 5 chest, 6 waist, 7 legs, 8 feet,
        /// 10 hands, 15 back), here by the component's item slot (AddItemBySlot 0x004F2880: 0 head, 3 chest, 4 belt, 5 legs,
        /// 6 boots, 7 wrists, 8 gloves, 10 cloak): each group of the slot, in the order of the AttachmentGeosetGroup it
        /// reads. The wrist, which the table has no row for, shows group 23 with `wristRow` (see
        /// ItemCollections.hpp). Null when the slot has no row.
        const uint8_t* SlotGroups(uint32_t itemSlot, size_t& count, bool wristRow)
        {
            static const uint8_t kHead[] = {27, 21}, kChest[] = {8, 10, 13, 22, 28}, kWaist[] = {18}, kLegs[] = {11, 9, 13}, kFeet[] = {5, 20},
                                 kWrist[] = {23}, kHands[] = {4, 23}, kBack[] = {15};
            switch (itemSlot)
            {
            case 0: return count = std::size(kHead), kHead;
            case 3: return count = std::size(kChest), kChest;
            case 4: return count = std::size(kWaist), kWaist;
            case 5: return count = std::size(kLegs), kLegs;
            case 6: return count = std::size(kFeet), kFeet;
            case 7: return wristRow ? (count = std::size(kWrist), kWrist) : (count = 0, nullptr);
            case 8: return count = std::size(kHands), kHands;
            case 10: return count = std::size(kBack), kBack;
            default: return count = 0, nullptr;
            }
        }
    }

    bool Geosets(uint32_t itemSlot, const Display& display, std::vector<uint16_t>& out, bool wristRow)
    {
        size_t count = 0;
        const uint8_t* groups = SlotGroups(itemSlot, count, wristRow);
        if (!groups)
            return false;
        out.clear();
        for (size_t i = 0; i < count; ++i)
            out.push_back(static_cast<uint16_t>(groups[i] * 100 + 1 + display.attachGeoset[i]));
        return true;
    }

    bool AttachedGeosets(uint32_t itemSlot, const Display& display, std::vector<GroupChoice>& out)
    {
        out.clear();
        size_t count = 0;
        const uint8_t* groups = SlotGroups(itemSlot, count, false);
        if (!groups)
            return false;
        for (size_t i = 0; i < count; ++i)
        {
            // 1 + AttachmentGeosetGroup: 0 (a value of -1) or past 99 is none of the group's geosets.
            const int32_t value = static_cast<int32_t>(1 + display.attachGeoset[i]);
            const uint16_t base = static_cast<uint16_t>(groups[i] * 100);
            out.push_back({groups[i], value >= 1 && value <= 99 ? static_cast<uint16_t>(base + value) : uint16_t{0}});
        }
        return true;
    }

    Rig CapeRig(const uint8_t* bytes, size_t size, bool ownSkeleton)
    {
        auto u32 = [&](size_t at) {
            uint32_t v;
            std::memcpy(&v, bytes + at, 4);
            return v;
        };
        if (!bytes || size < 8)
            return Rig::Unreadable;
        // The MD20 block: the file itself, or the MD21 chunk of a chunked file.
        size_t md = 0, mdSize = size;
        if (std::memcmp(bytes, "MD21", 4) == 0)
        {
            const uint32_t chunk = u32(4);
            if (chunk > size - 8)
                return Rig::Unreadable;
            md = 8, mdSize = chunk;
        }
        if (mdSize < 0x34 || std::memcmp(bytes + md, "MD20", 4) != 0)
            return Rig::Unreadable;
        // Its bones (M2Array at 0x2C, offsets from the block), 88 bytes each, their key_bone_id first.
        const uint32_t count = u32(md + 0x2C), offset = u32(md + 0x30);
        constexpr uint32_t kBoneSize = 88;
        if (count > (mdSize - std::min<size_t>(offset, mdSize)) / kBoneSize)
            return Rig::Unreadable;
        // Key bones: skinned to the character when its SpineLow (key 4) stands at a character's height (pivot at +0x4C),
        // a skeleton of its own about its origin otherwise.
        bool keyed = false, skinned = false;
        for (uint32_t i = 0; i < count; ++i)
        {
            const size_t bone = md + offset + size_t{i} * kBoneSize;
            const int32_t key = static_cast<int32_t>(u32(bone));
            if (key == -1)
                continue;
            keyed = true;
            float z;
            std::memcpy(&z, bytes + bone + 0x54, 4);
            if (key == 4 && z >= kSkinnedSpineHeight)
                skinned = true;
        }
        if (!keyed)
            return Rig::AtBack;
        return skinned || !ownSkeleton ? Rig::Follows : Rig::OwnSkeleton;
    }

    bool CapeGeosets(Rig rig, const Display& display, std::vector<uint16_t>& out)
    {
        out.clear();
        return rig == Rig::Follows && Geosets(kCloakSlot, display, out);
    }

    CapeAnim CapeAnimOf(uint32_t setting, uint32_t displayFlags)
    {
        if (setting == 0)
            return CapeAnim::Stand;
        if (setting == 1 || (displayFlags & 0x40))
            return CapeAnim::Inherit;
        return CapeAnim::Substitute;
    }

    uint32_t CapeSequence(uint32_t anim, CapeAnim mode, const uint16_t* ids, size_t count)
    {
        if (mode == CapeAnim::Stand)
            return 0;
        auto has = [&](uint32_t id) { return ids && std::find(ids, ids + count, static_cast<uint16_t>(id)) != ids + count; };
        if (mode == CapeAnim::Inherit || has(anim))
            return anim;
        // Chosen after the creatures' AnimReplacement sets 70, 72 and 104 (not confirmed for cloaks): CustomSpell03 in the
        // air, CustomSpell01 moving.
        switch (anim)
        {
            case 37: // JumpStart
            case 38: // Jump
            case 40: // Fall
                return has(215) ? 215 : anim;
            case 4:   // Walk
            case 5:   // Run
            case 11:  // ShuffleLeft
            case 12:  // ShuffleRight
            case 13:  // WalkBackwards
            case 39:  // JumpEnd
            case 143: // Sprint
            case 187: // JumpLandRun
                return has(213) ? 213 : anim;
            default:
                return anim;
        }
    }
}
