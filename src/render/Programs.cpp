// SPDX-License-Identifier: GPL-3.0-or-later
// Our model programs, made once a family through the client's ShaderCreate. None is held at present (the table of
// programs below is empty), so every family is refused and the client's own programs draw.

#include "render/Programs.hpp"

#include "wxl/Log.hpp"
#include "wxl/game/Mem.hpp"
#include "wxl/offsets/CGxDevice.hpp"
#include "wxl/offsets/CGxShader.hpp"
#include "wxl/offsets/CShaderEffect.hpp"
#include "wxl/offsets/CShaderEffectManager.hpp"
#include "wxl/offsets/free/G.hpp"

#include <cstdio>
#include <cstring>

// The programs are to be compiled at run time from programs/*.hlsl; none is embedded in the DLL now. Every family is
// refused, so the effects and batches that would use one keep the client's own programs.
namespace wxl_modern_m2::programs::embedded
{
    struct Blob
    {
        const uint8_t* code;
        uint32_t size;
        uint16_t samplers;
    };
    inline constexpr Blob kBlobs[1] = {{nullptr, 0, 0}};
    struct Family
    {
        const char* name;
        bool vertex;
        uint32_t count;
        const uint16_t* blobs;
    };
    inline constexpr Family kFamilies[1] = {{"", false, 0, nullptr}};
}

namespace wxl_modern_m2::programs
{
    namespace
    {
        namespace off = ::wxl::offsets;

        constexpr uint32_t kPermutations = 90;
        constexpr uint32_t kFamilies = 3;
        constexpr uint32_t kVertexTarget = 0, kPixelTarget = 4; // EGxShTarget
        constexpr int32_t kVertexModel3 = 3, kPixelModel3 = 4;  // the caps' profile numbers: vs_3_0, ps_3_0

        /// A folder under which ShaderCreate finds no container: the code is ours.
        constexpr const char* kNoFolder = "\\wxl-modern-m2-embedded";

        const char* const kNames[kFamilies] = {"WxlModelEdgeFade_T1", "WxlModelEdgeFade_T1_T2", "WxlModelEdgeFade_T1_ENV"};

        enum class State : uint8_t
        {
            Untried,
            Made,
            Refused
        };
        State g_state[kFamilies];

        void* Device() { return *reinterpret_cast<void**>(off::g_theGxDevicePtr); }

        int32_t Profile(void* device, uint32_t target)
        {
            return *reinterpret_cast<int32_t*>(static_cast<uint8_t*>(device) + off::CGxDevice::fields::m_caps_m_shaderTargets + 4 * target);
        }

        const embedded::Family* Find(const char* name)
        {
            for (const embedded::Family& family : embedded::kFamilies)
                if (std::strcmp(family.name, name) == 0)
                    return &family;
            return nullptr;
        }

