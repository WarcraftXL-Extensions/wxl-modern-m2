// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Shared::InitializeSkinProfile: newer skins instanced by the device's bone budget, their sections split to its palette, their bone influences from their vertices.

// baseline: gen/CM2Shared_InitializeSkinProfile.gen.cpp 0x2f6fed6031fa4fe4

#include "gen/Types.gen.hpp"
#include "bind/Newer.hpp"
#include "bind/Influences.hpp"
#include "bind/SkinSplit.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/CM2Shared.hpp"
#include "wxl/offsets/free/S.hpp"

namespace wxl_modern_m2::native
{
    using namespace wxl_modern_m2::gen;

    namespace
    {
        namespace stock
        {
            inline const auto SMemAlloc = reinterpret_cast<void *(__stdcall*)(size_t, const char *, int32_t, uint32_t)>(::wxl::offsets::SMemAlloc);
            inline const auto CM2Shared_SubstituteSimpleShaders = reinterpret_cast<void(__fastcall*)(CM2Shared*, void*)>(::wxl::offsets::CM2Shared::SubstituteSimpleShaders);
            inline const auto CM2Shared_SubstituteSpecializedShaders = reinterpret_cast<void(__fastcall*)(CM2Shared*, void*)>(::wxl::offsets::CM2Shared::SubstituteSpecializedShaders);
            inline const auto CM2Shared_GetEffect_00836C90 = reinterpret_cast<CShaderEffect *(__fastcall*)(CM2Shared*, void*, M2Batch *)>(::wxl::offsets::CM2Shared::GetEffect_836C90);
            inline const auto SMemFree = reinterpret_cast<int32_t(__stdcall*)(void *, const char *, int32_t, uint32_t)>(::wxl::offsets::SMemFree);
        }
    }

