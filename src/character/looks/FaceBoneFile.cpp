// SPDX-License-Identifier: GPL-3.0-or-later
// A bone set file's read and the pose it gives a model's bones (character/looks/FaceBoneFile.hpp).

#include "character/looks/FaceBoneFile.hpp"

#include <cmath>
#include <cstring>

namespace wxl_modern_m2::character::face
{
    using namespace wxl_modern_m2::client;

    namespace
    {
        constexpr float kIdentity[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};

        uint32_t U32(const uint8_t* at)
        {
            uint32_t value;
            std::memcpy(&value, at, 4);
            return value;
        }
    }

    const char* Parse(std::span<const uint8_t> file, BoneSet& out)
    {
        out.bones.clear();
        out.matrices.clear();
        if (file.size() < 4 || U32(file.data()) != 1)
            return "its version is not 1";

        std::span<const uint8_t> ids, matrices;
        for (size_t at = 4; at + 8 <= file.size();)
        {
            const uint32_t size = U32(file.data() + at + 4);
            if (size > file.size() - at - 8)
                return "a chunk runs past the file";
            const std::span<const uint8_t> data = file.subspan(at + 8, size);
            if (!std::memcmp(file.data() + at, "BIDA", 4))
                ids = data;
            else if (!std::memcmp(file.data() + at, "BOMT", 4))
                matrices = data;
            at += 8 + size;
        }
        if (ids.empty() || ids.size() % 2 || matrices.size() % 64 || ids.size() / 2 != matrices.size() / 64)
            return "its bones (BIDA) and matrices (BOMT) do not pair";
        const uint32_t count = static_cast<uint32_t>(ids.size() / 2);
        if (count > kMaxBones)
            return "it names more bones than a character has";

        out.bones.resize(count);
        out.matrices.resize(size_t{count} * 16);
        std::memcpy(out.bones.data(), ids.data(), ids.size());
        std::memcpy(out.matrices.data(), matrices.data(), matrices.size());
        for (uint32_t i = 1; i < count; ++i)
            if (out.bones[i] <= out.bones[i - 1])
                return "a bone is named twice or out of order";
        for (uint32_t i = 0; i < count; ++i)
        {
            float* m = &out.matrices[size_t{i} * 16];
            for (uint32_t k = 0; k < 16; ++k)
                if (!std::isfinite(m[k]))
                    return "a matrix holds a value that is not finite";
            if (std::fabs(m[3]) > 1e-4f || std::fabs(m[7]) > 1e-4f || std::fabs(m[11]) > 1e-4f || std::fabs(m[15] - 1.0f) > 1e-4f)
                return "a matrix's last column is not 0 0 0 1";
            // Exactly affine: the client's product carries the column through the bone's matrix.
            m[3] = m[7] = m[11] = 0.0f;
            m[15] = 1.0f;
        }
        return nullptr;
    }

    uint32_t CopyPose(M2ModelBone* to, const M2ModelBone* from, const M2CompBone* data, uint32_t count, void* (*alloc)(uint32_t bytes))
    {
        uint32_t copied = 0;
        if (!to || !from || !data)
            return 0;
        for (uint32_t i = 1; i < count; ++i)
        {
            if (ClientTransforms(data[i].m_boneId) || !from[i].m_proceduralTransform || !(from[i].m_flags & kProceduralFlag))
                continue;
            if (!to[i].m_proceduralTransform)
                to[i].m_proceduralTransform = static_cast<C44Matrix*>(alloc ? alloc(sizeof(kIdentity)) : nullptr);
            if (!to[i].m_proceduralTransform)
                continue;
            std::memcpy(to[i].m_proceduralTransform, from[i].m_proceduralTransform, sizeof(kIdentity));
            to[i].m_flags |= kProceduralFlag;
            ++copied;
        }
        return copied;
    }

    Posed PoseBones(M2ModelBone* bones, const M2CompBone* data, uint32_t count, std::span<const BoneSet* const> sets,
                    void* (*alloc)(uint32_t bytes))
    {
        Posed posed;
        if (!bones || !data || count < 2)
        {
            for (const BoneSet* set : sets)
                posed.skipped += set ? static_cast<uint32_t>(set->bones.size()) : 0;
            return posed;
        }
        // A bone the client never gives a procedural transform (not bone 0, not one of its key bones): only a pose
        // gives it a matrix.
        const auto ours = [&](uint32_t i) { return i != 0 && !ClientTransforms(data[i].m_boneId); };

        // Every such bone holding a matrix goes back to rest; the sets then write theirs.
        std::vector<uint8_t> state(count, 0); // 1 rested, 2 written
        for (uint32_t i = 1; i < count; ++i)
            if (ours(i) && bones[i].m_proceduralTransform && (bones[i].m_flags & kProceduralFlag))
            {
                std::memcpy(bones[i].m_proceduralTransform, kIdentity, sizeof(kIdentity));
                state[i] = 1;
            }

        for (const BoneSet* set : sets)
        {
            if (!set)
                continue;
            for (size_t k = 0; k < set->bones.size(); ++k)
            {
                const uint32_t i = set->bones[k];
                if (i >= count || !ours(i))
                {
                    ++posed.skipped;
                    continue;
                }
                if (!bones[i].m_proceduralTransform)
                    bones[i].m_proceduralTransform = static_cast<C44Matrix*>(alloc ? alloc(sizeof(kIdentity)) : nullptr);
                if (!bones[i].m_proceduralTransform)
                {
                    ++posed.skipped;
                    continue;
                }
                std::memcpy(bones[i].m_proceduralTransform, &set->matrices[k * 16], sizeof(kIdentity));
                bones[i].m_flags |= kProceduralFlag;
                state[i] = 2;
            }
        }
        for (uint32_t i = 1; i < count; ++i)
            posed.written += state[i] == 2, posed.rested += state[i] == 1;
        return posed;
    }
}
