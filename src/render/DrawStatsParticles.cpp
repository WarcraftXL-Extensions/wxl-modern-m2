// SPDX-License-Identifier: GPL-3.0-or-later
// The world's model draws timed part by part one frame in eight (render/DrawStats.hpp): the links on a particle's draw.

#include "render/DrawStatsDetail.hpp"

#include "wxl/Hook.hpp"
#include "wxl/offsets/CGxDevice.hpp"
#include "wxl/offsets/CParticleEmitter2.hpp"

#include <cstdint>

namespace wxl_modern_m2::render::drawstats
{
    using namespace detail;

    namespace
    {
        namespace off = ::wxl::offsets;

        // CParticleEmitter2's render (thiscall): its whole, its prep, its vertex buffer (CGxDevice::BufStream), its vertices
        // built (the per-particle loop), their draw.
        constexpr uintptr_t kRenderParticles = off::CParticleEmitter2::RenderParticles, kRenderPrep = off::CParticleEmitter2::RenderParticlesPrep,
                            kBufStream = off::CGxDevice::BufStream, kBuildVertices = off::CParticleEmitter2::BuildParticleVertices,
                            kRenderVertices = off::CParticleEmitter2::RenderParticleVertices;
        constexpr uintptr_t kLiveCount = off::CParticleEmitter2::fields::m_liveList_m_count;
        // A particle's quad (thiscall): BuildVertex, its tracks (InterpolateAllTracks, InterpolateAllTracksSimple) and spin.
        constexpr uintptr_t kBuildVertex = off::CParticleEmitter2::BuildVertex, kInterpolateAll = off::CParticleEmitter2::InterpolateAllTracks,
                            kInterpolateSimple = off::CParticleEmitter2::InterpolateAllTracksSimple,
                            kComputeSpin = off::CParticleEmitter2::RandomizeSpin;

        using Two = uint32_t(__fastcall*)(void*, void*, void*, void*);
        using Three = uint32_t(__fastcall*)(void*, void*, void*, uint32_t, void*);
        using BufFn = void*(__fastcall*)(void*, void*, uint32_t, uint32_t, uint32_t);
        using Four = uint32_t(__fastcall*)(void*, void*, void*, uint32_t, uint32_t, uint32_t);
        wxl::Hook<Two> g_pRender, g_pPrep;
        wxl::Hook<BufFn> g_pBuffer;
        wxl::Hook<Three> g_pBuild;
        wxl::Hook<Four> g_pVertices;
        using VertexFn = int32_t(__fastcall*)(void*, void*, const void*, void*);
        using TracksFn = void(__fastcall*)(void*, void*, const void*, void*, void*, void*, void*);
        using SpinFn = void(__fastcall*)(void*, void*, const void*, float*, float*);
        wxl::Hook<VertexFn> g_vOuter, g_vInner;
        wxl::Hook<TracksFn> g_tracks, g_tracksSimple;
        wxl::Hook<SpinFn> g_spin;

        int32_t __fastcall VOuter(void* self, void* edx, const void* particle, void* vertex)
        {
            if (!g_particleDraw)
                return g_vOuter(self, edx, particle, vertex);
            const uint64_t t = Now();
            const int32_t r = g_vOuter(self, edx, particle, vertex);
            Add(kVOuter, Now() - t);
            return r;
        }
        int32_t __fastcall VInner(void* self, void* edx, const void* particle, void* vertex)
        {
            if (!g_particleDraw)
                return g_vInner(self, edx, particle, vertex);
            const uint64_t t = Now();
            const int32_t r = g_vInner(self, edx, particle, vertex);
            Add(kVInner, Now() - t);
            return r;
        }
        void __fastcall Tracks(void* self, void* edx, const void* p, void* a, void* b, void* c, void* d)
        {
            if (!g_particleDraw)
                return g_tracks(self, edx, p, a, b, c, d);
            const uint64_t t = Now();
            g_tracks(self, edx, p, a, b, c, d);
            Add(kTracks, Now() - t);
        }
        void __fastcall TracksSimple(void* self, void* edx, const void* p, void* a, void* b, void* c, void* d)
        {
            if (!g_particleDraw)
                return g_tracksSimple(self, edx, p, a, b, c, d);
            const uint64_t t = Now();
            g_tracksSimple(self, edx, p, a, b, c, d);
            Add(kTracksSimple, Now() - t);
        }
        void __fastcall Spin(void* self, void* edx, const void* p, float* a, float* b)
        {
            if (!g_particleDraw)
                return g_spin(self, edx, p, a, b);
            const uint64_t t = Now();
            g_spin(self, edx, p, a, b);
            Add(kSpin, Now() - t);
        }

