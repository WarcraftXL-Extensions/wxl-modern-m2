// SPDX-License-Identifier: GPL-3.0-or-later
// Skin sections split into parts that fit the device's bone palette (see SkinSplit.hpp).

#include "bind/SkinSplit.hpp"

#include <cstdlib>
#include <cstring>
#include <new>
#include <vector>

namespace wxl_modern_m2::bind
{
    namespace
    {
        using namespace client;

        /// The first model version whose batches' geosetIndex is their second flags (format/Newer.hpp kFirstSecondFlags).
        constexpr uint32_t kFirstSecondFlagsVersion = 274;

        template <class T, class A>
        T* Data(const A& array)
        {
            return reinterpret_cast<T*>(static_cast<uintptr_t>(array.m_offset));
        }

        template <class A>
        void Point(A& array, const void* at, uint32_t count)
        {
            array.m_count = count;
            array.m_offset = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(at));
        }

        constexpr uint32_t kShortCount = 0xFFFF; // vertices, bone lookups and section fields stay within 16 bits

        /// A section's first index: the wide start ((level << 16) | indexStart) when it and the count fit in the
        /// skin's index array, else indexStart (as the wide-index draw reads it).
        uint32_t FirstIndex(const M2SkinSection& s, const M2SkinProfile& skin)
        {
            const uint32_t wide = ((s.m_skinSectionId >> 16) << 16) | s.m_indexStart;
            return wide + s.m_indexCount <= skin.m_indices.m_count ? wide : s.m_indexStart;
        }

        /// One part: a run of its section's triangles and the bones they need, in the order first met.
        struct Part
        {
            uint32_t firstTriangle = 0, triangles = 0;
            std::vector<uint16_t> bones;
        };

        /// What a section's split adds: its parts, and for each part past the first its vertices (skin vertex
        /// indices, in the order first met).
        struct SectionPlan
        {
            uint16_t section = 0;
            std::vector<Part> parts;
        };

        /// The bones a skin vertex's weighted slots name (global bone ids), or false when one is past the lists.
        bool VertexBones(const M2Data& data, const M2SkinProfile& skin, const M2SkinSection& s, uint32_t v,
                         uint16_t (&bones)[4], uint32_t& count)
        {
            count = 0;
            const uint16_t* skinVertices = Data<const uint16_t>(skin.m_vertices);
            const ubyte4* skinBones = Data<const ubyte4>(skin.m_bones);
            const uint16_t* combos = Data<const uint16_t>(data.m_boneCombos);
            if (v >= skin.m_vertices.m_count || skinVertices[v] >= data.m_vertices.m_count)
                return false;
            const M2Vertex& vertex = Data<const M2Vertex>(data.m_vertices)[skinVertices[v]];
            for (uint32_t k = 0; k < 4; ++k)
            {
                if (!vertex.m_weights.b[k])
                    continue;
                const uint32_t local = skinBones[v].b[k];
                if (local >= s.m_boneCount || s.m_boneComboIndex + local >= data.m_boneCombos.m_count)
                    return false;
                bones[count++] = combos[s.m_boneComboIndex + local];
            }
            return true;
        }

