// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Model::AnimateParticleST: newer particles at their stride, the source height from EXP2.

// baseline: gen/CM2Model_AnimateParticleST.gen.cpp 0x48314ecad3e507a9

#include "format/Records.hpp"
#include "gen/Types.gen.hpp"
#include "native/Records.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/C44Matrix.hpp"
#include "wxl/offsets/CM2Model.hpp"
#include "wxl/offsets/CParticleEmitter2.hpp"
#include "wxl/offsets/free/O.hpp"

namespace wxl_modern_m2::native
{
    using namespace wxl_modern_m2::gen;

    namespace
    {
        namespace stock
        {
            inline const auto CParticleEmitter2_SetZsource = reinterpret_cast<void(__fastcall*)(CParticleEmitter2*, void*, float)>(::wxl::offsets::CParticleEmitter2::SetZsource);
            inline const auto C44Matrix_Translate = reinterpret_cast<void(__fastcall*)(C44Matrix*, void*, const C3Vector &)>(::wxl::offsets::C44Matrix::Translate);
            inline const auto C44Matrix_op_mul_set = reinterpret_cast<C44Matrix &(__fastcall*)(C44Matrix*, void*, const C44Matrix &)>(::wxl::offsets::C44Matrix::operator_mul_assign);
            inline const auto C44Matrix_op_set = reinterpret_cast<C44Matrix &(__fastcall*)(C44Matrix*, void*, const C44Matrix &)>(::wxl::offsets::C44Matrix::operator_assign);
            inline const auto op_mul_004C1F00 = reinterpret_cast<C44Matrix*(__cdecl*)(C44Matrix*, const C44Matrix &, const C44Matrix &)>(::wxl::offsets::operator_mul_4C1F00);
            inline const auto CParticleEmitter2_Update = reinterpret_cast<void(__fastcall*)(CParticleEmitter2*, void*, float, const C44Matrix &, const C3Vector &, const C44Matrix *)>(::wxl::offsets::CParticleEmitter2::Update);
            inline const auto CParticleEmitter2_GetNumParticleModels = reinterpret_cast<uint32_t(__fastcall*)(CParticleEmitter2*, void*)>(::wxl::offsets::CParticleEmitter2::GetNumParticleModels);
            inline const auto CParticleEmitter2_GetParticleModelInternal = reinterpret_cast<CM2Model *(__fastcall*)(CParticleEmitter2*, void*, uint32_t &)>(::wxl::offsets::CParticleEmitter2::GetParticleModelInternal);
            inline const auto CM2Model_AnimateMT = reinterpret_cast<void(__fastcall*)(CM2Model*, void*, const C44Matrix *, const C3Vector &, const C3Vector &, float, float)>(::wxl::offsets::CM2Model::AnimateMT);
            inline const auto CM2Model_AnimateST = reinterpret_cast<void(__fastcall*)(CM2Model*, void*)>(::wxl::offsets::CM2Model::AnimateST);
            inline auto& CM2Model_s_emitterRotationBuilt = *reinterpret_cast<uint32_t*>(::wxl::offsets::CM2Model::s_emitterRotationBuilt);
            inline auto& CM2Model_s_emitterRotation = *reinterpret_cast<C44Matrix*>(::wxl::offsets::CM2Model::s_emitterRotation);
        }
    }

    // C44Matrix::C44Matrix, inlined in Wow.exe: a function of its own here.
    static void __cdecl C44Matrix_ctor(C44Matrix* self, float a0, float a1, float a2, float a3, float b0, float b1, float b2, float b3, float c0, float c1, float c2, float c3, float d0, float d1, float d2, float d3)
    {
        self->a0 = a0;
        self->a1 = a1;
        self->a2 = a2;
        self->a3 = a3;
        self->b0 = b0;
        self->b1 = b1;
        self->b2 = b2;
        self->b3 = b3;
        self->c0 = c0;
        self->c1 = c1;
        self->c2 = c2;
        self->c3 = c3;
        self->d0 = d0;
        self->d1 = d1;
        self->d2 = d2;
        self->d3 = d3;
    }

