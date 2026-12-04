// SPDX-License-Identifier: GPL-3.0-or-later
// A retail item's collection model on a retail character (character/ItemCollections.hpp): the client's part. The
// model is attached as character/SkinnedModels.cpp attaches a skinned one (CM2Scene::CreateModel, then
// CM2Model::AttachToParent at the character's root under skinned::kItemLinkBase + the item slot); the client then
// animates it from the character's AnimateAttachmentsMT, where skinned::Follow gives it the character's bone matrices
// (matched by name CRC, as the deployed files show), draws it, fades it, copies it with a portrait or a dress-up
// model (FaceBones KeepCopiedChild) and frees it with the character (CM2Model's attach list), as a helmet.

#include "character/ItemCollections.hpp"

#include "character/BeltBuckles.hpp"
#include "character/CharacterGeosets.hpp"
#include "character/ItemTables.hpp"
#include "character/RetailItems.hpp"
#include "character/SkinnedModels.hpp"

#include "bind/FileNames.hpp"

#include "wxl/Log.hpp"
#include "wxl/offsets/CGxTexFlags.hpp"
#include "wxl/offsets/CM2Model.hpp"
#include "wxl/offsets/CM2Scene.hpp"
#include "wxl/offsets/SFile.hpp"
#include "wxl/offsets/free/G.hpp"
#include "wxl/offsets/free/H.hpp"
#include "wxl/offsets/free/S.hpp"
#include "wxl/offsets/free/T.hpp"

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cctype>
#include <cstring>
#include <vector>
#include <map>
#include <mutex>
#include <set>
#include <shared_mutex>
#include <unordered_map>
#include <string>

namespace wxl_modern_m2::character::items::collections
{
    using namespace wxl_modern_m2::gen;

    namespace
    {
        namespace off = ::wxl::offsets;

        namespace stock
        {
            inline const auto FileExists = reinterpret_cast<int32_t(__stdcall*)(const char*)>(off::SFile::FileExists);
            inline const auto CreateModel = reinterpret_cast<CM2Model*(__fastcall*)(CM2Scene*, void*, const char*, uint32_t)>(off::CM2Scene::CreateModel);
            /// CM2Model::AttachToParent (0x00831630): parent, attachment id, position, attachToRoot.
            inline const auto AttachToParent = reinterpret_cast<void(__fastcall*)(CM2Model*, void*, CM2Model*, uint32_t, const C3Vector*, int32_t)>(off::CM2Model::AttachToParent);
            inline const auto DetachAllChildrenById = reinterpret_cast<void(__fastcall*)(CM2Model*, void*, uint32_t)>(off::CM2Model::DetachAllChildrenById);
            inline const auto Release = reinterpret_cast<void(__fastcall*)(CM2Model*, void*)>(off::CM2Model::Release);
            inline const auto SetGeometryVisible = reinterpret_cast<void(__fastcall*)(CM2Model*, void*, uint32_t, uint32_t, int32_t)>(off::CM2Model::SetGeometryVisible);
            inline const auto ReplaceTexture = reinterpret_cast<void(__fastcall*)(CM2Model*, void*, uint32_t, CTexture*)>(off::CM2Model::ReplaceTexture);
            inline const auto HandleClose = reinterpret_cast<void(__cdecl*)(HOBJECT__*)>(off::HandleClose);
            inline const auto CGxTexFlags_ctor = reinterpret_cast<void(__fastcall*)(CGxTexFlags*, void*, EGxTexFilter, uint32_t, uint32_t, uint32_t, uint32_t,
                                                                                   uint32_t, uint32_t, uint32_t, uint32_t, uint32_t)>(off::CGxTexFlags::ctor);
            inline const auto TextureCreate = reinterpret_cast<CTexture*(__cdecl*)(const char*, CGxTexFlags, CStatus*, uint32_t)>(off::TextureCreate_4B9760);
            inline const auto GetGlobalStatusObj = reinterpret_cast<CStatus&(__cdecl*)()>(off::GetGlobalStatusObj);
            /// CM2Model::DetachFromParent (0x008274F0, thiscall): unlinked, released, freed at its last reference.
            inline const auto DetachFromParent = reinterpret_cast<void(__fastcall*)(CM2Model*, void*)>(off::CM2Model::DetachFromParent);
            /// CM2Model::SetBoneSequence (0x00832AB0): bone id, sequence id, variation, time, speed, blend, primary.
            inline const auto SetBoneSequence = reinterpret_cast<void(__fastcall*)(CM2Model*, void*, uint32_t, uint32_t, uint32_t, uint32_t, float, int32_t, int32_t)>(off::CM2Model::SetBoneSequence);
            inline const auto IsLoaded = reinterpret_cast<uint32_t(__fastcall*)(CM2Model*, void*, int32_t, int32_t)>(off::CM2Model::IsLoaded);
            inline const auto HasAttachment = reinterpret_cast<int32_t(__fastcall*)(CM2Model*, void*, uint32_t)>(off::CM2Model::HasAttachment);
            inline const auto SFile_OpenEx = reinterpret_cast<int32_t(__stdcall*)(SArchive*, const char*, uint32_t, SFileImpl**)>(off::SFile::OpenEx);
            inline const auto SFileReadFile = reinterpret_cast<int32_t(__stdcall*)(SFileImpl*, void*, uint32_t, uint32_t*, void*, uint32_t)>(off::SFileReadFile);
            inline const auto SFileGetFileSize = reinterpret_cast<uint32_t(__stdcall*)(SFileImpl*, uint32_t*)>(off::SFileGetFileSize);
            inline const auto SFileCloseFile = reinterpret_cast<int32_t(__stdcall*)(SFileImpl*)>(off::SFileCloseFile);
        }

