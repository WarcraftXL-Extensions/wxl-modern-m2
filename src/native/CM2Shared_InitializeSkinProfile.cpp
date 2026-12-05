// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Shared::InitializeSkinProfile: a shared model's skin profile made ready once read and relocated. A newer model's
// skin is first split to the device's bone palette, refused where drawing cannot hold it, and its sections of no bone
// influences given their vertices' own. Then, for every model: how many instances one shared index buffer holds, the
// sections copied, each batch's effect, and without shaders the vertices rebuilt to the bone lookup and the layered
// batches marked.

#include "client/Types.hpp"
#include "bind/Influences.hpp"
#include "bind/ModelSide.hpp"
#include "bind/Newer.hpp"
#include "bind/SkinSplit.hpp"
#include "native/Natives.hpp"

#include "wxl/offsets/CM2Shared.hpp"
#include "wxl/offsets/free/S.hpp"

#include <algorithm>
#include <cstdint>
#include <cstring>

namespace wxl_modern_m2::native
{
    using namespace wxl_modern_m2::client;

    namespace
    {
        namespace off = wxl::offsets;

        const auto SMemAlloc = reinterpret_cast<void*(__stdcall*)(size_t, const char*, int32_t, uint32_t)>(off::SMemAlloc);
        const auto SMemFree = reinterpret_cast<int32_t(__stdcall*)(void*, const char*, int32_t, uint32_t)>(off::SMemFree);
        using SharedFn = void(__fastcall*)(CM2Shared*, void*);
        using BatchEffectFn = CShaderEffect*(__fastcall*)(CM2Shared*, void*, M2Batch*);

        constexpr const char* kSourceName = ".\\M2Shared.cpp";
        /// How many vertices (and indices) a 16-bit index buffer reaches.
        constexpr uint32_t kIndexRange = 0x10000;
        /// The cache's flag for a device with shaders; the shared model's flag for vertices it owns.
        constexpr uint32_t kCacheShaders = 0x8;
        constexpr uint32_t kOwnVertices = 0x8;
        /// A batch drawn as a layer over the batch it rests on.
        constexpr uint8_t kLayered = 0x40;

        template <class T>
        T* At(uint32_t offset)
        {
            return reinterpret_cast<T*>(static_cast<uintptr_t>(offset));
        }

        uint32_t OffsetOf(const void* p) { return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(p)); }

        /// A newer skin made ready before anything is written to the shared model: the previous split undone, the
        /// palette split, the refusals, the bone influences filled. False when refused (logged).
        bool PrepareNewerSkin(CM2Shared* self, bind::ModelSide& side)
        {
            M2Data& data = *self->m_data;
            M2SkinProfile& skin = *self->m_skinData;
            if (side.split) {
                bind::UndoSplit(data, side.split);
                side.split = nullptr;
            }
            if (bind::g_switches.splitPalettes) {
                bind::SplitRefusal why = bind::SplitRefusal::None;
                bind::SkinSplit* split = bind::SplitSkin(data, skin, side.bones, why);
                if (why != bind::SplitRefusal::None) {
                    bind::Refuse(self->m_fileName, bind::SplitRefusalText(why));
                    return false;
                }
                side.split = split;
                if (split)
                    bind::NoteSplit(side, self->m_fileName, split->sectionCount, split->parts, side.bones, split->bytes);
            }
            // The skin's arrays may lie in the split's block from here on: read through the skin again.
            const auto* sections = At<const M2SkinSection>(skin.m_skinSections.m_offset);
            for (uint32_t i = 0; i < skin.m_skinSections.m_count; i++) {
                if (sections[i].m_boneCount > side.bones) {
                    bind::Refuse(self->m_fileName, "a skin section names more bones than the device's palette holds");
                    return false;
                }
            }
            if (skin.m_indices.m_count > 0xFFFF && !bind::g_switches.wideIndices) {
                bind::Refuse(self->m_fileName, "its skin has more than 65,535 indices and the wide index buffers are not in");
                return false;
            }
            if (const uint32_t filled = bind::FillInfluences(data, skin))
                bind::NoteCount(side, bind::kNoteInfluences, self->m_fileName, filled,
                                "skin sections of no bone influences given their vertices' own");
            return true;
        }

