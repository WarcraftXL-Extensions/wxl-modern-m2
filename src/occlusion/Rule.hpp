// SPDX-License-Identifier: GPL-3.0-or-later
// Which doodads may be left out of the frame, with no client: the rule over a doodad's state (a model with particles,
// ribbons or lights shows beyond its bounds and is always kept; one the scene's check found seen not long ago is kept
// for a while), its box from its bounding sphere, and the camera the client draws the world with. The client side
// (occlusion/Doodads.cpp) feeds them.

#pragma once

#include <cstdint>
#include <iterator>
#include <unordered_map>

namespace wxl_modern_m2::occlusion
{
    enum class Verdict : uint8_t
    {
        Hidden,   ///< surely hidden: left out of the frame
        Off,      ///< the occlusion is off
        Unknown,  ///< no occlusion this frame (no snapshot yet, a camera that jumped, no scene)
        NoModel,  ///< no model, or its file not read yet
        Effects,  ///< particles, ribbons or lights: they show past the model's bounds
        Missed,   ///< the scene's check found it seen while called hidden not long ago: kept for a while
        Seen,     ///< the test says it may be seen
        Count
    };

    struct Inputs
    {
        bool enabled = false, ready = false, model = false, effects = false, missed = false;
        bool hidden = false; ///< the scene's answer (asked only when everything else allows)
    };

    inline bool Testable(const Inputs& in) { return in.enabled && in.ready && in.model && !in.effects && !in.missed; }

    inline Verdict Decide(const Inputs& in)
    {
        if (!in.enabled) return Verdict::Off;
        if (!in.ready) return Verdict::Unknown;
        if (!in.model) return Verdict::NoModel;
        if (in.effects) return Verdict::Effects;
        if (in.missed) return Verdict::Missed;
        return in.hidden ? Verdict::Hidden : Verdict::Seen;
    }

    /// The box around a bounding sphere, `margin` yards wider.
    inline void SphereBox(const float centre[3], float radius, float margin, float min[3], float max[3])
    {
        const float r = (radius > 0.0f ? radius : 0.0f) + margin;
        for (int k = 0; k < 3; ++k) min[k] = centre[k] - r, max[k] = centre[k] + r;
    }

    /// Doodads the check found seen, kept for `kFrames` frames from the last miss.
    class Missed
    {
    public:
        static constexpr uint32_t kFrames = 120;
        void Note(uint32_t key, uint32_t frame) { m_until[key] = frame + kFrames; }
        bool Has(uint32_t key, uint32_t frame) const
        {
            const auto it = m_until.find(key);
            return it != m_until.end() && static_cast<int32_t>(it->second - frame) > 0;
        }
        void Expire(uint32_t frame)
        {
            for (auto it = m_until.begin(); it != m_until.end();)
                it = static_cast<int32_t>(it->second - frame) > 0 ? std::next(it) : m_until.erase(it);
        }
        size_t Size() const { return m_until.size(); }

    private:
        std::unordered_map<uint32_t, uint32_t> m_until;
    };

    /// The world into view space as the client draws the world: the camera's position taken off (the world matrices of
    /// CWorldScene::RenderMapObjDefGroups, 0x007964A0, and of the terrain), then the view (the device's GxXform_View).
    inline void WorldToView(const float view[16], const float camera[3], float out[16])
    {
        for (int i = 0; i < 12; ++i) out[i] = view[i];
        for (int c = 0; c < 4; ++c)
            out[12 + c] = view[12 + c] - (camera[0] * view[c] + camera[1] * view[4 + c] + camera[2] * view[8 + c]);
    }
}
