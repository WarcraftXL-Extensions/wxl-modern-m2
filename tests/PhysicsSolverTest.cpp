// SPDX-License-Identifier: GPL-3.0-or-later
// The physics solver (physics/Solver.hpp) without the client: a made-up pendant on a shoulder joint (it hangs still,
// lags behind its anchor when the anchor speeds up, stays on its anchor, keeps to its cone and its twist), then the two
// test capes read from the folder given (180940 cape_special_revendreth_d_01.m2, 250104 cape_special_soulbinder_d_01.m2):
// a run with turns and stops, every joint held, nothing not a number, and the time a frame.

#include "format/phys/Rig.hpp"
#include "physics/Solver.hpp"

#include <cctype>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

using namespace wxl_modern_m2;
using physics::Pose;
using physics::Q;
using physics::V3;

namespace
{
    int g_checks = 0, g_failures = 0;

    /// The solver's numbers: its defaults, or WXL_PHYS_HZ and WXL_PHYS_ITER to try others.
    physics::Params Tuned()
    {
        physics::Params p;
        if (const char* hz = std::getenv("WXL_PHYS_HZ"))
            p.stepHz = float(std::atof(hz));
        if (const char* it = std::getenv("WXL_PHYS_ITER"))
            p.iterations = uint32_t(std::atoi(it));
        if (const char* m = std::getenv("WXL_PHYS_MAXSTEPS"))
            p.maxSteps = uint32_t(std::atoi(m));
        return p;
    }

    void Check(bool ok, const std::string& what)
    {
        ++g_checks;
        if (!ok)
            ++g_failures;
        std::printf("%s %s\n", ok ? "ok  " : "FAIL", what.c_str());
    }

    constexpr float kPi = 3.14159265f;

    Q AboutZ(float a) { return {0.0f, 0.0f, std::sin(a * 0.5f), std::cos(a * 0.5f)}; }

    Q Mul(Q a, Q b)
    {
        return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
                a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
    }

