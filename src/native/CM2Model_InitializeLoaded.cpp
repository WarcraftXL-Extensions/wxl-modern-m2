// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Model_InitializeLoaded: finishes a model once its shared model is parsed and its skin loaded. One block of the
// client's allocator holds the model's own states (bones, loops, skin sections, colours, textures, texture weights and
// transforms, attachments, lights, cameras, ribbons and particles, then their emitters); the bone and texture matrices
// are two 16-aligned arrays of their own. Then the model's flags are set, the model it was copied from is let go, its
// attached children are matched to its attachments (or detached), its rest sequence is set, and the calls asked while
// it was loading are replayed in order through the client's entry points. A shared model not ready yet leaves
// everything untouched (1); a failed allocation returns 0.
//
// A newer model's records are read through bind:: (particles at their stride, cameras into the client's layout); a
// retail character's face layer is told of copies and of the finished load (character::face).

#include "native/CM2Model_InitializeLoaded.hpp"
#include "native/Natives.hpp"

#include "character/looks/FaceBones.hpp"
#include "client/Types.hpp"
#include "format/Records.hpp"

#include <bit>
#include <cstdint>

namespace wxl_modern_m2::native
{
    namespace
    {
        using namespace client;
        using namespace loaded;

        /// The record counts the block is sized by.
        struct Counts
        {
            uint32_t bones, loops, sections, colors, textures, weights, transforms, attachments, lights, cameras, ribbons, particles;
        };

        Counts CountsOf(const CM2Shared& shared)
        {
            const M2Data& d = *shared.m_data;
            return {d.m_bones.m_count,       d.m_loops.m_count,           shared.m_skinData->m_skinSections.m_count,
                    d.m_colors.m_count,      d.m_textures.m_count,        d.m_textureWeights.m_count,
                    d.m_textureTransforms.m_count, d.m_attachments.m_count, d.m_lights.m_count,
                    d.m_cameras.m_count,     d.m_ribbons.m_count,         d.m_particles.m_count};
        }

        /// The block's size in 32 bits: every zone, the ribbons' emitters, then each particle's emitter by its kind.
        uint32_t BlockSize(M2Data& data, const Counts& n)
        {
            uint32_t size = n.sections * 4u + n.textures * 4u + n.loops * 4u + n.bones * uint32_t{sizeof(M2ModelBone)} +
                            n.particles * (uint32_t{sizeof(M2ModelParticle)} + 4u) + n.lights * uint32_t{sizeof(M2ModelLight)} +
                            n.weights * uint32_t{sizeof(M2ModelTrack_float)} + n.attachments * uint32_t{sizeof(M2ModelTrack_unsignedchar)} +
                            n.ribbons * (uint32_t{sizeof(M2ModelRibbon)} + 4u) + n.colors * uint32_t{sizeof(M2ModelColor)} +
                            n.transforms * uint32_t{sizeof(M2ModelTextureTransform)} + n.cameras * uint32_t{sizeof(M2ModelCamera)};
            size += n.ribbons * kRibbonEmitterSize;
            for (uint32_t i = 0; i < n.particles; ++i)
                size += EmitterSize(format::ParticleAt(&data.m_particles, i).m_emitterType);
            return size;
        }

        /// The block cut into its zones, each right after the one before; a zone of count 0 takes no room and leaves its
        /// pointer as it was. Offsets are counted in 32 bits from the block's address.
        struct Cutter
        {
            uintptr_t base;
            uint32_t used = 0;

            template <class T>
            void Zone(T*& field, uint32_t count, uint32_t itemSize)
            {
                if (!count)
                    return;
                field = reinterpret_cast<T*>(base + used);
                used += count * itemSize;
            }
            uint8_t* Here() const { return reinterpret_cast<uint8_t*>(base + used); }
        };

        /// Whether the model never moves: one bone and one sequence, the bone of none of the flags 0x280 and 0x78, and
        /// no light, camera, ribbon, particle or colour.
        bool Still(const M2Data& d)
        {
            if (d.m_bones.m_count != 1 || d.m_sequences.m_count != 1)
                return false;
            const auto* bone = reinterpret_cast<const M2CompBone*>(static_cast<uintptr_t>(d.m_bones.m_offset));
            return !(bone->m_flags & (0x280u | 0x78u)) && !d.m_lights.m_count && !d.m_cameras.m_count && !d.m_ribbons.m_count &&
                   !d.m_particles.m_count && !d.m_colors.m_count;
        }

