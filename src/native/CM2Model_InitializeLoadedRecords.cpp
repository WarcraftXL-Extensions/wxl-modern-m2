// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Model::InitializeLoaded, records phase: the model's bones, loops, skin sections, colours, textures, weights,
// transforms, attachments, lights and cameras.

#include "native/CM2Model_InitializeLoaded.hpp"
#include "bind/Records.hpp"

#include <new>

namespace wxl_modern_m2::native
{
    using namespace wxl_modern_m2::client;

    bool detail::InitRecords(CM2Model* self, M2Data* data, M2SkinProfile* skin, uint8_t*& cursor)
    {
        if (data->m_bones.m_count) {
            self->m_bones = reinterpret_cast<M2ModelBone*>(cursor);
            cursor += data->m_bones.m_count * sizeof(M2ModelBone);

            for (uint32_t i = 0; i < data->m_bones.m_count; i++) {
                [&]() -> M2ModelBone* { M2ModelBone* wxl_p = static_cast<M2ModelBone*>(&self->m_bones[i]); if (wxl_p) stock::M2ModelBone_ctor(wxl_p, nullptr); return wxl_p; }();
            }

            for (uint32_t i = 0; i < data->m_bones.m_count; i++) {
                self->m_bones[i].m_flags = M2Array_M2CompBone_operator(&(data->m_bones), i).m_flags;
            }

            self->m_boneMatrices = static_cast<C44Matrix*>(stock::SIMD_AllocA16(data->m_bones.m_count * sizeof(C44Matrix), ".\\M2Model.cpp", 0));

            if (!self->m_boneMatrices) {
                return false;
            }

            for (uint32_t i = 0; i < data->m_bones.m_count; i++) {
                C44Matrix_Identity(&(self->m_boneMatrices[i]));
            }
        }

        if (data->m_loops.m_count) {
            self->m_loops = reinterpret_cast<int32_t*>(cursor);
            cursor += data->m_loops.m_count * sizeof(int32_t);

            for (uint32_t i = 0; i < data->m_loops.m_count; i++) {
                new (&self->m_loops[i]) int32_t(0);
            }
        }

        if (skin->m_skinSections.m_count) {
            CM2Model* source = self->m_model30;
            self->m_skinSections = reinterpret_cast<uint32_t*>(cursor);
            cursor += skin->m_skinSections.m_count * sizeof(uint32_t);

            if (source) {
                memcpy(self->m_skinSections, source->m_skinSections, skin->m_skinSections.m_count * sizeof(uint32_t));
            } else {
                for (uint32_t i = 0; i < skin->m_skinSections.m_count; i++) {
                    new (&self->m_skinSections[i]) uint32_t(1);
                }
            }
        }

        if (data->m_colors.m_count) {
            self->m_colors = reinterpret_cast<M2ModelColor*>(cursor);
            cursor += data->m_colors.m_count * sizeof(M2ModelColor);

            for (uint32_t i = 0; i < data->m_colors.m_count; i++) {
                new (&self->m_colors[i]) M2ModelColor();
            }
        }

        if (data->m_textures.m_count) {
            self->m_textures = reinterpret_cast<CTexture**>(cursor);
            cursor += data->m_textures.m_count * sizeof(CTexture*);

            for (uint32_t i = 0; i < data->m_textures.m_count; i++) {
                CTexture* texture = self->m_model30 ? self->m_model30->m_textures[i] : self->m_shared->m_textures[i];
                self->m_textures[i] = texture ? reinterpret_cast<CTexture*>(stock::HandleDuplicate(reinterpret_cast<HOBJECT__ *>(texture))) : nullptr;
            }
        }

        if (data->m_textureWeights.m_count) {
            self->m_textureWeights = reinterpret_cast<M2ModelTrack_float*>(cursor);
            cursor += data->m_textureWeights.m_count * sizeof(M2ModelTrack_float);

            for (uint32_t i = 0; i < data->m_textureWeights.m_count; i++) {
                [&]() -> M2ModelTrack_float* { M2ModelTrack_float* wxl_p = static_cast<M2ModelTrack_float*>(&self->m_textureWeights[i]); if (wxl_p) M2ModelTrack_float_M2ModelTrack(wxl_p); return wxl_p; }();
            }
        }

        if (data->m_textureTransforms.m_count) {
            self->m_textureTransforms = reinterpret_cast<M2ModelTextureTransform*>(cursor);
            cursor += data->m_textureTransforms.m_count * sizeof(M2ModelTextureTransform);

            for (uint32_t i = 0; i < data->m_textureTransforms.m_count; i++) {
                new (&self->m_textureTransforms[i]) M2ModelTextureTransform();
            }

            self->m_textureMatrices = static_cast<C44Matrix*>(stock::SIMD_AllocA16(data->m_textureTransforms.m_count * sizeof(C44Matrix), ".\\M2Model.cpp", 0));

            if (!self->m_textureMatrices) {
                return false;
            }
        }

        if (data->m_attachments.m_count) {
            self->m_attachments = reinterpret_cast<M2ModelTrack_unsignedchar*>(cursor);
            cursor += data->m_attachments.m_count * sizeof(M2ModelTrack_unsignedchar);

            for (uint32_t i = 0; i < data->m_attachments.m_count; i++) {
                [&]() -> M2ModelTrack_unsignedchar* { M2ModelTrack_unsignedchar* wxl_p = static_cast<M2ModelTrack_unsignedchar*>(&self->m_attachments[i]); if (wxl_p) M2ModelTrack_unsigned_char_M2ModelTrack(wxl_p); return wxl_p; }();
            }

            for (uint32_t i = 0; i < data->m_attachments.m_count; i++) {
                self->m_attachments[i].m_currentValue = 1;
            }
        }

        if (data->m_lights.m_count) {
            self->m_lights = reinterpret_cast<M2ModelLight*>(cursor);
            cursor += data->m_lights.m_count * sizeof(M2ModelLight);

            for (uint32_t i = 0; i < data->m_lights.m_count; i++) {
                M2Light* lightData = &M2Array_M2Light_operator(&(data->m_lights), i);
                M2ModelLight* light = [&]() -> M2ModelLight* { M2ModelLight* wxl_p = static_cast<M2ModelLight*>(&self->m_lights[i]); if (wxl_p) stock::M2ModelLight_ctor(wxl_p, nullptr); return wxl_p; }();
                stock::CM2Light_Initialize(&(light->m_light), nullptr, self->m_scene);
                stock::CM2Light_SetLightType(&(light->m_light), nullptr, static_cast<M2LIGHTTYPE>(lightData->m_type));
                light->m_ambientIntensityTrack.m_currentValue = 1.0f;
                light->m_diffuseIntensityTrack.m_currentValue = 1.0f;
                light->m_visibilityTrack.m_currentValue = 1;
            }
        }

        if (data->m_cameras.m_count) {
            self->m_cameras = reinterpret_cast<M2ModelCamera*>(cursor);
            cursor += data->m_cameras.m_count * sizeof(M2ModelCamera);

            for (uint32_t i = 0; i < data->m_cameras.m_count; i++) {
                new (&self->m_cameras[i]) M2ModelCamera();
            }

            for (uint32_t i = 0; i < data->m_cameras.m_count; i++) {
                M2Camera cameraLocal{};
            M2Camera* cameraData = bind::CameraAt(self->m_shared, data, i, cameraLocal); // the client's layout
                CCamera* camera = stock::CameraCreate();

                if (!(cameraData->m_fieldOfView > 0.0f) || cameraData->m_fieldOfView >= 3.1415927f) {
                    (void)0;
                    break;
                }

                if (cameraData->m_farClip <= cameraData->m_nearClip) {
                    (void)0;
                    break;
                }

                stock::CameraSetFloat(camera, 4, cameraData->m_fieldOfView);
                stock::CameraSetFloat(camera, 3, cameraData->m_nearClip);
                stock::CameraSetFloat(camera, 2, cameraData->m_farClip);
                self->m_cameras[i].m_camera = camera;
            }
        }

        return true;
    }
}
