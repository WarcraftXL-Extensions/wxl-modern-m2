// SPDX-License-Identifier: GPL-3.0-or-later
// The last parts of CM2Scene_Animate.
// - Particles: each model leaves the scene's particle list; a drawable one gives each live emitter of its particles
//   (records read at the model's stride) to CM2Scene::AddParticleElement, then each of its children, at the depth of
//   the particle's position in its bone, with the model's effective alpha (times the share its levels of detail leave
//   to the bone) and its water side. An emitter left out by its flags, an inactive particle, an alpha under 0.0001 and,
//   under EmitterGuard, a missing emitter are skipped.
// - Instanced runs: each combinable element gets a key, the elements of one key are brought together by the client's
//   sort, a run of two or more keeps its members (its head counts them) and a lone element goes back to the opaque
//   pass. InstancedRuns 1 keys them in the client's s_doodadHash (251 slots, a key past them taking a slot over);
//   2 in a table of our own that holds every key; 0 gives each its own key. MapLightInstances keys apart the models lit
//   by other point lights or another sun and shadow state.
// - Sorts: the opaque pass, then both transparent passes, by the client's comparators; the additive particles when the
//   cache asks and more than one was listed.

#include "native/CM2Scene_Animate.hpp"

#include "bind/Newer.hpp"
#include "format/Records.hpp"
#include "lod/Models.hpp"
#include "render/InstanceLights.hpp"

#include <algorithm>
#include <cstdint>
#include <vector>

namespace wxl_modern_m2::native::scene
{
    namespace
    {
        using namespace client;
        namespace lights = render::instancelights;

        constexpr uint32_t kNoCulledEmitters = 0x2000;  ///< CM2Model::m_fFlags: emitters of flag 0x200 not drawn
        constexpr uint32_t kEmitterCulled = 0x200;      ///< CParticleEmitter2::m_flags
        constexpr uint32_t kEmitterHidden = 0x2000000;  ///< CParticleEmitter2::m_flags
        constexpr uintptr_t kEmitterFlagsAt = 0x134;    ///< where CParticleEmitter2::m_flags lies (client/Types.hpp)
        constexpr uint32_t kMaxChildren = 4;            ///< CParticleEmitter2::m_childEmitters
        constexpr uint32_t kRunsOwnKeys = 0, kRunsClient = 1;
        constexpr uint32_t kOwnTableMin = 512;
        constexpr uint32_t kSpread = 0x9E3779B1u;

        /// An emitter's flags, read through its address: a missing emitter (EmitterGuard off) faults here, as in the
        /// client.
        uint32_t EmitterFlags(const CParticleEmitter2* emitter)
        {
            return *reinterpret_cast<const volatile uint32_t*>(reinterpret_cast<uintptr_t>(emitter) + kEmitterFlagsAt);
        }

        /// A particle model's water side: above (1) by its lighting, or by its distance when it lies across the water.
        int32_t ParticleSide(const CM2Model* model)
        {
            const uint32_t flags = model->m_currentLighting->m_flags;
            if (!(flags & kLightAbove))
                return 0;
            if (!(flags & kLightBelow))
                return 1;
            float radius = 0.0f;
            const float distance = WaterDistance(model, radius);
            return -radius <= distance ? 1 : 0;
        }

