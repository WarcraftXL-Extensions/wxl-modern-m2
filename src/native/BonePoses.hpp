// SPDX-License-Identifier: GPL-3.0-or-later
// The bone poses another extension gives a model (the wxl.m2.bone-pose service, wxl/BonePose.hpp). Its provider is
// found once at load (Use); each animation pass asks it once for a model, before the bone walk (Poses), and the walk
// meets the entries in bone order. A posed bone's local transform is the pose's (Replace), or the tracks' then the
// pose's (Rotate, and the translation added by the walk). Without a provider the walk reads one pointer a model and
// nothing else. Nothing here calls the client.

#pragma once

#include "client/Types.hpp"

#include "wxl/abi/BonePose.h"

#include <atomic>
#include <cstdint>

namespace wxl_modern_m2::native::bonepose
{
    /// The provider, null without one: written at load (Use), read by the animation workers.
    inline std::atomic<const WXL_BonePoseApi*> g_provider{nullptr};

    /// The provider the next passes ask, null for none; a table too short to hold Pose, or without it, counts as none.
    /// Returns whether it is used.
    bool Use(const WXL_BonePoseApi* api);

    /// The provider the passes ask now, null without one.
    inline const WXL_BonePoseApi* Provider() { return g_provider.load(std::memory_order_acquire); }

    /// The entries one model's pass holds: the request's capacity.
    inline constexpr uint32_t kCapacity = 256;

    /// One model's poses for one pass: asked once, then met bone by bone in increasing order.
    class Poses
    {
    public:
        /// Asks `api` once for the poses of `model` (`boneCount` bones, the scene's time `time` in milliseconds).
        Poses(const WXL_BonePoseApi& api, const void* model, uint32_t boneCount, uint32_t time);

        /// The entries kept: those the provider wrote, at most kCapacity, but for the bones past the bone count.
        uint32_t Count() const { return m_count; }

        /// Bone `bone`'s entry (the provider's last for that bone), null when it is not posed. Asked for bones in
        /// increasing order: an earlier bone is not found again.
        const WXL_BonePoseEntry* Next(uint32_t bone);

    private:
        WXL_BonePoseEntry m_entries[kCapacity];
        uint32_t m_order[kCapacity]; ///< bone << 16 | entry index, sorted: by bone, then in the provider's order
        uint32_t m_count = 0;
        uint32_t m_at = 0;
    };

    /// A replacing pose's local transform: the pose's matrix turned about the bone's pivot `pivot`, then moved by the
    /// pose's translation.
    void Replace(client::C44Matrix& local, const client::C3Vector& pivot, const WXL_BonePoseEntry& pose);

    /// An additive pose after the tracks: `local` (the tracks' rotation, scale and procedural transform, before the
    /// pivot and translation are applied) times the pose's matrix.
    void Rotate(client::C44Matrix& local, const WXL_BonePoseEntry& pose);
}
