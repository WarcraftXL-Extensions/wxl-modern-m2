// SPDX-License-Identifier: GPL-3.0-or-later
// The AnimateMT phase of the native scene animate over a pool of threads (animate/AnimateThreads.hpp).

#include "animate/AnimateThreads.hpp"

#include "animate/AnimateSettings.hpp"

#include "wxl/Common.hpp"
#include "wxl/Log.hpp"
#include "wxl/offsets/CM2Model.hpp"

#include <windows.h>
#include <intrin.h>

namespace wxl_modern_m2::animate::threads
{
    namespace
    {
        namespace off = ::wxl::offsets;

        /// Fewer models than this in a scene: the main thread animates them alone (waking workers costs more).
        constexpr uint32_t kMinPooled = 16;

        /// Never freed: its workers sleep until the process ends (the core does not unload a started extension).
        pool::Pool* g_pool = nullptr;
        bool g_toldFirst = false;

        uint32_t ChunkFor(uint32_t count, uint32_t threads)
        {
            const uint32_t chunk = count / (threads * 8);
            return chunk < 1 ? 1 : chunk > 4 ? 4 : chunk;
        }

        /// AnimateTextureTransformsMT's static pivot, as its first use sets it (Wow.exe 0x0082D72C-0x0082D74A): the
        /// values, then the guard's bit 0. False where the address is not the client's (the SDK's fake host maps
        /// nothing there).
        bool SetPivot()
        {
            volatile bool set = false;
            WXL_SEH_TRY(::wxl::seh::Catch::Any)
            {
                volatile long* guard = reinterpret_cast<volatile long*>(off::CM2Model::s_textureTransformPivotGuard);
                if (!(*guard & 1))
                {
                    volatile float* pivot = reinterpret_cast<volatile float*>(off::CM2Model::s_textureTransformPivot);
                    pivot[0] = 0.5f;
                    pivot[1] = 0.5f;
                    pivot[2] = 0.0f;
                    _InterlockedOr(guard, 1);
                }
                set = true;
            }
            WXL_SEH_EXCEPT
            {
                set = false;
            }
            return set;
        }
    }

    bool Install(const ModernM2AnimateSettings& settings, bool sceneNative)
    {
        const int setting = settings.AnimateThreads;
        const uint32_t cores = pool::PhysicalCores();
        const uint32_t wanted = setting < 0 ? pool::AutoWorkers(cores) : static_cast<uint32_t>(setting);
        if (!wanted)
        {
            wxl::Log::Info("animation pool: AnimateThreads {}: the client's own M2 worker ({} cores)", setting, cores);
            return true;
        }
        if (!sceneNative)
        {
            wxl::Log::Warn("animation pool: the native CM2Scene::Animate is not in: the client's own M2 worker");
            return false;
        }
        if (!SetPivot())
        {
            wxl::Log::Warn("animation pool: AnimateTextureTransformsMT's pivot (CM2Model::s_textureTransformPivot) is not "
                           "writable: the client's own M2 worker");
            return false;
        }
        auto* made = new pool::Pool();
        const uint32_t started = made->Start(wanted);
        if (!started)
        {
            delete made;
            wxl::Log::Warn("animation pool: no worker thread could be started: the client's own M2 worker");
            return false;
        }
        g_pool = made;
        wxl::Log::Info("animation pool: the AnimateMT phase on {} worker threads and the main thread, in place of the "
                       "client's M2 worker ({} cores, AnimateThreads {})",
                       started, cores, setting);
        return true;
    }

    bool On() { return g_pool != nullptr; }

    void Run(pool::ItemFn item, void* context, uint32_t count)
    {
        if (!g_pool || count < kMinPooled)
        {
            for (uint32_t i = 0; i < count; ++i)
                item(context, i);
            return;
        }
        const uint32_t workers = g_pool->Workers();
        g_pool->Run(item, context, count, ChunkFor(count, workers + 1));
        if (!g_toldFirst)
        {
            g_toldFirst = true;
            const pool::Stats& stats = g_pool->LastStats();
            wxl::Log::Info("animation pool: the first scene of {} models went to {} workers ({} joined) and the main thread "
                           "({} of them)",
                           count, workers, stats.joined, stats.items[0]);
        }
    }
}
