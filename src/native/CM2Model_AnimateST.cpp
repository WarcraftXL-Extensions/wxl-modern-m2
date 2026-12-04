// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Model::AnimateST: newer cameras in the client's layout.

// baseline: gen/CM2Model_AnimateST.gen.cpp 0xd6e06beee5aa6863

#include "diagnostics/RibbonTrace.hpp"
#include "gen/Types.gen.hpp"
#include "native/Records.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/C44Matrix.hpp"
#include "wxl/offsets/CM2Light.hpp"
#include "wxl/offsets/CM2Model.hpp"
#include "wxl/offsets/CRibbonEmitter.hpp"
#include "wxl/offsets/free/C.hpp"
#include "wxl/offsets/free/O.hpp"

namespace wxl_modern_m2::native
{
    using namespace wxl_modern_m2::gen;

    namespace
    {
        namespace stock
        {
            inline const auto CM2Light_SetPosition = reinterpret_cast<void(__fastcall*)(CM2Light*, void*, const C3Vector &)>(::wxl::offsets::CM2Light::SetPosition);
            inline const auto op_mul_004C21B0 = reinterpret_cast<C3Vector*(__cdecl*)(C3Vector*, const C3Vector &, const C44Matrix &)>(::wxl::offsets::operator_mul_4C21B0);
            inline const auto CM2Light_SetDirection = reinterpret_cast<void(__fastcall*)(CM2Light*, void*, const C3Vector &)>(::wxl::offsets::CM2Light::SetDirection);
            inline const auto CM2Light_SetVisible = reinterpret_cast<void(__fastcall*)(CM2Light*, void*, int32_t)>(::wxl::offsets::CM2Light::SetVisible);
            inline const auto CameraSetCoord = reinterpret_cast<void(__cdecl*)(CCamera *, uint32_t, const C3Vector &, uint32_t)>(::wxl::offsets::CameraSetCoord);
            inline const auto CameraSetFloat = reinterpret_cast<void(__cdecl*)(CCamera *, uint32_t, float)>(::wxl::offsets::CameraSetFloat);
            inline const auto CRibbonEmitter_SetColor = reinterpret_cast<void(__fastcall*)(CRibbonEmitter*, void*, float, float, float)>(::wxl::offsets::CRibbonEmitter::SetColor);
            inline const auto CRibbonEmitter_SetAlpha = reinterpret_cast<void(__fastcall*)(CRibbonEmitter*, void*, float)>(::wxl::offsets::CRibbonEmitter::SetAlpha);
            inline const auto CRibbonEmitter_SetAbove = reinterpret_cast<void(__fastcall*)(CRibbonEmitter*, void*, float)>(::wxl::offsets::CRibbonEmitter::SetAbove);
            inline const auto CRibbonEmitter_SetBelow = reinterpret_cast<void(__fastcall*)(CRibbonEmitter*, void*, float)>(::wxl::offsets::CRibbonEmitter::SetBelow);
            inline const auto CRibbonEmitter_SetTexSlot = reinterpret_cast<void(__fastcall*)(CRibbonEmitter*, void*, uint32_t)>(::wxl::offsets::CRibbonEmitter::SetTexSlot);
            inline const auto C44Matrix_Translate = reinterpret_cast<void(__fastcall*)(C44Matrix*, void*, const C3Vector &)>(::wxl::offsets::C44Matrix::Translate);
            inline const auto C44Matrix_op_mul_set = reinterpret_cast<C44Matrix &(__fastcall*)(C44Matrix*, void*, const C44Matrix &)>(::wxl::offsets::C44Matrix::operator_mul_assign);
            inline const auto CRibbonEmitter_SetDataEnabled = reinterpret_cast<void(__fastcall*)(CRibbonEmitter*, void*, int32_t)>(::wxl::offsets::CRibbonEmitter::SetDataEnabled);
            inline const auto CRibbonEmitter_SetPos = reinterpret_cast<void(__fastcall*)(CRibbonEmitter*, void*, const C44Matrix &, const C3Vector &, const C44Matrix *)>(::wxl::offsets::CRibbonEmitter::SetPos);
            inline const auto CRibbonEmitter_Update = reinterpret_cast<void(__fastcall*)(CRibbonEmitter*, void*, float, int32_t)>(::wxl::offsets::CRibbonEmitter::Update);
            inline const auto CM2Model_AnimateParticleST = reinterpret_cast<void(__fastcall*)(CM2Model*, void*, float, uint32_t)>(::wxl::offsets::CM2Model::AnimateParticleST);
            inline const auto CM2Model_AnimateST = reinterpret_cast<void(__fastcall*)(CM2Model*, void*)>(::wxl::offsets::CM2Model::AnimateST);
        }
    }

