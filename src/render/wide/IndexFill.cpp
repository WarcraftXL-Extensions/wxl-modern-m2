// SPDX-License-Identifier: GPL-3.0-or-later
// Index buffer refills: the client's own fill reproduced, each submesh read from its wide start.

#include "Wide.hpp"

#include "wxl/game/Binding.hpp"
#include "wxl/game/Gx.hpp"
#include "wxl/offsets/CGxBuf.hpp"
#include "wxl/offsets/CGxDevice.hpp"
#include "wxl/offsets/CGxDeviceD3d.hpp"
#include "wxl/offsets/CM2Cache.hpp"
#include "wxl/offsets/CM2Model.hpp"
#include "wxl/offsets/CM2Shared.hpp"
#include "wxl/offsets/M2ModelOptGeo.hpp"
#include "wxl/offsets/M2SkinSection.hpp"

#include <cstring>

using namespace wxl;

namespace wxl_modern_m2::wide
{
    namespace
    {
        namespace off = offsets;
        using formats::m2::M2Header;

        // CM2Cache::m_flags bits that pick how an index is spelled.
        constexpr uint32_t kFileFlagGlobalIndices    = 0x08;
        constexpr uint32_t kFileFlagSingleBoneGlobal = 0x40;

        using BufLockFn   = void*(__thiscall*)(void* device, void* buffer);
        using BufUnlockFn = void(__thiscall*)(void* device, void* buffer, uint32_t flag);

        /// One submesh's block: copied as it is, or each index rebased by `bias` (0 on the global path).
        void EmitBlock(uint16_t* dst, const uint16_t* source, uint32_t start, uint32_t count, int16_t bias)
        {
            if (!bias)
            {
                std::memcpy(dst, source + start, count * sizeof(uint16_t));
                return;
            }
            for (uint32_t i = 0; i < count; ++i)
                dst[i] = static_cast<uint16_t>(static_cast<int16_t>(source[start + i]) + bias);
        }
    }

    void* LockBuffer(void* device, void* buffer)
    {
        return game::Virtual<BufLockFn>(device, off::CGxDeviceD3d::vftable_slot::BufLock)(device, buffer);
    }

    void CommitBuffer(void* device, void* buffer)
    {
        game::Virtual<BufUnlockFn>(device, off::CGxDeviceD3d::vftable_slot::BufUnlock)(device, buffer, 0);
        *At<uint8_t>(buffer, off::CGxBuf::fields::m_hasData) = 1;
        game::Native<off::CGxDevice::PrimIndexPtrFn>(off::CGxDevice::PrimIndexPtr)(device, nullptr, buffer);
    }

    bool BufferHolds(void* buffer)
    {
        return buffer && *At<uint8_t>(buffer, off::CGxBuf::fields::m_hasData) &&
               *At<uint8_t>(buffer, off::CGxBuf::fields::m_valid);
    }

    bool UsesGlobalIndices(void* model)
    {
        void* record = *At<void*>(model, off::CM2Shared::fields::m_cache);
        auto* header = *At<M2Header*>(model, off::CM2Shared::fields::m_data);
        if (!record || !header) return false;
        const uint32_t flags = *At<uint32_t>(record, off::CM2Cache::fields::m_flags);
        if (flags & kFileFlagGlobalIndices) return true;
        return header->bones.count == 1 && (flags & kFileFlagSingleBoneGlobal) != 0;
    }

