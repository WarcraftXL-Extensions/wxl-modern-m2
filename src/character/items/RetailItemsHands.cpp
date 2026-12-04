// SPDX-License-Identifier: GPL-3.0-or-later
// Worn items drawn with their retail appearance (character/items/RetailItems.hpp): the helm, the shoulders, the cloak's
// texture and the weapons, drawn with the retail files.

#include "character/items/RetailItems.hpp"

#include "bind/FileNames.hpp"
#include "character/items/ItemAppearance.hpp"
#include "character/items/ItemCollections.hpp"
#include "character/items/ItemTables.hpp"
#include "character/items/RetailItemsInternal.hpp"
#include "character/items/ShoulderGeosets.hpp"
#include "character/looks/CharacterGeosets.hpp"
#include "character/sheet/OwnTextures.hpp"
#include "client/Types.hpp"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

namespace wxl_modern_m2::character::items
{
    using namespace wxl_modern_m2::client;
    using namespace detail;

    namespace detail
    {
        /// A FileDataID's name when the client's files hold it.
        bool FileOf(uint32_t fdid, const char* extension, char (&out)[bind::kNameSize])
        {
            return fdid && bind::NameOf(fdid, extension, out) && stock::FileExists(out);
        }
    }

    namespace
    {
        /// A texture as the client makes a model's (CM2Shared::Initialize: linear, mipmapped, wrapped), null when not made.
        CTexture* MakeTexture(const char* path)
        {
            CGxTexFlags flags;
            stock::CGxTexFlags_ctor(&flags, nullptr, GxTex_Linear, 0, 0, 0, 0, 0, 1, 0, 0, 0);
            flags.m_filter = GxTex_LinearMipLinear;
            flags.m_wrapU = 1;
            flags.m_wrapV = 1;
            return stock::TextureCreate(path, flags, &stock::GetGlobalStatusObj(), 0);
        }

        /// The model a parent has attached at a link (CM2Model m_attachList +0x58, m_attachNext +0x60, m_attachmentId +0x50).
        CM2Model* Attached(CM2Model* parent, uint32_t link)
        {
            for (CM2Model* child = parent ? parent->m_attachList : nullptr; child; child = child->m_attachNext)
                if (child->m_attachmentId == link)
                    return child;
            return nullptr;
        }

        /// A model's textures past its object skin (ItemDisplayInfoModelMatRes types 3, 4...: a weapon's blade and
        /// handle), bound to the model attached at a link.
        void BindExtraTextures(CM2Model* parent, uint32_t link, const Model& model, uint32_t item)
        {
            CM2Model* child = Attached(parent, link);
            for (const Model::Texture& t : model.textures)
            {
                if (t.type == 2)
                    continue;
                char path[bind::kNameSize];
                if (!child || !FileOf(t.fdid, "blp", path))
                {
                    Tell(true, "extra", (uint64_t{item} << 8) | t.type,
                         "item " + std::to_string(item) + ": texture type " + std::to_string(t.type) + " (file " + std::to_string(t.fdid) +
                             (child ? ") missing" : "): no model at its link") + ": not bound");
                    continue;
                }
                if (CTexture* texture = MakeTexture(path))
                {
                    stock::ReplaceTexture(child, nullptr, t.type, texture);
                    stock::HandleClose(reinterpret_cast<HOBJECT__*>(texture));
                }
            }
        }

        /// A file of the client's read whole (at most 16 MiB), empty when absent.
        std::vector<uint8_t> ReadWhole(const char* path)
        {
            std::vector<uint8_t> bytes;
            SFileImpl* file = nullptr;
            if (!stock::SFile_OpenEx(nullptr, path, 0, &file) || !file)
                return bytes;
            const uint32_t size = stock::SFileGetFileSize(file, nullptr);
            bytes.resize(size <= (16u << 20) ? size : 0);
            uint32_t got = 0;
            if (bytes.empty() || !stock::SFileReadFile(file, bytes.data(), size, &got, nullptr, 0) || got != size)
                bytes.clear();
            stock::SFileCloseFile(file);
            return bytes;
        }

