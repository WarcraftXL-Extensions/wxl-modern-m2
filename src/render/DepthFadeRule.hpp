// SPDX-License-Identifier: GPL-3.0-or-later
// The depth fade's rules, device-free (tests/DepthFadeTest.cpp): which batch is faded and how its colour and alpha go,
// which of our pixel families draws it, and its twin's programs.

#pragma once

#include "render/BlendModes.hpp"
#include "render/Combiner.hpp"
#include "render/Twin.hpp"

#include <cstdint>
#include <cstring>

namespace wxl_modern_m2::render::depthfade
{
    /// Why a blended batch is drawn without the fade (counted, told in the minute's line).
    enum class Skip : uint8_t
    {
        Pass0,          ///< drawn in the opaque pass (CM2Scene::Draw(0)): the world's depth is not whole yet
        Opaque,         ///< its blend state draws opaque or alpha-keyed
        WritesDepth,    ///< its material writes the depth (flag 0x10 clear): reading the bound depth would read its own
        NoColour,       ///< drawn without colour (element flag 1)
        NotWorld,       ///< an interface model, or outside the world pass
        NoDepth,        ///< wxl.scene has no readable depth (multisampling, no INTZ, not installed)
        NoTwin,         ///< no program of ours for its effect (a fade twin, a combiner or vertex program we lack)
        SlotBusy,       ///< sampler 13 held by a texture the client has not sent
        ModelKind,      ///< its model's kind is not one DepthFadeModels fades (a worn item, a character, a creature...)
        Attached,       ///< its model is attached to another (DepthFadeAttached off)
        Count
    };

    /// How the fade goes into the pixel (ModelPixel.hlsl's DepthFade.zw and DepthNeutral): the share of it the alpha
    /// takes, the share the colour takes, and the colour it goes toward.
    struct Kind
    {
        bool fades = false;
        float alpha = 0.0f, colour = 0.0f, neutral = 0.0f;
    };

    /// The device blend state a material's blend mode draws with in a pass (CM2SceneRender::SetupMaterial reads it from
    /// the blend mode table, render/BlendModes.hpp, which modes 7 and on reach too).
    inline uint32_t StateOf(uint32_t pass, uint32_t mode, bool premultipliedState)
    {
        if (mode < blend::kStockColumns)
            return blend::kStockRows[pass < blend::kStockRows.size() ? pass : blend::kStockRows.size() - 1][mode];
        return mode == blend::kModePremultiplied ? (premultipliedState ? blend::kStatePremultiplied : blend::kStateAdd) : blend::kStateAlpha;
    }

    /// The fade's kind for a device blend state (EGxBlend: CGxDeviceD3d::s_srcBlend / s_dstBlend, render/BlendStates.cpp).
    /// Retail scales the alpha (12.1.7 combiners_mod 1008, line 370) and, for its additive blend, the colour too (line 402);
    /// here the colour goes to the blend's neutral value where the client's factors ignore the alpha (chosen for the
    /// modulations: retail's leave their colour, which with the client's DestColor factors would show no fade at all).
    inline Kind KindOf(uint32_t state)
    {
        switch (state) {
        case 2: return {true, 1.0f, 0.0f, 0.0f};     // Alpha: SrcAlpha, InvSrcAlpha
        case 3: return {true, 1.0f, 0.0f, 0.0f};     // Add: SrcAlpha, One
        case 4: return {true, 1.0f, 1.0f, 1.0f};     // Mod: DestColor, Zero -> white
        case 5: return {true, 1.0f, 1.0f, 0.5f};     // Mod2x: DestColor, SrcColor -> grey
        case 10: return {true, 1.0f, 1.0f, 0.0f};    // NoAlphaAdd: One, One -> black
        case 13: return {true, 1.0f, 1.0f, 0.0f};    // premultiplied alpha: One, InvSrcAlpha (colour and alpha)
        default: return {};                          // Opaque, AlphaKey and the rest
        }
    }

