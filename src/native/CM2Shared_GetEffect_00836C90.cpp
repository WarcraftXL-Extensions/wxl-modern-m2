// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Shared::GetEffect (batch): newer effects mapped onto the client's, an added layer or an environment map onto its nearest program,
// effect 3 and effects 4 and 6 onto retail's own (ours: programs/ModelPixel.hlsl, and programs/ModelFade.hlsl for effect 6's
// VS_Diffuse_T1_T1).

// baseline: gen/CM2Shared_GetEffect_00836C90.gen.cpp 0x1618e810384baf05

#include "bind/Newer.hpp"
#include "format/Newer.hpp"
#include "gen/Types.gen.hpp"
#include "render/EdgeFade.hpp"
#include "render/Programs.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/CM2Shared.hpp"
#include "wxl/offsets/CShaderEffect.hpp"
#include "wxl/offsets/CShaderEffectManager.hpp"

namespace wxl_modern_m2::native
{
    using namespace wxl_modern_m2::gen;

    namespace
    {
        namespace stock
        {
            inline const auto CM2Shared_GetEffect_00836600 = reinterpret_cast<CShaderEffect *(__fastcall*)(CM2Shared*, void*, uint32_t, uint16_t, uint16_t)>(::wxl::offsets::CM2Shared::GetEffect);
            inline const auto CShaderEffectManager_GetEffect = reinterpret_cast<CShaderEffect *(__cdecl*)(const char *)>(::wxl::offsets::CShaderEffectManager::GetEffect);
            inline const auto CShaderEffectManager_CreateEffect = reinterpret_cast<CShaderEffect *(__cdecl*)(const char *)>(::wxl::offsets::CShaderEffectManager::CreateEffect);
            inline const auto CShaderEffect_InitEffect = reinterpret_cast<void(__fastcall*)(CShaderEffect*, void*, const char *, const char *)>(::wxl::offsets::CShaderEffect::InitEffect);
            inline const auto CShaderEffect_InitFixedFuncPass = reinterpret_cast<void(__fastcall*)(CShaderEffect*, void*, const EGxTexOp *, const EGxTexOp *, uint32_t)>(::wxl::offsets::CShaderEffect::InitFixedFuncPass);
        }
    }