    // M2Array<M2SkinSection>::Data, inlined in Wow.exe: a function of its own here.
    static M2SkinSection * __cdecl M2Array_M2SkinSection_Data(M2Array_M2SkinSection* self)
    {
        using T [[maybe_unused]] = M2SkinSection;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // operator new[], inlined in Wow.exe: a function of its own here.
    static void * __cdecl operator_new(size_t bytes, const char * filename, int32_t linenumber)
    {
        return stock::SMemAlloc(bytes, filename, linenumber, 0);
    }

    // M2Array<M2Vertex>::Data, inlined in Wow.exe: a function of its own here.
    static M2Vertex * __cdecl M2Array_M2Vertex_Data(M2Array_M2Vertex* self)
    {
        using T [[maybe_unused]] = M2Vertex;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2Vertex>::Set, inlined in Wow.exe: a function of its own here.
    static void __cdecl M2Array_M2Vertex_Set(M2Array_M2Vertex* self, const M2Vertex * data)
    {
        using T [[maybe_unused]] = M2Vertex;
        self->m_offset = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(data));
    }

    // M2Array<M2Batch>::Data, inlined in Wow.exe: a function of its own here.
    static M2Batch * __cdecl M2Array_M2Batch_Data(M2Array_M2Batch* self)
    {
        using T [[maybe_unused]] = M2Batch;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2SkinSection>::operator[], inlined in Wow.exe: a function of its own here.
    static M2SkinSection & __cdecl M2Array_M2SkinSection_operator(M2Array_M2SkinSection* self, uint32_t index)
    {
        using T [[maybe_unused]] = M2SkinSection;
        return M2Array_M2SkinSection_Data(const_cast<M2Array_M2SkinSection*>(self))[index];
    }

    // M2Array<M2Batch>::operator[], inlined in Wow.exe: a function of its own here.
    static M2Batch & __cdecl M2Array_M2Batch_operator(M2Array_M2Batch* self, uint32_t index)
    {
        using T [[maybe_unused]] = M2Batch;
        return M2Array_M2Batch_Data(const_cast<M2Array_M2Batch*>(self))[index];
    }

    // M2Array<M2Vertex>::operator[], inlined in Wow.exe: a function of its own here.
    static M2Vertex & __cdecl M2Array_M2Vertex_operator(M2Array_M2Vertex* self, uint32_t index)
    {
        using T [[maybe_unused]] = M2Vertex;
        return M2Array_M2Vertex_Data(const_cast<M2Array_M2Vertex*>(self))[index];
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

    // M2Array<ubyte4>::Data, inlined in Wow.exe: a function of its own here.
    static ubyte4 * __cdecl M2Array_ubyte4_Data(M2Array_ubyte4* self)
    {
        using T [[maybe_unused]] = ubyte4;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<ubyte4>::operator[], inlined in Wow.exe: a function of its own here.
    static ubyte4 & __cdecl M2Array_ubyte4_operator(M2Array_ubyte4* self, uint32_t index)
    {
        using T [[maybe_unused]] = ubyte4;
        return M2Array_ubyte4_Data(const_cast<M2Array_ubyte4*>(self))[index];
    }

    // CM2Shared::InitializeSkinProfile, Wow.exe 0x00837A40 (thiscall).
    int32_t __fastcall CM2Shared_InitializeSkinProfile(CM2Shared* self, void* /* edx */)
    {
        M2SkinProfile* skinData = self->m_skinData;
        bind::ModelSide* side = bind::Newer(self);

        if (side) {
            // A skin set up again: the model's bone lookup put back before this one is split.
            if (side->split) {
                bind::UndoSplit(*self->m_data, side->split);
                side->split = nullptr;
            }

            // Sections past the device's bone palette split into parts that fit, drawn in turn.
            if (bind::g_switches.splitPalettes) {
                bind::SplitRefusal why = bind::SplitRefusal::None;
                side->split = bind::SplitSkin(*self->m_data, *skinData, side->bones, why);

                if (why != bind::SplitRefusal::None) {
                    bind::Refuse(self->m_fileName, bind::SplitRefusalText(why));
                    return 0;
                }

                if (side->split) {
                    bind::NoteSplit(*side, self->m_fileName, side->split->sectionCount, side->split->parts, side->bones, side->split->bytes);
                }
            }

            // What the draw cannot take is refused, not drawn wrong: sections past the device's bone palette left
            // whole, triangle starts past 65,535 without the wide-index draw.
            for (uint32_t i = 0; i < skinData->m_skinSections.m_count; i++) {
                if (M2Array_M2SkinSection_operator(&(skinData->m_skinSections), i).m_boneCount > side->bones) {
                    bind::Refuse(self->m_fileName, "a skin section has more bones than the device's palette and SplitPalettes is off");
                    return 0;
                }
            }

            if (skinData->m_indices.m_count > 0xFFFF && !bind::g_switches.wideIndices) {
                bind::Refuse(self->m_fileName, "its skin holds more than 65,535 indices and WideIndices is off");
                return 0;
            }

            // A section of 0 bone influences (the file leaves the count to the reader) takes its vertices' own: the
            // most nonzero weights one of them has, at least one. The shared copy below is made from these.
            const uint32_t filled = bind::FillInfluences(*self->m_data, *skinData);

            if (filled) {
                bind::NoteCount(*side, bind::kNoteInfluences, self->m_fileName, filled, "skin sections of no bone influences given their vertices' own");
            }
        }

        self->m_maxInstances = skinData->m_indices.m_count ? 0x10000 / skinData->m_indices.m_count : 1;
        // Instanced shared index buffers (CM2Shared::SetIndices) offset each instance's 16-bit indices by
        // instance * skinData->m_vertices.m_count; cap by vertex count too so retail meshes with high
        // vertex-to-index ratios never wrap uint16_t indices onto instance 0 across the shadow map.
        if (skinData->m_vertices.m_count) {
            const uint32_t maxByVerts = 0x10000 / skinData->m_vertices.m_count;
            if (self->m_maxInstances > maxByVerts) {
                self->m_maxInstances = maxByVerts;
            }
        }

        for (uint32_t i = 0; i < skinData->m_skinSections.m_count; i++) {
            const uint32_t bones = M2Array_M2SkinSection_operator(&(skinData->m_skinSections), i).m_boneCount;
            const uint32_t budget = side
                ? (skinData->m_boneCountMax && skinData->m_boneCountMax < side->bones ? skinData->m_boneCountMax : side->bones)
                : skinData->m_boneCountMax;
            uint32_t instances = bones ? budget / bones : 1u;

            if (self->m_maxInstances > instances) {
                self->m_maxInstances = instances;
            }
        }

        if (!self->m_maxInstances) {
            self->m_maxInstances = 1;
        }

        self->m_instances = 1;

        uint32_t size = sizeof(M2SkinSection) * skinData->m_skinSections.m_count;

        if (skinData->m_indices.m_count) {
            size += sizeof(CShaderEffect*) * skinData->m_batches.m_count;
        }

        uint8_t* memory = static_cast<uint8_t*>(stock::SMemAlloc(size, ".\\M2Shared.cpp", 0, 0));

        if (!memory) {
            return 0;
        }

        self->m_skinSections = reinterpret_cast<M2SkinSection*>(memory);

        size_t sectionsSize = 0;

        if (self->m_skinData->m_skinSections.m_count) {
            sectionsSize = sizeof(M2SkinSection) * self->m_skinData->m_skinSections.m_count;
            memcpy(memory, M2Array_M2SkinSection_Data(&(self->m_skinData->m_skinSections)), sectionsSize);
        }

        if (self->m_skinData->m_indices.m_count) {
            self->m_effects = reinterpret_cast<CShaderEffect**>(&memory[sectionsSize]);
            memset(self->m_effects, 0, sizeof(CShaderEffect*) * self->m_skinData->m_batches.m_count);
        }

        stock::CM2Shared_SubstituteSimpleShaders(self, nullptr);
        // A newer skin's batches already name their combined effects: no layer is merged into another.
        if (!side) {
            stock::CM2Shared_SubstituteSpecializedShaders(self, nullptr);
        }

        if (self->m_skinData->m_indices.m_count) {
            for (uint32_t i = 0; i < self->m_skinData->m_batches.m_count; i++) {
                self->m_effects[i] = stock::CM2Shared_GetEffect_00836C90(self, nullptr, &M2Array_M2Batch_operator(&(self->m_skinData->m_batches), i));
            }
        }

        if (!(self->m_cache->m_flags & 8)) {
            uint32_t count = self->m_skinData->m_vertices.m_count;
            M2Vertex* vertices = [&]() -> M2Vertex* { M2Vertex* wxl_a = static_cast<M2Vertex*>(operator_new(sizeof(M2Vertex) * (count), ".\\M2Shared.cpp", 0)); return wxl_a; }();

            for (uint32_t i = 0; i < self->m_skinData->m_skinSections.m_count; i++) {
                M2SkinSection* section = &M2Array_M2SkinSection_operator(&(self->m_skinData->m_skinSections), i);
                uint32_t end = section->m_vertexStart + section->m_vertexCount;

                for (uint32_t j = section->m_vertexStart; j < end; j++) {
                    vertices[j] = M2Array_M2Vertex_operator(&(self->m_data->m_vertices), M2Array_unsigned_short_operator(&(self->m_skinData->m_vertices), j));

                    for (uint32_t k = 0; k < section->m_boneInfluences; k++) {
                        vertices[j].m_indices.b[k] = static_cast<uint8_t>(M2Array_unsigned_short_operator(&(self->m_data->m_boneCombos), section->m_boneComboIndex + M2Array_ubyte4_operator(&(self->m_skinData->m_bones), j).b[k]));
                    }
                }
            }

            for (uint32_t i = 0; i < self->m_skinData->m_skinSections.m_count; i++) {
                self->m_skinSections[i].m_boneComboIndex = 0;
                M2Array_M2SkinSection_operator(&(self->m_skinData->m_skinSections), i).m_boneComboIndex = 0;
            }

            for (uint32_t i = 0; i < self->m_data->m_boneCombos.m_count; i++) {
                M2Array_unsigned_short_operator(&(self->m_data->m_boneCombos), i) = static_cast<uint16_t>(i);
            }

            for (uint32_t i = 0; i < self->m_skinData->m_vertices.m_count; i++) {
                M2Array_unsigned_short_operator(&(self->m_skinData->m_vertices), i) = static_cast<uint16_t>(i);
            }

            if (self->m_skinData->m_vertices.m_count <= self->m_data->m_vertices.m_count) {
                memcpy(M2Array_M2Vertex_Data(&(self->m_data->m_vertices)), vertices, sizeof(M2Vertex) * self->m_skinData->m_vertices.m_count);
                [&](void* wxl_d) { if (wxl_d) stock::SMemFree(wxl_d, "delete[]", -1, 0); }(vertices);
            } else {
                self->m_flags |= 8;
                M2Array_M2Vertex_Set(&(self->m_data->m_vertices), vertices);
            }

            self->m_data->m_vertices.m_count = self->m_skinData->m_vertices.m_count;
        }

        if (!(self->m_cache->m_flags & 8)) {
            for (uint32_t i = 0; i < self->m_skinData->m_batches.m_count; i++) {
                M2Batch* batches = M2Array_M2Batch_Data(&(self->m_skinData->m_batches));

                if (batches[i].m_textureCount > 1) {
                    batches[i - batches[i].m_materialLayer].m_flags |= 0x40;
                }
            }

            for (uint32_t i = 0; i < self->m_skinData->m_batches.m_count; i++) {
                M2Batch* batches = M2Array_M2Batch_Data(&(self->m_skinData->m_batches));
                uint16_t layer = batches[i].m_materialLayer;

                if (layer && (batches[i - layer].m_flags & 0x40)) {
                    batches[i].m_flags |= 0x40;
                }
            }
        }

        return 1;
    }
}
