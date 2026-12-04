// SPDX-License-Identifier: GPL-3.0-or-later
// A ribbon drawn as a cubic between each two edges, as retail draws it (render/RibbonCurve.hpp).

#include "render/RibbonCurve.hpp"

#include "gen/Types.gen.hpp"
#include "native/Newer.hpp"
#include "render/RibbonSpline.hpp"

#include "wxl/Hook.hpp"
#include "wxl/Log.hpp"
#include "wxl/offsets/CRibbonEmitter.hpp"

#include <windows.h>

#include <cstdint>
#include <unordered_set>
#include <vector>

namespace wxl_modern_m2::render::ribboncurve
{
    using namespace wxl_modern_m2::gen;

    namespace
    {
        /// The points a draw takes at most: the client's indices are 16 bits (two vertices a point).
        constexpr uint32_t kMostPoints = 0x7FFF;

        int g_mode = 1;
        uint32_t g_steps = 4;
        bool g_told = false;

        /// The draw in progress (CM2SceneRender::DrawRibbon, the main thread).
        struct Current
        {
            bool curve = false;
            const CM2Model* model = nullptr;
            const CM2Scene* scene = nullptr;
            uint32_t frame = 0, index = 0;
        };
        Current g_current;

        std::vector<Vertex> g_points;
        std::vector<uint16_t> g_indices;

        // --- the measure: a frame is a scene's frame stamp; logged every 20 s while ribbons are drawn ---

        LARGE_INTEGER g_rate{};
        double Us(int64_t ticks) { return g_rate.QuadPart ? static_cast<double>(ticks) * 1.0e6 / static_cast<double>(g_rate.QuadPart) : 0.0; }
        struct Measure
        {
            uint64_t frames = 0, draws = 0, curved = 0, edges = 0, points = 0;
            int64_t draw = 0, build = 0, most = 0;   ///< ticks: every draw (curve built and drawn), the builds, the dearest frame
        };
        Measure g_measure;
        const CM2Scene* g_frameScene = nullptr;
        uint32_t g_frameStamp = 0;
        int64_t g_frameTicks = 0;
        uint64_t g_since = 0;

        void CloseFrame()
        {
            if (!g_frameScene)
                return;
            ++g_measure.frames;
            if (g_frameTicks > g_measure.most)
                g_measure.most = g_frameTicks;
            g_frameTicks = 0;
            g_frameScene = nullptr;
        }

        void Tell(bool force)
        {
            const uint64_t now = GetTickCount64();
            if (!g_since)
                g_since = now;
            if (!force && now - g_since < 20000)
                return;
            CloseFrame();
            const double seconds = static_cast<double>(now - g_since) / 1000.0;
            g_since = now;
            const Measure m = g_measure;
            g_measure = {};
            if (!m.draws)
                return;
            const double frames = m.frames ? static_cast<double>(m.frames) : 1.0;
            wxl::Log::Info("model ribbons: last {:.0f} s: {} draws in {} frames ({} as curves), {:.1f} edges -> {:.1f} points a draw; their draws "
                           "{:.1f} us a frame on average (most {:.1f} us), of which the curves' build {:.1f} us (RibbonCurve {}, {} steps)",
                           seconds, m.draws, m.frames, m.curved, static_cast<double>(m.edges) / static_cast<double>(m.draws),
                           static_cast<double>(m.points) / static_cast<double>(m.draws), Us(m.draw) / frames, Us(m.most), Us(m.build) / frames,
                           g_mode, g_steps);
        }

        // The models told, looked up in constant time (a walk of up to 512 on every curved draw would cost time, and past 512
        // every draw would answer "first" and write its line). Past kMostTold nothing more is told, said once (4096).
        constexpr size_t kMostTold = 4096;
        std::unordered_set<const void*> g_toldModels;
        bool g_toldFull = false;
        bool FirstTime(const void* shared)
        {
            if (g_toldModels.contains(shared))
                return false;
            if (g_toldModels.size() >= kMostTold) {
                if (!g_toldFull) {
                    g_toldFull = true;
                    wxl::Log::Info("ribbon curve: {} models' first curved ribbon told; the next ones are not", kMostTold);
                }
                return false;
            }
            g_toldModels.insert(shared);
            return true;
        }

        using RenderFn = int32_t(__fastcall*)(CRibbonEmitter*, void*, const void*);
        wxl::Hook<RenderFn> g_render;

