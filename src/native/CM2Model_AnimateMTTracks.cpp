// SPDX-License-Identifier: GPL-3.0-or-later
// The track pass of CM2Model_AnimateMT, once the bones are animated: which of a model's colour, texture weight, light,
// camera and ribbon tracks the client's evaluators animate this frame, with which bone and default value, in record
// order; its texture transforms (the client's own pass); and its lights' colours, each the light's animated colour
// times its intensity and the model's effective alpha.
//
// A track is animated when it has more than one sequence, or one whose keys outnumber the model's first-pass mark
// (m_uint90). Once the model has been animated whole, a light disabled or invisible is left as it is.
//
// Beside that, a newer model's cameras are read from their own layout (bind::CameraAt), and a newer model's point
// lights reach as far as their attenuation tracks say (render::FileAttenuation, NewerLightAttenuation).

#include "native/CM2Model_AnimateMT.hpp"

#include "bind/Newer.hpp"
#include "bind/Records.hpp"
#include "format/Newer.hpp"
#include "render/LightAttenuation.hpp"

#include <cstdint>

namespace wxl_modern_m2::native::detail::model_animate
{
    namespace
    {
        using namespace client;
        namespace off = ::wxl::offsets;

        constexpr C3Vector kBlack = {0.0f, 0.0f, 0.0f};
        constexpr float kWhole = 1.0f;
        constexpr float kNothing = 0.0f;
        constexpr uint8_t kShown = 1;
        constexpr uint16_t kFirstSlot = 0;
        constexpr uint16_t kPointLight = 1; ///< M2Light::m_type

        void Vector(CM2Model* model, M2ModelBone* bone, const M2Track_C3Vector& track, M2ModelTrack_C3Vector& state, C3Vector fallback)
        {
            if (Evaluated(track, model->m_uint90))
                EvaluateTrack(off::M2AnimateTrack_C3Vector_C3Vector, model, bone, track, state, fallback);
        }
        void Fixed16(CM2Model* model, M2ModelBone* bone, const M2Track_fixed16& track, M2ModelTrack_float& state, float fallback)
        {
            if (Evaluated(track, model->m_uint90))
                EvaluateTrack(off::M2AnimateTrack_fixed16_float, model, bone, track, state, fallback);
        }
        void Float(CM2Model* model, M2ModelBone* bone, const M2Track_float& track, M2ModelTrack_float& state, float fallback)
        {
            if (Evaluated(track, model->m_uint90))
                EvaluateTrack(off::M2AnimateTrack_float_float, model, bone, track, state, fallback);
        }
        void Byte(CM2Model* model, M2ModelBone* bone, const M2Track_unsignedchar& track, M2ModelTrack_unsignedchar& state, uint8_t fallback)
        {
            EvaluateTrack(off::M2AnimateTrack_uint8_t_uint8_t, model, bone, track, state, fallback);
        }

        void Colors(CM2Model* model, const M2Data* data)
        {
            M2ModelBone* bone = model->m_bones;
            for (uint32_t i = 0; i < data->m_colors.m_count; ++i)
            {
                const M2Color& record = RecordAt<const M2Color>(data->m_colors, i);
                M2ModelColor& state = model->m_colors[i];
                Vector(model, bone, record.m_color, state.m_colorTrack, kBlack);
                Fixed16(model, bone, record.m_alpha, state.m_alphaTrack, kWhole);
            }
        }

        void TextureWeights(CM2Model* model, const M2Data* data)
        {
            M2ModelBone* bone = model->m_bones;
            for (uint32_t i = 0; i < data->m_textureWeights.m_count; ++i)
                Fixed16(model, bone, RecordAt<const M2TextureWeight>(data->m_textureWeights, i).m_weight, model->m_textureWeights[i], kWhole);
        }

        /// `out` = the animated colour times its intensity and the model's effective alpha, when the colour was animated.
        void LightColor(CM2Model* model, M2ModelBone* bone, const M2Track_C3Vector& track, M2ModelTrack_C3Vector& color,
                        const M2ModelTrack_float& intensity, C3Vector& out)
        {
            if (!Evaluated(track, model->m_uint90))
                return;
            EvaluateTrack(off::M2AnimateTrack_C3Vector_C3Vector, model, bone, track, color, kBlack);
            const float k = intensity.m_currentValue * model->m_effectiveAlpha;
            const C3Vector& c = color.m_currentValue;
            out = {c.x * k, c.y * k, c.z * k};
        }