        /// A program's code, as CGxShader::Load reads it from a container: its sampler mask and its bytes, in the client's
        /// own array (from its heap); a program already filled is left.
        void Fill(void* shader, const embedded::Blob& blob)
        {
            namespace f = off::CGxShader::fields;
            auto* bytes = static_cast<uint8_t*>(shader);
            auto field = [&](size_t at) -> uint32_t& { return *reinterpret_cast<uint32_t*>(bytes + at); };
            if (field(f::m_code_m_count))
                return;
            void* code = ::wxl::game::mem::Alloc(blob.size, "ModelPrograms", 0, 0);
            if (!code)
                return;
            std::memcpy(code, blob.code, blob.size);
            field(0x3C) = 0;
            field(0x40) = 0;
            field(0x44) = blob.samplers; // the low half: the sampler mask; the high half (0x46): 0
            field(f::m_code_m_data) = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(code));
            field(f::m_code_m_count) = blob.size;
            field(f::m_code_m_count - 4) = blob.size; // m_alloc
        }
    }

    const char* VertexName(EdgeFade which) { return kNames[static_cast<uint32_t>(which)]; }

    bool DeviceRunsShaderModel3()
    {
        void* device = Device();
        return device && Profile(device, kVertexTarget) == kVertexModel3 && Profile(device, kPixelTarget) == kPixelModel3;
    }

    bool Ensure(EdgeFade which)
    {
        State& state = g_state[static_cast<uint32_t>(which)];
        if (state != State::Untried)
            return state == State::Made;
        void* device = Device();
        const char* name = VertexName(which);
        const embedded::Family* data = Find(name);
        if (!device || !data || data->count != kPermutations)
        {
            state = State::Refused;
            wxl::Log::Warn("model programs: {} has no program: its effects keep the client's programs", name);
            return false;
        }
        void* programs[kPermutations] = {};
        // The folder names nothing on disk: ShaderCreate makes the programs and finds no container; the code is ours.
        reinterpret_cast<off::CGxDevice::ShaderCreateFn>(off::CGxDevice::ShaderCreate)(device, nullptr, programs, kVertexTarget, kNoFolder,
                                                                                       name, kPermutations);
        bool all = true;
        for (uint32_t k = 0; k < kPermutations; ++k)
        {
            all = all && programs[k];
            if (programs[k])
                Fill(programs[k], embedded::kBlobs[data->blobs[k]]);
        }
        state = all ? State::Made : State::Refused;
        if (!all)
            wxl::Log::Warn("model programs: the device made no {}: its effects keep the client's programs", name);
        return all;
    }

    void* const* PixelFamily(const char* family, FadeMiss* why, const char* refusal)
    {
        FadeMiss ignored;
        FadeMiss& miss = why ? *why : ignored;
        miss = FadeMiss::None;
        constexpr uint32_t kPixelPermutations = 16;
        constexpr uint32_t kMade = 128;
        struct Made
        {
            State state = State::Untried;
            void* programs[kPixelPermutations] = {};
        };
        static Made made[kMade];
        static const char* names[kMade] = {};
        static uint32_t count = 0;
        const embedded::Family* data = family ? Find(family) : nullptr;
        if (!data)
            return miss = FadeMiss::NotEmbedded, nullptr;
        uint32_t k = 0;
        while (k < count && names[k] != data->name)
            ++k;
        if (k == count) {
            if (count == kMade)
                return miss = FadeMiss::Refused, nullptr;
            names[count++] = data->name;
        }
        Made& m = made[k];
        if (m.state != State::Untried)
            return m.state == State::Made ? m.programs : (miss = FadeMiss::Refused, nullptr);
        void* device = Device();
        if (!device || data->count != kPixelPermutations || data->vertex) {
            m.state = State::Refused;
            return miss = FadeMiss::Refused, nullptr;
        }
        reinterpret_cast<off::CGxDevice::ShaderCreateFn>(off::CGxDevice::ShaderCreate)(device, nullptr, m.programs, kPixelTarget, kNoFolder,
                                                                                       data->name, kPixelPermutations);
        bool all = true;
        for (uint32_t p = 0; p < kPixelPermutations; ++p) {
            all = all && m.programs[p];
            if (m.programs[p])
                Fill(m.programs[p], embedded::kBlobs[data->blobs[p]]);
        }
        m.state = all ? State::Made : State::Refused;
        if (!all) {
            wxl::Log::Warn("model programs: the device made no {}: {}", data->name, refusal ? refusal : "its batches keep the client's program");
            miss = FadeMiss::Refused;
        }
        return all ? m.programs : nullptr;
    }

    void* const* FadePixels(const char* combiner, FadeMiss* why)
    {
        FadeMiss ignored;
        FadeMiss& miss = why ? *why : ignored;
        miss = FadeMiss::None;
        if (!combiner || std::strncmp(combiner, "Combiners_", 10) != 0)
            return miss = FadeMiss::NotCombiner, nullptr;
        char name[96];
        std::snprintf(name, sizeof name, "WxlModelFade_%s", combiner + 10);
        return PixelFamily(name, &miss, "a model fading between levels swaps at once on that combiner");
    }

    namespace
    {
        /// A family of ours made whole through ShaderCreate and given its code: true when every permutation exists.
        bool Make(const char* name, uint32_t target, uint32_t count)
        {
            void* device = Device();
            const embedded::Family* data = Find(name);
            if (!device || !data || data->count != count || data->vertex != (target == kVertexTarget))
                return false;
            void* programs[kPermutations] = {};
            reinterpret_cast<off::CGxDevice::ShaderCreateFn>(off::CGxDevice::ShaderCreate)(device, nullptr, programs, target, kNoFolder,
                                                                                           name, count);
            bool all = true;
            for (uint32_t k = 0; k < count; ++k) {
                all = all && programs[k];
                if (programs[k])
                    Fill(programs[k], embedded::kBlobs[data->blobs[k]]);
            }
            return all;
        }

        State g_multiState = State::Untried;
        void* g_multiEffect[2] = {};
        State g_layerState = State::Untried;
        State g_addAlphaState = State::Untried;
        State g_opaqueAlphaState = State::Untried;
        State g_firstSetState = State::Untried;
    }

    bool AddedLayerPixels()
    {
        if (g_layerState == State::Untried) {
            const bool made = DeviceRunsShaderModel3() && Make(kAddedLayerPixel, kPixelTarget, 16);
            g_layerState = made ? State::Made : State::Refused;
            if (!made)
                wxl::Log::Warn("model programs: the device made no {}: a newer model's effect 3 draws as the client's effect 1, its "
                               "added layer left out", kAddedLayerPixel);
        }
        return g_layerState == State::Made;
    }

    bool AddAlphaPixels()
    {
        if (g_addAlphaState == State::Untried) {
            const bool made = DeviceRunsShaderModel3() && Make(kAddAlphaPixel, kPixelTarget, 16);
            g_addAlphaState = made ? State::Made : State::Refused;
            if (!made)
                wxl::Log::Warn("model programs: the device made no {}: a newer model's effects 4 and 6 draw with the client's Mod_Add",
                               kAddAlphaPixel);
        }
        return g_addAlphaState == State::Made;
    }

    bool OpaqueAlphaPixels()
    {
        if (g_opaqueAlphaState == State::Untried) {
            const bool made = DeviceRunsShaderModel3() && Make(kOpaqueAlphaPixel, kPixelTarget, 16);
            g_opaqueAlphaState = made ? State::Made : State::Refused;
            if (!made)
                wxl::Log::Warn("model programs: the device made no {}: a newer model's effect 23 draws with the client's fallback",
                               kOpaqueAlphaPixel);
        }
        return g_opaqueAlphaState == State::Made;
    }

    bool FirstSetTwiceVertices()
    {
        if (g_firstSetState == State::Untried) {
            const bool made = DeviceRunsShaderModel3() && Make(kFirstSetTwiceVertex, kVertexTarget, kPermutations);
            g_firstSetState = made ? State::Made : State::Refused;
            if (!made)
                wxl::Log::Warn("model programs: the device made no {}: a newer model's effects 5, 6, 10, 14 and 29 draw their second texture on the "
                               "second coordinate set", kFirstSetTwiceVertex);
        }
        return g_firstSetState == State::Made;
    }

    void* MultiTextureEffect(bool ribbon)
    {
        if (g_multiState == State::Untried) {
            const bool made = DeviceRunsShaderModel3() && Make("WxlParticleMulti", kVertexTarget, kPermutations) &&
                              Make("WxlRibbonMulti", kVertexTarget, kPermutations) && Make("WxlParticleMultiPixel", kPixelTarget, 16);
            g_multiState = made ? State::Made : State::Refused;
            if (!made)
                wxl::Log::Warn("model programs: the device made no multi-texture particle programs: such particles and ribbons draw their first texture");
        }
        if (g_multiState != State::Made)
            return nullptr;
        void*& effect = g_multiEffect[ribbon ? 1 : 0];
        if (effect)
            return effect;
        using GetFn = void*(__cdecl*)(const char*);
        using InitFn = void(__fastcall*)(void*, void*, const char*, const char*);
        using PassFn = void(__fastcall*)(void*, void*, const uint32_t*, const uint32_t*, uint32_t);
        const char* vertex = ribbon ? "WxlRibbonMulti" : "WxlParticleMulti";
        const char* pixel = "WxlParticleMultiPixel";
        char name[96];
        std::snprintf(name, sizeof name, "%s%s", vertex, pixel);
        effect = reinterpret_cast<GetFn>(off::CShaderEffectManager::GetEffect)(name);
        if (!effect) {
            effect = reinterpret_cast<GetFn>(off::CShaderEffectManager::CreateEffect)(name);
            if (!effect)
                return nullptr;
            reinterpret_cast<InitFn>(off::CShaderEffect::InitEffect)(effect, nullptr, vertex, pixel);
            // The fixed-function pass of the client's Particle effect (Effects\Particle.wfx): Mod, Mod.
            const uint32_t colorOp = 0, alphaOp = 0;
            reinterpret_cast<PassFn>(off::CShaderEffect::InitFixedFuncPass)(effect, nullptr, &colorOp, &alphaOp, 1);
        }
        return effect;
    }

    void Forget()
    {
        for (State& s : g_state)
            s = State::Untried;
        g_multiState = State::Untried;
        g_multiEffect[0] = g_multiEffect[1] = nullptr;
        g_layerState = State::Untried;
        g_addAlphaState = State::Untried;
        g_opaqueAlphaState = State::Untried;
        g_firstSetState = State::Untried;
    }
}
