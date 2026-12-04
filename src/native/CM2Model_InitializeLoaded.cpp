// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Model::InitializeLoaded: newer particles and cameras at their layout.

// baseline: gen/CM2Model_InitializeLoaded.gen.cpp 0x923216584a209415

#include "character/FaceBones.hpp"
#include "gen/Types.gen.hpp"
#include "native/Records.hpp"
#include "render/BlendModes.hpp"

#include <new>
#include <typeinfo>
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

namespace wxl_modern_m2::native
{
    using namespace wxl_modern_m2::gen;

    namespace
    {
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
    }

    // M2ModelTrack<float>::M2ModelTrack, inlined in Wow.exe: a function of its own here.
    static void __cdecl M2ModelTrack_float_M2ModelTrack(M2ModelTrack_float* self)
    {
        using T [[maybe_unused]] = float;
        self->m_currentKey = 0;
        self->m_secondaryKey = 0;
        memset(&self->m_currentValue, 0, sizeof(T));
    }

    // M2ModelTrack<unsigned char>::M2ModelTrack, inlined in Wow.exe: a function of its own here.
    static void __cdecl M2ModelTrack_unsigned_char_M2ModelTrack(M2ModelTrack_unsignedchar* self)
    {
        using T [[maybe_unused]] = unsigned char;
        self->m_currentKey = 0;
        self->m_secondaryKey = 0;
        memset(&self->m_currentValue, 0, sizeof(T));
    }

    // TSGrowableArray<CTexture *>::TSGrowableArray, inlined in Wow.exe: a function of its own here.
    static void __cdecl TSGrowableArray_CTexture_TSGrowableArray(TSGrowableArray_CTexture_ptr* self)
    {
        using T [[maybe_unused]] = CTexture *;
        self->m_chunk = 0;
    }

    // TSGrowableArray<CRibbonMat>::TSGrowableArray, inlined in Wow.exe: a function of its own here.
    static void __cdecl TSGrowableArray_CRibbonMat_TSGrowableArray(TSGrowableArray_CRibbonMat* self)
    {
        using T [[maybe_unused]] = CRibbonMat;
        self->m_chunk = 0;
    }

    // TSGrowableArray<unsigned int>::TSGrowableArray, inlined in Wow.exe: a function of its own here.
    static void __cdecl TSGrowableArray_unsigned_int_TSGrowableArray(TSGrowableArray_unsignedint* self)
    {
        using T [[maybe_unused]] = unsigned int;
        self->m_chunk = 0;
    }

    // CImVector::CImVector, inlined in Wow.exe: a function of its own here.
    static void __cdecl CImVector_ctor(CImVector* self)
    {
        self->b = 0;
        self->g = 0;
        self->r = 0;
        self->a = 0;
    }