    void RefillInstanceIndices(void* instance, const M2SkinProfile& skin, bool globalIndices)
    {
        void* device = game::gx::RawGraphicsDevice();
        void* geo = *At<void*>(instance, off::CM2Model::fields::m_optGeo);
        if (!device || !geo) return;
        void* buffer = *At<void*>(geo, off::M2ModelOptGeo::fields::m_indexBuf);
        auto* groups = *At<uint8_t*>(geo, off::M2ModelOptGeo::fields::m_skinSections);
        auto* ranges = *At<uint32_t*>(geo, off::M2ModelOptGeo::fields::m_batchRanges);
        auto* visible = *At<int32_t*>(instance, off::CM2Model::fields::m_skinSections);
        const uint32_t groupCount = *At<uint32_t>(geo, off::M2ModelOptGeo::fields::m_skinSectionCount);
        if (!buffer || !groups || !ranges || !visible || !skin.batches) return;

        auto* dst = static_cast<uint16_t*>(LockBuffer(device, buffer));
        if (!dst) return;
        const uint16_t* const base = dst;
        bool reported = false;
        for (uint32_t g = 0; g < groupCount; ++g)
        {
            const uint32_t group = *reinterpret_cast<uint32_t*>(groups + g * off::M2SkinSection::fields::kSize);
            const uint32_t* range = ranges + group * 2; // first and last batch
            // A group is one contiguous vertex window: the vertex base restarts with each.
            int16_t vertexBase = 0;
            for (uint32_t b = range[0]; b <= range[1]; ++b)
            {
                const uint16_t sectionIndex = skin.batches[b].m_skinSectionIndex;
                if (!visible[sectionIndex]) continue;
                const M2SkinSection& s = skin.submeshes[sectionIndex];
                if (!reported && size_t(dst - base) > kShortMax)
                {
                    Log::Debug("m2native-indices: compacted block for submesh {} begins at index {}, "
                               "which a 16-bit start cannot name; the draw path is expected to "
                               "restore the high half from level",
                               unsigned(sectionIndex), size_t(dst - base));
                    reported = true;
                }
                const int16_t bias = globalIndices ? int16_t(0)
                                                   : static_cast<int16_t>(vertexBase - static_cast<int16_t>(s.vertexStart));
                EmitBlock(dst, skin.indices, TriangleStart(s, skin), s.indexCount, bias);
                vertexBase = static_cast<int16_t>(vertexBase + static_cast<int16_t>(s.vertexCount));
                dst += s.indexCount;
            }
        }
        CommitBuffer(device, buffer);
    }

    void RefillSharedIndices(void* model, const M2SkinProfile& skin, bool globalIndices)
    {
        void* device = game::gx::RawGraphicsDevice();
        void* buffer = *At<void*>(model, off::CM2Shared::fields::m_indexBuf);
        auto* copies = *At<M2SkinSection*>(model, off::CM2Shared::fields::m_skinSections);
        const uint32_t instanceCopies = *At<uint32_t>(model, off::CM2Shared::fields::m_instances);
        if (!device || !buffer || !copies) return;

        auto* dst = static_cast<uint16_t*>(LockBuffer(device, buffer));
        if (!dst) return;
        const uint16_t* const base = dst;
        bool reported = false;
        for (uint32_t i = 0; i < skin.submeshCount; ++i)
        {
            // Counts from the client's copy (finalize may adjust them), the start from the skin: the only
            // place the untruncated pairing survives.
            const M2SkinSection& copy = copies[i];
            const size_t written = size_t(dst - base);
            if (!reported && written > kShortMax)
            {
                Log::Debug("m2native-indices: submesh {} of {} begins at index {}, which the "
                           "engine's own 16-bit record cannot name: it holds {}, the low half. "
                           "The draw path is expected to restore the high half from level; nothing "
                           "here can, and the bytes at that offset are correct.",
                           unsigned(i), unsigned(skin.submeshCount), written, unsigned(copy.indexStart));
                reported = true;
            }
            const uint32_t start = TriangleStart(skin.submeshes[i], skin);
            const int16_t stride = static_cast<int16_t>(globalIndices ? skin.vertexCount : copy.vertexCount);
            int16_t bias = globalIndices ? int16_t(0) : static_cast<int16_t>(-static_cast<int16_t>(copy.vertexStart));
            for (uint32_t c = 0; c < instanceCopies; ++c)
            {
                EmitBlock(dst, skin.indices, start, copy.indexCount, bias);
                dst += copy.indexCount;
                bias = static_cast<int16_t>(bias + stride);
            }
        }
        CommitBuffer(device, buffer);
    }
}
