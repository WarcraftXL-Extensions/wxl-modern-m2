// SPDX-License-Identifier: GPL-3.0-or-later
// The zones of a model's block that CM2Model_InitializeLoaded fills before its ribbons and particles, in block order:
// bones (built, given their record's 16-bit flags, then an identity matrix each in an array of their own), loops, skin
// sections (the source model's when the model is a copy, else all shown), colours, textures (each a new reference),
// texture weights and transforms (zeroed, then their matrix array, left as allocated), attachments, lights (built and
// set up in the model's scene) and cameras (zeroed, then made one by one while their field of view and clip planes
// are valid). Bytes this does not name keep what the allocator left.

#include "native/CM2Model_InitializeLoaded.hpp"

#include "bind/Records.hpp"
#include "client/Types.hpp"

#include <bit>
#include <cstdint>
#include <cstring>

namespace wxl_modern_m2::native::loaded
{
    namespace
    {
        using namespace client;

        /// The camera fields CameraSetFloat sets: field of view, near and far planes.
        constexpr int32_t kCameraFov = 4, kCameraNear = 3, kCameraFar = 2;
        /// The widest field of view refused: pi rounded to a float.
        constexpr float kPi = 3.14159274f;
        static_assert(std::bit_cast<uint32_t>(kPi) == 0x40490FDB);

        template <class T>
        T* ArrayOf(uint32_t offset)
        {
            return reinterpret_cast<T*>(static_cast<uintptr_t>(offset));
        }

        bool FillBones(CM2Model* self, const M2Data& d)
        {
            const uint32_t count = d.m_bones.m_count;
            for (uint32_t i = 0; i < count; ++i)
                stock::BoneCtor(&self->m_bones[i], nullptr);
            const auto* records = ArrayOf<const M2CompBone>(d.m_bones.m_offset);
            for (uint32_t i = 0; i < count; ++i)
                self->m_bones[i].m_flags = static_cast<uint16_t>(records[i].m_flags);
            self->m_boneMatrices = static_cast<C44Matrix*>(stock::AllocA16(count * 64u, kAllocFile, kBoneMatricesLine));
            if (!self->m_boneMatrices)
                return false;
            for (uint32_t i = 0; i < count; ++i)
            {
                C44Matrix& m = self->m_boneMatrices[i];
                m = C44Matrix{};
                m.a0 = m.b1 = m.c2 = m.d3 = 1.0f;
            }
            return true;
        }

        void FillTextures(CM2Model* self, uint32_t count)
        {
            CTexture* const* from = self->m_model30 ? self->m_model30->m_textures : self->m_shared->m_textures;
            for (uint32_t i = 0; i < count; ++i)
                self->m_textures[i] = from[i] ? stock::HandleDuplicate(from[i]) : nullptr;
        }

        void FillLights(CM2Model* self, const M2Data& d)
        {
            const auto* records = ArrayOf<const M2Light>(d.m_lights.m_offset);
            for (uint32_t i = 0; i < d.m_lights.m_count; ++i)
            {
                M2ModelLight& light = self->m_lights[i];
                stock::LightCtor(&light, nullptr);
                stock::LightInitialize(&light.m_light, nullptr, self->m_scene);
                stock::SetLightType(&light.m_light, nullptr, records[i].m_type);
                light.m_ambientIntensityTrack.m_currentValue = 1.0f;
                light.m_diffuseIntensityTrack.m_currentValue = 1.0f;
                light.m_visibilityTrack.m_currentValue = 1;
            }
        }

        /// Whether a camera record can be made: its field of view strictly between 0 and kPi, its far plane past its
        /// near one (the floats compared as read; a NaN field of view or plane is refused).
        bool ValidCamera(const M2Camera& c)
        {
            const float fov = c.m_fieldOfView, nearClip = c.m_nearClip, farClip = c.m_farClip;
            if (!(fov > 0.0f && fov < kPi))
                return false;
            return farClip > nearClip;
        }

        void FillCameras(CM2Model* self, M2Data& d)
        {
            const uint32_t count = d.m_cameras.m_count;
            std::memset(self->m_cameras, 0, static_cast<size_t>(count) * sizeof(M2ModelCamera));
            for (uint32_t i = 0; i < count; ++i)
            {
                M2Camera local{};
                const M2Camera* record = bind::CameraAt(self->m_shared, &d, i, local);
                CCamera* camera = stock::CameraCreate();
                if (!ValidCamera(*record))
                    return; // the camera made is neither kept nor released; this one and the rest stay null
                stock::CameraSetFloat(camera, kCameraFov, record->m_fieldOfView);
                stock::CameraSetFloat(camera, kCameraNear, record->m_nearClip);
                stock::CameraSetFloat(camera, kCameraFar, record->m_farClip);
                self->m_cameras[i].m_camera = camera;
            }
        }
    }

    bool FillBoneRecords(CM2Model* self)
    {
        M2Data& d = *self->m_shared->m_data;
        return !d.m_bones.m_count || FillBones(self, d);
    }

    bool FillTrackRecords(CM2Model* self)
    {
        M2Data& d = *self->m_shared->m_data;
        for (uint32_t i = 0; i < d.m_loops.m_count; ++i)
            self->m_loops[i] = 0;

        const uint32_t sections = self->m_shared->m_skinData->m_skinSections.m_count;
        if (sections)
        {
            if (self->m_model30)
                std::memcpy(self->m_skinSections, self->m_model30->m_skinSections, static_cast<size_t>(sections) * 4);
            else
                for (uint32_t i = 0; i < sections; ++i)
                    self->m_skinSections[i] = 1;
        }

        if (d.m_colors.m_count)
            std::memset(self->m_colors, 0, static_cast<size_t>(d.m_colors.m_count) * sizeof(M2ModelColor));
        if (d.m_textures.m_count)
            FillTextures(self, d.m_textures.m_count);
        if (d.m_textureWeights.m_count)
            std::memset(self->m_textureWeights, 0, static_cast<size_t>(d.m_textureWeights.m_count) * sizeof(M2ModelTrack_float));

        if (const uint32_t transforms = d.m_textureTransforms.m_count)
        {
            std::memset(self->m_textureTransforms, 0, static_cast<size_t>(transforms) * sizeof(M2ModelTextureTransform));
            self->m_textureMatrices = static_cast<C44Matrix*>(stock::AllocA16(transforms * 64u, kAllocFile, kTextureMatricesLine));
            if (!self->m_textureMatrices)
                return false;
        }
        return true;
    }

    void FillOtherRecords(CM2Model* self)
    {
        M2Data& d = *self->m_shared->m_data;
        for (uint32_t i = 0; i < d.m_attachments.m_count; ++i)
        {
            M2ModelTrack_unsignedchar& a = self->m_attachments[i];
            a.m_currentKey = 0;
            a.m_secondaryKey = 0;
            a.m_currentValue = 1;
        }

        if (d.m_lights.m_count)
            FillLights(self, d);
        if (d.m_cameras.m_count)
            FillCameras(self, d);
    }
}
