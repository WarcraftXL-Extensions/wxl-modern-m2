// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Shared_GetEffect_00836600: the shader effect of an ordinary batch (no 0x8000 in its shader id) from its texture
// count, its shader id and its texture coordinate combo. A vertex program and a pixel program of the client are
// picked by name, the effect of both names is looked up in the client's effect manager, and made (programs, then a
// fixed-function pass) when it is not there yet.
//
// The shader id's bits: 0-2 the second stage's operation, 3 the second stage on the environment map, 4-6 the first
// stage's operation, 7 the first stage on the environment map, 14 (0x4000) a newer model's one texture on the second
// coordinate set. The shader id and the combo index are read as their 16 low bits.
//
// A newer model (bind::Newer) picks the coordinate set of a one-texture batch by its bit 0x4000, not by the model's
// coordinate combo table, and logs once its batches of more than two textures. Every model's fixed-function pass has
// at most two stages. A pair of operations the client has no pixel program for gives null, with no call to the
// effect manager.

#include "native/Natives.hpp"

#include "bind/ModelSide.hpp"
#include "bind/Newer.hpp"

#include "wxl/offsets/CShaderEffect.hpp"
#include "wxl/offsets/CShaderEffectManager.hpp"
#include "wxl/offsets/free/S.hpp"

#include <cstdint>
#include <cstdio>

namespace wxl_modern_m2::native
{
    namespace
    {
        using namespace client;
        namespace off = ::wxl::offsets;

        using FindEffectFn = CShaderEffect*(__cdecl*)(const char* name);
        using InitEffectFn = void(__fastcall*)(CShaderEffect* effect, void* edx, const char* vertex, const char* pixel);
        using FixedPassFn = void(__fastcall*)(CShaderEffect* effect, void* edx, const EGxTexOp* colorOps, const EGxTexOp* alphaOps,
                                              uint32_t stages);

        constexpr uint16_t kOpMask = 0x7;         ///< a stage's operation (shader bits 0-2 the second, 4-6 the first)
        constexpr uint16_t kSecondOnEnv = 0x8;    ///< shader bit 3: the second stage on the environment map
        constexpr uint16_t kFirstOpShift = 4;     ///< shader bits 4-6: the first stage's operation
        constexpr uint16_t kFirstOnEnv = 0x80;    ///< shader bit 7: the first stage on the environment map
        constexpr uint16_t kNewerSecondSet = 0x4000; ///< shader bit 14: a newer model's one texture on the second set
        constexpr uint32_t kMostStages = 2;       ///< the fixed-function pass's stages
        constexpr size_t kNameRoom = 256;         ///< the effect's name: the vertex then the pixel program's

        /// The vertex program of a batch of one texture.
        const char* OneTextureVertex(const CM2Shared* self, bool newer, uint16_t shader, uint16_t coordCombo)
        {
            if (shader & kFirstOnEnv)
                return "Diffuse_Env";
            bool secondSet;
            if (newer)
                secondSet = (shader & kNewerSecondSet) != 0;
            else
                secondSet = reinterpret_cast<const uint16_t*>(static_cast<uintptr_t>(self->m_data->m_textureCoordCombos.m_offset))[coordCombo] != 0;
            return secondSet ? "Diffuse_T2" : "Diffuse_T1";
        }

        /// The vertex program of a batch of any other texture count (two stages named).
        const char* TwoTextureVertex(uint16_t shader)
        {
            const bool firstEnv = (shader & kFirstOnEnv) != 0, secondEnv = (shader & kSecondOnEnv) != 0;
            if (firstEnv)
                return secondEnv ? "Diffuse_Env_Env" : "Diffuse_Env_T2";
            return secondEnv ? "Diffuse_T1_Env" : "Diffuse_T1_T2";
        }

        /// The pixel program of a batch of one texture, by its first stage's operation.
        const char* OneTexturePixel(uint32_t first)
        {
            switch (first)
            {
            case 0: return "Combiners_Opaque";
            case 2: return "Combiners_Decal";
            case 3: return "Combiners_Add";
            case 4: return "Combiners_Mod2x";
            case 5: return "Combiners_Fade";
            default: return "Combiners_Mod";
            }
        }