        /// A shoulder model's group 26 variant its display shows (character/items/ShoulderGeosets.hpp, RetailShoulderGeosets),
        /// the others of the group hidden on the model attached at `link` (SetGeometryVisible keeps the calls for a model
        /// not loaded yet). Its files read once (the model and its 00 skin). What the item's line adds, empty when the
        /// file has fewer than two variants.
        std::string ShoulderVariant(CM2Model* parent, uint32_t link, const Model& model, const Entry& e, const char* side)
        {
            static std::map<uint32_t, shoulders::Variants> known;
            CM2Model* child = Attached(parent, link);
            if (!child || !g_config.shoulderGeosets)
                return {};
            auto it = known.find(model.fdid);
            if (it == known.end())
            {
                char path[bind::kNameSize];
                shoulders::Variants v;
                if (FileOf(model.fdid, "m2", path))
                {
                    const std::vector<uint8_t> m2 = ReadWhole(path);
                    std::string skinPath(path);
                    skinPath.resize(skinPath.size() - 3);
                    skinPath += "00.skin";
                    const std::vector<uint8_t> skin = ReadWhole(skinPath.c_str());
                    v = shoulders::Read(m2.data(), m2.size(), skin.data(), skin.size());
                }
                it = known.emplace(model.fdid, std::move(v)).first;
            }
            std::vector<uint32_t> given;
            for (const Model::Texture& t : model.textures)
                given.push_back(t.type);
            const uint16_t shown = shoulders::Choose(it->second, e.display.attachGeoset[0], given);
            if (!shown)
                return {};
            stock::SetGeometryVisible(child, nullptr, 2600, 2699, 0);
            stock::SetGeometryVisible(child, nullptr, shown, shown, 1);
            std::string of;
            for (const shoulders::Variants::Variant& x : it->second.list)
                of += " " + std::to_string(x.geoset);
            return std::string(", ") + side + " geoset " + std::to_string(shown) + " of" + of + " shown (RetailShoulderGeosets; the variant drawing "
                   "the runtime textures its display gives, not confirmed against retail)";
        }

        /// A model file's texture table (character/sheet/OwnTextures.hpp), read once a FileDataID.
        const own::Textures& OwnTexturesOf(uint32_t fdid, const char* path)
        {
            static std::mutex lock;
            static std::map<uint32_t, own::Textures> known;
            std::lock_guard<std::mutex> guard(lock);
            auto it = known.find(fdid);
            if (it == known.end())
            {
                const std::vector<uint8_t> m2 = ReadWhole(path);
                it = known.emplace(fdid, own::Read(m2.data(), m2.size())).first;
            }
            return it->second;
        }

        /// An attached model's files for a wearer: its model and object skin (type 2) present, or no object skin
        /// named and none drawn by its file (RetailItemsOwnTextures). False (logged once): the caller draws the
        /// 3.3.5 model.
        bool ModelFiles(const Entry& e, uint32_t modelIndex, const Wearer& w, int32_t position, Model& model, char (&modelPath)[bind::kNameSize],
                        char (&texturePath)[bind::kNameSize], const char* what)
        {
            if (!AttachedModel(Tables(), e.display, modelIndex, w, position, model))
                return false;
            uint32_t skin = 0;
            for (const Model::Texture& t : model.textures)
                if (t.type == 2)
                    skin = t.fdid;
            const bool haveModel = FileOf(model.fdid, "m2", modelPath);
            const bool haveSkin = FileOf(skin, "blp", texturePath);
            if (haveModel && haveSkin)
                return true;
            // No object skin named: a model whose file draws none is drawn with its own textures.
            if (haveModel && !skin && g_config.ownTextures)
            {
                const own::Textures& t = OwnTexturesOf(model.fdid, modelPath);
                if (t.readable && !t.ObjectSkin())
                {
                    // AddLink binds this texture as the object skin, which no batch of the file draws: one of the
                    // file's own, else a name no file has (TextureCreate 0x004B9760 then gives its solid default
                    // colour; nothing draws it either).
                    if (!FileOf(t.FirstFile(), "blp", texturePath))
                        std::snprintf(texturePath, sizeof texturePath, "%s", "Item\\ObjectComponents\\Weapon\\wxl-retail-item-none.blp");
                    Tell(false, "own-textures", (uint64_t{e.display.id} << 8) | modelIndex,
                         std::string(what) + " of item " + std::to_string(e.item) + " (ItemDisplayInfo " + std::to_string(e.display.id) +
                             "): no object skin named, its file " + modelPath + " draws none (" + std::to_string(t.types.size()) +
                             " textures, all its own): drawn with them (RetailItemsOwnTextures)");
                    return true;
                }
                if (t.readable)
                    Tell(true, "own-textures-skin", (uint64_t{e.display.id} << 8) | modelIndex,
                         std::string(what) + " of item " + std::to_string(e.item) + " (ItemDisplayInfo " + std::to_string(e.display.id) +
                             "): no object skin named but its file " + modelPath + " draws one: its 3.3.5 model (not confirmed: what retail binds there)");
            }
            Tell(true, "model-file", (uint64_t{e.item} << 32) | (modelIndex << 8) | w.race << 1 | w.sex,
                 std::string(what) + " of item " + std::to_string(e.item) + " (ItemDisplayInfo " + std::to_string(e.display.id) + ", race " +
                     std::to_string(w.race) + " sex " + std::to_string(w.sex) + "): " + (haveModel ? "" : "model " + std::to_string(model.fdid) + " ") +
                     (haveSkin ? "" : "texture " + std::to_string(skin) + " ") + "not in the client's files: its 3.3.5 model");
            return false;
        }
    }

