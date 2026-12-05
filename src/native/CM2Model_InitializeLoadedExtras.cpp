// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Model::InitializeLoaded, extras phase: the ribbon and particle emitters of a model.

#include "native/CM2Model_InitializeLoaded.hpp"
#include "bind/Records.hpp"
#include "render/BlendModes.hpp"

#include <new>

namespace wxl_modern_m2::native
{
    using namespace wxl_modern_m2::client;

    void detail::InitExtras(CM2Model* self, M2Data* data, uint8_t* memory, uint32_t ribbonOffset, uint32_t emitterOffset, uint8_t*& cursor)
    {
        if (data->m_ribbons.m_count) {
            self->m_ribbons = reinterpret_cast<M2ModelRibbon*>(cursor);
            cursor += data->m_ribbons.m_count * sizeof(M2ModelRibbon);

            for (uint32_t i = 0; i < data->m_ribbons.m_count; i++) {
                new (&self->m_ribbons[i]) M2ModelRibbon();
            }

            self->m_ribbonEmitters = reinterpret_cast<CRibbonEmitter**>(cursor);
            cursor += data->m_ribbons.m_count * sizeof(CRibbonEmitter*);
            memset(self->m_ribbonEmitters, 0, data->m_ribbons.m_count * sizeof(CRibbonEmitter*));

            uint8_t* emitterMemory = memory + ribbonOffset;

            for (uint32_t i = 0; i < data->m_ribbons.m_count; i++) {
                M2Ribbon* ribbonData = &M2Array_M2Ribbon_operator(&(data->m_ribbons), i);
                CRibbonEmitter* emitter = (stock::CRibbonEmitter_ctor(static_cast<CRibbonEmitter*>(static_cast<void*>(emitterMemory)), nullptr), static_cast<CRibbonEmitter*>(static_cast<void*>(emitterMemory)));
                emitterMemory += sizeof(CRibbonEmitter);
                self->m_ribbonEmitters[i] = emitter;

                if (!(stock::CM2Model_s_ribbonStaticsBuilt & 0x1)) { stock::CM2Model_s_ribbonStaticsBuilt |= 0x1; TSGrowableArray_CTexture_TSGrowableArray(&stock::CM2Model_s_ribbonTextures); reinterpret_cast<int32_t(__cdecl*)(void*)>(::wxl::offsets::crt::atexit)(reinterpret_cast<void*>(::wxl::offsets::CM2Model::s_ribbonTextures_atexit)); }
                if (!(stock::CM2Model_s_ribbonStaticsBuilt & 0x2)) { stock::CM2Model_s_ribbonStaticsBuilt |= 0x2; TSGrowableArray_CRibbonMat_TSGrowableArray(&stock::CM2Model_s_ribbonMaterials); reinterpret_cast<int32_t(__cdecl*)(void*)>(::wxl::offsets::crt::atexit)(reinterpret_cast<void*>(::wxl::offsets::CM2Model::s_ribbonMaterials_atexit)); }
                if (!(stock::CM2Model_s_ribbonStaticsBuilt & 0x4)) { stock::CM2Model_s_ribbonStaticsBuilt |= 0x4; TSGrowableArray_unsigned_int_TSGrowableArray(&stock::CM2Model_s_ribbonTextureTypes); reinterpret_cast<int32_t(__cdecl*)(void*)>(::wxl::offsets::crt::atexit)(reinterpret_cast<void*>(::wxl::offsets::CM2Model::s_ribbonTextureTypes_atexit)); }

                // The client draws one pass a texture, each with the material of the same rank. A newer ribbon may name
                // more textures than materials (light trails: three textures, one material): the client then reads its
                // materials past the record's array (zeros there: material 0, opaque and lit), and draws those passes as
                // opaque bands. Retail combines the textures in one pass (render/MultiTexture.cpp). RibbonTextures 1 and 2:
                // only the passes that have a material (2 binds the others in the combine at the draw); 0: the client's.
                const uint32_t ribbonLayers = bind::RibbonLayers(self->m_shared, *ribbonData);
                TSGrowableArray_CTexture_SetCount(&(stock::CM2Model_s_ribbonTextures), ribbonLayers);
                stock::TSGrowableArray_CRibbonMat_SetCount(&(stock::CM2Model_s_ribbonMaterials), nullptr, ribbonLayers);
                TSGrowableArray_unsigned_int_SetCount(&(stock::CM2Model_s_ribbonTextureTypes), ribbonLayers);

                for (uint32_t j = 0; j < ribbonLayers; j++) {
                    uint16_t textureIndex = M2Array_unsigned_short_operator(&(ribbonData->m_textureIndices), j);
                    stock::CM2Model_s_ribbonTextures.m_data[j] = self->m_shared->m_textures[textureIndex];
                    stock::CM2Model_s_ribbonTextureTypes.m_data[j] = M2Array_M2Texture_operator(&(self->m_shared->m_data->m_textures), textureIndex).m_type;

                    M2Material* material = &M2Array_M2Material_operator(&(self->m_shared->m_data->m_materials), M2Array_unsigned_short_operator(&(ribbonData->m_materialIndices), j));
                    CRibbonMat* ribbonMaterial = &stock::CM2Model_s_ribbonMaterials.m_data[j];
                    ribbonMaterial->m_lit = !(material->m_flags & 1);
                    ribbonMaterial->m_fogged = !(material->m_flags & 2);
                    ribbonMaterial->m_depthTest = !(material->m_flags & 8);
                    ribbonMaterial->m_depthWrite = !(material->m_flags & 0x10);
                    ribbonMaterial->m_cull = !(material->m_flags & 4);
                    // The client's table has seven entries: a newer model's mode 7 and past read what follows it.
                    ribbonMaterial->m_blendMode = material->m_blendMode < 7 ? stock::s_ribbonBlendModes[material->m_blendMode]
                                                                            : blend::StateOf(material->m_blendMode, blend::g_premultipliedState);
                }

                CAaRect texCoords;
                texCoords.minX = 0.0f;
                texCoords.minY = 0.0f;
                texCoords.maxX = 1.0f;
                texCoords.maxY = 1.0f;

                CImVector color = [&] { CImVector wxl_t; CImVector_ctor(&wxl_t); return wxl_t; }();
                color.b = 0xFF;
                color.g = 0xFF;
                color.r = 0xFF;
                color.a = 0xFF;

                stock::CRibbonEmitter_Initialize(self->m_ribbonEmitters[i], nullptr, bind::RibbonEdgesPerSecond(self->m_shared, *ribbonData), ribbonData->m_edgeLifetime, color, stock::CM2Model_s_ribbonTextures, stock::CM2Model_s_ribbonMaterials, stock::CM2Model_s_ribbonTextureTypes, texCoords, ribbonData->m_textureRows, ribbonData->m_textureCols);
                bind::RibbonLifetime(self->m_shared, *ribbonData, *self->m_ribbonEmitters[i]);
                stock::CRibbonEmitter_SetGravity(self->m_ribbonEmitters[i], nullptr, ribbonData->m_gravity);
                stock::CRibbonEmitter_SetDataEnabled(self->m_ribbonEmitters[i], nullptr, 0);
                self->m_ribbons[i].m_visibilityTrack.m_currentValue = 1;
                self->m_ribbons[i].m_alphaTrack.m_currentValue = 1.0f;
            }
        }

        if (data->m_particles.m_count) {
            self->m_particles = reinterpret_cast<M2ModelParticle*>(cursor);
            cursor += data->m_particles.m_count * sizeof(M2ModelParticle);

            for (uint32_t i = 0; i < data->m_particles.m_count; i++) {
                [&]() -> M2ModelParticle* { M2ModelParticle* wxl_p = static_cast<M2ModelParticle*>(&self->m_particles[i]); if (wxl_p) stock::M2ModelParticle_ctor(wxl_p, nullptr); return wxl_p; }();
            }

            self->m_particleEmitters = reinterpret_cast<CParticleEmitter2**>(cursor);
            memset(self->m_particleEmitters, 0, data->m_particles.m_count * sizeof(CParticleEmitter2*));

            uint8_t* emitterMemory = memory + emitterOffset;

            for (uint32_t i = 0; i < data->m_particles.m_count; i++) {
                M2Particle* particleData = &M2Array_M2Particle_operator(&(data->m_particles), i);
                M2ModelParticle* particle = &self->m_particles[i];

                if (particleData->m_emitterType == 1) {
                    self->m_particleEmitters[i] = (stock::CPlaneParticleEmitter_ctor(static_cast<CPlaneParticleEmitter*>(static_cast<void*>(emitterMemory)), nullptr), static_cast<CPlaneParticleEmitter*>(static_cast<void*>(emitterMemory)));
                    emitterMemory += sizeof(CPlaneParticleEmitter);
                } else if (particleData->m_emitterType == 2) {
                    self->m_particleEmitters[i] = (stock::CSphereParticleEmitter_ctor(static_cast<CSphereParticleEmitter*>(static_cast<void*>(emitterMemory)), nullptr), static_cast<CSphereParticleEmitter*>(static_cast<void*>(emitterMemory)));
                    emitterMemory += sizeof(CSphereParticleEmitter);
                } else if (particleData->m_emitterType == 3) {
                    self->m_particleEmitters[i] = (stock::CSplineParticleEmitter_ctor(static_cast<CSplineParticleEmitter*>(static_cast<void*>(emitterMemory)), nullptr), static_cast<CSplineParticleEmitter*>(static_cast<void*>(emitterMemory)));
                    emitterMemory += sizeof(CSplineParticleEmitter);
                }

                CParticleEmitter2* emitter = self->m_particleEmitters[i];
                emitter->m_flags &= ~1u;

                if (M2Array_M2Array_operator(&(particleData->m_emissionRateTrack.m_sequenceKeys), 0).m_count) {
                    [&](void* wxl_o) { return reinterpret_cast<void(__fastcall*)(void*, void*, float)>((*reinterpret_cast<void* const* const*>(wxl_o))[10])(wxl_o, nullptr, M2Array_float_operator(&(M2Array_M2Array_operator(&(particleData->m_emissionRateTrack.m_sequenceKeys), 0)), 0)); }(emitter);
                }

                emitter->m_params.m_emissionRateVariation = particleData->m_emissionRateVariation;

                if (M2Array_M2Array_operator(&(particleData->m_speedTrack.m_sequenceKeys), 0).m_count) {
                    emitter->m_params.m_speed = M2Array_float_operator(&(M2Array_M2Array_operator(&(particleData->m_speedTrack.m_sequenceKeys), 0)), 0);
                }

                if (M2Array_M2Array_operator(&(particleData->m_variationTrack.m_sequenceKeys), 0).m_count) {
                    emitter->m_params.m_variation = M2Array_float_operator(&(M2Array_M2Array_operator(&(particleData->m_variationTrack.m_sequenceKeys), 0)), 0);
                }

                if (M2Array_M2Array_operator(&(particleData->m_latitudeTrack.m_sequenceKeys), 0).m_count) {
                    [&](void* wxl_o) { return reinterpret_cast<void(__fastcall*)(void*, void*, float)>((*reinterpret_cast<void* const* const*>(wxl_o))[8])(wxl_o, nullptr, M2Array_float_operator(&(M2Array_M2Array_operator(&(particleData->m_latitudeTrack.m_sequenceKeys), 0)), 0)); }(emitter);
                }

                if (M2Array_M2Array_operator(&(particleData->m_longitudeTrack.m_sequenceKeys), 0).m_count) {
                    [&](void* wxl_o) { return reinterpret_cast<void(__fastcall*)(void*, void*, float)>((*reinterpret_cast<void* const* const*>(wxl_o))[9])(wxl_o, nullptr, M2Array_float_operator(&(M2Array_M2Array_operator(&(particleData->m_longitudeTrack.m_sequenceKeys), 0)), 0)); }(emitter);
                }

                M2Track_float& gravityTrack = bind::GravityTrack(self->m_shared, i, *particleData);

                if (M2Array_M2Array_operator(&(gravityTrack.m_sequenceKeys), 0).m_count) {
                    emitter->m_params.m_gravity = M2Array_float_operator(&(M2Array_M2Array_operator(&(gravityTrack.m_sequenceKeys), 0)), 0);
                }

                if (M2Array_M2Array_operator(&(particleData->m_lifeTrack.m_sequenceKeys), 0).m_count) {
                    emitter->m_params.m_life = M2Array_float_operator(&(M2Array_M2Array_operator(&(particleData->m_lifeTrack.m_sequenceKeys), 0)), 0);
                }

                emitter->m_params.m_lifeVariation = particleData->m_lifeVariation;

                if (M2Array_M2Array_operator(&(particleData->m_widthTrack.m_sequenceKeys), 0).m_count) {
                    [&](void* wxl_o) { return reinterpret_cast<void(__fastcall*)(void*, void*, float)>((*reinterpret_cast<void* const* const*>(wxl_o))[6])(wxl_o, nullptr, M2Array_float_operator(&(M2Array_M2Array_operator(&(particleData->m_widthTrack.m_sequenceKeys), 0)), 0)); }(emitter);
                }

                if (M2Array_M2Array_operator(&(particleData->m_lengthTrack.m_sequenceKeys), 0).m_count) {
                    [&](void* wxl_o) { return reinterpret_cast<void(__fastcall*)(void*, void*, float)>((*reinterpret_cast<void* const* const*>(wxl_o))[7])(wxl_o, nullptr, M2Array_float_operator(&(M2Array_M2Array_operator(&(particleData->m_lengthTrack.m_sequenceKeys), 0)), 0)); }(emitter);
                }

                if (const bind::ParticleExtra* extra = bind::ExtraOf(self->m_shared, i); extra && extra->hasZSource) {
                    stock::CParticleEmitter2_SetZsource(emitter, nullptr, extra->zSource);
                } else if (M2Array_M2Array_operator(&(particleData->m_zsourceTrack.m_sequenceKeys), 0).m_count) {
                    stock::CParticleEmitter2_SetZsource(emitter, nullptr, M2Array_float_operator(&(M2Array_M2Array_operator(&(particleData->m_zsourceTrack.m_sequenceKeys), 0)), 0));
                }

                uint32_t flags = particleData->m_flags;

                if (flags & 0x10) {
                    emitter->m_flags |= 0x200;
                } else {
                    emitter->m_flags &= ~0x200u;
                }

                if (flags & 0x40) {
                    emitter->m_flags |= 0x800;
                }

                if (flags & 0x20) {
                    emitter->m_flags |= 0x400;
                }

                if (flags & 0x800) {
                    emitter->m_flags |= 0x2000;
                }

                if (flags & 0x1000) {
                    emitter->m_flags |= 0x4000;
                }

                if (particleData->m_emitterType == 2) {
                    if (flags & 0x80) {
                        emitter->m_flags |= 0x1000;
                    }

                    if (flags & 0x100) {
                        emitter->m_flags |= 0x8000;
                    }
                }

                if (flags & 0x200) {
                    emitter->m_flags |= 0x10000;
                }

                if (flags & 0x2000) {
                    emitter->m_flags |= 0x40000;
                }

                if (flags & 0x4000) {
                    emitter->m_flags |= 0x80000;
                }

                if (flags & 0x8000) {
                    emitter->m_flags &= ~1u;
                }

                if (flags & 0x80000) {
                    emitter->m_flags |= 0x800000;
                }

                stock::CParticleEmitter2_SetParticleStyle(emitter, nullptr, flags & 0x20000, flags & 0x40000, particleData->m_tailLength, flags & 0x400);

                CParticleMat material;
                material.m_flags = 7;
                material.m_blendMode = 0;

                switch (bind::ParticleBlend(self->m_shared, particleData->m_blendMode)) {
                    case 0:
                        material.m_blendMode = 0;
                        material.m_flags |= 4;
                        break;

                    case 1:
                        material.m_blendMode = 1;
                        material.m_flags |= 4;
                        break;

                    case 2:
                        material.m_blendMode = 2;
                        material.m_flags &= ~4u;
                        break;

                    case 3:
                        material.m_blendMode = 10;
                        material.m_flags &= ~4u;
                        break;

                    case 4:
                        material.m_blendMode = 3;
                        material.m_flags &= ~4u;
                        break;

                    case 5:
                        material.m_blendMode = 4;
                        material.m_flags &= ~4u;
                        break;

                    case 6:
                        material.m_blendMode = 5;
                        material.m_flags &= ~4u;
                        break;

                    // Ours: a newer model's blend 7 (retail's BlendAdd), the premultiplied state, writing no depth as
                    // every blended particle (bind::ParticleBlend gives 7 only once render/BlendAdd.cpp's reads are in).
                    case 7:
                        material.m_blendMode = blend::kParticleStateBlendAdd;
                        material.m_flags &= ~4u;
                        break;
                }

                material.m_flags = (material.m_flags & ~1u) | ((flags & 1) ? 0 : 1);
                material.m_flags = (material.m_flags & ~2u) | ((flags & 8) ? 0 : 2);

                if (flags & 2) {
                    emitter->m_flags |= 0x20;
                }

                if (flags & 4) {
                    emitter->m_flags |= 0x200000;
                }

                stock::CParticleEmitter2_SetTextureDimensions(emitter, nullptr, particleData->m_rows, particleData->m_cols);

                if (flags & 0x10000) {
                    stock::CParticleEmitter2_SetChooseRandomTexture(emitter, nullptr, 1);
                }

                stock::CParticleEmitter2_SetMaterial(emitter, nullptr, material, self->m_shared->m_textures[bind::ParticleTexture(self->m_shared, *particleData)]);

                if (bind::RefractionParticle(*particleData)) {
                    if (bind::ModelSide* side = bind::Newer(self->m_shared)) {
                        bind::NoteOnce(*side, bind::kNoteRefraction, self->m_shared->m_fileName,
                                 bind::g_switches.refractionParticles
                                     ? "refraction particles (flag 0x100000: retail bends the scene behind them with their distortion map) drawn as plain particles, their map's colours seen (RefractionParticles on)"
                                     : "refraction particles (flag 0x100000: retail bends the scene behind them with their distortion map, never drawn as colours) not emitted while RefractionParticles is off");
                    }
                }
                emitter->m_params.m_colorTrack = &particleData->m_colorTrack;
                emitter->m_params.m_scaleTrack = &particleData->m_scaleTrack;
                emitter->m_params.m_alphaTrack = &particleData->m_alphaTrack;
                emitter->m_params.m_scaleVariationX = particleData->m_scaleVariation.x;
                emitter->m_params.m_scaleVariationY = particleData->m_scaleVariation.y;
                emitter->m_params.m_headCellTrack = &particleData->m_headCellTrack;
                emitter->m_params.m_tailCellTrack = &particleData->m_tailCellTrack;

                CM2Model* source = self->m_model30;

                if (source && (source->m_particleEmitters[i]->m_flags & 0x10)) {
                    CImVector color0 = [&] { CImVector wxl_t; CImVector_ctor(&wxl_t); return wxl_t; }();
                    CImVector color1 = [&] { CImVector wxl_t; CImVector_ctor(&wxl_t); return wxl_t; }();
                    CImVector color2 = [&] { CImVector wxl_t; CImVector_ctor(&wxl_t); return wxl_t; }();
                    stock::CParticleEmitter2_GetReplacementColors(source->m_particleEmitters[i], nullptr, color0, color1, color2);
                    stock::CParticleEmitter2_SetParticleColors(emitter, nullptr, color0, color1, color2);
                }

                emitter->m_twinkleFPS = particleData->m_twinkleFPS;
                emitter->m_twinkleOnOff = particleData->m_twinkleOnOff;
                stock::CParticleEmitter2_SetTwinkleScale(emitter, nullptr, particleData->m_twinkleScale);
                emitter->m_ivelScale = particleData->m_ivelScale;
                emitter->m_tumbleBaseX = particleData->m_tumble.b.x;
                emitter->m_tumbleSpanX = particleData->m_tumble.t.x - particleData->m_tumble.b.x;
                emitter->m_tumbleBaseY = particleData->m_tumble.b.y;
                emitter->m_tumbleSpanY = particleData->m_tumble.t.y - particleData->m_tumble.b.y;
                emitter->m_tumbleBaseZ = particleData->m_tumble.b.z;
                emitter->m_tumbleSpanZ = particleData->m_tumble.t.z - particleData->m_tumble.b.z;
                emitter->m_drag = particleData->m_drag;
                emitter->m_params.m_initialSpin = particleData->m_initialSpin;
                emitter->m_params.m_initialSpinVariation = particleData->m_initialSpinVariation;
                emitter->m_params.m_spin = particleData->m_spinVariation;
                emitter->m_params.m_spinVariation = particleData->m_spin;
                emitter->m_windVectorX = particleData->m_windVector.x;
                emitter->m_windVectorY = particleData->m_windVector.y;
                emitter->m_windTime = particleData->m_windTime;
                emitter->m_windVectorZ = particleData->m_windVector.z;
                stock::CParticleEmitter2_SetFollowParams(emitter, nullptr, particleData->m_followSpeed1, particleData->m_followScale1, particleData->m_followSpeed2, particleData->m_followScale2);
                emitter->m_priorityPlane = particleData->m_priorityPlane;

                if (particleData->m_emitterType == 3) {
                    stock::CSplineParticleEmitter_SetSpline(static_cast<CSplineParticleEmitter*>(emitter), nullptr, M2Array_C3Vector_Data(&(particleData->m_spline)), particleData->m_spline.m_count);
                }

                if (particleData->m_geometryMdl.m_offset && *M2Array_char_Data(&(particleData->m_geometryMdl))) {
                    stock::CParticleEmitter2_SetModel(emitter, nullptr, self->m_scene, M2Array_char_Data(&(particleData->m_geometryMdl)));
                }

                if (particleData->m_recursionMdl.m_offset && *M2Array_char_Data(&(particleData->m_recursionMdl))) {
                    stock::CParticleEmitter2_CreateChildEmittersFromModel(emitter, nullptr, self->m_scene, M2Array_char_Data(&(particleData->m_recursionMdl)));
                }

                // A newer particle names its models by FileDataID.
                char modelName[bind::kNameSize];

                if (const char* geometry = bind::ParticleModel(self->m_shared, "GPID", i, modelName)) {
                    stock::CParticleEmitter2_SetModel(emitter, nullptr, self->m_scene, geometry);
                }

                if (const char* recursion = bind::ParticleModel(self->m_shared, "RPID", i, modelName)) {
                    stock::CParticleEmitter2_CreateChildEmittersFromModel(emitter, nullptr, self->m_scene, recursion);
                }

                stock::CParticleEmitter2_DetermineIfSimple(emitter, nullptr);
                particle->m_visibilityTrack.m_currentValue = 1;
            }
        }
    }
}
