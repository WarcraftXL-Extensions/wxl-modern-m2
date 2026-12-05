// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Model_AnimateParticleST: the main thread's part of one particle's animation, once a frame. What
// CM2Model_AnimateParticlesMT evaluated into the particle's instance state goes to its emitter:
// - its emission: continuous (DATA_EMITTING, 0x1, follows the state's emitting mark), or a burst (record flag 0x8000)
//   that is armed while the particle is visible with a positive emission rate, and pends (BURST_PENDING, 0x40) once
//   each time it becomes armed;
// - its emission rate through the emitter's own SetEmissionRate (0 while it does not emit), every frame;
// - while the particle is visible, or before the model's first whole animation, each animated parameter track's value
//   (speed, variation, gravity, life into the parameters; width, length, latitude, longitude through the emitter's
//   own setters; source height through SetZsource), then the model's effective alpha, clamped to [0, 1], as its alpha
//   scale.
// An active particle's emitter is then placed in the world and stepped: its matrix is a quarter turn about z, times the
// record's position in its bone, times the bone's view-space matrix, times the scene's inverse view, multiplied in that
// association by the client's own matrix functions so that every float is the client's. Last, each model the emitter
// carries as particles is animated with the model's colours and alphas and given its lighting.
//
// Records are read at their model's stride (format::ParticleAt). A particle without an emitter is skipped while
// EmitterGuard is on. A newer model's hidden refraction particle never arms its burst (bind::HiddenRefraction), and a newer
// particle whose EXP2/EXPT entry gives its source height keeps it (bind::OwnZSource).

#include "native/Natives.hpp"

#include "bind/Newer.hpp"
#include "client/Types.hpp"
#include "format/Records.hpp"
#include "bind/Records.hpp"

#include "wxl/offsets/C44Matrix.hpp"
#include "wxl/offsets/CM2Model.hpp"
#include "wxl/offsets/CParticleEmitter2.hpp"
#include "wxl/offsets/free/O.hpp"

#include <cstdint>

namespace wxl_modern_m2::native
{
    namespace
    {
        using namespace client;
        namespace off = ::wxl::offsets;

        constexpr uint32_t kInitialized = 0x1;   ///< CM2Model::m_fFlags: M2_INITIALIZED
        constexpr uint32_t kBurst = 0x8000;      ///< M2Particle::m_flags: the particle emits in bursts
        constexpr uint32_t kDataEmitting = 0x1;  ///< CParticleEmitter2::m_flags: emits continuously
        constexpr uint32_t kBurstPending = 0x40; ///< CParticleEmitter2::m_flags: one burst to emit
        constexpr uintptr_t kEmitterFlagsAt = 0x134; ///< where CParticleEmitter2::m_flags lies (client/Types.hpp)

        // The emitter's own setters: entries of its virtual table (thiscall, one float).
        enum Setter : uint32_t
        {
            kSetWidth = 6,
            kSetHeight = 7,
            kSetLatitude = 8,
            kSetLongitude = 9,
            kSetEmissionRate = 10,
        };
        using SetterFn = void(__fastcall*)(CParticleEmitter2*, void*, float);

        // The client's functions called (thiscall but for the matrix product, cdecl: result, left, right).
        using SetZsourceFn = void(__fastcall*)(CParticleEmitter2*, void*, float);
        using UpdateFn = void(__fastcall*)(CParticleEmitter2*, void*, float deltaTime, const C44Matrix& emitter,
                                           const C3Vector& camera, const C44Matrix* frameOfReference);
        using ModelCountFn = uint32_t(__fastcall*)(CParticleEmitter2*, void*);
        using ModelAtFn = CM2Model*(__fastcall*)(CParticleEmitter2*, void*, uint32_t& index);
        using AnimateMTFn = decltype(&CM2Model_AnimateMT);
        using AnimateSTFn = decltype(&CM2Model_AnimateST);
        using TranslateFn = C44Matrix*(__fastcall*)(C44Matrix*, void*, const C3Vector&);
        using MultiplyAssignFn = C44Matrix&(__fastcall*)(C44Matrix*, void*, const C44Matrix&);
        using MultiplyFn = C44Matrix*(__cdecl*)(C44Matrix* result, const C44Matrix& left, const C44Matrix& right);

