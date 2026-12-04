// SPDX-License-Identifier: GPL-3.0-or-later
// What the pieces of CM2Model::InitializeLoaded share: the client functions and data they call, the functions
// Wow.exe inlines, and the phases of the load made functions of their own.

#pragma once

#include "client/Types.hpp"
#include "format/Records.hpp"
#include "native/Records.hpp"

#include <cstdint>
#include <cstring>
#include "wxl/offsets/CM2Light.hpp"
#include "wxl/offsets/CM2Model.hpp"
#include "wxl/offsets/CParticleEmitter2.hpp"
#include "wxl/offsets/CPlaneParticleEmitter.hpp"
#include "wxl/offsets/CRibbonEmitter.hpp"
#include "wxl/offsets/CSphereParticleEmitter.hpp"
#include "wxl/offsets/CSplineParticleEmitter.hpp"
#include "wxl/offsets/M2ModelBone.hpp"
#include "wxl/offsets/M2ModelLight.hpp"
#include "wxl/offsets/M2ModelParticle.hpp"
#include "wxl/offsets/SIMD.hpp"
#include "wxl/offsets/TSFixedArray.hpp"
#include "wxl/offsets/TSGrowableArray.hpp"
#include "wxl/offsets/crt.hpp"
#include "wxl/offsets/free/A.hpp"
#include "wxl/offsets/free/C.hpp"
#include "wxl/offsets/free/G.hpp"
#include "wxl/offsets/free/H.hpp"
#include "wxl/offsets/free/O.hpp"
#include "wxl/offsets/free/S.hpp"

namespace wxl_modern_m2::native::detail
{
    using namespace wxl_modern_m2::client;

