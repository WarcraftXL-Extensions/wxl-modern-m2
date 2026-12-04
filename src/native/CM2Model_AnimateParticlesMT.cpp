// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Model::AnimateParticlesMT: newer particles at their stride, compressed gravity read as the client's.

// baseline: gen/CM2Model_AnimateParticlesMT.gen.cpp 0xb6d98956e6adc9d8

#include "format/Records.hpp"
#include "gen/Types.gen.hpp"
#include "native/Records.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/CParticleEmitter2.hpp"
#include "wxl/offsets/free/M.hpp"

namespace wxl_modern_m2::native
{
    using namespace wxl_modern_m2::gen;

    namespace
    {
        namespace stock
        {
            inline const auto M2AnimateTrack_0082B270 = reinterpret_cast<void(__cdecl*)(CM2Model *, M2ModelBone *, const M2Track_unsignedchar &, M2ModelTrack_unsignedchar &, const uint8_t &)>(::wxl::offsets::M2AnimateTrack_uint8_t_uint8_t);
            inline const auto CParticleEmitter2_HasLiveParticles = reinterpret_cast<int32_t(__fastcall*)(CParticleEmitter2*, void*)>(::wxl::offsets::CParticleEmitter2::HasLiveParticles);
            inline const auto M2AnimateTrack_0082B340 = reinterpret_cast<void(__cdecl*)(CM2Model *, M2ModelBone *, const M2Track_float &, M2ModelTrack_float &, const float &)>(::wxl::offsets::M2AnimateTrack_float_float);
        }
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