        /// CM2Model m_fFlags 0x40000: attached at its parent's root (AttachToParent's attachToRoot).
        constexpr uint32_t kAtRoot = 0x40000;

        bool g_installed = false;

        /// The component's fields (CCharacterComponent: race +0x18, sex +0x1C, class +0x20, model +0x38,
        /// m_itemDisplayID[12] +0x428).
        struct Component
        {
            uint8_t* p;
            uint32_t Race() const { return *reinterpret_cast<const uint32_t*>(p + 0x18); }
            uint32_t Sex() const { return *reinterpret_cast<const uint32_t*>(p + 0x1C); }
            uint32_t Class() const { return *reinterpret_cast<const uint32_t*>(p + 0x20); }
            CM2Model* Model() const { return *reinterpret_cast<CM2Model**>(p + 0x38); }
            uint32_t Item(uint32_t slot) const { return reinterpret_cast<const uint32_t*>(p + 0x428)[slot]; }
        };

        /// One line per key and kind, at most 256 of a kind.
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

        /// A collection's or 3D cloak's runtime textures past its object skin (Choice::runtime: its display's
        /// ItemDisplayInfoModelMatRes types 3, 4, 24...), bound by type as its object skin is (CM2Model::ReplaceTexture
        /// 0x00825260, which a model still loading queues). Unbound, such a texture is the shared model's solid white
        /// (CM2Shared::Initialize, TextureCreateSolid 0xFFFFFFFF). A model kept from a former display (the same
        /// file, loaded) first gets its shared model's own back for the runtime types the new display does not give: 97
        /// of the 594 retail collection and cloak resources have displays that give different ones. What the item's line
        /// says is returned.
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

        bool Detach(CM2Model* model, uint32_t slot) { return DetachLink(model, skinned::kItemLinkBase + slot); }

        /// The particle colour its display's row gives, laid on a model of its own (RetailItemsAttachedParticleColor).
        /// The client recolours AddLink's models alone: ReplaceParticleColor (0x004EA9E0) has two callers,
        /// AddLink (0x004EAB2F, the row's +0x60) and ReplaceMonsterSkin; a model of CreateModel and AttachToParent kept
        /// its file's own colours on its emitters 11 to 13 (3D cloak 276163, ParticleColorID 2726: its sparks' middle
        /// key the file's (185, 237, 52), the row's (170, 0, 0)). The text the model's line takes ("" for none).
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

        // ---- 3D cloaks (ModelType 4) ----

        // The minute's cloaks attached (main thread).
        uint32_t g_capesAtBack = 0, g_capesFollowing = 0;
        // The minute's sequences asked by the cloaks of a skeleton of their own (any thread).
        std::atomic<uint32_t> g_animChanges{0};

        // The trace of the first 32 sequences asked: what the cloak plays 1, 10 and 40 frames later.
        struct Trace
        {
            uint32_t anim = 0, wanted = 0, before = 0xFFFF, frames = 0;
        };
        std::mutex g_traceLock;
        std::unordered_map<const CM2Model*, Trace> g_traces;
        std::atomic<int32_t> g_tracesLeft{32};
        std::atomic<int32_t> g_tracesActive{0};

