// SPDX-License-Identifier: GPL-3.0-or-later
// The C++ side of wxl.gxnative: a small class over the table, and the traits that make Service<GxNative> work.

#pragma once

#include "api/GxNativeApi.h"

#include <wxl/Service.hpp>

#include <cstddef>
#include <cstdint>
#include <cstring>

class GxNative
{
public:
    GxNative() = default;
    explicit GxNative(const WXL_GxNativeApi* api) : m_api(api) {}

    bool Available() const { return m_api->Available() != 0; }
    uint32_t ApiVersion() const { return m_api->apiVersion; }

    static WXL_GxNativePass Make(const char* name, const void* params = nullptr, uint32_t paramBytes = 0)
    {
        WXL_GxNativePass pass;
        std::memset(&pass, 0, sizeof pass);
        pass.structSize = sizeof pass;
        pass.name       = name;
        pass.params     = params;
        pass.paramBytes = paramBytes;
        return pass;
    }

    uint32_t    Pass(const WXL_GxNativePass& pass) const { return m_api->Pass(&pass); }
    const char* LastError() const { return m_api->LastError(); }

    WXL_GxNativeFrame Frame() const
    {
        WXL_GxNativeFrame frame;
        std::memset(&frame, 0, sizeof frame);
        frame.structSize = sizeof frame;
        m_api->GetFrame(&frame);
        return frame;
    }

    WXL_GxNativeScene Scene() const
    {
        WXL_GxNativeScene scene;
        std::memset(&scene, 0, sizeof scene);
        scene.structSize = sizeof scene;
        if (m_api->apiVersion >= 3 && m_api->structSize >= offsetof(WXL_GxNativeApi, GetScene) + sizeof(void*)) m_api->GetScene(&scene);
        return scene;
    }

private:
    const WXL_GxNativeApi* m_api = nullptr;
};

template <>
struct wxl::ServiceTraits<GxNative>
{
    using Table                           = WXL_GxNativeApi;
    static constexpr const char* kName    = WXL_GXNATIVE_API_NAME;
    static constexpr uint32_t    kVersion = WXL_GXNATIVE_API_MIN_VERSION;
};
