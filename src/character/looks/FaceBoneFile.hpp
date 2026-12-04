// SPDX-License-Identifier: GPL-3.0-or-later
// A bone set file (.bone, the documented BONE layout: a version dword, then the chunks BIDA, the bones' indices, and BOMT, one
// 4x4 matrix a bone) and the pose it gives a model's bones. Nothing here calls the client.
//
// What the file holds, read from the 12.1.7 characters (436 files, 12 332 matrices, the ten races' _hd models and
// the Kul Tirans'): file <model>_NN.bone is variation NN + 1 of the model's sequence 808 (variation 0 has no key);
// each matrix is that variation's key of the bone composed scale, rotation, translation with no pivot in it (row
// vectors, the translation in the last row: the client's C44Matrix), so it is the bone's own transform about its
// pivot. The translations equal the sequence's keys (12 052 of 12 251 within 1e-4) and so do the matrices of the
// bones without a rotation key (8 743 of 8 950). Every bone named is animated (flag 0x200); in the ten races of 1 to
// 11 none is a key bone (M2CompBone key id -1), a mechagnome man's files also name his fingers and arm bones (key ids
// 8 to 20, 66 to 69, 86 to 89: his mechanical hands); the indices are ascending, never twice the same, and index the
// model's bones.
//
// How the pose is applied: as the client applies a bone's procedural transform (CM2Model::AnimateMT, Wow.exe
// 0x0082F0F0: local = rotation, scale, then `local *= *m_proceduralTransform` when the bone's flag 0x80 is set, then
// the pivot and the animated translation added), so the animated rotation and scale come first, the file's matrix
// after, and its translation adds to the animated one. Not confirmed: the retail client's own order; this one is the
// 3.3.5 client's place for a bone's extra matrix and gives the sequence 808 pose exactly on a bone at rest.

#pragma once

#include "client/Types.hpp"

#include <cstdint>
#include <span>
#include <vector>

namespace wxl_modern_m2::character::face
{
    /// The bone's instance flag that makes CM2Model::AnimateMT apply its procedural transform (CM2Model::SetBoneFlags'
    /// 0x80, as CGUnit_C::RotateWheels sets it).
    inline constexpr uint32_t kProceduralFlag = 0x80;
    /// A key bone id of none (M2CompBone m_boneId).
    inline constexpr uint32_t kNoKeyBone = 0xFFFFFFFFu;
    /// Whether the client itself gives a key bone a procedural transform (CM2Model::SetBoneProceduralTransform
    /// 0x008272F0, by key bone id): the upper body's and the head's twist and a vehicle's pitch (CGUnit_C::PreAnimate
    /// 0x0073DAB0: key bones 4 and 6) and key bones 27 to 34 (CGUnit_C::RotateWheels 0x0071BD20). A pose leaves
    /// those bones alone, and bone 0 (the client's id 0xFFFFFFFF).
    inline constexpr bool ClientTransforms(uint32_t keyBoneId) { return keyBoneId == 4 || keyBoneId == 6 || (keyBoneId >= 27 && keyBoneId <= 34); }
    /// More bones than any character names (50 at most in the 12.1.7 files): a file past it is refused.
    inline constexpr uint32_t kMaxBones = 1024;

    /// One file's bones and their matrices.
    struct BoneSet
    {
        uint32_t fileDataId = 0;
        std::vector<uint16_t> bones;  ///< ascending, each once
        std::vector<float> matrices;  ///< 16 a bone, the client's C44Matrix (rows a to d, the translation in d)
    };

    /// Reads a file's bytes into `out`. Null when read; else why it is refused (no version 1, a chunk past the file,
    /// counts that differ, a bone named twice or out of order, a value not finite, a last column that is not 0 0 0 1).
    const char* Parse(std::span<const uint8_t> file, BoneSet& out);

    /// What a pose did to a model's bones.
    struct Posed
    {
        uint32_t written = 0; ///< bones given a matrix of the sets
        uint32_t rested = 0;  ///< bones that had one from an earlier pose and are named by no set: set to identity
        uint32_t skipped = 0; ///< bones the sets name that the model lacks, that the client transforms, or that got no memory
    };

    /// Poses a model's instance bones (`bones`, `count` of them, their records `data`) with the sets, in order (a
    /// bone two sets name takes the last). Only bones the client does not transform itself are touched: not bone 0,
    /// nor key bones 4, 6 and 27 to 34. A bone of those holding a matrix from an earlier pose and named by none of
    /// `sets` gets the identity. A
    /// bone's matrix is allocated once with `alloc` (64 bytes, 16-aligned: the client's SIMD::AllocA16, which its
    /// CM2Model::FreeExternalResources frees with the model) and its flag 0x80 set.
    Posed PoseBones(client::M2ModelBone* bones, const client::M2CompBone* data, uint32_t count,
                    std::span<const BoneSet* const> sets, void* (*alloc)(uint32_t bytes));

    /// A model's pose given to a copy of it (the same file's bones, `count` of them): each bone of `from` a pose
    /// moved (not one the client transforms, its flag 0x80 set, a matrix held) has its matrix copied to the same
    /// bone of `to`, allocated with `alloc` as PoseBones allocates. The bones copied.
    uint32_t CopyPose(client::M2ModelBone* to, const client::M2ModelBone* from, const client::M2CompBone* data, uint32_t count,
                      void* (*alloc)(uint32_t bytes));
}
