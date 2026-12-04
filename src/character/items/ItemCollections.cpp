// SPDX-License-Identifier: GPL-3.0-or-later
// A retail item's collection model on a retail character (character/items/ItemCollections.hpp): the client's part. The
// model is attached as character/looks/SkinnedModels.cpp attaches a skinned one (CM2Scene::CreateModel, then
// CM2Model::AttachToParent at the character's root under skinned::kItemLinkBase + the item slot); the client then
// animates it from the character's AnimateAttachmentsMT, where skinned::Follow gives it the character's bone matrices
// (matched by name CRC, as the deployed files show), draws it, fades it, copies it with a portrait or a dress-up
// model (FaceBones KeepCopiedChild) and frees it with the character (CM2Model's attach list), as a helmet.

#include "character/items/ItemCollections.hpp"

#include "character/items/BeltBuckles.hpp"
#include "character/items/ItemCollectionsInternal.hpp"
#include "character/items/ItemTables.hpp"
#include "character/items/RetailItems.hpp"
#include "character/looks/CharacterGeosets.hpp"
#include "character/looks/SkinnedModels.hpp"

#include "bind/FileNames.hpp"

#include "wxl/Log.hpp"
#include "wxl/offsets/CCharacterComponent.hpp"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include <vector>

namespace wxl_modern_m2::character::items::collections
{
    using namespace wxl_modern_m2::client;
    using namespace detail;

    namespace detail
    {
        bool g_installed = false;

        void Tell(bool warn, const char* kind, uint64_t key, const std::string& line)
        {
            static std::mutex lock;
            static std::set<std::pair<std::string, uint64_t>> told;
            static std::map<std::string, uint32_t> perKind;
            std::lock_guard<std::mutex> guard(lock);
            uint32_t& count = perKind[kind];
            if (count >= 256 || !told.insert({kind, key}).second)
                return;
            ++count;
            if (warn)
                wxl::Log::Warn("items: {}", line.c_str());
            else
                wxl::Log::Info("items: {}", line.c_str());
        }

        bool FileOf(uint32_t fdid, const char* extension, char (&out)[bind::kNameSize])
        {
            return fdid && bind::NameOf(fdid, extension, out) && stock::FileExists(out);
        }

        CTexture* MakeTexture(const char* path)
        {
            CGxTexFlags flags;
            stock::CGxTexFlags_ctor(&flags, nullptr, GxTex_Linear, 0, 0, 0, 0, 0, 1, 0, 0, 0);
            flags.m_filter = GxTex_LinearMipLinear;
            flags.m_wrapU = 1;
            flags.m_wrapV = 1;
            return stock::TextureCreate(path, flags, &stock::GetGlobalStatusObj(), 0);
        }

        std::string BindRuntimeTextures(CM2Model* child, const Choice& choice, bool kept, const std::string& what, uint64_t key)
        {
            if (choice.runtime.empty())
                return "";
            if (!items::CollectionTextures())
                return "; its runtime textures unbound (RetailCollectionTextures off)";
            auto given = [&](uint32_t type) {
                return std::any_of(choice.runtime.begin(), choice.runtime.end(), [&](const Model::Texture& t) { return t.type == type; });
            };
            if (kept && (child->m_fFlags & 1) && child->m_shared && child->m_shared->m_data && child->m_shared->m_textures)
            {
                const M2Data* data = child->m_shared->m_data;
                const auto* textures = reinterpret_cast<const M2Texture*>(static_cast<uintptr_t>(data->m_textures.m_offset));
                for (uint32_t i = 0; i < data->m_textures.m_count; ++i)
                    if (textures[i].m_type != 0 && textures[i].m_type != 2 && !given(textures[i].m_type))
                        stock::ReplaceTexture(child, nullptr, textures[i].m_type, child->m_shared->m_textures[i]);
            }
            std::string bound, missing;
            for (const Model::Texture& t : choice.runtime)
            {
                char path[bind::kNameSize];
                CTexture* texture = FileOf(t.fdid, "blp", path) ? MakeTexture(path) : nullptr;
                if (!texture)
                {
                    missing += " " + std::to_string(t.type) + " (file " + std::to_string(t.fdid) + ")";
                    continue;
                }
                stock::ReplaceTexture(child, nullptr, t.type, texture);
                stock::HandleClose(reinterpret_cast<HOBJECT__*>(texture));
                bound += " " + std::to_string(t.type) + " (" + path + ")";
            }
            if (!missing.empty())
                Tell(true, "runtime-texture", key, what + ": runtime texture type" + missing + " not in the client's files: not bound (white)");
            return "; runtime textures bound, types" + (bound.empty() ? std::string(" none") : bound) +
                   " (ItemDisplayInfoModelMatRes, RetailCollectionTextures)";
        }

        CM2Model* ChildAt(const CM2Model* parent, uint32_t id)
        {
            for (CM2Model* child = parent ? parent->m_attachList : nullptr; child; child = child->m_attachNext)
                if (child->m_attachmentId == id)
                    return child;
            return nullptr;
        }

