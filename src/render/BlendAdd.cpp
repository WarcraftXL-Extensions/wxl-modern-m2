// SPDX-License-Identifier: GPL-3.0-or-later
// Blend add for newer particles, and mode 7's alpha reference and fog (render/BlendAdd.hpp, render/BlendModes.hpp).

#include "render/BlendAdd.hpp"
#include "render/BlendModes.hpp"

#include "client/Types.hpp"

#include "wxl/Hook.hpp"
#include "wxl/Log.hpp"
#include "wxl/Patch.hpp"
#include "wxl/offsets/CGxDeviceD3d.hpp"
#include "wxl/offsets/CM2SceneRender.hpp"
#include "wxl/offsets/free/G.hpp"

#include <d3d9.h>

#include <array>
#include <cstring>
#include <span>

namespace wxl_modern_m2::render::blendadd
{
    namespace
    {
        namespace off = ::wxl::offsets;
        namespace bl = ::wxl_modern_m2::blend;
        using namespace ::wxl_modern_m2::client;

        // The tables the client reads from then on (static: they outlive every device reset). Written by Configure on
        // the main thread, read by the draws on the main thread.
        std::array<uint8_t, 16> g_particleModes = bl::ParticleToM2Table(false);
        std::array<uint32_t, 16> g_alphaRefs = bl::AlphaRefBits(false);
        std::array<uint32_t, 16> g_fogModes = bl::FogModes(false);

        bool g_installed = false, g_particleBlendAdd = false, g_rule = false, g_told = false;

        /// The fade's device state is in (the blend factor of the device's caps; asked once a device).
        IDirect3DDevice9* g_capsOf = nullptr;
        bool g_blendFactor = false;
        uint32_t g_faded = 0;

        using ThisFn = void(__fastcall*)(CM2SceneRender*, void*);
        wxl::Hook<ThisFn> g_setupMaterial;

        IDirect3DDevice9* D3dDevice()
        {
            const auto gx = *reinterpret_cast<const uintptr_t*>(off::g_theGxDevicePtr);
            return gx ? *reinterpret_cast<IDirect3DDevice9**>(gx + off::CGxDeviceD3d::fields::m_d3dDevice) : nullptr;
        }

        bool BlendFactorCap(IDirect3DDevice9* device)
        {
            if (device != g_capsOf) {
                g_capsOf = device;
                D3DCAPS9 caps{};
                g_blendFactor = SUCCEEDED(device->GetDeviceCaps(&caps)) && (caps.SrcBlendCaps & D3DPBLENDCAPS_BLENDFACTOR);
                wxl::Log::Info("models: particles of blend 7 of a fading model {}",
                               g_blendFactor ? "draw their colour scaled by the model's alpha (blend state 14, the device's blend factor)"
                                             : "keep their whole colour (the device has no blend factor)");
            }
            return g_blendFactor;
        }

        /// After the client's SetupMaterial: a premultiplied particle (state 13, material mode 7) whose model fades takes
        /// state 14 and the model's alpha as the blend factor. Particles always pass SetupMaterial's change branch
        /// (DrawParticle and our MultiTexture draw clear m_prevMaterial), so the state it set is 13 here, and the next
        /// element's SetupMaterial sets its own.
        void __fastcall SetupMaterial(CM2SceneRender* self, void* edx)
        {
            g_setupMaterial(self, edx);
            if (!g_rule || !g_particleBlendAdd)
                return;
            const M2Element* element = self->m_curElement;
            const M2Material* material = self->m_curMaterial;
            if (!element || element->m_type != 4 || (element->m_flags & 1) || !material || material->m_blendMode != bl::kModePremultiplied)
                return;
            const CParticleEmitter2* emitter = element->m_emitter;
            if (!emitter || !(emitter->m_alphaScale < 0.999f))
                return;
            IDirect3DDevice9* device = D3dDevice();
            if (!device || !BlendFactorCap(device))
                return;
            const float s = emitter->m_alphaScale > 0.0f ? emitter->m_alphaScale : 0.0f;
            const uint32_t k = static_cast<uint32_t>(s * 255.0f + 0.5f);
            device->SetRenderState(D3DRS_BLENDFACTOR, D3DCOLOR_ARGB(k, k, k, k));
            reinterpret_cast<off::GxRsSet_408BF0Fn>(off::GxRsSet_408BF0)(GxRs_BlendingMode, static_cast<int32_t>(bl::kStateBlendAddFaded));
            if (g_faded++ == 0)
                wxl::Log::Info("models: first particle of blend 7 of a fading model drawn with its colour scaled by the model's alpha ({:.2f})", s);
        }

