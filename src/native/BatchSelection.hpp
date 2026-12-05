// SPDX-License-Identifier: GPL-3.0-or-later
// The batch selection the native batch readers share (CM2Model_GetNumGeometryBatches, CM2Model_GetNumCombinableDoodadBatches,
// CM2Model_GetNumPrimitives, CM2Model_GatherModelBatchesShadowMap): the wait for a model still loading, the batches a model
// draws from (its optimized geometry's, or its skin's with their sections shown), and a batch's opacity this frame.

#pragma once

#include "client/Types.hpp"
#include "format/Newer.hpp"

#include <bit>
#include <cstdint>

namespace wxl_modern_m2::native::batches
{
    /// The opacity from which a batch is drawn (the float nearest 0.0001).
    inline constexpr float kDrawnAlpha = 0.0001f;
    static_assert(std::bit_cast<uint32_t>(kDrawnAlpha) == 0x38D1B717);
    /// The opacity from which a batch casts a shadow (the float nearest 0.55).
    inline constexpr float kShadowAlpha = 0.55f;
    static_assert(std::bit_cast<uint32_t>(kShadowAlpha) == 0x3F0CCCCD);

    /// CM2Model::m_fFlags: the model is ready (loaded and initialized).
    inline constexpr uint32_t kReady = 0x1;
    /// CM2Model::m_flags: the model's shared data is loaded, its own initialization pending.
    inline constexpr uint32_t kLoadPending = 0x20;

    /// A model still loading (kReady clear) made ready as far as it can be: its shared model's read waited for, at most
    /// twice (AsyncFileReadWait with m_asyncObject, read again before each call and only while not null), then
    /// CM2Model::InitializeLoaded when kLoadPending is set. Nothing for a ready model.
    void AwaitLoaded(client::CM2Model* self);

    /// The opacity of `batch` this frame: the model's alpha, times its colour's alpha when the colour index lies within
    /// the model's colours, times its texture weight when it has textures (the weight's index read from the model's
    /// weight combos, unbounded), multiplied as floats in that order.
    float Opacity(const client::CM2Model* self, const client::M2Batch& batch);

    /// The batches a model draws from: its optimized geometry's (every one shown) when it has some, else its skin's.
    struct Source
    {
        client::M2Batch* batches = nullptr;
        uint32_t count = 0;
        const client::M2SkinSection* sections = nullptr; ///< the sections the batches index (optimized or the shared copy)
        bool optimized = false;
    };
    Source SourceOf(const client::CM2Model* self);

    /// Whether the section of a batch of `source` is shown (always for the optimized geometry's batches).
    inline bool Shown(const client::CM2Model* self, const Source& source, const client::M2Batch& batch)
    {
        return source.optimized || self->m_skinSections[batch.m_skinSectionIndex] != 0;
    }

    /// Whether a shown batch is drawn this frame: not the client's merged-layer mark (format::MergedLayer: a newer
    /// model's 0x8000 is drawn), and not below kDrawnAlpha opaque (a NaN opacity passes, as in the client).
    inline bool Drawn(const client::CM2Model* self, const client::M2Batch& batch)
    {
        return !format::MergedLayer(*self->m_shared->m_data, batch.m_shader) && !(Opacity(self, batch) < kDrawnAlpha);
    }

    /// `visit(batch, index)` for each batch of `source` shown and drawn, in order.
    template <class Visit>
    void EachDrawn(const client::CM2Model* self, const Source& source, Visit&& visit)
    {
        for (uint32_t i = 0; i < source.count; ++i)
        {
            client::M2Batch& batch = source.batches[i];
            if (Shown(self, source, batch) && Drawn(self, batch))
                visit(batch, i);
        }
    }
}
