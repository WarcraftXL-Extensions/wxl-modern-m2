// SPDX-License-Identifier: GPL-3.0-or-later
// Fade twins of the client's model effects: ours alone, outside the client's effect manager (whose list
// CMapObj::DestroyGlobalList, Wow.exe 0x008764D0, destroys at World::Destroy), each holding the programs it names
// (render/Twin.hpp) and giving them back when the twins are forgotten.

#include "lod/Effects.hpp"

#include "render/Combiner.hpp"
#include "render/Programs.hpp"
#include "render/Twin.hpp"

#include "wxl/offsets/CGxDeviceD3d.hpp"
#include "wxl/offsets/CGxShader.hpp"
#include "wxl/offsets/CShaderEffect.hpp"
#include "wxl/offsets/free/G.hpp"

#include <cstdio>
#include <cstring>
#include <map>
#include <new>
#include <string>
#include <unordered_map>

namespace wxl_modern_m2::lod
{
    using namespace wxl_modern_m2::client;

    namespace
    {
        namespace off = ::wxl::offsets;

        /// A twin, with the original's first programs when it was made: an effect freed and another made at its address
        /// (a world left and entered) names other programs, and gets a twin of its own.
        struct Twin
        {
            CShaderEffect* effect = nullptr;
            const CGxShader* vertex = nullptr;
            const CGxShader* pixel = nullptr;
        };
        std::unordered_map<const CShaderEffect*, Twin> g_twins;
        EffectCounters g_counts;
        struct ByFamily
        {
            uint64_t twins = 0, without = 0;
        };
        std::map<std::string, ByFamily> g_byFamily;

        /// A program's hash key (CGxShader 0x18): "<family>:<permutation>" (CGxDevice::ShaderCreate, Wow.exe 0x006897C0).
        const char* KeyOf(const CGxShader* shader)
        {
            return shader ? *reinterpret_cast<const char* const*>(reinterpret_cast<const uint8_t*>(shader) + off::CGxShader::fields::m_key_m_str)
                          : nullptr;
        }

        /// The device's ShaderDestroy on a slot (its slot 69, as CShaderEffect::~CShaderEffect calls it).
        void Release(CGxShader** slot)
        {
            void* device = *reinterpret_cast<void**>(off::g_theGxDevicePtr);
            if (!device || !*reinterpret_cast<const int32_t*>(off::CShaderEffect::s_enableShaders))
                return;   // as the client's destructor: no program given back without the programs on
            reinterpret_cast<void(__fastcall*)(void*, void*, CGxShader**)>(
                (*reinterpret_cast<void* const* const*>(device))[off::CGxDeviceD3d::vftable_slot::ShaderDestroy])(device, nullptr, slot);
        }

        void Free(Twin& t)
        {
            if (!t.effect)
                return;
            render::fadetwin::ReleaseTwin(*t.effect, &Release);
            ::operator delete(t.effect);
            t.effect = nullptr;
        }

        CShaderEffect* MakeTwin(CShaderEffect* effect, char (&family)[render::combiner::kCombinerNameSize], TwinMiss& miss)
        {
            if (!render::combiner::FamilyOf(KeyOf(effect->m_pixelShaders[0]), family))
                return miss = TwinMiss::NoPixel, nullptr;
            programs::FadeMiss why = programs::FadeMiss::None;
            void* const* programs = programs::FadePixels(family, &why);
            if (!programs) {
                miss = why == programs::FadeMiss::NotCombiner   ? TwinMiss::NotCombiner
                       : why == programs::FadeMiss::NotEmbedded ? TwinMiss::NotEmbedded
                                                                : TwinMiss::Refused;
                return nullptr;
            }
            // Ours, zeroed (its hash links empty: in no list of the client's), the client's pass and vertex programs and our
            // pixel programs in its 16 permutations (the same order: shadow value, PCF, alpha test), each held.
            void* memory = ::operator new(sizeof(CShaderEffect), std::nothrow);
            if (!memory)
                return miss = TwinMiss::NoEffect, nullptr;
            std::memset(memory, 0, sizeof(CShaderEffect));
            auto* twin = static_cast<CShaderEffect*>(memory);
            render::fadetwin::CopyTwin(*twin, *effect, programs);
            return twin;
        }
    }

    bool FadesDrawable()
    {
        return *reinterpret_cast<const int32_t*>(off::CShaderEffect::s_enableShaders) && programs::DeviceRunsShaderModel3();
    }

    CShaderEffect* FadeTwin(CShaderEffect* effect)
    {
        if (!effect || !FadesDrawable())
            return nullptr;
        const auto it = g_twins.find(effect);
        if (it != g_twins.end()) {
            if (it->second.vertex == effect->m_vertexShaders[0] && it->second.pixel == effect->m_pixelShaders[0])
                return it->second.effect;
            Free(it->second);   // another effect at the address of one freed
            g_twins.erase(it);
        }
        char family[render::combiner::kCombinerNameSize] = {};
        TwinMiss miss = TwinMiss::NoPixel;
        CShaderEffect* twin = MakeTwin(effect, family, miss);
        ++(twin ? g_counts.twins : g_counts.without);
        if (!twin)
            ++g_counts.miss[static_cast<uint32_t>(miss)];
        ByFamily& by = g_byFamily[family[0] ? family : "(none)"];
        ++(twin ? by.twins : by.without);
        g_twins.emplace(effect, Twin{twin, effect->m_vertexShaders[0], effect->m_pixelShaders[0]});
        return twin;
    }

    void ForgetTwins()
    {
        for (auto& [effect, twin] : g_twins)
            Free(twin);
        g_twins.clear();
    }

    const EffectCounters& EffectCountsNow() { return g_counts; }

    std::string EffectsByCombiner()
    {
        std::string out;
        for (const auto& [family, by] : g_byFamily)
            out += (out.empty() ? "" : ", ") + family + " " + std::to_string(by.twins) + "/" + std::to_string(by.without);
        return out.empty() ? "none" : out;
    }
}