    namespace stock
    {
        inline const auto TSFixedArray_CTexture_ReallocData = reinterpret_cast<void(__fastcall*)(TSFixedArray_CTexture_ptr*, void*, uint32_t)>(::wxl::offsets::TSFixedArray_T::ReallocData_6169A0);
        inline const auto TSFixedArray_unsigned_int_ReallocData = reinterpret_cast<void(__fastcall*)(TSFixedArray_unsignedint*, void*, uint32_t)>(::wxl::offsets::TSFixedArray_unsigned_int::ReallocData);
        inline const auto CM2Model_dtor = reinterpret_cast<void(__fastcall*)(CM2Model*, void*)>(::wxl::offsets::CM2Model::dtor);
        inline const auto ObjectFree = reinterpret_cast<void(__cdecl*)(uint32_t, uint32_t)>(::wxl::offsets::ObjectFree);
        inline const auto AsyncFileReadWait = reinterpret_cast<void(__cdecl*)(CAsyncObject *)>(::wxl::offsets::AsyncFileReadWait_);
        inline const auto CM2Model_InitializeLoaded = reinterpret_cast<int32_t(__fastcall*)(CM2Model*, void*)>(::wxl::offsets::CM2Model::InitializeLoaded);
        inline const auto SMemAlloc = reinterpret_cast<void *(__stdcall*)(size_t, const char *, int32_t, uint32_t)>(::wxl::offsets::SMemAlloc);
        inline const auto M2ModelBone_ctor = reinterpret_cast<void(__fastcall*)(M2ModelBone*, void*)>(::wxl::offsets::M2ModelBone::ctor);
        inline const auto SIMD_AllocA16 = reinterpret_cast<void *(__cdecl*)(uint32_t, const char *, int32_t)>(::wxl::offsets::SIMD::AllocA16);
        inline const auto HandleDuplicate = reinterpret_cast<HOBJECT__ *(__cdecl*)(HOBJECT__ *)>(::wxl::offsets::HandleDuplicate);
        inline const auto M2ModelLight_ctor = reinterpret_cast<void(__fastcall*)(M2ModelLight*, void*)>(::wxl::offsets::M2ModelLight::ctor);
        inline const auto CM2Light_Initialize = reinterpret_cast<void(__fastcall*)(CM2Light*, void*, CM2Scene *)>(::wxl::offsets::CM2Light::Initialize);
        inline const auto CM2Light_SetLightType = reinterpret_cast<void(__fastcall*)(CM2Light*, void*, M2LIGHTTYPE)>(::wxl::offsets::CM2Light::SetLightType);
        inline const auto CameraCreate = reinterpret_cast<CCamera *(__cdecl*)()>(::wxl::offsets::CameraCreate);
        inline const auto CameraSetFloat = reinterpret_cast<void(__cdecl*)(CCamera *, uint32_t, float)>(::wxl::offsets::CameraSetFloat);
        inline const auto CRibbonEmitter_ctor = reinterpret_cast<void(__fastcall*)(CRibbonEmitter*, void*)>(::wxl::offsets::CRibbonEmitter::ctor);
        inline const auto TSGrowableArray_CRibbonMat_SetCount = reinterpret_cast<void(__fastcall*)(TSGrowableArray_CRibbonMat*, void*, uint32_t)>(::wxl::offsets::TSGrowableArray_CRibbonMat::SetCount);
        inline const auto CRibbonEmitter_Initialize = reinterpret_cast<void(__fastcall*)(CRibbonEmitter*, void*, float, float, const CImVector &, const TSGrowableArray_CTexture_ptr &, const TSGrowableArray_CRibbonMat &, const TSGrowableArray_unsignedint &, const CAaRect &, uint32_t, uint32_t)>(::wxl::offsets::CRibbonEmitter::Initialize);
        inline const auto CRibbonEmitter_SetGravity = reinterpret_cast<void(__fastcall*)(CRibbonEmitter*, void*, float)>(::wxl::offsets::CRibbonEmitter::SetGravity);
        inline const auto CRibbonEmitter_SetDataEnabled = reinterpret_cast<void(__fastcall*)(CRibbonEmitter*, void*, int32_t)>(::wxl::offsets::CRibbonEmitter::SetDataEnabled);
        inline const auto M2ModelParticle_ctor = reinterpret_cast<void(__fastcall*)(M2ModelParticle*, void*)>(::wxl::offsets::M2ModelParticle::ctor);
        inline const auto CPlaneParticleEmitter_ctor = reinterpret_cast<void(__fastcall*)(CPlaneParticleEmitter*, void*)>(::wxl::offsets::CPlaneParticleEmitter::ctor);
        inline const auto CSphereParticleEmitter_ctor = reinterpret_cast<void(__fastcall*)(CSphereParticleEmitter*, void*)>(::wxl::offsets::CSphereParticleEmitter::ctor);
        inline const auto CSplineParticleEmitter_ctor = reinterpret_cast<void(__fastcall*)(CSplineParticleEmitter*, void*)>(::wxl::offsets::CSplineParticleEmitter::ctor);
        inline const auto CParticleEmitter2_SetZsource = reinterpret_cast<void(__fastcall*)(CParticleEmitter2*, void*, float)>(::wxl::offsets::CParticleEmitter2::SetZsource);
        inline const auto CParticleEmitter2_SetParticleStyle = reinterpret_cast<void(__fastcall*)(CParticleEmitter2*, void*, int32_t, int32_t, float, int32_t)>(::wxl::offsets::CParticleEmitter2::SetParticleStyle);
        inline const auto CParticleEmitter2_SetTextureDimensions = reinterpret_cast<void(__fastcall*)(CParticleEmitter2*, void*, uint32_t, uint32_t)>(::wxl::offsets::CParticleEmitter2::SetTextureDimensions);
        inline const auto CParticleEmitter2_SetChooseRandomTexture = reinterpret_cast<void(__fastcall*)(CParticleEmitter2*, void*, int32_t)>(::wxl::offsets::CParticleEmitter2::SetChooseRandomTexture);
        inline const auto CParticleEmitter2_SetMaterial = reinterpret_cast<void(__fastcall*)(CParticleEmitter2*, void*, const CParticleMat &, CTexture *)>(::wxl::offsets::CParticleEmitter2::SetMaterial);
        inline const auto CParticleEmitter2_GetReplacementColors = reinterpret_cast<void(__fastcall*)(CParticleEmitter2*, void*, CImVector &, CImVector &, CImVector &)>(::wxl::offsets::CParticleEmitter2::GetReplacementColors);
        inline const auto CParticleEmitter2_SetParticleColors = reinterpret_cast<void(__fastcall*)(CParticleEmitter2*, void*, const CImVector &, const CImVector &, const CImVector &)>(::wxl::offsets::CParticleEmitter2::SetParticleColors);
        inline const auto CParticleEmitter2_SetTwinkleScale = reinterpret_cast<void(__fastcall*)(CParticleEmitter2*, void*, const CRange &)>(::wxl::offsets::CParticleEmitter2::SetTwinkleScale);
        inline const auto CParticleEmitter2_SetFollowParams = reinterpret_cast<void(__fastcall*)(CParticleEmitter2*, void*, float, float, float, float)>(::wxl::offsets::CParticleEmitter2::SetFollowParams);
        inline const auto CSplineParticleEmitter_SetSpline = reinterpret_cast<void(__fastcall*)(CSplineParticleEmitter*, void*, const C3Vector *, uint32_t)>(::wxl::offsets::CSplineParticleEmitter::SetSpline);
        inline const auto CParticleEmitter2_SetModel = reinterpret_cast<void(__fastcall*)(CParticleEmitter2*, void*, CM2Scene *, const char *)>(::wxl::offsets::CParticleEmitter2::SetModel);
        inline const auto CParticleEmitter2_CreateChildEmittersFromModel = reinterpret_cast<void(__fastcall*)(CParticleEmitter2*, void*, CM2Scene *, const char *)>(::wxl::offsets::CParticleEmitter2::CreateChildEmittersFromModel);
        inline const auto CParticleEmitter2_DetermineIfSimple = reinterpret_cast<void(__fastcall*)(CParticleEmitter2*, void*)>(::wxl::offsets::CParticleEmitter2::DetermineIfSimple);
        inline const auto CM2Model_DetachFromParent = reinterpret_cast<void(__fastcall*)(CM2Model*, void*)>(::wxl::offsets::CM2Model::DetachFromParent);
        inline const auto CM2Model_SequenceFallbackById = reinterpret_cast<M2SequenceFallback *(__fastcall*)(CM2Model*, void*, M2SequenceFallback *, uint32_t)>(::wxl::offsets::CM2Model::SequenceFallbackById);
        inline const auto CM2Model_HasSequence = reinterpret_cast<int32_t(__fastcall*)(CM2Model*, void*, const M2Data *, uint32_t)>(::wxl::offsets::CM2Model::HasSequence);
        inline const auto CM2Model_SetBoneSequence = reinterpret_cast<void(__fastcall*)(CM2Model*, void*, uint32_t, uint32_t, uint32_t, uint32_t, float, int32_t, int32_t)>(::wxl::offsets::CM2Model::SetBoneSequence);
        inline const auto CM2Model_ReplaceTexture = reinterpret_cast<void(__fastcall*)(CM2Model*, void*, uint32_t, CTexture *)>(::wxl::offsets::CM2Model::ReplaceTexture);
        inline const auto CM2Model_SetGeometryVisible = reinterpret_cast<void(__fastcall*)(CM2Model*, void*, uint32_t, uint32_t, int32_t)>(::wxl::offsets::CM2Model::SetGeometryVisible);
        inline const auto CM2Model_SetGeosetVisibilityRange = reinterpret_cast<void(__fastcall*)(CM2Model*, void*, uint32_t, uint32_t, int32_t)>(::wxl::offsets::CM2Model::SetGeosetVisibilityRange);
        inline const auto CM2Model_OptimizeVisibleGeometry = reinterpret_cast<void(__fastcall*)(CM2Model*, void*)>(::wxl::offsets::CM2Model::OptimizeVisibleGeometry);
        inline const auto CM2Model_SetBoneFlags = reinterpret_cast<void(__fastcall*)(CM2Model*, void*, uint32_t, uint32_t, uint32_t)>(::wxl::offsets::CM2Model::SetBoneFlags);
        inline const auto CM2Model_UnsetBoneSequence = reinterpret_cast<void(__fastcall*)(CM2Model*, void*, uint32_t, int32_t, int32_t)>(::wxl::offsets::CM2Model::UnsetBoneSequence);
        inline const auto CM2Model_SetBoneSequenceTime = reinterpret_cast<void(__fastcall*)(CM2Model*, void*, uint32_t, uint32_t)>(::wxl::offsets::CM2Model::SetBoneSequenceTime);
        inline const auto CM2Model_SetBoneSequenceSpeed = reinterpret_cast<void(__fastcall*)(CM2Model*, void*, uint32_t, float)>(::wxl::offsets::CM2Model::SetBoneSequenceSpeed);
        inline const auto CM2Model_SetBoneProceduralTransform = reinterpret_cast<void(__fastcall*)(CM2Model*, void*, uint32_t, const C44Matrix &)>(::wxl::offsets::CM2Model::SetBoneProceduralTransform);
        inline const auto CM2Model_SetLightEnabled = reinterpret_cast<void(__fastcall*)(CM2Model*, void*, uint32_t, uint32_t)>(::wxl::offsets::CM2Model::SetLightEnabled);
        inline const auto CM2Model_ReplaceParticleColor = reinterpret_cast<void(__fastcall*)(CM2Model*, void*, uint32_t, CImVector, CImVector, CImVector)>(::wxl::offsets::CM2Model::ReplaceParticleColor);
        inline const auto CM2Model_SetEmittersEnabled = reinterpret_cast<void(__fastcall*)(CM2Model*, void*, int32_t)>(::wxl::offsets::CM2Model::SetEmittersEnabled);
        inline const auto CM2Model_SetRibbonsEnabled = reinterpret_cast<void(__fastcall*)(CM2Model*, void*, uint32_t)>(::wxl::offsets::CM2Model::SetRibbonsEnabled);
        inline const auto CM2Model_LoadSequence = reinterpret_cast<void(__fastcall*)(CM2Model*, void*, uint32_t)>(::wxl::offsets::CM2Model::LoadSequence);
        inline const auto HandleClose = reinterpret_cast<void(__cdecl*)(HOBJECT__ *)>(::wxl::offsets::HandleClose);
        inline const auto SMemFree = reinterpret_cast<int32_t(__stdcall*)(void *, const char *, int32_t, uint32_t)>(::wxl::offsets::SMemFree);
        inline const auto CM2Model_UpdateLoaded = reinterpret_cast<void(__fastcall*)(CM2Model*, void*)>(::wxl::offsets::CM2Model::UpdateLoaded);
        inline auto& CM2Model_s_ribbonStaticsBuilt = *reinterpret_cast<uint32_t*>(::wxl::offsets::CM2Model::s_ribbonStaticsBuilt);
        inline auto& CM2Model_s_ribbonTextures = *reinterpret_cast<TSGrowableArray_CTexture_ptr*>(::wxl::offsets::CM2Model::s_ribbonTextures);
        inline auto& CM2Model_s_ribbonMaterials = *reinterpret_cast<TSGrowableArray_CRibbonMat*>(::wxl::offsets::CM2Model::s_ribbonMaterials);
        inline auto& CM2Model_s_ribbonTextureTypes = *reinterpret_cast<TSGrowableArray_unsignedint*>(::wxl::offsets::CM2Model::s_ribbonTextureTypes);
        // An array through a pointer: MSVC binds a reference to an array at a fixed address wrongly.
        inline const uint32_t* const s_ribbonBlendModes = reinterpret_cast<const uint32_t*>(::wxl::offsets::s_ribbonBlendModes);
        inline auto& g_modelPool = *reinterpret_cast<CM2ModelHeap **>(::wxl::offsets::g_modelPool);
    }

