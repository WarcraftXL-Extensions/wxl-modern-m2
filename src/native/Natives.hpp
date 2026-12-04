// SPDX-License-Identifier: GPL-3.0-or-later
// The native copies of the client's model functions, with Wow.exe's own conventions and parameters.

#pragma once

#include "gen/Types.gen.hpp"

#include <cstdint>

namespace wxl_modern_m2::native
{
    // Load, parse and free: a chunked model read and parsed where it lies.
    int32_t __fastcall CM2Shared_Load(gen::CM2Shared* self, void* edx, gen::SFileImpl* file, int32_t flags,
                                      gen::CAaBox* boundingBox);
    int32_t __fastcall CM2Shared_FinishLoading(gen::CM2Shared* self, void* edx);
    void __fastcall CM2Shared_dtor(gen::CM2Shared* self, void* edx);
    int32_t __fastcall CM2Shared_Initialize(gen::CM2Shared* self, void* edx);

    // Skins and their effects.
    int32_t __fastcall CM2Shared_LoadSkinProfile(gen::CM2Shared* self, void* edx, uint32_t profile);
    int32_t __fastcall CM2Shared_InitializeSkinProfile(gen::CM2Shared* self, void* edx);
    void __fastcall CM2Shared_SubstituteSimpleShaders(gen::CM2Shared* self, void* edx);
    gen::CShaderEffect* __fastcall CM2Shared_GetEffect_00836C90(gen::CM2Shared* self, void* edx, gen::M2Batch* batch);
    gen::CShaderEffect* __fastcall CM2Shared_GetEffect_00836600(gen::CM2Shared* self, void* edx, uint32_t textureCount,
                                                                uint16_t shader, uint16_t textureCoordComboIndex);

    // The readers of particles, cameras and sequences' blend times: each record at its model's layout.
    int32_t __fastcall CM2Model_InitializeLoaded(gen::CM2Model* self, void* edx);
    void __fastcall CM2Model_AnimateMT(gen::CM2Model* self, void* edx, const gen::C44Matrix* view, const gen::C3Vector& diffuse,
                                       const gen::C3Vector& emissive, float alpha, float alpha2);
    void __fastcall CM2Model_AnimateST(gen::CM2Model* self, void* edx);
    void __fastcall CM2Model_AnimateParticlesMT(gen::CM2Model* self, void* edx);
    void __fastcall CM2Model_AnimateParticleST(gen::CM2Model* self, void* edx, float deltaTime, uint32_t index);
    int32_t __fastcall CM2Scene_Animate(gen::CM2Scene* self, void* edx, const gen::C3Vector& cameraPos);
    void __fastcall CM2Model_ReplaceTexture(gen::CM2Model* self, void* edx, uint32_t type, gen::CTexture* texture);
    void __fastcall CM2Model_ReplaceParticleColor(gen::CM2Model* self, void* edx, uint32_t id, gen::CImVector color0,
                                                  gen::CImVector color1, gen::CImVector color2);
    void __fastcall CM2Model_SetPrimaryBoneSequence(gen::CM2Model* self, void* edx, uint16_t sequenceIndex, uint16_t boneIndex,
                                                    gen::M2SequenceFallback fallback, uint32_t time, float speed, int32_t blend);

    // The readers of the client's merged-layer mark (shader 0x8000): a newer model's 0x8000 is its effect 0.
    uint32_t __fastcall CM2Model_GetNumGeometryBatches(gen::CM2Model* self, void* edx);
    uint32_t __fastcall CM2Model_GetNumCombinableDoodadBatches(gen::CM2Model* self, void* edx);
    uint32_t __fastcall CM2Model_GetNumPrimitives(gen::CM2Model* self, void* edx);
    void __fastcall CM2Model_GatherModelBatchesShadowMap(gen::CM2Model* self, void* edx, gen::CModelBatchList& untextured,
                                                         gen::CModelBatchList& textured);
    void __fastcall CM2Model_RenderBatchShadowMap(gen::CM2Model* self, void* edx, int32_t untextured, gen::M2Batch* batch,
                                                  const gen::CModelBatchList& list, uint32_t index,
                                                  gen::M2SkinSection* section, gen::M2SkinSection* prevSection);

    // Geosets: a newer skin section's id is its 16 low bits (its level above them).
    void __fastcall CM2Model_SetGeometryVisible(gen::CM2Model* self, void* edx, uint32_t first, uint32_t last, int32_t visible);

    // The readers of the records a newer model lays out otherwise (called by the native parse).
    int32_t __cdecl M2Init_NewerCameras(uint8_t* base, uint32_t size, const gen::M2Data& data, gen::M2Array_M2Camera& array);
    int32_t __cdecl M2Init_StridedParticles(uint8_t* base, uint32_t size, const gen::M2Data& data,
                                            gen::M2Array_M2Particle& array, uint32_t stride);
}