    V3 Add(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
    V3 Sub(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
    float Len(V3 a) { return std::sqrt(a.x * a.x + a.y * a.y + a.z * a.z); }

    format::phys::Frame FrameAt(V3 origin)
    {
        format::phys::Frame f;
        f.x = {1, 0, 0};
        f.y = {0, -1, 0};
        f.z = {0, 0, -1}; // the limb, down
        f.origin = {origin.x, origin.y, origin.z};
        return f;
    }

    /// A root on bone 0 and a pendant on bone 1 hung at (0, 0.4, 0): a capsule 0.6 down, a shoulder joint.
    format::phys::Rig Pendant()
    {
        format::phys::Rig rig;
        rig.version = 6;
        format::phys::Body root;
        root.type = 0;
        root.bone = 0;
        format::phys::Body pendant;
        pendant.type = 1;
        pendant.bone = 1;
        pendant.position = {0.0f, 0.4f, 0.0f};
        pendant.shapeIndex = 0;
        pendant.shapeCount = 1;
        pendant.unk1 = 10.0f; // its turn damped 10 a second, its motion 1 (180940's pendants)
        pendant.drag = 1.0f;
        rig.bodies = {root, pendant};
        format::phys::Shape cap;
        cap.type = 1;
        cap.density = 1468.0f;
        rig.shapes = {cap};
        rig.capsules = {{{0, 0, -0.05f}, {0, 0, -0.6f}, 0.056f}};
        format::phys::Joint j;
        j.bodyA = 0;
        j.bodyB = 1;
        j.type = 1;
        rig.joints = {j};
        format::phys::Shoulder s;
        s.a = FrameAt({0.0f, 0.4f, 0.0f});
        s.b = FrameAt({0, 0, 0});
        s.lowerTwistAngle = -25.0f;
        s.upperTwistAngle = 25.0f;
        s.coneAngle = 45.0f;
        rig.shoulders = {s};
        return rig;
    }

    /// The world place of body b's model point p.
    V3 At(const physics::Prepared& p, const physics::State& s, const Pose* animated, uint32_t b, V3 point)
    {
        const Pose pose = physics::PoseOf(p, s, b, animated);
        const V3 local = Sub(point, p.bodies[b].rest);
        const V3 r = physics::Rotate(pose.rotation, {local.x * pose.scale, local.y * pose.scale, local.z * pose.scale});
        return Add(pose.origin, r);
    }

    /// Animated poses: every body as the root carries it (its rest place moved by `place`, turned by `turn`).
    void Carry(const physics::Prepared& p, V3 place, Q turn, std::vector<Pose>& out)
    {
        out.resize(p.bodies.size());
        for (size_t i = 0; i < p.bodies.size(); ++i)
        {
            out[i].rotation = turn;
            out[i].scale = 1.0f;
            out[i].origin = Add(place, physics::Rotate(turn, p.bodies[i].rest));
        }
    }

    /// The largest gap between a joint's two anchors.
    float WorstGap(const physics::Prepared& p, const physics::State& s, const Pose* animated)
    {
        float worst = 0.0f;
        for (const physics::Joint& j : p.joints)
        {
            const V3 a = At(p, s, animated, j.a, Add(p.bodies[j.a].rest, j.anchorA));
            const V3 b = At(p, s, animated, j.b, Add(p.bodies[j.b].rest, j.anchorB));
            worst = std::max(worst, Len(Sub(a, b)));
        }
        return worst;
    }

    /// The pendant's limb against the root's down (degrees).
    float Swing(const physics::Prepared& p, const physics::State& s, const Pose* animated)
    {
        const V3 top = At(p, s, animated, 1, {0, 0.4f, 0}), bottom = At(p, s, animated, 1, {0, 0.4f, -0.6f});
        const V3 d = Sub(bottom, top);
        const V3 down = physics::Rotate(animated[0].rotation, {0, 0, -1});
        return std::acos(std::fmax(-1.0f, std::fmin(1.0f, (d.x * down.x + d.y * down.y + d.z * down.z) / Len(d)))) * 180.0f / kPi;
    }

    void MadeUp()
    {
        physics::Prepared p;
        const char* why = physics::Prepare(Pendant(), 2, false, p);
        Check(!why && p.dynamicBodies == 1 && p.joints.size() == 1, std::string("a pendant prepared: ") + (why ? why : "1 moving body, 1 joint"));
        Check(std::fabs(p.bodies[1].com.z + 0.325f) < 0.01f, "its centre of mass half way down its capsule");

        physics::Params params = Tuned();
        std::vector<Pose> animated;
        physics::State s;
        Carry(p, {}, {}, animated);
        physics::Reset(p, s, animated.data());
        for (int f = 0; f < 120; ++f)
            physics::Advance(p, s, animated.data(), 1.0f / 60.0f, params);
        const V3 bottom = At(p, s, animated.data(), 1, {0, 0.4f, -0.6f});
        Check(Len(Sub(bottom, {0, 0.4f, -0.6f})) < 0.01f, "hanging straight down it stays still (2 s)");

        // The anchor speeds up along +x for half a second: the pendant trails behind it (toward -x).
        float x = 0.0f, v = 0.0f, worstGap = 0.0f, worstSwing = 0.0f, trail = 0.0f;
        for (int f = 0; f < 30; ++f)
        {
            v += 20.0f / 60.0f;
            x += v / 60.0f;
            Carry(p, {x, 0, 0}, {}, animated);
            physics::Advance(p, s, animated.data(), 1.0f / 60.0f, params);
            worstGap = std::max(worstGap, WorstGap(p, s, animated.data()));
            worstSwing = std::max(worstSwing, Swing(p, s, animated.data()));
            trail = At(p, s, animated.data(), 1, {0, 0.4f, -0.6f}).x - x;
        }
        Check(trail < -0.05f, "speeding up, the pendant trails behind its anchor (" + std::to_string(trail) + " yd)");
        Check(worstGap < 0.002f, "the joint holds while the anchor speeds up (gap " + std::to_string(worstGap) + " yd)");
        Check(worstSwing < 47.0f, "the swing keeps to the 45-degree cone (" + std::to_string(worstSwing) + ")");

        // Stopped dead: it swings past the vertical, then settles.
        float ahead = -1.0f;
        for (int f = 0; f < 60; ++f)
        {
            Carry(p, {x, 0, 0}, {}, animated);
            physics::Advance(p, s, animated.data(), 1.0f / 60.0f, params);
            ahead = std::max(ahead, At(p, s, animated.data(), 1, {0, 0.4f, -0.6f}).x - x);
        }
        Check(ahead > 0.05f, "stopped dead, it swings ahead of its anchor (" + std::to_string(ahead) + " yd)");
        for (int f = 0; f < 600; ++f)
            physics::Advance(p, s, animated.data(), 1.0f / 60.0f, params);
        Check(Swing(p, s, animated.data()) < 3.0f, "ten seconds later it hangs again (" + std::to_string(Swing(p, s, animated.data())) + " degrees)");

        // A steady run: the pendant hangs as it hangs standing, swinging about the vertical (the damping takes no wind
        // from the run's speed: blown back by it, its bottom would trail 0.3 yd behind on average).
        float trailSum = 0.0f;
        for (int f = 0; f < 180; ++f)
        {
            x += 7.0f / 60.0f;
            Carry(p, {x, 0, 0}, {}, animated);
            physics::Advance(p, s, animated.data(), 1.0f / 60.0f, params);
            if (f >= 120)
                trailSum += At(p, s, animated.data(), 1, {0, 0.4f, -0.6f}).x - x;
        }
        Check(std::fabs(trailSum / 60.0f) < 0.05f, "a steady run at 7 yd/s: its bottom over the last second trails its anchor by " +
                                                       std::to_string(trailSum / 60.0f) + " yd on average (no wind)");

        // A quick half turn of the root: the twist stays within its limits, the joint holds.
        float gap = 0.0f;
        for (int f = 0; f < 20; ++f)
        {
            Carry(p, {x, 0, 0}, AboutZ(kPi * float(f + 1) / 20.0f), animated);
            physics::Advance(p, s, animated.data(), 1.0f / 60.0f, params);
            gap = std::max(gap, WorstGap(p, s, animated.data()));
        }
        Check(gap < 0.002f, "a half turn in a third of a second: the joint holds (" + std::to_string(gap) + " yd)");

        // A frame time of zero or a long frame: nothing breaks.
        physics::Advance(p, s, animated.data(), 0.0f, params);
        physics::Advance(p, s, animated.data(), 5.0f, params);
        const V3 b2 = At(p, s, animated.data(), 1, {0, 0.4f, -0.6f});
        Check(std::isfinite(b2.x) && std::isfinite(b2.y) && std::isfinite(b2.z), "a frame of 0 s and one of 5 s: still a number");

        // Without weight (BDY4 0x24 = 0): kinematic unless weightless.
        format::phys::Rig light = Pendant();
        light.bodies[1].unk1 = 0.0f;
        physics::Prepared q;
        Check(physics::Prepare(light, 2, false, q) != nullptr, "a pendant of weight 0 follows its bone (nothing to move)");
        Check(!physics::Prepare(light, 2, true, q) && q.dynamicBodies == 1, "with weightless bodies on, it moves");
    }

    /// A motor pulls in position mode only, unless asked (180940's shoulders: mode 0, 1 Hz, 0.7).
    /// The pendant with a wall: a third body following bone 0 (kinematic, joined to nothing), a capsule `gap` yards in
    /// front of the pendant's surface.
    format::phys::Rig PendantWithWall(float gap)
    {
        format::phys::Rig rig = Pendant();
        format::phys::Body wall;
        wall.type = 0;
        wall.bone = 0;
        wall.shapeIndex = 1;
        wall.shapeCount = 1;
        rig.bodies.push_back(wall);
        format::phys::Shape cap;
        cap.type = 1;
        cap.index = 1;
        cap.density = 1000.0f;
        rig.shapes.push_back(cap);
        const float x = 0.056f + 0.05f + gap;
        rig.capsules.push_back({{x, 0.3f, -0.2f}, {x, 0.5f, -0.7f}, 0.05f});
        return rig;
    }

    /// Collisions (PhysicsCollisions): the pendant stopped dead swings ahead into a wall of its rig and stays out of
    /// it; a pair crossing at rest is left out; a capsule swept through the pendant (the wearer's leg) pushes it aside.
    void Collisions()
    {
        physics::Prepared p;
        physics::Prepare(PendantWithWall(0.02f), 3, false, p);
        Check(p.shapes.size() == 2 && p.pairs.size() == 1 && p.movingShapes.size() == 1,
              "a wall on a body that follows its bone: 2 shapes, the pendant and the wall kept apart (the root joined to the pendant has no shape)");
        physics::Prepared crossing;
        physics::Prepare(PendantWithWall(-0.03f), 3, false, crossing);
        Check(crossing.pairs.empty() && crossing.restOverlaps == 1, "a wall crossing the pendant at rest: left out (the modelled look kept)");

        for (const bool on : {true, false})
        {
            physics::Params params = Tuned();
            params.collisions = on;
            std::vector<Pose> animated;
            physics::State s;
            Carry(p, {}, {}, animated);
            physics::Reset(p, s, animated.data());
            float x = 0.0f, v = 0.0f, ahead = -1.0f, deepest = 0.0f;
            for (int f = 0; f < 30; ++f)
            {
                v += 20.0f / 60.0f;
                x += v / 60.0f;
                Carry(p, {x, 0, 0}, {}, animated);
                physics::Advance(p, s, animated.data(), 1.0f / 60.0f, params);
            }
            for (int f = 0; f < 60; ++f)
            {
                Carry(p, {x, 0, 0}, {}, animated);
                physics::Advance(p, s, animated.data(), 1.0f / 60.0f, params);
                ahead = std::max(ahead, At(p, s, animated.data(), 1, {0, 0.4f, -0.6f}).x - x);
                deepest = std::max(deepest, physics::Deepest(p, s, animated.data(), nullptr, 0));
            }
            if (on)
                Check(ahead < 0.05f && deepest < 0.01f, "stopped dead before a wall, the pendant stays behind it (ahead " + std::to_string(ahead) +
                                                            " yd, at most " + std::to_string(deepest) + " yd in it)");
            else
                Check(ahead > 0.2f && deepest > 0.05f, "collisions off, it swings through the wall (ahead " + std::to_string(ahead) + " yd, " +
                                                           std::to_string(deepest) + " yd in it)");
        }

        // A leg (a capsule 0.08 thick) swept across under the pendant's root at 3 yd/s, 60 frames a second.
        physics::Prepared alone;
        physics::Prepare(Pendant(), 2, false, alone);
        physics::Params params = Tuned();
        std::vector<Pose> animated;
        physics::State s;
        Carry(alone, {}, {}, animated);
        physics::Reset(alone, s, animated.data());
        float deepest = 0.0f, moved = 0.0f;
        for (int f = 0; f < 60; ++f)
        {
            const float lx = 0.6f - 3.0f * f / 60.0f;
            const physics::Obstacle leg{{lx, 0.4f, -0.2f}, {lx, 0.4f, -0.9f}, 0.08f};
            physics::Advance(alone, s, animated.data(), 1.0f / 60.0f, params, &leg, 1);
            deepest = std::max(deepest, physics::Deepest(alone, s, animated.data(), &leg, 1));
            moved = std::max(moved, Len(Sub(At(alone, s, animated.data(), 1, {0, 0.4f, -0.6f}), {0, 0.4f, -0.6f})));
        }
        Check(deepest < 0.02f && moved > 0.1f, "a leg swept through the pendant pushes it aside (moved " + std::to_string(moved) + " yd, at most " +
                                                   std::to_string(deepest) + " yd in the leg)");
    }

    void Motors()
    {
        format::phys::Rig rig = Pendant();
        rig.shoulders[0].motorFrequencyHz = 1.0f;
        rig.shoulders[0].motorDampingRatio = 0.7f;
        physics::Prepared off, on;
        physics::Prepare(rig, 2, false, off);
        physics::Prepare(rig, 2, false, on, true);
        Check(off.joints[0].angularHz == 0.0f && on.joints[0].angularHz == 1.0f,
              "a shoulder motor in mode 0: no pull by default, 1 Hz with PhysicsIdleMotors");
        rig.shoulders[0].motorMode = 1;
        physics::Prepare(rig, 2, false, off);
        Check(off.joints[0].angularHz == 1.0f && off.joints[0].angularDamping == 0.7f,
              "a motor in position mode (1) pulls at its frequency, its torque 0 or not");
    }

    std::vector<uint8_t> Pfdc(const std::filesystem::path& file, uint32_t& bones)
    {
        std::ifstream in(file, std::ios::binary);
        std::vector<uint8_t> d((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        size_t at = 0;
        std::vector<uint8_t> out;
        while (at + 8 <= d.size())
        {
            uint32_t size;
            std::memcpy(&size, d.data() + at + 4, 4);
            if (!std::memcmp(d.data() + at, "MD21", 4))
                std::memcpy(&bones, d.data() + at + 8 + 0x2C, 4);
            if (!std::memcmp(d.data() + at, "PFDC", 4))
                out.assign(d.begin() + at + 8, d.begin() + at + 8 + size);
            at += 8 + size_t(size);
        }
        return out;
    }

    /// WXL_PHYS_PROBE: a cape's first moving body's swing (its limb against its modelled direction, degrees) after a run
    /// stops dead and through a quarter turn, at 34 frames a second (2 050 frames a minute were seen in play), under the
    /// solver's numbers (WXL_PHYS_SPRING, WXL_PHYS_DAMP, WXL_PHYS_HZ, WXL_PHYS_ITER).
    void Probe(const std::filesystem::path& file, const char* name)
    {
        uint32_t bones = 0;
        const std::vector<uint8_t> bytes = Pfdc(file, bones);
        format::phys::Rig rig;
        physics::Prepared p;
        if (bytes.empty() || format::phys::Read(bytes, rig) || physics::Prepare(rig, bones, false, p, std::getenv("WXL_PHYS_MOTORS") != nullptr))
            return;
        physics::Params params = Tuned();
        if (const char* v = std::getenv("WXL_PHYS_SPRING"))
            params.restSpring = float(std::atof(v));
        if (const char* v = std::getenv("WXL_PHYS_DAMP"))
            params.damping = float(std::atof(v));
        uint32_t body = 0;
        while (body < p.bodies.size() && !p.bodies[body].dynamic)
            ++body;
        const auto& cap = rig.capsules[rig.shapes[rig.bodies[body].shapeIndex].index];
        const V3 limb{cap.b.x - cap.a.x, cap.b.y - cap.a.y, cap.b.z - cap.a.z};
        std::vector<Pose> animated;
        physics::State s;
        Carry(p, {}, {}, animated);
        physics::Reset(p, s, animated.data());
        const float dt = 1.0f / 34.0f;
        float x = 0.0f, heading = 0.0f;
        auto angle = [&]() {
            const Pose pose = physics::PoseOf(p, s, body, animated.data());
            const V3 a = physics::Rotate(pose.rotation, limb), b = physics::Rotate(animated[body].rotation, limb);
            const float c = (a.x * b.x + a.y * b.y + a.z * b.z) / (Len(a) * Len(b));
            return std::acos(std::fmax(-1.0f, std::fmin(1.0f, c))) * 180.0f / kPi;
        };
        std::printf("probe %s spring x%.2f%s damping %.2f/s, %.0f Hz x%u: run 7 yd/s 2 s, then stop: swing (degrees) every 0.1 s:\n   ", name,
                    params.restSpring, std::getenv("WXL_PHYS_MOTORS") ? " (motors of no torque too)" : "", params.damping, params.stepHz,
                    params.iterations);
        int f = 0;
        for (; f < 68; ++f)
        {
            x += 7.0f * dt;
            Carry(p, {x, 0, 0}, {}, animated);
            physics::Advance(p, s, animated.data(), dt, params);
        }
        std::printf(" run %.1f |", angle());
        float peak = 0.0f, last = 0.0f;
        int crossings = 0;
        float prev = 0.0f;
        for (int k = 0; k < 102; ++k)
        {
            Carry(p, {x, 0, 0}, {}, animated);
            physics::Advance(p, s, animated.data(), dt, params);
            const Pose pose = physics::PoseOf(p, s, body, animated.data());
            const V3 a = physics::Rotate(pose.rotation, limb);
            // Signed along the run: ahead (+) or behind (-) of its modelled direction.
            const V3 b = physics::Rotate(animated[body].rotation, limb);
            const float signedX = (a.x / Len(a) - b.x / Len(b));
            if (k && ((signedX > 0) != (prev > 0)))
                ++crossings;
            prev = signedX;
            last = angle();
            peak = std::fmax(peak, last);
            if (k % 3 == 2)
                std::printf(" %.1f", last);
        }
        std::printf("\n    after the stop: peak %.1f degrees, %d crossings of its pose in 3 s, %.1f at 3 s\n", peak, crossings, last);
        // A quarter turn in 0.3 s at 7 yd/s.
        Carry(p, {x, 0, 0}, {}, animated);
        physics::Reset(p, s, animated.data());
        float turnPeak = 0.0f, px = x, py = 0.0f;
        for (int k = 0; k < 68; ++k)
        {
            if (k < 10)
                heading += (kPi / 2) / 10.0f;
            px += std::cos(heading) * 7.0f * dt;
            py += std::sin(heading) * 7.0f * dt;
            Carry(p, {px, py, 0}, AboutZ(heading), animated);
            physics::Advance(p, s, animated.data(), dt, params);
            turnPeak = std::fmax(turnPeak, angle());
        }
        std::printf("    quarter turn at a run: peak swing %.1f degrees\n", turnPeak);
    }

    /// After a run (the stride swaying the back) stops dead, does each moving body swing back and forth (a line) or
    /// round (a circle)? Its centre's offset across the ground, over 3 s at 34 frames a second: the ellipse's minor over
    /// major axis (0 a line, 1 a circle). Returns the roundest body's; prints each with `print` (WXL_PHYS_CIRCLE).
    float Circle(const std::filesystem::path& file, const char* name, physics::Params params, bool print)
    {
        uint32_t bones = 0;
        const std::vector<uint8_t> bytes = Pfdc(file, bones);
        format::phys::Rig rig;
        physics::Prepared p;
        if (bytes.empty() || format::phys::Read(bytes, rig) || physics::Prepare(rig, bones, false, p, false,
                std::getenv("WXL_PHYS_RATIO") ? float(std::atof(std::getenv("WXL_PHYS_RATIO"))) : physics::kMassRatio,
                std::getenv("WXL_PHYS_FLOOR") ? float(std::atof(std::getenv("WXL_PHYS_FLOOR"))) : physics::kInertiaFloor))
            return -1.0f;
        std::vector<Pose> animated;
        physics::State s;
        Carry(p, {}, {}, animated);
        physics::Reset(p, s, animated.data());
        const float dt = 1.0f / 34.0f;
        // Where each body hangs at rest: 4 s still.
        for (int f = 0; f < 136; ++f)
            physics::Advance(p, s, animated.data(), dt, params);
        std::vector<V3> rest(p.bodies.size());
        for (uint32_t b = 0; b < p.bodies.size(); ++b)
            rest[b] = s.bodies[b].x;
        // The run's stride sways the back across and bobs it (WXL_PHYS_SWAY yards across at 1.4 Hz, 0.03 yd up and
        // down at twice that; 0.05 by default): the run animation's own motion of the attachment, which a straight
        // run without it lacks.
        const float sway = std::getenv("WXL_PHYS_SWAY") ? float(std::atof(std::getenv("WXL_PHYS_SWAY"))) : 0.05f;
        float x = 0.0f, y = 0.0f, z = 0.0f;
        for (int f = 0; f < 68; ++f)
        {
            const float t = f * dt;
            x += 7.0f * dt;
            y = sway * std::sin(2.0f * kPi * 1.4f * t);
            z = 0.03f * std::fabs(std::sin(2.0f * kPi * 1.4f * t));
            Carry(p, {x, y, z}, AboutZ(0.08f * std::sin(2.0f * kPi * 1.4f * t)), animated);
            physics::Advance(p, s, animated.data(), dt, params);
        }
        std::vector<std::vector<V3>> track(p.bodies.size());
        for (int f = 0; f < 102; ++f)
        {
            Carry(p, {x, 0, 0}, {}, animated);
            physics::Advance(p, s, animated.data(), dt, params);
            for (uint32_t b = 0; b < p.bodies.size(); ++b)
                track[b].push_back({s.bodies[b].x.x - x - rest[b].x, s.bodies[b].x.y - rest[b].y, 0});
        }
        if (print)
            std::printf("circle %s added damping %.2f/s, file damping x%.2f%s:", name, params.damping, params.bodyDamping,
                        params.twistLimits ? "" : ", no twist limits");
        float roundest = 0.0f;
        for (uint32_t b = 0; b < p.bodies.size(); ++b)
        {
            if (!p.bodies[b].dynamic)
                continue;
            double mx = 0, my = 0;
            for (const V3& o : track[b])
                mx += o.x, my += o.y;
            mx /= track[b].size(), my /= track[b].size();
            double sxx = 0, syy = 0, sxy = 0, peak = 0, settle = 0;
            for (size_t k = 0; k < track[b].size(); ++k)
            {
                const double dx = track[b][k].x - mx, dy = track[b][k].y - my;
                sxx += dx * dx, syy += dy * dy, sxy += dx * dy;
                peak = std::fmax(peak, std::sqrt(dx * dx + dy * dy));
                if (k + 17 >= track[b].size())
                    settle = std::fmax(settle, std::sqrt(dx * dx + dy * dy));
            }
            const double tr = sxx + syy, det = sxx * syy - sxy * sxy, disc = std::sqrt(std::fmax(0.0, tr * tr / 4 - det));
            const double major = tr / 2 + disc, minor = std::fmax(0.0, tr / 2 - disc);
            const float round = major > 0 ? float(std::sqrt(minor / major)) : 0.0f;
            roundest = std::fmax(roundest, round);
            if (print)
                std::printf(" body %u (bone %u): round %.2f, %.3f yd, %.3f yd in the last 0.5 s |", b, p.bodies[b].bone, round, peak, settle);
        }
        if (print)
            std::printf("\n");
        return roundest;
    }

    /// A running human's legs in a cloak's space (attached at the back, attachment 12 of humanmale (12.1.7) at
    /// (-0.186, 0, 1.616)): hips (0.03, +-0.12, 1.04), knees 0.44 below, feet 0.49 below them (the bones of keys 55 to 60
    /// at rest). The stride (made up for the test): 1.4 strides a second, the thigh 40 degrees either way, the knee folding
    /// up to 90 degrees as the leg goes back (the heel kicked up behind). `t` seconds, `phase` 0 or pi.
    void RunningLeg(float t, float phase, float side, physics::V3 place, std::vector<physics::Obstacle>& out, float radius)
    {
        const float w = 2.0f * kPi * 1.4f * t + phase;
        const float thigh = 40.0f * kPi / 180.0f * std::sin(w);
        const float knee = (15.0f + 75.0f * std::fmax(0.0f, -std::sin(w + 0.6f))) * kPi / 180.0f;
        const V3 hip{0.03f + 0.186f, side * 0.12f, 1.04f - 1.616f};
        const V3 k = Add(hip, {0.44f * std::sin(thigh), 0.05f * side, -0.44f * std::cos(thigh)});
        const V3 f = Add(k, {0.49f * std::sin(thigh - knee), 0.05f * side, -0.49f * std::cos(thigh - knee)});
        out.push_back({Add(place, hip), Add(place, k), radius});
        out.push_back({Add(place, k), Add(place, f), radius});
    }

    /// A cloak on a running human (WXL_PHYSICS_CAPES): 4 s standing, then 3 s at 7 yd/s, 34 frames a second (the
    /// rate seen in play): how deep its moving shapes go into the legs, with its collisions (and the legs, 0.09 of a
    /// leg's length: 0.084 yd) and without; and its cost a frame.
    void RunningCape(const std::filesystem::path& file, const char* name)
    {
        uint32_t bones = 0;
        const std::vector<uint8_t> bytes = Pfdc(file, bones);
        format::phys::Rig rig;
        physics::Prepared p;
        if (bytes.empty() || format::phys::Read(bytes, rig) || physics::Prepare(rig, bones, false, p))
            return;
        float deepest[2] = {}, standing[2] = {}, us[2] = {};
        for (int on = 0; on < 2; ++on)
        {
            physics::Params params = Tuned();
            params.collisions = on == 1;
            std::vector<Pose> animated;
            std::vector<physics::Obstacle> legs;
            physics::State s;
            Carry(p, {}, {}, animated);
            physics::Reset(p, s, animated.data());
            const float dt = 1.0f / 34.0f;
            float x = 0.0f;
            uint64_t ns = 0;
            for (int f = 0; f < 34 * 7; ++f)
            {
                const bool running = f >= 34 * 4;
                if (running)
                    x += 7.0f * dt;
                const float t = running ? (f - 34 * 4) * dt : 0.0f;
                legs.clear();
                RunningLeg(running ? t : 0.0f, running ? 0.0f : 0.0f, 1.0f, {x, 0, 0}, legs, 0.084f);
                RunningLeg(running ? t : 0.0f, running ? kPi : 0.0f, -1.0f, {x, 0, 0}, legs, 0.084f);
                if (!running)
                    for (auto& l : legs) // standing: legs straight down
                        l = {{l.a.x, l.a.y, l.a.z}, {l.b.x, l.b.y, l.b.z}, l.radius};
                Carry(p, {x, 0, 0}, {}, animated);
                const auto t0 = std::chrono::steady_clock::now();
                physics::Advance(p, s, animated.data(), dt, params, legs.data(), uint32_t(legs.size()));
                ns += uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - t0).count());
                const float d = physics::Deepest(p, s, animated.data(), legs.data(), uint32_t(legs.size()));
                (running ? deepest[on] : standing[on]) = std::max(running ? deepest[on] : standing[on], d);
            }
            us[on] = float(double(ns) / 1000.0 / (34 * 7));
        }
        std::printf("     %s on a running human: its moving shapes at most %.3f yd in the legs or each other (%.3f without collisions), "
                    "%.3f standing (%.3f); %.2f us a frame of 1/34 s (%.2f without)\n",
                    name, deepest[1], deepest[0], standing[1], standing[0], us[1], us[0]);
        Check(deepest[1] < 0.03f, std::string(name) + ": running, its moving shapes stay out of the legs (" + std::to_string(deepest[1]) + " yd at most)");
        Check(standing[0] <= 0.0f || standing[1] <= standing[0], std::string(name) + ": standing, no deeper than without collisions");
    }

    /// Does a chain go round its anchor (a helicopter)? A run of 4 s at 7 yd/s, the stride swaying the back, 34 frames a
    /// second: each moving body's centre about its joint's other body, the turns its offset sweeps round its rest
    /// direction (signed, summed) and its largest tilt from it (degrees). Returns the most turns of a body.
    float Spin(const std::filesystem::path& file, physics::Params params, bool print)
    {
        uint32_t bones = 0;
        const std::vector<uint8_t> bytes = Pfdc(file, bones);
        format::phys::Rig rig;
        physics::Prepared p;
        const float ratio = std::getenv("WXL_PHYS_RATIO") ? float(std::atof(std::getenv("WXL_PHYS_RATIO"))) : physics::kMassRatio;
        if (bytes.empty() || format::phys::Read(bytes, rig) || physics::Prepare(rig, bones, false, p, std::getenv("WXL_PHYS_MOTORS") != nullptr, ratio,
                                                                                  std::getenv("WXL_PHYS_FLOOR") ? float(std::atof(std::getenv("WXL_PHYS_FLOOR"))) : physics::kInertiaFloor))
            return -1.0f;
        std::vector<Pose> animated;
        physics::State s;
        Carry(p, {}, {}, animated);
        physics::Reset(p, s, animated.data());
        // Each moving body's joint's other body, its rest offset, a direction across it.
        const size_t n = p.bodies.size();
        std::vector<int> parent(n, -1);
        for (const physics::Joint& j : p.joints)
            parent[j.b] = j.a;
        std::vector<V3> rest(n), across(n);
        std::vector<double> turns(n, 0.0), prev(n, 0.0), tilt(n, 0.0);
        std::vector<double> cone(p.joints.size(), 0.0), gap(p.joints.size(), 0.0);
        for (size_t b = 0; b < n; ++b)
        {
            if (!p.bodies[b].dynamic || parent[b] < 0)
                continue;
            const V3 d = Sub(s.bodies[b].x, s.bodies[size_t(parent[b])].x);
            const float l = Len(d);
            rest[b] = {d.x / l, d.y / l, d.z / l};
            V3 a = std::fabs(rest[b].z) < 0.9f ? V3{0, 0, 1} : V3{1, 0, 0};
            const float k = a.x * rest[b].x + a.y * rest[b].y + a.z * rest[b].z;
            a = {a.x - rest[b].x * k, a.y - rest[b].y * k, a.z - rest[b].z * k};
            const float la = Len(a);
            across[b] = {a.x / la, a.y / la, a.z / la};
        }
        const float dt = 1.0f / 34.0f;
        float x = 0.0f;
        // WXL_PHYS_SPIN_MODE: 0 the swaying run, 1 standing still, 2 a straight run.
        const int mode = std::getenv("WXL_PHYS_SPIN_MODE") ? std::atoi(std::getenv("WXL_PHYS_SPIN_MODE")) : 0;
        for (int f = 0; f < 136; ++f)
        {
            const float t = f * dt;
            x += mode == 1 ? 0.0f : 7.0f * dt;
            const float sw = mode == 0 ? 1.0f : 0.0f;
            float y = sw * 0.05f * std::sin(2.0f * kPi * 1.4f * t), z = sw * 0.03f * std::fabs(std::sin(2.0f * kPi * 1.4f * t));
            // Mode 3: the head's own bob on top of the swaying run (pitch 12 degrees and roll 6 at the stride's
            // frequency, a quarter period apart): a helmet rides the head bone, which the run animation turns.
            Q turn = AboutZ(sw * 0.08f * std::sin(2.0f * kPi * 1.4f * t));
            if (mode == 3)
            {
                const float bob = std::getenv("WXL_PHYS_BOB") ? float(std::atof(std::getenv("WXL_PHYS_BOB"))) : 1.0f;
                const float pitch = bob * 0.21f * std::sin(2.0f * kPi * 2.8f * t), roll = bob * 0.105f * std::cos(2.0f * kPi * 1.4f * t);
                const Q qp{0.0f, std::sin(pitch * 0.5f), 0.0f, std::cos(pitch * 0.5f)}, qr{std::sin(roll * 0.5f), 0.0f, 0.0f, std::cos(roll * 0.5f)};
                turn = physics::Normalize(Mul(Mul(AboutZ(0.08f * std::sin(2.0f * kPi * 1.4f * t)), qp), qr));
                y = 0.05f * std::sin(2.0f * kPi * 1.4f * t);
            }
            Carry(p, {x, y, z}, turn, animated);
            physics::Advance(p, s, animated.data(), dt, params);
            for (size_t b = 0; b < n; ++b)
            {
                if (!p.bodies[b].dynamic || parent[b] < 0)
                    continue;
                const V3 d = Sub(s.bodies[b].x, s.bodies[size_t(parent[b])].x);
                const float l = Len(d);
                const V3 u{d.x / l, d.y / l, d.z / l};
                const V3 r = rest[b], c = across[b];
                const V3 w{r.y * c.z - r.z * c.y, r.z * c.x - r.x * c.z, r.x * c.y - r.y * c.x}; // r x c
                const double cu = u.x * c.x + u.y * c.y + u.z * c.z, wu = u.x * w.x + u.y * w.y + u.z * w.z;
                const double ru = u.x * r.x + u.y * r.y + u.z * r.z;
                tilt[b] = std::fmax(tilt[b], std::acos(std::fmax(-1.0, std::fmin(1.0, ru))) * 180.0 / kPi);
                const double a = std::atan2(wu, cu);
                if (f)
                {
                    double da = a - prev[b];
                    while (da > kPi) da -= 2 * kPi;
                    while (da < -kPi) da += 2 * kPi;
                    // Only while tilted (an azimuth near the axis means nothing).
                    if (std::sqrt(cu * cu + wu * wu) > 0.2)
                        turns[b] += da;
                }
                prev[b] = a;
            }
            // Each joint's frames: the angle between their z axes (its cone) and its anchors' gap.
            for (size_t k = 0; k < p.joints.size(); ++k)
            {
                const physics::Joint& j = p.joints[k];
                const Pose pa = physics::PoseOf(p, s, j.a, animated.data()), pb = physics::PoseOf(p, s, j.b, animated.data());
                const V3 za = physics::Rotate(pa.rotation, physics::Rotate(j.frameA, {0, 0, 1}));
                const V3 zb = physics::Rotate(pb.rotation, physics::Rotate(j.frameB, {0, 0, 1}));
                cone[k] = std::fmax(cone[k], std::acos(std::fmax(-1.0f, std::fmin(1.0f, za.x * zb.x + za.y * zb.y + za.z * zb.z))) * 180.0 / kPi);
                const V3 aa = Add(pa.origin, physics::Rotate(pa.rotation, j.anchorA)), ab = Add(pb.origin, physics::Rotate(pb.rotation, j.anchorB));
                gap[k] = std::fmax(gap[k], Len(Sub(aa, ab)));
            }
        }
        if (print)
        {
            std::printf("     joints:");
            for (size_t k = 0; k < p.joints.size(); ++k)
                std::printf(" %u-%u cone %.0f (of %.0f) gap %.3f |", p.joints[k].a, p.joints[k].b, cone[k], p.joints[k].cone * 180.0 / kPi, gap[k]);
            std::printf("\n");
        }
        float most = 0.0f;
        if (print)
            std::printf("spin %s gravity %.1f, file damping x%.2f, %.0f Hz x%u:", file.filename().string().c_str(), params.gravity,
                        params.bodyDamping, params.stepHz, params.iterations);
        for (size_t b = 0; b < n; ++b)
        {
            if (!p.bodies[b].dynamic || parent[b] < 0)
                continue;
            most = std::fmax(most, float(std::fabs(turns[b]) / (2 * kPi)));
            if (print)
                std::printf(" %zu: %.1f turns, %.0f deg |", b, turns[b] / (2 * kPi), tilt[b]);
        }
        if (print)
            std::printf("\n");
        return most;
    }

    void Cape(const std::filesystem::path& file, const char* name, float tolerance = 0.01f)
    {
        uint32_t bones = 0;
        const std::vector<uint8_t> bytes = Pfdc(file, bones);
        format::phys::Rig rig;
        physics::Prepared p;
        const char* why = bytes.empty() ? "no PFDC" : format::phys::Read(bytes, rig);
        if (!why)
            why = physics::Prepare(rig, bones, false, p, false,
                                   std::getenv("WXL_PHYS_RATIO") ? float(std::atof(std::getenv("WXL_PHYS_RATIO"))) : physics::kMassRatio,
                                   std::getenv("WXL_PHYS_FLOOR") ? float(std::atof(std::getenv("WXL_PHYS_FLOOR"))) : physics::kInertiaFloor);
        Check(!why, std::string(name) + ": prepared (" + (why ? why : std::to_string(p.dynamicBodies) + " moving bodies") + ")");
        if (why)
            return;

        physics::Params params = Tuned();
        std::vector<Pose> animated;
        physics::State s;
        Carry(p, {}, {}, animated);
        physics::Reset(p, s, animated.data());
        // A run: 7 yd/s ahead with turns, a jump, a stop; 60 frames a second for 10 seconds.
        float x = 0.0f, y = 0.0f, z = 0.0f, heading = 0.0f, vz = 0.0f, worstGap = 0.0f;
        bool finite = true;
        uint64_t ns = 0;
        uint32_t steps = 0;
        for (int f = 0; f < 600; ++f)
        {
            const float t = f / 60.0f;
            const float speed = t < 7.0f ? 7.0f : 0.0f;
            heading += (std::sin(t * 1.3f) * 2.0f) / 60.0f;
            x += std::cos(heading) * speed / 60.0f;
            y += std::sin(heading) * speed / 60.0f;
            if (f == 120)
                vz = 8.0f;
            vz -= 19.29f / 60.0f;
            z = std::fmax(0.0f, z + vz / 60.0f);
            if (z == 0.0f)
                vz = 0.0f;
            Carry(p, {x, y, z}, AboutZ(heading), animated);
            const auto t0 = std::chrono::steady_clock::now();
            steps += physics::Advance(p, s, animated.data(), 1.0f / 60.0f, params);
            ns += uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - t0).count());
            worstGap = std::max(worstGap, WorstGap(p, s, animated.data()));
            for (uint32_t b = 0; b < p.bodies.size(); ++b)
            {
                const Pose pose = physics::PoseOf(p, s, b, animated.data());
                finite = finite && std::isfinite(pose.origin.x) && std::isfinite(pose.origin.y) && std::isfinite(pose.origin.z) &&
                         std::isfinite(pose.rotation.w);
            }
        }
        Check(finite, std::string(name) + ": ten seconds of running, turning, jumping and stopping: every pose a number");
        Check(worstGap < tolerance, std::string(name) + ": every joint held within " + std::to_string(tolerance) + " yd (worst gap " +
                                        std::to_string(worstGap) + " yd)");
        std::printf("     %s: %.2f us a frame of 1/60 s (%.1f steps), %u bodies (%u moving), %zu joints\n", name, double(ns) / 1000.0 / 600.0,
                    double(steps) / 600.0, uint32_t(p.bodies.size()), p.dynamicBodies, p.joints.size());
    }
}