        void ArmTrace(const CM2Model* child, uint32_t anim, uint32_t wanted, uint32_t before)
        {
            if (g_tracesLeft.fetch_sub(1, std::memory_order_relaxed) <= 0)
            {
                g_tracesLeft.store(0, std::memory_order_relaxed);
                return;
            }
            std::lock_guard<std::mutex> guard(g_traceLock);
            if (g_traces.insert_or_assign(child, Trace{anim, wanted, before, 0}).second)
                g_tracesActive.fetch_add(1, std::memory_order_relaxed);
        }

        /// Whether a model is an item's (its file under item\: a 3D cloak at the back; the client attaches no item's
        /// model at the back, its spell effects there are spells\ files).
        bool IsItemFile(const CM2Model* child)
        {
            const char* name = child && child->m_shared ? child->m_shared->m_fileName : nullptr;
            return name && (_strnicmp(name, "item\\", 5) == 0 || _strnicmp(name, "item/", 5) == 0);
        }

        /// The 3D cloak at the character's back attachment, null when none.
        CM2Model* CapeAtBack(const CM2Model* parent)
        {
            for (CM2Model* child = parent ? parent->m_attachList : nullptr; child; child = child->m_attachNext)
                if (child->m_attachmentId == kBackAttachment && IsItemFile(child))
                    return child;
            return nullptr;
        }

        // The cloaks of a skeleton of their own at a back, and how each takes its character's animation:
        // written on the main thread (LayCape, DetachBackCapes), read by the animation's threads (FollowAnimation). An
        // entry is good only for the model of the same shared file at a back attachment (a model freed with its
        // character leaves its entry; the table is emptied past 1 024).
        struct AnimEntry
        {
            const CM2Shared* shared = nullptr;
            CapeAnim mode = CapeAnim::Stand;
        };
        std::shared_mutex g_animLock;
        std::unordered_map<const CM2Model*, AnimEntry> g_anims;

        void SetAnim(const CM2Model* child, CapeAnim mode)
        {
            std::unique_lock<std::shared_mutex> guard(g_animLock);
            if (mode == CapeAnim::Stand || !child)
            {
                g_anims.erase(child);
                return;
            }
            if (g_anims.size() >= 1024)
                g_anims.clear();
            g_anims[child] = {child->m_shared, mode};
        }

        /// The cloaks at the back taken off (each unlinked and released: CM2Model::DetachFromParent 0x008274F0).
        bool DetachBackCapes(CM2Model* parent)
        {
            bool any = false;
            for (CM2Model* child = parent ? parent->m_attachList : nullptr; child;)
            {
                CM2Model* next = child->m_attachNext;
                if (child->m_attachmentId == kBackAttachment && IsItemFile(child))
                {
                    SetAnim(child, CapeAnim::Stand);
                    stock::DetachFromParent(child, nullptr), any = true;
                }
                child = next;
            }
            return any;
        }

        bool DetachCapes(CM2Model* parent) { return DetachLink(parent, skinned::kCapeLink) | DetachBackCapes(parent); }

        /// A model file's rig, read once a file (its bones: CapeRig with `ownSkeleton` true) through the client's files
        /// (main thread: AddItem's).
        Rig RigOf(const char* path)
        {
            static std::map<std::string, Rig> known;
            const std::string stem = Stem(path);
            if (const auto it = known.find(stem); it != known.end())
                return it->second;
            Rig rig = Rig::Unreadable;
            SFileImpl* file = nullptr;
            if (stock::SFile_OpenEx(nullptr, path, 0, &file) && file)
            {
                const uint32_t size = stock::SFileGetFileSize(file, nullptr);
                std::vector<uint8_t> bytes(size <= (16u << 20) ? size : 0);
                uint32_t got = 0;
                if (!bytes.empty() && stock::SFileReadFile(file, bytes.data(), size, &got, nullptr, 0) && got == size)
                    rig = CapeRig(bytes.data(), bytes.size(), true);
                stock::SFileCloseFile(file);
            }
            known[stem] = rig;
            return rig;
        }

        /// A cloak file's rig: RetailCapesOwnSkeleton off, a skeleton of its own follows the character.
        Rig CapeRigOf(const char* path)
        {
            const Rig rig = RigOf(path);
            return rig == Rig::OwnSkeleton && !items::CapesOwnSkeleton() ? Rig::Follows : rig;
        }

