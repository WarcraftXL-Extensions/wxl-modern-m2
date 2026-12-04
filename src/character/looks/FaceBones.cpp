// SPDX-License-Identifier: GPL-3.0-or-later
// A retail character's face bones (character/looks/FaceBones.hpp).

#include "character/looks/FaceBones.hpp"

#include "bind/FileNames.hpp"
#include "character/looks/CharacterGeosets.hpp"
#include "character/looks/FaceBoneFile.hpp"
#include "character/looks/SkinnedModels.hpp"

#include "wxl/Log.hpp"
#include "wxl/offsets/C44Matrix.hpp"
#include "wxl/offsets/SFile.hpp"
#include "wxl/offsets/SIMD.hpp"
#include "wxl/offsets/free/S.hpp"

#include <windows.h>

#include <cctype>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

namespace wxl_modern_m2::character::face
{
    using namespace wxl_modern_m2::client;

    namespace
    {
        namespace stock
        {
            inline const auto SFile_OpenEx = reinterpret_cast<int32_t(__stdcall*)(SArchive*, const char*, uint32_t, SFileImpl**)>(::wxl::offsets::SFile::OpenEx);
            inline const auto SFileReadFile = reinterpret_cast<int32_t(__stdcall*)(SFileImpl*, void*, uint32_t, uint32_t*, void*, uint32_t)>(::wxl::offsets::SFileReadFile);
            inline const auto SFileGetFileSize = reinterpret_cast<uint32_t(__stdcall*)(SFileImpl*, uint32_t*)>(::wxl::offsets::SFileGetFileSize);
            inline const auto SFileCloseFile = reinterpret_cast<int32_t(__stdcall*)(SFileImpl*)>(::wxl::offsets::SFileCloseFile);
            inline const auto SIMD_AllocA16 = reinterpret_cast<void*(__cdecl*)(uint32_t, const char*, int32_t)>(::wxl::offsets::SIMD::AllocA16);
            inline const auto C44Matrix_op_mul_set = reinterpret_cast<C44Matrix&(__fastcall*)(C44Matrix*, void*, const C44Matrix&)>(::wxl::offsets::C44Matrix::operator_mul_assign);
        }

        /// CM2Model m_fFlags bit 1: loaded (CM2Model::InitializeLoaded done, its bones made).
        constexpr uint32_t kLoaded = 1;
        /// A pose waits this long for its model's load before it is dropped (the model then keeps its rest shape
        /// until its geosets are decided again).
        constexpr uint64_t kWaitMs = 120000;
        /// Largest bone file read (the 12.1.7 characters' are 0.4 to 3.4 KiB).
        constexpr uint32_t kMaxFileBytes = 1u << 20;

        bool g_on = true;

        std::mutex g_lock; // the files and the waiting poses
        std::unordered_map<uint32_t, std::unique_ptr<BoneSet>> g_files; // by FileDataID; null: refused, once
        struct Waiting
        {
            const void* shared = nullptr; // the model's CM2Shared when it was asked: another model at the address is not posed
            std::vector<const BoneSet*> sets;
            uint64_t since = 0;
        };
        std::unordered_map<const CM2Model*, Waiting> g_waiting;
        std::atomic<uint32_t> g_waitingCount{0};

        // The minute's counts (main thread).
        struct Minute
        {
            uint32_t models = 0, written = 0, rested = 0, skipped = 0, files = 0, waited = 0, dropped = 0, otherModel = 0;
            double readMs = 0.0;
            uint32_t frames = 0;
            uint64_t since = 0;
        } g_minute;
        double g_productNs = 0.0; // one C44Matrix product, measured once

        // RetailCopyLooks: the minute's copies (main thread).
        bool g_copies = true;
        struct Copies
        {
            uint32_t seen = 0;       // models made as a copy of another
            uint32_t posed = 0;      // given their source's pose
            uint32_t bones = 0;      // the matrices copied
            uint32_t children = 0;   // skinned models kept at a copy's root
            uint32_t unloaded = 0;   // their source not loaded: nothing to copy
        } g_copied;

        double Milliseconds(const LARGE_INTEGER& from, const LARGE_INTEGER& to)
        {
            LARGE_INTEGER rate;
            QueryPerformanceFrequency(&rate);
            return double(to.QuadPart - from.QuadPart) * 1000.0 / double(rate.QuadPart);
        }