    // C3Vector::C3Vector, inlined in Wow.exe: a function of its own here.
    static void __cdecl C3Vector_ctor(C3Vector* self)
    {
        self->x = 0.0f;
        self->y = 0.0f;
        self->z = 0.0f;
    }

    // M2Array<M2Light>::Data, inlined in Wow.exe: a function of its own here.
    static M2Light * __cdecl M2Array_M2Light_Data(M2Array_M2Light* self)
    {
        using T [[maybe_unused]] = M2Light;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2Light>::operator[], inlined in Wow.exe: a function of its own here.
    static M2Light & __cdecl M2Array_M2Light_operator(M2Array_M2Light* self, uint32_t index)
    {
        using T [[maybe_unused]] = M2Light;
        return M2Array_M2Light_Data(const_cast<M2Array_M2Light*>(self))[index];
    }

    // M2Array<M2Camera>::Data, inlined in Wow.exe: a function of its own here.
    static M2Camera * __cdecl M2Array_M2Camera_Data(M2Array_M2Camera* self)
    {
        using T [[maybe_unused]] = M2Camera;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2Camera>::operator[], inlined in Wow.exe: a function of its own here.
    static M2Camera & __cdecl M2Array_M2Camera_operator(M2Array_M2Camera* self, uint32_t index)
    {
        using T [[maybe_unused]] = M2Camera;
        return M2Array_M2Camera_Data(const_cast<M2Array_M2Camera*>(self))[index];
    }

    // M2Array<M2Ribbon>::Data, inlined in Wow.exe: a function of its own here.
    static M2Ribbon * __cdecl M2Array_M2Ribbon_Data(M2Array_M2Ribbon* self)
    {
        using T [[maybe_unused]] = M2Ribbon;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2Ribbon>::operator[], inlined in Wow.exe: a function of its own here.
    static M2Ribbon & __cdecl M2Array_M2Ribbon_operator(M2Array_M2Ribbon* self, uint32_t index)
    {
        using T [[maybe_unused]] = M2Ribbon;
        return M2Array_M2Ribbon_Data(const_cast<M2Array_M2Ribbon*>(self))[index];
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

    // CM2Model::AnimateST, Wow.exe 0x00828A00 (thiscall).
    void __fastcall CM2Model_AnimateST(CM2Model* self, void* /* edx */)
    {
        if (!(self->m_fFlags & 1)) {
            return;
        }

        M2Data* data = self->m_shared->m_data;
        CM2Model* parent = self->m_attachParent;

        if (!parent || (self->m_fFlags ^= (self->m_fFlags ^ parent->m_fFlags) & 0x8000, parent->m_flags & 1)) {
            self->m_currentLighting = &self->m_lighting;
        } else {
            self->m_currentLighting = parent->m_currentLighting;
        }

        if (!self->m_currentLighting) {
            self->m_currentLighting = &self->m_lighting;
        }

        for (uint32_t i = 0; i < data->m_lights.m_count; i++) {
            M2ModelLight* light = &self->m_lights[i];
            M2Light* lightData = &M2Array_M2Light_operator(&(data->m_lights), i);
            int32_t visible;

            if (light->m_enabled && light->m_visibilityTrack.m_currentValue) {
                visible = 1;

                if (lightData->m_type == 1) {
                    stock::CM2Light_SetPosition(&(light->m_light), nullptr, [&] { C3Vector wxl_r; stock::op_mul_004C21B0(&wxl_r, [&] { C3Vector wxl_r; stock::op_mul_004C21B0(&wxl_r, lightData->m_position, self->m_boneMatrices[lightData->m_bone]); return wxl_r; }(), self->m_scene->m_viewInv); return wxl_r; }());
                } else {
                    C44Matrix& boneMatrix = self->m_boneMatrices[lightData->m_bone];
                    float x = -boneMatrix.c0;
                    float y = -boneMatrix.c1;
                    float z = -boneMatrix.c2;
                    C44Matrix& view = self->m_scene->m_viewInv;
                    float dy = view.c1 * z + view.b1 * y + view.a1 * x;
                    float dz = view.c2 * z + view.b2 * y + view.a2 * x;
                    float dx = x * view.a0 + (y * view.b0 + z * view.c0);
                    stock::CM2Light_SetDirection(&(light->m_light), nullptr, C3Vector(dx, dy, dz));
                }
            } else {
                visible = 0;
            }

            stock::CM2Light_SetVisible(&(light->m_light), nullptr, visible);
            light->m_light.m_stamp = self->m_scene->m_frameStamp;
        }

        for (uint32_t i = 0; i < data->m_cameras.m_count; i++) {
            M2ModelCamera* camera = &self->m_cameras[i];
            M2Camera cameraLocal{};
            M2Camera* cameraData = CameraAt(self->m_shared, data, i, cameraLocal); // the client's layout

            C3Vector position = [&] { C3Vector wxl_t; C3Vector_ctor(&wxl_t); return wxl_t; }();
            position.x = camera->m_positionTrack.m_currentValue.x + cameraData->m_positionBase.x;
            position.y = cameraData->m_positionBase.y + camera->m_positionTrack.m_currentValue.y;
            position.z = cameraData->m_positionBase.z + camera->m_positionTrack.m_currentValue.z;
            stock::CameraSetCoord(camera->m_camera, 7, [&] { C3Vector wxl_r; stock::op_mul_004C21B0(&wxl_r, [&] { C3Vector wxl_r; stock::op_mul_004C21B0(&wxl_r, position, self->m_matrixF4); return wxl_r; }(), self->m_scene->m_viewInv); return wxl_r; }(), 0);

            C3Vector target = [&] { C3Vector wxl_t; C3Vector_ctor(&wxl_t); return wxl_t; }();
            target.x = cameraData->m_targetPositionBase.x + camera->m_targetTrack.m_currentValue.x;
            target.y = camera->m_targetTrack.m_currentValue.y + cameraData->m_targetPositionBase.y;
            target.z = camera->m_targetTrack.m_currentValue.z + cameraData->m_targetPositionBase.z;
            stock::CameraSetCoord(camera->m_camera, 8, [&] { C3Vector wxl_r; stock::op_mul_004C21B0(&wxl_r, [&] { C3Vector wxl_r; stock::op_mul_004C21B0(&wxl_r, target, self->m_matrixF4); return wxl_r; }(), self->m_scene->m_viewInv); return wxl_r; }(), 0);

            stock::CameraSetFloat(camera->m_camera, 5, camera->m_rollTrack.m_currentValue);
        }

        uint32_t time = self->m_scene->m_time;
        uint32_t elapsed = time - self->m_lastEmitterTime;
        float deltaTime = elapsed * 0.001f;
        self->m_lastEmitterTime = time;

        for (uint32_t i = 0; i < data->m_ribbons.m_count; i++) {
            M2Ribbon* ribbonData = &M2Array_M2Ribbon_operator(&(data->m_ribbons), i);
            CRibbonEmitter* emitter = self->m_ribbonEmitters[i];
            M2ModelRibbon* ribbon = &self->m_ribbons[i];

            if (ribbonData->m_colorTrack.m_sequenceTimes.m_count > 1 || (ribbonData->m_colorTrack.m_sequenceTimes.m_count == 1 && M2Array_M2Array_operator(&(ribbonData->m_colorTrack.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                stock::CRibbonEmitter_SetColor(emitter, nullptr, ribbon->m_colorTrack.m_currentValue.x, ribbon->m_colorTrack.m_currentValue.y, ribbon->m_colorTrack.m_currentValue.z);
            }

            stock::CRibbonEmitter_SetAlpha(emitter, nullptr, ribbon->m_alphaTrack.m_currentValue * self->m_effectiveAlpha);

            if (ribbonData->m_heightAboveTrack.m_sequenceTimes.m_count > 1 || (ribbonData->m_heightAboveTrack.m_sequenceTimes.m_count == 1 && M2Array_M2Array_operator(&(ribbonData->m_heightAboveTrack.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                stock::CRibbonEmitter_SetAbove(emitter, nullptr, ribbon->m_heightAboveTrack.m_currentValue);
            }

            if (ribbonData->m_heightBelowTrack.m_sequenceTimes.m_count > 1 || (ribbonData->m_heightBelowTrack.m_sequenceTimes.m_count == 1 && M2Array_M2Array_operator(&(ribbonData->m_heightBelowTrack.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                stock::CRibbonEmitter_SetBelow(emitter, nullptr, ribbon->m_heightBelowTrack.m_currentValue);
            }

            if (ribbonData->m_textureSlotTrack.m_sequenceTimes.m_count > 1 || (ribbonData->m_textureSlotTrack.m_sequenceTimes.m_count == 1 && M2Array_M2Array_operator(&(ribbonData->m_textureSlotTrack.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                stock::CRibbonEmitter_SetTexSlot(emitter, nullptr, ribbon->m_textureSlotTrack.m_currentValue);
            }

            C44Matrix transform = self->m_boneMatrices[ribbonData->m_boneIndex];
            stock::C44Matrix_Translate(&(transform), nullptr, ribbonData->m_position);
            stock::C44Matrix_op_mul_set(&(transform), nullptr, self->m_scene->m_viewInv);

            stock::CRibbonEmitter_SetDataEnabled(emitter, nullptr, ribbon->m_visibilityTrack.m_currentValue != 0);

            if (self->m_fFlags & 0x8000) {
                stock::CRibbonEmitter_SetPos(emitter, nullptr, transform, C3Vector(0.0f, 0.0f, 0.0f), static_cast<const C44Matrix*>(self->m_frameOfReference));
                stock::CRibbonEmitter_Update(emitter, nullptr, deltaTime, ribbon->m_visibilityTrack.m_currentValue == 0);
            }

            if (i == 0)
                diagnostics::TraceRibbon(self, emitter, ribbon->m_alphaTrack.m_currentValue * self->m_effectiveAlpha);
        }

        for (uint32_t i = 0; i < data->m_particles.m_count; i++) {
            stock::CM2Model_AnimateParticleST(self, nullptr, deltaTime, i);
        }

        if (self->m_fFlags & 8) {
            CM2Model** head = &self->m_scene->m_drawList;
            self->m_drawPrev = head;
            self->m_drawNext = *head;
            *head = self;

            if (self->m_drawNext) {
                self->m_drawNext->m_drawPrev = &self->m_drawNext;
            }
        }

        if ((self->m_fFlags & 0x400) && (self->m_fFlags & 0x10000)) {
            CM2Model** head = &self->m_scene->m_particleList;
            self->m_particlePrev = head;
            self->m_particleNext = *head;
            *head = self;

            if (self->m_particleNext) {
                self->m_particleNext->m_particlePrev = &self->m_particleNext;
            }
        }

        for (CM2Model* child = self->m_attachList; child; child = child->m_attachNext) {
            bool hidden;

            if (child->m_attachmentIndex == 0xFFFF) {
                hidden = !(child->m_fFlags & 0x40000);
            } else {
                hidden = self->m_attachments[child->m_attachmentIndex].m_currentValue == 0;
            }

            if (!hidden) {
                stock::CM2Model_AnimateST(child, nullptr);
            }
        }

        if (self->m_effectiveAlpha == 1.0f) {
            self->m_uint90 = 1;
        }
    }
}