        /// The cloak slot's 3D cloak laid again: the former one detached unless it is the same file at the same place.
        void LayCape(uint8_t* component, CM2Model* model, const Display& display, uint32_t tag, uint32_t item, const Wearer& w, uint64_t key)
        {
            const Choice choice = Choose(Tables(), display, w, 4);
            if (choice.kind == Kind::None)
            {
                DetachCapes(model);
                return;
            }
            const std::string what = "item " + std::to_string(item) + " (" + Who(w) + "): 3D cloak (ItemDisplayInfo " + std::to_string(display.id) +
                                     " model " + std::to_string(choice.modelIndex) + ", resource " + std::to_string(display.modelRes[choice.modelIndex]) + ")";
            if (!RetailBody(component))
            {
                DetachCapes(model);
                Tell(false, "cape-body", key, what + " not drawn: not a retail body (no HD skeleton: no back attachment 12 to hold it, no "
                                                     "cape bones to follow); the cloak's textures and geosets alone");
                return;
            }
            char modelPath[bind::kNameSize], texturePath[bind::kNameSize];
            if (!(choice.kind == Kind::Found && FileOf(choice.fdid, "m2", modelPath)))
            {
                DetachCapes(model);
                Tell(true, "cape-file", key,
                     what + " not drawn: " + (choice.kind == Kind::NoFile ? std::string("no ModelFileData file fits the race and sex")
                                                                          : "model " + std::to_string(choice.fdid) + " not in the client's files"));
                return;
            }
            const Rig rig = CapeRigOf(modelPath);
            if (rig == Rig::Unreadable)
            {
                DetachCapes(model);
                Tell(true, "cape-rig", key, what + " " + modelPath + " not drawn: its bones could not be read (not an M2 of an MD20 block)");
                return;
            }
            const bool follows = rig == Rig::Follows;
            const uint32_t id = follows ? skinned::kCapeLink : kBackAttachment;
            // The other place's cloak goes; this place's one is kept when it is the same file.
            if (follows)
                DetachBackCapes(model);
            else
                DetachLink(model, skinned::kCapeLink);
            CM2Model* child = follows ? ChildAt(model, id) : CapeAtBack(model);
            if (child && (!child->m_shared || Stem(child->m_shared->m_fileName) != Stem(modelPath)))
            {
                follows ? DetachLink(model, id) : DetachBackCapes(model);
                child = nullptr;
            }
            const bool kept = child != nullptr;
            if (!child && !follows && stock::IsLoaded(model, nullptr, 0, 0) && !stock::HasAttachment(model, nullptr, kBackAttachment))
            {
                Tell(true, "cape-link", key, what + " " + modelPath + " not drawn: the character's model has no attachment 12 (Back)");
                return;
            }
            if (!child)
                child = stock::CreateModel(model->m_scene, nullptr, modelPath, 0);
            if (!child)
            {
                Tell(true, "cape-made", key, what + " " + modelPath + " not drawn: it could not be made (CM2Scene::CreateModel)");
                return;
            }
            if (kept && follows)
                child->m_fFlags |= kAtRoot;

            // Its geosets and its object skin, before it is attached (AttachToParent links it at once, to a character
            // still loading too: its bone is found once the character is loaded).
            std::vector<uint16_t> geosets;
            const bool filtered = CapeGeosets(rig, display, geosets);
            stock::SetGeometryVisible(child, nullptr, 0, 0xFFFF, filtered ? 0 : 1);
            std::string shown = filtered ? "" : "all of its file";
            for (uint16_t g : geosets)
            {
                stock::SetGeometryVisible(child, nullptr, g, g, 1);
                shown += (shown.empty() ? "" : " ") + std::to_string(g);
            }
            const bool haveSkin = FileOf(choice.skin, "blp", texturePath);
            if (haveSkin)
                if (CTexture* texture = MakeTexture(texturePath))
                {
                    stock::ReplaceTexture(child, nullptr, 2, texture);
                    stock::HandleClose(reinterpret_cast<HOBJECT__*>(texture));
                }
            const std::string runtime = BindRuntimeTextures(child, choice, kept, what + " " + modelPath, key) + LayColor(child, tag);
            if (!haveSkin)
                Tell(true, "cape-texture", key, what + ": texture " + std::to_string(choice.skin) +
                                                    (choice.skin ? " not in the client's files" : " (none named)") + ": the model's own");
            if (!kept)
            {
                // Following: at the root, no attachment of the character asked; at the back: attachment 12.
                stock::AttachToParent(child, nullptr, model, id, nullptr, follows ? 1 : 0);
                stock::Release(child, nullptr);
                ++(follows ? g_capesFollowing : g_capesAtBack);
            }
            // A skeleton of its own: its character's animation (RetailCapesAnimations).
            const CapeAnim anim = rig == Rig::OwnSkeleton ? CapeAnimOf(items::CapesAnimations(), display.flags) : CapeAnim::Stand;
            if (!follows)
                SetAnim(child, anim);
            static const char* const kAnimNames[] = {"its Stand alone", "its character's animation by id",
                                                     "its character's animation by id, else 215 in the air and 213 moving (not confirmed)"};
            const std::string animated = rig == Rig::OwnSkeleton ? std::string("; animation: ") + kAnimNames[static_cast<uint32_t>(anim)] +
                                                                       " (display flags " + std::to_string(display.flags) +
                                                                       ", RetailCapesAnimations " + std::to_string(items::CapesAnimations()) + ")"
                                                                 : "";
            Tell(false, "cape", (key << 1) | (follows ? 1 : 0),
                 what + " " + modelPath + " (texture " + (haveSkin ? std::string(texturePath) : std::string("none")) + ") " + (kept ? "kept" : "attached") +
                     (follows ? " at the character's root (link " + std::to_string(id) + "), following its bones (it has key bones, its "
                                "SpineLow at a character's height)"
                              : std::string(" at the character's attachment 12 (Back), its own bones its own (") +
                                    (rig == Rig::OwnSkeleton ? "its key bones a skeleton of its own about its origin, its SpineLow below "
                                                               "the character's heights: RetailCapesOwnSkeleton"
                                                             : "it has no key bone") +
                                    "; the back: not confirmed against retail)") +
                     "; geosets shown " + (shown.empty() ? "none" : shown) + runtime + animated);
        }
    }

