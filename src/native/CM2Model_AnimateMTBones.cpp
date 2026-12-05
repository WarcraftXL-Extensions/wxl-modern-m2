// SPDX-License-Identifier: GPL-3.0-or-later
// The bone pass of CM2Model_AnimateMT: every bone of a model, in index order, each one whole before the next (a bone
// reads the state its earlier bones wrote this frame, and its later ones' of the frame before).
//
// - Its primary and secondary sequences' current times: the model's clock scaled by the sequence's speed (truncated
//   toward zero) from its start, wrapped by its duration, or held at its end once a bounded
//   sequence is over; a bone without a sequence takes its parent's (or bone 0's).
// - Its blend factor: a smooth step of the blend time left, up to its maximum weight.
// - Its matrix: its local transform (rotation, scale, procedural transform and translation about its pivot) times its
//   parent's matrix, which may lose the parent's translation, scale or rotation (the model-view matrix's taken instead),
//   then turned to face the view for the billboard bones.
//
// It also counts the procedural transforms applied and tells whether a bone record carries the physics flag 0x400.
// A bone another extension poses (wxl.m2.bone-pose, native/BonePoses.hpp) is built as an animated bone, its local
// transform the pose's (or the tracks' then the pose's); the provider is asked once a model, before the walk.
// Values written from two operations or more are computed in double and rounded once to single.

#include "native/CM2Model_AnimateMT.hpp"
#include "native/BonePoses.hpp"

#include <cmath>
#include <cstdint>
#include <cstring>

#if defined(__clang__)
#pragma STDC FP_CONTRACT OFF
#endif

namespace wxl_modern_m2::native::detail::model_animate
{
    namespace
    {
        using namespace client;
        namespace off = ::wxl::offsets;

        constexpr uint16_t kNone = 0xFFFF;

        // Bone flags (the record's and the state's together).
        constexpr uint32_t kNoParentTranslation = 0x1;
        constexpr uint32_t kParentParts = 0x7;      ///< 0x1 translation, 0x2 scale, 0x4 rotation of the parent dropped
        constexpr uint32_t kParentAxes = 0x6;
        constexpr uint32_t kNoParentScale = 0x2;
        constexpr uint32_t kNoParentRotation = 0x4;
        constexpr uint32_t kBillboards = 0x78;
        constexpr uint32_t kSpherical = 0x8;
        constexpr uint32_t kAboutX = 0x10;
        constexpr uint32_t kAboutY = 0x20;
        constexpr uint32_t kAboutZ = 0x40;
        constexpr uint32_t kProcedural = 0x80;
        constexpr uint32_t kTransformed = 0x200;
        constexpr uint32_t kPhysics = 0x400;        ///< read on the records only
        // M2Sequence::m_flags: a sequence that stops at its end (primary, secondary).
        constexpr uint32_t kBoundedPrimary = 0x1;
        constexpr uint32_t kBoundedSecondary = 0x80;
        // The squared axis length below which a parent axis keeps its own length (0x3727C5AC).
        constexpr float kAxisFloor = 1e-5f;

        // ---- times ----

        /// e x v truncated toward zero on 64 bits (the client converts with its rounding set to chop), its 32 low
        /// bits; 0 for a product that is not a number or lies outside the 64 bits (the low bits of the integer
        /// indefinite).
        uint32_t ScaledTime(int32_t e, float v)
        {
            const double p = static_cast<double>(e) * static_cast<double>(v);
            if (!(p >= -0x1p63 && p < 0x1p63))
                return 0;
            return static_cast<uint32_t>(static_cast<uint64_t>(static_cast<int64_t>(std::trunc(p))));
        }

        /// An active sequence's current time (and its index as the one animated). `bounded`: the sequence flag that
        /// stops it at its end.
        void SequenceTime(M2ModelBoneSeq& s, const M2Data* data, uint32_t bounded, uint32_t now, uint32_t freeze, bool frozen)
        {
            if (frozen)
            {
                s.m_startTime += freeze;
                s.m_endTime += freeze;
            }
            const M2Sequence& sequence = RecordAt<const M2Sequence>(data->m_sequences, s.m_sequenceIndex);
            const bool stops = (sequence.m_flags & bounded) != 0;
            uint32_t time;
            if (stops && static_cast<int32_t>(s.m_endTime - now) <= 0)
            {
                // Over: held at its end, within [0, duration].
                const uint32_t v = ScaledTime(static_cast<int32_t>(s.m_endTime - s.m_startTime), s.m_speed) + s.m_startOffset;
                time = static_cast<int32_t>(v) < 0 ? 0u : (v > sequence.m_duration ? sequence.m_duration : v);
            }
            else
            {
                // A bounded sequence not started yet stays at its start.
                const uint32_t at = stops && static_cast<int32_t>(s.m_startTime - now) > 0 ? s.m_startTime : now;
                time = sequence.m_duration
                           ? (ScaledTime(static_cast<int32_t>(at - s.m_startTime), s.m_speed) + s.m_startOffset) % sequence.m_duration
                           : 0u;
            }
            s.m_currentTime = time;
            s.m_animIndex = s.m_sequenceIndex;
        }