    /// A model's kind, by the first folder of its file name (the client's own path, any case, '\\' or '/').
    enum class ModelKind : uint8_t
    {
        Spell,       ///< spells\ (spell visuals' models: auras, ground sheets, missiles)
        Particle,    ///< particles\ (the client's own effect models)
        World,       ///< world\ (map doodads, their glows, smoke, fog sheets)
        Item,        ///< item\ (worn items: weapons, armour, capes)
        Character,   ///< character\ (player bodies)
        Creature,    ///< creature\ (creatures, mounts)
        Other
    };

    inline ModelKind KindOfModel(const char* file)
    {
        if (!file)
            return ModelKind::Other;
        auto starts = [file](const char* folder) {
            size_t k = 0;
            for (; folder[k]; ++k) {
                const char c = file[k];
                if (!c || static_cast<char>(c >= 'A' && c <= 'Z' ? c + 32 : c) != folder[k])
                    return false;
            }
            return file[k] == '\\' || file[k] == '/';
        };
        if (starts("spells"))
            return ModelKind::Spell;
        if (starts("particles"))
            return ModelKind::Particle;
        if (starts("world"))
            return ModelKind::World;
        if (starts("item"))
            return ModelKind::Item;
        if (starts("character"))
            return ModelKind::Character;
        if (starts("creature"))
            return ModelKind::Creature;
        return ModelKind::Other;
    }

    /// Whether DepthFadeModels fades a model of this kind (no field of the data tells retail's batches apart):
    /// 0 every model; 1 spells, particles and the world's doodads; 2 spells and particles.
    inline bool ModelFaded(int mode, ModelKind kind)
    {
        if (mode <= 0)
            return true;
        if (kind == ModelKind::Spell || kind == ModelKind::Particle)
            return true;
        return mode == 1 && kind == ModelKind::World;
    }

    /// Whether a batch of material flags `materialFlags`, drawn in `pass` with element flags `elementFlags`, may be faded;
    /// `skip` says why not. The state's kind decides the rest.
    inline bool Eligible(uint32_t pass, uint32_t materialFlags, uint32_t elementFlags, uint32_t state, Skip& skip)
    {
        if (pass == 0)
            return skip = Skip::Pass0, false;
        if (!KindOf(state).fades)
            return skip = Skip::Opaque, false;
        if (elementFlags & 1)
            return skip = Skip::NoColour, false;
        if (!(materialFlags & 0x10))
            return skip = Skip::WritesDepth, false;
        return true;
    }

    /// The texture coordinate sets a model vertex program writes before its view position: the client's Diffuse_<a>
    /// and Diffuse_<a>_<b> (3.3.5 vertex\vs_3_0: T1, T2, Env; T1_T2, T1_Env, Env_T2, Env_Env) and our edge-fade ones
    /// (WxlModelEdgeFade_T1, _T1_T2, _T1_ENV, WxlModelDiffuse_T1_T1) write one set a part; 0 for any other.
    inline uint32_t ViewSetsOf(const char* family)
    {
        if (!family)
            return 0;
        const char* rest = nullptr;
        if (std::strncmp(family, "Diffuse_", 8) == 0)
            rest = family + 8;
        else if (std::strncmp(family, "WxlModelEdgeFade_", 17) == 0)
            rest = family + 17;
        else if (std::strncmp(family, "WxlModelDiffuse_", 16) == 0)
            rest = family + 16;   // WxlModelDiffuse_T1_T1 (effect 6: ModelFade.hlsl kind 3, two sets)
        if (!rest || !*rest)
            return 0;
        uint32_t parts = 1;
        for (const char* p = rest; *p; ++p)
            parts += *p == '_';
        return parts <= 2 ? parts : 0;
    }