    // M2Array<M2Particle>::Data, inlined in Wow.exe: a function of its own here.
    static M2Particle * __cdecl M2Array_M2Particle_Data(M2Array_M2Particle* self)
    {
        using T [[maybe_unused]] = M2Particle;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2Particle>::operator[], inlined in Wow.exe: a function of its own here.
    static M2Particle & __cdecl M2Array_M2Particle_operator(M2Array_M2Particle* self, uint32_t index)
    {
        return format::ParticleAt(self, index); // at the model's stride
    }

    // M2Array<M2Array<unsigned int>>::Data, inlined in Wow.exe: a function of its own here.
    static M2Array_unsignedint * __cdecl M2Array_M2Array_Data(M2Array_M2Array_unsignedint* self)
    {
        using T [[maybe_unused]] = M2Array_unsignedint;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2Array<unsigned int>>::operator[], inlined in Wow.exe: a function of its own here.
    static M2Array_unsignedint & __cdecl M2Array_M2Array_operator(M2Array_M2Array_unsignedint* self, uint32_t index)
    {
        using T [[maybe_unused]] = M2Array_unsignedint;
        return M2Array_M2Array_Data(const_cast<M2Array_M2Array_unsignedint*>(self))[index];
    }

    // CM2Model::AnimateParticleST, Wow.exe 0x008309C0 (thiscall).
    void __fastcall CM2Model_AnimateParticleST(CM2Model* self, void* /* edx */, float deltaTime, uint32_t index)
    {
        if (!(self->m_fFlags & 1)) {
            return;
        }

        float rate = 0.0f;
        M2Particle* particleData = &M2Array_M2Particle_operator(&(self->m_shared->m_data->m_particles), index);
        CParticleEmitter2* emitter = self->m_particleEmitters[index];
        M2ModelParticle* particle = &self->m_particles[index];

        if (!emitter && bind::g_switches.emitterGuard) {
            return; // left out by AnimateParticlesMT (EmitterGuard)
        }

        if (!(particleData->m_flags & 0x8000)) {
            if (particle->m_emitting) {
                emitter->m_flags |= 1;
            } else {
                emitter->m_flags &= ~1u;
            }
        } else if (particle->m_visibilityTrack.m_currentValue && particle->m_emissionRateTrack.m_currentValue > 0.0f &&
                   !HiddenRefraction(self->m_shared, *particleData)) {
            if (!particle->m_burstFired) {
                emitter->m_flags |= 0x40;
            }

            particle->m_burstFired = 1;
        } else {
            particle->m_burstFired = 0;
        }

        if (particle->m_emitting) {
            rate = particle->m_emissionRateTrack.m_currentValue;
        }

        [&](void* wxl_o) { return reinterpret_cast<void(__fastcall*)(void*, void*, float)>((*reinterpret_cast<void* const* const*>(wxl_o))[10])(wxl_o, nullptr, rate); }(emitter);

        if (particle->m_visibilityTrack.m_currentValue || !self->m_uint90) {
            uint32_t count = particleData->m_speedTrack.m_sequenceTimes.m_count;

            if (count > 1 || (count == 1 && M2Array_M2Array_operator(&(particleData->m_speedTrack.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                emitter->m_params.m_speed = particle->m_speedTrack.m_currentValue;
            }

            count = particleData->m_variationTrack.m_sequenceTimes.m_count;

            if (count > 1 || (count == 1 && M2Array_M2Array_operator(&(particleData->m_variationTrack.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                emitter->m_params.m_variation = particle->m_variationTrack.m_currentValue;
            }

            count = particleData->m_latitudeTrack.m_sequenceTimes.m_count;

            if (count > 1 || (count == 1 && M2Array_M2Array_operator(&(particleData->m_latitudeTrack.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                [&](void* wxl_o) { return reinterpret_cast<void(__fastcall*)(void*, void*, float)>((*reinterpret_cast<void* const* const*>(wxl_o))[8])(wxl_o, nullptr, particle->m_latitudeTrack.m_currentValue); }(emitter);
            }

            count = particleData->m_longitudeTrack.m_sequenceTimes.m_count;

            if (count > 1 || (count == 1 && M2Array_M2Array_operator(&(particleData->m_longitudeTrack.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                [&](void* wxl_o) { return reinterpret_cast<void(__fastcall*)(void*, void*, float)>((*reinterpret_cast<void* const* const*>(wxl_o))[9])(wxl_o, nullptr, particle->m_longitudeTrack.m_currentValue); }(emitter);
            }

            count = particleData->m_gravityTrack.m_sequenceTimes.m_count;

            if (count > 1 || (count == 1 && M2Array_M2Array_operator(&(particleData->m_gravityTrack.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                emitter->m_params.m_gravity = particle->m_gravityTrack.m_currentValue;
            }

            count = particleData->m_lifeTrack.m_sequenceTimes.m_count;

            if (count > 1 || (count == 1 && M2Array_M2Array_operator(&(particleData->m_lifeTrack.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                emitter->m_params.m_life = particle->m_lifeTrack.m_currentValue;
            }

            count = particleData->m_widthTrack.m_sequenceTimes.m_count;

            if (count > 1 || (count == 1 && M2Array_M2Array_operator(&(particleData->m_widthTrack.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                [&](void* wxl_o) { return reinterpret_cast<void(__fastcall*)(void*, void*, float)>((*reinterpret_cast<void* const* const*>(wxl_o))[6])(wxl_o, nullptr, particle->m_widthTrack.m_currentValue); }(emitter);
            }

            count = particleData->m_lengthTrack.m_sequenceTimes.m_count;

            if (count > 1 || (count == 1 && M2Array_M2Array_operator(&(particleData->m_lengthTrack.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                [&](void* wxl_o) { return reinterpret_cast<void(__fastcall*)(void*, void*, float)>((*reinterpret_cast<void* const* const*>(wxl_o))[7])(wxl_o, nullptr, particle->m_lengthTrack.m_currentValue); }(emitter);
            }

            count = particleData->m_zsourceTrack.m_sequenceTimes.m_count;

            // The track's test first: the extras' lookup (the newer models' table) only for an animated source height.
            if ((count > 1 || (count == 1 && M2Array_M2Array_operator(&(particleData->m_zsourceTrack.m_sequenceTimes), 0).m_count > self->m_uint90)) &&
                !OwnZSource(self->m_shared, index)) {
                stock::CParticleEmitter2_SetZsource(emitter, nullptr, particle->m_zsourceTrack.m_currentValue);
            }

            float alpha = self->m_effectiveAlpha;

            if (alpha < 0.0f) {
                alpha = 0.0f;
            } else if (alpha >= 1.0f) {
                alpha = 1.0f;
            }

            emitter->m_alphaScale = alpha;
        }

        if (!particle->m_active) {
            return;
        }

        C44Matrix transform = self->m_boneMatrices[particleData->m_boneIndex];
        stock::C44Matrix_Translate(&(transform), nullptr, particleData->m_position);
        stock::C44Matrix_op_mul_set(&(transform), nullptr, self->m_scene->m_viewInv);

        if (!(stock::CM2Model_s_emitterRotationBuilt & 0x1)) { stock::CM2Model_s_emitterRotationBuilt |= 0x1; C44Matrix_ctor(&stock::CM2Model_s_emitterRotation, 0.0f, 1.0f, 0.0f, 0.0f, -1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f); }

        stock::C44Matrix_op_set(&(transform), nullptr, [&] { C44Matrix wxl_r; stock::op_mul_004C1F00(&wxl_r, stock::CM2Model_s_emitterRotation, transform); return wxl_r; }());
        stock::CParticleEmitter2_Update(emitter, nullptr, deltaTime, transform, *reinterpret_cast<const C3Vector*>(&self->m_scene->m_viewInv.d0), static_cast<const C44Matrix*>(self->m_frameOfReference));

        uint32_t modelCount = stock::CParticleEmitter2_GetNumParticleModels(emitter, nullptr);

        for (uint32_t i = 0; i < modelCount; i++) {
            uint32_t modelIndex = i;
            CM2Model* model = stock::CParticleEmitter2_GetParticleModelInternal(emitter, nullptr, modelIndex);
            stock::CM2Model_AnimateMT(model, nullptr, &self->m_scene->m_view, self->m_diffuseColor, self->m_emissiveColor, self->m_effectiveAlpha, self->m_alpha);
            stock::CM2Model_AnimateST(model, nullptr);
            model->m_currentLighting = self->m_currentLighting;
        }
    }
}