        std::string Stem(const char* name)
        {
            std::string stem(name ? name : "");
            if (const size_t dot = stem.find_last_of('.'); dot != std::string::npos && stem.find_first_of("\\/", dot) == std::string::npos)
                stem.resize(dot);
            for (char& c : stem)
                c = c == '/' ? '\\' : static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            return stem;
        }

        bool DetachLink(CM2Model* model, uint32_t id)
        {
            if (!ChildAt(model, id))
                return false;
            stock::DetachAllChildrenById(model, nullptr, id);
            return true;
        }

        std::string LayColor(CM2Model* child, uint32_t tag)
        {
            if (!AttachedParticleColor())
                return "";
            const uint32_t color = ParticleColorOfTag(tag);
            if (!color)
                return "";
            return LayParticleColor(child, color)
                       ? "; its emitters of colour index 11 to 13 take ParticleColor " + std::to_string(color) +
                             " of its row, as AddLink's models (RetailItemsAttachedParticleColor)"
                       : "; ParticleColor " + std::to_string(color) + " not in the client's table: its file's own colours";
        }

        std::string Who(const Wearer& w) { return "race " + std::to_string(w.race) + " sex " + std::to_string(w.sex); }
    }

    namespace
    {
        /// The component's fields (CCharacterComponent: race +0x18, sex +0x1C, class +0x20, model +0x38,
        /// m_itemDisplayID[12] +0x428).
        struct Component
        {
            uint8_t* p;
            uint32_t Race() const { return *reinterpret_cast<const uint32_t*>(p + off::CCharacterComponent::fields::m_data_m_preferences_m_raceID); }
            uint32_t Sex() const { return *reinterpret_cast<const uint32_t*>(p + off::CCharacterComponent::fields::m_data_m_preferences_m_sexID); }
            uint32_t Class() const { return *reinterpret_cast<const uint32_t*>(p + 0x20); }
            CM2Model* Model() const { return *reinterpret_cast<CM2Model**>(p + off::CCharacterComponent::fields::m_data_m_model); }
            uint32_t Item(uint32_t slot) const { return reinterpret_cast<const uint32_t*>(p + off::CCharacterComponent::fields::m_itemDisplayID)[slot]; }
        };

        bool Detach(CM2Model* model, uint32_t slot) { return DetachLink(model, skinned::kItemLinkBase + slot); }
    }