    /// The part of a pixel family's name after its prefix: the client's Combiners_<x>, or our level cross-fade's
    /// WxlModelFade_<x> (lod/Effects.cpp's twins of the client's combiners); null for any other; *fading tells which.
    inline const char* CombinerPart(const char* pixel, bool* fading = nullptr)
    {
        if (fading)
            *fading = false;
        if (!pixel)
            return nullptr;
        if (std::strncmp(pixel, "Combiners_", 10) == 0)
            return pixel + 10;
        if (std::strncmp(pixel, "WxlModelFade_", 13) == 0) {
            if (fading)
                *fading = true;
            return pixel + 13;
        }
        return nullptr;
    }

    /// Whether a combiner's name (Combiners_<x> or WxlModelFade_<x>) reads two textures: its <x> has two parts
    /// (ModelPixel.hlsl, TWO).
    inline bool TwoTextures(const char* combiner)
    {
        const char* part = CombinerPart(combiner);
        return part && std::strchr(part, '_') != nullptr;
    }

    /// Our family for a pixel family and the coordinate sets of the vertex program it is paired with: WxlModelDepth_<x> (the
    /// view position after the combiner's own sets), WxlModelDepthV2_<x> for a one-texture combiner after a two-set
    /// program; false for a two-texture combiner after a one-set program (no texture coordinates for its second texture).
    /// The client's combiner and our cross-fade's copy of it (WxlModelFade_<x>) take the same family: it carries the
    /// cross-fade's test too, its row at c15 (zeros outside a cross-fade).
    inline bool FamilyFor(const char* combiner, uint32_t viewSets, char (&out)[96])
    {
        out[0] = 0;
        const char* part = CombinerPart(combiner);
        if (!part || !*part || (viewSets != 1 && viewSets != 2))
            return false;
        const bool two = TwoTextures(combiner);
        if (two && viewSets == 1)
            return false;
        const char* prefix = viewSets == 2 && !two ? "WxlModelDepthV2_" : "WxlModelDepth_";
        const size_t a = std::strlen(prefix), b = std::strlen(part);
        if (a + b >= sizeof out)
            return false;
        std::memcpy(out, prefix, a);
        std::memcpy(out + a, part, b + 1);
        return true;
    }

    /// The vertex permutation a twin draws for the client's `k` (vertex = lit + 2 * (lights + 5 * (influences + 3 *
    /// shadow)), CM2Scene::ComputeElementShaders 0x0081F1D0): its shadow-1 copy when shadow is 0, the programs that write
    /// the view position after the coordinates (the others write it already).
    inline uint32_t ViewPermutation(uint32_t k) { return k < 30 ? k + 30 : k; }

    /// `twin` made from `effect` with `pixels` (16 programs): its pass, its vertex programs by ViewPermutation, each program
    /// it names held once more (render/Twin.hpp). False (nothing held) when a permutation it needs is missing.
    inline bool CopyDepthTwin(client::CShaderEffect& twin, const client::CShaderEffect& effect, void* const* pixels)
    {
        constexpr uint32_t kVertex = sizeof effect.m_vertexShaders / sizeof effect.m_vertexShaders[0];
        for (uint32_t k = 0; k < kVertex; ++k)
            if (effect.m_vertexShaders[k] && !effect.m_vertexShaders[ViewPermutation(k)])
                return false;
        twin.m_fixedFuncPassCount = effect.m_fixedFuncPassCount;
        std::memcpy(twin.m_colorOps, effect.m_colorOps, sizeof twin.m_colorOps);
        std::memcpy(twin.m_alphaOps, effect.m_alphaOps, sizeof twin.m_alphaOps);
        for (uint32_t k = 0; k < kVertex; ++k)
            twin.m_vertexShaders[k] = effect.m_vertexShaders[k] ? effect.m_vertexShaders[ViewPermutation(k)] : nullptr;
        for (uint32_t k = 0; k < 16; ++k)
            twin.m_pixelShaders[k] = static_cast<client::CGxShader*>(pixels[k]);
        for (client::CGxShader* s : twin.m_vertexShaders)
            if (s)
                ++render::fadetwin::Holders(s);
        for (client::CGxShader* s : twin.m_pixelShaders)
            if (s)
                ++render::fadetwin::Holders(s);
        return true;
    }
}