        /// The model it was copied from: the face layer told while it is held, then released (destroyed and freed at
        /// its last reference).
        void LetGoOfSource(CM2Model* self)
        {
            CM2Model* source = self->m_model30;
            if (!source)
                return;
            character::face::Copied(self, source);
            if (--source->m_refCount == 0)
            {
                stock::ModelDtor(source, nullptr);
                stock::ObjectFree(stock::ModelPool()->m_heapId, source->m_handle);
            }
            self->m_model30 = nullptr;
        }

        /// Each attached child given its attachment's index, or detached when the model has no attachment of its id
        /// (unless it is kept at the root). A detached child leaves the list: the walk goes on from the same link.
        void MatchChildren(CM2Model* self)
        {
            const M2Data& d = *self->m_shared->m_data;
            const auto* byId = reinterpret_cast<const uint16_t*>(static_cast<uintptr_t>(d.m_attachmentIndicesById.m_offset));
            CM2Model** link = &self->m_attachList;
            for (CM2Model* child = *link; child; child = *link)
            {
                const uint16_t index = child->m_attachmentId < d.m_attachmentIndicesById.m_count ? byId[child->m_attachmentId] : uint16_t{0xFFFF};
                if (index == 0xFFFF && !(child->m_fFlags & kKeptAtRoot) && character::face::KeepCopiedChild(child->m_attachmentId))
                    child->m_fFlags |= kKeptAtRoot;
                if (index == 0xFFFF && !(child->m_fFlags & kKeptAtRoot))
                {
                    stock::DetachFromParent(child, nullptr);
                    continue;
                }
                child->m_attachmentIndex = index;
                link = &child->m_attachNext;
            }
        }

        /// The rest sequence on every bone: sequence id 0 when the model has the fallback of id 0, else its first
        /// sequence's id.
        void RestSequence(CM2Model* self)
        {
            M2SequenceFallback fallback{};
            stock::SequenceFallbackById(self, nullptr, &fallback, 0);
            M2Data* data = self->m_shared->m_data;
            const bool has = stock::HasSequence(self, nullptr, data, fallback.m_id) != 0;
            const auto* first = reinterpret_cast<const M2Sequence*>(static_cast<uintptr_t>(data->m_sequences.m_offset));
            const uint32_t sequence = has ? 0u : first->m_id;
            stock::SetBoneSequence(self, nullptr, 0xFFFFFFFFu, sequence, 0xFFFFFFFFu, 0, 1.0f, 0, 1);
        }

        /// One deferred call made at the client's entry point of its kind; a kind past 14 calls nothing.
        void Replay(CM2Model* self, const CM2ModelCall& call)
        {
            const uintptr_t* a = call.m_args;
            const auto u = [a](int i) { return static_cast<uint32_t>(a[i]); };
            const auto color = [a](int i) { return std::bit_cast<CImVector>(static_cast<uint32_t>(a[i])); };
            // The float argument of kinds 5 and 8, from the bits of its word. The client loads it on the x87 stack, which
            // quiets a signalling NaN (its quiet bit set, sign and payload kept).
            float value = 0.0f;
            if (call.m_type == 5 || call.m_type == 8)
            {
                uint32_t bits = static_cast<uint32_t>(a[call.m_type == 5 ? 4 : 1]);
                if ((bits & 0x7F800000u) == 0x7F800000u && (bits & 0x007FFFFFu) != 0)
                    bits |= 0x00400000u;
                CopyFloat(value, &bits);
            }
            switch (call.m_type)
            {
            case 0: stock::ReplaceTexture(self, nullptr, u(0), reinterpret_cast<CTexture*>(a[1])); break;
            case 1: stock::SetGeometryVisible(self, nullptr, u(0), u(1), static_cast<int32_t>(u(2))); break;
            case 2: stock::SetGeosetVisibilityRange(self, nullptr, u(0), u(1), u(2)); break;
            case 3: stock::OptimizeVisibleGeometry(self, nullptr); break;
            case 4: stock::SetBoneFlags(self, nullptr, u(0), u(1), u(2)); break;
            case 5: stock::SetBoneSequence(self, nullptr, u(0), u(1), u(2), u(3), value, u(5), u(6)); break;
            case 6: stock::UnsetBoneSequence(self, nullptr, u(0), u(1), u(2)); break;
            case 7: stock::SetBoneSequenceTime(self, nullptr, u(0), u(1)); break;
            case 8: stock::SetBoneSequenceSpeed(self, nullptr, u(0), value); break;
            case 9: stock::SetBoneProceduralTransform(self, nullptr, u(0), reinterpret_cast<const C44Matrix*>(&a[1])); break;
            case 10: stock::SetLightEnabled(self, nullptr, u(0), u(1)); break;
            case 11: stock::ReplaceParticleColor(self, nullptr, u(0), color(1), color(2), color(3)); break;
            case 12: stock::SetEmittersEnabled(self, nullptr, u(0)); break;
            case 13: stock::SetRibbonsEnabled(self, nullptr, u(0)); break;
            case 14: stock::LoadSequence(self, nullptr, u(0)); break;
            default: break;
            }
        }

