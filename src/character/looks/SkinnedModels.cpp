// SPDX-License-Identifier: GPL-3.0-or-later
// A retail character's skinned models (character/looks/SkinnedModels.hpp).

#include "character/looks/SkinnedModels.hpp"

#include "bind/FileNames.hpp"
#include "character/items/BeltBuckles.hpp"
#include "character/looks/CharacterGeosets.hpp"
#include "character/items/ItemCollections.hpp"
#include "character/looks/SkinnedBones.hpp"

#include "wxl/Log.hpp"
#include "wxl/offsets/CM2Model.hpp"
#include "wxl/offsets/CM2Scene.hpp"

#include <windows.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cctype>
#include <mutex>
#include <set>
#include <string>
#include <tuple>
#include <vector>

namespace wxl_modern_m2::character::skinned
{
    using namespace wxl_modern_m2::client;

    namespace
    {
        namespace off = ::wxl::offsets;

        namespace stock
        {
            /// CM2Scene::CreateModel (Wow.exe 0x0081F8F0, thiscall): as CCharacterComponent::AddLink (0x004EAA70) makes an item's.
            inline const auto CreateModel = reinterpret_cast<CM2Model*(__fastcall*)(CM2Scene*, void*, const char*, uint32_t)>(off::CM2Scene::CreateModel);
            /// CM2Model::AttachToParent (0x00831630): parent, attachment id, position, attachToRoot.
            inline const auto AttachToParent = reinterpret_cast<void(__fastcall*)(CM2Model*, void*, CM2Model*, uint32_t, const C3Vector*, int32_t)>(off::CM2Model::AttachToParent);
            inline const auto DetachAllChildrenById = reinterpret_cast<void(__fastcall*)(CM2Model*, void*, uint32_t)>(off::CM2Model::DetachAllChildrenById);
            inline const auto Release = reinterpret_cast<void(__fastcall*)(CM2Model*, void*)>(off::CM2Model::Release);
            inline const auto SetGeometryVisible = reinterpret_cast<void(__fastcall*)(CM2Model*, void*, uint32_t, uint32_t, int32_t)>(off::CM2Model::SetGeometryVisible);
        }

        /// CM2Model m_fFlags bit 1: loaded (its bones and matrices made).
        constexpr uint32_t kLoaded = 1;
        /// CM2Model m_fFlags 0x40000: attached at its parent's root (CM2Model::AttachToParent's attachToRoot).
        constexpr uint32_t kAtRoot = 0x40000;

        bool g_on = true;

        /// A skinned model's bones as a character's, by the two files (their names' hashes and bone counts: a shared
        /// model's address is used again once it is unloaded, its file's name is not). Added once, never removed; read
        /// by the animation's threads without a lock.
        struct Pair
        {
            uint32_t childName, parentName, childBones, parentBones;
            Remap remap;
        };
        /// Items' collections too (a file per race and sex, a set per slot): room for a crowd's (16 KB of pointers).
        constexpr uint32_t kMaxPairs = 2048;
        std::array<std::atomic<const Pair*>, kMaxPairs> g_pairs{};
        std::atomic<uint32_t> g_pairCount{0};
        std::mutex g_pairLock;
        std::atomic<bool> g_pairsFull{false};

        // The minute's counts (any thread).
        std::atomic<uint64_t> g_followed{0}, g_bones{0}, g_ticks{0};
        // The same for the items' collection models (IsItemLink), apart.
        std::atomic<uint64_t> g_itemFollowed{0}, g_itemBones{0}, g_itemTicks{0};
        // The same for the 3D cloaks that follow their character (kCapeLink), apart.
        std::atomic<uint64_t> g_capeFollowed{0}, g_capeBones{0}, g_capeTicks{0};
        // Main thread.
        uint32_t g_frames = 0, g_attached = 0, g_kept = 0, g_detached = 0;
        uint64_t g_since = 0;

        std::string Stem(const char* name)
        {
            std::string stem(name ? name : "");
            if (const size_t dot = stem.find_last_of('.'); dot != std::string::npos && stem.find_first_of("\\/", dot) == std::string::npos)
                stem.resize(dot);
            for (char& c : stem)
                c = c == '/' ? '\\' : static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            return stem;
        }

