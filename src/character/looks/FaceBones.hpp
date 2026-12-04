// SPDX-License-Identifier: GPL-3.0-or-later
// RetailFaceBones: a retail character's face shape. Its Face choice names a bone set (ChrCustomizationBoneSet through
// wxl.appearance: a .bone file and the model it belongs to); the file's matrices (character/looks/FaceBoneFile.hpp) are
// given to the model's bones as procedural transforms, which the client's own animation applies every frame and its
// own release frees. Nothing is done per frame here: a pose is written when the character's geosets are decided
// (CCharacterComponent::GeosRenderPrep, ApplyMonsterGeosets), or once its model has loaded.
//
// Without it every face of a race and sex has the model's rest shape (the texture alone differs).

#pragma once

#include "client/Types.hpp"

#include <atomic>
#include <cstdint>

namespace wxl_modern_m2::character
{
    struct Look;
}

namespace wxl_modern_m2::character::face
{
    /// RetailFaceBones (at start).
    void Configure(bool on);
    bool On();

    /// Poses `model` with the bone sets of `look` that are this model's (their ModelFileDataID names the file the
    /// model was loaded from), and puts back at rest the bones an earlier pose moved that the look does not name. A
    /// model still loading is posed when its load finishes (ModelLoaded). Main thread.
    void Apply(client::CM2Model* model, const Look& look);

    /// CM2Model::InitializeLoaded is done for `model`: the pose it waited for, if any.
    void ModelLoaded(client::CM2Model* model);

    /// A model its component gives up (CCharacterComponent::FreeComponent): no pose waits for it any more.
    void Forget(const void* model);

    /// Procedural bone products made this frame by CM2Model::AnimateMT (any thread): the posed bones' and the client's
    /// own (a vehicle's pitch), for the minute's line.
    inline std::atomic<uint64_t> g_products{0};
    inline void CountProducts(uint32_t count) { g_products.fetch_add(count, std::memory_order_relaxed); }

    /// RetailCopyLooks (at start): a copy the client makes of a retail character's model keeps its look.
    void ConfigureCopies(bool on);
    bool CopiesOn();

    /// From CM2Model::InitializeLoaded, for a model made as a copy of another (CM2Model::Initialize with a source:
    /// CM2Scene::DuplicateModel, the unit frames' portrait, the character frame, dress-up), while its source is still
    /// held: the client copies the source's geosets and textures; the bones a pose moved on the source are given
    /// the same matrices here. A source not loaded, or of no pose, leaves the copy as the client made it.
    void Copied(client::CM2Model* copy, const client::CM2Model* source);

    /// From the same place, for each child the client copied with the model (a duplicated model's children are
    /// duplicated and attached by their id): true for a skinned model of ours (character/looks/SkinnedModels.hpp), which
    /// the caller then keeps at the copy's root instead of detaching it (no attachment has its id).
    bool KeepCopiedChild(uint32_t attachmentId);

    /// Once a frame (the world scene's Animate): the minute's "face bones" and "character copies" lines.
    void Frame();
}