        /// The quarter turn about z an emitter's matrix starts from (row vectors: x goes to y, y to -x). The matrices handed
        /// to the client's matrix functions are 16-aligned, whatever loads they use.
        alignas(16) constexpr C44Matrix kQuarterTurn{0.0f, 1.0f, 0.0f, 0.0f,  -1.0f, 0.0f, 0.0f, 0.0f,
                                         0.0f, 0.0f, 1.0f, 0.0f,  0.0f, 0.0f, 0.0f, 1.0f};

        /// Whether a record's track is applied: more than one sequence, or one of more keys than `pass` counts.
        bool Animated(const M2TrackBase& track, uint32_t pass)
        {
            const uint32_t sequences = track.m_sequenceTimes.m_count;
            if (sequences != 1)
                return sequences > 1;
            const auto* times = reinterpret_cast<const M2Array_unsignedint*>(static_cast<uintptr_t>(track.m_sequenceTimes.m_offset));
            return times->m_count > pass;
        }

        void Set(CParticleEmitter2* emitter, Setter entry, float value)
        {
            reinterpret_cast<SetterFn>(emitter->vftable[entry])(emitter, nullptr, value);
        }

        /// The model's effective alpha as an emitter's alpha scale: below 0 is 0, from 1 on is 1 (NaN and -0 kept).
        float AlphaScale(float alpha)
        {
            if (alpha < 0.0f)
                return 0.0f;
            return alpha >= 1.0f ? 1.0f : alpha;
        }

        /// The emitter's emission: continuous, or a burst pending once each time it is armed.
        void Emission(const CM2Shared* shared, const M2Particle& record, M2ModelParticle& state, CParticleEmitter2* emitter)
        {
            if (!(record.m_flags & kBurst))
            {
                if (state.m_emitting == 1)
                    emitter->m_flags |= kDataEmitting;
                else
                    emitter->m_flags &= ~kDataEmitting;
                return;
            }
            const bool armed = state.m_visibilityTrack.m_currentValue != 0 && state.m_emissionRateTrack.m_currentValue > 0.0f &&
                               !bind::HiddenRefraction(shared, record);
            if (!armed)
            {
                state.m_burstFired = 0;
                return;
            }
            if (!state.m_burstFired)
                emitter->m_flags |= kBurstPending;
            state.m_burstFired = 1;
        }

        /// Each animated parameter track's value to the emitter, then the alpha scale.
        void Parameters(const CM2Model* self, uint32_t index, const M2Particle& record, const M2ModelParticle& state,
                        CParticleEmitter2* emitter)
        {
            const uint32_t pass = self->m_uint90;
            CParticleEmitter2_Params& params = emitter->m_params;
            if (Animated(record.m_speedTrack, pass))
                params.m_speed = state.m_speedTrack.m_currentValue;
            if (Animated(record.m_variationTrack, pass))
                params.m_variation = state.m_variationTrack.m_currentValue;
            if (Animated(record.m_gravityTrack, pass))
                params.m_gravity = state.m_gravityTrack.m_currentValue;
            if (Animated(record.m_lifeTrack, pass))
                params.m_life = state.m_lifeTrack.m_currentValue;
            if (Animated(record.m_widthTrack, pass))
                Set(emitter, kSetWidth, state.m_widthTrack.m_currentValue);
            if (Animated(record.m_lengthTrack, pass))
                Set(emitter, kSetHeight, state.m_lengthTrack.m_currentValue);
            if (Animated(record.m_latitudeTrack, pass))
                Set(emitter, kSetLatitude, state.m_latitudeTrack.m_currentValue);
            if (Animated(record.m_longitudeTrack, pass))
                Set(emitter, kSetLongitude, state.m_longitudeTrack.m_currentValue);
            // OwnZSource looks the model's side up: asked of an animated track only.
            if (Animated(record.m_zsourceTrack, pass) && !bind::OwnZSource(self->m_shared, index))
                reinterpret_cast<SetZsourceFn>(off::CParticleEmitter2::SetZsource)(emitter, nullptr, state.m_zsourceTrack.m_currentValue);
            emitter->m_alphaScale = AlphaScale(self->m_effectiveAlpha);
        }