        const Pair* FindPair(uint32_t childName, uint32_t parentName, uint32_t childBones, uint32_t parentBones)
        {
            const uint32_t count = g_pairCount.load(std::memory_order_acquire);
            for (uint32_t i = 0; i < count; ++i)
            {
                const Pair* pair = g_pairs[i].load(std::memory_order_acquire);
                if (pair && pair->childName == childName && pair->parentName == parentName && pair->childBones == childBones &&
                    pair->parentBones == parentBones)
                    return pair;
            }
            return nullptr;
        }

        /// The remap of a skinned model onto its character, built the first time the two are animated together.
        const Pair* PairOf(const CM2Shared* child, const CM2Shared* parent)
        {
            const M2Data* cd = child->m_data;
            const M2Data* pd = parent->m_data;
            if (const Pair* pair = FindPair(child->m_fileNameHash, parent->m_fileNameHash, cd->m_bones.m_count, pd->m_bones.m_count))
                return pair;
            std::lock_guard<std::mutex> guard(g_pairLock);
            if (const Pair* pair = FindPair(child->m_fileNameHash, parent->m_fileNameHash, cd->m_bones.m_count, pd->m_bones.m_count))
                return pair;
            const uint32_t count = g_pairCount.load(std::memory_order_acquire);
            if (count >= kMaxPairs)
            {
                if (!g_pairsFull.exchange(true))
                    wxl::Log::Warn("skinned models: more than {} pairs of a collection file and a character model: {} on {} keeps its own "
                                   "bones (it does not follow the character)", kMaxPairs, child->m_fileName, parent->m_fileName);
                return nullptr;
            }
            auto* pair = new Pair{child->m_fileNameHash, parent->m_fileNameHash, cd->m_bones.m_count, pd->m_bones.m_count,
                                  BuildRemap(reinterpret_cast<const M2CompBone*>(cd->m_bones.m_offset), cd->m_bones.m_count,
                                             reinterpret_cast<const M2CompBone*>(pd->m_bones.m_offset), pd->m_bones.m_count)};
            g_pairs[count].store(pair, std::memory_order_release);
            g_pairCount.store(count + 1, std::memory_order_release);
            const Remap& r = pair->remap;
            wxl::Log::Info("skinned models: {} follows {}: its {} bones are the character's of the same name ({} by their name, {} by "
                           "their name and nearest pivot, {} by their nearest named ancestor, {} of none: the character's own matrix); "
                           "the character has {} bones (RetailSkinnedModels)", child->m_fileName, parent->m_fileName,
                           cd->m_bones.m_count, r.byName, r.byPivot, r.byParent, r.none, pd->m_bones.m_count);
            return pair;
        }

        /// The child of `parent` attached under a link id, null when none.
        CM2Model* ChildAt(const CM2Model* parent, uint32_t id)
        {
            for (CM2Model* child = parent->m_attachList; child; child = child->m_attachNext)
                if (child->m_attachmentId == id)
                    return child;
            return nullptr;
        }
    }

    void Configure(bool on) { g_on = on; }
    bool On() { return g_on; }

