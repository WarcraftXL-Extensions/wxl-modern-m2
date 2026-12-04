// SPDX-License-Identifier: GPL-3.0-or-later
// The model scene's Animate timed part by part (render/SceneStats.hpp).

#include "render/SceneStats.hpp"

#include "wxl/Log.hpp"

#include <windows.h>

#include <cstdio>
#include <string>

namespace wxl_modern_m2::render::scenestats
{
    namespace
    {
        /// A frame whose Animate takes more than this is a slow one (chosen by measurement: standing in the city its p95
        /// is 2.4 ms, in the frame profile's "m2 scene").
        constexpr double kSlowMs = 6.0;

        struct Sum
        {
            uint64_t frames = 0, part[kParts] = {}, inner[kInners] = {};
            void Add(const Frame& f)
            {
                ++frames;
                for (uint32_t p = 0; p < kParts; ++p)
                    part[p] += f.part[p];
                for (uint32_t i = 0; i < kInners; ++i)
                    inner[i] += f.inner[i];
            }
            uint64_t Total() const
            {
                uint64_t t = 0;
                for (uint64_t p : part)
                    t += p;
                return t;
            }
        };
        struct Minute
        {
            Sum all, slow, worst;
            uint64_t models = 0, elements = 0, combinable = 0, runs = 0, inRuns = 0;
            uint64_t skins[2] = {}, skinTicks[2] = {}, skinWorst[2] = {};   ///< opened, prepared
            uint64_t putOff = 0;
        } g_minute;

        double g_usPerTick = 0.0;
        uint64_t g_slowTicks = 0, g_since = 0;

        /// The counter's rate, against QueryPerformanceCounter over two milliseconds.
        void Calibrate()
        {
            LARGE_INTEGER hz, a, b;
            QueryPerformanceFrequency(&hz);
            QueryPerformanceCounter(&a);
            const uint64_t t0 = __rdtsc();
            const LONGLONG span = hz.QuadPart / 500;
            do {
                QueryPerformanceCounter(&b);
            } while (b.QuadPart - a.QuadPart < span);
            const uint64_t t1 = __rdtsc();
            const double us = static_cast<double>(b.QuadPart - a.QuadPart) * 1.0e6 / static_cast<double>(hz.QuadPart);
            g_usPerTick = t1 > t0 ? us / static_cast<double>(t1 - t0) : 0.0;
            g_slowTicks = g_usPerTick > 0.0 ? static_cast<uint64_t>(kSlowMs * 1000.0 / g_usPerTick) : ~0ull;
        }

        std::string Parts(const Sum& s)
        {
            const double f = s.frames ? static_cast<double>(s.frames) : 1.0;
            const auto ms = [&](uint64_t ticks) { return static_cast<double>(ticks) * g_usPerTick / 1000.0 / f; };
            char text[512];
            std::snprintf(text, sizeof text,
                          "%.3f ms: the levels' frame %.3f, AnimateMT and the pool's wait %.3f, AnimateST %.3f, the models' lighting "
                          "%.3f, the draw list %.3f (of it IsDrawable %.3f, the levels' choice %.3f), the particles' list %.3f, the "
                          "runs' grouping %.3f, the passes' sorts %.3f",
                          ms(s.Total()), ms(s.part[kLevelsFrame]), ms(s.part[kAnimateMT]), ms(s.part[kAnimateST]), ms(s.part[kLighting]),
                          ms(s.part[kList]), ms(s.inner[kDrawable]), ms(s.inner[kChoice]), ms(s.part[kParticles]), ms(s.part[kRuns]),
                          ms(s.part[kSorts]));
            return text;
        }

        void Tell()
        {
            const uint64_t now = GetTickCount64();
            if (!g_since)
                g_since = now;
            if (now - g_since < 60000)
                return;
            g_since = now;
            const Minute m = g_minute;
            g_minute = {};
            if (!m.all.frames)
                return;
            const double f = static_cast<double>(m.all.frames);
            wxl::Log::Info("model scene (the last minute, {} frames; the world's CM2Scene::Animate, a frame): {}; {:.0f} models listed, "
                           "{:.0f} elements, {:.0f} combinable batches, {:.1f} instanced runs of {:.1f} batches (DrawStats)",
                           m.all.frames, Parts(m.all), m.models / f, m.elements / f, m.combinable / f, m.runs / f, m.inRuns / f);
            wxl::Log::Info("model scene, slow frames (past {} ms): {} of {}; a slow frame: {}", kSlowMs, m.slow.frames, m.all.frames,
                           m.slow.frames ? Parts(m.slow) : std::string("none"));
            wxl::Log::Info("model scene, the slowest frame: {}", Parts(m.worst));
            const auto ms = [&](uint64_t ticks) { return static_cast<double>(ticks) * g_usPerTick / 1000.0; };
            wxl::Log::Info("model scene, distance skins: {} files opened on the main thread, {:.1f} ms in all, {:.3f} ms the slowest; {} "
                           "prepared, {:.1f} ms in all, {:.3f} ms the slowest (inside the levels' choice); {} asks left to a later "
                           "frame (LodOpenBudget)",
                           m.skins[0], ms(m.skinTicks[0]), ms(m.skinWorst[0]), m.skins[1], ms(m.skinTicks[1]), ms(m.skinWorst[1]), m.putOff);
        }
    }

    double UsPerTick() { return g_usPerTick; }

    void Configure(bool on)
    {
        // Measured even off: LodOpenBudget counts in the processor's ticks.
        if (!g_usPerTick)
            Calibrate();
        g_on = on && g_usPerTick > 0.0;
        if (g_on)
            wxl::Log::Info("model scene: the world's CM2Scene::Animate timed part by part on every frame, a minute's lines \"model "
                           "scene\", the frames past {} ms summed apart (DrawStats)", kSlowMs);
    }

    void End(uint32_t models, uint32_t elements, uint32_t combinable, uint32_t runs, uint32_t inRuns)
    {
        if (!g_frame.on)
            return;
        g_frame.on = false;
        Sum one;
        one.Add(g_frame);
        g_minute.all.Add(g_frame);
        if (one.Total() > g_slowTicks)
            g_minute.slow.Add(g_frame);
        if (one.Total() > g_minute.worst.Total())
            g_minute.worst = one;
        g_minute.models += models, g_minute.elements += elements, g_minute.combinable += combinable;
        g_minute.runs += runs, g_minute.inRuns += inRuns;
        Tell();
    }

    void NotePutOff()
    {
        if (g_on)
            ++g_minute.putOff;
    }

    void NoteSkin(bool prepared, uint64_t t0)
    {
        if (!t0 || !g_on)
            return;
        const uint64_t spent = __rdtsc() - t0;
        const uint32_t k = prepared ? 1 : 0;
        ++g_minute.skins[k];
        g_minute.skinTicks[k] += spent;
        if (spent > g_minute.skinWorst[k])
            g_minute.skinWorst[k] = spent;
    }
}
