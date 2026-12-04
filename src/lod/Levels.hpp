// SPDX-License-Identifier: GPL-3.0-or-later
// A newer shared model's distance skins: named by SFID past its skin profiles (format/Lod.hpp), read through the
// client's async file path when a model first wants one, held to the profile it stands in for, and drawn by the
// client's own fills and draw with the level's arrays and buffers put in the shared model's fields for that draw.
//
// The client never reads them: CM2Shared::Initialize picks one skin profile for the device's bone budget
// (GetSkinProfileIndex against s_skinProfileBoneCounts, Wow.exe 0x0083CC80) and every model of the shared model draws
// it, near or far.

#pragma once

#include "format/Lod.hpp"
#include "client/Types.hpp"

#include <cstdint>

namespace wxl_modern_m2::lod
{
    /// One distance skin of a shared model.
    struct Level
    {
        enum class State : uint8_t
        {
            Idle,     ///< not asked yet
            Reading,  ///< its file in the client's async queue
            Read,     ///< read, not looked at yet
            Ready,    ///< held to the profile and drawable
            Refused,  ///< absent, unreadable or not the profile's (logged once a model)
        };
        State state = State::Idle;
        uint32_t fileId = 0;
        client::CAsyncObject* read = nullptr;
        uint8_t* buffer = nullptr;               ///< the file (SIMD_AllocA16), its arrays made pointers once ready
        uint32_t size = 0;
        client::M2SkinSection* sections = nullptr;  ///< the copy the draw reads (the client's index fill rewrites its starts)
        client::CGxPool* indexPool = nullptr;
        client::CGxBuf* indexBuf = nullptr;
        client::CGxPool* vertexPool = nullptr;
        client::CGxBuf* vertexBuf = nullptr;
        uint32_t triangles = 0;
        /// The copies of the level one buffer holds for instanced draws (CM2Shared::m_instances, grown by the client's
        /// AllocInstances), and how many it may hold (CM2Shared::InitializeSkinProfile's rule on the level's skin).
        uint32_t instances = 1, maxInstances = 1;
        float idle = 0.0f;                       ///< seconds since a model drew it

        client::M2SkinProfile* Skin() const { return reinterpret_cast<client::M2SkinProfile*>(buffer); }
    };

    struct LevelCounters
    {
        uint64_t sharedWithLevels = 0, reads = 0, readsFailed = 0, ready = 0, buffersFreed = 0;
        uint64_t opensPutOff = 0;   ///< asks for a file left to a later frame by LodOpenBudget
        uint64_t refused[8] = {};   ///< by format::lod::Mismatch, Unreadable also counting absent files
        uint64_t residentBytes = 0;
    };
    const LevelCounters& Counters();
}

namespace wxl_modern_m2::bind
{
    /// A newer shared model's levels (ModelSide::lod).
    struct LodLevels
    {
        client::CM2Shared* shared = nullptr;
        uint32_t count = 1;                     ///< the levels, the base included (1: none)
        bool hasData = false;                   ///< LDV1 read
        wxl_modern_m2::format::lod::LodData data;
        float scale = 1.0f;                     ///< format::lod::FileScale
        uint32_t ready = 1;                     ///< bit L: level L can be drawn (the base always)
        uint32_t baseSections = 0, baseBatches = 0, baseTriangles = 0;
        bool told = false;                      ///< a refusal logged
        wxl_modern_m2::lod::Level level[wxl_modern_m2::format::lod::kMaxLevels];
    };
}

namespace wxl_modern_m2::lod
{
    /// The levels of a newer shared model, made at the first ask (count 1: it has none, or they cannot be drawn: a model
    /// past the client's 16-bit draw, the client skinning on the CPU). Null for the client's own models and while LOD is
    /// off.
    bind::LodLevels* LevelsOf(client::CM2Shared* shared);

    /// Asks level `level` (its file read in the background) and readies the levels read since; the ready mask.
    uint32_t Want(bind::LodLevels& levels, uint32_t level);

    /// The level put in the shared model's skin, index and vertex fields for the guard's life (the client's fills
    /// make its buffers at the first draw), the base's back after, the buffers the fills made kept with the level.
    class Bound
    {
    public:
        Bound(client::CM2Shared* shared, Level& level);
        ~Bound();
        Bound(const Bound&) = delete;
        Bound& operator=(const Bound&) = delete;

    private:
        client::CM2Shared* m_shared;
        Level& m_level;
        client::M2SkinProfile* m_skin;
        client::M2SkinSection* m_sections;
        client::CGxPool* m_indexPool;
        client::CGxBuf* m_indexBuf;
        client::CGxPool* m_vertexPool;
        client::CGxBuf* m_vertexBuf;
        uint32_t m_instances, m_maxInstances;
    };

    /// The level of a shared model a draw tagged with it reads, or null when it is not ready.
    Level* ReadyLevel(client::CM2Shared* shared, uint32_t level);

    /// The shared model goes: its levels' reads cancelled, their buffers and files freed.
    void ReleaseShared(client::CM2Shared* shared);

    /// A frame passed: levels no model drew for 30 seconds give their device buffers back (refilled at the next draw).
    void TickLevels(float seconds);

    /// Shared models with levels alive.
    uint32_t LiveLevels();
}