    void AfterAddItem(uint8_t* component, int32_t slot)
    {
        if (!g_installed || slot < 0 || static_cast<uint32_t>(slot) >= skinned::kItemLinks || !component || !items::On())
            return;
        const Component c{component};
        CM2Model* model = c.Model();
        if (!model || !model->m_scene)
            return;
        const uint32_t s = static_cast<uint32_t>(slot);
        const uint32_t tag = c.Item(s);
        Display display;
        if (!RetailDisplay(tag, display))
        {
            Detach(model, s); // a 3.3.5 item: no collection, no 3D cloak
            if (s == kCloakSlot)
                DetachCapes(model);
            return;
        }
        const uint32_t item = ItemOfTag(tag);
        const Wearer w{c.Race(), c.Sex(), c.Class()};
        Choice choice = Choose(Tables(), display, w);
        // A body slot's model of ModelType 0 whose file is skinned to the character: its collection
        // (RetailSkinnedAttachedModels). The head's, the shoulders' and the cloak's attached models keep their paths.
        const bool skinnedAttached = choice.kind == Kind::None && s >= 3 && s <= 8 && buckles::SkinnedModels();
        if (skinnedAttached)
            choice = ChooseSkinnedAttached(Tables(), display, w, &SkinnedToCharacter, nullptr);
        const uint64_t key = (uint64_t{item} << 16) | (w.race << 1) | (w.sex & 1);
        if (s == kCloakSlot)
            LayCape(component, model, display, tag, item, w, key);
        if (choice.kind == Kind::None)
        {
            Detach(model, s);
            return;
        }
        if (!RetailBody(component))
        {
            Detach(model, s);
            Tell(false, "collection-body", key,
                 "item " + std::to_string(item) + " (" + Who(w) + "): collection model not drawn: not a retail body (its bones are the HD "
                 "skeleton's)");
            return;
        }
        char modelPath[bind::kNameSize], texturePath[bind::kNameSize];
        const bool haveModel = choice.kind == Kind::Found && FileOf(choice.fdid, "m2", modelPath);
        const bool haveSkin = haveModel && FileOf(choice.skin, "blp", texturePath);
        if (!haveModel)
        {
            Detach(model, s);
            Tell(true, "collection-file", key,
                 "item " + std::to_string(item) + " (" + Who(w) + "): collection resource " + std::to_string(display.modelRes[choice.modelIndex]) +
                     (choice.kind == Kind::NoFile ? ": no ModelFileData file fits the race and sex"
                                                  : ": model " + std::to_string(choice.fdid) + " not in the client's files") +
                     ": not drawn");
            return;
        }

        // The same file already there (the client adds an item again at each look or visual change): kept.
        const uint32_t id = skinned::kItemLinkBase + s;
        CM2Model* child = ChildAt(model, id);
        if (child && (!child->m_shared || Stem(child->m_shared->m_fileName) != Stem(modelPath)))
        {
            stock::DetachAllChildrenById(model, nullptr, id);
            child = nullptr;
        }
        const bool kept = child != nullptr;
        if (child)
            child->m_fFlags |= kAtRoot;
        else
        {
            child = stock::CreateModel(model->m_scene, nullptr, modelPath, 0);
            if (child)
            {
                // At the character's root: no attachment of the character is asked (attachToRoot), the parent holds it.
                stock::AttachToParent(child, nullptr, model, id, nullptr, 1);
                stock::Release(child, nullptr);
                child = ChildAt(model, id);
            }
        }
        if (!child)
        {
            Tell(true, "collection-made", key, "item " + std::to_string(item) + " (" + Who(w) + "): collection model " + modelPath +
                                                   " could not be made (CM2Scene::CreateModel): not drawn");
            return;
        }

        // Its geosets: the slot's (the wrist's group 23), or all of the file's where the slot has no row (not confirmed
        // against retail).
        std::vector<uint16_t> geosets;
        const bool mapped = Geosets(s, display, geosets, items::WristGeosets());
        stock::SetGeometryVisible(child, nullptr, 0, 0xFFFF, mapped ? 0 : 1);
        std::string shown = mapped ? "" : "all (no row for the slot, not confirmed against retail)";
        for (uint16_t g : geosets)
        {
            stock::SetGeometryVisible(child, nullptr, g, g, 1);
            shown += (shown.empty() ? "" : " ") + std::to_string(g);
        }
        // Its object skin (texture type 2).
        if (haveSkin)
            if (CTexture* texture = MakeTexture(texturePath))
            {
                stock::ReplaceTexture(child, nullptr, 2, texture);
                stock::HandleClose(reinterpret_cast<HOBJECT__*>(texture));
            }
        const std::string runtime =
            BindRuntimeTextures(child, choice, kept, "item " + std::to_string(item) + " (" + Who(w) + "): collection model " + modelPath, key) + LayColor(child, tag);
        if (!haveSkin)
            Tell(true, "collection-texture", key,
                 "item " + std::to_string(item) + " (" + Who(w) + "): collection texture " + std::to_string(choice.skin) +
                     (choice.skin ? " not in the client's files" : " (none named)") + ": the model's own");
        Tell(false, "collection", (key << 4) | s,
             "item " + std::to_string(item) + " (" + Who(w) + ", slot " + std::to_string(s) + "): collection model " + modelPath +
                 " (ItemDisplayInfo " + std::to_string(display.id) + " model " + std::to_string(choice.modelIndex) + ", texture " +
                 (haveSkin ? std::string(texturePath) : std::string("none")) + ") " + (kept ? "kept" : "attached") +
                 " at the character's root (link " + std::to_string(id) + "), following its bones" +
                 (skinnedAttached && choice.kind == Kind::Found
                      ? std::string(" (its ModelType 0, its file skinned to the character: key bones, its SpineLow at a character's height; "
                                    "RetailSkinnedAttachedModels)")
                      : std::string()) +
                 "; geosets shown " + (shown.empty() ? "none" : shown) + runtime);
    }

    uint32_t BeforeRemoveItem(uint8_t* component, int32_t slot)
    {
        if (!g_installed || !component || slot < 0 || static_cast<uint32_t>(slot) >= skinned::kItemLinks)
            return 0;
        uint32_t detached = 0;
        if (CM2Model* model = Component{component}.Model())
        {
            detached += Detach(model, static_cast<uint32_t>(slot)) ? 1 : 0;
            if (static_cast<uint32_t>(slot) == kCloakSlot)
                detached += DetachCapes(model) ? 1 : 0;
        }
        return detached;
    }

    void Install()
    {
        g_installed = true;
        wxl::Log::Info("items: retail items' collection models (ModelType 1) drawn on a retail body, following its bones (links {:#x} "
                       "to {:#x}; the minute's cost on the \"collection models\" line) (RetailItems)",
                       skinned::kItemLinkBase, skinned::kItemLinkBase + skinned::kItemLinks - 1);
        wxl::Log::Info("items: retail 3D cloaks (ModelType 4) drawn on a retail body: one with key bones at a character's heights "
                       "following its bones at the root (link {:#x}), one without, {}, at the back attachment {} (not confirmed "
                       "against retail); their minute on the \"3D cloaks\" line (RetailItems)", skinned::kCapeLink,
                       items::CapesOwnSkeleton() ? "or with a skeleton of its own about its origin (RetailCapesOwnSkeleton)"
                                                 : "(a skeleton of its own follows the character: RetailCapesOwnSkeleton off)",
                       kBackAttachment);
    }
}