        void* __cdecl AllocMatrix(uint32_t bytes) { return stock::SIMD_AllocA16(bytes, ".\\M2Model.cpp", 0); }

        /// A file name without its extension, lower case, its slashes one way.
        std::string Stem(const char* name)
        {
            std::string stem(name ? name : "");
            if (const size_t dot = stem.find_last_of('.'); dot != std::string::npos && stem.find_first_of("\\/", dot) == std::string::npos)
                stem.resize(dot);
            for (char& c : stem)
                c = c == '/' ? '\\' : static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            return stem;
        }

        /// Whether a model was loaded from the file a bone set names (wxl.fdid's name of it, extension aside: the
        /// client names an .mdx its .m2).
        bool SameModel(const CM2Shared* shared, uint32_t modelFileDataId)
        {
            char name[bind::kNameSize];
            return shared && modelFileDataId && bind::NameOf(modelFileDataId, "m2", name) && Stem(name) == Stem(shared->m_fileName);
        }

        /// A bone file, read and kept; null when it is absent or refused (told once).
        const BoneSet* File(uint32_t fileDataId)
        {
            if (const auto it = g_files.find(fileDataId); it != g_files.end())
                return it->second.get();
            std::unique_ptr<BoneSet>& slot = g_files[fileDataId];

            char name[bind::kNameSize];
            if (!bind::NameOf(fileDataId, "bone", name))
            {
                wxl::Log::Warn("face bones: FileDataID {} is named by no pack (wxl.fdid): the faces of that bone set keep the model's "
                               "rest shape", fileDataId);
                return nullptr;
            }
            LARGE_INTEGER start, end;
            QueryPerformanceCounter(&start);
            SFileImpl* file = nullptr;
            if (!stock::SFile_OpenEx(nullptr, name, 0, &file) || !file)
            {
                wxl::Log::Warn("face bones: {} (FileDataID {}) is not found: the faces of that bone set keep the model's rest shape",
                               name, fileDataId);
                return nullptr;
            }
            const uint32_t size = stock::SFileGetFileSize(file, nullptr);
            std::vector<uint8_t> bytes(size <= kMaxFileBytes ? size : 0);
            uint32_t got = 0;
            const bool read = !bytes.empty() && stock::SFileReadFile(file, bytes.data(), size, &got, nullptr, 0) && got == size;
            stock::SFileCloseFile(file);

            auto set = std::make_unique<BoneSet>();
            const char* problem = read ? Parse(bytes, *set) : "it could not be read whole";
            QueryPerformanceCounter(&end);
            const double ms = Milliseconds(start, end);
            g_minute.readMs += ms;
            ++g_minute.files;
            if (problem)
            {
                wxl::Log::Warn("face bones: {} (FileDataID {}, {} bytes) is refused: {}", name, fileDataId, size, problem);
                return nullptr;
            }
            set->fileDataId = fileDataId;
            wxl::Log::Info("face bones: {} read ({} bones, {} bytes, {:.2f} ms on the main thread)", name, set->bones.size(), size, ms);
            slot = std::move(set);
            return slot.get();
        }

        /// The pose written on a loaded model; its counts into the minute's.
        Posed PoseModel(CM2Model* model, const std::vector<const BoneSet*>& sets)
        {
            const M2Data* data = model->m_shared ? model->m_shared->m_data : nullptr;
            if (!data || !model->m_bones)
                return {};
            const Posed posed = PoseBones(model->m_bones, reinterpret_cast<const M2CompBone*>(data->m_bones.m_offset),
                                          data->m_bones.m_count, sets, &AllocMatrix);
            g_minute.models += posed.written != 0;
            g_minute.written += posed.written;
            g_minute.rested += posed.rested;
            g_minute.skipped += posed.skipped;
            return posed;
        }

