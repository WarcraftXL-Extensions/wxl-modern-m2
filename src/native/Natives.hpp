// SPDX-License-Identifier: GPL-3.0-or-later
// The natives of the client's model functions, with Wow.exe's own conventions and parameters: copies laid over
// them, or wrappers that call them (g_original).

#pragma once

#include "client/Types.hpp"

#include <cstdint>

namespace wxl_modern_m2::native
{
    // Load, parse and free: a chunked model read and parsed where it lies.
    int32_t __fastcall CM2Shared_Load(client::CM2Shared* self, void* edx, client::SFileImpl* file, int32_t flags,
                                      client::CAaBox* boundingBox);
    int32_t __fastcall CM2Shared_FinishLoading(client::CM2Shared* self, void* edx);
    void __fastcall CM2Shared_dtor(client::CM2Shared* self, void* edx);
    int32_t __fastcall CM2Shared_Initialize(client::CM2Shared* self, void* edx);

    // The names of a model's skin and streamed sequence key files, each function called by one client function with
    // its CM2Shared's m_fileName: a newer model's by the FileDataIDs its SFID and AFID give.
    void __cdecl MakeSkinFileName(const char* modelName, uint32_t profile, char* out);
    void __cdecl MakeAnimFileName(const char* modelName, uint32_t id, uint32_t variation, char* out);

    // Skins and their effects.
    int32_t __fastcall CM2Shared_InitializeSkinProfile(client::CM2Shared* self, void* edx);
    void __fastcall CM2Shared_SubstituteSimpleShaders(client::CM2Shared* self, void* edx);
    client::CShaderEffect* __fastcall CM2Shared_GetEffect_00836C90(client::CM2Shared* self, void* edx, client::M2Batch* batch);
    client::CShaderEffect* __fastcall CM2Shared_GetEffect_00836600(client::CM2Shared* self, void* edx, uint32_t textureCount,
                                                                uint16_t shader, uint16_t textureCoordComboIndex);

    // The readers of particles, cameras and sequences' blend times: each record at its model's layout.
    int32_t __fastcall CM2Model_InitializeLoaded(client::CM2Model* self, void* edx);
    void __fastcall CM2Model_AnimateMT(client::CM2Model* self, void* edx, const client::C44Matrix* view, const client::C3Vector& diffuse,
                                       const client::C3Vector& emissive, float alpha, float alpha2);
    void __fastcall CM2Model_AnimateST(client::CM2Model* self, void* edx);
    void __fastcall CM2Model_AnimateParticlesMT(client::CM2Model* self, void* edx);
    void __fastcall CM2Model_AnimateParticleST(client::CM2Model* self, void* edx, float deltaTime, uint32_t index);
    int32_t __fastcall CM2Scene_Animate(client::CM2Scene* self, void* edx, const client::C3Vector& cameraPos);
    void __fastcall CM2Model_ReplaceTexture(client::CM2Model* self, void* edx, uint32_t type, client::CTexture* texture);
    void __fastcall CM2Model_ReplaceParticleColor(client::CM2Model* self, void* edx, uint32_t id, client::CImVector color0,
                                                  client::CImVector color1, client::CImVector color2);
    void __fastcall CM2Model_SetPrimaryBoneSequence(client::CM2Model* self, void* edx, uint16_t sequenceIndex, uint16_t boneIndex,
                                                    client::M2SequenceFallback fallback, uint32_t time, float speed, int32_t blend);

    // The readers of the client's merged-layer mark (shader 0x8000): a newer model's 0x8000 is its effect 0.
    uint32_t __fastcall CM2Model_GetNumGeometryBatches(client::CM2Model* self, void* edx);
    uint32_t __fastcall CM2Model_GetNumCombinableDoodadBatches(client::CM2Model* self, void* edx);
    uint32_t __fastcall CM2Model_GetNumPrimitives(client::CM2Model* self, void* edx);
    void __fastcall CM2Model_GatherModelBatchesShadowMap(client::CM2Model* self, void* edx, client::CModelBatchList& untextured,
                                                         client::CModelBatchList& textured);
    void __fastcall CM2Model_RenderBatchShadowMap(client::CM2Model* self, void* edx, int32_t untextured, client::M2Batch* batch,
                                                  const client::CModelBatchList& list, uint32_t index,
                                                  client::M2SkinSection* section, client::M2SkinSection* prevSection);

    // Geosets: a newer skin section's id is its 16 low bits (its level above them).
    void __fastcall CM2Model_SetGeometryVisible(client::CM2Model* self, void* edx, uint32_t first, uint32_t last, int32_t visible);

    // The readers of the records a newer model lays out otherwise (called by the native parse).
    int32_t __cdecl M2Init_NewerCameras(uint8_t* base, uint32_t size, const client::M2Data& data, client::M2Array_M2Camera& array);
    int32_t __cdecl M2Init_StridedParticles(uint8_t* base, uint32_t size, const client::M2Data& data,
                                            client::M2Array_M2Particle& array, uint32_t stride);

    /// The client's functions the wrappers call: their entry points in Wow.exe until the wrappers are in (through them a
    /// harness calls the client's code), then each field is the link its wrapper is attached with (native/Install.cpp,
    /// character/looks/CharacterGeosets.cpp): the core writes the next link of the chain there and keeps it up to date.
    struct Originals
    {
        decltype(&CM2Shared_Load) load;
        decltype(&CM2Shared_FinishLoading) finishLoading;
        decltype(&CM2Shared_dtor) sharedDtor;
        decltype(&CM2Shared_Initialize) initialize;
        decltype(&CM2Shared_SubstituteSimpleShaders) substituteSimpleShaders;
        decltype(&MakeSkinFileName) makeSkinFileName;
        decltype(&MakeAnimFileName) makeAnimFileName;
        decltype(&CM2Model_SetPrimaryBoneSequence) setPrimaryBoneSequence;
        /// CM2Shared::FinishLoadingLowPrioritySequence (native/Skeletons.hpp): a client model's sequence keys.
        int32_t(__fastcall* finishSequence)(client::CM2Shared* self, void* edx, uint32_t sequenceIndex, uint8_t* buffer, uint32_t size);
        void(__cdecl* applyMonsterGeosets)(client::CM2Model* model, const void* displayRec);
    };
    extern Originals g_original;
}