        void Tell()
        {
            wxl::Log::Info("models: newer particles of blend 7 {}; blend 7 (materials and particles) {}",
                           g_particleBlendAdd ? "drawn as retail's blend add, One + InvSrcAlpha (ParticleBlendAdd)"
                                              : "drawn as the client's additive, SrcAlpha + One (ParticleBlendAdd off)",
                           g_rule ? "not alpha-tested, fogged toward black, a fading model's particles dimmed (BlendAddRule)"
                                  : "alpha-tested at 1/255 and unfogged, as the client read past its tables (BlendAddRule off)");
        }
    }

    uint32_t ParticleMode(uint32_t state)
    {
        if (g_installed)
            return state < g_particleModes.size() ? g_particleModes[state] : 0u;
        // The client's ParticleBlendToM2Blend (0x0081CA20).
        switch (state) {
            case 1: return 1;
            case 2: return 2;
            case 3: return 4;
            case 4: return 5;
            case 5: return 6;
            case 10: return 3;
            default: return 0;
        }
    }

    void Configure(bool particleBlendAdd, bool rule)
    {
        if (!g_installed)
            return;
        if (g_told && g_particleBlendAdd == particleBlendAdd && g_rule == rule)
            return;
        g_particleBlendAdd = particleBlendAdd;
        g_rule = rule;
        g_particleModes = bl::ParticleToM2Table(particleBlendAdd);
        g_alphaRefs = bl::AlphaRefBits(rule);
        g_fogModes = bl::FogModes(rule);
        g_told = true;
        Tell();
    }

    bool Install(bool states, bool particleBlendAdd, bool rule)
    {
        if (g_installed)
            return true;
        if (!states) {
            wxl::Log::Warn("models: particles of blend 7 draw additive (the premultiplied state or the blend mode table is not in)");
            return false;
        }
        // The tables first, then the code that reads them; a failed step puts the earlier ones back.
        const auto particle = wxl::Patch("particle blend to material mode", bl::kParticleToM2Site,
                                         std::span<const uint8_t>(bl::kParticleToM2Stock),
                                         std::span<const uint8_t>(bl::ParticleToM2Code(reinterpret_cast<uint32_t>(g_particleModes.data()))));
        if (!particle) {
            wxl::Log::Warn("models: particle blend to material mode not patched ({}): particles of blend 7 draw additive", particle.Message());
            return false;
        }
        const auto alphaCode = bl::AlphaRefCode(reinterpret_cast<uint32_t>(g_alphaRefs.data()));
        const auto alpha = wxl::Patch("material alpha reference by mode", bl::kAlphaRefSite, std::span<const uint8_t>(bl::kAlphaRefStock),
                                      std::span<const uint8_t>(alphaCode));
        if (!alpha) {
            wxl::Log::Warn("models: material alpha reference not patched ({})", alpha.Message());
            (void)wxl::Patch("particle blend to material mode", bl::kParticleToM2Site,
                       std::span<const uint8_t>(bl::ParticleToM2Code(reinterpret_cast<uint32_t>(g_particleModes.data()))),
                       std::span<const uint8_t>(bl::kParticleToM2Stock));
            return false;
        }
        const auto fog = wxl::PatchValue<uint32_t>("material fog mode table", bl::kFogReadField, static_cast<uint32_t>(bl::kStockFogModes),
                                                   reinterpret_cast<uint32_t>(g_fogModes.data()));
        if (!fog) {
            wxl::Log::Warn("models: material fog mode table not repointed ({})", fog.Message());
            (void)wxl::Patch("material alpha reference by mode", bl::kAlphaRefSite, std::span<const uint8_t>(alphaCode),
                       std::span<const uint8_t>(bl::kAlphaRefStock));
            (void)wxl::Patch("particle blend to material mode", bl::kParticleToM2Site,
                       std::span<const uint8_t>(bl::ParticleToM2Code(reinterpret_cast<uint32_t>(g_particleModes.data()))),
                       std::span<const uint8_t>(bl::kParticleToM2Stock));
            return false;
        }
        if (!g_setupMaterial.Attach("CM2SceneRender::SetupMaterial (blend add fade)", off::CM2SceneRender::SetupMaterial, &SetupMaterial))
            wxl::Log::Warn("models: SetupMaterial not followed: a fading model's particles of blend 7 keep their whole colour");
        g_installed = true;
        bl::g_blendAddInstalled = true;
        Configure(particleBlendAdd, rule);
        return true;
    }
}