        /// Bone i's two sequences. `parent`: its parent's state, null when its parent index is out of the array.
        void Sequences(CM2Model* model, const M2Data* data, uint32_t i, M2ModelBone& bone, const M2ModelBone* parent, uint32_t now,
                       uint32_t freeze)
        {
            const bool frozen = model->m_lastAnimTime != 0;
            const M2ModelBone& first = model->m_bones[0];

            M2ModelBoneSeq& primary = bone.m_sequence;
            if (primary.m_sequenceIndex != kNone)
            {
                SequenceTime(primary, data, kBoundedPrimary, now, freeze, frozen);
                primary.m_sourceBoneIndex = static_cast<uint16_t>(i);
            }
            else if (parent || i)
            {
                const M2ModelBoneSeq& from = parent ? parent->m_sequence : first.m_sequence;
                primary.m_currentTime = from.m_currentTime;
                primary.m_animIndex = from.m_animIndex;
                primary.m_sourceBoneIndex = from.m_sourceBoneIndex;
            }

            M2ModelBoneSeq& secondary = bone.m_secondarySequence;
            if (secondary.m_sequenceIndex != kNone)
            {
                SequenceTime(secondary, data, kBoundedSecondary, now, freeze, frozen);
                if (static_cast<int32_t>(now - bone.m_blendEndTime) >= 0)
                    secondary.m_sequenceIndex = kNone; // the blend is over: its time stays
            }
            else
            {
                const M2ModelBoneSeq& from = parent ? parent->m_secondarySequence : i ? first.m_secondarySequence : bone.m_sequence;
                secondary.m_currentTime = from.m_currentTime;
                secondary.m_animIndex = from.m_animIndex;
            }
        }

        /// Bone i's blend factor, its sequences done.
        float BlendFactor(const CM2Model* model, uint32_t i, const M2ModelBone& bone, const M2ModelBone* parent, uint32_t now)
        {
            const M2ModelBoneSeq& primary = bone.m_sequence;
            const M2ModelBoneSeq& secondary = bone.m_secondarySequence;
            if (primary.m_sequenceIndex == kNone && secondary.m_sequenceIndex == kNone)
                return parent ? parent->m_blendFactor : i ? model->m_bones[0].m_blendFactor : 0.0f;
            const int32_t left = static_cast<int32_t>(bone.m_blendEndTime - now);
            if (left <= 0 || (primary.m_currentTime == secondary.m_currentTime && primary.m_animIndex == secondary.m_animIndex))
                return 0.0f;
            const double t = static_cast<double>(left) * static_cast<double>(bone.m_invBlendDuration);
            const double w = bone.m_blendWeightMax;
            // Before the blend: w x 0 (-0 for a negative weight, NaN for an infinite one); past its end: w; within it,
            // and for a t that is not a number (which the client sends down the curve): (3 - 2t) t t w.
            double factor;
            if (t < 0.0)
                factor = w * 0.0;
            else if (t > 1.0)
                factor = w;
            else
                factor = (3.0 - (t + t)) * t * t * w;
            return static_cast<float>(factor);
        }

        // ---- matrices ----

        /// The fields of a matrix's axes a, b and c.
        struct AxisFields
        {
            float C44Matrix::*x;
            float C44Matrix::*y;
            float C44Matrix::*z;
        };
        constexpr AxisFields kAxes[3] = {
            {&C44Matrix::a0, &C44Matrix::a1, &C44Matrix::a2},
            {&C44Matrix::b0, &C44Matrix::b1, &C44Matrix::b2},
            {&C44Matrix::c0, &C44Matrix::c1, &C44Matrix::c2},
        };

