// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Model_AnimateST: the main thread's pass over an initialized model instance, once a frame after its AnimateMT.
// The track values AnimateMT evaluated go to the client objects that carry them, in this order:
// - the model takes its attachment parent's 0x8000 flag, and its lighting: its own, or the parent's current one unless
//   the parent was created with flag 0x1 (its own again when the parent has none);
// - each light: a visible point light its position (record position, through its bone, then the inverse view), any
//   other visible light its direction (the bone's z row negated, turned by the inverse view's 3x3), then its
//   visibility and the scene's frame stamp;
// - each camera (bind::CameraAt: a newer model's 0x74 record read into the client's layout): position and target,
//   track value plus record base, through the model's matrix then the inverse view, and its roll;
// - the time since the model's last emitter update, in seconds, and the update time kept;
// - each ribbon's emitter: colour, height above and below and texture slot when their record track is animated (more
//   than one sequence, or one of more times than the model's pass count), alpha times the model's effective alpha,
//   enabled by its visibility, and, while the model is flagged 0x8000, placed (bone matrix, translated to the record's
//   position, times the inverse view) and updated; the first ribbon is traced (diagnostics::TraceRibbon);
// - each particle by the client's CM2Model::AnimateParticleST;
// - the model put at the head of its scene's draw list (flag 0x8) and particle list (flags 0x400 and 0x10000);
// - each attached child that shows (attachment index 0xFFFF and flag 0x40000, or its attachment track's value) by the
//   client's CM2Model::AnimateST;
// - an effective alpha of exactly 1 marks the model's first pass done (m_uint90).
// The client's functions are called by their addresses (vector and matrix products included, so every float is the
// client's); nothing is checked that the client does not check.

#include "native/Natives.hpp"

#include "bind/Records.hpp"
#include "client/Types.hpp"
#include "diagnostics/RibbonTrace.hpp"

#include "wxl/offsets/C44Matrix.hpp"
#include "wxl/offsets/CM2Light.hpp"
#include "wxl/offsets/CM2Model.hpp"
#include "wxl/offsets/CRibbonEmitter.hpp"
#include "wxl/offsets/free/C.hpp"
#include "wxl/offsets/free/O.hpp"

#include <cstdint>

namespace wxl_modern_m2::native
{
    namespace
    {
        using namespace client;
        namespace off = ::wxl::offsets;

        // CM2Model::m_fFlags.
        constexpr uint32_t kInitialized = 0x1;
        constexpr uint32_t kDrawn = 0x8;            ///< put in the scene's draw list
        constexpr uint32_t kParticleList = 0x400;   ///< with kParticleListToo: put in the scene's particle list
        constexpr uint32_t kRibbonsPlaced = 0x8000; ///< ribbons placed and updated; taken from the attachment parent
        constexpr uint32_t kParticleListToo = 0x10000;
        constexpr uint32_t kShownUnattached = 0x40000; ///< a child of attachment index kNoAttachment shows
        // CM2Model::m_flags (creation flags).
        constexpr uint32_t kOwnLighting = 0x1; ///< a parent's children keep their own lighting

        constexpr uint32_t kNoAttachment = 0xFFFF; ///< CM2Model::m_attachmentIndex of a child not at an attachment
        constexpr uint16_t kPointLight = 1;        ///< M2Light::m_type
        constexpr float kSecondsPerMillisecond = 0.001f;

        // CCamera's fields the cameras set (CameraSetCoord, CameraSetFloat).
        constexpr int32_t kCameraPosition = 7, kCameraTarget = 8, kCameraRoll = 5;