    // CCharacterComponent::ComposeHelmModelFilePath, Wow.exe 0x004E7800 (thiscall: ChrRaces row, record, buffer, size):
    // its one caller GetHelmModelFilePath (0x004EEFA0), whose path AddHelm draws and IsHelmModelCorrect compares.
    int32_t __fastcall CCharacterComponent_ComposeHelmModelFilePath(uint8_t* self, void* edx, const void* raceRec, const uint8_t* record,
                                                                    char* buffer, uint32_t size)
    {
        Entry e;
        if (!record || !buffer || !EntryOf(rec::U32(record, rec::kId), e) || !RetailBody(self))
            return g_composeHelm(self, edx, raceRec, record, buffer, size);
        Model model;
        char modelPath[bind::kNameSize], texturePath[bind::kNameSize];
        if (!ModelFiles(e, 0, WearerOf(Component{self}), -1, model, modelPath, texturePath, "the helm") || std::strlen(modelPath) >= size)
            return g_composeHelm(self, edx, raceRec, record, buffer, size);
        std::memcpy(buffer, modelPath, std::strlen(modelPath) + 1);
        return 1;
    }

    // CCharacterComponent::AddHelm, Wow.exe 0x004EF0D0 (thiscall: item visual).
    void __fastcall CCharacterComponent_AddHelm(uint8_t* self, void* edx, int32_t visual)
    {
        const Component c{self};
        Entry e;
        uint8_t row[rec::kSize];
        if (!EntryOf(c.Item(0), e) || !RetailBody(self) || !ItemDisplayInfo_GetRecord(kItemDisplayInfoDb, nullptr, static_cast<int32_t>(c.Item(0)), row))
            return g_addHelm(self, edx, visual);
        Model model;
        char modelPath[bind::kNameSize], texturePath[bind::kNameSize];
        if (!ModelFiles(e, 0, WearerOf(c), -1, model, modelPath, texturePath, "the helm"))
            return g_addHelm(self, edx, visual);
        // As the client's AddHelm: its model at the helm's link (11) with its texture; the hidden groups are
        // HelmetGeosetData's, in GeosRenderPrep (HideUnderRetailHelm), not HelmetGeosetVisData's.
        stock::AddLink(c.Model(), 11, modelPath, texturePath, visual, row);
        BindExtraTextures(c.Model(), 11, model, e.item);
        std::string geosets = "all of its file";
        std::vector<collections::GroupChoice> groups;
        if (CM2Model* helm = Attached(c.Model(), 11); helm && g_config.helmGeosets && collections::AttachedGeosets(0, e.display, groups))
        {
            // Each group the display names: its geosets hidden, the display's shown (SetGeometryVisible keeps the
            // calls for a model not loaded yet); geoset 0 and the other groups as the file has them.
            geosets = "groups";
            for (const collections::GroupChoice& g : groups)
            {
                stock::SetGeometryVisible(helm, nullptr, g.group * 100u, g.group * 100u + 99u, 0);
                if (g.shown)
                    stock::SetGeometryVisible(helm, nullptr, g.shown, g.shown, 1);
                geosets += " " + std::to_string(g.group) + "xx: " + (g.shown ? std::to_string(g.shown) : std::string("none"));
            }
            geosets += " (AttachmentGeosetGroup, RetailHelmGeosets; the collection rule on the attachment, not confirmed against retail)";
        }
        Tell(false, "helm", e.item, "item " + std::to_string(e.item) + ": retail helm " + modelPath + ", ItemDisplayInfo " +
                                        std::to_string(e.display.id) + ", geosets shown: " + geosets);
    }

