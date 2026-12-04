// SPDX-License-Identifier: GPL-3.0-or-later
// What the native model functions and the features above bind share about newer models: the switches they follow, the side
// of a model, its chunks, and the notes and refusals they log.

#pragma once

#include "bind/ModelSide.hpp"
#include "format/Newer.hpp"
#include "client/Types.hpp"

#include "wxl/formats/Chunks.hpp"

#include <cstdint>
#include <cstring>
#include <span>

namespace wxl_modern_m2::bind
{
    /// The settings the native functions read, set once at install.
    struct Switches
    {
        bool wideIndices = true; ///< skins past 65,535 indices draw (the wide-index hooks are in)
        bool records = true;     ///< particles and cameras are read at their newer layout (the record natives are in)
        bool hideFadeEffects = false; ///< edge-fade and depth-fade batches left undrawn (followed while the game runs)
        bool splitPalettes = true;   ///< skin sections past the device's palette split into parts that fit
        bool legacyEdgeFade = true;  ///< edge-fade batches without an EDGF record fade by the older curve (followed while the game runs)
        uint8_t projectedDecals = 2; ///< projected decals: 0 not drawn, 1 their quad, 2 projected (followed while the game runs)
        bool hideModels = false;     ///< some models are left out by name (HideModels, followed while the game runs)
        bool refractionParticles = false; ///< refraction particles drawn as plain particles (followed while the game runs)
        bool emitterGuard = true;    ///< a particle whose emitter is null left out, logged (EmitterGuard, followed while the game runs)
        bool ditherFade = true;      ///< an opaque batch faded by its model's alpha alone drawn opaque, screen-door (DitherFade, followed)
        bool unitAlphaBlend = true;  ///< a unit's alpha left to the client's blended pass, not the screen door (InvisibilityFadeBlend, followed)
        bool multiTextureParticles = true; ///< particles of several textures combined as retail (MultiTextureParticles, followed)
        bool ribbonEdges = true;     ///< newer ribbons emit enough edges to stay drawn through their life (RibbonEdges)
        uint8_t ribbonTextures = 2;  ///< newer ribbons' textures past their materials: 0 the client's, 1 left out, 2 combined (RibbonTextures)
        bool opaqueRibbonsAdditive = true; ///< newer ribbons of blend 0 with an alpha texture drawn additive (OpaqueRibbonsAdditive, followed)
        bool skeletons = true;       ///< models of a skeleton file (SKID) read with it (Skeletons)
        bool streamedSequences = true; ///< sequences of their own key files (.anim by AFID) read when played (StreamedSequences and its natives)
        bool skeletonParents = true;  ///< a skeleton's parent (SKPD) read with it, its sequences the model's too (SkeletonParents)
        float skeletonParentPivots = 0.2f; ///< how far a bone's pivot may lie from its parent skeleton's (SkeletonParentPivots)
        bool addAlphaEffects = true; ///< effects 4 and 6 drawn with retail's Combiners_Mod_AddAlpha (AddAlphaEffects, read at model load)
        bool opaqueAlphaEffects = true; ///< effect 23 drawn with retail's Combiners_Opaque_Alpha (OpaqueAlphaEffects, read at model load)
        bool firstSetEffects = true; ///< effects 5, 10, 14 and 29 read their second texture on the first set (FirstSetEffects, read at model load)
        bool newerLightAttenuation = true; ///< a newer model's point lights reach as far as their file says (NewerLightAttenuation, followed)
    };
    inline Switches g_switches;

    /// A model's particle i found with no emitter (its instance block not what its shared data says): logged, the first
    /// 16 in full with what the model and its shared model hold, the rest counted. Thread-safe (the animation workers).
    void NoteMissingEmitter(const client::CM2Model* model, uint32_t index);

    /// The particles left out so far for want of an emitter.
    long MissingEmitters();

    /// The parts of a model's file name HideModels leaves out (comma-separated, any case); empty: none.
    void SetHiddenModels(const char* parts);

    /// Whether a model is left out by HideModels, logged once per model.
    bool HiddenModel(const char* fileName);

    /// Logs once per model and mode how its projected decal batches are drawn (ProjectedDecals).
    void NoteDecal(const void* shared, const char* fileName, uint32_t mode);

    /// Whether a batch is left undrawn: a newer model's fade effect while HideFadeEffects is on.
    inline bool HiddenFade(const client::M2Data& data, uint16_t shader) { return g_switches.hideFadeEffects && format::NewerFade(data, shader); }

    /// The side of a newer model, or null for the client's own.
    inline ModelSide* Newer(const void* shared) { return FindModel(shared); }

    /// A chunk of a newer model's file (an empty span when it has none).
    inline std::span<const uint8_t> ChunkOf(const ModelSide& side, const char (&tag)[5])
    {
        wxl::formats::Chunk c;
        if (wxl::formats::Chunks(FileOf(side)).Find(wxl::formats::Tag(tag, wxl::formats::TagOrder::AsRead), c))
            return c.data;
        return {};
    }

    /// The i-th 32-bit id of an id chunk (SFID, TXID...), 0 past its end.
    inline uint32_t IdAt(std::span<const uint8_t> chunk, uint32_t i)
    {
        uint32_t v = 0;
        if (chunk.size() >= (static_cast<size_t>(i) + 1) * 4)
            std::memcpy(&v, chunk.data() + 4 * i, 4);
        return v;
    }

    /// Why the client's parse cannot take a newer model's sequences, or null: sequences streamed from .anim files
    /// while StreamedSequences is off, a skeleton file (SKID) that holds no sequences while the block has none, or
    /// tracks naming more sequences than the model has. `sequences` is where they lie (the block, or the skeleton's SKS1
    /// data, already taken into the block's array); `skeleton`: the model has a SKID.
    inline const char* NewerSequenceRefusal(const client::M2Data& data, uint32_t size, const uint8_t* sequences,
                                            uint32_t sequencesSize, bool skeleton)
    {
        if (!g_switches.streamedSequences && !format::NewerSequencesEmbedded(data, sequences, sequencesSize))
            return "its streamed sequences (.anim by FileDataID) are read with StreamedSequences on";
        if (skeleton && !data.m_sequences.m_count)
            return "it has a skeleton file (SKID, .skel) but neither it nor its MD20 block holds a sequence";
        if (format::NewerTracksPastSequences(data, size))
            return "a texture weight, colour or texture transform track names more sequences than the model has";
        return nullptr;
    }

    /// Logs a model's refusal with its reason (every time it is asked: the client asks once per shared model).
    void Refuse(const char* fileName, const char* why);

    /// Logs a note once per model (Note bits).
    void NoteOnce(ModelSide& side, uint16_t note, const char* fileName, const char* what);

    /// Logs a skin's split once per model: how many sections became how many parts, and the bytes beside.
    void NoteSplit(ModelSide& side, const char* fileName, uint32_t sections, uint32_t parts, uint32_t palette,
                   uint32_t bytes);

    /// Logs a count once per model (Note bits): `models: <file>: <count> <what>`.
    void NoteCount(ModelSide& side, uint16_t note, const char* fileName, uint32_t count, const char* what);
}
