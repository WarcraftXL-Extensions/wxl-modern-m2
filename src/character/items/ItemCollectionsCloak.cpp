// SPDX-License-Identifier: GPL-3.0-or-later
// A retail 3D cloak (ItemDisplayInfo ModelType 4) on a retail character (character/items/ItemCollections.hpp): the client's
// part. A cloak with key bones is attached as a collection model is (character/items/ItemCollections.cpp), at the
// character's root under skinned::kCapeLink, and follows the character's bones; one without is attached at the
// character's back attachment, its own bones its own, and takes its character's animation from FollowAnimation.

#include "character/items/ItemCollections.hpp"

#include "character/items/ItemCollectionsInternal.hpp"
#include "character/items/ItemTables.hpp"
#include "character/items/RetailItems.hpp"
#include "character/looks/CharacterGeosets.hpp"
#include "character/looks/SkinnedModels.hpp"

#include "bind/FileNames.hpp"

#include "wxl/Log.hpp"

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <mutex>
#include <shared_mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace wxl_modern_m2::character::items::collections
{
    using namespace wxl_modern_m2::client;
    using namespace detail;

    namespace
    {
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
    }

    namespace detail
    {
        bool DetachCapes(CM2Model* parent) { return DetachLink(parent, skinned::kCapeLink) | DetachBackCapes(parent); }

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
}