    // M2ModelTrack<float>::M2ModelTrack, inlined in Wow.exe: a function of its own here.
    inline void __cdecl M2ModelTrack_float_M2ModelTrack(M2ModelTrack_float* self)
    {
        using T [[maybe_unused]] = float;
        self->m_currentKey = 0;
        self->m_secondaryKey = 0;
        memset(&self->m_currentValue, 0, sizeof(T));
    }

    // M2ModelTrack<unsigned char>::M2ModelTrack, inlined in Wow.exe: a function of its own here.
    inline void __cdecl M2ModelTrack_unsigned_char_M2ModelTrack(M2ModelTrack_unsignedchar* self)
    {
        using T [[maybe_unused]] = unsigned char;
        self->m_currentKey = 0;
        self->m_secondaryKey = 0;
        memset(&self->m_currentValue, 0, sizeof(T));
    }

    // TSGrowableArray<CTexture *>::TSGrowableArray, inlined in Wow.exe: a function of its own here.
    inline void __cdecl TSGrowableArray_CTexture_TSGrowableArray(TSGrowableArray_CTexture_ptr* self)
    {
        using T [[maybe_unused]] = CTexture *;
        self->m_chunk = 0;
    }

    // TSGrowableArray<CRibbonMat>::TSGrowableArray, inlined in Wow.exe: a function of its own here.
    inline void __cdecl TSGrowableArray_CRibbonMat_TSGrowableArray(TSGrowableArray_CRibbonMat* self)
    {
        using T [[maybe_unused]] = CRibbonMat;
        self->m_chunk = 0;
    }