        /// The pixel program of a batch of any other texture count, by both stages' operations; null when the client
        /// has none for the pair.
        const char* TwoTexturePixel(uint32_t first, uint32_t second)
        {
            switch (first)
            {
            case 0:
                switch (second)
                {
                case 0: return "Combiners_Opaque_Opaque";
                case 3: return "Combiners_Opaque_Add";
                case 4: return "Combiners_Opaque_Mod2x";
                case 6: return "Combiners_Opaque_Mod2xNA";
                case 7: return "Combiners_Opaque_AddNA";
                default: return "Combiners_Opaque_Mod";
                }
            case 1:
                switch (second)
                {
                case 0: return "Combiners_Mod_Opaque";
                case 3: return "Combiners_Mod_Add";
                case 4: return "Combiners_Mod_Mod2x";
                case 6: return "Combiners_Mod_Mod2xNA";
                case 7: return "Combiners_Mod_AddNA";
                default: return "Combiners_Mod_Mod";
                }
            case 3:
                return second == 1 ? "Combiners_Add_Mod" : nullptr;
            case 4:
                // Mod then Mod2x is the name the client gives this pair.
                if (second == 1)
                    return "Combiners_Mod_Mod2x";
                return second == 4 ? "Combiners_Mod2x_Mod2x" : nullptr;
            default:
                return nullptr;
            }
        }
    }

    CShaderEffect* __fastcall CM2Shared_GetEffect_00836600(CM2Shared* self, void* /*edx*/, uint32_t textureCount, uint16_t shader,
                                                           uint16_t textureCoordComboIndex)
    {
        bind::ModelSide* side = bind::Newer(self);
        if (side && textureCount > kMostStages)
            bind::NoteOnce(*side, bind::kNoteTextures, self->m_fileName,
                           "batches of more than two textures and no effect drawn with their first two, as retail's two-texture "
                           "programs do (an effect's fallback is told on its own line)");

        const uint32_t first = (shader >> kFirstOpShift) & kOpMask;
        const uint32_t second = shader & kOpMask;
        const char* vertex;
        const char* pixel;
        if (textureCount == 1)
        {
            vertex = OneTextureVertex(self, side != nullptr, shader, textureCoordComboIndex);
            pixel = OneTexturePixel(first);
        }
        else
        {
            vertex = TwoTextureVertex(shader);
            pixel = TwoTexturePixel(first, second);
        }
        if (!pixel)
            return nullptr;

        char name[kNameRoom];
        std::snprintf(name, sizeof name, "%s%s", vertex, pixel);
        if (CShaderEffect* found = reinterpret_cast<FindEffectFn>(off::CShaderEffectManager::GetEffect)(name))
            return found;
        CShaderEffect* effect = reinterpret_cast<FindEffectFn>(off::CShaderEffectManager::CreateEffect)(name);
        reinterpret_cast<InitEffectFn>(off::CShaderEffect::InitEffect)(effect, nullptr, vertex, pixel);

        // The pass's operations from the client's tables, one stage per texture up to two; only those stages written.
        const auto* colorTable = reinterpret_cast<const EGxTexOp*>(off::s_colorOps);
        const auto* alphaTable = reinterpret_cast<const EGxTexOp*>(off::s_alphaOps);
        const uint32_t stages = textureCount < kMostStages ? textureCount : kMostStages;
        EGxTexOp colorOps[kMostStages];
        EGxTexOp alphaOps[kMostStages];
        for (uint32_t i = 0; i < stages; ++i)
        {
            const uint32_t op = i == 0 ? first : second;
            colorOps[i] = colorTable[op];
            alphaOps[i] = alphaTable[op];
        }
        reinterpret_cast<FixedPassFn>(off::CShaderEffect::InitFixedFuncPass)(effect, nullptr, colorOps, alphaOps, stages);
        return effect;
    }
}