        // The client's functions called (thiscall but for the vector product and the camera setters, cdecl).
        using VectorTimesMatrixFn = C3Vector*(__cdecl*)(C3Vector* result, const C3Vector* vector, const C44Matrix* matrix);
        using LightVectorFn = void(__fastcall*)(CM2Light*, void*, const C3Vector*);
        using LightVisibleFn = void(__fastcall*)(CM2Light*, void*, int32_t);
        using CameraCoordFn = void(__cdecl*)(CCamera*, int32_t field, const C3Vector*, int32_t mask);
        /// Variadic in the client: the value read through the address of the slot after the field.
        using CameraFloatFn = void(__cdecl*)(CCamera*, int32_t field, float);
        using RibbonColorFn = void(__fastcall*)(CRibbonEmitter*, void*, float, float, float);
        using RibbonFloatFn = void(__fastcall*)(CRibbonEmitter*, void*, float);
        using RibbonUintFn = void(__fastcall*)(CRibbonEmitter*, void*, uint32_t);
        using RibbonEnabledFn = void(__fastcall*)(CRibbonEmitter*, void*, int32_t);
        using RibbonPosFn = void(__fastcall*)(CRibbonEmitter*, void*, const C44Matrix*, const C3Vector*, const C44Matrix*);
        using RibbonUpdateFn = void(__fastcall*)(CRibbonEmitter*, void*, float, int32_t);
        using TranslateFn = C44Matrix*(__fastcall*)(C44Matrix*, void*, const C3Vector&);
        using MultiplyAssignFn = C44Matrix&(__fastcall*)(C44Matrix*, void*, const C44Matrix&);
        using AnimateParticleFn = decltype(&CM2Model_AnimateParticleST);
        using AnimateFn = decltype(&CM2Model_AnimateST);

        template <class T>
        T* At(uint32_t address)
        {
            return reinterpret_cast<T*>(static_cast<uintptr_t>(address));
        }

        /// `v` through `first`, then through `second`, by the client's vector product.
        C3Vector Through(const C3Vector& v, const C44Matrix& first, const C44Matrix& second)
        {
            const auto times = reinterpret_cast<VectorTimesMatrixFn>(off::operator_mul_4C21B0);
            C3Vector once, twice;
            times(&once, &v, &first);
            times(&twice, &once, &second);
            return twice;
        }

        /// (p + q) + r, each product and sum rounded to a float on its own (no contraction).
        float Sum(float p, float q, float r)
        {
            const float pq = p + q;
            return pq + r;
        }

        /// A directional light's direction: the bone's z row negated, turned by the inverse view without translation.
        C3Vector Direction(const C44Matrix& bone, const C44Matrix& v)
        {
            const float x = -bone.c0, y = -bone.c1, z = -bone.c2;
            const float ax = v.a0 * x, bx = v.b0 * y, cx = v.c0 * z;
            const float ay = v.a1 * x, by = v.b1 * y, cy = v.c1 * z;
            const float az = v.a2 * x, bz = v.b2 * y, cz = v.c2 * z;
            return {Sum(cx, bx, ax), Sum(ay, by, cy), Sum(az, bz, cz)};
        }

        C3Vector Plus(const C3Vector& a, const C3Vector& b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }

        /// The attachment parent's 0x8000 flag and the lighting the model draws with.
        void FromParent(CM2Model* self)
        {
            const CM2Model* parent = self->m_attachParent;
            if (parent)
                self->m_fFlags = (self->m_fFlags & ~kRibbonsPlaced) | (parent->m_fFlags & kRibbonsPlaced);
            CM2Lighting* lighting = !parent || (parent->m_flags & kOwnLighting) ? &self->m_lighting : parent->m_currentLighting;
            self->m_currentLighting = lighting ? lighting : &self->m_lighting;
        }

