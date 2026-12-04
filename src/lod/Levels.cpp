// SPDX-License-Identifier: GPL-3.0-or-later
// A shared model's distance skins: named, read in the background, held to the profile, bound for their draws, freed.

#include "lod/Levels.hpp"

#include "bind/FileNames.hpp"
#include "bind/Influences.hpp"
#include "bind/ModelSide.hpp"
#include "bind/WideSkins.hpp"
#include "lod/Config.hpp"
#include "native/Newer.hpp"
#include "render/SceneStats.hpp"

#include "wxl/Log.hpp"
#include "wxl/offsets/AsyncFile.hpp"
#include "wxl/offsets/CM2Shared.hpp"
#include "wxl/offsets/SFile.hpp"
#include "wxl/offsets/SIMD.hpp"
#include "wxl/offsets/free/A.hpp"
#include "wxl/offsets/free/S.hpp"

#include <intrin.h>

#include <cstring>
#include <unordered_set>

namespace wxl_modern_m2::lod
{
    using namespace wxl_modern_m2::gen;

    namespace
    {
        namespace off = ::wxl::offsets;
        namespace stock
        {
            inline const auto SFile_OpenEx = reinterpret_cast<int32_t(__stdcall*)(SArchive*, const char*, uint32_t, SFileImpl**)>(off::SFile::OpenEx);
            inline const auto SFileGetFileSize = reinterpret_cast<uint32_t(__stdcall*)(SFileImpl*, uint32_t*)>(off::SFileGetFileSize);
            inline const auto SFileCloseFile = reinterpret_cast<int32_t(__stdcall*)(SFileImpl*)>(off::SFileCloseFile);
            inline const auto SIMD_AllocA16 = reinterpret_cast<void*(__cdecl*)(uint32_t, const char*, int32_t)>(off::SIMD::AllocA16);
            inline const auto SIMD_FreeA16 = reinterpret_cast<void(__cdecl*)(void*)>(off::SIMD::FreeA16);
            inline const auto AsyncFileReadAllocObject = reinterpret_cast<CAsyncObject*(__cdecl*)()>(off::AsyncFileReadAllocObject);
            inline const auto AsyncFileReadObject = reinterpret_cast<void(__cdecl*)(CAsyncObject*, int32_t)>(off::AsyncFileReadObject);
            inline const auto AsyncFileReadDestroyObject = reinterpret_cast<void(__cdecl*)(CAsyncObject*)>(off::AsyncFileReadDestroyObject);
            inline const auto AsyncFile_Cancel = reinterpret_cast<int32_t(__cdecl*)(CAsyncObject*, void*)>(off::AsyncFile::Cancel);
            inline const auto CM2Shared_DestroyBuffers = reinterpret_cast<void(__fastcall*)(CM2Shared*, void*)>(off::CM2Shared::DestroyBuffers);
        }

        constexpr float kFreeBuffersSeconds = 30.0f;

        std::unordered_set<bind::LodLevels*> g_all;
        LevelCounters g_counters;

        // LodOpenBudget: the frame's opens so far, in the processor's ticks.
        uint64_t g_frameOpenTicks = 0;
        uint32_t g_frameOpens = 0;

        /// Whether the frame may open another file: its first always, the others while the budget lasts.
        bool MayOpen()
        {
            const float budget = Current().openBudgetMs;
            if (budget <= 0.0f || !g_frameOpens)
                return true;
            const double usPerTick = render::scenestats::UsPerTick();
            return !usPerTick || static_cast<double>(g_frameOpenTicks) * usPerTick < static_cast<double>(budget) * 1000.0;
        }

        template <class T>
        T* Ptr(uint32_t offset) { return reinterpret_cast<T*>(static_cast<uintptr_t>(offset)); }

        // The client's async read calls these on the main thread (AsyncFileReadPollHandler) with the level as argument.
        void __cdecl OnRead(void* arg)
        {
            auto* level = static_cast<Level*>(arg);
            stock::AsyncFileReadDestroyObject(level->read);
            level->read = nullptr;
            level->state = Level::State::Read;
        }

        void __cdecl OnFailed(void* arg)
        {
            auto* level = static_cast<Level*>(arg);
            stock::AsyncFileReadDestroyObject(level->read);
            level->read = nullptr;
            stock::SIMD_FreeA16(level->buffer);
            level->buffer = nullptr;
            level->state = Level::State::Refused;
            ++g_counters.readsFailed;
        }

        /// A read cancelled while the file layer had it in hand: the call the client makes when it is done (its argument
        /// the object, AsyncFileReadCancel).
        void __cdecl FreeCancelled(void* arg)
        {
            auto* object = static_cast<CAsyncObject*>(arg);
            stock::SIMD_FreeA16(object->m_buffer);
            stock::AsyncFileReadDestroyObject(object);
        }