        /// The greedy split of a section: triangles in order, a new part when the next one's bones would not fit.
        SplitRefusal PlanSection(const M2Data& data, const M2SkinProfile& skin, uint16_t index, uint32_t palette,
                                 std::vector<int32_t>& localOf, SectionPlan& plan)
        {
            const M2SkinSection& s = Data<const M2SkinSection>(skin.m_skinSections)[index];
            const uint32_t first = FirstIndex(s, skin);
            if (first + s.m_indexCount > skin.m_indices.m_count)
                return SplitRefusal::BadIndex;
            const uint16_t* indices = Data<const uint16_t>(skin.m_indices) + first;
            plan.section = index;
            plan.parts.assign(1, Part{});
            for (uint32_t t = 0; t < s.m_indexCount / 3u; ++t)
            {
                uint16_t need[12];
                uint32_t needCount = 0;
                for (uint32_t c = 0; c < 3; ++c)
                {
                    uint16_t bones[4];
                    uint32_t count;
                    if (!VertexBones(data, skin, s, indices[3 * t + c], bones, count))
                        return SplitRefusal::BadIndex;
                    for (uint32_t k = 0; k < count; ++k)
                    {
                        bool seen = false;
                        for (uint32_t j = 0; j < needCount && !seen; ++j)
                            seen = need[j] == bones[k];
                        if (!seen)
                            need[needCount++] = bones[k];
                    }
                }
                Part* part = &plan.parts.back();
                uint32_t added = 0;
                for (uint32_t j = 0; j < needCount; ++j)
                    added += localOf[need[j]] < 0;
                if (part->bones.size() + added > palette)
                {
                    if (needCount > palette || part->triangles == 0)
                        return SplitRefusal::TooMany;
                    for (uint16_t b : part->bones)
                        localOf[b] = -1;
                    plan.parts.push_back(Part{t, 0, {}});
                    part = &plan.parts.back();
                }
                for (uint32_t j = 0; j < needCount; ++j)
                {
                    if (localOf[need[j]] < 0)
                    {
                        localOf[need[j]] = static_cast<int32_t>(part->bones.size());
                        part->bones.push_back(need[j]);
                    }
                }
                ++part->triangles;
            }
            for (uint16_t b : plan.parts.back().bones)
                localOf[b] = -1;
            return SplitRefusal::None;
        }

        /// A skin vertex's bone indices made a part's own: its weighted slots name the part's list, the others 0.
        ubyte4 PartBones(const M2Data& data, const M2SkinProfile& skin, const M2SkinSection& s, uint32_t v,
                         const std::vector<int32_t>& localOf)
        {
            const uint16_t* skinVertices = Data<const uint16_t>(skin.m_vertices);
            const ubyte4* skinBones = Data<const ubyte4>(skin.m_bones);
            const uint16_t* combos = Data<const uint16_t>(data.m_boneCombos);
            const M2Vertex& vertex = Data<const M2Vertex>(data.m_vertices)[skinVertices[v]];
            ubyte4 out{};
            for (uint32_t k = 0; k < 4; ++k)
                if (vertex.m_weights.b[k])
                    out.b[k] = static_cast<uint8_t>(localOf[combos[s.m_boneComboIndex + skinBones[v].b[k]]]);
            return out;
        }

