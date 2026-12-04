// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Scene::Animate: the particle elements, the doodad runs and the passes' sorts.

#include "native/CM2Scene_Animate.hpp"
#include "lod/Models.hpp"
#include "bind/Newer.hpp"
#include "format/Newer.hpp"
#include "render/InstanceLights.hpp"
#include "render/SceneStats.hpp"

#include <vector>

namespace wxl_modern_m2::native::detail::scene_animate
{
    void BuildParticles(CM2Scene* self, uint32_t& elementIndex, uint32_t& additiveCount)
    {
        while (self->m_particleList) {
            CM2Model* model = self->m_particleList;
            self->m_particleList = model->m_particleNext;
            model->m_particlePrev = nullptr;
            model->m_particleNext = nullptr;

            if (!stock::CM2Model_IsDrawable(model, nullptr, 0, 0)) {
                continue;
            }

            CM2Lighting* lighting = model->m_currentLighting;
            M2Data* data = model->m_shared->m_data;
            int32_t split = lighting->m_flags & 0x20;
            const lod::Particles particleLevels = lod::ParticleLevels(self, model);

            if ((lighting->m_flags & 0x20) && (lighting->m_flags & 0x40)) {
                C3Vector center = [&] { C3Vector wxl_t; C3Vector_ctor(&wxl_t, (data->m_bounds.m_extent.t.x + data->m_bounds.m_extent.b.x) * 0.5f, (data->m_bounds.m_extent.t.y + data->m_bounds.m_extent.b.y) * 0.5f, 0.5f * (data->m_bounds.m_extent.t.z + data->m_bounds.m_extent.b.z)); return wxl_t; }();
                const C44Matrix& matrix = model->m_matrixF4;
                float radius = sqrtf(matrix.a2 * matrix.a2 + matrix.a1 * matrix.a1 + matrix.a0 * matrix.a0) * data->m_bounds.m_radius;
                C3Vector position = [&] { C3Vector wxl_r; stock::op_mul_004C21B0(&wxl_r, center, matrix); return wxl_r; }();
                const C4Plane& plane = lighting->m_liquidPlane;
                split = -radius <= plane.n.y * position.y + plane.n.z * position.z + plane.n.x * position.x + plane.d;
            }

            for (uint32_t i = 0; i < data->m_particles.m_count; i++) {
                CParticleEmitter2* emitter = model->m_particleEmitters[i];

                if (!emitter && bind::g_switches.emitterGuard) {
                    continue; // left out by AnimateParticlesMT (EmitterGuard)
                }

                if ((model->m_fFlags & 0x2000) && (emitter->m_flags & 0x200)) {
                    continue;
                }

                if (emitter->m_flags & 0x2000000) {
                    continue;
                }

                if (!model->m_particles[i].m_active) {
                    continue;
                }

                float alpha = model->m_effectiveAlpha;

                if (alpha < 0.000099999997f) {
                    continue;
                }

                M2Particle* particle = &M2Array_M2Particle_operator(&(data->m_particles), i);

                // An emitter LDV1 leaves out at the model's levels (its bone's flag): drawn at the share of the levels that
                // keep it (the element's alpha, as the client's own distance fade of a doodad), none at a level without it.
                if (particleLevels.Any() && particle->m_boneIndex < data->m_bones.m_count) {
                    const float share = particleLevels.Share(
                        reinterpret_cast<const M2CompBone*>(static_cast<uintptr_t>(data->m_bones.m_offset))[particle->m_boneIndex].m_flags);
                    alpha *= share;
                    if (alpha < 0.000099999997f) {
                        continue;
                    }
                }
                C3Vector position = [&] { C3Vector wxl_r; stock::op_mul_004C21B0(&wxl_r, particle->m_position, model->m_boneMatrices[particle->m_boneIndex]); return wxl_r; }();
                float depth = position.z * position.z + position.y * position.y + position.x * position.x;

                stock::CM2Scene_AddParticleElement(self, nullptr, emitter, model, depth, alpha, split, elementIndex, additiveCount);

                for (uint32_t j = 0; j < emitter->m_childEmitterCount; j++) {
                    stock::CM2Scene_AddParticleElement(self, nullptr, emitter->m_childEmitters[j], model, depth, alpha, split, elementIndex, additiveCount);
                }
            }
        }
    }

