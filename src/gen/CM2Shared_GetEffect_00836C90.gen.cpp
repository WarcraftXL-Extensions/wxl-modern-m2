// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Shared::GetEffect. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#include "gen/Types.gen.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/CM2Shared.hpp"
#include "wxl/offsets/CShaderEffect.hpp"
#include "wxl/offsets/CShaderEffectManager.hpp"

namespace wxl_modern_m2::gen
{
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

            switch (batch->m_shader & 0x7FFF) {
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