        /// The calls asked while the model was loading, each at the scene time it was asked at, then freed; the scene's
        /// time put back after the last.
        void ReplayDeferred(CM2Model* self)
        {
            const uint32_t now = self->m_scene->m_time;
            while (CM2ModelCall* call = self->m_modelCallList)
            {
                self->m_scene->m_time = call->m_time;
                Replay(self, *call);
                self->m_modelCallList = call->m_next;
                if (call->m_type == 0 && call->m_args[1])
                    stock::HandleClose(reinterpret_cast<HOBJECT__*>(call->m_args[1]));
                stock::SMemFree(call, "delete", -1, 0);
            }
            self->m_scene->m_time = now;
        }
    }

    int32_t __fastcall CM2Model_InitializeLoaded(CM2Model* self, void* /*edx*/)
    {
        CM2Shared* shared = self->m_shared;
        if ((shared->m_flags & kSharedReady) != kSharedReady)
            return 1;
        M2Data& data = *shared->m_data;
        const Counts n = CountsOf(*shared);

        void* block = stock::SMemAlloc(BlockSize(data, n), kAllocFile, kBlockLine, 0);
        if (!block)
            return 0;
        Cutter cut{reinterpret_cast<uintptr_t>(block)};
        // Each group of zones pointed just before it is filled: a failed matrix array leaves the later pointers as they were.
        cut.Zone(self->m_bones, n.bones, sizeof(M2ModelBone));
        if (!FillBoneRecords(self))
            return 0;
        cut.Zone(self->m_loops, n.loops, 4);
        cut.Zone(self->m_skinSections, n.sections, 4);
        cut.Zone(self->m_colors, n.colors, sizeof(M2ModelColor));
        cut.Zone(self->m_textures, n.textures, 4);
        cut.Zone(self->m_textureWeights, n.weights, sizeof(M2ModelTrack_float));
        cut.Zone(self->m_textureTransforms, n.transforms, sizeof(M2ModelTextureTransform));
        if (!FillTrackRecords(self))
            return 0;
        cut.Zone(self->m_attachments, n.attachments, sizeof(M2ModelTrack_unsignedchar));
        cut.Zone(self->m_lights, n.lights, sizeof(M2ModelLight));
        cut.Zone(self->m_cameras, n.cameras, sizeof(M2ModelCamera));
        cut.Zone(self->m_ribbons, n.ribbons, sizeof(M2ModelRibbon));
        cut.Zone(self->m_ribbonEmitters, n.ribbons, 4);
        cut.Zone(self->m_particles, n.particles, sizeof(M2ModelParticle));
        cut.Zone(self->m_particleEmitters, n.particles, 4);
        uint8_t* ribbonRoom = cut.Here();
        cut.used += n.ribbons * kRibbonEmitterSize;
        uint8_t* particleRoom = cut.Here();

        FillOtherRecords(self);
        FillRibbons(self, ribbonRoom);
        FillParticles(self, particleRoom);

        CM2Model* source = self->m_model30;
        if (shared->m_maxInstances >= 2 && (!source || (source->m_fFlags & kInstanced)))
            self->m_fFlags |= kInstanced;
        else
            self->m_fFlags &= ~kInstanced;
        LetGoOfSource(self);
        MatchChildren(self);

        if (Still(*self->m_shared->m_data))
            self->m_fFlags |= kStill;
        self->m_fFlags = (self->m_fFlags | kInitialized | kInitializing) & ~kLoadPending;

        RestSequence(self);
        const M2Data& d = *self->m_shared->m_data;
        if (self->m_sequenceCallback || d.m_sequences.m_count > 1 || (self->m_eventCallback && d.m_events.m_count))
            self->m_fFlags |= kSequenceEvents;

        ReplayDeferred(self);
        stock::UpdateLoaded(self, nullptr);
        self->m_fFlags &= ~kInitializing;
        character::face::ModelLoaded(self);
        return 1;
    }
}