        size_t Align(size_t n) { return (n + 15) & ~size_t(15); }
    }

    SkinSplit* SplitSkin(M2Data& data, M2SkinProfile& skin, uint32_t palette, SplitRefusal& why)
    {
        why = SplitRefusal::None;
        const uint32_t sectionCount = skin.m_skinSections.m_count;
        const M2SkinSection* sections = Data<const M2SkinSection>(skin.m_skinSections);
        std::vector<int32_t> localOf(0x10000, -1);
        std::vector<SectionPlan> plans;
        for (uint32_t i = 0; i < sectionCount; ++i)
        {
            if (sections[i].m_boneCount <= palette)
                continue;
            SectionPlan plan;
            why = PlanSection(data, skin, static_cast<uint16_t>(i), palette, localOf, plan);
            if (why != SplitRefusal::None)
                return nullptr;
            plans.push_back(std::move(plan));
        }
        if (plans.empty())
            return nullptr;

        // What the new arrays hold: every part's bone list after the lookup, every later part's vertices after
        // the skin's, the later parts after the sections, their batches after the batches.
        const uint32_t vertexCount = skin.m_vertices.m_count, batchCount = skin.m_batches.m_count;
        const M2Batch* batches = Data<const M2Batch>(skin.m_batches);
        uint64_t combos = data.m_boneCombos.m_count, vertices = vertexCount, newSections = sectionCount, newBatches = batchCount;
        uint32_t parts = 0;
        std::vector<int32_t> seen(vertexCount, -1);
        for (const SectionPlan& plan : plans)
        {
            const M2SkinSection& s = sections[plan.section];
            const uint16_t* indices = Data<const uint16_t>(skin.m_indices) + FirstIndex(s, skin);
            parts += static_cast<uint32_t>(plan.parts.size());
            for (size_t p = 0; p < plan.parts.size(); ++p)
            {
                const Part& part = plan.parts[p];
                combos += part.bones.size();
                if (p == 0)
                    continue;
                const uint64_t start = vertices;
                for (uint32_t t = part.firstTriangle; t < part.firstTriangle + part.triangles; ++t)
                    for (uint32_t c = 0; c < 3; ++c)
                        if (seen[indices[3 * t + c]] != static_cast<int32_t>(start))
                            seen[indices[3 * t + c]] = static_cast<int32_t>(start), ++vertices;
                if (start > kShortCount)
                    why = SplitRefusal::TooMany;
            }
            if (plan.parts.size() > 1)
            {
                uint32_t group = 0;
                for (uint32_t b = 0; b < batchCount; ++b)
                {
                    if (batches[b].m_skinSectionIndex != plan.section)
                        continue;
                    ++group;
                    const uint32_t base = b - batches[b].m_materialLayer;
                    if (batches[b].m_materialLayer && (base >= batchCount || batches[base].m_skinSectionIndex != plan.section))
                        why = SplitRefusal::LayerApart;
                }
                newSections += plan.parts.size() - 1;
                newBatches += static_cast<uint64_t>(group) * (plan.parts.size() - 1);
            }
        }
        if (why == SplitRefusal::None && (combos > kShortCount || vertices > kShortCount || newSections > kShortCount))
            why = SplitRefusal::TooMany;
        if (why != SplitRefusal::None)
            return nullptr;

        // The index array is laid out again in the sections' order (see the end): as many indices as the sections
        // name, or the skin's own count when that is more (indices no section names).
        uint64_t named = 0;
        for (uint32_t i = 0; i < sectionCount; ++i)
            named += sections[i].m_indexCount;
        const uint32_t laidCount = static_cast<uint32_t>(named > skin.m_indices.m_count ? named : skin.m_indices.m_count);

        // One block: the split, its records, then each array 16-aligned.
        size_t at = Align(sizeof(SkinSplit));
        const size_t recordsAt = at;
        at = Align(at + sizeof(SplitSection) * plans.size());
        const size_t sectionsAt = at;
        at = Align(at + sizeof(M2SkinSection) * newSections);
        const size_t batchesAt = at;
        at = Align(at + sizeof(M2Batch) * newBatches);
        const size_t originsAt = at;
        at = Align(at + sizeof(uint16_t) * newBatches);
        const size_t bonesAt = at;
        at = Align(at + sizeof(ubyte4) * vertices);
        const size_t verticesAt = at;
        at = Align(at + sizeof(uint16_t) * vertices);
        const size_t indicesAt = at;
        at = Align(at + sizeof(uint16_t) * laidCount);
        const size_t combosAt = at;
        at = Align(at + sizeof(uint16_t) * combos);
        auto* block = static_cast<uint8_t*>(std::calloc(1, at));
        if (!block)
        {
            why = SplitRefusal::TooMany;
            return nullptr;
        }
        auto* split = new (block) SkinSplit{};
        split->bytes = static_cast<uint32_t>(at);
        split->originalCombos = data.m_boneCombos.m_offset;
        split->originalComboCount = data.m_boneCombos.m_count;
        split->sectionCount = static_cast<uint32_t>(plans.size());
        split->sections = reinterpret_cast<SplitSection*>(block + recordsAt);
        split->parts = parts;
        auto* outSections = reinterpret_cast<M2SkinSection*>(block + sectionsAt);
        auto* outBatches = reinterpret_cast<M2Batch*>(block + batchesAt);
        auto* origins = reinterpret_cast<uint16_t*>(block + originsAt);
        for (uint32_t b = 0; b < batchCount; ++b)
            origins[b] = static_cast<uint16_t>(b);
        auto* outBones = reinterpret_cast<ubyte4*>(block + bonesAt);
        auto* outVertices = reinterpret_cast<uint16_t*>(block + verticesAt);
        auto* outIndices = reinterpret_cast<uint16_t*>(block + indicesAt);
        auto* outCombos = reinterpret_cast<uint16_t*>(block + combosAt);
        std::memcpy(outSections, sections, sizeof(M2SkinSection) * sectionCount);
        std::memcpy(outBatches, batches, sizeof(M2Batch) * batchCount);
        std::memcpy(outBones, Data<const ubyte4>(skin.m_bones), sizeof(ubyte4) * vertexCount);
        std::memcpy(outVertices, Data<const uint16_t>(skin.m_vertices), sizeof(uint16_t) * vertexCount);
        std::memcpy(outCombos, Data<const uint16_t>(data.m_boneCombos), sizeof(uint16_t) * data.m_boneCombos.m_count);
        // The triangles in the skin's own layout, a later part's pointed at its copied vertices: laid out at the end.
        std::vector<uint16_t> work(Data<const uint16_t>(skin.m_indices), Data<const uint16_t>(skin.m_indices) + skin.m_indices.m_count);
        // Per section after the split, where its triangles start in `work`.
        std::vector<uint32_t> sourceStart(static_cast<size_t>(newSections));
        for (uint32_t i = 0; i < sectionCount; ++i)
            sourceStart[i] = FirstIndex(sections[i], skin);

        uint32_t comboCursor = data.m_boneCombos.m_count, vertexCursor = vertexCount;
        uint32_t sectionCursor = sectionCount, batchCursor = batchCount;
        std::vector<int32_t> newOf(vertexCount, -1);
        for (size_t r = 0; r < plans.size(); ++r)
        {
            const SectionPlan& plan = plans[r];
            const M2SkinSection& s = sections[plan.section];
            const uint32_t sectionFirst = FirstIndex(s, skin);
            const uint16_t* indices = Data<const uint16_t>(skin.m_indices) + sectionFirst;
            split->sections[r] = {plan.section, static_cast<uint16_t>(plan.parts.size() > 1 ? sectionCursor : 0),
                                  static_cast<uint16_t>(plan.parts.size())};
            for (size_t p = 0; p < plan.parts.size(); ++p)
            {
                const Part& part = plan.parts[p];
                const uint32_t comboBase = comboCursor;
                for (size_t b = 0; b < part.bones.size(); ++b)
                {
                    outCombos[comboCursor++] = part.bones[b];
                    localOf[part.bones[b]] = static_cast<int32_t>(b);
                }
                const uint32_t partIndex = p == 0 ? plan.section : sectionCursor++;
                M2SkinSection& out = outSections[partIndex];
                out = s;
                out.m_boneCount = static_cast<uint16_t>(part.bones.size());
                out.m_boneComboIndex = static_cast<uint16_t>(comboBase);
                // Its triangles in `work`; where they are laid out (start and level) is written at the end.
                sourceStart[partIndex] = sectionFirst + 3 * part.firstTriangle;
                out.m_indexCount = static_cast<uint16_t>(3 * part.triangles);
                if (p == 0)
                {
                    // The first part keeps the section's vertices: those its triangles use take its bone list.
                    for (uint32_t t = 0; t < part.triangles; ++t)
                        for (uint32_t c = 0; c < 3; ++c)
                        {
                            const uint16_t v = indices[3 * t + c];
                            outBones[v] = PartBones(data, skin, s, v, localOf);
                        }
                }
                else
                {
                    // A later part's vertices are copies after the skin's, its triangles pointed at them.
                    const uint32_t first = vertexCursor;
                    std::vector<uint16_t> used;
                    for (uint32_t t = part.firstTriangle; t < part.firstTriangle + part.triangles; ++t)
                        for (uint32_t c = 0; c < 3; ++c)
                        {
                            const uint16_t v = indices[3 * t + c];
                            if (newOf[v] < 0)
                            {
                                newOf[v] = static_cast<int32_t>(vertexCursor);
                                outVertices[vertexCursor] = Data<const uint16_t>(skin.m_vertices)[v];
                                outBones[vertexCursor] = PartBones(data, skin, s, v, localOf);
                                ++vertexCursor;
                                used.push_back(v);
                            }
                            work[sectionFirst + 3 * t + c] = static_cast<uint16_t>(newOf[v]);
                        }
                    for (uint16_t v : used)
                        newOf[v] = -1;
                    out.m_vertexStart = static_cast<uint16_t>(first);
                    out.m_vertexCount = static_cast<uint16_t>(vertexCursor - first);

                    // The section's batches drawn again on this part, in their order, layers on their own base.
                    const uint32_t groupStart = batchCursor;
                    for (uint32_t b = 0; b < batchCount; ++b)
                    {
                        if (batches[b].m_skinSectionIndex != plan.section)
                            continue;
                        M2Batch copy = batches[b];
                        copy.m_skinSectionIndex = static_cast<uint16_t>(partIndex);
                        // Before version 274 the field is the batch's geoset index (its section's): the part's. From 274
                        // it is the batch's second flags (the .skin file's flags2, 0x2 projected), kept: written as the
                        // part's index it set 0x2 on gnoll2.m2's body (section 0, part 42), drawn as a decal projected
                        // under its feet.
                        if (data.m_version < kFirstSecondFlagsVersion && copy.m_geosetIndex == plan.section)
                            copy.m_geosetIndex = static_cast<uint16_t>(partIndex);
                        if (copy.m_materialLayer)
                        {
                            uint32_t position = 0;
                            for (uint32_t q = 0; q < b - batches[b].m_materialLayer; ++q)
                                position += batches[q].m_skinSectionIndex == plan.section;
                            copy.m_materialLayer = static_cast<uint16_t>(batchCursor - (groupStart + position));
                        }
                        origins[batchCursor] = static_cast<uint16_t>(b);
                        outBatches[batchCursor++] = copy;
                    }
                }
                for (uint16_t b : part.bones)
                    localOf[b] = -1;
            }
        }

        // The triangles laid out section after section, in the sections' order, each section's start (level and
        // indexStart) where its first one lands. The client fills its index buffer that way (CM2Shared::SetIndices
        // 0x008360A0: each section's copy, one after the other, its indexStart the running count's low 16 bits) and
        // the wide-index draw reads (level << 16) | indexStart: a section's level has to be its running count's high
        // half. Left inside its section's range, a later part was filled at the buffer's end but drawn from its own
        // level: taurenmale_hd's second face part (section 3202) drew 265 triangles of the cape (1502, 1503) with the
        // face's bones, stretched over the back down to the ground.
        uint32_t running = 0;
        for (uint32_t i = 0; i < sectionCursor; ++i)
        {
            M2SkinSection& out = outSections[i];
            const uint32_t from = sourceStart[i], count = out.m_indexCount;
            for (uint32_t j = 0; j < count; ++j) // a range past the file's array (never seen) reads as vertex 0
                outIndices[running + j] = from + j < work.size() ? work[from + j] : uint16_t(0);
            out.m_indexStart = static_cast<uint16_t>(running);
            out.m_skinSectionId = (out.m_skinSectionId & 0xFFFF) | ((running >> 16) << 16);
            running += count;
        }
        for (uint32_t j = running; j < laidCount; ++j) // indices no section names, kept after them
            outIndices[j] = j < work.size() ? work[j] : uint16_t(0);

        Point(skin.m_skinSections, outSections, sectionCursor);
        Point(skin.m_batches, outBatches, batchCursor);
        split->batches = outBatches;
        split->batchCount = batchCursor;
        split->origins = origins;
        Point(skin.m_bones, outBones, vertexCursor);
        Point(skin.m_vertices, outVertices, vertexCursor);
        Point(skin.m_indices, outIndices, laidCount);
        Point(data.m_boneCombos, outCombos, comboCursor);
        return split;
    }

    void UndoSplit(M2Data& data, SkinSplit* split)
    {
        if (!split)
            return;
        data.m_boneCombos.m_offset = split->originalCombos;
        data.m_boneCombos.m_count = split->originalComboCount;
        FreeSplit(split);
    }

    void FreeSplit(SkinSplit* split) { std::free(split); }

    const M2Batch* OriginOf(const SkinSplit* split, const M2Batch* batch)
    {
        if (!split || !split->batches || !split->origins || batch < split->batches || batch >= split->batches + split->batchCount)
            return batch;
        return split->batches + split->origins[batch - split->batches];
    }

    const char* SplitRefusalText(SplitRefusal why)
    {
        switch (why)
        {
        case SplitRefusal::TooMany: return "its parts would take the skin's vertices or the bone lookup past 16 bits";
        case SplitRefusal::LayerApart: return "a layered batch of a section past the palette rests on another section's batch";
        case SplitRefusal::BadIndex: return "a vertex of a section past the palette names a bone past its list";
        default: return "";
        }
    }
}
