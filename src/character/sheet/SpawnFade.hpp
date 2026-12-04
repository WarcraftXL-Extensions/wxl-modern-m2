// SPDX-License-Identifier: GPL-3.0-or-later
// Smooth spawn fade-in for character models whose skin sheet is composed asynchronously by the native renderer:
// holds alpha at 0 for a brief grace window while the GPU finishes composing the first sheet (keeping body and
// all attached gear hidden together), then eases alpha 0 -> 1 over 280 ms in the blended pass.

#pragma once

#include <atomic>
#include <chrono>
#include <cstdint>
#include <mutex>
#include <unordered_map>

namespace wxl_modern_m2::character::spawnfade
{
    namespace detail
    {
        using Clock = std::chrono::steady_clock;

        struct State
        {
            std::mutex mutex;
            std::unordered_map<const void*, Clock::time_point> active;
            std::atomic<uint32_t> count{0};
        };

        inline State& Get()
        {
            static State s;
            return s;
        }
    } // namespace detail

    inline constexpr float kHoldMs = 35.0f;
    inline constexpr float kFadeMs = 280.0f;

    /// Begins a smooth spawn fade-in for a newly composed character model.
    inline void Start(const void* model)
    {
        if (!model)
            return;
        auto& s = detail::Get();
        std::lock_guard<std::mutex> lock(s.mutex);
        s.active[model] = detail::Clock::now();
        s.count.store(static_cast<uint32_t>(s.active.size()), std::memory_order_release);
    }

    /// Removes a model from the fade table (called when its component is freed).
    inline void Cancel(const void* model)
    {
        if (!model)
            return;
        auto& s = detail::Get();
        if (s.count.load(std::memory_order_acquire) == 0)
            return;
        std::lock_guard<std::mutex> lock(s.mutex);
        if (s.active.erase(model))
            s.count.store(static_cast<uint32_t>(s.active.size()), std::memory_order_release);
    }

    /// Returns the current [0, 1] alpha multiplier for `model` (lock-free fast path when no models are fading).
    inline float Factor(const void* model)
    {
        auto& s = detail::Get();
        if (!model || s.count.load(std::memory_order_acquire) == 0)
            return 1.0f;
        std::lock_guard<std::mutex> lock(s.mutex);
        const auto it = s.active.find(model);
        if (it == s.active.end())
            return 1.0f;
        const float ms = std::chrono::duration<float, std::milli>(detail::Clock::now() - it->second).count();
        if (ms < kHoldMs)
            return 0.0f;
        if (ms >= kHoldMs + kFadeMs)
        {
            s.active.erase(it);
            s.count.store(static_cast<uint32_t>(s.active.size()), std::memory_order_release);
            return 1.0f;
        }
        const float t = (ms - kHoldMs) / kFadeMs;
        return t * t * (3.0f - 2.0f * t);
    }
} // namespace wxl_modern_m2::character::spawnfade