namespace
{
    /// Every moving body's pose and velocities, bit for bit.
    bool Same(const physics::State& a, const physics::State& b)
    {
        if (a.bodies.size() != b.bodies.size())
            return false;
        return std::memcmp(a.bodies.data(), b.bodies.data(), a.bodies.size() * sizeof(physics::BodyState)) == 0;
    }

    /// The first moving body's centre about its joint's anchor: the angle (degrees) it leans toward +x from straight
    /// down, after `seconds` at 34 frames a second, standing (speed 0) or running along +x, with `wind` (yd/s, along +x).
    struct Blown
    {
        float angle = 0.0f; ///< + downwind (toward +x), - against
        float swing = 0.0f; ///< its swing in the last second (degrees, max - min)
        physics::State state;
    };
    Blown Blow(const physics::Prepared& p, physics::Params params, float wind, float speed, float seconds, bool passWind = true)
    {
        std::vector<Pose> animated;
        physics::State s;
        Carry(p, {}, {}, animated);
        physics::Reset(p, s, animated.data());
        uint32_t body = 0;
        while (body < p.bodies.size() && !p.bodies[body].dynamic)
            ++body;
        const physics::Joint* joint = nullptr;
        for (const physics::Joint& j : p.joints)
            if (j.b == body && !joint)
                joint = &j;
        const float dt = 1.0f / 34.0f;
        const V3 air{wind, 0.0f, 0.0f};
        float x = 0.0f, lo = 1e9f, hi = -1e9f, angle = 0.0f;
        const int frames = int(seconds * 34.0f);
        for (int f = 0; f < frames; ++f)
        {
            x += speed * dt;
            Carry(p, {x, 0, 0}, {}, animated);
            physics::Advance(p, s, animated.data(), dt, params, nullptr, 0, passWind ? &air : nullptr);
            if (!joint)
                continue;
            const V3 anchor = At(p, s, animated.data(), joint->a, Add(p.bodies[joint->a].rest, joint->anchorA));
            const V3 d = Sub(s.bodies[body].x, anchor);
            angle = std::atan2(d.x, -d.z) * 180.0f / kPi;
            if (f >= frames - 34)
                lo = std::fmin(lo, angle), hi = std::fmax(hi, angle);
        }
        Blown out;
        out.angle = angle;
        out.swing = hi - lo;
        out.state = s;
        return out;
    }