    void Apply(CM2Model* parent, const Look& look)
    {
        if (!g_on || !parent || !parent->m_scene)
            return;

        // The look's collection files, each with the geosets of it the choices show.
        struct File
        {
            uint32_t fileDataId = 0;
            std::vector<uint16_t> geosets;
        };
        std::vector<File> files;
        uint32_t tooMany = 0;
        for (const WXL_AttachedModel& attached : look.attached)
        {
            // A geoset value of 0 is its group's "none" (an elf's default blindfold names 2500, which no collection
            // file holds): nothing to draw, and no model made for it.
            if (!attached.fileDataId || attached.geoset % 100 == 0)
                continue;
            auto it = std::find_if(files.begin(), files.end(), [&](const File& f) { return f.fileDataId == attached.fileDataId; });
            if (it == files.end())
            {
                if (files.size() >= kMaxLinks)
                {
                    ++tooMany;
                    continue;
                }
                files.push_back({attached.fileDataId, {}});
                it = files.end() - 1;
            }
            it->geosets.push_back(static_cast<uint16_t>(attached.geoset));
            // The character's own geosets of a group a skinned model covers (not confirmed against retail).
            if (const uint32_t group = attached.geoset / 100)
                stock::SetGeometryVisible(parent, nullptr, group * 100 + 1, group * 100 + 99, 0);
        }

        for (uint32_t slot = 0; slot < kMaxLinks; ++slot)
        {
            const uint32_t id = kLinkBase + slot;
            CM2Model* child = ChildAt(parent, id);
            if (slot >= files.size())
            {
                if (child)
                    stock::DetachAllChildrenById(parent, nullptr, id), ++g_detached;
                continue;
            }
            const File& file = files[slot];
            char name[bind::kNameSize];
            const bool named = bind::NameOf(file.fileDataId, "m2", name);
            if (child && (!named || !child->m_shared || Stem(child->m_shared->m_fileName) != Stem(name)))
            {
                stock::DetachAllChildrenById(parent, nullptr, id);
                ++g_detached;
                child = nullptr;
            }
            const bool kept = child != nullptr;
            // One the client copied with its character (CM2Model::Initialize, Wow.exe 0x00834810: a duplicated model's
            // children are duplicated and attached by their id, attachToRoot 0) is kept at the root too: without the
            // bit the copy is detached once its character has loaded (CM2Model::InitializeLoaded: no attachment of
            // that id).
            if (child)
                child->m_fFlags |= kAtRoot;
            if (!child && named)
            {
                child = stock::CreateModel(parent->m_scene, nullptr, name, 0);
                if (child)
                {
                    // At the character's root: no attachment of the character is asked (attachToRoot), the parent holds it.
                    stock::AttachToParent(child, nullptr, parent, id, nullptr, 1);
                    stock::Release(child, nullptr);
                    child = ChildAt(parent, id);
                }
            }

            static std::mutex lock;
            static std::set<std::tuple<uint32_t, uint32_t, uint64_t>> told; // ChrModel, file, its geosets
            uint64_t key = 0;
            for (uint16_t g : file.geosets)
                key = key * 0x100000001B3ull ^ g;
            bool tell;
            {
                std::lock_guard<std::mutex> guard(lock);
                tell = told.size() < 512 && told.insert({look.chrModel, file.fileDataId, key}).second;
            }
            if (!child)
            {
                if (tell)
                    wxl::Log::Warn("characters: ChrModel {} skinned model file {} {}: not drawn", look.chrModel, file.fileDataId,
                                   named ? "could not be made (CM2Scene::CreateModel)" : "is named by no pack (wxl.fdid)");
                continue;
            }
            ++(kept ? g_kept : g_attached);

            // Its geosets: none but the look's; its texture slots as the character's.
            stock::SetGeometryVisible(child, nullptr, 0, 0xFFFF, 0);
            std::string shown;
            for (uint16_t g : file.geosets)
            {
                stock::SetGeometryVisible(child, nullptr, g, g, 1);
                shown += (shown.empty() ? "" : " ") + std::to_string(g);
            }
            BindLookTextures(child, look);
            if (tell)
                wxl::Log::Info("characters: ChrModel {} skinned model {} attached to {} at its root (link {:#x}): geosets shown {}; the "
                               "character's own geosets of those groups hidden (RetailSkinnedModels)", look.chrModel, name,
                               parent->m_shared ? parent->m_shared->m_fileName : "?", id, shown.c_str());
        }
        if (tooMany)
        {
            static std::atomic<bool> told{false};
            if (!told.exchange(true))
                wxl::Log::Warn("characters: ChrModel {} names more than {} collection files: {} skinned model(s) not drawn", look.chrModel,
                               kMaxLinks, tooMany);
        }
    }

    void Follow(CM2Model* child, CM2Model* parent)
    {
        const bool item = IsItemLink(child->m_attachmentId); // a collection or a 3D cloak
        if ((!g_on && !item) || !child->m_boneMatrices || !(parent->m_fFlags & kLoaded) || !parent->m_boneMatrices || !child->m_shared ||
            !parent->m_shared || !child->m_shared->m_data || !parent->m_shared->m_data)
            return;
        LARGE_INTEGER start, end;
        QueryPerformanceCounter(&start);
        const Pair* pair = PairOf(child->m_shared, parent->m_shared);
        if (!pair)
            return;
        const uint32_t count = child->m_shared->m_data->m_bones.m_count;
        // The character's own matrix (its world transform in the view), and each bone the character's of this frame.
        child->m_matrixF4 = parent->m_matrixF4;
        CopyBones(child->m_boneMatrices, count, parent->m_boneMatrices, parent->m_shared->m_data->m_bones.m_count, parent->m_matrixF4,
                  pair->remap);
        QueryPerformanceCounter(&end);
        const bool cape = child->m_attachmentId == kCapeLink;
        (cape ? g_capeFollowed : item ? g_itemFollowed : g_followed).fetch_add(1, std::memory_order_relaxed);
        (cape ? g_capeBones : item ? g_itemBones : g_bones).fetch_add(count, std::memory_order_relaxed);
        (cape ? g_capeTicks : item ? g_itemTicks : g_ticks).fetch_add(static_cast<uint64_t>(end.QuadPart - start.QuadPart), std::memory_order_relaxed);
    }

