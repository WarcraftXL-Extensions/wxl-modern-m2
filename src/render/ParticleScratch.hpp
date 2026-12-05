// SPDX-License-Identifier: GPL-3.0-or-later
// ParticleScratch: an emitter's particle vertices built in a scratch buffer of ordinary memory, then copied whole into the
// device's vertex buffer, instead of built straight into it.
//
// CParticleEmitter2::RenderParticles (0x0097E730) locks a stream buffer of the device (CGxDevice::BufStream, BufLock),
// points the vertex writer at it (FillOutParticleVertex 0x0097A2E0) and builds every particle's quad there one field at a
// time (BuildParticleVertices 0x0097E580, BuildVertex 0x0097BE80, AddVertex). DrawStats measured 1.3 to 1.8 us a
// particle there, where the client's own maths is a few hundred cycles: the buffer is the driver's (write-combined,
// uncached) memory. With ParticleScratch the writer is pointed at our buffer (FillOutParticleVertex,
// outermost) and what the build wrote (the vertex count times the stride) is copied into the device's buffer when the
// build returns (BuildParticleVertices, outermost), before the client unlocks it: the same bytes reach the device. The
// multi-texture particles (render/MultiTexture.cpp), which read back what the build wrote, then read ordinary memory too.
// Off: built in the device's buffer, as the client does. Followed at once; the minute's line counts the copies.

#pragma once

namespace wxl_modern_m2::render::particlescratch
{
    /// Hooks the particle vertex writer and the build. False when a hook is refused.
    bool Install();
    void Configure(bool on);
}