        C3Vector AxisOf(const C44Matrix& m, int k) { return {m.*kAxes[k].x, m.*kAxes[k].y, m.*kAxes[k].z}; }
        void SetAxis(C44Matrix& m, int k, const C3Vector& v)
        {
            m.*kAxes[k].x = v.x;
            m.*kAxes[k].y = v.y;
            m.*kAxes[k].z = v.z;
        }

        /// (first^2 + second^2) + third^2, in double.
        double Squares(float first, float second, float third)
        {
            const double f = first, s = second, t = third;
            return (f * f + s * s) + t * t;
        }
        /// An axis's squared length in its own order: (x^2 + y^2) + z^2.
        double SquaredLength(const C3Vector& v) { return Squares(v.x, v.y, v.z); }

        /// u x v, each component computed in double and rounded once.
        C3Vector Cross(const C3Vector& u, const C3Vector& v)
        {
            const double ux = u.x, uy = u.y, uz = u.z, vx = v.x, vy = v.y, vz = v.z;
            return {static_cast<float>(uy * vz - uz * vy), static_cast<float>(uz * vx - ux * vz), static_cast<float>(ux * vy - uy * vx)};
        }

        /// Bone matrix `index` of the model, its address formed only (an index past the array reads past it).
        C44Matrix* MatrixAt(const CM2Model* model, uint32_t index)
        {
            return reinterpret_cast<C44Matrix*>(reinterpret_cast<uintptr_t>(model->m_boneMatrices) + sizeof(C44Matrix) * index);
        }

        /// A copy of the parent's matrix without its translation, scale or rotation (`flags`), those of the model-view
        /// matrix `view` taken instead; the bone's pivot kept where the parent placed it unless the translation is dropped.
        void DropParentParts(C44Matrix& c, const C44Matrix& view, const C3Vector& p, uint32_t flags)
        {
            const C3Vector q = Transform(p, c);
            switch (flags & kParentAxes)
            {
            case kNoParentScale: // each axis its direction, the view's length
                for (int k = 0; k < 3; ++k)
                {
                    C3Vector axis = AxisOf(c, k);
                    NormalizeSafe(axis);
                    const double length = std::sqrt(SquaredLength(AxisOf(view, k)));
                    SetAxis(c, k, {static_cast<float>(axis.x * length), static_cast<float>(axis.y * length), static_cast<float>(axis.z * length)});
                }
                break;
            case kNoParentRotation: // each axis the view's direction, its own length
                for (int k = 0; k < 3; ++k)
                {
                    const C3Vector own = AxisOf(c, k), axis = AxisOf(view, k);
                    // The copy's squared length summed as the client sums it: a as (x^2 + z^2) + y^2, b and c as
                    // (z^2 + y^2) + x^2; k kept at full precision up to the products, each rounded once.
                    const double ownSq = k == 0 ? Squares(own.x, own.z, own.y) : Squares(own.z, own.y, own.x);
                    const double viewSq = SquaredLength(axis);
                    const double ratio = !(viewSq > static_cast<double>(kAxisFloor)) ? 1.0 : std::sqrt(ownSq / viewSq);
                    SetAxis(c, k, {static_cast<float>(axis.x * ratio), static_cast<float>(axis.y * ratio), static_cast<float>(axis.z * ratio)});
                }
                break;
            case kParentAxes: // the view's axes
                for (int k = 0; k < 3; ++k)
                    SetAxis(c, k, AxisOf(view, k));
                break;
            default:
                break;
            }
            if (flags & kNoParentTranslation)
            {
                c.d0 = view.d0;
                c.d1 = view.d1;
                c.d2 = view.d2;
                return;
            }
            const double px = p.x, py = p.y, pz = p.z;
            c.d0 = static_cast<float>(q.x - ((c.a0 * px + c.c0 * pz) + c.b0 * py));
            c.d1 = static_cast<float>(q.y - ((c.c1 * pz + c.a1 * px) + c.b1 * py));
            c.d2 = static_cast<float>(q.z - ((c.c2 * pz + c.a2 * px) + c.b2 * py));
        }