    // M2Array<C3Vector>::Data, inlined in Wow.exe: a function of its own here.
    static C3Vector * __cdecl M2Array_C3Vector_Data(M2Array_C3Vector* self)
    {
        using T [[maybe_unused]] = C3Vector;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<char>::Data, inlined in Wow.exe: a function of its own here.
    static char * __cdecl M2Array_char_Data(M2Array_char* self)
    {
        using T [[maybe_unused]] = char;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2Particle>::Data, inlined in Wow.exe: a function of its own here.
    static M2Particle * __cdecl M2Array_M2Particle_Data(M2Array_M2Particle* self)
    {
        using T [[maybe_unused]] = M2Particle;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2Particle>::operator[], inlined in Wow.exe: a function of its own here.
    static M2Particle & __cdecl M2Array_M2Particle_operator(M2Array_M2Particle* self, uint32_t index)
    {
        return ParticleAt(self, index); // at the model's stride
    }

    // M2Array<M2CompBone>::Data, inlined in Wow.exe: a function of its own here.
    static M2CompBone * __cdecl M2Array_M2CompBone_Data(M2Array_M2CompBone* self)
    {
        using T [[maybe_unused]] = M2CompBone;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2CompBone>::operator[], inlined in Wow.exe: a function of its own here.
    static M2CompBone & __cdecl M2Array_M2CompBone_operator(M2Array_M2CompBone* self, uint32_t index)
    {
        using T [[maybe_unused]] = M2CompBone;
        return M2Array_M2CompBone_Data(const_cast<M2Array_M2CompBone*>(self))[index];
    }

    // C44Matrix::Identity, inlined in Wow.exe: a function of its own here.
    static void __cdecl C44Matrix_Identity(C44Matrix* self)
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

    // TSGrowableArray<CTexture *>::CalcChunkSize, inlined in Wow.exe: a function of its own here.
    static uint32_t __cdecl TSGrowableArray_CTexture_CalcChunkSize(TSGrowableArray_CTexture_ptr* self, uint32_t count)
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
    static void __cdecl TSGrowableArray_CTexture_SetCount(TSGrowableArray_CTexture_ptr* self, uint32_t count)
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
    static uint32_t __cdecl TSGrowableArray_unsigned_int_CalcChunkSize(TSGrowableArray_unsignedint* self, uint32_t count)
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
    static void __cdecl TSGrowableArray_unsigned_int_SetCount(TSGrowableArray_unsignedint* self, uint32_t count)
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
    static unsigned short * __cdecl M2Array_unsigned_short_Data(M2Array_unsignedshort* self)
    {
        using T [[maybe_unused]] = unsigned short;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<unsigned short>::operator[], inlined in Wow.exe: a function of its own here.
    static unsigned short & __cdecl M2Array_unsigned_short_operator(M2Array_unsignedshort* self, uint32_t index)
    {
        using T [[maybe_unused]] = unsigned short;
        return M2Array_unsigned_short_Data(const_cast<M2Array_unsignedshort*>(self))[index];
    }

    // M2Array<M2Texture>::Data, inlined in Wow.exe: a function of its own here.
    static M2Texture * __cdecl M2Array_M2Texture_Data(M2Array_M2Texture* self)
    {
        using T [[maybe_unused]] = M2Texture;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2Texture>::operator[], inlined in Wow.exe: a function of its own here.
    static M2Texture & __cdecl M2Array_M2Texture_operator(M2Array_M2Texture* self, uint32_t index)
    {
        using T [[maybe_unused]] = M2Texture;
        return M2Array_M2Texture_Data(const_cast<M2Array_M2Texture*>(self))[index];
    }

    // M2Array<M2Material>::Data, inlined in Wow.exe: a function of its own here.
    static M2Material * __cdecl M2Array_M2Material_Data(M2Array_M2Material* self)
    {
        using T [[maybe_unused]] = M2Material;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2Material>::operator[], inlined in Wow.exe: a function of its own here.
    static M2Material & __cdecl M2Array_M2Material_operator(M2Array_M2Material* self, uint32_t index)
    {
        using T [[maybe_unused]] = M2Material;
        return M2Array_M2Material_Data(const_cast<M2Array_M2Material*>(self))[index];
    }

    // M2Array<M2Array<float>>::Data, inlined in Wow.exe: a function of its own here.
    static M2Array_float * __cdecl M2Array_M2Array_Data(M2Array_M2Array_float* self)
    {
        using T [[maybe_unused]] = M2Array_float;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2Array<float>>::operator[], inlined in Wow.exe: a function of its own here.
    static M2Array_float & __cdecl M2Array_M2Array_operator(M2Array_M2Array_float* self, uint32_t index)
    {
        using T [[maybe_unused]] = M2Array_float;
        return M2Array_M2Array_Data(const_cast<M2Array_M2Array_float*>(self))[index];
    }

    // M2Array<float>::Data, inlined in Wow.exe: a function of its own here.
    static float * __cdecl M2Array_float_Data(M2Array_float* self)
    {
        using T [[maybe_unused]] = float;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<float>::operator[], inlined in Wow.exe: a function of its own here.
    static float & __cdecl M2Array_float_operator(M2Array_float* self, uint32_t index)
    {
        using T [[maybe_unused]] = float;
        return M2Array_float_Data(const_cast<M2Array_float*>(self))[index];
    }

    // CM2ModelHeap::Delete, inlined in Wow.exe: a function of its own here.
    static void __cdecl CM2ModelHeap_Delete(CM2ModelHeap* self, CM2Model * model)
    {
        stock::CM2Model_dtor(model, nullptr);
        stock::ObjectFree(self->m_heapId, model->m_handle);
    }

    // CM2Model::WaitForLoad, inlined in Wow.exe: a function of its own here.
    static void __cdecl CM2Model_WaitForLoad(CM2Model* self, const char * reason)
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
    static M2Sequence * __cdecl M2Array_M2Sequence_Data(M2Array_M2Sequence* self)
    {
        using T [[maybe_unused]] = M2Sequence;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2Sequence>::operator[], inlined in Wow.exe: a function of its own here.
    static M2Sequence & __cdecl M2Array_M2Sequence_operator(M2Array_M2Sequence* self, uint32_t index)
    {
        using T [[maybe_unused]] = M2Sequence;
        return M2Array_M2Sequence_Data(const_cast<M2Array_M2Sequence*>(self))[index];
    }

    // CM2Model::InitializeLoaded, Wow.exe 0x00832EA0 (thiscall).
    int32_t __fastcall CM2Model_InitializeLoaded(CM2Model* self, void* /* edx */)
    {
        CM2Shared* shared = self->m_shared;

        if (!(shared->m_flags & 1) || !(shared->m_flags & 2)) {
            return 1;
        }

        M2Data* data = shared->m_data;
        M2SkinProfile* skin = shared->m_skinData;
        uint32_t emitterBytes = 0;

        for (uint32_t i = 0; i < data->m_particles.m_count; i++) {
            switch (M2Array_M2Particle_operator(&(data->m_particles), i).m_emitterType) {
                case 1:
                    emitterBytes += sizeof(CPlaneParticleEmitter);
                    break;

                case 2:
                    emitterBytes += sizeof(CSphereParticleEmitter);
                    break;

                case 3:
                    emitterBytes += sizeof(CSplineParticleEmitter);
                    break;
            }
        }

        uint32_t ribbonCount = data->m_ribbons.m_count;
        uint32_t ribbonOffset = skin->m_skinSections.m_count * sizeof(uint32_t)
            + data->m_textures.m_count * sizeof(CTexture*)
            + data->m_loops.m_count * sizeof(int32_t)
            + data->m_bones.m_count * sizeof(M2ModelBone)
            + data->m_particles.m_count * (sizeof(M2ModelParticle) + sizeof(CParticleEmitter2*))
            + data->m_lights.m_count * sizeof(M2ModelLight)
            + data->m_textureWeights.m_count * sizeof(M2ModelTrack_float)
            + data->m_attachments.m_count * sizeof(M2ModelTrack_unsignedchar)
            + ribbonCount * (sizeof(M2ModelRibbon) + sizeof(CRibbonEmitter*))
            + data->m_colors.m_count * sizeof(M2ModelColor)
            + data->m_textureTransforms.m_count * sizeof(M2ModelTextureTransform)
            + data->m_cameras.m_count * sizeof(M2ModelCamera);
        uint32_t emitterOffset = ribbonOffset + ribbonCount * sizeof(CRibbonEmitter);

        uint8_t* memory = static_cast<uint8_t*>(stock::SMemAlloc(emitterBytes + emitterOffset, ".\\M2Model.cpp", 0, 0));

        if (!memory) {
            return 0;
        }

        uint8_t* cursor = memory;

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
                return 0;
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
                return 0;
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
            M2Camera* cameraData = CameraAt(self->m_shared, data, i, cameraLocal); // the client's layout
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
                const uint32_t ribbonLayers = RibbonLayers(self->m_shared, *ribbonData);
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

                stock::CRibbonEmitter_Initialize(self->m_ribbonEmitters[i], nullptr, RibbonEdgesPerSecond(self->m_shared, *ribbonData), ribbonData->m_edgeLifetime, color, stock::CM2Model_s_ribbonTextures, stock::CM2Model_s_ribbonMaterials, stock::CM2Model_s_ribbonTextureTypes, texCoords, ribbonData->m_textureRows, ribbonData->m_textureCols);
                RibbonLifetime(self->m_shared, *ribbonData, *self->m_ribbonEmitters[i]);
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

                M2Track_float& gravityTrack = GravityTrack(self->m_shared, i, *particleData);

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

                if (const bind::ParticleExtra* extra = ExtraOf(self->m_shared, i); extra && extra->hasZSource) {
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

                switch (ParticleBlend(self->m_shared, particleData->m_blendMode)) {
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
                    // every blended particle (ParticleBlend gives 7 only once render/BlendAdd.cpp's reads are in).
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

                stock::CParticleEmitter2_SetMaterial(emitter, nullptr, material, self->m_shared->m_textures[ParticleTexture(self->m_shared, *particleData)]);

                if (RefractionParticle(*particleData)) {
                    if (bind::ModelSide* side = Newer(self->m_shared)) {
                        NoteOnce(*side, bind::kNoteRefraction, self->m_shared->m_fileName,
                                 g_switches.refractionParticles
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

                if (const char* geometry = ParticleModel(self->m_shared, "GPID", i, modelName)) {
                    stock::CParticleEmitter2_SetModel(emitter, nullptr, self->m_scene, geometry);
                }

                if (const char* recursion = ParticleModel(self->m_shared, "RPID", i, modelName)) {
                    stock::CParticleEmitter2_CreateChildEmittersFromModel(emitter, nullptr, self->m_scene, recursion);
                }

                stock::CParticleEmitter2_DetermineIfSimple(emitter, nullptr);
                particle->m_visibilityTrack.m_currentValue = 1;
            }
        }

        uint32_t optimize = 0;

        if (self->m_shared->m_maxInstances > 1 && (!self->m_model30 || (self->m_model30->m_fFlags & 0x10))) {
            optimize = 1;
        }

        CM2Model* source = self->m_model30;
        self->m_fFlags = (self->m_fFlags & ~0x10u) | (optimize << 4);

        if (source) {
            // A copy of a retail character's model (character/FaceBones.hpp): its source's bone pose, while the
            // source is held.
            character::face::Copied(self, source);

            if (source->m_refCount-- == 1) {
                CM2ModelHeap_Delete(stock::g_modelPool, source);
            }

            self->m_model30 = nullptr;
        }

        CM2Model** link = &self->m_attachList;

        while (*link) {
            CM2Model* child = *link;
            uint32_t id = child->m_attachmentId;
            M2Data* current = self->m_shared->m_data;
            uint16_t index = id < current->m_attachmentIndicesById.m_count ? M2Array_unsigned_short_operator(&(current->m_attachmentIndicesById), id) : 0xFFFF;

            // A character's skinned model the client copied with it has no attachment of its id: kept at the root.
            if (index == 0xFFFF && !(child->m_fFlags & 0x40000) && character::face::KeepCopiedChild(id)) {
                child->m_fFlags |= 0x40000;
            }

            if (index != 0xFFFF || (child->m_fFlags & 0x40000)) {
                child->m_attachmentIndex = index;
                link = &(*link)->m_attachNext;
            } else {
                stock::CM2Model_DetachFromParent(child, nullptr);
            }
        }

        CM2Shared* currentShared = self->m_shared;
        M2Data* currentData = currentShared->m_data;

        if (currentData->m_bones.m_count == 1 && currentData->m_sequences.m_count == 1) {
            uint32_t boneFlags = M2Array_M2CompBone_operator(&(currentData->m_bones), 0).m_flags;

            if (!(boneFlags & 0x280) && !(boneFlags & 0x78) && !currentData->m_lights.m_count && !currentData->m_cameras.m_count && !currentData->m_ribbons.m_count && !currentData->m_particles.m_count && !currentData->m_colors.m_count) {
                self->m_fFlags |= 0x1000;
            }
        }

        self->m_fFlags = (self->m_fFlags & 0xFFFFF7FC) | 0x801;

        M2SequenceFallback fallback;
        uint16_t standId = stock::CM2Model_SequenceFallbackById(self, nullptr, &fallback, 0)->m_id;

        if (!(self->m_fFlags & 1)) {
            CM2Model_WaitForLoad(self, nullptr);
        }

        uint32_t sequenceId = stock::CM2Model_HasSequence(self, nullptr, self->m_shared->m_data, standId) ? 0 : M2Array_M2Sequence_operator(&(data->m_sequences), 0).m_id;
        stock::CM2Model_SetBoneSequence(self, nullptr, 0xFFFFFFFF, sequenceId, 0xFFFFFFFF, 0, 1.0f, 0, 1);

        if (self->m_sequenceCallback || data->m_sequences.m_count > 1 || (self->m_eventCallback && data->m_events.m_count)) {
            self->m_fFlags |= 0x400000;
        }

        uint32_t time = self->m_scene->m_time;

        while (self->m_modelCallList) {
            CM2ModelCall* call = self->m_modelCallList;
            self->m_scene->m_time = call->m_time;

            switch (call->m_type) {
                case 0:
                    stock::CM2Model_ReplaceTexture(self, nullptr, call->m_args[0], reinterpret_cast<CTexture*>(call->m_args[1]));
                    break;

                case 1:
                    stock::CM2Model_SetGeometryVisible(self, nullptr, call->m_args[0], call->m_args[1], call->m_args[2]);
                    break;

                case 2:
                    stock::CM2Model_SetGeosetVisibilityRange(self, nullptr, call->m_args[0], call->m_args[1], call->m_args[2]);
                    break;

                case 3:
                    stock::CM2Model_OptimizeVisibleGeometry(self, nullptr);
                    break;

                case 4:
                    stock::CM2Model_SetBoneFlags(self, nullptr, call->m_args[0], call->m_args[1], call->m_args[2]);
                    break;

                case 5:
                    stock::CM2Model_SetBoneSequence(self, nullptr, call->m_args[0], call->m_args[1], call->m_args[2], call->m_args[3], *reinterpret_cast<float*>(&call->m_args[4]), call->m_args[5], call->m_args[6]);
                    break;

                case 6:
                    stock::CM2Model_UnsetBoneSequence(self, nullptr, call->m_args[0], call->m_args[1], call->m_args[2]);
                    break;

                case 7:
                    stock::CM2Model_SetBoneSequenceTime(self, nullptr, call->m_args[0], call->m_args[1]);
                    break;

                case 8:
                    stock::CM2Model_SetBoneSequenceSpeed(self, nullptr, call->m_args[0], *reinterpret_cast<float*>(&call->m_args[1]));
                    break;

                case 9:
                    stock::CM2Model_SetBoneProceduralTransform(self, nullptr, call->m_args[0], *reinterpret_cast<C44Matrix*>(&call->m_args[1]));
                    break;

                case 10:
                    stock::CM2Model_SetLightEnabled(self, nullptr, call->m_args[0], call->m_args[1]);
                    break;

                case 11:
                    stock::CM2Model_ReplaceParticleColor(self, nullptr, call->m_args[0], *reinterpret_cast<CImVector*>(&call->m_args[1]), *reinterpret_cast<CImVector*>(&call->m_args[2]), *reinterpret_cast<CImVector*>(&call->m_args[3]));
                    break;

                case 12:
                    stock::CM2Model_SetEmittersEnabled(self, nullptr, call->m_args[0]);
                    break;

                case 13:
                    stock::CM2Model_SetRibbonsEnabled(self, nullptr, call->m_args[0]);
                    break;

                case 14:
                    stock::CM2Model_LoadSequence(self, nullptr, call->m_args[0]);
                    break;
            }

            self->m_modelCallList = call->m_next;

            if (!call->m_type && call->m_args[1]) {
                stock::HandleClose(reinterpret_cast<HOBJECT__ *>(call->m_args[1]));
            }

            [&](void* wxl_d) { if (wxl_d) stock::SMemFree(wxl_d, "delete", -1, 0); }(call);
        }

        self->m_scene->m_time = time;
        stock::CM2Model_UpdateLoaded(self, nullptr);
        self->m_fFlags &= ~0x800u;
        // A retail character's face asked while the model loaded (character/FaceBones.hpp): its bones exist now.
        character::face::ModelLoaded(self);
        return 1;
    }
}