    /// The wind on the made-up pendant (180940's pendant: a capsule 0.55 long, r 0.056, density 1468).
    void Wind()
    {
        physics::Prepared p;
        physics::Prepare(Pendant(), 2, false, p);
        Check(p.hangsFrom.size() == 2 && p.hangsFrom[1] == 0 && p.hangsFrom[0] == -1, "wind: the pendant hangs from the root (its air)");
        Check(p.shapes.size() == 1 && p.shapes[0].windFactor == 1.0f, "wind: its shape's wind factor is its SHP2 0x18 (1 by default)");
        physics::Params still = Tuned();
        physics::Params air = still;
        air.airDensity = 12.0f;
        // No wind, no run's drag: the steps validated before the wind, bit for bit, standing and running.
        for (const float speed : {0.0f, 7.0f})
        {
            const Blown a = Blow(p, still, 0.0f, speed, 3.0f, false), b = Blow(p, air, 0.0f, speed, 3.0f, true),
                        c = Blow(p, air, 0.0f, speed, 3.0f, false);
            Check(Same(a.state, b.state) && Same(a.state, c.state),
                  "wind: still air (0 yd/s, PhysicsRunDrag 0) changes nothing, bit for bit, at " + std::to_string(int(speed)) + " yd/s");
        }
        // A breeze and a gust push it downwind; more for more wind; a density of 0 is no wind.
        const Blown none = Blow(p, still, 5.0f, 0.0f, 6.0f), breeze = Blow(p, air, 5.0f, 0.0f, 6.0f), gust = Blow(p, air, 11.0f, 0.0f, 6.0f),
                    storm = Blow(p, air, 22.0f, 0.0f, 6.0f);
        std::printf("     wind on the pendant (PhysicsAirDensity %.0f): %.1f deg at 5 yd/s, %.1f at 11, %.1f at 22 (density 0: %.1f)\n",
                    air.airDensity, breeze.angle, gust.angle, storm.angle, none.angle);
        Check(std::fabs(none.angle) < 0.01f, "wind: no density, no push");
        Check(breeze.angle > 1.0f && gust.angle > breeze.angle && storm.angle > gust.angle && storm.angle <= 46.0f,
              "wind: pushed downwind, more as it blows harder, held by its cone (" + std::to_string(breeze.angle) + ", " +
                  std::to_string(gust.angle) + ", " + std::to_string(storm.angle) + " deg)");
        // Against the run: with PhysicsRunDrag 0 the air goes with the root (no trail); with 1 the world's still air
        // pulls it back (the drag factor).
        physics::Params drag = air;
        drag.runDrag = 1.0f;
        const Blown run0 = Blow(p, air, 0.0f, 7.0f, 4.0f), run1 = Blow(p, drag, 0.0f, 7.0f, 4.0f), base = Blow(p, still, 0.0f, 7.0f, 4.0f);
        std::printf("     running at 7 yd/s: %.1f deg (PhysicsRunDrag 0), %.1f (1), %.1f before the wind\n", run0.angle, run1.angle,
                    base.angle);
        Check(std::fabs(run0.angle - base.angle) < 0.01f, "wind: PhysicsRunDrag 0: a run trails as before the wind");
        Check(run1.angle < base.angle - 1.0f, "wind: PhysicsRunDrag 1: the run's air pulls it back (" + std::to_string(run1.angle) + " deg)");
        // A storm on a light body: stable, every pose a number.
        physics::Params hard = air;
        hard.airDensity = 100.0f;
        const Blown wild = Blow(p, hard, 60.0f, 0.0f, 4.0f);
        Check(std::isfinite(wild.angle) && std::isfinite(wild.state.bodies[1].x.x) && wild.angle <= 55.0f,
              "wind: 60 yd/s at density 100: every pose a number, within 10 degrees of its 45-degree cone (" + std::to_string(wild.angle) + " deg)");
    }