        /// The bone's local transform about its pivot from its tracks, or from its pose (`pose`, null when it has none);
        /// `products` counts a procedural transform.
        void LocalMatrix(C44Matrix& local, CM2Model* model, const M2CompBone& record, M2ModelBone& bone, uint32_t flags,
                         const WXL_BonePoseEntry* pose, uint32_t& products)
        {
            if (pose && !(pose->flags & WXL_BONE_POSE_ADDITIVE))
            {
                bonepose::Replace(local, record.m_pivot, *pose); // the tracks are not read
                return;
            }
            const uint32_t pass = model->m_uint90;
            if (!record.m_rotationTrack.m_sequenceTimes.m_count)
            {
                std::memset(&local, 0, sizeof local);
                local.a0 = local.b1 = local.c2 = local.d3 = 1.0f;
            }
            else
            {
                if (Evaluated(record.m_rotationTrack, pass))
                    EvaluateTrack(off::M2AnimateTrack_M2CompQuat_C4Quaternion, model, &bone, record.m_rotationTrack, bone.m_rotation,
                                  C4Quaternion{0.0f, 0.0f, 0.0f, 1.0f});
                FromQuaternion(local, bone.m_rotation.m_currentValue);
            }
            if (record.m_scaleTrack.m_sequenceTimes.m_count)
            {
                if (Evaluated(record.m_scaleTrack, pass))
                    EvaluateTrack(off::M2AnimateTrack_C3Vector_C3Vector, model, &bone, record.m_scaleTrack, bone.m_scale, C3Vector{1.0f, 1.0f, 1.0f});
                Scale(local, bone.m_scale.m_currentValue);
            }
            if ((flags & kProcedural) && bone.m_proceduralTransform)
            {
                MultiplyBy(local, *bone.m_proceduralTransform);
                ++products;
            }
            if (pose)
                bonepose::Rotate(local, *pose);
            const C3Vector& p = record.m_pivot;
            if (record.m_translationTrack.m_sequenceTimes.m_count)
            {
                if (Evaluated(record.m_translationTrack, pass))
                    EvaluateTrack(off::M2AnimateTrack_C3Vector_C3Vector, model, &bone, record.m_translationTrack, bone.m_translation,
                                  C3Vector{0.0f, 0.0f, 0.0f});
                C3Vector t = bone.m_translation.m_currentValue;
                if (pose)
                    t = {t.x + pose->d[0], t.y + pose->d[1], t.z + pose->d[2]};
                local.d0 = static_cast<float>(local.d0 + (static_cast<double>(p.x) + t.x));
                local.d1 = static_cast<float>(local.d1 + (static_cast<double>(p.y) + t.y));
                local.d2 = static_cast<float>(local.d2 + (static_cast<double>(p.z) + t.z));
            }
            else if (pose)
            {
                local.d0 = static_cast<float>(local.d0 + (static_cast<double>(p.x) + pose->d[0]));
                local.d1 = static_cast<float>(local.d1 + (static_cast<double>(p.y) + pose->d[1]));
                local.d2 = static_cast<float>(local.d2 + (static_cast<double>(p.z) + pose->d[2]));
            }
            else
            {
                local.d0 = local.d0 + p.x;
                local.d1 = local.d1 + p.y;
                local.d2 = local.d2 + p.z;
            }
            Translate(local, C3Vector{-p.x, -p.y, -p.z});
        }

        /// A billboard bone's matrix turned in place: its axes chosen by its kind, its lengths and pivot kept.
        void Billboard(C44Matrix& m, const C3Vector& p, uint32_t flags, const C44Matrix* local)
        {
            const C3Vector lengths = {static_cast<float>(std::sqrt(Squares(m.a2, m.a1, m.a0))),
                                      static_cast<float>(std::sqrt(Squares(m.b0, m.b1, m.b2))),
                                      static_cast<float>(std::sqrt(Squares(m.c0, m.c1, m.c2)))};
            const C3Vector q = Transform(p, m);
            switch (flags & kBillboards)
            {
            case kSpherical:
                if (local)
                    for (int k = 0; k < 3; ++k)
                    {
                        const C3Vector own = AxisOf(*local, k);
                        C3Vector axis = {own.y, own.z, -own.x};
                        NormalizeSafe(axis);
                        SetAxis(m, k, axis);
                    }
                else
                {
                    SetAxis(m, 0, {0.0f, 0.0f, -1.0f});
                    SetAxis(m, 1, {1.0f, 0.0f, 0.0f});
                    SetAxis(m, 2, {0.0f, 1.0f, 0.0f});
                }
                break;
            case kAboutX:
            {
                C3Vector a = AxisOf(m, 0);
                NormalizeSafe(a);
                C3Vector b = {a.y, -a.x, 0.0f};
                NormalizeSafe(b);
                SetAxis(m, 0, a);
                SetAxis(m, 1, b);
                SetAxis(m, 2, Cross(b, a));
                break;
            }
            case kAboutY:
            {
                C3Vector b = AxisOf(m, 1);
                NormalizeSafe(b);
                C3Vector a = {-b.y, b.x, 0.0f};
                NormalizeSafe(a);
                SetAxis(m, 0, a);
                SetAxis(m, 1, b);
                SetAxis(m, 2, Cross(b, a));
                break;
            }
            case kAboutZ:
            {
                C3Vector c = AxisOf(m, 2);
                NormalizeSafe(c);
                C3Vector b = {c.y, -c.x, 0.0f};
                NormalizeSafe(b);
                SetAxis(m, 0, Cross(c, b));
                SetAxis(m, 1, b);
                SetAxis(m, 2, c);
                break;
            }
            default: // several kinds at once: the axes kept (scaled again below)
                break;
            }
            Scale(m, lengths);
            const double px = p.x, py = p.y, pz = p.z;
            m.d0 = static_cast<float>(q.x - ((m.b0 * py + m.c0 * pz) + m.a0 * px));
            m.d1 = static_cast<float>(q.y - ((m.a1 * px + m.b1 * py) + m.c1 * pz));
            m.d2 = static_cast<float>(q.z - ((m.a2 * px + m.b2 * py) + m.c2 * pz));
            m.a3 = m.b3 = m.c3 = 0.0f;
            m.d3 = 1.0f;
        }