    void Frame()
    {
        ++g_frames;
        const uint64_t now = GetTickCount64();
        if (!g_since)
            g_since = now;
        if (now - g_since < 60000)
            return;
        const uint64_t followed = g_followed.exchange(0, std::memory_order_relaxed);
        const uint64_t bones = g_bones.exchange(0, std::memory_order_relaxed);
        const uint64_t ticks = g_ticks.exchange(0, std::memory_order_relaxed);
        const uint64_t itemFollowed = g_itemFollowed.exchange(0, std::memory_order_relaxed);
        const uint64_t itemBones = g_itemBones.exchange(0, std::memory_order_relaxed);
        const uint64_t itemTicks = g_itemTicks.exchange(0, std::memory_order_relaxed);
        LARGE_INTEGER rate;
        QueryPerformanceFrequency(&rate);
        const double frames = g_frames ? double(g_frames) : 1.0;
        // Measured: the matrices copied (and the pair looked up) per frame, summed over the animation's threads.
        if (itemFollowed)
            wxl::Log::Info("items: collection models, a minute: {:.1f} animated a frame, {:.0f} bone matrices copied a frame from "
                           "their characters, {:.2f} us a frame over the animation's threads, {:.2f} us each (RetailItems)",
                           double(itemFollowed) / frames, double(itemBones) / frames, double(itemTicks) * 1e6 / double(rate.QuadPart) / frames,
                           double(itemTicks) * 1e6 / double(rate.QuadPart) / double(itemFollowed));
        const uint64_t capeFollowed = g_capeFollowed.exchange(0, std::memory_order_relaxed);
        const uint64_t capeBones = g_capeBones.exchange(0, std::memory_order_relaxed);
        const uint64_t capeTicks = g_capeTicks.exchange(0, std::memory_order_relaxed);
        uint32_t capesAtBack = 0, capesFollowing = 0;
        items::collections::TakeCapeCounts(capesAtBack, capesFollowing);
        const uint32_t capeAnims = items::collections::TakeAnimChanges();
        if (capeFollowed || capesAtBack || capesFollowing || capeAnims)
            wxl::Log::Info("items: 3D cloaks, a minute: {} attached at the back attachment, {} attached following their character; "
                           "following: {:.1f} animated a frame, {:.0f} bone matrices copied a frame, {:.2f} us a frame over the "
                           "animation's threads, {:.2f} us each (those at the back cost the client's own attachment animation, not "
                           "timed here); {} sequence(s) asked by the cloaks of a skeleton of their own (RetailCapesAnimations) "
                           "(RetailItems)",
                           capesAtBack, capesFollowing, double(capeFollowed) / frames, double(capeBones) / frames,
                           double(capeTicks) * 1e6 / double(rate.QuadPart) / frames,
                           capeFollowed ? double(capeTicks) * 1e6 / double(rate.QuadPart) / double(capeFollowed) : 0.0, capeAnims);
        uint32_t emptiedSlots = 0, emptiedModels = 0;
        items::buckles::TakeEmptiedCounts(emptiedSlots, emptiedModels);
        if (emptiedSlots)
            wxl::Log::Info("items: slots emptied, a minute: {} item slot(s) emptied by RemoveItemBySlot or RemoveItemByType (an item taken "
                           "off in the world, the cloak hidden), {} retail model(s) taken off with them (collection, buckle, 3D cloak) "
                           "(RetailItemsEmptiedSlots)",
                           emptiedSlots, emptiedModels);
        if (g_on && (followed || g_attached || g_kept || g_detached))
        {
            wxl::Log::Info("skinned models: a minute: {} attached, {} kept at a new look, {} detached; {:.1f} animated a frame, {:.0f} "
                           "bone matrices copied a frame from their characters, {:.2f} us a frame over the animation's threads "
                           "({} pair(s) of files known) (RetailSkinnedModels)", g_attached, g_kept, g_detached, double(followed) / frames,
                           double(bones) / frames, double(ticks) * 1e6 / double(rate.QuadPart) / frames,
                           g_pairCount.load(std::memory_order_relaxed));
        }
        g_frames = g_attached = g_kept = g_detached = 0;
        g_since = now;
    }
}