        void TellPose(const Look& look, const CM2Model* model, const BoneSet& set, const WXL_BoneSet& named, const Posed* posed)
        {
            static std::set<std::pair<uint32_t, uint32_t>> told; // ChrModel, file
            if (told.size() >= 512 || !told.insert({look.chrModel, set.fileDataId}).second)
                return;
            char name[bind::kNameSize];
            bind::NameOf(set.fileDataId, "bone", name);
            if (posed)
                wxl::Log::Info("characters: ChrModel {} face choice {}: {} poses {} of its {} bones on {} ({} left out: not this model's, "
                               "or bones the client transforms), as their procedural transforms (RetailFaceBones)", look.chrModel, named.choiceId, name,
                               posed->written, set.bones.size(), model->m_shared->m_fileName, posed->skipped);
            else
                wxl::Log::Info("characters: ChrModel {} face choice {}: {} ({} bones) waits for {} to load (RetailFaceBones)",
                               look.chrModel, named.choiceId, name, set.bones.size(), model->m_shared->m_fileName);
        }
    }

    void Configure(bool on) { g_on = on; }
    bool On() { return g_on; }

    void Apply(CM2Model* model, const Look& look)
    {
        if (!g_on || !model || !model->m_shared)
            return;
        std::lock_guard<std::mutex> guard(g_lock);

        std::vector<const BoneSet*> sets;
        std::vector<const WXL_BoneSet*> named;
        for (const WXL_BoneSet& bones : look.boneSets)
        {
            if (!SameModel(model->m_shared, bones.modelFileDataId))
            {
                // A bone set of another model of the race (the orc's upright model beside its hunched one).
                ++g_minute.otherModel;
                static std::set<std::pair<uint32_t, uint32_t>> told;
                if (told.size() < 128 && told.insert({look.chrModel, bones.boneFileDataId}).second)
                {
                    char name[bind::kNameSize];
                    const bool known = bind::NameOf(bones.modelFileDataId, "m2", name);
                    wxl::Log::Info("characters: ChrModel {} face choice {}: its bone set (file {}) is for {} (FileDataID {}), the model "
                                   "drawn is {}: not posed", look.chrModel, bones.choiceId, bones.boneFileDataId,
                                   known ? name : "a model no pack names", bones.modelFileDataId, model->m_shared->m_fileName);
                }
                continue;
            }
            if (const BoneSet* set = File(bones.boneFileDataId))
                sets.push_back(set), named.push_back(&bones);
        }

        if (!(model->m_fFlags & kLoaded))
        {
            // Its bones do not exist yet: the pose waits for CM2Model::InitializeLoaded.
            const uint64_t now = GetTickCount64();
            for (auto it = g_waiting.begin(); it != g_waiting.end();)
                if (now - it->second.since > kWaitMs)
                    it = g_waiting.erase(it), ++g_minute.dropped;
                else
                    ++it;
            if (sets.empty())
                g_waiting.erase(model);
            else
                g_waiting[model] = {model->m_shared, sets, now};
            g_waitingCount.store(static_cast<uint32_t>(g_waiting.size()), std::memory_order_release);
            for (size_t i = 0; i < sets.size(); ++i)
                TellPose(look, model, *sets[i], *named[i], nullptr);
            return;
        }

        if (g_waiting.erase(model))
            g_waitingCount.store(static_cast<uint32_t>(g_waiting.size()), std::memory_order_release);
        const Posed posed = PoseModel(model, sets);
        for (size_t i = 0; i < sets.size(); ++i)
            TellPose(look, model, *sets[i], *named[i], &posed);
    }

    void ConfigureCopies(bool on) { g_copies = on; }
    bool CopiesOn() { return g_copies; }

    void Copied(CM2Model* copy, const CM2Model* source)
    {
        if (!copy || !source)
            return;
        ++g_copied.seen;
        if (!g_copies || !g_on)
            return;
        // The same file's bones on both (a copy shares its source's CM2Shared).
        if (!(source->m_fFlags & kLoaded) || !source->m_bones || !copy->m_bones || source->m_shared != copy->m_shared ||
            !copy->m_shared || !copy->m_shared->m_data)
        {
            ++g_copied.unloaded;
            return;
        }
        const M2Data* data = copy->m_shared->m_data;
        const uint32_t bones = CopyPose(copy->m_bones, source->m_bones, reinterpret_cast<const M2CompBone*>(data->m_bones.m_offset),
                                        data->m_bones.m_count, &AllocMatrix);
        g_copied.posed += bones != 0;
        g_copied.bones += bones;
        if (bones)
        {
            static bool told = false;
            if (!told)
            {
                told = true;
                wxl::Log::Info("character copies: a copy of {} (CM2Model::Initialize with a source: a portrait, the character frame, "
                               "dress-up) given the {} bone matrices of its source's pose; the client copies its geosets and textures "
                               "(RetailCopyLooks)", copy->m_shared->m_fileName, bones);
            }
        }
    }