    void FollowAnimation(CM2Model* child, CM2Model* parent)
    {
        if (!g_installed || !child || !parent || !child->m_shared || !child->m_shared->m_data || !child->m_bones || !parent->m_bones ||
            !(child->m_fFlags & 1) || !(parent->m_fFlags & 1))
            return;
        CapeAnim mode;
        {
            std::shared_lock<std::shared_mutex> guard(g_animLock);
            const auto it = g_anims.find(child);
            if (it == g_anims.end() || it->second.shared != child->m_shared)
                return;
            mode = it->second.mode;
        }
        // The character's animation: the one its root bone was asked (M2ModelBone +0x90, the primary id CM2Model::
        // SetBoneSequence 0x00832AB0 keeps before any fallback: the base animation CGUnit_C::PlayBaseAnimation sets).
        const uint32_t anim = parent->m_bones[0].m_sequenceId;
        if (anim == 0xFFFFFFFF)
            return;
        const M2Data* data = child->m_shared->m_data;
        const auto* sequences = reinterpret_cast<const M2Sequence*>(static_cast<uintptr_t>(data->m_sequences.m_offset));
        uint16_t ids[64];
        const uint32_t count = data->m_sequences.m_count < 64 ? data->m_sequences.m_count : 64;
        for (uint32_t i = 0; i < count; ++i)
            ids[i] = sequences[i].m_id;
        const uint32_t wanted = CapeSequence(anim, mode, ids, count);
        if (wanted == child->m_bones[0].m_sequenceId)
            return;
        // Every bone (0xFFFFFFFF), a variation the client picks, from its start, at the character's speed when it is the
        // character's own animation, blended by the sequence's blend time (the 8 files' sequences are all in the file:
        // flag 0x20, so nothing is loaded later).
        const float speed = wanted == anim ? parent->m_bones[0].m_sequence.m_speed : 1.0f;
        const uint32_t before = child->m_bones[0].m_sequence.m_sequenceIndex;
        stock::SetBoneSequence(child, nullptr, 0xFFFFFFFF, wanted, 0xFFFFFFFF, 0, speed > 0.0f ? speed : 1.0f, 1, 1);
        g_animChanges.fetch_add(1, std::memory_order_relaxed);
        ArmTrace(child, anim, wanted, before);
        const bool own = std::find(ids, ids + count, static_cast<uint16_t>(wanted)) != ids + count;
        Tell(false, "cape-anim", (uint64_t{child->m_shared->m_fileNameHash} << 32) | (uint64_t{anim & 0xFFFF} << 16) | (wanted & 0xFFFF),
             std::string(child->m_shared->m_fileName) + ": its character plays animation " + std::to_string(anim) + ", it plays " +
                 std::to_string(wanted) +
                 (wanted != anim ? " (substitute, not confirmed)" : own ? " (its own sequence)" : " (lacking: the client's AnimationData fallback)") +
                 " (RetailCapesAnimations)");
    }