    // TSGrowableArray<unsigned int>::TSGrowableArray, inlined in Wow.exe: a function of its own here.
    inline void __cdecl TSGrowableArray_unsigned_int_TSGrowableArray(TSGrowableArray_unsignedint* self)
    {
        using T [[maybe_unused]] = unsigned int;
        self->m_chunk = 0;
    }

    // CImVector::CImVector, inlined in Wow.exe: a function of its own here.
    inline void __cdecl CImVector_ctor(CImVector* self)
    {
        self->b = 0;
        self->g = 0;
        self->r = 0;
        self->a = 0;
    }

    // M2Array<C3Vector>::Data, inlined in Wow.exe: a function of its own here.
    inline C3Vector * __cdecl M2Array_C3Vector_Data(M2Array_C3Vector* self)
    {
        using T [[maybe_unused]] = C3Vector;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<char>::Data, inlined in Wow.exe: a function of its own here.
    inline char * __cdecl M2Array_char_Data(M2Array_char* self)
    {
        using T [[maybe_unused]] = char;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2Particle>::Data, inlined in Wow.exe: a function of its own here.
    inline M2Particle * __cdecl M2Array_M2Particle_Data(M2Array_M2Particle* self)
    {
        using T [[maybe_unused]] = M2Particle;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2Particle>::operator[], inlined in Wow.exe: a function of its own here.
    inline M2Particle & __cdecl M2Array_M2Particle_operator(M2Array_M2Particle* self, uint32_t index)
    {
        return format::ParticleAt(self, index); // at the model's stride
    }

    // M2Array<M2CompBone>::Data, inlined in Wow.exe: a function of its own here.
    inline M2CompBone * __cdecl M2Array_M2CompBone_Data(M2Array_M2CompBone* self)
    {
        using T [[maybe_unused]] = M2CompBone;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2CompBone>::operator[], inlined in Wow.exe: a function of its own here.
    inline M2CompBone & __cdecl M2Array_M2CompBone_operator(M2Array_M2CompBone* self, uint32_t index)
    {
        using T [[maybe_unused]] = M2CompBone;
        return M2Array_M2CompBone_Data(const_cast<M2Array_M2CompBone*>(self))[index];
    }

    // C44Matrix::Identity, inlined in Wow.exe: a function of its own here.
    inline void __cdecl C44Matrix_Identity(C44Matrix* self)
    {
        self->d3 = 1.0f;
        self->c2 = 1.0f;
        self->b1 = 1.0f;
        self->a0 = 1.0f;
        self->d2 = 0.0f;
        self->d1 = 0.0f;
        self->d0 = 0.0f;
        self->c3 = 0.0f;
        self->c1 = 0.0f;
        self->c0 = 0.0f;
        self->b3 = 0.0f;
        self->b2 = 0.0f;
        self->b0 = 0.0f;
        self->a3 = 0.0f;
        self->a2 = 0.0f;
        self->a1 = 0.0f;
    }

    // M2Array<M2Light>::Data, inlined in Wow.exe: a function of its own here.
    inline M2Light * __cdecl M2Array_M2Light_Data(M2Array_M2Light* self)
    {
        using T [[maybe_unused]] = M2Light;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2Light>::operator[], inlined in Wow.exe: a function of its own here.
    inline M2Light & __cdecl M2Array_M2Light_operator(M2Array_M2Light* self, uint32_t index)
    {
        using T [[maybe_unused]] = M2Light;
        return M2Array_M2Light_Data(const_cast<M2Array_M2Light*>(self))[index];
    }

    // M2Array<M2Camera>::Data, inlined in Wow.exe: a function of its own here.
    inline M2Camera * __cdecl M2Array_M2Camera_Data(M2Array_M2Camera* self)
    {
        using T [[maybe_unused]] = M2Camera;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2Camera>::operator[], inlined in Wow.exe: a function of its own here.
    inline M2Camera & __cdecl M2Array_M2Camera_operator(M2Array_M2Camera* self, uint32_t index)
    {
        using T [[maybe_unused]] = M2Camera;
        return M2Array_M2Camera_Data(const_cast<M2Array_M2Camera*>(self))[index];
    }

    // M2Array<M2Ribbon>::Data, inlined in Wow.exe: a function of its own here.
    inline M2Ribbon * __cdecl M2Array_M2Ribbon_Data(M2Array_M2Ribbon* self)
    {
        using T [[maybe_unused]] = M2Ribbon;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2Ribbon>::operator[], inlined in Wow.exe: a function of its own here.
    inline M2Ribbon & __cdecl M2Array_M2Ribbon_operator(M2Array_M2Ribbon* self, uint32_t index)
    {
        using T [[maybe_unused]] = M2Ribbon;
        return M2Array_M2Ribbon_Data(const_cast<M2Array_M2Ribbon*>(self))[index];
    }

    // TSGrowableArray<CTexture *>::CalcChunkSize, inlined in Wow.exe: a function of its own here.
    inline uint32_t __cdecl TSGrowableArray_CTexture_CalcChunkSize(TSGrowableArray_CTexture_ptr* self, uint32_t count)
    {
        using T [[maybe_unused]] = CTexture *;
        uint32_t maxchunk = 256 / sizeof(T) > 8 ? 256 / sizeof(T) : 8;

        if (count >= maxchunk) {
            self->m_chunk = maxchunk;
            return maxchunk;
        }

        uint32_t result = count;

        for (uint32_t bits = count & (count - 1); bits; bits &= bits - 1) {
            result = bits;
        }

        return result ? result : 1;
    }

    // TSGrowableArray<CTexture *>::SetCount, inlined in Wow.exe: a function of its own here.
    inline void __cdecl TSGrowableArray_CTexture_SetCount(TSGrowableArray_CTexture_ptr* self, uint32_t count)
    {
        using T [[maybe_unused]] = CTexture *;
        if (count > self->m_count) {
            if (count > self->m_alloc) {
                uint32_t chunk = self->m_chunk ? self->m_chunk : TSGrowableArray_CTexture_CalcChunkSize(self, count);
                uint32_t alloc = count;

                if (count % chunk) {
                    alloc = count + chunk - count % chunk;
                }

                stock::TSFixedArray_CTexture_ReallocData(self, nullptr, alloc);
            }

            for (uint32_t i = self->m_count; i < count; i++) {
                new (&self->m_data[i]) T;
            }
        } else if (count < self->m_count) {
            for (uint32_t i = count; i < self->m_count; i++) {
                self->m_data[i].~T();
            }
        }

        self->m_count = count;
    }

    // TSGrowableArray<unsigned int>::CalcChunkSize, inlined in Wow.exe: a function of its own here.
    inline uint32_t __cdecl TSGrowableArray_unsigned_int_CalcChunkSize(TSGrowableArray_unsignedint* self, uint32_t count)
    {
        using T [[maybe_unused]] = unsigned int;
        uint32_t maxchunk = 256 / sizeof(T) > 8 ? 256 / sizeof(T) : 8;

        if (count >= maxchunk) {
            self->m_chunk = maxchunk;
            return maxchunk;
        }

        uint32_t result = count;

        for (uint32_t bits = count & (count - 1); bits; bits &= bits - 1) {
            result = bits;
        }

        return result ? result : 1;
    }

    // TSGrowableArray<unsigned int>::SetCount, inlined in Wow.exe: a function of its own here.
    inline void __cdecl TSGrowableArray_unsigned_int_SetCount(TSGrowableArray_unsignedint* self, uint32_t count)
    {
        using T [[maybe_unused]] = unsigned int;
        if (count > self->m_count) {
            if (count > self->m_alloc) {
                uint32_t chunk = self->m_chunk ? self->m_chunk : TSGrowableArray_unsigned_int_CalcChunkSize(self, count);
                uint32_t alloc = count;

                if (count % chunk) {
                    alloc = count + chunk - count % chunk;
                }

                stock::TSFixedArray_unsigned_int_ReallocData(self, nullptr, alloc);
            }

            for (uint32_t i = self->m_count; i < count; i++) {
                new (&self->m_data[i]) T;
            }
        } else if (count < self->m_count) {
            for (uint32_t i = count; i < self->m_count; i++) {
                self->m_data[i].~T();
            }
        }

        self->m_count = count;
    }

    // M2Array<unsigned short>::Data, inlined in Wow.exe: a function of its own here.
    inline unsigned short * __cdecl M2Array_unsigned_short_Data(M2Array_unsignedshort* self)
    {
        using T [[maybe_unused]] = unsigned short;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<unsigned short>::operator[], inlined in Wow.exe: a function of its own here.
    inline unsigned short & __cdecl M2Array_unsigned_short_operator(M2Array_unsignedshort* self, uint32_t index)
    {
        using T [[maybe_unused]] = unsigned short;
        return M2Array_unsigned_short_Data(const_cast<M2Array_unsignedshort*>(self))[index];
    }

    // M2Array<M2Texture>::Data, inlined in Wow.exe: a function of its own here.
    inline M2Texture * __cdecl M2Array_M2Texture_Data(M2Array_M2Texture* self)
    {
        using T [[maybe_unused]] = M2Texture;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2Texture>::operator[], inlined in Wow.exe: a function of its own here.
    inline M2Texture & __cdecl M2Array_M2Texture_operator(M2Array_M2Texture* self, uint32_t index)
    {
        using T [[maybe_unused]] = M2Texture;
        return M2Array_M2Texture_Data(const_cast<M2Array_M2Texture*>(self))[index];
    }

    // M2Array<M2Material>::Data, inlined in Wow.exe: a function of its own here.
    inline M2Material * __cdecl M2Array_M2Material_Data(M2Array_M2Material* self)
    {
        using T [[maybe_unused]] = M2Material;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2Material>::operator[], inlined in Wow.exe: a function of its own here.
    inline M2Material & __cdecl M2Array_M2Material_operator(M2Array_M2Material* self, uint32_t index)
    {
        using T [[maybe_unused]] = M2Material;
        return M2Array_M2Material_Data(const_cast<M2Array_M2Material*>(self))[index];
    }

    // M2Array<M2Array<float>>::Data, inlined in Wow.exe: a function of its own here.
    inline M2Array_float * __cdecl M2Array_M2Array_Data(M2Array_M2Array_float* self)
    {
        using T [[maybe_unused]] = M2Array_float;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2Array<float>>::operator[], inlined in Wow.exe: a function of its own here.
    inline M2Array_float & __cdecl M2Array_M2Array_operator(M2Array_M2Array_float* self, uint32_t index)
    {
        using T [[maybe_unused]] = M2Array_float;
        return M2Array_M2Array_Data(const_cast<M2Array_M2Array_float*>(self))[index];
    }

    // M2Array<float>::Data, inlined in Wow.exe: a function of its own here.
    inline float * __cdecl M2Array_float_Data(M2Array_float* self)
    {
        using T [[maybe_unused]] = float;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<float>::operator[], inlined in Wow.exe: a function of its own here.
    inline float & __cdecl M2Array_float_operator(M2Array_float* self, uint32_t index)
    {
        using T [[maybe_unused]] = float;
        return M2Array_float_Data(const_cast<M2Array_float*>(self))[index];
    }

    // CM2ModelHeap::Delete, inlined in Wow.exe: a function of its own here.
    inline void __cdecl CM2ModelHeap_Delete(CM2ModelHeap* self, CM2Model * model)
    {
        stock::CM2Model_dtor(model, nullptr);
        stock::ObjectFree(self->m_heapId, model->m_handle);
    }

    // CM2Model::WaitForLoad, inlined in Wow.exe: a function of its own here.
    inline void __cdecl CM2Model_WaitForLoad(CM2Model* self, const char * reason)
    {
        if (self->m_shared->m_asyncObject) {
            stock::AsyncFileReadWait(self->m_shared->m_asyncObject);
        }

        if (self->m_shared->m_asyncObject) {
            stock::AsyncFileReadWait(self->m_shared->m_asyncObject);
        }

        if (self->m_flags & 0x20) {
            stock::CM2Model_InitializeLoaded(self, nullptr);
        }
    }

    // M2Array<M2Sequence>::Data, inlined in Wow.exe: a function of its own here.
    inline M2Sequence * __cdecl M2Array_M2Sequence_Data(M2Array_M2Sequence* self)
    {
        using T [[maybe_unused]] = M2Sequence;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2Sequence>::operator[], inlined in Wow.exe: a function of its own here.
    inline M2Sequence & __cdecl M2Array_M2Sequence_operator(M2Array_M2Sequence* self, uint32_t index)
    {
        using T [[maybe_unused]] = M2Sequence;
        return M2Array_M2Sequence_Data(const_cast<M2Array_M2Sequence*>(self))[index];
    }

    // The records of the model: the bones, loops, skin sections, colours, textures, weights, transforms, attachments,
    // lights and cameras, laid out from the cursor. False when memory is short.
    bool InitRecords(CM2Model* self, M2Data* data, M2SkinProfile* skin, uint8_t*& cursor);

    // The ribbons and the particle emitters, made from the cursor on and from the emitter areas of the block.
    void InitExtras(CM2Model* self, M2Data* data, uint8_t* memory, uint32_t ribbonOffset, uint32_t emitterOffset, uint8_t*& cursor);
}