    void SortElements(CM2Scene* self, uint32_t additiveCount, uint32_t listedModels)
    {
        namespace ss = ::wxl_modern_m2::render::scenestats;
        uint32_t doodadCount = self->m_doodadElements.m_count;
        // InstancedRuns (render/InstanceLights.hpp): 0 no run, 1 the client's table, 2 every key met.
        namespace il = ::wxl_modern_m2::render::instancelights;
        const int runsMode = il::Runs();

        if (doodadCount > 1 && runsMode == 0) {
            // Every combinable batch its own key: each drawn alone (what one slot gave).
            for (uint32_t i = 0; i < doodadCount; i++) {
                uint32_t index = self->m_doodadElements.m_data[i];
                self->m_elements.m_data[index].m_doodadKey = index;
            }
        } else if (doodadCount > 1) {
            // MapLightInstances: a key shared only by models lit by the same point lights and the same sun and shadow
            // state, so a run's single lighting is each of its models' own.
            const bool byLights = il::On();
            const auto sameKey = [&](uint32_t index, uint32_t other, const CM2Lighting* lights) {
                return !stock::CM2Scene_SortDoodad(index, other, self) &&
                       (!byLights || (il::SameLights(lights, self->m_elements.m_data[other].m_model->m_currentLighting) &&
                                      il::SameZone(lights, self->m_elements.m_data[other].m_model->m_currentLighting)));
            };

            if (runsMode == 1) {
                // The client's own table (Wow.exe 0x00821A20): 251 slots, a key past them takes its start slot over.
                memset(stock::s_doodadHash, 0xFF, sizeof(uint32_t) * stock::kDoodadHashSlots);

                for (uint32_t i = 0; i < doodadCount; i++) {
                    uint32_t index = self->m_doodadElements.m_data[i];
                    M2Element* element = &self->m_elements.m_data[index];
                    const CM2Lighting* lights = element->m_model ? element->m_model->m_currentLighting : nullptr;
                    uint32_t start = (stock::HashDoodadElement(element) ^ (byLights ? il::LightsHash(lights) : 0u)) % stock::kDoodadHashSlots;
                    uint32_t slot = start;

                    while (true) {
                        if (++slot >= stock::kDoodadHashSlots) {
                            slot = 0;
                        }

                        uint32_t other = stock::s_doodadHash[slot];

                        if (other == 0xFFFFFFFF || slot == start) {
                            stock::s_doodadHash[slot] = index;
                            break;
                        }

                        if (sameKey(index, other, lights)) {
                            break;
                        }
                    }

                    self->m_elements.m_data[index].m_doodadKey = stock::s_doodadHash[slot];
                }
            } else {
                // A table of our own, at least twice the batches: every key keeps its slot, so every batch finds the
                // batches of its key (the client's 251 slots fill in a city, each batch then walking them all), and the
                // same runs form wherever its table has room.
                static std::vector<uint32_t> table;
                uint32_t bits = 9;

                while ((1u << bits) < doodadCount * 2) {
                    bits++;
                }

                table.assign(size_t{1} << bits, 0xFFFFFFFFu);
                const uint32_t mask = (1u << bits) - 1;

                for (uint32_t i = 0; i < doodadCount; i++) {
                    uint32_t index = self->m_doodadElements.m_data[i];
                    M2Element* element = &self->m_elements.m_data[index];
                    const CM2Lighting* lights = element->m_model ? element->m_model->m_currentLighting : nullptr;
                    uint32_t slot = ((stock::HashDoodadElement(element) ^ (byLights ? il::LightsHash(lights) : 0u)) * 0x9E3779B1u) >> (32 - bits);
                    uint32_t key = index;

                    while (true) {
                        uint32_t other = table[slot];

                        if (other == 0xFFFFFFFF) {
                            table[slot] = index;
                            break;
                        }

                        if (sameKey(index, other, lights)) {
                            key = other;
                            break;
                        }

                        slot = (slot + 1) & mask;
                    }

                    element->m_doodadKey = key;
                }
            }
        }

        stock::M2HeapSort(stock::CM2Scene_SortDoodadProxy, self->m_doodadElements.m_data, doodadCount, self);

        uint32_t out = 0;
        uint32_t batchesInRuns = 0;
        uint32_t runCount = 0;

        for (uint32_t i = 0; i < doodadCount; ) {
            uint32_t index = self->m_doodadElements.m_data[i];
            self->m_doodadElements.m_data[out++] = index;

            uint32_t j = i + 1;

            if (j < doodadCount) {
                uint32_t key = self->m_elements.m_data[index].m_doodadKey;

                do {
                    uint32_t other = self->m_doodadElements.m_data[j];

                    if (key != self->m_elements.m_data[other].m_doodadKey) {
                        break;
                    }

                    self->m_doodadElements.m_data[out++] = other;
                    j++;
                } while (j < doodadCount);
            }

            if (j - i <= 1) {
                self->m_elements.m_data[index].m_type = 0;
                stock::CM2Scene_ComputeElementShaders(&self->m_elements.m_data[index]);
                TSGrowableArray_unsigned_int_New(&(self->m_passElements[0]), index);
                out--;
                i++;
            } else {
                self->m_elements.m_data[index].m_count = j - i;
                batchesInRuns += j - i;
                runCount++;
                i = j;
            }
        }

        TSGrowableArray_unsigned_int_SetCount(&(self->m_doodadElements), out);
        lod::NoteGroups(self, self->m_elements.m_data, self->m_doodadElements.m_data, out);
        ss::Mark(ss::kRuns);

        stock::M2HeapSort(stock::CM2Scene_SortOpaque, self->m_passElements[0].m_data, self->m_passElements[0].m_count, self);
        stock::M2HeapSort(stock::CM2Scene_SortTransparent, self->m_passElements[1].m_data, self->m_passElements[1].m_count, self);
        stock::M2HeapSort(stock::CM2Scene_SortTransparent, self->m_passElements[2].m_data, self->m_passElements[2].m_count, self);

        if ((self->m_cache->m_flags & 0x80) && additiveCount > 1) {
            stock::CM2Scene_SortAdditiveParticleElements(self, nullptr, 1);
            stock::CM2Scene_SortAdditiveParticleElements(self, nullptr, 2);
        }

        ss::Mark(ss::kSorts);
        ss::End(listedModels, self->m_elements.m_count, doodadCount, runCount, batchesInRuns);
    }
}
