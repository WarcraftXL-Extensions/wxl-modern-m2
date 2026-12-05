// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Shared_GetEffect_00836C90: the shader effect of a skin batch. An ordinary batch (no 0x8000 in its shader id)
// takes the effect the counted function gives (CM2Shared::GetEffect, by its address: the native once laid over it).
// A named effect (0x8000, its number N in the low bits) takes one of the client's three effects; a newer model's N is
// shifted by one and may instead be drawn with a retail program of ours, the nearest program the client has, or an
// edge-fade program. A batch left with no effect takes the client's fallback: the counted effect of shader 0x11.
//
// Named effects are looked up in the client's effect manager by their vertex and pixel names joined, and made there
// (programs, then a fixed-function pass of one stage) when missing. A newer model's choices are logged once per model
// and note. A client model's effect 0 (the merged-layer mark) has no effect.

#include "native/Natives.hpp"

#include "bind/ModelSide.hpp"
#include "bind/Newer.hpp"
#include "format/Newer.hpp"
#include "render/EdgeFade.hpp"
#include "render/Programs.hpp"

#include "wxl/offsets/CM2Shared.hpp"
#include "wxl/offsets/CShaderEffect.hpp"
#include "wxl/offsets/CShaderEffectManager.hpp"

#include <cstdint>
#include <cstdio>

namespace wxl_modern_m2::native
{
    namespace
    {
        using namespace client;
        namespace off = ::wxl::offsets;

        /// The counted function as called through its address: every argument a zero-extended 32-bit slot.
        using CountEffectFn = CShaderEffect*(__fastcall*)(CM2Shared* self, void* edx, uint32_t textureCount, uint32_t shader,
                                                          uint32_t textureCoordComboIndex);
        using FindEffectFn = CShaderEffect*(__cdecl*)(const char* name);
        using InitEffectFn = void(__fastcall*)(CShaderEffect* effect, void* edx, const char* vertex, const char* pixel);
        using FixedPassFn = void(__fastcall*)(CShaderEffect* effect, void* edx, const EGxTexOp* colorOps, const EGxTexOp* alphaOps,
                                              uint32_t stages);

        constexpr uint16_t kNamedEffect = 0x8000;   ///< M2Batch::m_shader: a named effect, its number below
        constexpr uint16_t kEffectMask = 0x7FFF;
        constexpr uint32_t kFallbackShader = 0x11;  ///< the client's fallback: Mod then Mod
        constexpr uint16_t kHasEdgeFadeRecord = 0x8; ///< M2Batch::m_geosetIndex (second flags): the batch has an EDGF record
        constexpr uint32_t kClientEffects = 3;      ///< the client's named effects, 1 to 3
        constexpr size_t kNameRoom = 256;           ///< the effect's name: the vertex then the pixel program's

        /// A named effect's programs and its fixed-function stage; a null name: none chosen.
        struct Choice
        {
            const char* vertex = nullptr;
            const char* pixel = nullptr;
            EGxTexOp colorOp = GxTexOp_Mod;
            EGxTexOp alphaOp = GxTexOp_PassThru;

            bool Complete() const { return vertex && pixel; }
        };

        /// The client's named effect `n` (1 to 3).
        Choice ClientEffect(uint32_t n)
        {
            static constexpr const char* kPixels[kClientEffects] = {"Combiners_Opaque_Mod2xNA_Alpha", "Combiners_Opaque_AddAlpha",
                                                                    "Combiners_Opaque_AddAlpha_Alpha"};
            return {"Diffuse_T1_Env", kPixels[n - 1], GxTexOp_Mod, GxTexOp_PassThru};
        }

        CShaderEffect* Counted(CM2Shared* self, uint32_t textureCount, uint32_t shader, uint32_t coordCombo)
        {
            return reinterpret_cast<CountEffectFn>(off::CM2Shared::GetEffect)(self, nullptr, textureCount, shader, coordCombo);
        }

        CShaderEffect* Fallback(CM2Shared* self, const M2Batch& batch)
        {
            return Counted(self, batch.m_textureCount, kFallbackShader, batch.m_textureCoordComboIndex);
        }

        /// The effect of a choice from the client's effect manager, made when missing; null when it cannot be made.
        CShaderEffect* NamedEffect(const Choice& choice)
        {
            char name[kNameRoom];
            std::snprintf(name, sizeof name, "%s%s", choice.vertex, choice.pixel);
            if (CShaderEffect* found = reinterpret_cast<FindEffectFn>(off::CShaderEffectManager::GetEffect)(name))
                return found;
            CShaderEffect* effect = reinterpret_cast<FindEffectFn>(off::CShaderEffectManager::CreateEffect)(name);
            if (!effect)
                return nullptr;
            reinterpret_cast<InitEffectFn>(off::CShaderEffect::InitEffect)(effect, nullptr, choice.vertex, choice.pixel);
            const EGxTexOp colorOp = choice.colorOp, alphaOp = choice.alphaOp;
            reinterpret_cast<FixedPassFn>(off::CShaderEffect::InitFixedFuncPass)(effect, nullptr, &colorOp, &alphaOp, 1);
            return effect;
        }

