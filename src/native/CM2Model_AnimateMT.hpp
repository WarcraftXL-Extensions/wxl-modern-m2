// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Model::AnimateMT: the bindings and helpers its pieces (CM2Model_AnimateMT.cpp, CM2Model_AnimateMTBones.cpp,
// CM2Model_AnimateMTTracks.cpp) share, and the two parts the entry point calls.

#pragma once

#include "client/Types.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/C3Vector.hpp"
#include "wxl/offsets/C44Matrix.hpp"
#include "wxl/offsets/CM2Model.hpp"
#include "wxl/offsets/free/M.hpp"
#include "wxl/offsets/free/O.hpp"

namespace wxl_modern_m2::native::detail::model_animate
{
    using namespace wxl_modern_m2::client;

    namespace stock
    {
        inline const auto op_mul_004C1F00 = reinterpret_cast<C44Matrix*(__cdecl*)(C44Matrix*, const C44Matrix &, const C44Matrix &)>(::wxl::offsets::operator_mul_4C1F00);
        inline const auto C44Matrix_op_set = reinterpret_cast<C44Matrix &(__fastcall*)(C44Matrix*, void*, const C44Matrix &)>(::wxl::offsets::C44Matrix::operator_assign);
        inline const auto op_mul_004C21B0 = reinterpret_cast<C3Vector*(__cdecl*)(C3Vector*, const C3Vector &, const C44Matrix &)>(::wxl::offsets::operator_mul_4C21B0);
        inline const auto C3Vector_NormalizeSafe = reinterpret_cast<void(__fastcall*)(C3Vector*, void*)>(::wxl::offsets::C3Vector::NormalizeSafe);
        inline const auto M2AnimateTrack_00828680 = reinterpret_cast<void(__cdecl*)(CM2Model *, M2ModelBone *, const M2Track_M2CompQuat &, M2ModelTrack_C4Quaternion &, const C4Quaternion &)>(::wxl::offsets::M2AnimateTrack_M2CompQuat_C4Quaternion);
        inline const auto C44Matrix_ctor = reinterpret_cast<void(__fastcall*)(C44Matrix*, void*, const C4Quaternion &)>(::wxl::offsets::C44Matrix::ctor_4C1DE0);
        inline const auto M2AnimateTrack_0082B0A0 = reinterpret_cast<void(__cdecl*)(CM2Model *, M2ModelBone *, const M2Track_C3Vector &, M2ModelTrack_C3Vector &, const C3Vector &)>(::wxl::offsets::M2AnimateTrack_C3Vector_C3Vector);
        inline const auto C44Matrix_Scale = reinterpret_cast<void(__fastcall*)(C44Matrix*, void*, const C3Vector &)>(::wxl::offsets::C44Matrix::Scale);
        inline const auto C44Matrix_op_mul_set = reinterpret_cast<C44Matrix &(__fastcall*)(C44Matrix*, void*, const C44Matrix &)>(::wxl::offsets::C44Matrix::operator_mul_assign);
        inline const auto C44Matrix_Translate = reinterpret_cast<void(__fastcall*)(C44Matrix*, void*, const C3Vector &)>(::wxl::offsets::C44Matrix::Translate);
        inline const auto M2AnimateTrack_0082AF40 = reinterpret_cast<void(__cdecl*)(CM2Model *, M2ModelBone *, const M2Track_fixed16 &, M2ModelTrack_float &, const float &)>(::wxl::offsets::M2AnimateTrack_fixed16_float);
        inline const auto CM2Model_AnimateTextureTransformsMT = reinterpret_cast<void(__fastcall*)(CM2Model*, void*)>(::wxl::offsets::CM2Model::AnimateTextureTransformsMT);
        inline const auto M2AnimateTrack_0082B270 = reinterpret_cast<void(__cdecl*)(CM2Model *, M2ModelBone *, const M2Track_unsignedchar &, M2ModelTrack_unsignedchar &, const uint8_t &)>(::wxl::offsets::M2AnimateTrack_uint8_t_uint8_t);
        inline const auto M2AnimateTrack_0082B340 = reinterpret_cast<void(__cdecl*)(CM2Model *, M2ModelBone *, const M2Track_float &, M2ModelTrack_float &, const float &)>(::wxl::offsets::M2AnimateTrack_float_float);
        inline const auto M2AnimateSplineTrack_0082B460 = reinterpret_cast<void(__cdecl*)(CM2Model *, M2ModelBone *, const M2Track_M2SplineKey_C3Vector &, M2ModelTrack_C3Vector &, const C3Vector &)>(::wxl::offsets::M2AnimateSplineTrack_M2SplineKey_C3Vector_C3Vector);
        inline const auto M2AnimateSplineTrack_0082B8A0 = reinterpret_cast<void(__cdecl*)(CM2Model *, M2ModelBone *, const M2Track_M2SplineKey_float &, M2ModelTrack_float &, const float &)>(::wxl::offsets::M2AnimateSplineTrack_M2SplineKey_float_float);
        inline const auto M2AnimateTrack_0082BB50 = reinterpret_cast<void(__cdecl*)(CM2Model *, M2ModelBone *, const M2Track_unsignedshort &, M2ModelTrack_unsignedshort &, const uint16_t &)>(::wxl::offsets::M2AnimateTrack_uint16_t_uint16_t);
        inline const auto CM2Model_AnimateParticlesMT = reinterpret_cast<void(__fastcall*)(CM2Model*, void*)>(::wxl::offsets::CM2Model::AnimateParticlesMT);
        inline const auto CM2Model_AnimateAttachmentsMT = reinterpret_cast<void(__fastcall*)(CM2Model*, void*)>(::wxl::offsets::CM2Model::AnimateAttachmentsMT);
    }

