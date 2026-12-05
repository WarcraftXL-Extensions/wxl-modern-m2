// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Model_GetNumPrimitives: how many triangles a model draws this frame, once a model still loading is made ready
// (native/BatchSelection.hpp). Each batch drawn (as CM2Model_GetNumGeometryBatches selects them) adds a third of its
// section's indices, the section of the optimized geometry or of the shared model's copy; then each visible ribbon adds
// its emitter's count (CRibbonEmitter::GetNumPrimitives), and each active particle its emitter's
// (CParticleEmitter2::GetNumPrimitives) while the model's effective alpha is at least 0.0001. The sum wraps at 32 bits.
// A newer model's shader 0x8000 is its effect 0, drawn, so its triangles count.

#include "native/Natives.hpp"

#include "native/BatchSelection.hpp"

#include "wxl/offsets/CParticleEmitter2.hpp"
#include "wxl/offsets/CRibbonEmitter.hpp"

#include <cstdint>

namespace wxl_modern_m2::native
{
    namespace
    {
        using namespace client;
        namespace off = ::wxl::offsets;

        using RibbonCountFn = uint32_t(__fastcall*)(CRibbonEmitter* self, void* edx);
        using ParticleCountFn = uint32_t(__fastcall*)(CParticleEmitter2* self, void* edx);

        /// The triangles of the batches drawn: a third of each one's section's indices (a remainder dropped).
        uint32_t BatchTriangles(const CM2Model* self)
        {
            const batches::Source source = batches::SourceOf(self);
            uint32_t triangles = 0;
            batches::EachDrawn(self, source, [&](const M2Batch& batch, uint32_t) {
                triangles += source.sections[batch.m_skinSectionIndex].m_indexCount / 3u;
            });
            return triangles;
        }

        /// The triangles of the visible ribbons, by index (the count read again each turn).
        uint32_t RibbonTriangles(const CM2Model* self)
        {
            const auto count = reinterpret_cast<RibbonCountFn>(off::CRibbonEmitter::GetNumPrimitives);
            uint32_t triangles = 0;
            for (uint32_t i = 0; i < self->m_shared->m_data->m_ribbons.m_count; ++i)
                if (self->m_ribbons[i].m_visibilityTrack.m_currentValue != 0)
                    triangles += count(self->m_ribbonEmitters[i], nullptr);
            return triangles;
        }

        /// The triangles of the active particles while the model is opaque enough, by index (the count read again each
        /// turn).
        uint32_t ParticleTriangles(const CM2Model* self)
        {
            const auto count = reinterpret_cast<ParticleCountFn>(off::CParticleEmitter2::GetNumPrimitives);
            uint32_t triangles = 0;
            for (uint32_t i = 0; i < self->m_shared->m_data->m_particles.m_count; ++i)
                if (self->m_particles[i].m_active != 0 && !(self->m_effectiveAlpha < batches::kDrawnAlpha))
                    triangles += count(self->m_particleEmitters[i], nullptr);
            return triangles;
        }
    }

    uint32_t __fastcall CM2Model_GetNumPrimitives(CM2Model* self, void* /*edx*/)
    {
        batches::AwaitLoaded(self);
        uint32_t triangles = BatchTriangles(self);
        triangles += RibbonTriangles(self);
        triangles += ParticleTriangles(self);
        return triangles;
    }
}