    // CM2Shared::GetEffect, Wow.exe 0x00836C90 (thiscall).
    CShaderEffect * __fastcall CM2Shared_GetEffect_00836C90(CM2Shared* self, void* /* edx */, M2Batch * batch)
    {
        CShaderEffect* effect;

        if (!(batch->m_shader & 0x8000)) {
            effect = stock::CM2Shared_GetEffect_00836600(self, nullptr, batch->m_textureCount, batch->m_shader, batch->m_textureCoordComboIndex);
        } else {
            const char* vertexShader = nullptr;
            const char* pixelShader = nullptr;
            EGxTexOp colorOp = static_cast<EGxTexOp>(0);
            EGxTexOp alphaOp = static_cast<EGxTexOp>(0);

            uint32_t effectId = batch->m_shader & 0x7FFF;
            format::StandIn standIn{};
            bool stoodIn = false;
            render::edgefade::EdgeEffect edge{};
            bool edged = false;
            bool addedLayer = false;
            bool addAlpha = false, firstSetTwice = false;
            bool opaqueAlpha = false;

            if (bind::ModelSide* side = bind::Newer(self)) {
                const uint32_t effect = effectId;
                effectId += 1;
                stoodIn = format::StandInFor(effect, standIn);

                // Effect 3 (three textures, the last one added): the client's own effect 1 with our pixel program in its place,
                // retail's Combiners_Opaque_Mod2xNA_Alpha_Add (programs/ModelPixel.hlsl), its third texture bound at stage 2 by
                // render/TextureMatrices.cpp (ThirdLayers); without our program, the client's effect 1, its third layer left out.
                if (effect == 3) {
                    effectId = 1;
                    addedLayer = programs::AddedLayerPixels();
                    if (addedLayer)
                        bind::NoteOnce(*side, bind::kNoteTextures, self->m_fileName,
                                       "effect 3 (Combiners_Opaque_Mod2xNA_Alpha_Add) drawn with retail's program, its third texture added after the light (ThirdLayers)");
                }

                // Effects 4 and 6 (retail's Combiners_Mod_AddAlpha): colour t0 + t1 * t1.a, lit, alpha t0.a (12.1.7
                // combiners_uber_2_2, case 16); the client's Mod_Add they stood in for adds t1.a to the alpha, so a batch of
                // alpha blend whose second texture is opaque drew whole. Effect 6 reads both textures on the first set
                // (VS_Diffuse_T1_T1): our vertex program, the second through its own matrix. Without our programs, the stand-in.
                if (bind::g_switches.addAlphaEffects && format::AddAlphaEffect(effect, firstSetTwice))
                    addAlpha = programs::AddAlphaPixels() && (!firstSetTwice || programs::FirstSetTwiceVertices());
                if (addAlpha) {
                    stoodIn = false;
                    bind::NoteOnce(*side, bind::kNoteEffects, self->m_fileName,
                                   "effects 4 and 6 (Combiners_Mod_AddAlpha: t0 + t1 * t1.a, alpha t0.a) drawn with retail's program, "
                                   "effect 6's textures both on the first coordinate set (AddAlphaEffects)");
                }

                // Effect 23 (retail's Combiners_Opaque_Alpha, VS_Diffuse_T1_T1: lerp(t0, t1, t1.a), both textures on the
                // first set): ours. Without our programs, the fallback (the client's Mod_Mod on Diffuse_T1_T2: its second
                // texture read at a second set the files leave at zero, black on knife_1h_stratholme_d_03).
                if (bind::g_switches.opaqueAlphaEffects && format::OpaqueAlphaEffect(effect) && programs::OpaqueAlphaPixels() &&
                    programs::FirstSetTwiceVertices()) {
                    opaqueAlpha = true;
                    bind::NoteOnce(*side, bind::kNoteEffects, self->m_fileName,
                                   "effect 23 (Combiners_Opaque_Alpha: lerp(t0, t1, t1.a), both textures on the first coordinate set) "
                                   "drawn with retail's program (OpaqueAlphaEffects)");
                }

                // Effects 5, 10, 14 and 29 (retail's VS_Diffuse_T1_T1): the stand-in's program, but our vertex program reading
                // both textures on the first set (format/Newer.hpp, FirstSetEffect). Without it, the stand-in's Diffuse_T1_T2.
                if (stoodIn && bind::g_switches.firstSetEffects && format::FirstSetEffect(effect) && programs::FirstSetTwiceVertices()) {
                    standIn.vertex = programs::kFirstSetTwiceVertex;
                    bind::NoteOnce(*side, bind::kNoteEffects, self->m_fileName,
                                   "effects 5, 10, 14 and 29 (retail's VS_Diffuse_T1_T1) drawn with their stand-in's program, both "
                                   "textures on the first coordinate set (FirstSetEffects)");
                }

                if ((effect == 3 && !addedLayer) || stoodIn) {
                    bind::NoteOnce(*side, bind::kNoteStandIn, self->m_fileName,
                                   "effects past the client's three drawn with the nearest program it has (an added layer as AddAlpha or Mod_Add, an environment map as its effect 1) until the effect step");
                } else if (effectId > 3 && !format::FadeEffect(batch->m_shader) && !addAlpha && !opaqueAlpha) {
                    bind::NoteOnce(*side, bind::kNoteEffects, self->m_fileName,
                                   "effects past the client's three draw with its fallback until the effect step");
                }

                if (format::FadeEffect(batch->m_shader)) {
                    // Ours when the effect has them and the device runs the client's shader model 3 programs (ours are paired
                    // with its pixel programs); else undrawn while HideFadeEffects is on, the fallback's when it is off.
                    edged = !bind::g_switches.hideFadeEffects && render::edgefade::EdgeEffectFor(effect, edge) && programs::DeviceRunsShaderModel3() &&
                            programs::Ensure(edge.vertex);
                    if (edged && !(batch->m_geosetIndex & 0x8)) {
                        bind::NoteOnce(*side, bind::kNoteLegacyFade, self->m_fileName,
                                       bind::g_switches.legacyEdgeFade
                                     ? "edge-fade batches without an EDGF record (fog volumes, smoke, light shafts made before it) faded edge-on by the older curve, saturate(2.7 d^2 - 0.4)"
                                     : "edge-fade batches without an EDGF record drawn without a fade while LegacyEdgeFade is off");
                    }
                    if (!edged) {
                        bind::NoteOnce(*side, bind::kNoteFadeEffects, self->m_fileName,
                                       bind::g_switches.hideFadeEffects
                                     ? "edge-fade and depth-fade batches (fog volumes, soft glows) not drawn while HideFadeEffects is on"
                                     : "an edge-fade or depth-fade batch of an effect with no program of ours (or on a device without shader model 3) drawn with the client's fallback");
                    }
                }
            }

            switch (effectId) {
                case 0:
                    return nullptr;
                case 1:
                    pixelShader = "Combiners_Opaque_Mod2xNA_Alpha";
                    vertexShader = "Diffuse_T1_Env";
                    colorOp = static_cast<EGxTexOp>(0);
                    alphaOp = static_cast<EGxTexOp>(3);
                    break;
                case 2:
                    pixelShader = "Combiners_Opaque_AddAlpha";
                    vertexShader = "Diffuse_T1_Env";
                    colorOp = static_cast<EGxTexOp>(0);
                    alphaOp = static_cast<EGxTexOp>(3);
                    break;
                case 3:
                    pixelShader = "Combiners_Opaque_AddAlpha_Alpha";
                    vertexShader = "Diffuse_T1_Env";
                    colorOp = static_cast<EGxTexOp>(0);
                    alphaOp = static_cast<EGxTexOp>(3);
                    break;
                default:
                    break;
            }

            if (addedLayer) {
                pixelShader = programs::kAddedLayerPixel;
            }

            if (addAlpha) {
                vertexShader = firstSetTwice ? programs::kFirstSetTwiceVertex : "Diffuse_T1_Env";
                pixelShader = programs::kAddAlphaPixel;
                colorOp = static_cast<EGxTexOp>(0);
                alphaOp = static_cast<EGxTexOp>(0);
            }

            if (opaqueAlpha) {
                vertexShader = programs::kFirstSetTwiceVertex;
                pixelShader = programs::kOpaqueAlphaPixel;
                colorOp = static_cast<EGxTexOp>(0);
                alphaOp = static_cast<EGxTexOp>(3);
            }

            if (stoodIn) {
                vertexShader = standIn.vertex;
                pixelShader = standIn.pixel;
                colorOp = static_cast<EGxTexOp>(standIn.colorOp);
                alphaOp = static_cast<EGxTexOp>(standIn.alphaOp);
            }

            if (edged) {
                // Our vertex program with the client's pixel program of the same blend, a pass of plain modulation.
                vertexShader = programs::VertexName(edge.vertex);
                pixelShader = edge.pixel;
                colorOp = static_cast<EGxTexOp>(0);
                alphaOp = static_cast<EGxTexOp>(0);
            }

            if (!vertexShader || !pixelShader) {
                return stock::CM2Shared_GetEffect_00836600(self, nullptr, batch->m_textureCount, 0x11, batch->m_textureCoordComboIndex);
            }

            char effectName[256];
            strcpy(effectName, vertexShader);
            strcat(effectName, pixelShader);

            effect = stock::CShaderEffectManager_GetEffect(effectName);

            if (effect) {
                return effect;
            }

            effect = stock::CShaderEffectManager_CreateEffect(effectName);
            stock::CShaderEffect_InitEffect(effect, nullptr, vertexShader, pixelShader);
            stock::CShaderEffect_InitFixedFuncPass(effect, nullptr, &colorOp, &alphaOp, 1);
        }

        if (!effect) {
            return stock::CM2Shared_GetEffect_00836600(self, nullptr, batch->m_textureCount, 0x11, batch->m_textureCoordComboIndex);
        }

        return effect;
    }
}
