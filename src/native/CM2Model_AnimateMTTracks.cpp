// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Model::AnimateMT: the colour, texture weight, light, camera and ribbon tracks.

#include "native/CM2Model_AnimateMT.hpp"
#include "bind/Newer.hpp"
#include "format/Newer.hpp"
#include "bind/Records.hpp"
#include "render/LightAttenuation.hpp"

namespace wxl_modern_m2::native::detail::model_animate
{
    void AnimateTracks(CM2Model* self, M2Data* data)
    {
        for (uint32_t i = 0; i < data->m_colors.m_count; i++) {
            M2Color* colorData = &M2Array_M2Color_operator(&(data->m_colors), i);
            M2ModelColor* color = &self->m_colors[i];
            uint32_t count = colorData->m_color.m_sequenceTimes.m_count;

            if (count > 1 || (count == 1 && M2Array_M2Array_operator(&(colorData->m_color.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                C3Vector zero = [&] { C3Vector wxl_t; C3Vector_ctor(&wxl_t, 0.0f, 0.0f, 0.0f); return wxl_t; }();
                stock::M2AnimateTrack_0082B0A0(self, self->m_bones, colorData->m_color, color->m_colorTrack, zero);
            }

            count = colorData->m_alpha.m_sequenceTimes.m_count;

            if (count > 1 || (count == 1 && M2Array_M2Array_operator(&(colorData->m_alpha.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                float one = 1.0f;
                stock::M2AnimateTrack_0082AF40(self, self->m_bones, colorData->m_alpha, color->m_alphaTrack, one);
            }
        }

        for (uint32_t i = 0; i < data->m_textureWeights.m_count; i++) {
            M2TextureWeight* weight = &M2Array_M2TextureWeight_operator(&(data->m_textureWeights), i);
            uint32_t count = weight->m_weight.m_sequenceTimes.m_count;

            if (count > 1 || (count == 1 && M2Array_M2Array_operator(&(weight->m_weight.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                float one = 1.0f;
                stock::M2AnimateTrack_0082AF40(self, self->m_bones, weight->m_weight, self->m_textureWeights[i], one);
            }
        }

        if (data->m_textureTransforms.m_count) {
            stock::CM2Model_AnimateTextureTransformsMT(self, nullptr);
        }

        for (uint32_t i = 0; i < data->m_lights.m_count; i++) {
            M2ModelLight* light = &self->m_lights[i];
            M2Light* lightData = &M2Array_M2Light_operator(&(data->m_lights), i);

            if (light->m_enabled) {
                if (lightData->m_visibility.m_sequenceTimes.m_count) {
                    uint8_t visible = 1;
                    stock::M2AnimateTrack_0082B270(self, &self->m_bones[lightData->m_bone], lightData->m_visibility, light->m_visibilityTrack, visible);
                }
            }

            if ((!light->m_enabled || !light->m_visibilityTrack.m_currentValue) && self->m_uint90) {
                continue;
            }

            uint32_t count = lightData->m_ambientIntensity.m_sequenceTimes.m_count;

            if (count > 1 || (count == 1 && M2Array_M2Array_operator(&(lightData->m_ambientIntensity.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                float zero = 0.0f;
                stock::M2AnimateTrack_0082B340(self, &self->m_bones[lightData->m_bone], lightData->m_ambientIntensity, light->m_ambientIntensityTrack, zero);
            }

            count = lightData->m_ambientColor.m_sequenceTimes.m_count;

            if (count > 1 || (count == 1 && M2Array_M2Array_operator(&(lightData->m_ambientColor.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                C3Vector zero = [&] { C3Vector wxl_t; C3Vector_ctor(&wxl_t, 0.0f, 0.0f, 0.0f); return wxl_t; }();
                stock::M2AnimateTrack_0082B0A0(self, &self->m_bones[lightData->m_bone], lightData->m_ambientColor, light->m_ambientColorTrack, zero);
                float intensity = light->m_ambientIntensityTrack.m_currentValue * self->m_effectiveAlpha;
                light->m_light.m_ambColor.x = light->m_ambientColorTrack.m_currentValue.x * intensity;
                light->m_light.m_ambColor.y = light->m_ambientColorTrack.m_currentValue.y * intensity;
                light->m_light.m_ambColor.z = intensity * light->m_ambientColorTrack.m_currentValue.z;
            }

            count = lightData->m_diffuseIntensity.m_sequenceTimes.m_count;

            if (count > 1 || (count == 1 && M2Array_M2Array_operator(&(lightData->m_diffuseIntensity.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                float zero = 0.0f;
                stock::M2AnimateTrack_0082B340(self, &self->m_bones[lightData->m_bone], lightData->m_diffuseIntensity, light->m_diffuseIntensityTrack, zero);
            }

            count = lightData->m_diffuseColor.m_sequenceTimes.m_count;

            if (count > 1 || (count == 1 && M2Array_M2Array_operator(&(lightData->m_diffuseColor.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                C3Vector zero = [&] { C3Vector wxl_t; C3Vector_ctor(&wxl_t, 0.0f, 0.0f, 0.0f); return wxl_t; }();
                stock::M2AnimateTrack_0082B0A0(self, &self->m_bones[lightData->m_bone], lightData->m_diffuseColor, light->m_diffuseColorTrack, zero);
                float intensity = light->m_diffuseIntensityTrack.m_currentValue * self->m_effectiveAlpha;
                light->m_light.m_dirColor.x = intensity * light->m_diffuseColorTrack.m_currentValue.x;
                light->m_light.m_dirColor.y = light->m_diffuseColorTrack.m_currentValue.y * intensity;
                light->m_light.m_dirColor.z = intensity * light->m_diffuseColorTrack.m_currentValue.z;
            }

            // A newer model's point light reaches as far as its file says (render/LightAttenuation.hpp): the
            // client keeps every model light at 0, 0.7, 0.03 and never reads these two tracks. Off, or a reach the file
            // does not give: the client's terms.
            if (lightData->m_type == 1 && data->m_version >= format::kFirstNewer) {
                render::Attenuation terms;
                if (bind::g_switches.newerLightAttenuation) {
                    count = lightData->m_attenuationStart.m_sequenceTimes.m_count;
                    if (count > 1 || (count == 1 && M2Array_M2Array_operator(&(lightData->m_attenuationStart.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                        float zero = 0.0f;
                        stock::M2AnimateTrack_0082B340(self, &self->m_bones[lightData->m_bone], lightData->m_attenuationStart, light->m_attenuationStartTrack, zero);
                    }
                    count = lightData->m_attenuationEnd.m_sequenceTimes.m_count;
                    if (count > 1 || (count == 1 && M2Array_M2Array_operator(&(lightData->m_attenuationEnd.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                        float zero = 0.0f;
                        stock::M2AnimateTrack_0082B340(self, &self->m_bones[lightData->m_bone], lightData->m_attenuationEnd, light->m_attenuationEndTrack, zero);
                    }
                    render::FileAttenuation(light->m_attenuationStartTrack.m_currentValue,
                                            light->m_attenuationEndTrack.m_currentValue, terms);
                }
                light->m_light.m_constantAttenuation = terms.constant;
                light->m_light.m_linearAttenuation = terms.linear;
                light->m_light.m_quadraticAttenuation = terms.quadratic;
            }
        }

        for (uint32_t i = 0; i < data->m_cameras.m_count; i++) {
            M2Camera cameraLocal{};
            M2Camera* cameraData = bind::CameraAt(self->m_shared, data, i, cameraLocal); // the client's layout
            M2ModelCamera* camera = &self->m_cameras[i];
            uint32_t count = cameraData->m_positions.m_sequenceTimes.m_count;

            if (count > 1 || (count == 1 && M2Array_M2Array_operator(&(cameraData->m_positions.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                C3Vector zero = [&] { C3Vector wxl_t; C3Vector_ctor(&wxl_t, 0.0f, 0.0f, 0.0f); return wxl_t; }();
                stock::M2AnimateSplineTrack_0082B460(self, self->m_bones, cameraData->m_positions, camera->m_positionTrack, zero);
            }

            count = cameraData->m_targetPositions.m_sequenceTimes.m_count;

            if (count > 1 || (count == 1 && M2Array_M2Array_operator(&(cameraData->m_targetPositions.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                C3Vector zero = [&] { C3Vector wxl_t; C3Vector_ctor(&wxl_t, 0.0f, 0.0f, 0.0f); return wxl_t; }();
                stock::M2AnimateSplineTrack_0082B460(self, self->m_bones, cameraData->m_targetPositions, camera->m_targetTrack, zero);
            }

            count = cameraData->m_roll.m_sequenceTimes.m_count;

            if (count > 1 || (count == 1 && M2Array_M2Array_operator(&(cameraData->m_roll.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                float zero = 0.0f;
                stock::M2AnimateSplineTrack_0082B8A0(self, self->m_bones, cameraData->m_roll, camera->m_rollTrack, zero);
            }
        }

        for (uint32_t i = 0; i < data->m_ribbons.m_count; i++) {
            M2Ribbon* ribbonData = &M2Array_M2Ribbon_operator(&(data->m_ribbons), i);
            M2ModelRibbon* ribbon = &self->m_ribbons[i];
            uint32_t count = ribbonData->m_visibilityTrack.m_sequenceTimes.m_count;

            if (count > 1 || (count == 1 && M2Array_M2Array_operator(&(ribbonData->m_visibilityTrack.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                uint8_t visible = 1;
                stock::M2AnimateTrack_0082B270(self, &self->m_bones[ribbonData->m_boneIndex], ribbonData->m_visibilityTrack, ribbon->m_visibilityTrack, visible);
            }

            count = ribbonData->m_colorTrack.m_sequenceTimes.m_count;

            if (count > 1 || (count == 1 && M2Array_M2Array_operator(&(ribbonData->m_colorTrack.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                C3Vector zero = [&] { C3Vector wxl_t; C3Vector_ctor(&wxl_t, 0.0f, 0.0f, 0.0f); return wxl_t; }();
                stock::M2AnimateTrack_0082B0A0(self, &self->m_bones[ribbonData->m_boneIndex], ribbonData->m_colorTrack, ribbon->m_colorTrack, zero);
            }

            count = ribbonData->m_alphaTrack.m_sequenceTimes.m_count;

            if (count > 1 || (count == 1 && M2Array_M2Array_operator(&(ribbonData->m_alphaTrack.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                float one = 1.0f;
                stock::M2AnimateTrack_0082AF40(self, &self->m_bones[ribbonData->m_boneIndex], ribbonData->m_alphaTrack, ribbon->m_alphaTrack, one);
            }

            count = ribbonData->m_heightAboveTrack.m_sequenceTimes.m_count;

            if (count > 1 || (count == 1 && M2Array_M2Array_operator(&(ribbonData->m_heightAboveTrack.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                float zero = 0.0f;
                stock::M2AnimateTrack_0082B340(self, &self->m_bones[ribbonData->m_boneIndex], ribbonData->m_heightAboveTrack, ribbon->m_heightAboveTrack, zero);
            }

            count = ribbonData->m_heightBelowTrack.m_sequenceTimes.m_count;

            if (count > 1 || (count == 1 && M2Array_M2Array_operator(&(ribbonData->m_heightBelowTrack.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                float zero = 0.0f;
                stock::M2AnimateTrack_0082B340(self, &self->m_bones[ribbonData->m_boneIndex], ribbonData->m_heightBelowTrack, ribbon->m_heightBelowTrack, zero);
            }

            count = ribbonData->m_textureSlotTrack.m_sequenceTimes.m_count;

            if (count > 1 || (count == 1 && M2Array_M2Array_operator(&(ribbonData->m_textureSlotTrack.m_sequenceTimes), 0).m_count > self->m_uint90)) {
                uint16_t zero = 0;
                stock::M2AnimateTrack_0082BB50(self, &self->m_bones[ribbonData->m_boneIndex], ribbonData->m_textureSlotTrack, ribbon->m_textureSlotTrack, zero);
            }
        }
    }
}
