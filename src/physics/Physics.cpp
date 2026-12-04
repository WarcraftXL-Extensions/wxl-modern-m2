// SPDX-License-Identifier: GPL-3.0-or-later
// Physics in the client (physics/Physics.hpp): rigs read with their models, and the settings they follow.

#include "physics/Physics.hpp"

#include "bind/FileNames.hpp"
#include "bind/ModelSide.hpp"
#include "format/phys/Rig.hpp"
#include "bind/Newer.hpp"
#include "format/Newer.hpp"
#include "physics/PhysicsDetail.hpp"
#include "physics/PhysicsSettings.hpp"
#include "physics/Solver.hpp"

#include "wxl/Log.hpp"
#include "wxl/offsets/SFile.hpp"
#include "wxl/offsets/free/S.hpp"

#include <algorithm>
#include <atomic>
#include <memory>
#include <mutex>
#include <shared_mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace wxl_modern_m2::physics
{
    using namespace wxl_modern_m2::client;

    namespace detail
    {
        Config g_config;
        Params g_params;
        std::shared_mutex g_rigLock;
        std::unordered_map<const void*, std::unique_ptr<Rig>> g_rigs;
        std::shared_mutex g_legLock;
        std::unordered_map<const void*, std::unique_ptr<Legs>> g_legs;

        const Rig* RigOf(const void* shared)
        {
            std::shared_lock lock(g_rigLock);
            const auto it = g_rigs.find(shared);
            return it == g_rigs.end() ? nullptr : it->second.get();
        }
    }

    using namespace detail;

    namespace
    {
        namespace stock
        {
            inline const auto SFile_OpenEx = reinterpret_cast<int32_t(__stdcall*)(SArchive*, const char*, uint32_t, SFileImpl**)>(::wxl::offsets::SFile::OpenEx);
            inline const auto SFileReadFile = reinterpret_cast<int32_t(__stdcall*)(SFileImpl*, void*, uint32_t, uint32_t*, void*, uint32_t)>(::wxl::offsets::SFileReadFile);
            inline const auto SFileGetFileSize = reinterpret_cast<uint32_t(__stdcall*)(SFileImpl*, uint32_t*)>(::wxl::offsets::SFileGetFileSize);
            inline const auto SFileCloseFile = reinterpret_cast<int32_t(__stdcall*)(SFileImpl*)>(::wxl::offsets::SFileCloseFile);
        }

        std::atomic<bool> g_on{true};
        std::unordered_set<std::string> g_toldFiles; ///< files whose rig was told (once each)
        LoadCounts g_loaded; ///< under g_rigLock

        const char* ReadPhysFile(const CM2Shared* shared, uint32_t fileDataId, std::vector<uint8_t>& out)
        {
            char name[bind::kNameSize];
            bind::NameOf(fileDataId, "phys", name);
            SFileImpl* file = nullptr;
            if (!stock::SFile_OpenEx(nullptr, name, (shared->m_flags & 4) >> 2, &file) || !file)
                return "its .phys file (PFID) is not found";
            const uint32_t size = stock::SFileGetFileSize(file, nullptr);
            out.resize(size);
            uint32_t got = 0;
            const bool read = size && stock::SFileReadFile(file, out.data(), size, &got, nullptr, 0) && got == size;
            stock::SFileCloseFile(file);
            return read ? nullptr : "its .phys file could not be read whole";
        }
    }

    void Configure(const Config& c)
    {
        const bool was = g_on.load();
        g_config = c;
        g_params.stepHz = float(std::clamp(c.stepHz, 30, 960));
        g_params.gravity = c.gravity;
        g_params.damping = c.damping;
        g_params.bodyDamping = c.bodyDamping;
        g_params.restSpring = c.restSpring;
        g_params.collisions = c.collisions;
        g_params.airDensity = std::max(c.airDensity, 0.0f);
        g_params.runDrag = std::clamp(c.runDrag, 0.0f, 1.0f);
        g_on.store(c.on);
        // Told at start and at each change (the settings are followed live: the log says what was seen when).
        static Config told{};
        static bool once = false;
        if (!once || was != c.on || told.stepHz != c.stepHz || told.gravity != c.gravity || told.damping != c.damping ||
            told.bodyDamping != c.bodyDamping || told.restSpring != c.restSpring || told.resetDistance != c.resetDistance ||
            told.maxDistance != c.maxDistance || told.maxModels != c.maxModels || told.collisions != c.collisions || told.legRadius != c.legRadius ||
            told.airDensity != c.airDensity || told.runDrag != c.runDrag)
        {
            once = true;
            told = c;
            wxl::Log::Info("physics: model rigs (PFDC, .phys) {} (Physics; steps of 1/{} s, gravity {} yd/s2, the files' damping x{}, "
                           "added damping {}/s, springs x{}, weightless bodies {}, motors not in position mode {}, within {} yd, "
                           "{} models a frame at most; retail's values are not read); collisions {} (PhysicsCollisions: the shapes of the rig's files), the "
                           "wearer's legs {} (PhysicsLegRadius {} of a leg's length); wind {} (PhysicsAirDensity {}, "
                           "PhysicsRunDrag {}: quadratic drag on the projected area)",
                           c.on ? "simulated" : "left to their animation", g_params.stepHz, c.gravity, c.bodyDamping, c.damping,
                           c.restSpring, c.weightless ? "moved" : "on their bones", c.idleMotors ? "pulling" : "idle", c.maxDistance, c.maxModels,
                           c.collisions ? "on" : "off", c.collisions && c.legRadius > 0.0f ? "kept off" : "not kept off", c.legRadius,
                           c.airDensity > 0.0f ? "pushing the moving shapes with the wind" : "off", c.airDensity, c.runDrag);
        }
    }

    void Configure(const ModernM2PhysicsSettings& s)
    {
        Config c;
        c.on = s.Physics;
        c.stepHz = s.PhysicsStepHz;
        c.gravity = s.PhysicsGravity;
        c.damping = s.PhysicsDamping;
        c.bodyDamping = s.PhysicsBodyDamping;
        c.restSpring = s.PhysicsRestSpring;
        c.weightless = s.PhysicsWeightless;
        c.idleMotors = s.PhysicsIdleMotors;
        c.maxDistance = float(s.PhysicsDistance);
        c.maxModels = s.PhysicsMaxModels;
        c.resetDistance = s.PhysicsResetDistance;
        c.collisions = s.PhysicsCollisions;
        c.legRadius = s.PhysicsLegRadius;
        c.airDensity = s.PhysicsAirDensity;
        c.runDrag = s.PhysicsRunDrag;
        Configure(c);
    }

    bool On() { return g_on.load(std::memory_order_relaxed); }

    void Load(CM2Shared* shared, const bind::ModelSide& side)
    {
        if (!On() || !shared || !shared->m_data)
            return;
        std::span<const uint8_t> bytes = bind::ChunkOf(side, "PFDC");
        std::vector<uint8_t> file;
        uint32_t fileDataId = 0;
        const char* why = nullptr;
        if (bytes.empty())
        {
            fileDataId = bind::IdAt(bind::ChunkOf(side, "PFID"), 0);
            if (!fileDataId)
                return; // flag 0x20 without physics
            why = ReadPhysFile(shared, fileDataId, file);
            bytes = file;
        }
        format::phys::Rig rig;
        if (!why)
            why = format::phys::Read(bytes, rig);
        auto made = std::make_unique<Rig>();
        made->file = shared->m_fileName;
        if (!why)
            why = Prepare(rig, shared->m_data->m_bones.m_count, g_config.weightless, made->prepared, g_config.idleMotors);

        std::unique_lock lock(g_rigLock);
        const bool tell = g_toldFiles.insert(made->file).second && g_toldFiles.size() < 4096;
        if (why)
        {
            ++g_loaded.refused;
            if (tell)
                wxl::Log::Info("physics: {}: not simulated: {}", shared->m_fileName, why);
            return;
        }
        if (tell)
        {
            uint32_t kinds[5] = {};
            for (const Joint& j : made->prepared.joints)
                ++kinds[static_cast<int>(j.kind)];
            wxl::Log::Info("physics: {}: rig read from its {} ({} bytes, PHYS {}): {} bodies ({} moving), {} joints ({} shoulder, {} weld, "
                           "{} hinge, {} ball, {} distance; {} stood in for), {} shapes ({} on moving bodies), {} pairs kept apart ({} "
                           "crossing at rest left out)", shared->m_fileName,
                           fileDataId ? ".phys (PFID " + std::to_string(fileDataId) + ")" : std::string("PFDC chunk"), bytes.size(), rig.version,
                           made->prepared.bodies.size(), made->prepared.dynamicBodies, made->prepared.joints.size(), kinds[1], kinds[2], kinds[3],
                           kinds[0], kinds[4], made->prepared.standIns, made->prepared.shapes.size(), made->prepared.movingShapes.size(),
                           made->prepared.pairs.size(), made->prepared.restOverlaps);
        }
        ++g_loaded.read;
        g_loaded.bodies += uint32_t(made->prepared.bodies.size());
        g_loaded.moving += made->prepared.dynamicBodies;
        g_rigs[shared] = std::move(made);
    }

    LoadCounts Loaded()
    {
        std::shared_lock lock(g_rigLock);
        return g_loaded;
    }

    void Forget(const void* shared)
    {
        if (!shared)
            return;
        {
            std::unique_lock lock(g_rigLock);
            g_rigs.erase(shared);
        }
        std::unique_lock lock(g_legLock);
        g_legs.erase(shared);
    }
}
