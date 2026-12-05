// SPDX-License-Identifier: GPL-3.0-or-later
// The bone poses another extension gives a model (native/BonePoses.hpp). Values written from two operations or more
// are computed in double and rounded once to single.

#include "native/BonePoses.hpp"

#include "wxl/BonePose.hpp"
#include "wxl/Log.hpp"

#include <algorithm>
#include <cstddef>

namespace wxl_modern_m2::native::bonepose
{
    namespace
    {
        using client::C3Vector;
        using client::C44Matrix;

        /// One row of a matrix's 3x3 part.
        struct Row
        {
            float x, y, z;
        };

        /// The row r times the pose's matrix m (rows a, b, c, three floats each).
        Row Times(const Row& r, const float* m)
        {
            const double x = r.x, y = r.y, z = r.z;
            return {static_cast<float>(x * m[0] + y * m[3] + z * m[6]), static_cast<float>(x * m[1] + y * m[4] + z * m[7]),
                    static_cast<float>(x * m[2] + y * m[5] + z * m[8])};
        }
    }

    bool Use(const WXL_BonePoseApi* api)
    {
        const bool usable = api && api->structSize >= offsetof(WXL_BonePoseApi, Pose) + sizeof(api->Pose) && api->Pose;
        g_provider.store(usable ? api : nullptr, std::memory_order_release);
        if (usable)
            wxl::Log::Info("bone poses: {} found: each model's bones take its poses in their animation pass", WXL_BONE_POSE_API_NAME);
        else if (api)
            wxl::Log::Warn("bone poses: {} holds no Pose (a table of {} bytes): not asked", WXL_BONE_POSE_API_NAME, api->structSize);
        return usable;
    }

    Poses::Poses(const WXL_BonePoseApi& api, const void* model, uint32_t boneCount, uint32_t time)
    {
        WXL_BonePoseRequest request = wxl::BonePose::Make(model, boneCount, time, m_entries, kCapacity);
        if (!wxl::BonePose(&api).Pose(request))
            return;
        const uint32_t written = request.count < kCapacity ? request.count : kCapacity;
        for (uint32_t i = 0; i < written; ++i)
            if (m_entries[i].bone < boneCount)
                m_order[m_count++] = (static_cast<uint32_t>(m_entries[i].bone) << 16) | i;
        std::sort(m_order, m_order + m_count);
    }

    const WXL_BonePoseEntry* Poses::Next(uint32_t bone)
    {
        while (m_at < m_count && (m_order[m_at] >> 16) < bone)
            ++m_at;
        const WXL_BonePoseEntry* last = nullptr;
        for (; m_at < m_count && (m_order[m_at] >> 16) == bone; ++m_at)
            last = &m_entries[m_order[m_at] & 0xFFFFu];
        return last;
    }

    void Replace(C44Matrix& local, const C3Vector& pivot, const WXL_BonePoseEntry& pose)
    {
        const float* m = pose.m;
        local.a0 = m[0], local.a1 = m[1], local.a2 = m[2], local.a3 = 0.0f;
        local.b0 = m[3], local.b1 = m[4], local.b2 = m[5], local.b3 = 0.0f;
        local.c0 = m[6], local.c1 = m[7], local.c2 = m[8], local.c3 = 0.0f;
        // The pivot p kept in place by the turn, then moved by d: p + d - p x M.
        const double px = pivot.x, py = pivot.y, pz = pivot.z;
        local.d0 = static_cast<float>(px + pose.d[0] - (px * m[0] + py * m[3] + pz * m[6]));
        local.d1 = static_cast<float>(py + pose.d[1] - (px * m[1] + py * m[4] + pz * m[7]));
        local.d2 = static_cast<float>(pz + pose.d[2] - (px * m[2] + py * m[5] + pz * m[8]));
        local.d3 = 1.0f;
    }

    void Rotate(C44Matrix& local, const WXL_BonePoseEntry& pose)
    {
        const Row a = Times({local.a0, local.a1, local.a2}, pose.m);
        const Row b = Times({local.b0, local.b1, local.b2}, pose.m);
        const Row c = Times({local.c0, local.c1, local.c2}, pose.m);
        const Row d = Times({local.d0, local.d1, local.d2}, pose.m);
        local.a0 = a.x, local.a1 = a.y, local.a2 = a.z;
        local.b0 = b.x, local.b1 = b.y, local.b2 = b.z;
        local.c0 = c.x, local.c1 = c.y, local.c2 = c.z;
        local.d0 = d.x, local.d1 = d.y, local.d2 = d.z;
    }
}