        void Refuse(bind::LodLevels& levels, uint32_t index, format::lod::Mismatch why, const char* detail = nullptr)
        {
            Level& level = levels.level[index];
            level.state = Level::State::Refused;
            ++g_counters.refused[static_cast<uint32_t>(why)];
            if (level.buffer) {
                stock::SIMD_FreeA16(level.buffer);
                level.buffer = nullptr;
            }
            if (!levels.told) {
                levels.told = true;
                wxl::Log::Info("models: {}: distance skin {} (FileDataID {}) not drawn: {}", levels.shared->m_fileName, index, level.fileId,
                               detail ? detail : format::lod::MismatchText(why));
            }
        }

        void StartRead(bind::LodLevels& levels, uint32_t index)
        {
            Level& level = levels.level[index];
            char name[bind::kNameSize];
            if (!level.fileId)
                return Refuse(levels, index, format::lod::Mismatch::Unreadable, "SFID names no file for it");
            bind::NameOf(level.fileId, "skin", name);
            SFileImpl* file = nullptr;
            if (!stock::SFile_OpenEx(nullptr, name, (levels.shared->m_flags & 4) >> 2, &file) || !file)
                return Refuse(levels, index, format::lod::Mismatch::Unreadable, "its file is not in the archives");
            const uint32_t size = stock::SFileGetFileSize(file, nullptr);
            level.buffer = static_cast<uint8_t*>(stock::SIMD_AllocA16(size ? size : 1, "wxl-modern-m2 lod", 0));
            CAsyncObject* object = level.buffer ? stock::AsyncFileReadAllocObject() : nullptr;
            if (!object) {
                stock::SFileCloseFile(file);
                return Refuse(levels, index, format::lod::Mismatch::Unreadable, "no memory for its read");
            }
            level.size = size;
            level.read = object;
            object->m_file = file;
            object->m_buffer = level.buffer;
            object->m_size = size;
            object->m_userArg = &level;
            object->m_userPostloadCallback = reinterpret_cast<void*>(&OnRead);
            object->m_userPostUnloadCallback = reinterpret_cast<void*>(&OnFailed);
            object->m_isRead = 0;
            object->m_isProcessed = 0;
            object->m_priority = 125;   // the client's skin profiles' (CM2Shared::LoadSkinProfile)
            level.state = Level::State::Reading;
            ++g_counters.reads;
            stock::AsyncFileReadObject(object, 1);
        }

        /// A level read: held to the profile, its arrays made pointers, its sections' influences filled, its draw copy made.
        void Prepare(bind::LodLevels& levels, uint32_t index, const bind::ModelSide& side)
        {
            Level& level = levels.level[index];
            CM2Shared* shared = levels.shared;
            const std::span<const uint8_t> file(level.buffer, level.size);
            format::lod::SkinArrays arrays;
            if (!format::lod::ReadSkin(file, arrays))
                return Refuse(levels, index, format::lod::Mismatch::Unreadable);
            // The profile's records as its file gave them: a skin split to the palette keeps its own first, its parts after.
            const M2SkinProfile& base = *shared->m_skinData;
            const bool split = side.split != nullptr;
            if (base.m_skinSections.m_count < arrays.sections || (!split && base.m_skinSections.m_count != arrays.sections))
                return Refuse(levels, index, format::lod::Mismatch::Sections);
            if (base.m_batches.m_count < arrays.batches || (!split && base.m_batches.m_count != arrays.batches))
                return Refuse(levels, index, format::lod::Mismatch::Batches);
            const format::lod::Records profile{Ptr<const uint8_t>(base.m_skinSections.m_offset), arrays.sections,
                                               Ptr<const uint8_t>(base.m_batches.m_offset), arrays.batches,
                                               base.m_vertices.m_count, base.m_indices.m_count, base.m_bones.m_count};
            const format::lod::Records mine{level.buffer + arrays.sectionsAt, arrays.sections, level.buffer + arrays.batchesAt, arrays.batches,
                                            arrays.vertices, arrays.indices, arrays.bones, level.buffer + arrays.verticesAt,
                                            arrays.vertexOffset, shared->m_data->m_vertices.m_count};
            if (const format::lod::Mismatch why = format::lod::MatchRecords(profile, mine, side.bones); why != format::lod::Mismatch::None)
                return Refuse(levels, index, why);

            M2SkinProfile& skin = *level.Skin();
            auto at = [&](uint32_t offset) { return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(level.buffer + offset)); };
            skin.m_vertices.m_offset = at(arrays.verticesAt);
            skin.m_indices.m_offset = at(arrays.indicesAt);
            skin.m_bones.m_offset = at(arrays.bonesAt);
            skin.m_skinSections.m_offset = at(arrays.sectionsAt);
            skin.m_batches.m_offset = at(arrays.batchesAt);
            // The level's vertices follow the levels before it in the model's array (format/Lod.hpp, vertexOffset): its lookup
            // made the model's own indices, as the client's fills read a profile's (held inside the model and 16 bits above).
            auto* lookup = Ptr<uint16_t>(skin.m_vertices.m_offset);
            for (uint32_t j = 0; j < arrays.vertices; ++j)
                lookup[j] = static_cast<uint16_t>(lookup[j] + arrays.vertexOffset);
            skin.m_boneCountMax = 0;
            bind::FillInfluences(*shared->m_data, skin);
            level.sections = new M2SkinSection[arrays.sections ? arrays.sections : 1];
            std::memcpy(level.sections, Ptr<M2SkinSection>(skin.m_skinSections.m_offset), sizeof(M2SkinSection) * arrays.sections);
            level.triangles = arrays.indices / 3;
            // As CM2Shared::InitializeSkinProfile sizes a profile's instancing (Wow.exe 0x00837A40): the copies its 16-bit
            // indices hold, and the device's bone budget over each section's bones.
            level.maxInstances = format::lod::MaxInstances(arrays.indices, level.buffer + arrays.sectionsAt, arrays.sections, side.bones);
            level.instances = 1;
            level.state = Level::State::Ready;
            levels.ready |= 1u << index;
            ++g_counters.ready;
            g_counters.residentBytes += level.size + sizeof(M2SkinSection) * arrays.sections;
        }

