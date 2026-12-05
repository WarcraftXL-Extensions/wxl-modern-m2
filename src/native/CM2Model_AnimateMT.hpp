// SPDX-License-Identifier: GPL-3.0-or-later
// What the three units of CM2Model_AnimateMT share: the client functions they call, with the conventions Wow.exe gives
// them, the records read by index at their client stride, and the two passes the entry runs once a frame (the bones,
// then the tracks). Nothing here holds state: every call works on the model it is given and on its own stack.

#pragma once

#include "client/Types.hpp"

#include "wxl/offsets/C3Vector.hpp"
#include "wxl/offsets/C44Matrix.hpp"
#include "wxl/offsets/CM2Model.hpp"
#include "wxl/offsets/free/M.hpp"
#include "wxl/offsets/free/O.hpp"

#include <cstdint>

namespace wxl_modern_m2::native::detail::model_animate
{
    using client::C3Vector;
    using client::C44Matrix;
    using client::C4Quaternion;
    using client::CM2Model;
    using client::M2Data;
    using client::M2ModelBone;

    // ---- records, read by index at the strides of client/Types.hpp ----

    static_assert(sizeof(client::M2CompBone) == 0x58 && sizeof(client::M2Sequence) == 0x40 && sizeof(client::M2Loop) == 4 &&
                      sizeof(client::M2Color) == 0x28 && sizeof(client::M2TextureWeight) == 0x14 && sizeof(client::M2Light) == 0x9C &&
                      sizeof(client::M2Camera) == 0x64 && sizeof(client::M2Ribbon) == 0xB0,
                  "the records' strides are the client's");

    /// Record `i` of a parsed array (its offset already an address); the index is not checked.
    template <class Record, class Array>
    Record& RecordAt(const Array& array, uint32_t i)
    {
        return reinterpret_cast<Record*>(static_cast<uintptr_t>(array.m_offset))[i];
    }

    /// The address of instance bone `index` of a model, formed only (neither the index nor the array is checked).
    inline M2ModelBone* BoneAt(const CM2Model* model, uint32_t index)
    {
        return reinterpret_cast<M2ModelBone*>(reinterpret_cast<uintptr_t>(model->m_bones) + sizeof(M2ModelBone) * index);
    }

    /// Whether a record's track is evaluated this frame: more than one sequence, or one whose first array of times
    /// holds more keys than the model's first-pass mark (m_uint90) counts.
    inline bool Evaluated(const client::M2TrackBase& track, uint32_t pass)
    {
        const uint32_t sequences = track.m_sequenceTimes.m_count;
        if (sequences != 1)
            return sequences > 1;
        return RecordAt<const client::M2Array_unsignedint>(track.m_sequenceTimes, 0).m_count > pass;
    }

    // ---- the client's functions ----

    /// The track evaluations (cdecl, the caller pops): the model, the bone whose time and blend they read, the record's
    /// track, the state they write (current key, secondary key, current value) and the default value, by address.
    template <class Track, class State, class Value>
    using TrackFn = void(__cdecl*)(CM2Model*, M2ModelBone*, const Track*, State*, const Value*);

    template <class Track, class State, class Value>
    void EvaluateTrack(uintptr_t at, CM2Model* model, M2ModelBone* bone, const Track& track, State& state, Value fallback)
    {
        // The default value is a fresh temporary of this call, passed by address.
        reinterpret_cast<TrackFn<Track, State, Value>>(at)(model, bone, &track, &state, &fallback);
    }

    /// result = left x right (cdecl; row vectors, left applied first).
    inline void Multiply(C44Matrix& result, const C44Matrix& left, const C44Matrix& right)
    {
        using Fn = C44Matrix*(__cdecl*)(C44Matrix*, const C44Matrix*, const C44Matrix*);
        reinterpret_cast<Fn>(::wxl::offsets::operator_mul_4C1F00)(&result, &left, &right);
    }

    /// The point p transformed by m, its translation included (cdecl).
    inline C3Vector Transform(const C3Vector& p, const C44Matrix& m)
    {
        using Fn = C3Vector*(__cdecl*)(C3Vector*, const C3Vector*, const C44Matrix*);
        C3Vector out{};
        reinterpret_cast<Fn>(::wxl::offsets::operator_mul_4C21B0)(&out, &p, &m);
        return out;
    }

    /// m = the rotation matrix of q, its translation null (thiscall).
    inline void FromQuaternion(C44Matrix& m, const C4Quaternion& q)
    {
        using Fn = C44Matrix*(__fastcall*)(C44Matrix*, void*, const C4Quaternion*);
        reinterpret_cast<Fn>(::wxl::offsets::C44Matrix::ctor_4C1DE0)(&m, nullptr, &q);
    }

    /// Axes a, b and c of m multiplied by v's x, y and z (thiscall).
    inline void Scale(C44Matrix& m, const C3Vector& v)
    {
        using Fn = C44Matrix*(__fastcall*)(C44Matrix*, void*, const C3Vector*);
        reinterpret_cast<Fn>(::wxl::offsets::C44Matrix::Scale)(&m, nullptr, &v);
    }

    /// m's translation moved by v along its axes (thiscall).
    inline void Translate(C44Matrix& m, const C3Vector& v)
    {
        using Fn = C44Matrix*(__fastcall*)(C44Matrix*, void*, const C3Vector*);
        reinterpret_cast<Fn>(::wxl::offsets::C44Matrix::Translate)(&m, nullptr, &v);
    }

    /// m = m x right (thiscall).
    inline void MultiplyBy(C44Matrix& m, const C44Matrix& right)
    {
        using Fn = C44Matrix*(__fastcall*)(C44Matrix*, void*, const C44Matrix*);
        reinterpret_cast<Fn>(::wxl::offsets::C44Matrix::operator_mul_assign)(&m, nullptr, &right);
    }

    /// v made unit length, left as it is when its squared length is not above the client's threshold (thiscall).
    inline void NormalizeSafe(C3Vector& v)
    {
        using Fn = void(__fastcall*)(C3Vector*, void*);
        reinterpret_cast<Fn>(::wxl::offsets::C3Vector::NormalizeSafe)(&v, nullptr);
    }

    /// One of the model's own per-frame steps that take no argument (thiscall): its texture transforms, its
    /// particles, its attached models.
    inline void ModelStep(uintptr_t at, CM2Model* model)
    {
        using Fn = void(__fastcall*)(CM2Model*, void*);
        reinterpret_cast<Fn>(at)(model, nullptr);
    }

    // ---- the two passes ----

    /// What the bone pass hands back to the entry.
    struct BonePass
    {
        uint32_t products = 0;    ///< bones whose procedural transform was applied
        bool physicsBone = false; ///< some bone record carries flag 0x400
    };

    /// Every bone of the model, in index order: its sequences' times, its blend factor, then its matrix and its
    /// billboard (CM2Model_AnimateMTBones.cpp); the provider of bone poses, when there is one, asked once before
    /// (native/BonePoses.hpp). `freeze`: the time the model was frozen since its last animation.
    BonePass AnimateBones(CM2Model* model, M2Data* data, uint32_t freeze);

    /// The colour, texture weight, texture transform, light, camera and ribbon tracks of the model, its bones
    /// animated (CM2Model_AnimateMTTracks.cpp).
    void AnimateTracks(CM2Model* model, M2Data* data);
}