    /// A cape's first moving body in a steady wind (2, 5, 11 and 22 yd/s) under PhysicsAirDensity (WXL_PHYS_AIR, 12 by
    /// default), and the time a frame with and without it.
    void WindCape(const std::filesystem::path& file, const char* name)
    {
        uint32_t bones = 0;
        const std::vector<uint8_t> bytes = Pfdc(file, bones);
        format::phys::Rig rig;
        physics::Prepared p;
        if (bytes.empty() || format::phys::Read(bytes, rig) || physics::Prepare(rig, bones, true, p))
            return;
        physics::Params params = Tuned();
        params.airDensity = std::getenv("WXL_PHYS_AIR") ? float(std::atof(std::getenv("WXL_PHYS_AIR"))) : 12.0f;
        std::printf("     %s in the wind (density %.1f):", name, params.airDensity);
        float last = 0.0f;
        bool more = true;
        for (const float w : {2.0f, 5.0f, 11.0f, 22.0f})
        {
            const Blown b = Blow(p, params, w, 0.0f, 6.0f);
            std::printf(" %.0f yd/s %.1f deg (swing %.1f);", w, b.angle, b.swing);
            more = more && std::isfinite(b.angle);
            last = b.angle;
        }
        std::printf("\n");
        Check(more && std::isfinite(last), std::string(name) + ": in winds of 2 to 22 yd/s, every pose a number");
        const auto t0 = std::chrono::steady_clock::now();
        Blow(p, params, 5.0f, 0.0f, 10.0f);
        const auto t1 = std::chrono::steady_clock::now();
        Blow(p, Tuned(), 0.0f, 0.0f, 10.0f, false);
        const auto t2 = std::chrono::steady_clock::now();
        std::printf("     %s: %.2f us a frame in a 5 yd/s wind, %.2f without (34 frames a second)\n", name,
                    double(std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count()) / 1000.0 / 340.0,
                    double(std::chrono::duration_cast<std::chrono::nanoseconds>(t2 - t1).count()) / 1000.0 / 340.0);
    }
}

