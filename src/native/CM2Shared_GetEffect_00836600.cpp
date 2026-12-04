// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Shared::GetEffect (count): newer coordinates from the shader id, at most two stages.

// baseline: gen/CM2Shared_GetEffect_00836600.gen.cpp 0xccb46652ef425c07

#include "bind/Newer.hpp"
#include "gen/Types.gen.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/CShaderEffect.hpp"
#include "wxl/offsets/CShaderEffectManager.hpp"
#include "wxl/offsets/free/S.hpp"

namespace wxl_modern_m2::native
{
    using namespace wxl_modern_m2::gen;

    namespace
    {
        namespace stock
        {
            inline const auto CShaderEffectManager_GetEffect = reinterpret_cast<CShaderEffect *(__cdecl*)(const char *)>(::wxl::offsets::CShaderEffectManager::GetEffect);
            inline const auto CShaderEffectManager_CreateEffect = reinterpret_cast<CShaderEffect *(__cdecl*)(const char *)>(::wxl::offsets::CShaderEffectManager::CreateEffect);
            inline const auto CShaderEffect_InitEffect = reinterpret_cast<void(__fastcall*)(CShaderEffect*, void*, const char *, const char *)>(::wxl::offsets::CShaderEffect::InitEffect);
            inline const auto CShaderEffect_InitFixedFuncPass = reinterpret_cast<void(__fastcall*)(CShaderEffect*, void*, const EGxTexOp *, const EGxTexOp *, uint32_t)>(::wxl::offsets::CShaderEffect::InitFixedFuncPass);
            // An array through a pointer: MSVC binds a reference to an array at a fixed address wrongly.
            inline const EGxTexOp* const s_colorOps = reinterpret_cast<const EGxTexOp*>(::wxl::offsets::s_colorOps);
            // An array through a pointer: MSVC binds a reference to an array at a fixed address wrongly.
            inline const EGxTexOp* const s_alphaOps = reinterpret_cast<const EGxTexOp*>(::wxl::offsets::s_alphaOps);
        }
    }

    // M2Array<unsigned short>::Data, inlined in Wow.exe: a function of its own here.
    static unsigned short * __cdecl M2Array_unsigned_short_Data(M2Array_unsignedshort* self)
    {
        using T [[maybe_unused]] = unsigned short;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<unsigned short>::operator[], inlined in Wow.exe: a function of its own here.
    static unsigned short & __cdecl M2Array_unsigned_short_operator(M2Array_unsignedshort* self, uint32_t index)
    {
        using T [[maybe_unused]] = unsigned short;
        return M2Array_unsigned_short_Data(const_cast<M2Array_unsignedshort*>(self))[index];
    }

    // CM2Shared::GetEffect, Wow.exe 0x00836600 (thiscall).
    CShaderEffect * __fastcall CM2Shared_GetEffect_00836600(CM2Shared* self, void* /* edx */, uint32_t textureCount, uint16_t shader, uint16_t textureCoordComboIndex)
    {
        bind::ModelSide* side = bind::Newer(self);
        const uint32_t stages = textureCount < 2 ? textureCount : 2;

        // An old-style shader id (no 0x8000) of more than two textures: retail draws its first two as well (the
        // documented skin layout, M2GetPixelShaderID: any op count past 1 takes a two-texture combiner; 12.1.7
        // combiners_uber_3_3 serves only effects 15, 19, 25, 27 and 35). An effect's fallback (GetEffect, batch: shader
        // 0x11) comes here too, told by its own line.
        if (side && textureCount > 2) {
            bind::NoteOnce(*side, bind::kNoteTextures, self->m_fileName,
                           "batches of more than two textures and no effect draw with their first two, as retail's two-texture programs (an effect's fallback: its own line)");
        }

        uint32_t ops[2];
        ops[0] = (shader >> 4) & 7;
        ops[1] = shader & 7;

        const char* vertexShader;
        const char* pixelShader;

        if (textureCount == 1) {
            if (shader & 0x80) {
                vertexShader = "Diffuse_Env";
            } else {
                vertexShader = "Diffuse_T2";

                if (side ? !(shader & 0x4000) : !M2Array_unsigned_short_operator(&(self->m_data->m_textureCoordCombos), textureCoordComboIndex)) {
                    vertexShader = "Diffuse_T1";
                }
            }

            switch (ops[0]) {
                case 0:
                    pixelShader = "Combiners_Opaque";
                    break;
                case 2:
                    pixelShader = "Combiners_Decal";
                    break;
                case 3:
                    pixelShader = "Combiners_Add";
                    break;
                case 4:
                    pixelShader = "Combiners_Mod2x";
                    break;
                case 5:
                    pixelShader = "Combiners_Fade";
                    break;
                default:
                    pixelShader = "Combiners_Mod";
                    break;
            }
        } else {
            if (shader & 0x80) {
                vertexShader = (shader & 8) ? "Diffuse_Env_Env" : "Diffuse_Env_T2";
            } else {
                vertexShader = (shader & 8) ? "Diffuse_T1_Env" : "Diffuse_T1_T2";
            }

            switch (ops[0]) {
                case 0:
                    switch (ops[1]) {
                        case 0:
                            pixelShader = "Combiners_Opaque_Opaque";
                            break;
                        case 3:
                            pixelShader = "Combiners_Opaque_Add";
                            break;
                        case 4:
                            pixelShader = "Combiners_Opaque_Mod2x";
                            break;
                        case 6:
                            pixelShader = "Combiners_Opaque_Mod2xNA";
                            break;
                        case 7:
                            pixelShader = "Combiners_Opaque_AddNA";
                            break;
                        default:
                            pixelShader = "Combiners_Opaque_Mod";
                            break;
                    }
                    break;
                case 1:
                    switch (ops[1]) {
                        case 0:
                            pixelShader = "Combiners_Mod_Opaque";
                            break;
                        case 3:
                            pixelShader = "Combiners_Mod_Add";
                            break;
                        case 4:
                            pixelShader = "Combiners_Mod_Mod2x";
                            break;
                        case 6:
                            pixelShader = "Combiners_Mod_Mod2xNA";
                            break;
                        case 7:
                            pixelShader = "Combiners_Mod_AddNA";
                            break;
                        default:
                            pixelShader = "Combiners_Mod_Mod";
                            break;
                    }
                    break;
                case 3:
                    if (ops[1] != 1) {
                        return nullptr;
                    }

                    pixelShader = "Combiners_Add_Mod";
                    break;
                case 4:
                    if (ops[1] == 1) {
                        pixelShader = "Combiners_Mod_Mod2x";
                    } else if (ops[1] == 4) {
                        pixelShader = "Combiners_Mod2x_Mod2x";
                    } else {
                        return nullptr;
                    }
                    break;
                default:
                    return nullptr;
            }
        }

        char effectName[256];
        strcpy(effectName, vertexShader);
        strcat(effectName, pixelShader);

        CShaderEffect* effect = stock::CShaderEffectManager_GetEffect(effectName);

        if (!effect) {
            effect = stock::CShaderEffectManager_CreateEffect(effectName);
            stock::CShaderEffect_InitEffect(effect, nullptr, vertexShader, pixelShader);

            EGxTexOp colorOps[2];
            EGxTexOp alphaOps[2];

            for (uint32_t i = 0; i < stages; i++) {
                colorOps[i] = stock::s_colorOps[ops[i]];
                alphaOps[i] = stock::s_alphaOps[ops[i]];
            }

            stock::CShaderEffect_InitFixedFuncPass(effect, nullptr, colorOps, alphaOps, stages);
        }

        return effect;
    }
}