    bool KeepCopiedChild(uint32_t attachmentId)
    {
        if (!g_copies || !(skinned::On() || skinned::IsItemLink(attachmentId)) || !skinned::IsLink(attachmentId))
            return false;
        ++g_copied.children;
        return true;
    }

    void ModelLoaded(CM2Model* model)
    {
        if (!g_waitingCount.load(std::memory_order_acquire) || !model)
            return;
        std::lock_guard<std::mutex> guard(g_lock);
        const auto it = g_waiting.find(model);
        if (it == g_waiting.end())
            return;
        if (g_on && it->second.shared == model->m_shared && (model->m_fFlags & kLoaded))
        {
            PoseModel(model, it->second.sets);
            ++g_minute.waited;
        }
        g_waiting.erase(it);
        g_waitingCount.store(static_cast<uint32_t>(g_waiting.size()), std::memory_order_release);
    }

    void Forget(const void* model)
    {
        if (!g_waitingCount.load(std::memory_order_acquire) || !model)
            return;
        std::lock_guard<std::mutex> guard(g_lock);
        if (g_waiting.erase(static_cast<const CM2Model*>(model)))
            g_waitingCount.store(static_cast<uint32_t>(g_waiting.size()), std::memory_order_release);
    }

    void Frame()
    {
        if (!g_on)
            return;
        ++g_minute.frames;
        const uint64_t now = GetTickCount64();
        if (!g_minute.since)
            g_minute.since = now;
        if (now - g_minute.since < 60000)
            return;

        if (g_copied.posed || g_copied.children)
            wxl::Log::Info("character copies: a minute: {} model(s) made as a copy of another, {} given their source's bone pose ({} "
                           "matrices), {} skinned model(s) kept at a copy's root, {} of a source not loaded, {} left as the client "
                           "made them (no pose on their source) (RetailCopyLooks)", g_copied.seen, g_copied.posed, g_copied.bones,
                           g_copied.children, g_copied.unloaded, g_copied.seen - g_copied.posed - g_copied.unloaded);
        g_copied = Copies{};

        const uint64_t products = g_products.exchange(0, std::memory_order_relaxed);
        if (g_minute.models || g_minute.files || g_minute.waited || g_minute.dropped || g_minute.otherModel || products)
        {
            if (g_productNs == 0.0)
            {
                // One product of the client's C44Matrix (the function CM2Model::AnimateMT calls for a procedural bone),
                // timed over enough of them to read the clock.
                C44Matrix a{}, b{};
                a.a0 = a.b1 = a.c2 = a.d3 = 1.0f;
                b.a0 = b.b1 = b.c2 = b.d3 = 1.0f;
                b.d0 = 0.001f;
                constexpr uint32_t kProducts = 20000;
                LARGE_INTEGER start, end;
                QueryPerformanceCounter(&start);
                for (uint32_t i = 0; i < kProducts; ++i)
                    stock::C44Matrix_op_mul_set(&a, nullptr, b);
                QueryPerformanceCounter(&end);
                g_productNs = Milliseconds(start, end) * 1e6 / kProducts;
            }
            const double perFrame = g_minute.frames ? double(products) / g_minute.frames : 0.0;
            uint32_t waiting;
            {
                std::lock_guard<std::mutex> guard(g_lock);
                waiting = static_cast<uint32_t>(g_waiting.size());
            }
            wxl::Log::Info("face bones: a minute: {} pose(s) written ({} bone matrices, {} bones back at rest, {} left out), {} after "
                           "their model's load, {} still waiting, {} given up, {} bone set(s) of another model not posed; {} file(s) "
                           "read in {:.2f} ms; {:.1f} procedural bone products a frame in CM2Model::AnimateMT (the posed bones' and "
                           "the client's own), {:.0f} ns each measured: {:.2f} us a frame over the animation's threads (RetailFaceBones)",
                           g_minute.models, g_minute.written, g_minute.rested, g_minute.skipped, g_minute.waited, waiting,
                           g_minute.dropped, g_minute.otherModel, g_minute.files, g_minute.readMs, perFrame, g_productNs,
                           perFrame * g_productNs / 1000.0);
        }
        g_minute = Minute{};
        g_minute.since = now;
    }
}