        // C3Vector::C3Vector, inlined in Wow.exe: a function of its own here.
        inline void __cdecl C3Vector_ctor(C3Vector* self)
        {
            self->x = 0.0f;
            self->y = 0.0f;
            self->z = 0.0f;
        }

        // C3Vector::C3Vector, inlined in Wow.exe: a function of its own here.
        inline void __cdecl C3Vector_ctor(C3Vector* self, float x, float y, float z)
        {
            self->x = x;
            self->y = y;
            self->z = z;
        }

        // M2Array<M2Loop>::Data, inlined in Wow.exe: a function of its own here.
        inline M2Loop * __cdecl M2Array_M2Loop_Data(M2Array_M2Loop* self)
        {
            using T [[maybe_unused]] = M2Loop;
            return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
        }

        // M2Array<M2Loop>::operator[], inlined in Wow.exe: a function of its own here.
        inline M2Loop & __cdecl M2Array_M2Loop_operator(M2Array_M2Loop* self, uint32_t index)
        {
            using T [[maybe_unused]] = M2Loop;
            return M2Array_M2Loop_Data(const_cast<M2Array_M2Loop*>(self))[index];
        }

        // C44Matrix::operator=, inlined in Wow.exe: a function of its own here.
        inline C44Matrix & __cdecl C44Matrix_op_set(C44Matrix* self, const C44Matrix & m)
        {
            self->a0 = m.a0;
            self->a1 = m.a1;
            self->a2 = m.a2;
            self->a3 = m.a3;
            self->b0 = m.b0;
            self->b1 = m.b1;
            self->b2 = m.b2;
            self->b3 = m.b3;
            self->c0 = m.c0;
            self->c1 = m.c1;
            self->c2 = m.c2;
            self->c3 = m.c3;
            self->d0 = m.d0;
            self->d1 = m.d1;
            self->d2 = m.d2;
            self->d3 = m.d3;
            return *self;
        }

        // C44Matrix::C44Matrix, inlined in Wow.exe: a function of its own here.
        inline void __cdecl C44Matrix_ctor(C44Matrix* self)
        {
            self->a0 = 1.0f;
            self->a1 = 0.0f;
            self->a2 = 0.0f;
            self->a3 = 0.0f;
            self->b0 = 0.0f;
            self->b2 = 0.0f;
            self->b3 = 0.0f;
            self->c0 = 0.0f;
            self->c1 = 0.0f;
            self->c3 = 0.0f;
            self->d0 = 0.0f;
            self->d1 = 0.0f;
            self->d2 = 0.0f;
            self->b1 = 1.0f;
            self->c2 = 1.0f;
            self->d3 = 1.0f;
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

        // M2Array<M2Array<unsigned int>>::Data, inlined in Wow.exe: a function of its own here.
        inline M2Array_unsignedint * __cdecl M2Array_M2Array_Data(M2Array_M2Array_unsignedint* self)
        {
            using T [[maybe_unused]] = M2Array_unsignedint;
            return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
        }

        // M2Array<M2Array<unsigned int>>::operator[], inlined in Wow.exe: a function of its own here.
        inline M2Array_unsignedint & __cdecl M2Array_M2Array_operator(M2Array_M2Array_unsignedint* self, uint32_t index)
        {
            using T [[maybe_unused]] = M2Array_unsignedint;
            return M2Array_M2Array_Data(const_cast<M2Array_M2Array_unsignedint*>(self))[index];
        }

        // M2Array<M2Color>::Data, inlined in Wow.exe: a function of its own here.
        inline M2Color * __cdecl M2Array_M2Color_Data(M2Array_M2Color* self)
        {
            using T [[maybe_unused]] = M2Color;
            return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
        }

        // M2Array<M2Color>::operator[], inlined in Wow.exe: a function of its own here.
        inline M2Color & __cdecl M2Array_M2Color_operator(M2Array_M2Color* self, uint32_t index)
        {
            using T [[maybe_unused]] = M2Color;
            return M2Array_M2Color_Data(const_cast<M2Array_M2Color*>(self))[index];
        }

        // M2Array<M2TextureWeight>::Data, inlined in Wow.exe: a function of its own here.
        inline M2TextureWeight * __cdecl M2Array_M2TextureWeight_Data(M2Array_M2TextureWeight* self)
        {
            using T [[maybe_unused]] = M2TextureWeight;
            return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
        }

        // M2Array<M2TextureWeight>::operator[], inlined in Wow.exe: a function of its own here.
        inline M2TextureWeight & __cdecl M2Array_M2TextureWeight_operator(M2Array_M2TextureWeight* self, uint32_t index)
        {
            using T [[maybe_unused]] = M2TextureWeight;
            return M2Array_M2TextureWeight_Data(const_cast<M2Array_M2TextureWeight*>(self))[index];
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
    /// The bones: each one's sequence times and blend factor, then its matrix (parent, tracks, billboards).
    /// `proceduralProducts` counts the procedural transforms applied; `physicsBones` collects the flag 0x400 of the bones.
    void AnimateBones(CM2Model* self, M2Data* data, uint32_t delta, uint32_t& proceduralProducts, uint32_t& physicsBones);

    /// The tracks of the colours, texture weights, texture transforms, lights, cameras and ribbons.
    void AnimateTracks(CM2Model* self, M2Data* data);
}
