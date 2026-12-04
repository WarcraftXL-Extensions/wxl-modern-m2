// SPDX-License-Identifier: GPL-3.0-or-later
// The records a newer model lays out otherwise, as the natives that read them take them: particles at their
// stride, cameras read into the client's camera layout, sequences' two blend times.

#pragma once

#include "bind/FileNames.hpp"
#include "bind/ModelExtras.hpp"
#include "native/Newer.hpp"
#include "render/BlendModes.hpp"

#include <cmath>
#include <cstddef>
#include <cstring>

namespace wxl_modern_m2::native
{
    /// The block a header array belongs to (the arrays are members of the MD20 header).
    template <class Array>
    const gen::M2Data& BlockOf(const Array* array, size_t member)
    {
        return *reinterpret_cast<const gen::M2Data*>(reinterpret_cast<const uint8_t*>(array) - member);
    }

    /// A model's particle stride: a newer block's 0x1EC, the client's own 0x1DC.
    inline uint32_t ParticleStrideOf(const gen::M2Array_M2Particle* particles)
    {
        const gen::M2Data& data = BlockOf(particles, offsetof(gen::M2Data, m_particles));
        return data.m_version >= kFirstNewer ? kParticleStride : static_cast<uint32_t>(sizeof(gen::M2Particle));
    }

