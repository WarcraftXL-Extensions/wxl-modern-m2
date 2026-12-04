// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Scene::Animate: the bindings and helpers its pieces (CM2Scene_Animate.cpp, CM2Scene_AnimateDraw.cpp,
// CM2Scene_AnimatePost.cpp) share, and the two parts the entry point calls.

#pragma once

#include "client/Types.hpp"
#include "format/Records.hpp"
#include "native/Records.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/C44Matrix.hpp"
#include "wxl/offsets/CM2Cache.hpp"
#include "wxl/offsets/CM2Model.hpp"
#include "wxl/offsets/CM2Scene.hpp"
#include "wxl/offsets/CM2Shared.hpp"
#include "wxl/offsets/CRibbonEmitter.hpp"
#include "wxl/offsets/TSFixedArray.hpp"
#include "wxl/offsets/TSGrowableArray.hpp"
#include "wxl/offsets/World.hpp"
#include "wxl/offsets/free/G.hpp"
#include "wxl/offsets/free/H.hpp"
#include "wxl/offsets/free/O.hpp"
#include "wxl/offsets/free/S.hpp"

namespace wxl_modern_m2::native::detail::scene_animate
{
    using namespace wxl_modern_m2::client;

    namespace stock
    {
        inline const auto TSFixedArray_M2Element_ReallocData = reinterpret_cast<void(__fastcall*)(TSFixedArray_M2Element*, void*, uint32_t)>(::wxl::offsets::TSFixedArray_M2Element::ReallocData);
        inline const auto TSFixedArray_unsigned_int_ReallocData = reinterpret_cast<void(__fastcall*)(TSFixedArray_unsignedint*, void*, uint32_t)>(::wxl::offsets::TSFixedArray_unsigned_int::ReallocData);
        inline const auto TSGrowableArray_unsigned_int_CalcChunkSize = reinterpret_cast<uint32_t(__fastcall*)(TSGrowableArray_unsignedint*, void*, uint32_t)>(::wxl::offsets::TSGrowableArray_CGxVertexPCT0T1::CalcChunkSize);
        inline const auto C44Matrix_op_set = reinterpret_cast<C44Matrix &(__fastcall*)(C44Matrix*, void*, const C44Matrix &)>(::wxl::offsets::C44Matrix::operator_assign);
        inline const auto C44Matrix_Translate = reinterpret_cast<void(__fastcall*)(C44Matrix*, void*, const C3Vector &)>(::wxl::offsets::C44Matrix::Translate);
        inline const auto C44Matrix_Inverse = reinterpret_cast<C44Matrix*(__fastcall*)(C44Matrix*, void*, C44Matrix*, float)>(::wxl::offsets::C44Matrix::Inverse);
        inline const auto C44Matrix_Determinant = reinterpret_cast<float(__fastcall*)(C44Matrix*, void*)>(::wxl::offsets::C44Matrix::Determinant);
        inline const auto CM2Cache_BeginThread = reinterpret_cast<void(__fastcall*)(CM2Cache*, void*, void*, void *)>(::wxl::offsets::CM2Cache::BeginThread);
        inline const auto CM2Model_AnimateMTSimple = reinterpret_cast<void(__fastcall*)(CM2Model*, void*, const C44Matrix *, const C3Vector &, const C3Vector &, float, float)>(::wxl::offsets::CM2Model::AnimateMTSimple);
        inline const auto CM2Model_AnimateMT = reinterpret_cast<void(__fastcall*)(CM2Model*, void*, const C44Matrix *, const C3Vector &, const C3Vector &, float, float)>(::wxl::offsets::CM2Model::AnimateMT);
        inline const auto CM2Cache_WaitThread = reinterpret_cast<void(__fastcall*)(CM2Cache*, void*)>(::wxl::offsets::CM2Cache::WaitThread);
        inline const auto CM2Model_AnimateST = reinterpret_cast<void(__fastcall*)(CM2Model*, void*)>(::wxl::offsets::CM2Model::AnimateST);
        inline const auto CM2Model_SetupLighting = reinterpret_cast<void(__fastcall*)(CM2Model*, void*)>(::wxl::offsets::CM2Model::SetupLighting);
        inline const auto CM2Model_IsDrawable = reinterpret_cast<int32_t(__fastcall*)(CM2Model*, void*, int32_t, int32_t)>(::wxl::offsets::CM2Model::IsDrawable);
        inline const auto op_mul_004C21B0 = reinterpret_cast<C3Vector*(__cdecl*)(C3Vector*, const C3Vector &, const C44Matrix &)>(::wxl::offsets::operator_mul_4C21B0);
        inline const auto CM2Model_IsBatchDoodadCompatible = reinterpret_cast<int32_t(__fastcall*)(CM2Model*, void*, M2Batch *)>(::wxl::offsets::CM2Model::IsBatchDoodadCompatible);
        inline const auto CM2Scene_ComputeElementShaders = reinterpret_cast<void(__stdcall*)(M2Element *)>(::wxl::offsets::CM2Scene::ComputeElementShaders);
        inline const auto TSGrowableArray_unsigned_int_New = reinterpret_cast<unsigned int *(__fastcall*)(TSGrowableArray_unsignedint*, void*, const unsigned int &)>(::wxl::offsets::TSGrowableArray_unsigned_int::New);
        inline const auto CRibbonEmitter_IsDead = reinterpret_cast<int32_t(__fastcall*)(CRibbonEmitter*, void*)>(::wxl::offsets::CRibbonEmitter::IsDead);
        inline const auto CM2Scene_AddParticleElement = reinterpret_cast<M2Element *(__fastcall*)(CM2Scene*, void*, CParticleEmitter2 *, CM2Model *, float, float, int32_t, uint32_t &, uint32_t &)>(::wxl::offsets::CM2Scene::AddParticleElement);
        inline const auto HashDoodadElement = reinterpret_cast<uint32_t(__stdcall*)(const M2Element *)>(::wxl::offsets::HashDoodadElement);
        inline const auto CM2Scene_SortDoodad = reinterpret_cast<int32_t(__cdecl*)(uint32_t, uint32_t, const void *)>(::wxl::offsets::CM2Scene::SortDoodad);
        inline const auto M2HeapSort = reinterpret_cast<void(__cdecl*)(void*, uint32_t *, uint32_t, const void *)>(::wxl::offsets::CM2Shared::CancelAllDeferredSequences::M2HeapSort);
        inline const auto CM2Scene_SortAdditiveParticleElements = reinterpret_cast<void(__fastcall*)(CM2Scene*, void*, uint32_t)>(::wxl::offsets::CM2Scene::SortAdditiveParticleElements);
        inline const auto CM2Scene_AnimateThread = reinterpret_cast<void*>(::wxl::offsets::CM2Scene::AnimateThread);
        inline const auto CM2Scene_SortDoodadProxy = reinterpret_cast<void*>(::wxl::offsets::CM2Scene::SortDoodadProxy);
        inline const auto CM2Scene_SortOpaque = reinterpret_cast<void*>(::wxl::offsets::CM2Scene::SortOpaque);
        inline const auto CM2Scene_SortTransparent = reinterpret_cast<void*>(::wxl::offsets::CM2Scene::SortTransparent);
        inline auto& CM2Scene_s_optFlags = *reinterpret_cast<uint32_t*>(::wxl::offsets::CM2Scene::s_optFlags);
        inline auto& g_theGxDevicePtr = *reinterpret_cast<CGxDevice **>(::wxl::offsets::g_theGxDevicePtr);
        // An array through a pointer: MSVC binds a reference to an array at a fixed address wrongly. Its size is then
        // not sizeof's: the pointer's own gave one slot, every combinable batch its own key and no instanced run at all
        // (the log then read "0.0 instanced runs a frame", "doodad groups a frame 0.0").
        inline uint32_t* const s_doodadHash = reinterpret_cast<uint32_t*>(::wxl::offsets::s_doodadHash);
        inline constexpr uint32_t kDoodadHashSlots = 251;   // static uint32_t s_doodadHash[251], Wow.exe 0x00D40DA0
    }