        int32_t __fastcall Render(CRibbonEmitter* self, void* edx, const void* frame)
        {
            if (!g_current.model || !self || self->m_readPos == self->m_writePos)
                return g_render(self, edx, frame);
            LARGE_INTEGER t0, t1, t2;
            QueryPerformanceCounter(&t0);
            if (g_frameScene != g_current.scene || g_frameStamp != g_current.frame) {
                CloseFrame();
                g_frameScene = g_current.scene, g_frameStamp = g_current.frame;
            }
            Ring ring;
            ring.vertices = reinterpret_cast<const Vertex*>(self->m_vertices.m_data);
            ring.ages = self->m_edgeAges.m_data;
            ring.count = self->m_edgeAges.m_count;
            ring.read = self->m_readPos, ring.write = self->m_writePos;
            const uint32_t edges = ring.Edges();
            ++g_measure.draws, g_measure.edges += edges;
            const bool curve = g_current.curve && ring.vertices && ring.ages && 2 * ring.count <= self->m_vertices.m_count &&
                               edges >= 2 && MostPoints(edges, g_steps) <= kMostPoints;
            if (!curve) {
                g_measure.points += edges;
                const int32_t r = g_render(self, edx, frame);
                QueryPerformanceCounter(&t2);
                g_measure.draw += t2.QuadPart - t0.QuadPart, g_frameTicks += t2.QuadPart - t0.QuadPart;
                Tell(false);
                return r;
            }

            const uint32_t most = MostPoints(edges, g_steps);
            if (g_points.size() < 2 * most)
                g_points.resize(2 * most);
            if (g_indices.size() < 2 * most) {
                const size_t from = g_indices.size();
                g_indices.resize(2 * most);
                for (size_t i = from; i < g_indices.size(); ++i)
                    g_indices[i] = static_cast<uint16_t>(i);
            }
            const uint32_t points = Subdivide(ring, g_steps, g_points.data());
            QueryPerformanceCounter(&t1);
            ++g_measure.curved, g_measure.points += points, g_measure.build += t1.QuadPart - t0.QuadPart;
            if (const CM2Shared* shared = g_current.model->m_shared; shared && FirstTime(shared))
                wxl::Log::Info("{}: ribbon {} drawn as a curve ({} edges -> {} points, {} steps a segment, life {:.2f} s, {:.0f} edges a second)",
                               shared->m_fileName, g_current.index, edges, points, g_steps, self->m_edgeLifetime, self->m_edgesPerSec);

            // The client's Render reads the ring from m_readPos to m_writePos (2 * (write - read) + 2 indices from
            // m_indices[2 * read], m_vertices.Count() vertices streamed): pointed at the curve, read 0, write the last point.
            auto& vertices = self->m_vertices;
            auto& indices = self->m_indices;
            const auto keepVertices = vertices.m_data;
            const uint32_t keepVertexCount = vertices.m_count;
            const auto keepIndices = indices.m_data;
            const uint32_t keepIndexCount = indices.m_count;
            const uint32_t keepRead = self->m_readPos, keepWrite = self->m_writePos;
            vertices.m_data = reinterpret_cast<decltype(vertices.m_data)>(g_points.data());
            vertices.m_count = 2 * points;
            indices.m_data = g_indices.data();
            indices.m_count = 2 * points;
            self->m_readPos = 0, self->m_writePos = points - 1;
            const int32_t r = g_render(self, edx, frame);
            vertices.m_data = keepVertices, vertices.m_count = keepVertexCount;
            indices.m_data = keepIndices, indices.m_count = keepIndexCount;
            self->m_readPos = keepRead, self->m_writePos = keepWrite;
            QueryPerformanceCounter(&t2);
            g_measure.draw += t2.QuadPart - t0.QuadPart, g_frameTicks += t2.QuadPart - t0.QuadPart;
            Tell(false);
            return r;
        }
    }

    Scope::Scope(const CM2Model* model, const CM2Scene* scene, uint32_t index)
    {
        g_current = {};
        if (!model || !scene || !g_render)
            return;
        const CM2Shared* shared = model->m_shared;
        g_current.model = model;
        g_current.scene = scene;
        g_current.frame = scene->m_frameStamp;
        g_current.index = index;
        g_current.curve = g_mode == 2 || (g_mode == 1 && shared && native::Newer(shared));
    }

    Scope::~Scope() { g_current = {}; }

    bool Install()
    {
        QueryPerformanceFrequency(&g_rate);
        return g_render.Attach("CRibbonEmitter::Render (curve)", ::wxl::offsets::CRibbonEmitter::Render, &Render);
    }

    void Configure(int mode, int steps)
    {
        mode = mode < 0 ? 0 : mode > 2 ? 2 : mode;
        const uint32_t s = static_cast<uint32_t>(steps < 1 ? 1 : steps > 16 ? 16 : steps);
        if (g_told && mode == g_mode && s == g_steps)
            return;
        if (g_told)
            Tell(true);   // the measure so far belongs to the former setting
        g_mode = mode, g_steps = s, g_told = true;
        wxl::Log::Info("model ribbons: {} (RibbonCurve {}, RibbonCurveSteps {}){}",
                       mode == 0   ? "the edges joined by straight chords, as the client draws them"
                       : mode == 1 ? "newer models' ribbons drawn as a cubic between each two edges, as retail's gpuribbon"
                                   : "every ribbon drawn as a cubic between each two edges, as retail's gpuribbon",
                       mode, s, mode ? " (not confirmed: the Catmull-Rom tangents on the edges' ages and the step count; retail makes both on its CPU)" : "");
    }
}