        /// Bone i's matrix (and billboard) from its parent's; `pose`: its pose, null when it has none; `products` counts a
        /// procedural transform.
        void BoneMatrix(CM2Model* model, uint32_t i, const M2CompBone& record, M2ModelBone& bone, const WXL_BonePoseEntry* pose,
                        uint32_t& products)
        {
            const uint32_t flags = record.m_flags | bone.m_flags;
            const C44Matrix* parent = &model->m_matrixF4;
            C44Matrix dropped;
            if (record.m_parentIndex != kNone)
            {
                parent = MatrixAt(model, record.m_parentIndex);
                if (flags & kParentParts)
                {
                    std::memcpy(&dropped, parent, sizeof dropped);
                    DropParentParts(dropped, model->m_matrixF4, record.m_pivot, flags);
                    parent = &dropped;
                }
            }

            C44Matrix& out = model->m_boneMatrices[i];
            C44Matrix local;
            const bool animated = (flags & (kTransformed | kProcedural)) != 0 || pose;
            if (animated)
            {
                LocalMatrix(local, model, record, bone, flags, pose, products);
                C44Matrix product; // the parent may be this very bone's matrix
                Multiply(product, local, *parent);
                out = product;
            }
            else
                std::memmove(&out, parent, sizeof out);

            if (flags & kBillboards)
                Billboard(out, record.m_pivot, flags, animated ? &local : nullptr);
        }

        /// Every bone, in index order; `poses`: the model's poses this pass, null without a provider.
        BonePass Walk(CM2Model* model, M2Data* data, uint32_t freeze, bonepose::Poses* poses)
        {
            BonePass pass;
            const uint32_t count = data->m_bones.m_count;
            const uint32_t now = model->m_scene->m_time;
            for (uint32_t i = 0; i < count; ++i)
            {
                const M2CompBone& record = RecordAt<const M2CompBone>(data->m_bones, i);
                M2ModelBone& bone = model->m_bones[i];
                const M2ModelBone* parent = record.m_parentIndex < count ? &model->m_bones[record.m_parentIndex] : nullptr;
                pass.physicsBone = pass.physicsBone || (record.m_flags & kPhysics) != 0;
                Sequences(model, data, i, bone, parent, now, freeze);
                bone.m_blendFactor = BlendFactor(model, i, bone, parent, now);
                BoneMatrix(model, i, record, bone, poses ? poses->Next(i) : nullptr, pass.products);
            }
            return pass;
        }

        /// The walk with the provider's poses, asked once for the model. Out of line: the entries' room is on the
        /// stack only when a provider is there.
        __declspec(noinline) BonePass PosedWalk(const WXL_BonePoseApi& api, CM2Model* model, M2Data* data, uint32_t freeze)
        {
            bonepose::Poses poses(api, model, data->m_bones.m_count, model->m_scene->m_time);
            return Walk(model, data, freeze, poses.Count() ? &poses : nullptr);
        }
    }

    BonePass AnimateBones(CM2Model* model, M2Data* data, uint32_t freeze)
    {
        if (const WXL_BonePoseApi* api = bonepose::Provider())
            return PosedWalk(*api, model, data, freeze);
        return Walk(model, data, freeze, nullptr);
    }
}