        uint32_t __fastcall PRender(void* self, void* edx, void* a, void* b)
        {
            if (!g_particleDraw)
                return g_pRender(self, edx, a, b);
            g_minute.particles += self ? *reinterpret_cast<const uint32_t*>(static_cast<const uint8_t*>(self) + kLiveCount) : 0;
            const uint64_t t = Now();
            const uint32_t r = g_pRender(self, edx, a, b);
            Add(kPRender, Now() - t);
            return r;
        }
        uint32_t __fastcall PPrep(void* self, void* edx, void* a, void* b)
        {
            if (!g_particleDraw)
                return g_pPrep(self, edx, a, b);
            const uint64_t t = Now();
            const uint32_t r = g_pPrep(self, edx, a, b);
            Add(kPPrep, Now() - t);
            return r;
        }
        void* __fastcall PBuffer(void* self, void* edx, uint32_t a, uint32_t b, uint32_t c)
        {
            if (!g_particleDraw)
                return g_pBuffer(self, edx, a, b, c);
            const uint64_t t = Now();
            void* r = g_pBuffer(self, edx, a, b, c);
            Add(kPBuffer, Now() - t);
            return r;
        }
        uint32_t __fastcall PBuild(void* self, void* edx, void* a, uint32_t b, void* c)
        {
            if (!g_particleDraw)
                return g_pBuild(self, edx, a, b, c);
            const uint64_t t = Now();
            const uint32_t r = g_pBuild(self, edx, a, b, c);
            Add(kPBuild, Now() - t);
            return r;
        }
        uint32_t __fastcall PVertices(void* self, void* edx, void* a, uint32_t b, uint32_t c, uint32_t d)
        {
            if (!g_particleDraw)
                return g_pVertices(self, edx, a, b, c, d);
            const uint64_t t = Now();
            const uint32_t r = g_pVertices(self, edx, a, b, c, d);
            Add(kPVertices, Now() - t);
            return r;
        }
    }

    bool detail::AttachParticles()
    {
    // The particles' parts: told apart when attached, else the particles' line has their whole only.
    const bool parts = g_pRender.Attach("CParticleEmitter2::RenderParticles (draw stats)", kRenderParticles, &PRender, kInner) &&
                       g_pPrep.Attach("CParticleEmitter2::RenderParticlesPrep (draw stats)", kRenderPrep, &PPrep, kInner) &&
                       g_pBuffer.Attach("CGxDevice::BufStream (draw stats)", kBufStream, &PBuffer, kInner) &&
                       g_pBuild.Attach("CParticleEmitter2::BuildParticleVertices (draw stats)", kBuildVertices, &PBuild, kInner) &&
                       g_pVertices.Attach("CParticleEmitter2::RenderParticleVertices (draw stats)", kRenderVertices, &PVertices, kInner);
    const bool quads = g_vOuter.Attach("CParticleEmitter2::BuildVertex (draw stats)", kBuildVertex, &VOuter, kOuter) &&
                       g_vInner.Attach("CParticleEmitter2::BuildVertex (draw stats, inner)", kBuildVertex, &VInner, kInner) &&
                       g_tracks.Attach("CParticleEmitter2::InterpolateAllTracks (draw stats)", kInterpolateAll, &Tracks, kInner) &&
                       g_tracksSimple.Attach("CParticleEmitter2::InterpolateAllTracksSimple (draw stats)", kInterpolateSimple, &TracksSimple, kInner) &&
                       g_spin.Attach("CParticleEmitter2::ComputeParticleSpin (draw stats)", kComputeSpin, &Spin, kInner);
        return parts && quads;
    }
}