    uint32_t TakeAnimChanges() { return g_animChanges.exchange(0, std::memory_order_relaxed); }

    void TraceAnimation(CM2Model* child)
    {
        if (!g_tracesActive.load(std::memory_order_relaxed))
            return;
        Trace trace;
        uint32_t frame;
        {
            std::lock_guard<std::mutex> guard(g_traceLock);
            const auto it = g_traces.find(child);
            if (it == g_traces.end())
                return;
            frame = ++it->second.frames;
            trace = it->second;
            if (frame >= 40)
                g_traces.erase(it), g_tracesActive.fetch_sub(1, std::memory_order_relaxed);
        }
        if (frame != 1 && frame != 10 && frame != 40)
            return;
        if (!child->m_shared || !child->m_shared->m_data || !child->m_bones || !child->m_boneMatrices)
            return;
        const M2Data* data = child->m_shared->m_data;
        const uint32_t count = data->m_bones.m_count;
        const auto* sequences = reinterpret_cast<const M2Sequence*>(static_cast<uintptr_t>(data->m_sequences.m_offset));
        auto seqId = [&](uint32_t index) { return index < data->m_sequences.m_count ? int32_t(sequences[index].m_id) : -1; };
        const auto* bones = reinterpret_cast<const M2CompBone*>(static_cast<uintptr_t>(data->m_bones.m_offset));
        // Bone 0, two wing bones of their own keys and a wing tip (ulatek: 5 and 30 rotate, 42 is a tip): what each
        // plays (its sequence index's id, its time), its blend, its rotation of this frame, and the tip's place
        // against bone 2's in the view (yards; Stand to 215 moves it up to 0.46 yd in the file).
        std::string line = std::string(child->m_shared->m_fileName) + ": " + std::to_string(frame) + " frame(s) after asking " +
                           std::to_string(trace.wanted) + " (for its character's " + std::to_string(trace.anim) + "; it played sequence " +
                           std::to_string(seqId(trace.before)) + "): model flags " + std::to_string(child->m_fFlags & 0x800 ? 1 : 0) +
                           " (0x800: no blend)";
        for (uint32_t i : {0u, 5u, 30u, 42u})
        {
            if (i >= count)
                continue;
            const M2ModelBone& b = child->m_bones[i];
            char part[256];
            std::snprintf(part, sizeof part, "; bone %u: own sequence %d, plays %d at %u ms, blend %.2f, rotation (%.3f %.3f %.3f %.3f)", i,
                          seqId(b.m_sequence.m_sequenceIndex), seqId(b.m_sequence.m_animIndex), b.m_sequence.m_currentTime, b.m_blendFactor,
                          b.m_rotation.m_currentValue.x, b.m_rotation.m_currentValue.y, b.m_rotation.m_currentValue.z, b.m_rotation.m_currentValue.w);
            line += part;
        }
        if (count > 42)
        {
            auto at = [&](uint32_t i) {
                const C44Matrix& m = child->m_boneMatrices[i];
                const C3Vector& p = bones[i].m_pivot;
                return C3Vector(p.x * m.a0 + p.y * m.b0 + p.z * m.c0 + m.d0, p.x * m.a1 + p.y * m.b1 + p.z * m.c1 + m.d1,
                                p.x * m.a2 + p.y * m.b2 + p.z * m.c2 + m.d2);
            };
            const C3Vector tip = at(42), base = at(2);
            char part[128];
            std::snprintf(part, sizeof part, "; tip 42 from bone 2 (view) (%.3f %.3f %.3f)", tip.x - base.x, tip.y - base.y, tip.z - base.z);
            line += part;
        }
        wxl::Log::Info("items: trace: {} (RetailCapesAnimations)", line.c_str());
    }

    void TakeCapeCounts(uint32_t& atBack, uint32_t& following)
    {
        atBack = g_capesAtBack, following = g_capesFollowing;
        g_capesAtBack = g_capesFollowing = 0;
    }

    Rig FileRig(uint32_t fdid)
    {
        char path[bind::kNameSize];
        return FileOf(fdid, "m2", path) ? RigOf(path) : Rig::Unreadable;
    }

    bool SkinnedToCharacter(void*, uint32_t fdid) { return FileRig(fdid) == Rig::Follows; }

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