    // CCharacterComponent::BuildShoulderItemPaths, Wow.exe 0x004EF4B0 (thiscall: record out, its pointer out, left and
    // right model paths, left and right texture paths or null).
    int32_t __fastcall CCharacterComponent_BuildShoulderItemPaths(uint8_t* self, void* edx, uint8_t* record, const uint8_t** displayRec,
                                                                  char* leftModel, char* rightModel, char* leftTexture, char* rightTexture)
    {
        const Component c{self};
        Entry e;
        if (!EntryOf(c.Item(1), e) || !RetailBody(self) || !record || !displayRec || !leftModel || !rightModel)
            return g_shoulderPaths(self, edx, record, displayRec, leftModel, rightModel, leftTexture, rightTexture);
        // Each side its model slot and that slot's position: slot 0 the left shoulder (position 0, link 6), slot 1 the
        // right one (position 1, link 5), as the client's modelName[0] and [1] (12.1.7: every shoulder
        // resource's files have a PositionIndex 0 or 1; 448 displays name slot 0 alone and 281 slot 1 alone, as the
        // 3.3.5 rows of the same items do, e.g. item 7718, display 15809: modelName[1] only).
        const Wearer w = WearerOf(c);
        Model left, right;
        char lm[bind::kNameSize], lt[bind::kNameSize], rm[bind::kNameSize], rt[bind::kNameSize];
        const bool haveLeft = ModelFiles(e, 0, w, 0, left, lm, lt, "the left shoulder");
        const bool haveRight = ModelFiles(e, 1, w, 1, right, rm, rt, "the right shoulder");
        if ((!haveLeft && e.display.modelRes[0]) || (!haveRight && e.display.modelRes[1]) ||
            !ItemDisplayInfo_GetRecord(kItemDisplayInfoDb, nullptr, static_cast<int32_t>(c.Item(1)), record))
            return g_shoulderPaths(self, edx, record, displayRec, leftModel, rightModel, leftTexture, rightTexture);
        // The client's paths are MAX_PATH buffers (AddShoulders: char[260] each; s_path, s_path2).
        *displayRec = record;
        std::strcpy(leftModel, haveLeft ? lm : "");
        std::strcpy(rightModel, haveRight ? rm : "");
        if (leftTexture)
            std::strcpy(leftTexture, haveLeft ? lt : "");
        if (rightTexture)
            std::strcpy(rightTexture, haveRight ? rt : "");
        return 1;
    }

    // CCharacterComponent::AddShoulders, Wow.exe 0x004EF840 (thiscall: item visual): the client's (its paths ours),
    // then the models' other textures.
    void __fastcall CCharacterComponent_AddShoulders(uint8_t* self, void* edx, int32_t visual)
    {
        g_addShoulders(self, edx, visual);
        const Component c{self};
        Entry e;
        if (!EntryOf(c.Item(1), e) || !RetailBody(self))
            return;
        const Wearer w = WearerOf(c);
        Model left, right;
        std::string variants;
        if (AttachedModel(Tables(), e.display, 0, w, 0, left))
        {
            BindExtraTextures(c.Model(), 6, left, e.item);
            variants += ShoulderVariant(c.Model(), 6, left, e, "left");
        }
        if (AttachedModel(Tables(), e.display, 1, w, 1, right))
        {
            BindExtraTextures(c.Model(), 5, right, e.item);
            variants += ShoulderVariant(c.Model(), 5, right, e, "right");
        }
        Tell(false, "shoulders", e.item, "item " + std::to_string(e.item) + ": retail shoulders (ItemDisplayInfo " + std::to_string(e.display.id) + ")" +
                                             variants);
    }

    // CCharacterComponent::AddCape, Wow.exe 0x004F21E0 (thiscall): the cloak's texture on the character's object skin
    // (M2 texture type 2).
    void __fastcall CCharacterComponent_AddCape(uint8_t* self, void* edx)
    {
        const Component c{self};
        Entry e;
        if (!EntryOf(c.Item(10), e) || !RetailBody(self) || !c.Model())
            return g_addCape(self, edx);
        const uint32_t fdid = ModelTexture(Tables(), e.display, 0, 2, WearerOf(c));
        char path[bind::kNameSize];
        CTexture* texture = FileOf(fdid, "blp", path) ? MakeTexture(path) : nullptr;
        if (!texture)
        {
            // A 3D cloak's display (180940, 276163: models [0, n] of ModelType [-1, 4]) names no texture for the body's
            // cloak (its model slot 0 has none): not a missing file.
            const bool cape3d = e.display.modelType[0] == 4 || e.display.modelType[1] == 4;
            if (!fdid && cape3d)
                Tell(false, "cape", e.item, "item " + std::to_string(e.item) + ": a 3D cloak (ModelType 4) whose display names no texture for "
                                                "the body's cloak: its 3.3.5 texture there, its model in ItemCollections");
            else
                Tell(true, "cape", e.item, "item " + std::to_string(e.item) + ": cloak texture " + std::to_string(fdid) +
                                               (fdid ? " not in the client's files" : " (none named)") + ": its 3.3.5 texture");
            return g_addCape(self, edx);
        }
        stock::ReplaceTexture(c.Model(), nullptr, 2, texture);
        stock::HandleClose(reinterpret_cast<HOBJECT__*>(texture));
        if (e.display.modelType[0] == 4 || e.display.modelType[1] == 4)
            Tell(false, "cape3d", e.item, "item " + std::to_string(e.item) + ": a 3D cloak (ModelType 4): its texture here, its model in "
                                                                             "ItemCollections");
    }