        void Lights(CM2Model* self, const M2Data& data, const CM2Scene& scene)
        {
            const auto* records = At<const M2Light>(data.m_lights.m_offset);
            for (uint32_t i = 0; i < data.m_lights.m_count; ++i)
            {
                const M2Light& record = records[i];
                M2ModelLight& state = self->m_lights[i];
                CM2Light* light = &state.m_light;
                const bool visible = state.m_enabled != 0 && state.m_visibilityTrack.m_currentValue != 0;
                if (visible)
                {
                    const C44Matrix& bone = self->m_boneMatrices[record.m_bone];
                    if (record.m_type == kPointLight)
                    {
                        const C3Vector position = Through(record.m_position, bone, scene.m_viewInv);
                        reinterpret_cast<LightVectorFn>(off::CM2Light::SetPosition)(light, nullptr, &position);
                    }
                    else
                    {
                        const C3Vector direction = Direction(bone, scene.m_viewInv);
                        reinterpret_cast<LightVectorFn>(off::CM2Light::SetDirection)(light, nullptr, &direction);
                    }
                }
                reinterpret_cast<LightVisibleFn>(off::CM2Light::SetVisible)(light, nullptr, visible ? 1 : 0);
                light->m_stamp = scene.m_frameStamp;
            }
        }

        void Cameras(CM2Model* self, M2Data* data, const CM2Scene& scene)
        {
            const auto setCoord = reinterpret_cast<CameraCoordFn>(off::CameraSetCoord);
            for (uint32_t i = 0; i < data->m_cameras.m_count; ++i)
            {
                M2Camera local{};
                const M2Camera* record = bind::CameraAt(self->m_shared, data, i, local);
                const M2ModelCamera& state = self->m_cameras[i];
                const C3Vector position =
                    Through(Plus(state.m_positionTrack.m_currentValue, record->m_positionBase), self->m_matrixF4, scene.m_viewInv);
                setCoord(state.m_camera, kCameraPosition, &position, 0);
                const C3Vector target =
                    Through(Plus(state.m_targetTrack.m_currentValue, record->m_targetPositionBase), self->m_matrixF4, scene.m_viewInv);
                setCoord(state.m_camera, kCameraTarget, &target, 0);
                reinterpret_cast<CameraFloatFn>(off::CameraSetFloat)(state.m_camera, kCameraRoll, state.m_rollTrack.m_currentValue);
            }
        }

        /// Whether a ribbon record's track is applied: more than one sequence, or one of more times than `pass` counts.
        bool Animated(const M2TrackBase& track, uint32_t pass)
        {
            const uint32_t sequences = track.m_sequenceTimes.m_count;
            if (sequences != 1)
                return sequences > 1;
            return At<const M2Array_unsignedint>(track.m_sequenceTimes.m_offset)->m_count > pass;
        }

        void Ribbons(CM2Model* self, const M2Data& data, const CM2Scene& scene, float delta)
        {
            const auto* records = At<const M2Ribbon>(data.m_ribbons.m_offset);
            for (uint32_t i = 0; i < data.m_ribbons.m_count; ++i)
            {
                const M2Ribbon& record = records[i];
                const M2ModelRibbon& state = self->m_ribbons[i];
                CRibbonEmitter* emitter = self->m_ribbonEmitters[i];
                const uint32_t pass = self->m_uint90;
                if (Animated(record.m_colorTrack, pass))
                {
                    const C3Vector& color = state.m_colorTrack.m_currentValue;
                    reinterpret_cast<RibbonColorFn>(off::CRibbonEmitter::SetColor)(emitter, nullptr, color.x, color.y, color.z);
                }
                const float alpha = state.m_alphaTrack.m_currentValue * self->m_effectiveAlpha;
                reinterpret_cast<RibbonFloatFn>(off::CRibbonEmitter::SetAlpha)(emitter, nullptr, alpha);
                if (Animated(record.m_heightAboveTrack, pass))
                    reinterpret_cast<RibbonFloatFn>(off::CRibbonEmitter::SetAbove)(emitter, nullptr, state.m_heightAboveTrack.m_currentValue);
                if (Animated(record.m_heightBelowTrack, pass))
                    reinterpret_cast<RibbonFloatFn>(off::CRibbonEmitter::SetBelow)(emitter, nullptr, state.m_heightBelowTrack.m_currentValue);
                if (Animated(record.m_textureSlotTrack, pass))
                    reinterpret_cast<RibbonUintFn>(off::CRibbonEmitter::SetTexSlot)(emitter, nullptr,
                                                                                    uint32_t{state.m_textureSlotTrack.m_currentValue});

                // The matrices handed to the client's matrix functions are 16-aligned, whatever loads they use.
                alignas(16) C44Matrix placed = self->m_boneMatrices[record.m_boneIndex];
                reinterpret_cast<TranslateFn>(off::C44Matrix::Translate)(&placed, nullptr, record.m_position);
                reinterpret_cast<MultiplyAssignFn>(off::C44Matrix::operator_mul_assign)(&placed, nullptr, scene.m_viewInv);

                const bool shown = state.m_visibilityTrack.m_currentValue != 0;
                reinterpret_cast<RibbonEnabledFn>(off::CRibbonEmitter::SetDataEnabled)(emitter, nullptr, shown ? 1 : 0);
                if (self->m_fFlags & kRibbonsPlaced)
                {
                    const C3Vector origin{0.0f, 0.0f, 0.0f};
                    reinterpret_cast<RibbonPosFn>(off::CRibbonEmitter::SetPos)(emitter, nullptr, &placed, &origin,
                                                                             static_cast<const C44Matrix*>(self->m_frameOfReference));
                    reinterpret_cast<RibbonUpdateFn>(off::CRibbonEmitter::Update)(emitter, nullptr, delta, shown ? 0 : 1);
                }
                if (i == 0)
                    diagnostics::TraceRibbon(self, emitter, alpha);
            }
        }

