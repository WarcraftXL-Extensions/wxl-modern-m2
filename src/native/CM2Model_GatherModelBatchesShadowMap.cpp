// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Model_GatherModelBatchesShadowMap: a model's batches that cast a shadow into the shadow map, added to one of two
// lists (CModelBatchList::Add, its batch index in its source), then its attached models' the same way.
//
// A model still loading is gathered only when it can be initialized at once (kLoadPending set, its shared model loaded
// and parsed): CM2Model::InitializeLoaded, no wait for a read. The model is then animated for the shadow pass
// (CM2Model::AnimateSM). Before the batches are sorted:
// - a static model of more than one bone whose short animation left the frame's stamp behind has its own matrix and
//   every bone matrix made a copy of its first bone's (else its triangles stretch towards the camera), the first eight
//   such models of the process logged;
// - a model linked to its character's bones (character::skinned::IsLink) takes them for this frame (Follow).
//
// A batch shown and drawn (native/BatchSelection.hpp) casts a shadow when it is neither the client's merged-layer mark
// nor a newer model's fade effect (whatever HideFadeEffects says), not marked 0x4, of the first material layer, its
// material not 0x40, either 0x80 or of blend mode 0 or 1, and not below 0.55 opaque (a NaN opacity passes). It goes to
// `textured` when its material's blend mode is not 0, else to `untextured`. The attached models are gathered through the
// client's entry point (this function once laid over it), and only when the model has at least one batch.

#include "native/Natives.hpp"

#include "character/looks/SkinnedModels.hpp"
#include "format/Newer.hpp"
#include "native/BatchSelection.hpp"

#include "wxl/Log.hpp"
#include "wxl/offsets/CM2Model.hpp"
#include "wxl/offsets/CModelBatchList.hpp"

#include <atomic>
#include <cstdint>

namespace wxl_modern_m2::native
{
    namespace
    {
        using namespace client;
        namespace off = ::wxl::offsets;

        constexpr uint32_t kSharedLoaded = 0x1 | 0x2; ///< CM2Shared::m_flags: read and parsed
        constexpr uint8_t kNoShadow = 0x4;            ///< M2Batch::m_flags: casts no shadow
        constexpr uint16_t kMaterialNoShadow = 0x40;  ///< M2Material::m_flags: casts no shadow
        constexpr uint16_t kMaterialCutOut = 0x80;    ///< M2Material::m_flags: blended, yet shadowed as cut out
        constexpr uint16_t kMostShadowedBlend = 1;    ///< M2Material::m_blendMode: opaque (0) or alpha-keyed (1)
        constexpr uint32_t kMostStaticTold = 8;       ///< static models logged in the process's life

        using InitializeLoadedFn = decltype(&CM2Model_InitializeLoaded);
        using AnimateSMFn = void(__fastcall*)(CM2Model* self, void* edx);
        using AddFn = void(__fastcall*)(CModelBatchList* self, void* edx, CM2Model* model, uint32_t batchIndex);
        using GatherFn = decltype(&CM2Model_GatherModelBatchesShadowMap);

        std::atomic<uint32_t> g_staticTold{0};

        /// Whether a model still loading is made ready for the shadow pass: only when it can be initialized at once.
        bool Ready(CM2Model* self)
        {
            if (self->m_fFlags & batches::kReady)
                return true;
            if (!(self->m_flags & batches::kLoadPending) || (self->m_shared->m_flags & kSharedLoaded) != kSharedLoaded)
                return false;
            reinterpret_cast<InitializeLoadedFn>(off::CM2Model::InitializeLoaded)(self, nullptr);
            return true;
        }

        /// A static model of more than one bone the short animation left behind this frame: its own matrix and every
        /// bone matrix its first bone's.
        void AlignStaticBones(CM2Model* self)
        {
            const CM2Scene* scene = self->m_scene;
            C44Matrix* bones = self->m_boneMatrices;
            const CM2Shared* shared = self->m_shared;
            if (!scene || !bones || !shared || !shared->m_data || self->m_frameStamp == scene->m_frameStamp)
                return;
            const uint32_t count = shared->m_data->m_bones.m_count;
            if (count <= 1)
                return;
            const C44Matrix first = bones[0];
            self->m_matrixF4 = first;
            for (uint32_t i = 1; i < count; ++i)
                bones[i] = first;
            // The count stops a few past the limit (one per thread at most): it never wraps.
            if (g_staticTold.load(std::memory_order_relaxed) < kMostStaticTold &&
                g_staticTold.fetch_add(1, std::memory_order_relaxed) < kMostStaticTold)
                wxl::Log::Info("{}: static model's {} bones aligned on its first for the shadow pass",
                               static_cast<const char*>(shared->m_fileName), count);
        }

        /// Whether a batch shown casts a shadow, and its material.
        bool CastsShadow(const CM2Model* self, const M2Batch& batch, const M2Material*& material)
        {
            const M2Data& data = *self->m_shared->m_data;
            if (format::MergedLayer(data, batch.m_shader) || format::NewerFade(data, batch.m_shader))
                return false;
            if ((batch.m_flags & kNoShadow) || batch.m_materialLayer != 0)
                return false;
            material = &reinterpret_cast<const M2Material*>(static_cast<uintptr_t>(data.m_materials.m_offset))[batch.m_materialIndex];
            if (material->m_flags & kMaterialNoShadow)
                return false;
            if (!(material->m_flags & kMaterialCutOut) && material->m_blendMode > kMostShadowedBlend)
                return false;
            return !(batches::Opacity(self, batch) < batches::kShadowAlpha); // a NaN opacity passes, as in the client
        }
    }

    void __fastcall CM2Model_GatherModelBatchesShadowMap(CM2Model* self, void* /*edx*/, CModelBatchList& untextured,
                                                         CModelBatchList& textured)
    {
        if (!Ready(self))
            return;
        reinterpret_cast<AnimateSMFn>(off::CM2Model::AnimateSM)(self, nullptr);
        AlignStaticBones(self);
        if (self->m_attachParent && character::skinned::IsLink(self->m_attachmentId))
            character::skinned::Follow(self, self->m_attachParent);

        const auto add = reinterpret_cast<AddFn>(off::CModelBatchList::Add);
        const batches::Source source = batches::SourceOf(self);
        for (uint32_t i = 0; i < source.count; ++i)
        {
            const M2Batch& batch = source.batches[i];
            const M2Material* material = nullptr;
            if (batches::Shown(self, source, batch) && CastsShadow(self, batch, material))
                add(material->m_blendMode != 0 ? &textured : &untextured, nullptr, self, i);
        }
        if (source.count == 0)
            return;
        const auto gather = reinterpret_cast<GatherFn>(off::CM2Model::GatherModelBatchesShadowMap);
        for (CM2Model* child = self->m_attachList; child; child = child->m_attachNext)
            gather(child, nullptr, untextured, textured);
    }
}
