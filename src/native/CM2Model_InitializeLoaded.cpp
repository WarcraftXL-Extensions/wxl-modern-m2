// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Model::InitializeLoaded: newer particles and cameras at their layout.

// baseline: gen/CM2Model_InitializeLoaded.gen.cpp 0x923216584a209415

#include "native/CM2Model_InitializeLoaded.hpp"
#include "character/looks/FaceBones.hpp"

namespace wxl_modern_m2::native
{
    using namespace wxl_modern_m2::gen;
    using namespace detail;

    // CM2Model::InitializeLoaded, Wow.exe 0x00832EA0 (thiscall).
    int32_t __fastcall CM2Model_InitializeLoaded(CM2Model* self, void* /* edx */)
    {
        CM2Shared* shared = self->m_shared;

        if (!(shared->m_flags & 1) || !(shared->m_flags & 2)) {
            return 1;
        }

        M2Data* data = shared->m_data;
        M2SkinProfile* skin = shared->m_skinData;
        uint32_t emitterBytes = 0;

        for (uint32_t i = 0; i < data->m_particles.m_count; i++) {
            switch (M2Array_M2Particle_operator(&(data->m_particles), i).m_emitterType) {
                case 1:
                    emitterBytes += sizeof(CPlaneParticleEmitter);
                    break;

                case 2:
                    emitterBytes += sizeof(CSphereParticleEmitter);
                    break;

                case 3:
                    emitterBytes += sizeof(CSplineParticleEmitter);
                    break;
            }
        }

        uint32_t ribbonCount = data->m_ribbons.m_count;
        uint32_t ribbonOffset = skin->m_skinSections.m_count * sizeof(uint32_t)
            + data->m_textures.m_count * sizeof(CTexture*)
            + data->m_loops.m_count * sizeof(int32_t)
            + data->m_bones.m_count * sizeof(M2ModelBone)
            + data->m_particles.m_count * (sizeof(M2ModelParticle) + sizeof(CParticleEmitter2*))
            + data->m_lights.m_count * sizeof(M2ModelLight)
            + data->m_textureWeights.m_count * sizeof(M2ModelTrack_float)
            + data->m_attachments.m_count * sizeof(M2ModelTrack_unsignedchar)
            + ribbonCount * (sizeof(M2ModelRibbon) + sizeof(CRibbonEmitter*))
            + data->m_colors.m_count * sizeof(M2ModelColor)
            + data->m_textureTransforms.m_count * sizeof(M2ModelTextureTransform)
            + data->m_cameras.m_count * sizeof(M2ModelCamera);
        uint32_t emitterOffset = ribbonOffset + ribbonCount * sizeof(CRibbonEmitter);

        uint8_t* memory = static_cast<uint8_t*>(stock::SMemAlloc(emitterBytes + emitterOffset, ".\\M2Model.cpp", 0, 0));

        if (!memory) {
            return 0;
        }

        uint8_t* cursor = memory;

        if (!InitRecords(self, data, skin, cursor)) {
            return 0;
        }

        InitExtras(self, data, memory, ribbonOffset, emitterOffset, cursor);

        uint32_t optimize = 0;

        if (self->m_shared->m_maxInstances > 1 && (!self->m_model30 || (self->m_model30->m_fFlags & 0x10))) {
            optimize = 1;
        }

        CM2Model* source = self->m_model30;
        self->m_fFlags = (self->m_fFlags & ~0x10u) | (optimize << 4);

        if (source) {
            // A copy of a retail character's model (character/looks/FaceBones.hpp): its source's bone pose, while the
            // source is held.
            character::face::Copied(self, source);

            if (source->m_refCount-- == 1) {
                CM2ModelHeap_Delete(stock::g_modelPool, source);
            }

            self->m_model30 = nullptr;
        }

        CM2Model** link = &self->m_attachList;

        while (*link) {
            CM2Model* child = *link;
            uint32_t id = child->m_attachmentId;
            M2Data* current = self->m_shared->m_data;
            uint16_t index = id < current->m_attachmentIndicesById.m_count ? M2Array_unsigned_short_operator(&(current->m_attachmentIndicesById), id) : 0xFFFF;

            // A character's skinned model the client copied with it has no attachment of its id: kept at the root.
            if (index == 0xFFFF && !(child->m_fFlags & 0x40000) && character::face::KeepCopiedChild(id)) {
                child->m_fFlags |= 0x40000;
            }

            if (index != 0xFFFF || (child->m_fFlags & 0x40000)) {
                child->m_attachmentIndex = index;
                link = &(*link)->m_attachNext;
            } else {
                stock::CM2Model_DetachFromParent(child, nullptr);
            }
        }

        CM2Shared* currentShared = self->m_shared;
        M2Data* currentData = currentShared->m_data;

        if (currentData->m_bones.m_count == 1 && currentData->m_sequences.m_count == 1) {
            uint32_t boneFlags = M2Array_M2CompBone_operator(&(currentData->m_bones), 0).m_flags;

            if (!(boneFlags & 0x280) && !(boneFlags & 0x78) && !currentData->m_lights.m_count && !currentData->m_cameras.m_count && !currentData->m_ribbons.m_count && !currentData->m_particles.m_count && !currentData->m_colors.m_count) {
                self->m_fFlags |= 0x1000;
            }
        }

        self->m_fFlags = (self->m_fFlags & 0xFFFFF7FC) | 0x801;

        M2SequenceFallback fallback;
        uint16_t standId = stock::CM2Model_SequenceFallbackById(self, nullptr, &fallback, 0)->m_id;

        if (!(self->m_fFlags & 1)) {
            CM2Model_WaitForLoad(self, nullptr);
        }

        uint32_t sequenceId = stock::CM2Model_HasSequence(self, nullptr, self->m_shared->m_data, standId) ? 0 : M2Array_M2Sequence_operator(&(data->m_sequences), 0).m_id;
        stock::CM2Model_SetBoneSequence(self, nullptr, 0xFFFFFFFF, sequenceId, 0xFFFFFFFF, 0, 1.0f, 0, 1);

        if (self->m_sequenceCallback || data->m_sequences.m_count > 1 || (self->m_eventCallback && data->m_events.m_count)) {
            self->m_fFlags |= 0x400000;
        }

        uint32_t time = self->m_scene->m_time;

        while (self->m_modelCallList) {
            CM2ModelCall* call = self->m_modelCallList;
            self->m_scene->m_time = call->m_time;

            switch (call->m_type) {
                case 0:
                    stock::CM2Model_ReplaceTexture(self, nullptr, call->m_args[0], reinterpret_cast<CTexture*>(call->m_args[1]));
                    break;

                case 1:
                    stock::CM2Model_SetGeometryVisible(self, nullptr, call->m_args[0], call->m_args[1], call->m_args[2]);
                    break;

                case 2:
                    stock::CM2Model_SetGeosetVisibilityRange(self, nullptr, call->m_args[0], call->m_args[1], call->m_args[2]);
                    break;

                case 3:
                    stock::CM2Model_OptimizeVisibleGeometry(self, nullptr);
                    break;

                case 4:
                    stock::CM2Model_SetBoneFlags(self, nullptr, call->m_args[0], call->m_args[1], call->m_args[2]);
                    break;

                case 5:
                    stock::CM2Model_SetBoneSequence(self, nullptr, call->m_args[0], call->m_args[1], call->m_args[2], call->m_args[3], *reinterpret_cast<float*>(&call->m_args[4]), call->m_args[5], call->m_args[6]);
                    break;

                case 6:
                    stock::CM2Model_UnsetBoneSequence(self, nullptr, call->m_args[0], call->m_args[1], call->m_args[2]);
                    break;

                case 7:
                    stock::CM2Model_SetBoneSequenceTime(self, nullptr, call->m_args[0], call->m_args[1]);
                    break;

                case 8:
                    stock::CM2Model_SetBoneSequenceSpeed(self, nullptr, call->m_args[0], *reinterpret_cast<float*>(&call->m_args[1]));
                    break;

                case 9:
                    stock::CM2Model_SetBoneProceduralTransform(self, nullptr, call->m_args[0], *reinterpret_cast<C44Matrix*>(&call->m_args[1]));
                    break;

                case 10:
                    stock::CM2Model_SetLightEnabled(self, nullptr, call->m_args[0], call->m_args[1]);
                    break;

                case 11:
                    stock::CM2Model_ReplaceParticleColor(self, nullptr, call->m_args[0], *reinterpret_cast<CImVector*>(&call->m_args[1]), *reinterpret_cast<CImVector*>(&call->m_args[2]), *reinterpret_cast<CImVector*>(&call->m_args[3]));
                    break;

                case 12:
                    stock::CM2Model_SetEmittersEnabled(self, nullptr, call->m_args[0]);
                    break;

                case 13:
                    stock::CM2Model_SetRibbonsEnabled(self, nullptr, call->m_args[0]);
                    break;

                case 14:
                    stock::CM2Model_LoadSequence(self, nullptr, call->m_args[0]);
                    break;
            }

            self->m_modelCallList = call->m_next;

            if (!call->m_type && call->m_args[1]) {
                stock::HandleClose(reinterpret_cast<HOBJECT__ *>(call->m_args[1]));
            }

            [&](void* wxl_d) { if (wxl_d) stock::SMemFree(wxl_d, "delete", -1, 0); }(call);
        }

        self->m_scene->m_time = time;
        stock::CM2Model_UpdateLoaded(self, nullptr);
        self->m_fFlags &= ~0x800u;
        // A retail character's face asked while the model loaded (character/looks/FaceBones.hpp): its bones exist now.
        character::face::ModelLoaded(self);
        return 1;
    }
}
