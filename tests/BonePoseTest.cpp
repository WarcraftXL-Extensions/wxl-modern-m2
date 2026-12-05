// SPDX-License-Identifier: GPL-3.0-or-later
// The bone poses another extension gives a model (native/BonePoses.hpp), device-free, with a made-up provider: none
// asked without one or with a table too short; the request it is given; its entries met in bone order (the last of a
// bone, those past the model's bones left out, no more than the room); a replacing and an additive pose's transform.

#include "Check.hpp"

#include "native/BonePoses.hpp"

#include <cstring>
#include <vector>

namespace
{
    using namespace wxl_modern_m2::client;
    namespace bonepose = wxl_modern_m2::native::bonepose;

    /// What the made-up provider writes, and what it was asked.
    std::vector<WXL_BonePoseEntry> g_answer;
    uint32_t g_extraCount = 0; ///< added to the count it reports (a provider that claims more than the room)
    uint32_t g_calls = 0;
    WXL_BonePoseRequest g_seen{};

    WXL_BonePoseEntry Entry(uint16_t bone, float tag)
    {
        WXL_BonePoseEntry e;
        std::memset(&e, 0, sizeof e);
        e.bone = bone;
        e.m[0] = e.m[4] = e.m[8] = 1.0f;
        e.d[0] = tag;
        return e;
    }

    uint32_t __cdecl FakePose(WXL_BonePoseRequest* request)
    {
        ++g_calls;
        g_seen = *request;
        uint32_t n = 0;
        for (const WXL_BonePoseEntry& e : g_answer)
        {
            if (n == request->capacity)
                break;
            std::memcpy(reinterpret_cast<uint8_t*>(request->entries) + size_t(n) * request->entrySize, &e, sizeof e);
            ++n;
        }
        request->count = n ? n + g_extraCount : 0;
        return request->count;
    }

    const WXL_BonePoseApi kFake = {sizeof(WXL_BonePoseApi), WXL_BONE_POSE_API_VERSION, &FakePose};
    const WXL_BonePoseApi kShort = {8, WXL_BONE_POSE_API_VERSION, &FakePose};

    bool Near(float a, float b) { return a - b < 1e-6f && b - a < 1e-6f; }
}