    /// Particle i of a header's particles, at the model's stride.
    inline gen::M2Particle& ParticleAt(gen::M2Array_M2Particle* particles, uint32_t i)
    {
        auto* first = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(particles->m_offset));
        return *reinterpret_cast<gen::M2Particle*>(first + static_cast<size_t>(ParticleStrideOf(particles)) * i);
    }

    /// The default field of view of a newer camera without a key (the client's own fixed value range is (0, pi)).
    inline constexpr float kDefaultFov = 0.785398f;

    /// Camera i as the client's record: the client's own as it lies; a newer one (0x74, its field of view a track at
    /// the end) read into `local`, its field of view the track's first key. Its tracks keep pointing at the file.
    inline gen::M2Camera* CameraAt(const gen::CM2Shared* shared, gen::M2Data* data, uint32_t i, gen::M2Camera& local)
    {
        auto* first = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(data->m_cameras.m_offset));
        if (data->m_version < kFirstNewer)
            return reinterpret_cast<gen::M2Camera*>(first) + i;
        const uint8_t* rec = first + static_cast<size_t>(kCameraStride) * i;
        std::memcpy(&local.m_type, rec + 0x00, 4);
        std::memcpy(&local.m_farClip, rec + 0x04, 4);
        std::memcpy(&local.m_nearClip, rec + 0x08, 4);
        std::memcpy(&local.m_positions, rec + kCameraTracks[0], sizeof local.m_positions);
        std::memcpy(&local.m_positionBase, rec + 0x20, sizeof local.m_positionBase);
        std::memcpy(&local.m_targetPositions, rec + kCameraTracks[1], sizeof local.m_targetPositions);
        std::memcpy(&local.m_targetPositionBase, rec + 0x40, sizeof local.m_targetPositionBase);
        std::memcpy(&local.m_roll, rec + kCameraTracks[2], sizeof local.m_roll);
        // The fov track's first key (a spline key: value, then its tangents).
        gen::M2Track_M2SplineKey_float fov;
        std::memcpy(&fov, rec + kCameraFovTrack, sizeof fov);
        local.m_fieldOfView = kDefaultFov;
        bool keyed = false;
        if (fov.m_sequenceKeys.m_count)
        {
            const auto* inner = reinterpret_cast<const uint32_t*>(static_cast<uintptr_t>(fov.m_sequenceKeys.m_offset));
            if (inner[0] && inner[1])
                std::memcpy(&local.m_fieldOfView, reinterpret_cast<const void*>(static_cast<uintptr_t>(inner[1])), 4), keyed = true;
        }
        if (!keyed)
            if (bind::ModelSide* side = Newer(shared))
                NoteOnce(*side, bind::kNoteCameraFov, shared->m_fileName, "a camera without a field of view key takes 45 degrees");
        return &local;
    }

    /// Particle i's extras, or null (the client's models, or a particle that needs none).
    inline const bind::ParticleExtra* ExtraOf(const gen::CM2Shared* shared, uint32_t i)
    {
        const bind::ModelSide* side = Newer(shared);
        return side && side->extras && i < side->extras->particles ? &side->extras->particle[i] : nullptr;
    }

    /// The gravity track the client animates: compressed keys read as its gravity, else the record's own.
    inline gen::M2Track_float& GravityTrack(const gen::CM2Shared* shared, uint32_t i, gen::M2Particle& record)
    {
        const bind::ParticleExtra* e = ExtraOf(shared, i);
        return e && e->compressedGravity ? const_cast<gen::M2Track_float&>(e->gravity) : record.m_gravityTrack;
    }

    /// Whether particle i's source height comes from its EXP2/EXPT entry (its record's track is then not used).
    inline bool OwnZSource(const gen::CM2Shared* shared, uint32_t i)
    {
        const bind::ParticleExtra* e = ExtraOf(shared, i);
        return e && e->hasZSource;
    }

    /// The texture a particle draws: a newer multi-texture particle's first (5 bits each), within the model's.
    inline uint32_t ParticleTexture(const gen::CM2Shared* shared, const gen::M2Particle& p)
    {
        bind::ModelSide* side = Newer(shared);
        if (!side)
            return p.m_textureIndex;
        uint32_t index = p.m_textureIndex;
        if (p.m_flags & 0x10000000)
        {
            NoteOnce(*side, bind::kNoteMultiTexture, shared->m_fileName,
                     g_switches.multiTextureParticles
                         ? "particles of several textures draw them combined as retail (MultiTextureParticles), their first alone where our programs are missing"
                         : "particles of several textures draw with their first (MultiTextureParticles off)");
            index &= 0x1F;
        }
        return index < shared->m_data->m_textures.m_count ? index : 0;
    }

    /// Whether a particle record is a refraction emitter: flag 0x100000 without the multi-texture flag 0x10000000
    /// (documented as ParticleType 3, drawn with the Particle_Refraction shader, forced unlit, skipped while the camera
    /// is submerged, ignored with Multitexture). Its texture is a distortion map (the ripples'
    /// 8fx_ambient_waterfall_ripple01_misty_4: red the pattern, green and blue 255, alpha about 1), which retail reads
    /// to bend the scene behind the quad and never draws as colours.
    inline bool RefractionParticle(const gen::M2Particle& p) { return (p.m_flags & 0x10100000u) == 0x100000u; }

    /// Whether a newer model's refraction particle is left unemitted (RefractionParticles off): the client has no
    /// refraction program, and its plain particle draws the distortion map as flat cyan squares.
    inline bool HiddenRefraction(const gen::CM2Shared* shared, const gen::M2Particle& p)
    {
        return !g_switches.refractionParticles && RefractionParticle(p) && Newer(shared);
    }

    /// The particle blend a record's is drawn with: a newer model's 7 kept as 7 (retail's BlendAdd, One, InvSrcAlpha:
    /// the emitter keeps the premultiplied state, render/BlendModes.hpp) once render/BlendAdd.cpp's reads are in, drawn
    /// as the client's additive (4) otherwise. Whether 7 draws premultiplied or additive is ParticleBlendAdd's, read at
    /// each draw.
    inline uint8_t ParticleBlend(const gen::CM2Shared* shared, uint8_t blend)
    {
        if (blend == 7)
            if (bind::ModelSide* side = Newer(shared))
            {
                const bool own = blend::g_blendAddInstalled;
                NoteOnce(*side, bind::kNoteParticleBlend, shared->m_fileName,
                         own ? "particle blend 7 kept as retail's blend add (One, InvSrcAlpha; ParticleBlendAdd chooses at each draw)"
                             : "particle blend 7 draws as additive (the blend add reads are not in)");
                return own ? 7 : 4;
            }
        return blend;
    }

    /// The passes a ribbon's emitter is made with: one a texture for the client's models and with RibbonTextures 0 (the
    /// client's: a texture past the record's materials takes a material read past their array); a newer ribbon's
    /// textures that have a material otherwise (RibbonTextures 2 combines the others in at the draw).
    inline uint32_t RibbonLayers(const gen::CM2Shared* shared, const gen::M2Ribbon& r)
    {
        const uint32_t textures = r.m_textureIndices.m_count, materials = r.m_materialIndices.m_count;
        if (!Newer(shared) || g_switches.ribbonTextures == 0 || materials >= textures)
            return textures;
        return materials;
    }

    /// The client's shortest ribbon life (CRibbonEmitter::Initialize, Wow.exe 0x009808A0: MIN_EDGE_LIFE_SPAN 0.25 s).
    inline constexpr float kClientRibbonLife = 0.25f;

    /// A newer ribbon's life below the client's shortest, kept as the record gives it with RibbonTextures 2 (retail's
    /// shortest is not confirmed: here it keeps the record's). The emitter's edges stay counted for 0.25 s (more than
    /// enough); its life and the inverse its edges age by are the record's (0.15 s for light trails).
    inline void RibbonLifetime(const gen::CM2Shared* shared, const gen::M2Ribbon& r, gen::CRibbonEmitter& emitter)
    {
        if (!Newer(shared) || g_switches.ribbonTextures != 2 || !(r.m_edgeLifetime > 0.0f) || r.m_edgeLifetime >= kClientRibbonLife)
            return;
        emitter.m_edgeLifetime = r.m_edgeLifetime;
        emitter.m_invEdgeLifetime = 1.0f / r.m_edgeLifetime;
    }

    /// The edges a newer ribbon keeps through its life at the least (RibbonEdges). Chosen as enough for a trail drawn
    /// whole.
    inline constexpr float kRibbonEdgesPerLife = 8.0f;

    /// The edges a second a ribbon's emitter is made with. The client's emitter (CRibbonEmitter::Update, 0x00980090)
    /// adds an edge every 1 / edgesPerSecond and drops each edge whole once older than its life, and draws nothing
    /// while it holds none (CRibbonEmitter::Render 0x00980B70: read == write): a record emitting fewer than one edge a
    /// life is drawn a part of the time only. Light trails: 3 a second, life 0.15 s (0.25 s by the client's floor):
    /// drawn 44% (73%) of the frames, by a run of the client's update at 60 frames a second, hence a trail that comes
    /// and goes three times a second. Retail draws its ribbons through a spline cut at the life (12.1.7
    /// vertex\gpuribbon.bls: each vertex between two control points by a saturated fraction), whole at any rate. With
    /// RibbonEdges a newer ribbon emits at least kRibbonEdgesPerLife edges a life; the client's models and the others
    /// keep their record's rate.
    inline float RibbonEdgesPerSecond(const gen::CM2Shared* shared, const gen::M2Ribbon& r)
    {
        if (!Newer(shared) || !g_switches.ribbonEdges)
            return r.m_edgesPerSecond;
        const float life = g_switches.ribbonTextures == 2 && r.m_edgeLifetime > 0.0f && r.m_edgeLifetime < kClientRibbonLife
                               ? r.m_edgeLifetime
                               : (r.m_edgeLifetime > kClientRibbonLife ? r.m_edgeLifetime : kClientRibbonLife);
        const float least = std::ceil(kRibbonEdgesPerLife / life);
        return r.m_edgesPerSecond < least ? least : r.m_edgesPerSecond;
    }

    /// A newer particle's geometry (GPID) or recursion (RPID) model named by FileDataID, else null.
    inline const char* ParticleModel(const gen::CM2Shared* shared, const char (&tag)[5], uint32_t i, char (&out)[bind::kNameSize])
    {
        bind::ModelSide* side = Newer(shared);
        const uint32_t id = side ? IdAt(ChunkOf(*side, tag), i) : 0;
        if (!id)
            return nullptr;
        if (!bind::NameOf(id, "m2", out))
            NoteOnce(*side, bind::kNoteNames, shared->m_fileName, "a particle model FileDataID no pack names takes its fallback name");
        return out;
    }

    /// The crossfade into a sequence: a newer model's blend-out of the sequence left and blend-in of the one
    /// entered, the longer of the two (the client fades one into the other over a single time); the client's own
    /// sequence's one time.
    inline uint32_t BlendTime(const gen::M2Data& data, const gen::M2Sequence& entered, uint32_t left)
    {
        if (data.m_version < kFirstNewer)
            return entered.m_blendTime;
        const uint32_t in = entered.m_blendTime & 0xFFFF;
        if (left >= data.m_sequences.m_count)
            return in;
        const auto* sequences = reinterpret_cast<const gen::M2Sequence*>(static_cast<uintptr_t>(data.m_sequences.m_offset));
        const uint32_t out = sequences[left].m_blendTime >> 16;
        return in > out ? in : out;
    }

    /// A sequence's blend-in and blend-out times: a newer sequence's two 16-bit times, the client's one 32-bit time.
    inline uint32_t BlendIn(const gen::M2Data& data, const gen::M2Sequence& s)
    {
        return data.m_version >= kFirstNewer ? s.m_blendTime & 0xFFFF : s.m_blendTime;
    }
    inline uint32_t BlendOut(const gen::M2Data& data, const gen::M2Sequence& s)
    {
        return data.m_version >= kFirstNewer ? s.m_blendTime >> 16 : s.m_blendTime;
    }
}