    // CM2Model::AnimateParticlesMT, Wow.exe 0x0082D2F0 (thiscall).
    void __fastcall CM2Model_AnimateParticlesMT(CM2Model* self, void* /* edx */)
    {
        for (uint32_t i = 0; i < self->m_shared->m_data->m_particles.m_count; i++) {
            M2Particle* particleData = &M2Array_M2Particle_operator(&(self->m_shared->m_data->m_particles), i);
            CParticleEmitter2* emitter = self->m_particleEmitters[i];
            M2ModelParticle* particle = &self->m_particles[i];

            // A loaded model's particle with no emitter (its instance block not what its shared data says: a crash in
            // CParticleEmitter2::HasLiveParticles on a null emitter, the block's particles zeroed): left out, neither
            // emitting nor alive, so nothing else of the frame reads it.
            if (!emitter && bind::g_switches.emitterGuard) {
                particle->m_emitting = 0;
                particle->m_active = 0;
                bind::NoteMissingEmitter(self, i);
                continue;
            }
            uint32_t count = particleData->m_visibilityTrack.m_sequenceTimes.m_count;

            if (count > 1 || (count == 1 && M2Array_M2Array_operator(&(particleData->m_visibilityTrack.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                uint8_t visible = 1;
                stock::M2AnimateTrack_0082B270(self, &self->m_bones[particleData->m_boneIndex], particleData->m_visibilityTrack, particle->m_visibilityTrack, visible);
            }

            // A newer refraction emitter (RefractionParticles off) emits nothing: the particles it has live out their life.
            particle->m_emitting = particle->m_visibilityTrack.m_currentValue && (emitter->m_flags & 2) &&
                                   !HiddenRefraction(self->m_shared, *particleData);
            particle->m_active = particle->m_emitting || stock::CParticleEmitter2_HasLiveParticles(emitter, nullptr);
            self->m_fFlags |= static_cast<uint32_t>(particle->m_active) << 10;

            if (!particle->m_visibilityTrack.m_currentValue && self->m_uint90) {
                continue;
            }

            if (particleData->m_speedTrack.m_sequenceTimes.m_count > 1 || (particleData->m_speedTrack.m_sequenceTimes.m_count == 1 && M2Array_M2Array_operator(&(particleData->m_speedTrack.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                float value = 0.0f;
                stock::M2AnimateTrack_0082B340(self, &self->m_bones[particleData->m_boneIndex], particleData->m_speedTrack, particle->m_speedTrack, value);
            }

            if (particleData->m_variationTrack.m_sequenceTimes.m_count > 1 || (particleData->m_variationTrack.m_sequenceTimes.m_count == 1 && M2Array_M2Array_operator(&(particleData->m_variationTrack.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                float value = 0.0f;
                stock::M2AnimateTrack_0082B340(self, &self->m_bones[particleData->m_boneIndex], particleData->m_variationTrack, particle->m_variationTrack, value);
            }

            if (particleData->m_latitudeTrack.m_sequenceTimes.m_count > 1 || (particleData->m_latitudeTrack.m_sequenceTimes.m_count == 1 && M2Array_M2Array_operator(&(particleData->m_latitudeTrack.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                float value = 0.0f;
                stock::M2AnimateTrack_0082B340(self, &self->m_bones[particleData->m_boneIndex], particleData->m_latitudeTrack, particle->m_latitudeTrack, value);
            }

            if (particleData->m_longitudeTrack.m_sequenceTimes.m_count > 1 || (particleData->m_longitudeTrack.m_sequenceTimes.m_count == 1 && M2Array_M2Array_operator(&(particleData->m_longitudeTrack.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                float value = 0.0f;
                stock::M2AnimateTrack_0082B340(self, &self->m_bones[particleData->m_boneIndex], particleData->m_longitudeTrack, particle->m_longitudeTrack, value);
            }

            if (particleData->m_gravityTrack.m_sequenceTimes.m_count > 1 || (particleData->m_gravityTrack.m_sequenceTimes.m_count == 1 && M2Array_M2Array_operator(&(particleData->m_gravityTrack.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                float value = 0.0f;
                stock::M2AnimateTrack_0082B340(self, &self->m_bones[particleData->m_boneIndex], GravityTrack(self->m_shared, i, *particleData), particle->m_gravityTrack, value);
            }

            if (particleData->m_lifeTrack.m_sequenceTimes.m_count > 1 || (particleData->m_lifeTrack.m_sequenceTimes.m_count == 1 && M2Array_M2Array_operator(&(particleData->m_lifeTrack.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                float value = 0.0f;
                stock::M2AnimateTrack_0082B340(self, &self->m_bones[particleData->m_boneIndex], particleData->m_lifeTrack, particle->m_lifeTrack, value);
            }

            if (particleData->m_emissionRateTrack.m_sequenceTimes.m_count > 1 || (particleData->m_emissionRateTrack.m_sequenceTimes.m_count == 1 && M2Array_M2Array_operator(&(particleData->m_emissionRateTrack.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                float value = 0.0f;
                stock::M2AnimateTrack_0082B340(self, &self->m_bones[particleData->m_boneIndex], particleData->m_emissionRateTrack, particle->m_emissionRateTrack, value);
            }

            if (particleData->m_widthTrack.m_sequenceTimes.m_count > 1 || (particleData->m_widthTrack.m_sequenceTimes.m_count == 1 && M2Array_M2Array_operator(&(particleData->m_widthTrack.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                float value = 0.0f;
                stock::M2AnimateTrack_0082B340(self, &self->m_bones[particleData->m_boneIndex], particleData->m_widthTrack, particle->m_widthTrack, value);
            }

            if (particleData->m_lengthTrack.m_sequenceTimes.m_count > 1 || (particleData->m_lengthTrack.m_sequenceTimes.m_count == 1 && M2Array_M2Array_operator(&(particleData->m_lengthTrack.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                float value = 0.0f;
                stock::M2AnimateTrack_0082B340(self, &self->m_bones[particleData->m_boneIndex], particleData->m_lengthTrack, particle->m_lengthTrack, value);
            }

            if (particleData->m_zsourceTrack.m_sequenceTimes.m_count > 1 || (particleData->m_zsourceTrack.m_sequenceTimes.m_count == 1 && M2Array_M2Array_operator(&(particleData->m_zsourceTrack.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                float value = 0.0f;
                stock::M2AnimateTrack_0082B340(self, &self->m_bones[particleData->m_boneIndex], particleData->m_zsourceTrack, particle->m_zsourceTrack, value);
            }
        }
    }
}
