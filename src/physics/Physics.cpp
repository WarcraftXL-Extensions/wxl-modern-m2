// SPDX-License-Identifier: GPL-3.0-or-later
// Physics in the client (physics/Physics.hpp): rigs read with their models, bodies simulated in AnimateMT.

#include "physics/Physics.hpp"

#include "bind/FileNames.hpp"
#include "bind/ModelSide.hpp"
#include "format/phys/Rig.hpp"
#include "native/Newer.hpp"
#include "physics/Solver.hpp"
#include "wind/Wind.hpp"

#include "wxl/Log.hpp"
#include "wxl/offsets/SFile.hpp"
#include "wxl/offsets/SIMD.hpp"
#include "wxl/offsets/World.hpp"
#include "wxl/offsets/free/S.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstring>
#include <memory>
#include <mutex>
#include <shared_mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace wxl_modern_m2::physics
{
    using namespace wxl_modern_m2::gen;

    namespace
    {
        namespace stock
        {
            inline const auto SFile_OpenEx = reinterpret_cast<int32_t(__stdcall*)(SArchive*, const char*, uint32_t, SFileImpl**)>(::wxl::offsets::SFile::OpenEx);
            inline const auto SFileReadFile = reinterpret_cast<int32_t(__stdcall*)(SFileImpl*, void*, uint32_t, uint32_t*, void*, uint32_t)>(::wxl::offsets::SFileReadFile);
            inline const auto SFileGetFileSize = reinterpret_cast<uint32_t(__stdcall*)(SFileImpl*, uint32_t*)>(::wxl::offsets::SFileGetFileSize);
            inline const auto SFileCloseFile = reinterpret_cast<int32_t(__stdcall*)(SFileImpl*)>(::wxl::offsets::SFileCloseFile);
        }

        Config g_config;
        std::atomic<bool> g_on{true};
        Params g_params;

        /// A shared model's rig, made bodies (kept until the shared model goes).
        struct Rig
        {
            Prepared prepared;
            std::string file;
        };

        std::shared_mutex g_rigLock;
        std::unordered_map<const void*, std::unique_ptr<Rig>> g_rigs;
        std::unordered_set<std::string> g_toldFiles; ///< files whose rig was told (once each)

        /// A model's simulation.
        struct ModelState
        {
            const void* shared = nullptr;
            const void* scene = nullptr;
            const void* parent = nullptr;
            uint32_t attachment = 0;
            const Rig* rig = nullptr;
            uint32_t lastTime = 0;
            uint32_t seen = 0;        ///< g_frame when last simulated
            double origin[3] = {};    ///< the simulation's space: the world's, from here
            State state;
            std::vector<Pose> animated;
            bool primed = false;
        };

        std::mutex g_stateLock;
        std::unordered_map<const void*, std::unique_ptr<ModelState>> g_states;
        uint32_t g_frame = 0;

        /// A wearer's legs (retail's files give no such shape; see Physics.hpp): per leg, the bones whose
        /// pivots make it, foot first, up to the bone below the one both feet hang from (the pelvis).
        struct Legs
        {
            std::vector<std::vector<uint16_t>> chains;
        };

        std::shared_mutex g_legLock;
        std::unordered_map<const void*, std::unique_ptr<Legs>> g_legs; ///< by the wearer's shared model

        // The minute's numbers.
        std::atomic<uint64_t> g_models{0}, g_bodies{0}, g_steps{0}, g_ns{0}, g_resets{0}, g_frames{0}, g_maxNs{0}, g_solverNs{0}, g_far{0}, g_over{0};
        std::atomic<uint64_t> g_contacts{0}, g_legModels{0}, g_windModels{0}, g_windMilli{0};
        std::atomic<int> g_frameModels{0}; ///< models simulated this frame (PhysicsMaxModels)
        std::chrono::steady_clock::time_point g_lastLine = std::chrono::steady_clock::now();
        LoadCounts g_loaded; ///< under g_rigLock
        std::atomic<bool> g_toldRoundTrip{false};

        /// A row-vector affine transform (C44Matrix without its last column): p' = p * m + t.
        struct Affine
        {
            float m[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
            float t[3] = {};
        };

        Affine FromMatrix(const C44Matrix& c)
        {
            Affine a;
            const float m[9] = {c.a0, c.a1, c.a2, c.b0, c.b1, c.b2, c.c0, c.c1, c.c2};
            std::memcpy(a.m, m, sizeof m);
            a.t[0] = c.d0, a.t[1] = c.d1, a.t[2] = c.d2;
            return a;
        }

        void ToMatrix(const Affine& a, C44Matrix& c)
        {
            c.a0 = a.m[0], c.a1 = a.m[1], c.a2 = a.m[2], c.a3 = 0.0f;
            c.b0 = a.m[3], c.b1 = a.m[4], c.b2 = a.m[5], c.b3 = 0.0f;
            c.c0 = a.m[6], c.c1 = a.m[7], c.c2 = a.m[8], c.c3 = 0.0f;
            c.d0 = a.t[0], c.d1 = a.t[1], c.d2 = a.t[2], c.d3 = 1.0f;
        }

        /// a then b.
        Affine Then(const Affine& a, const Affine& b)
        {
            Affine o;
            for (int r = 0; r < 3; ++r)
                for (int k = 0; k < 3; ++k)
                    o.m[r * 3 + k] = a.m[r * 3 + 0] * b.m[0 * 3 + k] + a.m[r * 3 + 1] * b.m[1 * 3 + k] + a.m[r * 3 + 2] * b.m[2 * 3 + k];
            for (int k = 0; k < 3; ++k)
                o.t[k] = a.t[0] * b.m[0 * 3 + k] + a.t[1] * b.m[1 * 3 + k] + a.t[2] * b.m[2 * 3 + k] + b.t[k];
            return o;
        }

        bool Inverse(const Affine& a, Affine& o)
        {
            const float* m = a.m;
            const float c0 = m[4] * m[8] - m[5] * m[7], c1 = m[5] * m[6] - m[3] * m[8], c2 = m[3] * m[7] - m[4] * m[6];
            const float det = m[0] * c0 + m[1] * c1 + m[2] * c2;
            if (!(std::fabs(det) > 1e-20f))
                return false;
            const float i = 1.0f / det;
            o.m[0] = c0 * i, o.m[1] = (m[2] * m[7] - m[1] * m[8]) * i, o.m[2] = (m[1] * m[5] - m[2] * m[4]) * i;
            o.m[3] = c1 * i, o.m[4] = (m[0] * m[8] - m[2] * m[6]) * i, o.m[5] = (m[2] * m[3] - m[0] * m[5]) * i;
            o.m[6] = c2 * i, o.m[7] = (m[1] * m[6] - m[0] * m[7]) * i, o.m[8] = (m[0] * m[4] - m[1] * m[3]) * i;
            for (int k = 0; k < 3; ++k)
                o.t[k] = -(a.t[0] * o.m[0 * 3 + k] + a.t[1] * o.m[1 * 3 + k] + a.t[2] * o.m[2 * 3 + k]);
            return true;
        }

        V3 Point(const float* p, const Affine& a)
        {
            return {p[0] * a.m[0] + p[1] * a.m[3] + p[2] * a.m[6] + a.t[0], p[0] * a.m[1] + p[1] * a.m[4] + p[2] * a.m[7] + a.t[1],
                    p[0] * a.m[2] + p[1] * a.m[5] + p[2] * a.m[8] + a.t[2]};
        }

        /// A body's pose from its bone's view-space matrix: the bone's world place relative to `origin`.
        Pose PoseFromView(const C44Matrix& bone, const Affine& viewInv, const double* origin, const V3& rest)
        {
            Affine w = Then(FromMatrix(bone), viewInv);
            w.t[0] = static_cast<float>(double(w.t[0]) - origin[0]);
            w.t[1] = static_cast<float>(double(w.t[1]) - origin[1]);
            w.t[2] = static_cast<float>(double(w.t[2]) - origin[2]);
            const V3 ra{w.m[0], w.m[1], w.m[2]}, rb{w.m[3], w.m[4], w.m[5]}, rc{w.m[6], w.m[7], w.m[8]};
            const float s = std::sqrt(ra.x * ra.x + ra.y * ra.y + ra.z * ra.z);
            Pose p;
            p.scale = s > 1e-6f ? s : 1.0f;
            // Row i of the row-vector matrix is the model's axis i in the world: the rotation's column i.
            p.rotation = FromAxes(ra, rb, rc);
            const float r[3] = {rest.x, rest.y, rest.z};
            p.origin = Point(r, w);
            return p;
        }

        /// The view-space matrix of a bone whose body is at `pose`: model point P to origin + s R (P - rest), then to view.
        Affine ViewFromPose(const Pose& pose, const V3& rest, const double* origin, const Affine& view)
        {
            Affine w;
            const V3 ax[3] = {Rotate(pose.rotation, {1, 0, 0}), Rotate(pose.rotation, {0, 1, 0}), Rotate(pose.rotation, {0, 0, 1})};
            for (int i = 0; i < 3; ++i)
                w.m[i * 3 + 0] = ax[i].x * pose.scale, w.m[i * 3 + 1] = ax[i].y * pose.scale, w.m[i * 3 + 2] = ax[i].z * pose.scale;
            const float r[3] = {rest.x, rest.y, rest.z};
            Affine linear = w;
            const V3 moved = Point(r, linear); // s R rest
            w.t[0] = pose.origin.x - moved.x;
            w.t[1] = pose.origin.y - moved.y;
            w.t[2] = pose.origin.z - moved.z;
            // To view: (w + origin) * V. origin * V + V.t in double (both large; their sum is the camera's distance).
            Affine out;
            for (int r2 = 0; r2 < 3; ++r2)
                for (int k = 0; k < 3; ++k)
                    out.m[r2 * 3 + k] = w.m[r2 * 3 + 0] * view.m[0 * 3 + k] + w.m[r2 * 3 + 1] * view.m[1 * 3 + k] + w.m[r2 * 3 + 2] * view.m[2 * 3 + k];
            for (int k = 0; k < 3; ++k)
            {
                const double o = origin[0] * view.m[0 * 3 + k] + origin[1] * view.m[1 * 3 + k] + origin[2] * view.m[2 * 3 + k] + view.t[k];
                out.t[k] = static_cast<float>(double(w.t[0] * view.m[0 * 3 + k] + w.t[1] * view.m[1 * 3 + k] + w.t[2] * view.m[2 * 3 + k]) + o);
            }
            return out;
        }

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

        const Rig* RigOf(const void* shared)
        {
            std::shared_lock lock(g_rigLock);
            const auto it = g_rigs.find(shared);
            return it == g_rigs.end() ? nullptr : it->second.get();
        }

        /// The legs of a model: from its foot attachments (attachments 47 LeftFoot, 48 RightFoot) up their
        /// bones to the first bone both feet hang from, keeping the bones whose pivot moved from the last kept one (a
        /// knee, a hip; the ankle bones of the foot's pivot left out). HumanMale (3.3.5): feet 20/22, knees 14/15, hips
        /// 7/8, below 3; humanmale (12.1.7): 26/25 (keys 59/60), 13/12 (58/57), 6/5 (56/55), below 2 (51).
        std::unique_ptr<Legs> FindLegs(const CM2Shared* shared)
        {
            auto legs = std::make_unique<Legs>();
            const M2Data* data = shared->m_data;
            const uint32_t count = data->m_bones.m_count;
            const auto* bones = reinterpret_cast<const M2CompBone*>(static_cast<uintptr_t>(data->m_bones.m_offset));
            const auto* attachments = reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(data->m_attachments.m_offset));
            if (!bones || !attachments)
                return legs;
            int32_t feet[2] = {-1, -1};
            for (uint32_t i = 0; i < data->m_attachments.m_count; ++i)
            {
                uint32_t id;
                uint16_t bone;
                std::memcpy(&id, attachments + 0x28 * i, 4); // M2Attachment: id, bone, unknown, position (0x28 bytes)
                std::memcpy(&bone, attachments + 0x28 * i + 4, 2);
                if ((id == 47 || id == 48) && bone < count)
                    feet[id - 47] = bone;
            }
            if (feet[0] < 0 || feet[1] < 0)
                return legs;
            auto up = [&](int32_t b) {
                std::vector<uint16_t> chain;
                for (; b >= 0 && uint32_t(b) < count && chain.size() < 64; b = bones[b].m_parentIndex)
                    chain.push_back(uint16_t(b));
                return chain;
            };
            const std::vector<uint16_t> left = up(feet[0]), right = up(feet[1]);
            for (int leg = 0; leg < 2; ++leg)
            {
                const auto& chain = leg ? right : left;
                const auto& other = leg ? left : right;
                std::vector<uint16_t> kept;
                for (const uint16_t b : chain)
                {
                    if (std::find(other.begin(), other.end(), b) != other.end())
                        break; // the pelvis
                    const auto& at = bones[b].m_pivot;
                    if (!kept.empty())
                    {
                        const auto& q = bones[kept.back()].m_pivot;
                        const float dx = at.x - q.x, dy = at.y - q.y, dz = at.z - q.z;
                        if (dx * dx + dy * dy + dz * dz < 0.05f * 0.05f)
                            continue;
                    }
                    kept.push_back(b);
                }
                if (kept.size() >= 2)
                    legs->chains.push_back(std::move(kept));
            }
            return legs;
        }

        const Legs* LegsOf(const CM2Shared* shared)
        {
            {
                std::shared_lock lock(g_legLock);
                const auto it = g_legs.find(shared);
                if (it != g_legs.end())
                    return it->second.get();
            }
            auto legs = FindLegs(shared);
            std::unique_lock lock(g_legLock);
            auto& slot = g_legs[shared];
            if (!slot)
            {
                size_t bones = 0;
                for (const auto& c : legs->chains)
                    bones += c.size();
                wxl::Log::Info("physics: {}: the wearer's legs for the rigs it carries: {} (PhysicsLegRadius)", shared->m_fileName,
                               legs->chains.size() == 2 ? std::to_string(bones) + " pivots in 2 legs, from the foot attachments 47 and 48 up to the pelvis"
                                                        : std::string("none (no foot attachments 47 and 48, or no bone between them and the pelvis)"));
                slot = std::move(legs);
            }
            return slot.get();
        }

        void Prime(ModelState& m, const CM2Model* model, const Rig* rig)
        {
            m.shared = model->m_shared;
            m.scene = model->m_scene;
            m.parent = model->m_attachParent;
            m.attachment = model->m_attachmentIndex;
            m.rig = rig;
            m.primed = false;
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
                           c.airDensity > 0.0f ? "pushing the moving shapes (wxl.wind)" : "off", c.airDensity, c.runDrag);
        }
    }

    bool On() { return g_on.load(std::memory_order_relaxed); }

    void Load(CM2Shared* shared, const bind::ModelSide& side)
    {
        if (!On() || !shared || !shared->m_data)
            return;
        std::span<const uint8_t> bytes = native::ChunkOf(side, "PFDC");
        std::vector<uint8_t> file;
        uint32_t fileDataId = 0;
        const char* why = nullptr;
        if (bytes.empty())
        {
            fileDataId = native::IdAt(native::ChunkOf(side, "PFID"), 0);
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

    void Animate(CM2Model* model)
    {
        if (!On() || !model || !model->m_shared || !model->m_scene || !model->m_boneMatrices)
            return;
        const Rig* rig = RigOf(model->m_shared);
        if (!rig)
            return;
        // Far from the camera (m_matrixF4's place is the model's from the eye, in view space): its animation's bones,
        // the simulation started again when it comes nearer (the clock's gap). PhysicsDistance.
        const C44Matrix& place = model->m_matrixF4;
        const float limit = g_config.maxDistance;
        if (limit > 0.0f && place.d0 * place.d0 + place.d1 * place.d1 + place.d2 * place.d2 > limit * limit)
        {
            g_far.fetch_add(1, std::memory_order_relaxed);
            return;
        }
        // Past the frame's budget (PhysicsMaxModels): its animation's bones this frame.
        if (g_frameModels.fetch_add(1, std::memory_order_relaxed) >= g_config.maxModels)
        {
            g_over.fetch_add(1, std::memory_order_relaxed);
            return;
        }
        const auto started = std::chrono::steady_clock::now();
        const Prepared& p = rig->prepared;
        const uint32_t boneCount = model->m_shared->m_data->m_bones.m_count;
        for (const Body& b : p.bodies)
            if (b.bone >= boneCount)
                return;

        ModelState* m;
        {
            std::lock_guard lock(g_stateLock);
            auto& slot = g_states[model];
            if (!slot)
                slot = std::make_unique<ModelState>();
            m = slot.get();
            m->seen = g_frame;
        }

        CM2Scene* scene = model->m_scene;
        const Affine viewInv = FromMatrix(scene->m_viewInv);
        const Affine view = FromMatrix(scene->m_view);
        const uint32_t now = scene->m_time;
        bool reset = m->shared != model->m_shared || m->scene != scene || m->parent != model->m_attachParent ||
                     m->attachment != model->m_attachmentIndex || m->rig != rig || !m->primed ||
                     now - m->lastTime > kResetGapMs || int32_t(now - m->lastTime) < 0;
        if (reset)
        {
            Prime(*m, model, rig);
            // The simulation's space: the world's, from the first body's bone.
            const Affine w = Then(FromMatrix(model->m_boneMatrices[p.bodies[0].bone]), viewInv);
            m->origin[0] = w.t[0], m->origin[1] = w.t[1], m->origin[2] = w.t[2];
        }

        m->animated.resize(p.bodies.size());
        for (size_t i = 0; i < p.bodies.size(); ++i)
            m->animated[i] = PoseFromView(model->m_boneMatrices[p.bodies[i].bone], viewInv, m->origin, p.bodies[i].rest);

        // A body that follows its bone jumping (a teleport, a model moved): start again.
        if (!reset)
        {
            for (size_t i = 0; i < p.bodies.size() && !reset; ++i)
            {
                if (p.bodies[i].dynamic || i >= m->state.last.size())
                    continue;
                const V3 a = m->animated[i].origin, b = m->state.last[i].origin;
                const float dx = a.x - b.x, dy = a.y - b.y, dz = a.z - b.z;
                reset = dx * dx + dy * dy + dz * dz > g_config.resetDistance * g_config.resetDistance;
            }
        }

        // The wearer's legs (the model it is attached to, animated before it: its AnimateAttachmentsMT), in the
        // simulation's space: a capsule between two kept pivots (each pivot where its own bone carries it), as thick as
        // PhysicsLegRadius of the leg's length.
        thread_local std::vector<Obstacle> obstacles;
        obstacles.clear();
        CM2Model* wearer = model->m_attachParent;
        if (g_params.collisions && g_config.legRadius > 0.0f && !p.movingShapes.empty() && wearer && wearer->m_scene == scene &&
            wearer->m_boneMatrices && wearer->m_shared && wearer->m_shared->m_data)
        {
            const Legs* legs = LegsOf(wearer->m_shared);
            const uint32_t wearerBones = wearer->m_shared->m_data->m_bones.m_count;
            const auto* bones = reinterpret_cast<const M2CompBone*>(static_cast<uintptr_t>(wearer->m_shared->m_data->m_bones.m_offset));
            thread_local std::vector<V3> points;
            for (const auto& chain : legs->chains)
            {
                points.clear();
                for (const uint16_t b : chain)
                {
                    if (b >= wearerBones)
                        break;
                    const float pivot[3] = {bones[b].m_pivot.x, bones[b].m_pivot.y, bones[b].m_pivot.z};
                    const V3 at = Point(pivot, Then(FromMatrix(wearer->m_boneMatrices[b]), viewInv));
                    points.push_back({float(double(at.x) - m->origin[0]), float(double(at.y) - m->origin[1]), float(double(at.z) - m->origin[2])});
                }
                float length = 0.0f;
                for (size_t k = 1; k < points.size(); ++k)
                {
                    const float dx = points[k].x - points[k - 1].x, dy = points[k].y - points[k - 1].y, dz = points[k].z - points[k - 1].z;
                    length += std::sqrt(dx * dx + dy * dy + dz * dz);
                }
                for (size_t k = 1; k < points.size(); ++k)
                    obstacles.push_back({points[k - 1], points[k], g_config.legRadius * length});
            }
            if (!obstacles.empty())
                g_legModels.fetch_add(1, std::memory_order_relaxed);
        }

        uint32_t steps = 0;
        if (reset)
        {
            Reset(p, m->state, m->animated.data());
            m->state.obstacles = obstacles;
            m->primed = true;
            g_resets.fetch_add(1, std::memory_order_relaxed);
        }
        else
        {
            // The wind at the model (the world's scene alone: a frame's or a glue screen's space is not the world's).
            V3 air{};
            bool blown = false;
            if (g_params.airDensity > 0.0f && scene == *reinterpret_cast<CM2Scene* const*>(::wxl::offsets::World::s_m2Scene))
            {
                float v[3];
                const V3 o = m->animated[0].origin;
                if (wind::At(m->origin[0] + o.x, m->origin[1] + o.y, m->origin[2] + o.z, v))
                {
                    air = {v[0], v[1], v[2]};
                    blown = true;
                    g_windModels.fetch_add(1, std::memory_order_relaxed);
                    g_windMilli.fetch_add(uint64_t(std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]) * 1000.0f), std::memory_order_relaxed);
                }
            }
            const auto solving = std::chrono::steady_clock::now();
            steps = Advance(p, m->state, m->animated.data(), float(now - m->lastTime) * 0.001f, g_params, obstacles.data(),
                            uint32_t(obstacles.size()), blown ? &air : nullptr);
            g_contacts.fetch_add(m->state.contacts, std::memory_order_relaxed);
            g_solverNs.fetch_add(uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - solving).count()),
                                 std::memory_order_relaxed);
            // The space follows the model: past 32 yards from its origin, the origin moves to it (the bodies with it).
            const V3 o = m->animated[0].origin;
            if (o.x * o.x + o.y * o.y + o.z * o.z > 32.0f * 32.0f)
            {
                m->origin[0] += o.x, m->origin[1] += o.y, m->origin[2] += o.z;
                for (BodyState& b : m->state.bodies)
                {
                    b.x = {b.x.x - o.x, b.x.y - o.y, b.x.z - o.z};
                    b.xPrev = {b.xPrev.x - o.x, b.xPrev.y - o.y, b.xPrev.z - o.z};
                }
                for (Pose& l : m->state.last)
                    l.origin = {l.origin.x - o.x, l.origin.y - o.y, l.origin.z - o.z};
                for (Obstacle& l : m->state.obstacles)
                {
                    l.a = {l.a.x - o.x, l.a.y - o.y, l.a.z - o.z};
                    l.b = {l.b.x - o.x, l.b.y - o.y, l.b.z - o.z};
                }
                for (Pose& a : m->animated)
                    a.origin = {a.origin.x - o.x, a.origin.y - o.y, a.origin.z - o.z};
            }
        }
        m->lastTime = now;

        // The moving bodies' bones written back, their descendants carried along (a billboard keeps its turn).
        thread_local std::vector<Affine> deltas;
        thread_local std::vector<uint8_t> moved;
        deltas.resize(boneCount);
        moved.assign(boneCount, 0);
        for (size_t i = 0; i < p.bodies.size(); ++i)
        {
            const Body& b = p.bodies[i];
            if (!b.dynamic)
                continue;
            C44Matrix& matrix = model->m_boneMatrices[b.bone];
            const Affine before = FromMatrix(matrix);
            const Affine after = ViewFromPose(PoseOf(p, m->state, uint32_t(i), m->animated.data()), b.rest, m->origin, view);
            // The first start: a body still at its animated pose must give its bone's matrix back (told once).
            if (reset && !g_toldRoundTrip.exchange(true))
            {
                float worst = 0.0f;
                for (int k = 0; k < 9; ++k)
                    worst = std::max(worst, std::fabs(after.m[k] - before.m[k]));
                for (int k = 0; k < 3; ++k)
                    worst = std::max(worst, std::fabs(after.t[k] - before.t[k]));
                wxl::Log::Info("physics: {}: bone {} through the world and back at its start: {} at most apart (view space, yards)",
                               rig->file, b.bone, worst);
            }
            Affine inv;
            if (!Inverse(before, inv))
                continue;
            deltas[b.bone] = Then(inv, after);
            moved[b.bone] = 2; // a body's own
            ToMatrix(after, matrix);
        }
        const auto* bones = reinterpret_cast<const M2CompBone*>(static_cast<uintptr_t>(model->m_shared->m_data->m_bones.m_offset));
        for (uint32_t i = 0; i < boneCount; ++i)
        {
            const uint16_t parent = bones[i].m_parentIndex;
            if (moved[i] || parent >= boneCount || !moved[parent])
                continue;
            C44Matrix& matrix = model->m_boneMatrices[i];
            Affine before = FromMatrix(matrix);
            const Affine& d = deltas[parent];
            Affine after = Then(before, d);
            if (bones[i].m_flags & 0x78)
            {
                // A billboard: its turn kept (it faces the eye), its pivot carried.
                const float pivot[3] = {bones[i].m_pivot.x, bones[i].m_pivot.y, bones[i].m_pivot.z};
                const V3 was = Point(pivot, before);
                const float wasp[3] = {was.x, was.y, was.z};
                const V3 now2 = Point(wasp, d);
                after = before;
                after.t[0] += now2.x - was.x, after.t[1] += now2.y - was.y, after.t[2] += now2.z - was.z;
            }
            deltas[i] = d;
            moved[i] = 1;
            ToMatrix(after, matrix);
        }

        const uint64_t ns = uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - started).count());
        g_models.fetch_add(1, std::memory_order_relaxed);
        g_bodies.fetch_add(p.dynamicBodies, std::memory_order_relaxed);
        g_steps.fetch_add(steps, std::memory_order_relaxed);
        g_ns.fetch_add(ns, std::memory_order_relaxed);
        // The slowest model of the minute, with its steps and whether it started again (ns * 512 + steps * 2 + start).
        const uint64_t packed = ns * 512 + std::min<uint64_t>(steps, 255) * 2 + (reset ? 1 : 0);
        uint64_t prev = g_maxNs.load(std::memory_order_relaxed);
        while (packed > prev && !g_maxNs.compare_exchange_weak(prev, packed, std::memory_order_relaxed))
        {
        }
    }

    void SceneAnimated()
    {
        // Reset by every scene's animation, not by Frame(): Frame() comes from the world's scene, or from any scene
        // while there is none; on the selection screen the world's scene exists without being animated, so the count
        // never went back to 0 and the 65th model simulated (about a second at 60 frames) was the last (0.4 models
        // a frame were reported "past PhysicsMaxModels" for a single model with a rig).
        g_frameModels.store(0, std::memory_order_relaxed);
    }

    void Frame()
    {
        ++g_frame;
        g_frames.fetch_add(1, std::memory_order_relaxed);
        if ((g_frame & 255) == 0)
        {
            // The states of models not simulated for 600 frames (gone, or out of sight: they start again anyway).
            std::lock_guard lock(g_stateLock);
            for (auto it = g_states.begin(); it != g_states.end();)
                it = g_frame - it->second->seen > 600 ? g_states.erase(it) : std::next(it);
        }
        const auto now = std::chrono::steady_clock::now();
        if (now - g_lastLine < std::chrono::seconds(60))
            return;
        g_lastLine = now;
        const uint64_t frames = std::max<uint64_t>(g_frames.exchange(0), 1), models = g_models.exchange(0), bodies = g_bodies.exchange(0),
                       steps = g_steps.exchange(0), ns = g_ns.exchange(0), resets = g_resets.exchange(0), maxPacked = g_maxNs.exchange(0),
                       solverNs = g_solverNs.exchange(0), contacts = g_contacts.exchange(0), legModels = g_legModels.exchange(0),
                       windModels = g_windModels.exchange(0), windMilli = g_windMilli.exchange(0);
        size_t rigs, states;
        {
            std::shared_lock lock(g_rigLock);
            rigs = g_rigs.size();
        }
        {
            std::lock_guard lock(g_stateLock);
            states = g_states.size();
        }
        if (!models && !rigs)
            return;
        wxl::Log::Info("physics: a minute of {} frames: {:.1f} models simulated a frame ({:.1f} moving bodies, {:.1f} steps), {:.2f} us a "
                       "frame ({:.2f} us a model, {:.2f} of it in the solver's steps; at most {:.1f} us, {} steps{}), {} restarts; {:.1f} a "
                       "frame left to their animation past PhysicsDistance, {:.1f} past PhysicsMaxModels; {:.1f} contacts a frame, {:.1f} "
                       "models a frame kept off their wearer's legs; {:.1f} models a frame in the wind ({:.1f} yd/s on average); {} shared "
                       "models with a rig, {} model states (Physics {})",
                       frames, double(models) / frames, double(bodies) / frames, double(steps) / frames, double(ns) / 1000.0 / frames,
                       models ? double(ns) / 1000.0 / models : 0.0, models ? double(solverNs) / 1000.0 / models : 0.0,
                       double(maxPacked / 512) / 1000.0, (maxPacked / 2) & 255, (maxPacked & 1) ? ", a start" : "", resets,
                       double(g_far.exchange(0)) / frames, double(g_over.exchange(0)) / frames, double(contacts) / frames,
                       double(legModels) / frames, double(windModels) / frames, windModels ? double(windMilli) / 1000.0 / windModels : 0.0,
                       rigs, states, On() ? "on" : "off");
    }
}
