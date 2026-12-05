// SPDX-License-Identifier: GPL-3.0-or-later
// Particle vertices built in ordinary memory, then copied into the device's buffer (render/ParticleScratch.hpp).

#include "render/ParticleScratch.hpp"

#include "wxl/Hook.hpp"
#include "wxl/Log.hpp"
#include "wxl/offsets/CParticleEmitter2.hpp"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace wxl_modern_m2::render::particlescratch
{
    namespace
    {
        namespace off = ::wxl::offsets;

        constexpr uintptr_t kFillOutParticleVertex = off::CParticleEmitter2::FillOutParticleVertex,
                            kBuildParticleVertices = off::CParticleEmitter2::BuildParticleVertices;
        /// The client's writer of particle vertices (FillOutParticleVertex sets it, AddVertex moves it; m_count at 0x20).
        struct ParticleVertex
        {
            uint8_t* position;
            uint8_t* normal;
            uint8_t* color;
            uint8_t* texCoord;
            uint32_t positionStride, normalStride, colorStride, texCoordStride;
            uint32_t count;
        };
        static_assert(offsetof(ParticleVertex, count) == 0x20);
        /// RenderParticles builds at most 0x4000 vertices an emitter (0x4000 / vertsPerParticle particles); 64 bytes a
        /// vertex covers every particle format (PNCT2, the widest, is 44).
        constexpr size_t kScratchBytes = 0x4000 * 64;
        alignas(64) uint8_t g_scratch[kScratchBytes];

        bool g_on = true, g_told = false;
        /// The device's buffer the build in progress belongs in (null: none), and its writer.
        uint8_t* g_device = nullptr;
        const ParticleVertex* g_writer = nullptr;
        uint64_t g_since = 0, g_copies = 0, g_bytes = 0, g_refused = 0;

        using FillFn = void(__fastcall*)(void*, void*, void*, uint32_t, ParticleVertex*);
        using BuildFn = uint32_t(__fastcall*)(void*, void*, ParticleVertex*, uint32_t, void*);
        wxl::Hook<FillFn> g_fill;
        wxl::Hook<BuildFn> g_build;

        void Tell()
        {
            const uint64_t now = GetTickCount64();
            if (!g_since)
                g_since = now;
            if (now - g_since < 60000)
                return;
            g_since = now;
            if (g_copies || g_refused)
                wxl::Log::Info("particle scratch: last minute: {} emitters' vertices built in ordinary memory and copied into the device's "
                               "buffer ({:.1f} KiB a copy on average), {} built in it (too large for the scratch) (ParticleScratch {})",
                               g_copies, g_copies ? static_cast<double>(g_bytes) / 1024.0 / static_cast<double>(g_copies) : 0.0, g_refused,
                               g_on ? "on" : "off");
            g_copies = g_bytes = g_refused = 0;
        }

        void __fastcall Fill(void* emitter, void* edx, void* buffer, uint32_t format, ParticleVertex* vertex)
        {
            g_device = nullptr, g_writer = nullptr;   // a build left without its copy (none known) is forgotten
            if (!g_on || !buffer || !vertex)
                return g_fill(emitter, edx, buffer, format, vertex);
            g_fill(emitter, edx, g_scratch, format, vertex);
            g_device = static_cast<uint8_t*>(buffer);
            g_writer = vertex;
        }

        uint32_t __fastcall Build(void* emitter, void* edx, ParticleVertex* vertex, uint32_t count, void* transform)
        {
            if (!g_device || vertex != g_writer)
                return g_build(emitter, edx, vertex, count, transform);
            const uint32_t r = g_build(emitter, edx, vertex, count, transform);
            const size_t bytes = static_cast<size_t>(vertex->count) * vertex->positionStride;
            // Every byte the writer moved over, from the buffer's start (the position is the format's first attribute).
            if (bytes <= kScratchBytes) {
                std::memcpy(g_device, g_scratch, bytes);
                ++g_copies, g_bytes += bytes;
            } else {
                ++g_refused;   // cannot happen (0x4000 vertices of 64 bytes at most); counted if it does
            }
            g_device = nullptr, g_writer = nullptr;
            Tell();
            return r;
        }
    }

    bool Install()
    {
        // Outermost on both: the multi-texture particles' links (render/MultiTexture.cpp) see our buffer, as the client's
        // writer does.
        return g_fill.Attach("CParticleEmitter2::FillOutParticleVertex (scratch)", kFillOutParticleVertex, &Fill, -2000) &&
               g_build.Attach("CParticleEmitter2::BuildParticleVertices (scratch)", kBuildParticleVertices, &Build, -2000);
    }

    void Configure(bool on)
    {
        if (on != g_on || !g_told)
            wxl::Log::Info("particle scratch: ParticleScratch {} -> {} (an emitter's particle vertices {})", g_on ? "on" : "off", on ? "on" : "off",
                           on ? "built in ordinary memory, then copied into the device's buffer" : "built in the device's buffer, as the client does");
        g_on = on, g_told = true;
    }
}