        /// `self` put at the head of a scene list through its links `prev` and `next` (no check that it is in already).
        void PushFront(CM2Model* self, CM2Model*& head, CM2Model** CM2Model::*prev, CM2Model* CM2Model::*next)
        {
            CM2Model* first = head;
            self->*prev = &head;
            self->*next = first;
            head = self;
            if (first)
                first->*prev = &(self->*next);
        }

        /// Whether an attached child shows: by its own flag when at no attachment, else by its attachment's track.
        bool Shows(const CM2Model* self, const CM2Model* child)
        {
            if (child->m_attachmentIndex == kNoAttachment)
                return (child->m_fFlags & kShownUnattached) != 0;
            return self->m_attachments[child->m_attachmentIndex].m_currentValue != 0;
        }
    }

    void __fastcall CM2Model_AnimateST(CM2Model* self, void* /*edx*/)
    {
        if (!(self->m_fFlags & kInitialized))
            return;
        FromParent(self);
        CM2Scene* scene = self->m_scene;
        M2Data* data = self->m_shared->m_data;
        Lights(self, *data, *scene);
        Cameras(self, data, *scene);

        // Milliseconds since the last update, unsigned and wrapping, in seconds.
        const uint32_t elapsed = scene->m_time - self->m_lastEmitterTime;
        const float delta = static_cast<float>(elapsed) * kSecondsPerMillisecond;
        self->m_lastEmitterTime = scene->m_time;

        Ribbons(self, *data, *scene, delta);
        const auto animateParticle = reinterpret_cast<AnimateParticleFn>(off::CM2Model::AnimateParticleST);
        for (uint32_t i = 0; i < data->m_particles.m_count; ++i)
            animateParticle(self, nullptr, delta, i);

        const uint32_t flags = self->m_fFlags; // as the particles left them
        if (flags & kDrawn)
            PushFront(self, scene->m_drawList, &CM2Model::m_drawPrev, &CM2Model::m_drawNext);
        if ((flags & kParticleList) && (flags & kParticleListToo))
            PushFront(self, scene->m_particleList, &CM2Model::m_particlePrev, &CM2Model::m_particleNext);

        const auto animate = reinterpret_cast<AnimateFn>(off::CM2Model::AnimateST);
        for (CM2Model* child = self->m_attachList; child; child = child->m_attachNext)
            if (Shows(self, child))
                animate(child, nullptr);

        if (self->m_effectiveAlpha == 1.0f)
            self->m_uint90 = 1;
    }
}