        /// The bones one instance of the skin may use: the skin's own budget, or for a newer model the device's
        /// palette, the skin's budget when it is set and smaller.
        uint32_t BoneBudget(const M2SkinProfile& skin, const bind::ModelSide* side)
        {
            if (!side)
                return skin.m_boneCountMax;
            if (skin.m_boneCountMax && skin.m_boneCountMax < side->bones)
                return skin.m_boneCountMax;
            return side->bones;
        }

        /// How many instances of the skin one shared index buffer holds: bounded by its indices, its vertices (each
        /// instance's indices shifted by the skin's vertex count stay within 16 bits) and each section's bones. At least 1.
        uint32_t MaxInstances(const M2SkinProfile& skin, uint32_t budget)
        {
            uint32_t most = skin.m_indices.m_count ? kIndexRange / skin.m_indices.m_count : 1;
            if (skin.m_vertices.m_count)
                most = std::min(most, kIndexRange / skin.m_vertices.m_count);
            const auto* sections = At<const M2SkinSection>(skin.m_skinSections.m_offset);
            for (uint32_t i = 0; i < skin.m_skinSections.m_count; i++) {
                const uint32_t bones = sections[i].m_boneCount;
                most = std::min(most, bones ? budget / bones : 1u);
            }
            return most ? most : 1;
        }

        /// The skin's vertices rebuilt for the fixed pipeline: each section's vertices the model's, their bone indices
        /// looked up through the model's bone lookup. The lookup then left to itself (each entry its own index), each
        /// section's lookup start 0, each skin vertex its own index; the rebuilt vertices the model's. False when the
        /// rebuilt vertices could not be allocated (nothing written).
        bool RebuildVertices(CM2Shared* self)
        {
            M2Data& data = *self->m_data;
            M2SkinProfile& skin = *self->m_skinData;
            const uint32_t count = skin.m_vertices.m_count;
            const uint64_t bytes = static_cast<uint64_t>(count) * sizeof(M2Vertex);
            if (bytes > SIZE_MAX)
                return false;
            auto* rebuilt = static_cast<M2Vertex*>(SMemAlloc(static_cast<size_t>(bytes), kSourceName, 0, 0));
            if (!rebuilt && count)
                return false;

            auto* lookup = At<uint16_t>(skin.m_vertices.m_offset);
            const auto* skinBones = At<const ubyte4>(skin.m_bones.m_offset);
            M2Vertex* vertices = At<M2Vertex>(data.m_vertices.m_offset);
            auto* combos = At<uint16_t>(data.m_boneCombos.m_offset);
            M2SkinSection* copies = self->m_skinSections;
            auto* sections = At<M2SkinSection>(skin.m_skinSections.m_offset);
            const uint32_t sectionCount = skin.m_skinSections.m_count;
            for (uint32_t s = 0; s < sectionCount; s++) {
                const M2SkinSection& section = copies[s];
                const uint32_t influences = std::min<uint32_t>(section.m_boneInfluences, 4);
                const uint32_t end = std::min<uint32_t>(static_cast<uint32_t>(section.m_vertexStart) + section.m_vertexCount, count);
                for (uint32_t j = section.m_vertexStart; j < end; j++) {
                    // Entries past the model's vertices are left as they are (the file names no such vertex).
                    if (lookup[j] >= data.m_vertices.m_count)
                        continue;
                    M2Vertex vertex = vertices[lookup[j]];
                    for (uint32_t k = 0; k < influences; k++) {
                        const uint32_t combo = static_cast<uint32_t>(section.m_boneComboIndex) + skinBones[j].b[k];
                        if (combo < data.m_boneCombos.m_count)
                            vertex.m_indices.b[k] = static_cast<uint8_t>(combos[combo]);
                    }
                    rebuilt[j] = vertex;
                }
            }

            for (uint32_t s = 0; s < sectionCount; s++) {
                copies[s].m_boneComboIndex = 0;
                sections[s].m_boneComboIndex = 0;
            }
            for (uint32_t i = 0; i < data.m_boneCombos.m_count; i++)
                combos[i] = static_cast<uint16_t>(i);
            for (uint32_t j = 0; j < count; j++)
                lookup[j] = static_cast<uint16_t>(j);

            if (count <= data.m_vertices.m_count) {
                if (count)
                    std::memcpy(vertices, rebuilt, static_cast<size_t>(bytes));
                if (rebuilt)
                    SMemFree(rebuilt, "delete[]", -1, 0);
            } else {
                self->m_flags |= kOwnVertices;
                data.m_vertices.m_offset = OffsetOf(rebuilt);
            }
            data.m_vertices.m_count = count;
            return true;
        }