        /// A newer model's named effect `n`: the rules in rising priority, the last that applies kept, each program
        /// made only when the conditions before it hold. Logged once per model and note.
        Choice NewerEffect(CM2Shared* self, bind::ModelSide& side, const M2Batch& batch, uint32_t n)
        {
            const bind::Switches& switches = bind::g_switches;
            const char* file = self->m_fileName;
            Choice choice;

            // The client's effect n + 1; its effect 1 for effect 3.
            if (n < kClientEffects)
                choice = ClientEffect(n + 1);
            else if (n == kClientEffects)
                choice = ClientEffect(1);

            // Effect 3's third texture added by our retail pixel program.
            const bool addedLayer = n == 3 && programs::AddedLayerPixels();
            if (addedLayer)
                choice.pixel = programs::kAddedLayerPixel;

            bool firstSetTwice = false;
            const bool addAlpha = switches.addAlphaEffects && format::AddAlphaEffect(n, firstSetTwice) && programs::AddAlphaPixels() &&
                                  (!firstSetTwice || programs::FirstSetTwiceVertices());
            if (addAlpha)
                choice = {firstSetTwice ? programs::kFirstSetTwiceVertex : "Diffuse_T1_Env", programs::kAddAlphaPixel, GxTexOp_Mod,
                          GxTexOp_Mod};

            const bool opaqueAlpha = switches.opaqueAlphaEffects && format::OpaqueAlphaEffect(n) && programs::OpaqueAlphaPixels() &&
                                     programs::FirstSetTwiceVertices();
            if (opaqueAlpha)
                choice = {programs::kFirstSetTwiceVertex, programs::kOpaqueAlphaPixel, GxTexOp_Mod, GxTexOp_PassThru};

            format::StandIn standIn{};
            const bool stoodIn = !addAlpha && format::StandInFor(n, standIn);
            bool standInFirstSet = false;
            if (stoodIn)
            {
                standInFirstSet = switches.firstSetEffects && format::FirstSetEffect(n) && programs::FirstSetTwiceVertices();
                choice = {standInFirstSet ? programs::kFirstSetTwiceVertex : standIn.vertex, standIn.pixel,
                          static_cast<EGxTexOp>(standIn.colorOp), static_cast<EGxTexOp>(standIn.alphaOp)};
            }

            const bool fade = format::FadeEffect(batch.m_shader);
            render::edgefade::EdgeEffect edge{};
            const bool edgeFade = fade && !switches.hideFadeEffects && render::edgefade::EdgeEffectFor(n, edge) &&
                                  programs::DeviceRunsShaderModel3() && programs::Ensure(edge.vertex);
            if (edgeFade)
                choice = {programs::VertexName(edge.vertex), edge.pixel, GxTexOp_Mod, GxTexOp_Mod};

            if (addedLayer)
                bind::NoteOnce(side, bind::kNoteTextures, file,
                               "effect 3 drawn with our retail pixel program, its third texture added after the light");
            if (addAlpha)
                bind::NoteOnce(side, bind::kNoteEffects, file, "effects 4 and 6 drawn with our retail program (Combiners_Mod_AddAlpha)");
            if (opaqueAlpha)
                bind::NoteOnce(side, bind::kNoteEffects, file, "effect 23 drawn with our retail program (Combiners_Opaque_Alpha)");
            if (standInFirstSet)
                bind::NoteOnce(side, bind::kNoteEffects, file,
                               "effects 5, 10, 14 and 29 read both their textures on the first coordinate set (our retail vertex program)");
            if ((n == 3 && !addedLayer) || stoodIn)
                bind::NoteOnce(side, bind::kNoteStandIn, file, "effects the client lacks drawn with the nearest program it has");
            else if (n > kClientEffects && !fade && !addAlpha && !opaqueAlpha)
                bind::NoteOnce(side, bind::kNoteEffects, file, "effects the client has no program for drawn with its fallback (Mod, Mod)");
            if (fade)
            {
                if (edgeFade && !(batch.m_geosetIndex & kHasEdgeFadeRecord))
                    bind::NoteOnce(side, bind::kNoteLegacyFade, file,
                                   switches.legacyEdgeFade ? "edge-fade batches without an EDGF record faded by the older curve"
                                                           : "edge-fade batches without an EDGF record drawn without a fade");
                else if (!edgeFade)
                    bind::NoteOnce(side, bind::kNoteFadeEffects, file,
                                   switches.hideFadeEffects ? "edge-fade and depth-fade batches not drawn (HideFadeEffects)"
                                                            : "edge-fade and depth-fade batches drawn with the client's fallback");
            }
            return choice;
        }
    }

    CShaderEffect* __fastcall CM2Shared_GetEffect_00836C90(CM2Shared* self, void* /*edx*/, M2Batch* batch)
    {
        const uint16_t shader = batch->m_shader;
        if (!(shader & kNamedEffect))
        {
            if (CShaderEffect* effect = Counted(self, batch->m_textureCount, shader, batch->m_textureCoordComboIndex))
                return effect;
            return Fallback(self, *batch);
        }

        const uint32_t n = shader & kEffectMask;
        Choice choice;
        if (bind::ModelSide* side = bind::Newer(self))
            choice = NewerEffect(self, *side, *batch, n);
        else if (n == 0)
            return nullptr; // the client's merged-layer mark
        else if (n <= kClientEffects)
            choice = ClientEffect(n);

        if (!choice.Complete())
            return Fallback(self, *batch);
        if (CShaderEffect* effect = NamedEffect(choice))
            return effect;
        return Fallback(self, *batch);
    }
}
