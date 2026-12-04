// SPDX-License-Identifier: GPL-3.0-or-later
// A fade twin's hold on the programs it shares with the client, device-free. The client counts the holders of a program
// (CGxShader 0x1C): CGxDevice::ShaderCreate adds one for each effect that names it, and each effect's destructor gives
// its own back through the device's ShaderDestroy (CShaderEffect::~CShaderEffect, Wow.exe 0x00873C20: every one of its
// 90 vertex and 16 pixel programs; CGxDeviceD3d::ShaderDestroy 0x006AA190 frees the program at the last). A twin that
// copies the pointers of another effect's programs must hold them too, and give them back once: else the programs are
// given back once more than they were held and freed while the client still names them (the crash in ShaderDestroy at
// World::Destroy, CMapObj::DestroyGlobalList 0x008764D0 destroying every effect of the effect manager's list).

#pragma once

#include "client/Types.hpp"

#include "wxl/offsets/CGxShader.hpp"

#include <cstdint>
#include <cstring>

namespace wxl_modern_m2::render::fadetwin
{
    /// A program's holder count (CGxShader 0x1C).
    inline uint32_t& Holders(client::CGxShader* shader)
    {
        return *reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(shader) + ::wxl::offsets::CGxShader::fields::m_refCount);
    }

    /// `twin` made `effect` with `pixels` (16 programs) for pixel programs: its pass and vertex programs, each program it
    /// names held once more.
    inline void CopyTwin(client::CShaderEffect& twin, const client::CShaderEffect& effect, void* const* pixels)
    {
        twin.m_fixedFuncPassCount = effect.m_fixedFuncPassCount;
        std::memcpy(twin.m_colorOps, effect.m_colorOps, sizeof twin.m_colorOps);
        std::memcpy(twin.m_alphaOps, effect.m_alphaOps, sizeof twin.m_alphaOps);
        std::memcpy(twin.m_vertexShaders, effect.m_vertexShaders, sizeof twin.m_vertexShaders);
        for (uint32_t k = 0; k < 16; ++k)
            twin.m_pixelShaders[k] = static_cast<client::CGxShader*>(pixels[k]);
        for (client::CGxShader* s : twin.m_vertexShaders)
            if (s)
                ++Holders(s);
        for (client::CGxShader* s : twin.m_pixelShaders)
            if (s)
                ++Holders(s);
    }

    /// The twin's programs given back, each once, as the client's destructor gives an effect's back (`release(slot)`: the
    /// device's ShaderDestroy on the slot), the slots emptied.
    template <class Release>
    void ReleaseTwin(client::CShaderEffect& twin, Release&& release)
    {
        for (client::CGxShader*& s : twin.m_vertexShaders)
            if (s)
                release(&s), s = nullptr;
        for (client::CGxShader*& s : twin.m_pixelShaders)
            if (s)
                release(&s), s = nullptr;
    }
}