        // C3Vector::C3Vector, inlined in Wow.exe: a function of its own here.
        inline void __cdecl C3Vector_ctor(C3Vector* self, float x, float y, float z)
        {
            self->x = x;
            self->y = y;
            self->z = z;
        }

        // M2Array<M2Batch>::Data, inlined in Wow.exe: a function of its own here.
        inline M2Batch * __cdecl M2Array_M2Batch_Data(M2Array_M2Batch* self)
        {
            using T [[maybe_unused]] = M2Batch;
            return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
        }

        // M2Array<M2Batch>::operator[], inlined in Wow.exe: a function of its own here.
        inline M2Batch & __cdecl M2Array_M2Batch_operator(M2Array_M2Batch* self, uint32_t index)
        {
            using T [[maybe_unused]] = M2Batch;
            return M2Array_M2Batch_Data(const_cast<M2Array_M2Batch*>(self))[index];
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

        // TSGrowableArray<M2Element>::CalcChunkSize, inlined in Wow.exe: a function of its own here.
        inline uint32_t __cdecl TSGrowableArray_M2Element_CalcChunkSize(TSGrowableArray_M2Element* self, uint32_t count)
        {
            using T [[maybe_unused]] = M2Element;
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

        // TSGrowableArray<M2Element>::New, inlined in Wow.exe: a function of its own here.
        inline M2Element * __cdecl TSGrowableArray_M2Element_New(TSGrowableArray_M2Element* self)
        {
            using T [[maybe_unused]] = M2Element;
            uint32_t newcount = self->m_count + 1;

            if (newcount > self->m_alloc) {
                uint32_t chunk = self->m_chunk ? self->m_chunk : TSGrowableArray_M2Element_CalcChunkSize(self, newcount);

                if (newcount % chunk) {
                    newcount += chunk - newcount % chunk;
                }

                stock::TSFixedArray_M2Element_ReallocData(self, nullptr, newcount);
            }

            T* element = &self->m_data[self->m_count++];

            return new (element) T;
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

        // TSGrowableArray<unsigned int>::New, inlined in Wow.exe: a function of its own here.
        inline unsigned int * __cdecl TSGrowableArray_unsigned_int_New(TSGrowableArray_unsignedint* self, const unsigned int & source)
        {
            using T [[maybe_unused]] = unsigned int;
            uint32_t newcount = self->m_count + 1;

            if (newcount > self->m_alloc) {
                uint32_t chunk = self->m_chunk ? self->m_chunk : TSGrowableArray_unsigned_int_CalcChunkSize(self, newcount);

                if (newcount % chunk) {
                    newcount += chunk - newcount % chunk;
                }

                stock::TSFixedArray_unsigned_int_ReallocData(self, nullptr, newcount);
            }

            T* element = &self->m_data[self->m_count++];

            return new (element) T(source);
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

        // TSGrowableArray<unsigned int>::SetCount, inlined in Wow.exe: a function of its own here.
        inline void __cdecl TSGrowableArray_unsigned_int_SetCount(TSGrowableArray_unsignedint* self, uint32_t count)
        {
            using T [[maybe_unused]] = unsigned int;
            if (count > self->m_count) {
                if (count > self->m_alloc) {
                    uint32_t chunk = self->m_chunk ? self->m_chunk : stock::TSGrowableArray_unsigned_int_CalcChunkSize(self, nullptr, count);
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
    /// The drawable models of the draw list, taken in turn: each one's batches become the scene's elements.
    /// False when the element arrays could not grow.
    int32_t BuildElements(CM2Scene* self, uint32_t& elementIndex, uint32_t& listedModels);

    /// The particle models of the particle list: each emitter (and its children) becomes an element.
    void BuildParticles(CM2Scene* self, uint32_t& elementIndex, uint32_t& additiveCount);

    /// The doodad runs (instanced draws), then the passes' sorts, and the frame's statistics.
    void SortElements(CM2Scene* self, uint32_t additiveCount, uint32_t listedModels);
}