        /// The layered batches marked for the fixed pipeline: a batch of several textures marks the batch it rests on,
        /// then every batch resting on a marked one is marked too, in the batches' order.
        void MarkLayers(M2SkinProfile& skin)
        {
            auto* batches = At<M2Batch>(skin.m_batches.m_offset);
            const uint32_t count = skin.m_batches.m_count;
            for (uint32_t i = 0; i < count; i++) {
                if (batches[i].m_textureCount > 1 && batches[i].m_materialLayer <= i)
                    batches[i - batches[i].m_materialLayer].m_flags |= kLayered;
            }
            for (uint32_t i = 0; i < count; i++) {
                const uint32_t layer = batches[i].m_materialLayer;
                if (layer && layer <= i && (batches[i - layer].m_flags & kLayered))
                    batches[i].m_flags |= kLayered;
            }
        }
    }

    // CM2Shared::InitializeSkinProfile, Wow.exe 0x00837A40 (thiscall): the skin profile set up for drawing, a newer
    // model's split and checked first. 1 when it is ready, 0 when refused or out of memory.
    int32_t __fastcall CM2Shared_InitializeSkinProfile(CM2Shared* self, void* /* edx */)
    {
        bind::ModelSide* side = bind::Newer(self);
        if (side && !PrepareNewerSkin(self, *side))
            return 0;

        M2SkinProfile& skin = *self->m_skinData;
        self->m_maxInstances = MaxInstances(skin, BoneBudget(skin, side));
        self->m_instances = 1;

        // The sections' copy, then one effect per batch when the skin has indices, in one block.
        const uint32_t sectionCount = skin.m_skinSections.m_count;
        const uint32_t batchCount = skin.m_batches.m_count;
        const bool indexed = skin.m_indices.m_count != 0;
        const uint64_t sectionBytes = static_cast<uint64_t>(sectionCount) * sizeof(M2SkinSection);
        const uint64_t bytes = sectionBytes + (indexed ? static_cast<uint64_t>(batchCount) * sizeof(CShaderEffect*) : 0);
        if (bytes > SIZE_MAX)
            return 0;
        auto* block = static_cast<uint8_t*>(SMemAlloc(static_cast<size_t>(bytes), kSourceName, 0, 0));
        if (!block)
            return 0;
        self->m_skinSections = reinterpret_cast<M2SkinSection*>(block);
        if (sectionCount)
            std::memcpy(block, At<const M2SkinSection>(skin.m_skinSections.m_offset), static_cast<size_t>(sectionBytes));
        if (indexed) {
            self->m_effects = reinterpret_cast<CShaderEffect**>(block + sectionBytes);
            std::fill_n(self->m_effects, batchCount, nullptr);
        }

        reinterpret_cast<SharedFn>(off::CM2Shared::SubstituteSimpleShaders)(self, nullptr);
        // A newer model's batches already name their combined effects.
        if (!side)
            reinterpret_cast<SharedFn>(off::CM2Shared::SubstituteSpecializedShaders)(self, nullptr);
        if (indexed) {
            auto* batches = At<M2Batch>(skin.m_batches.m_offset);
            const auto batchEffect = reinterpret_cast<BatchEffectFn>(off::CM2Shared::GetEffect_836C90);
            for (uint32_t i = 0; i < batchCount; i++)
                self->m_effects[i] = batchEffect(self, nullptr, &batches[i]);
        }

        if (!(self->m_cache->m_flags & kCacheShaders)) {
            if (!RebuildVertices(self))
                return 0;
            MarkLayers(skin);
        }
        return 1;
    }
}
