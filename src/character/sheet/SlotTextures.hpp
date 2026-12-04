// SPDX-License-Identifier: GPL-3.0-or-later
// A retail character's texture slot of several layers, composed: a slot other than the skin sheet whose recipe names
// more than one layer (ChrModelTextureLayer of the ChrModel's CharComponentTextureLayout, ChrCustomizationMaterial of
// the look's choices). In the deployed tables, the eyes (slot 19) of the 24 ChrModels: the eye colour (target 25,
// BlendMode 1) under the "Eyesight" option's blind eye (target 44, BlendMode 9: Right, Left, Neither); and the human
// woman's jewelry (slot 20: targets 27 and 28, the same file twice). The client binds one texture to a slot: before,
// the first layer alone was bound and the blind eye was never seen.
//
// The texture is composed once per list of layers (the same for every model of the same choices), on the main thread
// where the look's textures are bound (files read whole by SFile, 2 files of 23 to 45 KiB for the eyes), kept with
// its CPU copy for the device (the texture's callback, uploaded again after a Reset), never released.

#pragma once

#include "wxl/abi/Appearance.h"

#include <cstdint>
#include <vector>

namespace wxl_modern_m2::character::slots
{
    /// RetailSlotLayers, and the most textures composed (each kept for the process).
    void Configure(bool on, uint32_t maxTextures);
    bool On();

    /// The texture of a slot's layers composed in paint order (`layers` sorted by Layer), or null when it cannot be
    /// made (the reason logged once): the caller then binds the first layer as before. The texture stays the cache's:
    /// the caller binds it (CM2Model::ReplaceTexture takes its own reference) and never closes it.
    void* Composed(uint32_t chrModel, uint32_t slot, const std::vector<const WXL_TextureLayer*>& layers);

    struct Counters
    {
        uint32_t composed = 0; ///< textures made
        uint32_t bound = 0;    ///< times one was handed out
        uint32_t refused = 0;  ///< lists that could not be composed
        uint32_t latches = 0;  ///< levels handed to the device
    };
    Counters Seen();
}