        void ListModelParticles(CM2Scene* scene, CM2Model* model, uint32_t& elements, uint32_t& additive)
        {
            const int32_t side = ParticleSide(model);
            const lod::Particles levels = lod::ParticleLevels(scene, model);
            M2Data* data = model->m_shared->m_data;
            const auto* bones = reinterpret_cast<const M2CompBone*>(static_cast<uintptr_t>(data->m_bones.m_offset));
            const bool guard = bind::g_switches.emitterGuard;
            const auto add = At<AddParticleFn>(off::CM2Scene::AddParticleElement);
            for (uint32_t i = 0; i < data->m_particles.m_count; ++i)
            {
                const M2Particle& record = format::ParticleAt(&data->m_particles, i);
                CParticleEmitter2* emitter = model->m_particleEmitters[i];
                if (!emitter && guard)
                    continue;
                const uint32_t flags = EmitterFlags(emitter);
                if ((model->m_fFlags & kNoCulledEmitters) && (flags & kEmitterCulled))
                    continue;
                if (flags & kEmitterHidden)
                    continue;
                if (!model->m_particles[i].m_active)
                    continue;
                float alpha = model->m_effectiveAlpha;
                if (alpha < kMinAlpha) // a NaN alpha is kept, as the client keeps it
                    continue;
                if (levels.Any() && record.m_boneIndex < data->m_bones.m_count)
                {
                    alpha *= levels.Share(bones[record.m_boneIndex].m_flags);
                    if (alpha < kMinAlpha)
                        continue;
                }
                const float depth = LengthSq(Transform(record.m_position, model->m_boneMatrices[record.m_boneIndex]));
                add(scene, nullptr, emitter, model, depth, alpha, side, &elements, &additive);
                const uint32_t children = std::min(emitter->m_childEmitterCount, kMaxChildren);
                for (uint32_t c = 0; c < children; ++c)
                    add(scene, nullptr, emitter->m_childEmitters[c], model, depth, alpha, side, &elements, &additive);
            }
        }

        // ---- the runs' keys ----

        uint32_t KeyHash(const M2Element& e, bool byLights)
        {
            uint32_t hash = At<HashFn>(off::HashDoodadElement)(&e);
            if (byLights)
                hash ^= lights::LightsHash(e.m_model->m_currentLighting);
            return hash;
        }

        /// Whether two elements may share a key: the client's comparison, and their lights under MapLightInstances.
        bool SameKey(CM2Scene* scene, uint32_t a, uint32_t b, bool byLights)
        {
            if (At<CompareFn>(off::CM2Scene::SortDoodad)(a, b, scene) != 0)
                return false;
            if (!byLights)
                return true;
            const CM2Lighting* la = scene->m_elements.m_data[a].m_model->m_currentLighting;
            const CM2Lighting* lb = scene->m_elements.m_data[b].m_model->m_currentLighting;
            return lights::SameLights(la, lb) && lights::SameZone(la, lb);
        }

        /// The client's table: each element probes from the slot after its hash's, round the table, and takes the first
        /// empty slot or stops at the first equal occupant; past a whole round it takes its hash's slot over.
        void KeyInClientTable(CM2Scene* scene, bool byLights)
        {
            const TSGrowableArray_unsignedint& list = scene->m_doodadElements;
            if (list.m_count < 2)
                return;
            uint32_t* table = reinterpret_cast<uint32_t*>(off::s_doodadHash);
            std::fill(table, table + kDoodadSlots, kEmptySlot);
            M2Element* elements = scene->m_elements.m_data;
            for (uint32_t k = 0; k < list.m_count; ++k)
            {
                const uint32_t index = list.m_data[k];
                const uint32_t home = KeyHash(elements[index], byLights) % kDoodadSlots;
                uint32_t key = index;
                bool placed = false;
                for (uint32_t slot = (home + 1) % kDoodadSlots; slot != home; slot = (slot + 1) % kDoodadSlots)
                {
                    if (table[slot] == kEmptySlot)
                    {
                        table[slot] = index;
                        placed = true;
                        break;
                    }
                    if (SameKey(scene, index, table[slot], byLights))
                    {
                        key = table[slot];
                        placed = true;
                        break;
                    }
                }
                if (!placed)
                    table[home] = index;
                elements[index].m_doodadKey = key;
            }
        }

