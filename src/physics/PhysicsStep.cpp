// SPDX-License-Identifier: GPL-3.0-or-later
// Physics in the client (physics/Physics.hpp): bodies simulated in AnimateMT, their bones written back, the minute's line.

#include "physics/Physics.hpp"

#include "physics/PhysicsDetail.hpp"
#include "physics/Solver.hpp"
#include "wind/Wind.hpp"

#include "wxl/Log.hpp"
#include "wxl/offsets/SIMD.hpp"
#include "wxl/offsets/World.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstring>
#include <memory>
#include <mutex>
#include <shared_mutex>
#include <unordered_map>
#include <vector>

namespace wxl_modern_m2::physics
{
    using namespace wxl_modern_m2::client;
    using namespace detail;

    namespace
    {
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

        // The minute's numbers.
        std::atomic<uint64_t> g_models{0}, g_bodies{0}, g_steps{0}, g_ns{0}, g_resets{0}, g_frames{0}, g_maxNs{0}, g_solverNs{0}, g_far{0}, g_over{0};
        std::atomic<uint64_t> g_contacts{0}, g_legModels{0}, g_windModels{0}, g_windMilli{0};
        std::atomic<int> g_frameModels{0}; ///< models simulated this frame (PhysicsMaxModels)
        std::chrono::steady_clock::time_point g_lastLine = std::chrono::steady_clock::now();
        std::atomic<bool> g_toldRoundTrip{false};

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