int main()
{
    // No provider: none to ask. A table too short to hold Pose, or without it: none either.
    CHECK(!bonepose::Use(nullptr) && !bonepose::Provider());
    CHECK(!bonepose::Use(&kShort) && !bonepose::Provider());
    const WXL_BonePoseApi noPose = {sizeof(WXL_BonePoseApi), WXL_BONE_POSE_API_VERSION, nullptr};
    CHECK(!bonepose::Use(&noPose) && !bonepose::Provider());
    CHECK(bonepose::Use(&kFake) && bonepose::Provider() == &kFake);

    // The request: the model, its bones, the scene's time, the room and its stride.
    int model = 0;
    g_answer = {Entry(7, 1.0f), Entry(2, 2.0f), Entry(7, 3.0f), Entry(12, 4.0f), Entry(0, 5.0f)};
    {
        bonepose::Poses poses(kFake, &model, 10, 1234);
        CHECK(g_calls == 1);
        CHECK(g_seen.structSize == sizeof(WXL_BonePoseRequest) && g_seen.entrySize == sizeof(WXL_BonePoseEntry));
        CHECK(g_seen.model == &model && g_seen.boneCount == 10 && g_seen.time == 1234);
        CHECK(g_seen.capacity == bonepose::kCapacity && g_seen.entries && g_seen.count == 0);

        // In bone order: bone 12 is past the model's 10 bones, bone 7's last entry wins.
        CHECK(poses.Count() == 4);
        const WXL_BonePoseEntry* e0 = poses.Next(0);
        CHECK(e0 && e0->bone == 0 && e0->d[0] == 5.0f);
        CHECK(!poses.Next(1));
        const WXL_BonePoseEntry* e2 = poses.Next(2);
        CHECK(e2 && e2->d[0] == 2.0f);
        CHECK(!poses.Next(3) && !poses.Next(6));
        const WXL_BonePoseEntry* e7 = poses.Next(7);
        CHECK(e7 && e7->bone == 7 && e7->d[0] == 3.0f);
        CHECK(!poses.Next(8) && !poses.Next(9));
        // An earlier bone is not found again.
        CHECK(!poses.Next(2));
    }

    // A model the provider does not pose: nothing kept.
    g_answer.clear();
    {
        bonepose::Poses poses(kFake, &model, 10, 0);
        CHECK(poses.Count() == 0 && !poses.Next(0) && !poses.Next(7));
    }

    // A provider that claims more than the room: no more than the room kept.
    for (uint32_t i = 0; i < bonepose::kCapacity + 4; ++i)
        g_answer.push_back(Entry(static_cast<uint16_t>(i), float(i)));
    g_extraCount = 10;
    {
        bonepose::Poses poses(kFake, &model, 1000, 0);
        CHECK(poses.Count() == bonepose::kCapacity);
        const WXL_BonePoseEntry* last = poses.Next(bonepose::kCapacity - 1);
        CHECK(last && last->d[0] == float(bonepose::kCapacity - 1));
        CHECK(!poses.Next(bonepose::kCapacity));
    }
    g_extraCount = 0;

    // Replacing: a quarter turn about z (a -> b, b -> -a) about the pivot (1, 0, 0), then moved by d: the pivot ends at
    // p + d, the matrix is the pose's.
    WXL_BonePoseEntry turn = Entry(0, 0.0f);
    std::memset(turn.m, 0, sizeof turn.m);
    turn.m[1] = 1.0f, turn.m[3] = -1.0f, turn.m[8] = 1.0f;
    turn.d[0] = 0.5f, turn.d[1] = 0.25f, turn.d[2] = -1.0f;
    C44Matrix local;
    std::memset(&local, 0x7F, sizeof local);
    const C3Vector pivot = {1.0f, 0.0f, 0.0f};
    bonepose::Replace(local, pivot, turn);
    CHECK(local.a0 == 0.0f && local.a1 == 1.0f && local.b0 == -1.0f && local.b1 == 0.0f && local.c2 == 1.0f);
    CHECK(local.a3 == 0.0f && local.b3 == 0.0f && local.c3 == 0.0f && local.d3 == 1.0f);
    // The pivot through the matrix: p x M + d_row = p + d.
    const float px = pivot.x * local.a0 + pivot.y * local.b0 + pivot.z * local.c0 + local.d0;
    const float py = pivot.x * local.a1 + pivot.y * local.b1 + pivot.z * local.c1 + local.d1;
    const float pz = pivot.x * local.a2 + pivot.y * local.b2 + pivot.z * local.c2 + local.d2;
    CHECK(Near(px, 1.5f) && Near(py, 0.25f) && Near(pz, -1.0f));

    // Additive: the tracks' scale of 2 and a procedural translation, then the turn: every row turned, the scale kept.
    std::memset(&local, 0, sizeof local);
    local.a0 = local.b1 = local.c2 = 2.0f;
    local.d0 = 1.0f;
    local.d3 = 1.0f;
    bonepose::Rotate(local, turn);
    CHECK(local.a0 == 0.0f && local.a1 == 2.0f && local.b0 == -2.0f && local.b1 == 0.0f && local.c2 == 2.0f);
    CHECK(local.d0 == 0.0f && local.d1 == 1.0f && local.d2 == 0.0f && local.d3 == 1.0f);

    // Back to none: the passes ask nobody.
    CHECK(!bonepose::Use(nullptr) && !bonepose::Provider());

    std::printf("%s (%d failure(s))\n", g_failures ? "FAILED" : "ok", g_failures);
    return g_failures ? 1 : 0;
}