        /// A table of our own, at least twice the elements: every key finds room.
        void KeyInOwnTable(CM2Scene* scene, bool byLights)
        {
            static std::vector<uint32_t> s_slots;   // the main thread's alone
            const TSGrowableArray_unsignedint& list = scene->m_doodadElements;
            const uint32_t count = std::min(list.m_count, 1u << 29);
            const uint32_t size = std::max(kOwnTableMin, std::bit_ceil(count * 2u));
            const int shift = 32 - std::countr_zero(size);
            s_slots.assign(size, kEmptySlot);
            M2Element* elements = scene->m_elements.m_data;
            for (uint32_t k = 0; k < count; ++k)
            {
                const uint32_t index = list.m_data[k];
                uint32_t slot = (KeyHash(elements[index], byLights) * kSpread) >> shift;
                uint32_t key = index;
                for (;; slot = (slot + 1) & (size - 1))
                {
                    if (s_slots[slot] == kEmptySlot)
                    {
                        s_slots[slot] = index;
                        break;
                    }
                    if (SameKey(scene, index, s_slots[slot], byLights))
                    {
                        key = s_slots[slot];
                        break;
                    }
                }
                elements[index].m_doodadKey = key;
            }
        }
    }

    void ListParticles(CM2Scene* scene, Frame& frame)
    {
        uint32_t elements = scene->m_elements.m_count;
        while (scene->m_particleList)
        {
            CM2Model* model = TakeHead(scene->m_particleList, &CM2Model::m_particlePrev, &CM2Model::m_particleNext);
            if (!IsDrawable(model))
                continue;
            ListModelParticles(scene, model, elements, frame.additive);
        }
    }

    bool GatherRuns(CM2Scene* scene, Frame& frame)
    {
        TSGrowableArray_unsignedint& list = scene->m_doodadElements;
        frame.doodads = list.m_count;
        const int runs = lights::Runs();
        const bool byLights = lights::On();
        if (runs == static_cast<int>(kRunsOwnKeys))
        {
            for (uint32_t k = 0; k < list.m_count; ++k)
                scene->m_elements.m_data[list.m_data[k]].m_doodadKey = list.m_data[k];
        }
        else if (runs == static_cast<int>(kRunsClient))
        {
            KeyInClientTable(scene, byLights);
        }
        else
        {
            KeyInOwnTable(scene, byLights);
        }
        At<HeapSortFn>(off::CM2Shared::CancelAllDeferredSequences::M2HeapSort)(At<CompareFn>(off::CM2Scene::SortDoodadProxy),
                                                                              list.m_data, list.m_count, scene);

        M2Element* elements = scene->m_elements.m_data;
        uint32_t kept = 0;
        for (uint32_t first = 0; first < list.m_count;)
        {
            const uint32_t key = elements[list.m_data[first]].m_doodadKey;
            uint32_t end = first + 1;
            while (end < list.m_count && elements[list.m_data[end]].m_doodadKey == key)
                ++end;
            const uint32_t length = end - first;
            if (length >= 2)
            {
                elements[list.m_data[first]].m_count = length;
                for (uint32_t k = first; k < end; ++k)
                    list.m_data[kept++] = list.m_data[k];
                ++frame.runs;
                frame.inRuns += length;
            }
            else
            {
                const uint32_t index = list.m_data[first];
                elements[index].m_type = kTypeBatch;
                ComputeShaders(&elements[index]);
                if (!PushIndex(scene->m_passElements[kPassOpaque], index))
                    return false;
            }
            first = end;
        }
        list.m_count = kept;
        lod::NoteGroups(scene, elements, list.m_data, kept);
        return true;
    }

    void SortPasses(CM2Scene* scene, const Frame& frame)
    {
        const auto sort = At<HeapSortFn>(off::CM2Shared::CancelAllDeferredSequences::M2HeapSort);
        TSGrowableArray_unsignedint* passes = scene->m_passElements;
        sort(At<CompareFn>(off::CM2Scene::SortOpaque), passes[kPassOpaque].m_data, passes[kPassOpaque].m_count, scene);
        sort(At<CompareFn>(off::CM2Scene::SortTransparent), passes[kPassAbove].m_data, passes[kPassAbove].m_count, scene);
        sort(At<CompareFn>(off::CM2Scene::SortTransparent), passes[kPassBelow].m_data, passes[kPassBelow].m_count, scene);
        if ((scene->m_cache->m_flags & kCacheSortAdditive) && frame.additive > 1)
        {
            const auto additive = At<SortAdditiveFn>(off::CM2Scene::SortAdditiveParticleElements);
            additive(scene, nullptr, kPassAbove);
            additive(scene, nullptr, kPassBelow);
        }
    }
}