    // CCharacterComponent::AddHandItem, Wow.exe 0x004EACD0 (cdecl, static: model, record, inventory slot, sheathe type,
    // sheathed, shield, main hand, item visual; returns the link).
    int32_t __cdecl CCharacterComponent_AddHandItem(CM2Model* model, const uint8_t* record, uint32_t invSlot, uint32_t sheathe,
                                                    uint32_t sheathed, uint32_t shield, uint32_t mainHand, int32_t visual)
    {
        if (!g_config.on || !model || !record || invSlot > 19)
            return g_addHandItem(model, record, invSlot, sheathe, sheathed, shield, mainHand, visual);
        uint32_t id = rec::U32(record, rec::kId);
        const void* component = ComponentOfModel(model);
        // A display alone: on the glue screens by its items (TagByDisplay); anywhere, a retail display the client has no
        // drawing of (the dressing room's CGDressUpModelFrame::TryOnWithVisual 0x005980D0 gives the item cache's display
        // to AddHandItem at 0x0059874D: a generated item's).
        if (id < kTagBase)
        {
            uint32_t tag = !InWorld() && component && !NpcComponent(component) ? TagByDisplay(id) : 0;
            if (!tag)
                tag = TagOfRetailDisplay(id);
            if (tag)
                id = tag;
        }
        Entry e;
        uint8_t row[rec::kSize];
        if (!EntryOf(id, e) || !ItemDisplayInfo_GetRecord(kItemDisplayInfoDb, nullptr, static_cast<int32_t>(id), row))
            return g_addHandItem(model, record, invSlot, sheathe, sheathed, shield, mainHand, visual);
        // A weapon is no race's: the wearer's race and sex when its model is a component's (ComponentModelFileData has
        // a few), else none.
        Wearer w;
        if (component)
            w = WearerOf(Component{static_cast<uint8_t*>(const_cast<void*>(component))});
        Model weapon;
        char modelPath[bind::kNameSize], texturePath[bind::kNameSize];
        if (!ModelFiles(e, 0, w, -1, weapon, modelPath, texturePath, "the weapon"))
            return g_addHandItem(model, record, invSlot, sheathe, sheathed, shield, mainHand, visual);

        // The client's AddHandItem, its paths the retail files (0x004EACD0).
        const bool isShield = (shield & 0xFF) != 0, isMainHand = (mainHand & 0xFF) != 0;
        uint32_t hand, sheath;
        if (invSlot == 15 || (invSlot == 17 && isMainHand))
            hand = 1, sheath = stock::GetSheatheLink(sheathe, 1);
        else if (invSlot == 16)
            hand = isShield ? 0 : 2, sheath = stock::GetSheatheLink(sheathe, 0);
        else if (invSlot == 17)
            hand = 2, sheath = stock::GetSheatheLink(sheathe, 0);
        else
            return -1;
        stock::RemoveLinkpt(model, hand);
        stock::RemoveLinkpt(model, sheath);
        const uint32_t link = (sheathed & 0xFF) ? sheath : hand;
        if (stock::IsLoaded(model, nullptr, 0, 0) && !stock::HasAttachment(model, nullptr, link))
            return -1;
        stock::AddLink(model, link, modelPath, texturePath, visual ? visual : static_cast<int32_t>(rec::U32(row, rec::m_itemVisual)), row);
        BindExtraTextures(model, link, weapon, e.item);
        Tell(false, "weapon", e.item, "item " + std::to_string(e.item) + ": retail weapon " + modelPath);
        return static_cast<int32_t>(link);
    }
}