        /// The emitter's matrix: quarter turn x (record's position x bone matrix) x inverse view, by the client's functions.
        C44Matrix Placement(const CM2Model* self, const M2Particle& record)
        {
            const auto* bone = reinterpret_cast<const C44Matrix*>(reinterpret_cast<uintptr_t>(self->m_boneMatrices) +
                                                                  sizeof(C44Matrix) * record.m_boneIndex);
            alignas(16) C44Matrix inBone = *bone;
            reinterpret_cast<TranslateFn>(off::C44Matrix::Translate)(&inBone, nullptr, record.m_position);
            reinterpret_cast<MultiplyAssignFn>(off::C44Matrix::operator_mul_assign)(&inBone, nullptr, self->m_scene->m_viewInv);
            alignas(16) C44Matrix placed;
            reinterpret_cast<MultiplyFn>(off::operator_mul_4C1F00)(&placed, kQuarterTurn, inBone);
            return placed;
        }

        /// Each model the emitter carries as particles, animated as the model is and given its lighting.
        void ParticleModels(CM2Model* self, CParticleEmitter2* emitter)
        {
            const uint32_t count = reinterpret_cast<ModelCountFn>(off::CParticleEmitter2::GetNumParticleModels)(emitter, nullptr);
            for (uint32_t k = 0; k < count; ++k)
            {
                uint32_t asked = k; // the call may write it: k itself is kept
                CM2Model* model = reinterpret_cast<ModelAtFn>(off::CParticleEmitter2::GetParticleModelInternal)(emitter, nullptr, asked);
                reinterpret_cast<AnimateMTFn>(off::CM2Model::AnimateMT)(model, nullptr, &self->m_scene->m_view, self->m_diffuseColor,
                                                                        self->m_emissiveColor, self->m_effectiveAlpha, self->m_alpha);
                reinterpret_cast<AnimateSTFn>(off::CM2Model::AnimateST)(model, nullptr);
                model->m_currentLighting = self->m_currentLighting;
            }
        }

        /// A missing emitter's flags read through its address: it faults there, as the client does.
        void FaultOnMissing(const CParticleEmitter2* emitter)
        {
            (void)*reinterpret_cast<const volatile uint32_t*>(reinterpret_cast<uintptr_t>(emitter) + kEmitterFlagsAt);
        }
    }

    void __fastcall CM2Model_AnimateParticleST(CM2Model* self, void* /*edx*/, float deltaTime, uint32_t index)
    {
        if (!(self->m_fFlags & kInitialized))
            return;
        CParticleEmitter2* emitter = self->m_particleEmitters[index];
        if (!emitter)
        {
            // Left out by CM2Model_AnimateParticlesMT while EmitterGuard is on; the client's fault otherwise.
            if (!bind::g_switches.emitterGuard)
                FaultOnMissing(emitter);
            return;
        }
        CM2Shared* shared = self->m_shared;
        M2ModelParticle& state = self->m_particles[index];
        const M2Particle& record = format::ParticleAt(&shared->m_data->m_particles, index);

        Emission(shared, record, state, emitter);
        Set(emitter, kSetEmissionRate, state.m_emitting == 1 ? state.m_emissionRateTrack.m_currentValue : 0.0f);
        if (state.m_visibilityTrack.m_currentValue != 0 || !self->m_uint90)
            Parameters(self, index, record, state, emitter);

        if (state.m_active != 1)
            return;
        alignas(16) const C44Matrix placed = Placement(self, record);
        CM2Scene* scene = self->m_scene;
        const auto& camera = *reinterpret_cast<const C3Vector*>(&scene->m_viewInv.d0);
        reinterpret_cast<UpdateFn>(off::CParticleEmitter2::Update)(emitter, nullptr, deltaTime, placed, camera,
                                                                   static_cast<const C44Matrix*>(self->m_frameOfReference));
        ParticleModels(self, emitter);
    }
}