        void Lights(CM2Model* model, const M2Data* data)
        {
            const bool newer = data->m_version >= format::kFirstNewer;
            for (uint32_t i = 0; i < data->m_lights.m_count; ++i)
            {
                const M2Light& record = RecordAt<const M2Light>(data->m_lights, i);
                M2ModelLight& state = model->m_lights[i];
                M2ModelBone* bone = BoneAt(model, record.m_bone);
                if (state.m_enabled && record.m_visibility.m_sequenceTimes.m_count)
                    Byte(model, bone, record.m_visibility, state.m_visibilityTrack, kShown);
                if (model->m_uint90 && (!state.m_enabled || !state.m_visibilityTrack.m_currentValue))
                    continue;

                Float(model, bone, record.m_ambientIntensity, state.m_ambientIntensityTrack, kNothing);
                LightColor(model, bone, record.m_ambientColor, state.m_ambientColorTrack, state.m_ambientIntensityTrack, state.m_light.m_ambColor);
                Float(model, bone, record.m_diffuseIntensity, state.m_diffuseIntensityTrack, kNothing);
                LightColor(model, bone, record.m_diffuseColor, state.m_diffuseColorTrack, state.m_diffuseIntensityTrack, state.m_light.m_dirColor);

                if (record.m_type != kPointLight || !newer)
                    continue;
                // A newer point light: the terms its file's reach gives, else the client's.
                render::Attenuation terms;
                if (bind::g_switches.newerLightAttenuation)
                {
                    Float(model, bone, record.m_attenuationStart, state.m_attenuationStartTrack, kNothing);
                    Float(model, bone, record.m_attenuationEnd, state.m_attenuationEndTrack, kNothing);
                    render::FileAttenuation(state.m_attenuationStartTrack.m_currentValue, state.m_attenuationEndTrack.m_currentValue, terms);
                }
                state.m_light.m_constantAttenuation = terms.constant;
                state.m_light.m_linearAttenuation = terms.linear;
                state.m_light.m_quadraticAttenuation = terms.quadratic;
            }
        }

        void Cameras(CM2Model* model, M2Data* data)
        {
            M2ModelBone* bone = model->m_bones;
            const uint32_t pass = model->m_uint90;
            for (uint32_t i = 0; i < data->m_cameras.m_count; ++i)
            {
                M2Camera local{};
                const M2Camera* record = bind::CameraAt(model->m_shared, data, i, local);
                M2ModelCamera& state = model->m_cameras[i];
                if (Evaluated(record->m_positions, pass))
                    EvaluateTrack(off::M2AnimateSplineTrack_M2SplineKey_C3Vector_C3Vector, model, bone, record->m_positions, state.m_positionTrack,
                                  kBlack);
                if (Evaluated(record->m_targetPositions, pass))
                    EvaluateTrack(off::M2AnimateSplineTrack_M2SplineKey_C3Vector_C3Vector, model, bone, record->m_targetPositions,
                                  state.m_targetTrack, kBlack);
                if (Evaluated(record->m_roll, pass))
                    EvaluateTrack(off::M2AnimateSplineTrack_M2SplineKey_float_float, model, bone, record->m_roll, state.m_rollTrack, kNothing);
            }
        }

        void Ribbons(CM2Model* model, const M2Data* data)
        {
            const uint32_t pass = model->m_uint90;
            for (uint32_t i = 0; i < data->m_ribbons.m_count; ++i)
            {
                const M2Ribbon& record = RecordAt<const M2Ribbon>(data->m_ribbons, i);
                M2ModelRibbon& state = model->m_ribbons[i];
                M2ModelBone* bone = BoneAt(model, record.m_boneIndex);
                if (Evaluated(record.m_visibilityTrack, pass))
                    Byte(model, bone, record.m_visibilityTrack, state.m_visibilityTrack, kShown);
                Vector(model, bone, record.m_colorTrack, state.m_colorTrack, kBlack);
                Fixed16(model, bone, record.m_alphaTrack, state.m_alphaTrack, kWhole);
                Float(model, bone, record.m_heightAboveTrack, state.m_heightAboveTrack, kNothing);
                Float(model, bone, record.m_heightBelowTrack, state.m_heightBelowTrack, kNothing);
                if (Evaluated(record.m_textureSlotTrack, pass))
                    EvaluateTrack(off::M2AnimateTrack_uint16_t_uint16_t, model, bone, record.m_textureSlotTrack, state.m_textureSlotTrack, kFirstSlot);
            }
        }
    }

    void AnimateTracks(CM2Model* model, M2Data* data)
    {
        Colors(model, data);
        TextureWeights(model, data);
        if (data->m_textureTransforms.m_count)
            ModelStep(off::CM2Model::AnimateTextureTransformsMT, model);
        Lights(model, data);
        Cameras(model, data);
        Ribbons(model, data);
    }
}
