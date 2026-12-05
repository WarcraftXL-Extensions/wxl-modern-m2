// SPDX-License-Identifier: GPL-3.0-or-later
// The skin-sheet recipe (wxl/m2/SkinSheetRecipe.hpp) built for a renderer that composes the sheet itself, in place of
// the sheet's texels (render/Configuration.hpp: a renderer that draws the GX stream itself).

#pragma once

#include "character/sheet/SheetCompose.hpp"

#include "wxl/m2/SkinSheetRecipe.hpp"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string_view>
#include <vector>

namespace wxl_modern_m2::character::sheet
{
    namespace recipe = ::wxl::m2::skinsheet;

    class RecipeBuilder
    {
    public:
        RecipeBuilder(uint32_t w, uint32_t h, bool retailOverlay)
        {
            recipe::RecipeHeader header{};
            header.magic = recipe::kRecipeMagic;
            header.width = static_cast<uint16_t>(w);
            header.height = static_cast<uint16_t>(h);
            header.layerCount = 0;
            header.flags = retailOverlay ? recipe::kFlagRetailOverlay : uint16_t{0};
            m_bytes.resize(sizeof header);
            std::memcpy(m_bytes.data(), &header, sizeof header);
        }

        void AddLayer(uint8_t kind, uint8_t blend, const Rect& rect, std::string_view path,
                      const uint8_t* inlineBytes = nullptr, size_t inlineSize = 0)
        {
            if (rect.Empty())
                return;
            recipe::LayerHeader layer{};
            layer.kind = kind;
            layer.blend = blend;
            layer.x = static_cast<uint16_t>(rect.x);
            layer.y = static_cast<uint16_t>(rect.y);
            layer.w = static_cast<uint16_t>(rect.w);
            layer.h = static_cast<uint16_t>(rect.h);
            layer.pathLength = static_cast<uint16_t>(path.size() > recipe::kMaxPathLength ? recipe::kMaxPathLength : path.size());
            layer.inlineLength = static_cast<uint32_t>(inlineSize);
            const size_t at = m_bytes.size();
            m_bytes.resize(at + recipe::LayerSize(layer.pathLength, layer.inlineLength));
            std::memcpy(m_bytes.data() + at, &layer, sizeof layer);
            if (layer.pathLength)
                std::memcpy(m_bytes.data() + at + sizeof layer, path.data(), layer.pathLength);
            if (layer.inlineLength && inlineBytes)
                std::memcpy(m_bytes.data() + at + sizeof layer + layer.pathLength, inlineBytes, layer.inlineLength);
            ++m_layers;
            std::memcpy(m_bytes.data() + offsetof(recipe::RecipeHeader, layerCount), &m_layers, sizeof m_layers);
        }

        std::vector<uint8_t> Finish() { return std::move(m_bytes); }

    private:
        std::vector<uint8_t> m_bytes;
        uint16_t             m_layers = 0;
    };
}