        /// The level's device buffers given back through the client's own (its fields put in the shared model's for the call).
        void DestroyBuffers(CM2Shared* shared, Level& level)
        {
            if (!level.indexPool && !level.indexBuf && !level.vertexPool && !level.vertexBuf)
                return;
            CGxPool* const indexPool = shared->m_indexPool;
            CGxBuf* const indexBuf = shared->m_indexBuf;
            CGxPool* const vertexPool = shared->m_vertexPool;
            CGxBuf* const vertexBuf = shared->m_vertexBuf;
            shared->m_indexPool = level.indexPool, shared->m_indexBuf = level.indexBuf;
            shared->m_vertexPool = level.vertexPool, shared->m_vertexBuf = level.vertexBuf;
            stock::CM2Shared_DestroyBuffers(shared, nullptr);
            shared->m_indexPool = indexPool, shared->m_indexBuf = indexBuf;
            shared->m_vertexPool = vertexPool, shared->m_vertexBuf = vertexBuf;
            level.indexPool = nullptr, level.indexBuf = nullptr, level.vertexPool = nullptr, level.vertexBuf = nullptr;
            ++g_counters.buffersFreed;
        }
    }

    const LevelCounters& Counters() { return g_counters; }

    bind::LodLevels* LevelsOf(CM2Shared* shared)
    {
        if (!Current().enabled || !shared)
            return nullptr;
        bind::ModelSide* side = bind::FindModel(shared);
        if (!side)
            return nullptr;
        if (side->lod)
            return side->lod;
        auto* levels = new bind::LodLevels;
        levels->shared = shared;
        side->lod = levels;
        g_all.insert(levels);
        const M2SkinProfile* base = shared->m_skinData;
        // Drawn by the client's 16-bit draw and its skinning on the device, or not at all (the CPU path rewrites the model's
        // vertices into the profile's order: CM2Shared::InitializeSkinProfile without cache flag 8).
        if (!base || !shared->m_skinSections || !(shared->m_cache->m_flags & 8) || base->m_vertices.m_count > 0xFFFF ||
            base->m_indices.m_count > 0xFFFF)
            return levels;
        const std::span<const uint8_t> sfid = native::ChunkOf(*side, "SFID");
        const std::span<const uint8_t> ldv1 = native::ChunkOf(*side, "LDV1");
        levels->hasData = format::lod::ReadLodData(ldv1, levels->data);
        levels->scale = levels->hasData ? format::lod::FileScale(levels->data) : 1.0f;
        const uint32_t views = shared->m_data->m_numSkinProfiles;
        levels->count = format::lod::LevelCount(levels->hasData ? &levels->data : nullptr, static_cast<uint32_t>(sfid.size() / 4), views);
        for (uint32_t l = 1; l < levels->count; ++l)
            levels->level[l].fileId = native::IdAt(sfid, format::lod::SkinIndex(views, l));
        levels->baseSections = base->m_skinSections.m_count;
        levels->baseBatches = base->m_batches.m_count;
        levels->baseTriangles = base->m_indices.m_count / 3;
        g_counters.sharedWithLevels += levels->count > 1;
        return levels;
    }

    uint32_t Want(bind::LodLevels& levels, uint32_t level)
    {
        if (level >= levels.count)
            level = levels.count - 1;
        if (level && levels.level[level].state == Level::State::Idle) {
            if (MayOpen()) {
                const uint64_t t0 = __rdtsc();
                StartRead(levels, level);
                g_frameOpenTicks += __rdtsc() - t0;
                ++g_frameOpens;
                render::scenestats::NoteSkin(false, t0);
            } else {
                ++g_counters.opensPutOff;
                render::scenestats::NotePutOff();
            }
        }
        bool read = false;
        for (uint32_t l = 1; l < levels.count; ++l)
            read |= levels.level[l].state == Level::State::Read;
        if (read)
            if (const bind::ModelSide* side = bind::FindModel(levels.shared))
                for (uint32_t l = 1; l < levels.count; ++l)
                    if (levels.level[l].state == Level::State::Read) {
                        const uint64_t t0 = render::scenestats::Tick();
                        Prepare(levels, l, *side);
                        render::scenestats::NoteSkin(true, t0);
                    }
        return levels.ready;
    }

    Level* ReadyLevel(CM2Shared* shared, uint32_t level)
    {
        const bind::ModelSide* side = bind::FindModel(shared);
        if (!side || !side->lod || level >= side->lod->count)
            return nullptr;
        Level& l = side->lod->level[level];
        return l.state == Level::State::Ready ? &l : nullptr;
    }

    Bound::Bound(CM2Shared* shared, Level& level)
        : m_shared(shared), m_level(level), m_skin(shared->m_skinData), m_sections(shared->m_skinSections),
          m_indexPool(shared->m_indexPool), m_indexBuf(shared->m_indexBuf), m_vertexPool(shared->m_vertexPool),
          m_vertexBuf(shared->m_vertexBuf), m_instances(shared->m_instances), m_maxInstances(shared->m_maxInstances)
    {
        level.idle = 0.0f;
        shared->m_skinData = level.Skin();
        shared->m_skinSections = level.sections;
        shared->m_indexPool = level.indexPool, shared->m_indexBuf = level.indexBuf;
        shared->m_vertexPool = level.vertexPool, shared->m_vertexBuf = level.vertexBuf;
        // Its own instancing: the client's AllocInstances grows it for a doodad draw of several models at this level.
        shared->m_instances = level.instances, shared->m_maxInstances = level.maxInstances;
    }

    Bound::~Bound()
    {
        m_level.instances = m_shared->m_instances;
        m_level.indexPool = m_shared->m_indexPool, m_level.indexBuf = m_shared->m_indexBuf;
        m_level.vertexPool = m_shared->m_vertexPool, m_level.vertexBuf = m_shared->m_vertexBuf;
        m_shared->m_skinData = m_skin;
        m_shared->m_skinSections = m_sections;
        m_shared->m_indexPool = m_indexPool, m_shared->m_indexBuf = m_indexBuf;
        m_shared->m_vertexPool = m_vertexPool, m_shared->m_vertexBuf = m_vertexBuf;
        m_shared->m_instances = m_instances, m_shared->m_maxInstances = m_maxInstances;
    }

    void ReleaseShared(CM2Shared* shared)
    {
        bind::ModelSide* side = bind::FindModel(shared);
        if (!side || !side->lod)
            return;
        bind::LodLevels* levels = side->lod;
        side->lod = nullptr;
        g_all.erase(levels);
        for (uint32_t l = 1; l < format::lod::kMaxLevels; ++l) {
            Level& level = levels->level[l];
            if (level.read) {
                // In the file layer's hands: it frees the buffer itself once done (FreeCancelled); else nothing reads it any more.
                if (stock::AsyncFile_Cancel(level.read, reinterpret_cast<void*>(&FreeCancelled)))
                    stock::SIMD_FreeA16(level.buffer);
                level.read = nullptr;
                level.buffer = nullptr;
            }
            DestroyBuffers(shared, level);
            if (level.buffer) {
                g_counters.residentBytes -= std::min<uint64_t>(g_counters.residentBytes, level.size);
                bind::ForgetWideSkin(level.Skin());   // its skin lies at the buffer's start
                stock::SIMD_FreeA16(level.buffer);
            }
            delete[] level.sections;
        }
        delete levels;
    }

    void TickLevels(float seconds)
    {
        g_frameOpenTicks = 0, g_frameOpens = 0;
        for (bind::LodLevels* levels : g_all)
            for (uint32_t l = 1; l < levels->count; ++l) {
                Level& level = levels->level[l];
                if (level.state != Level::State::Ready)
                    continue;
                level.idle += seconds;
                if (level.idle > kFreeBuffersSeconds)
                    DestroyBuffers(levels->shared, level);
            }
    }

    uint32_t LiveLevels() { return static_cast<uint32_t>(g_all.size()); }
}
