// SPDX-License-Identifier: GPL-3.0-or-later
// Binary recipe builder for offloading character skin-sheet composition to the 64-bit native renderer host.

#pragma once

#include "character/sheet/SheetCompose.hpp"
#include "wxl/offsets/free/G.hpp"

#include <cstdint>
#include <cstring>
#include <string_view>
#include <vector>

namespace wxl_modern_m2::character::sheet
{
    constexpr uint32_t kRecipeMagic     = 0x534B4E31u; // 'SKN1'
    constexpr uint32_t kRecipePitchMask = 0x53000000u; // 'S' << 24

    inline bool HostCompositorActive()
    {
        const auto* gx = *reinterpret_cast<const uint8_t* const*>(::wxl::offsets::g_theGxDevicePtr);
        return gx && *reinterpret_cast<void* const*>(gx + 0x3908) == nullptr;
    }

    class RecipeBuilder
    {
    public:
        RecipeBuilder(uint32_t w, uint32_t h, bool retailOverlay)
        {
            m_bytes.resize(12, 0);
            Put32(0, kRecipeMagic);
            Put16(4, static_cast<uint16_t>(w));
            Put16(6, static_cast<uint16_t>(h));
            Put16(8, 0);
            Put16(10, retailOverlay ? 1u : 0u);
        }

        void AddLayer(uint8_t kind, uint8_t blend, const Rect& rect, std::string_view path,
                      const uint8_t* inlineBytes = nullptr, size_t inlineSize = 0)
        {
            if (rect.Empty())
                return;
            const uint16_t pathLen   = static_cast<uint16_t>(path.size() > 0xFFFFu ? 0xFFFFu : path.size());
            const uint32_t inlineLen = static_cast<uint32_t>(inlineSize);
            const size_t   at        = m_bytes.size();
            m_bytes.resize(at + 16 + pathLen + inlineLen);
            m_bytes[at + 0] = kind;
            m_bytes[at + 1] = blend;
            Put16(at + 2, static_cast<uint16_t>(rect.x));
            Put16(at + 4, static_cast<uint16_t>(rect.y));
            Put16(at + 6, static_cast<uint16_t>(rect.w));
            Put16(at + 8, static_cast<uint16_t>(rect.h));
            Put16(at + 10, pathLen);
            Put32(at + 12, inlineLen);
            if (pathLen)
                std::memcpy(m_bytes.data() + at + 16, path.data(), pathLen);
            if (inlineLen && inlineBytes)
                std::memcpy(m_bytes.data() + at + 16 + pathLen, inlineBytes, inlineLen);
            ++m_layers;
            Put16(8, m_layers);
        }

        std::vector<uint8_t> Finish() { return std::move(m_bytes); }

    private:
        void Put16(size_t at, uint16_t v) { std::memcpy(m_bytes.data() + at, &v, 2); }
        void Put32(size_t at, uint32_t v) { std::memcpy(m_bytes.data() + at, &v, 4); }

        std::vector<uint8_t> m_bytes;
        uint16_t             m_layers = 0;
    };
}