int main(int argc, char** argv)
{
    MadeUp();
    Collisions();
    Motors();
    Wind();
    if (argc > 1 && argv[1][0])
    {
        const std::filesystem::path dir = argv[1];
        for (const char* name : {"cape_special_revendreth_d_01.m2", "cape_special_soulbinder_d_01.m2"})
            if (std::filesystem::exists(dir / name))
            {
                Cape(dir / name, name);
                RunningCape(dir / name, name);
                WindCape(dir / name, name);
                if (std::getenv("WXL_PHYS_PROBE"))
                    Probe(dir / name, name);
                if (std::getenv("WXL_PHYS_CIRCLE"))
                {
                    physics::Params params = Tuned();
                    if (const char* v = std::getenv("WXL_PHYS_DAMP"))
                        params.damping = float(std::atof(v));
                    if (const char* v = std::getenv("WXL_PHYS_BODYDAMP"))
                        params.bodyDamping = float(std::atof(v));
                    params.twistLimits = std::getenv("WXL_PHYS_NOTWIST") == nullptr;
                    Circle(dir / name, name, params, true);
                }
                // Going round after a stop: with its file's damping, every body swings in a line; with 1/s alone (fa8da6c's
                // default) the pendant of 180940 went round (0.40).
                physics::Params old;
                old.damping = 1.0f;
                old.bodyDamping = 0.0f;
                const float now = Circle(dir / name, name, physics::Params{}, false), before = Circle(dir / name, name, old, false);
                Check(now >= 0.0f && now < 0.15f, std::string(name) + ": after a run stops dead, every body swings in a line (roundest " +
                                                      std::to_string(now) + "; " + std::to_string(before) + " with 1/s alone)");
            }
    }
    // Every model with a PFDC chunk under the second folder given (the deployed creatures: Big M.O.M.M.A.'s
    // dronecallerboss, a hinge chain; the Disturbed Kelp's kelpelemental_creature) through the same run.
    // WXL_PHYS_SURVEY: the collision shapes of every model under the second folder, counted (no run; WXL_PHYS_WEIGHTLESS: as
    // PhysicsWeightless on).
    if (argc > 2 && argv[2][0] && std::filesystem::is_directory(argv[2]) && std::getenv("WXL_PHYS_SURVEY"))
    {
        uint64_t files = 0, shapes = 0, moving = 0, pairs = 0, overlaps = 0, withPairs = 0, withOverlaps = 0, boxes = 0;
        for (const auto& entry : std::filesystem::recursive_directory_iterator(argv[2]))
        {
            std::string ext = entry.path().extension().string();
            for (char& c : ext)
                c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            uint32_t bones = 0;
            if (!entry.is_regular_file() || ext != ".m2")
                continue;
            const std::vector<uint8_t> bytes = Pfdc(entry.path(), bones);
            format::phys::Rig rig;
            physics::Prepared p;
            if (bytes.empty() || format::phys::Read(bytes, rig) || physics::Prepare(rig, bones, std::getenv("WXL_PHYS_WEIGHTLESS") != nullptr, p))
                continue;
            ++files;
            shapes += p.shapes.size();
            moving += p.movingShapes.size();
            pairs += p.pairs.size();
            overlaps += p.restOverlaps;
            withPairs += !p.pairs.empty();
            withOverlaps += p.restOverlaps != 0;
            for (const auto& c : p.shapes)
                boxes += c.box;
        }
        std::printf("survey: %llu rigs with a moving body: %llu shapes (%llu boxes or hulls, %llu on moving bodies), %llu pairs kept apart in %llu "
                    "rigs, %llu pairs crossing at rest left out in %llu rigs\n",
                    (unsigned long long)files, (unsigned long long)shapes, (unsigned long long)boxes, (unsigned long long)moving,
                    (unsigned long long)pairs, (unsigned long long)withPairs, (unsigned long long)overlaps, (unsigned long long)withOverlaps);
        return 0;
    }
    if (argc > 2 && argv[2][0] && std::filesystem::is_directory(argv[2]))
        for (const auto& entry : std::filesystem::recursive_directory_iterator(argv[2]))
        {
            std::string ext = entry.path().extension().string();
            for (char& c : ext)
                c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            uint32_t bones = 0;
            if (entry.is_regular_file() && ext == ".m2" && !Pfdc(entry.path(), bones).empty())
                Cape(entry.path(), entry.path().filename().string().c_str());
        }
    // A model of chains (the third argument: helm_plate_raidwarriorethereal_d_01_hu_f.m2): the same run, and
    // through a swaying run with the head's bob its chains hold their joints and do not go round.
    if (argc > 3 && argv[3][0] && std::filesystem::exists(argv[3]))
    {
        const std::filesystem::path chains = argv[3];
        // Its light links between the root and heavy ends: a jump and dead stops part them by 2 to 3 cm at most (25 cm
        // before the inertia floor).
        Cape(chains, chains.filename().string().c_str(), 0.03f);
        // The swaying run with the head's bob (mode 3): turns round its anchor of its most turning body.
        physics::Params params;
#ifdef _WIN32
        _putenv_s("WXL_PHYS_SPIN_MODE", "3");
#endif
        const float turns = Spin(chains, params, false);
        Check(turns >= 0.0f && turns < 1.0f, chains.filename().string() + ": its chains through a run with the head's bob: at most " +
                                                 std::to_string(turns) + " turns round their anchors in 4 s (a helicopter: several)");
    }
    // WXL_PHYS_SPIN=<a model file>: its chains through a swaying run (WXL_PHYS_SPIN_MODE), under WXL_PHYS_BODYDAMP,
    // WXL_PHYS_HZ, WXL_PHYS_ITER, WXL_PHYS_RATIO, WXL_PHYS_FLOOR.
    if (const char* spin = std::getenv("WXL_PHYS_SPIN"))
    {
        physics::Params params = Tuned();
        if (const char* v = std::getenv("WXL_PHYS_BODYDAMP"))
            params.bodyDamping = float(std::atof(v));
        if (const char* v = std::getenv("WXL_PHYS_G"))
            params.gravity = float(std::atof(v));
        Spin(spin, params, true);
    }
    std::printf("%d checks, %d failures\n", g_checks, g_failures);
    return g_failures ? 1 : 0;
}
