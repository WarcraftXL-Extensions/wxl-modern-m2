// SPDX-License-Identifier: GPL-3.0-or-later
// What the units of the native CM2Scene_Animate's draw list share (CM2Scene_AnimateDraw.cpp: the models;
// CM2Scene_AnimateDrawBatch.cpp: a model's batches; CM2Scene_AnimateDrawElement.cpp: the elements added and filed): the
// flags they read, a model being listed, a batch on its way to an element.

#pragma once

#include "native/CM2Scene_Animate.hpp"

#include "lod/Models.hpp"
#include "render/DrawTag.hpp"
#include "render/SceneStats.hpp"

#include <cstdint>

namespace wxl_modern_m2::native::scene::detail
{
    using namespace client;
    using render::drawtag::Role;
    namespace stats = render::scenestats;

    // CM2Model::m_fFlags.
    inline constexpr uint32_t kDrawMarks = 0x8 | 0x10000;   ///< cleared as the model leaves the draw list
    inline constexpr uint32_t kSetAside = 0x4000;           ///< not listed
    inline constexpr uint32_t kDepthSorted = 0x40;          ///< its transparent batches sorted by depth
    inline constexpr uint32_t kCallbackOpaque = 0x20;       ///< its draw callback drawn in the opaque pass
    // CM2Model::m_flags, M2Data::m_flags, M2Batch::m_flags, M2Material::m_flags.
    inline constexpr uint32_t kModelNoDepthSort = 0x1;
    inline constexpr uint32_t kDataSortByCentre = 0x10;
    inline constexpr uint8_t kBatchNearer = 0x1, kBatchFarther = 0x2, kBatchProjected = 0x4;
    inline constexpr uint16_t kMaterialNoDepthSort = 0x10;
    // M2Element::m_flags.
    inline constexpr uint32_t kElementCopy = 0x1, kElementBothSides = 0x2, kElementOptimized = 0x4;
    inline constexpr float kNearZero = 2.3841858e-7f;   ///< a direction this short (squared) is not normalized

    struct Side
    {
        bool above = false, below = false;
    };

    /// Where a model's batches come from: its optimized geometry, or its skin profile.
    struct Source
    {
        M2Batch* batches = nullptr;
        uint32_t count = 0;
        M2SkinSection* sections = nullptr;
        CShaderEffect** effects = nullptr;
        bool optimized = false;
    };

    /// One model being listed.
    struct Listing
    {
        CM2Scene* scene;
        CM2Model* model;
        const M2Data* data;
        const M2Material* materials;
        Source source;
        Side side;
        bool depthSorted;
        lod::Choice choice;
    };

    /// One batch on its way to an element.
    struct Candidate
    {
        uint32_t index = 0;              ///< its place in the source
        M2Batch* batch = nullptr;        ///< the batch drawn (a level's, or the source's)
        M2SkinSection* section = nullptr;
        M2Batch* sourceBatch = nullptr;  ///< the source's batch it stands for
        M2SkinSection* sourceSection = nullptr;
        CShaderEffect* effect = nullptr;
        uint32_t level = 0;
        Role role = Role::kNone;
        float mix = 1.0f;                ///< the tag's mix: the level's, or the dither fade's
        float fadeAlpha = 1.0f;          ///< the model's own fade the screen door keeps
        float alpha = 0.0f;
        bool transparent = false;
        bool projected = false;
        bool dithered = false;           ///< drawn by its fade twin
        bool resorted = false;           ///< listed twice (a depth-sorted model's transparent batch)
    };

    template <class T>
    T* Items(uint32_t offset)
    {
        return reinterpret_cast<T*>(static_cast<uintptr_t>(offset));
    }

    /// Batch `i` of the source in pass `pass` of the level choice; false only when an element cannot be added
    /// (CM2Scene_AnimateDrawBatch.cpp).
    bool ListBatch(const Listing& l, uint32_t pass, uint32_t i);

    /// The batch's element (twice for a depth-sorted model's transparent batch); false when it cannot be added
    /// (CM2Scene_AnimateDrawElement.cpp).
    bool AddBatch(const Listing& l, const Candidate& c, uint32_t tag);

    /// An element of the model that is neither a batch nor a particle (a ribbon, the draw callback)
    /// (CM2Scene_AnimateDrawElement.cpp).
    M2Element* AddOther(const Listing& l, int32_t type, float alpha, int32_t index, int32_t plane, uint32_t& at);
}
