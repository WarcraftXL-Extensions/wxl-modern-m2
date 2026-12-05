// SPDX-License-Identifier: GPL-3.0-or-later
// A wearer's legs for the physics hooks (physics/PhysicsDetail.hpp): the bone chains from its foot attachments up to the
// pelvis, found once for each shared model and kept.

#include "physics/PhysicsDetail.hpp"

#include "wxl/Log.hpp"

#include <algorithm>
#include <cstring>
#include <memory>
#include <mutex>
#include <shared_mutex>
#include <string>
#include <vector>

namespace wxl_modern_m2::physics::detail
{
    using namespace wxl_modern_m2::client;

    namespace
    {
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
}
