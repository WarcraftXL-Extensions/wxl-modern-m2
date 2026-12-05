// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Model_AnimateParticlesMT: the animation workers' part of a model's particles, once a frame. For each particle, in
// order, its record's visibility track and its ten parameter tracks are evaluated at the model's time into the
// particle's instance state, and the state says whether the particle emits and whether it is active (emitting, or
// with live particles); an active particle sets M2_HAS_ACTIVE_PARTICLES (0x400) on the model. No emitter is written:
// CM2Model_AnimateParticleST applies these values on the main thread.
//
// A track is evaluated only when it is animated: more than one sequence, or one sequence of more keys than the model's
// first-pass mark (m_uint90) counts; otherwise the state keeps its value. Once the model has been animated whole
// (m_uint90 set), an invisible particle's parameter tracks are left as they are.
//
// Records are read at their model's stride (format::ParticleAt). A particle without an emitter is left inert and
// logged while EmitterGuard is on. A newer model's refraction particle never emits while RefractionParticles is off
// (bind::HiddenRefraction), and its compressed gravity is animated from the keys its extras hold (bind::GravityTrack).
//
// Runs on the client's animation workers, several models at once: nothing here is shared between calls.

#include "native/Natives.hpp"

#include "bind/Newer.hpp"
#include "client/Types.hpp"
#include "format/Records.hpp"
#include "bind/Records.hpp"

#include "wxl/offsets/CParticleEmitter2.hpp"
#include "wxl/offsets/free/M.hpp"

#include <cstdint>

namespace wxl_modern_m2::native
{
    namespace
    {
        using namespace client;
        namespace off = ::wxl::offsets;

        constexpr uint32_t kUserEnabled = 0x2;            ///< CParticleEmitter2::m_flags: the emitter may emit
        constexpr uintptr_t kEmitterFlagsAt = 0x134;      ///< where CParticleEmitter2::m_flags lies (client/Types.hpp)
        constexpr uint32_t kHasActiveParticles = 0x400;   ///< CM2Model::m_fFlags: some particle is active
        constexpr uint8_t kDefaultVisibility = 1;
        constexpr float kDefaultParameter = 0.0f;

        // The client's track evaluation (cdecl): the model, the particle's bone, the record's track, the state's track
        // and the default value, passed by reference.
        using AnimateByteFn = void(__cdecl*)(CM2Model*, M2ModelBone*, const M2Track_unsignedchar*, M2ModelTrack_unsignedchar*, const uint8_t&);
        using AnimateFloatFn = void(__cdecl*)(CM2Model*, M2ModelBone*, const M2Track_float*, M2ModelTrack_float*, const float&);
        // CParticleEmitter2::HasLiveParticles (thiscall).
        using HasLiveFn = int32_t(__fastcall*)(CParticleEmitter2*, void*);

        /// The ten parameter tracks, the record's and the state's of the same name.
        struct Parameter
        {
            M2Track_float M2Particle::*record;
            M2ModelTrack_float M2ModelParticle::*state;
        };
        constexpr Parameter kParameters[] = {
            {&M2Particle::m_speedTrack, &M2ModelParticle::m_speedTrack},
            {&M2Particle::m_variationTrack, &M2ModelParticle::m_variationTrack},
            {&M2Particle::m_latitudeTrack, &M2ModelParticle::m_latitudeTrack},
            {&M2Particle::m_longitudeTrack, &M2ModelParticle::m_longitudeTrack},
            {&M2Particle::m_gravityTrack, &M2ModelParticle::m_gravityTrack},
            {&M2Particle::m_lifeTrack, &M2ModelParticle::m_lifeTrack},
            {&M2Particle::m_emissionRateTrack, &M2ModelParticle::m_emissionRateTrack},
            {&M2Particle::m_widthTrack, &M2ModelParticle::m_widthTrack},
            {&M2Particle::m_lengthTrack, &M2ModelParticle::m_lengthTrack},
            {&M2Particle::m_zsourceTrack, &M2ModelParticle::m_zsourceTrack},
        };

        /// Whether a record's track is evaluated: more than one sequence, or one of more keys than `pass` counts.
        bool Animated(const M2TrackBase& track, uint32_t pass)
        {
            const uint32_t sequences = track.m_sequenceTimes.m_count;
            if (sequences != 1)
                return sequences > 1;
            const auto* times = reinterpret_cast<const M2Array_unsignedint*>(static_cast<uintptr_t>(track.m_sequenceTimes.m_offset));
            return times->m_count > pass;
        }

        /// The address of instance bone `index` (formed only: the index is not checked).
        M2ModelBone* BoneAt(const CM2Model* model, uint16_t index)
        {
            return reinterpret_cast<M2ModelBone*>(reinterpret_cast<uintptr_t>(model->m_bones) + sizeof(M2ModelBone) * index);
        }

        /// An emitter's flags, read through its address: a missing emitter faults here, as the client does.
        uint32_t EmitterFlags(const CParticleEmitter2* emitter)
        {
            return *reinterpret_cast<const volatile uint32_t*>(reinterpret_cast<uintptr_t>(emitter) + kEmitterFlagsAt);
        }

        void AnimateParticle(CM2Model* self, uint32_t i)
        {
            CM2Shared* shared = self->m_shared;
            M2ModelParticle& state = self->m_particles[i];
            CParticleEmitter2* emitter = self->m_particleEmitters[i];
            if (!emitter && bind::g_switches.emitterGuard)
            {
                state.m_emitting = 0;
                state.m_active = 0;
                bind::NoteMissingEmitter(self, i);
                return;
            }
            M2Particle& record = format::ParticleAt(&shared->m_data->m_particles, i);
            M2ModelBone* bone = BoneAt(self, record.m_boneIndex);
            const uint32_t pass = self->m_uint90;

            if (Animated(record.m_visibilityTrack, pass))
                reinterpret_cast<AnimateByteFn>(off::M2AnimateTrack_uint8_t_uint8_t)(self, bone, &record.m_visibilityTrack,
                                                                                    &state.m_visibilityTrack, kDefaultVisibility);
            const bool visible = state.m_visibilityTrack.m_currentValue != 0;

            // HiddenRefraction looks the model's side up: asked last, of a visible enabled emitter only.
            state.m_emitting = visible && (EmitterFlags(emitter) & kUserEnabled) && !bind::HiddenRefraction(shared, record) ? 1 : 0;
            state.m_active = state.m_emitting || reinterpret_cast<HasLiveFn>(off::CParticleEmitter2::HasLiveParticles)(emitter, nullptr) ? 1 : 0;
            if (state.m_active)
                self->m_fFlags |= kHasActiveParticles;

            if (!visible && pass)
                return;
            const auto animate = reinterpret_cast<AnimateFloatFn>(off::M2AnimateTrack_float_float);
            for (const Parameter& p : kParameters)
            {
                if (!Animated(record.*p.record, pass))
                    continue;
                // Gravity: tested on the record's track, animated from the keys a newer model's extras may hold.
                const M2Track_float& source = p.record == &M2Particle::m_gravityTrack ? bind::GravityTrack(shared, i, record) : record.*p.record;
                animate(self, bone, &source, &(state.*p.state), kDefaultParameter);
            }
        }
    }

    void __fastcall CM2Model_AnimateParticlesMT(CM2Model* self, void* /*edx*/)
    {
        const uint32_t count = self->m_shared->m_data->m_particles.m_count;
        for (uint32_t i = 0; i < count; ++i)
            AnimateParticle(self, i);
    }
}
