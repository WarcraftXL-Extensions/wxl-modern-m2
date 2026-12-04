// SPDX-License-Identifier: GPL-3.0-or-later
// The texture slots of the retail character models, bound from their look (CharacterGeosets.hpp).

#include "character/looks/CharacterGeosets.hpp"

#include "bind/FileNames.hpp"
#include "character/looks/CharacterGeosetsInternal.hpp"
#include "character/sheet/SlotTextures.hpp"

#include "wxl/Log.hpp"

#include <algorithm>
#include <mutex>
#include <set>
#include <tuple>
#include <vector>

namespace wxl_modern_m2::character
{
    using namespace wxl_modern_m2::client;
    using namespace detail;

    namespace
    {
        /// The skin sheet: the slot the client's component composes (M2 texture type 1, TEX_COMPONENT_SKIN).
        constexpr uint32_t kSkinSheet = 1;

        /// Logs a slot once per ChrModel, slot and material: the file bound, or why none.
        void TellSlot(uint32_t chrModel, uint32_t slot, uint32_t layers, uint32_t material, const char* name)
        {
            static std::mutex lock;
            static std::set<std::tuple<uint32_t, uint32_t, uint32_t>> told;
            std::lock_guard<std::mutex> guard(lock);
            if (told.size() >= 512 || !told.insert({chrModel, slot, material}).second)
                return;
            if (!name)
                wxl::Log::Warn("characters: ChrModel {} texture slot {}: material {} names no file (wxl.fdid): left as it is", chrModel, slot, material);
            else if (layers > 1)
                wxl::Log::Warn("characters: ChrModel {} texture slot {}: {} layers to compose, the first bound ({}, material {}) until the "
                               "composition", chrModel, slot, layers, name, material);
            else
                wxl::Log::Info("characters: ChrModel {} texture slot {}: {} (material {})", chrModel, slot, name, material);
        }
    }

    void BindLookTextures(CM2Model* model, const Look& look)
    {
        if (!model || !g_textures)
            return;
        // The slots in the order of their first layer (the recipe's layers come sorted by Layer).
        std::vector<uint32_t> slots;
        for (const WXL_TextureLayer& layer : look.layers)
            if (layer.textureType != kSkinSheet && std::find(slots.begin(), slots.end(), layer.textureType) == slots.end())
                slots.push_back(layer.textureType);
        for (uint32_t slot : slots)
        {
            const WXL_TextureLayer* first = nullptr;
            std::vector<const WXL_TextureLayer*> layers;
            for (const WXL_TextureLayer& layer : look.layers)
                if (layer.textureType == slot)
                    first = first ? first : &layer, layers.push_back(&layer);
            const uint32_t count = static_cast<uint32_t>(layers.size());
            // A slot of several layers (the eye colour under the Eyesight option's blind eye): its layers composed into
            // one texture (RetailSlotLayers), the cache's own; else its first layer alone, as before.
            if (count > 1)
                if (void* composed = ::wxl_modern_m2::character::slots::Composed(look.chrModel, slot, layers))
                {
                    stock::ReplaceTexture(model, nullptr, slot, static_cast<CTexture*>(composed));
                    continue;
                }
            // TextureFileData's file of the material (usage 0: every goblin row), as wxl.fdid names it.
            const char* name = bind::MaterialTexture(first->materialResourceId);
            if (!name || !*name)
            {
                TellSlot(look.chrModel, slot, count, first->materialResourceId, nullptr);
                continue;
            }
            // As the client makes a model's texture (CM2Shared::Initialize): linear, mipmapped, wrapped.
            CGxTexFlags flags;
            stock::CGxTexFlags_ctor(&flags, nullptr, GxTex_Linear, 0, 0, 0, 0, 0, 1, 0, 0, 0);
            flags.m_filter = GxTex_LinearMipLinear;
            flags.m_wrapU = 1;
            flags.m_wrapV = 1;
            if (CTexture* texture = stock::TextureCreate(name, flags, &stock::GetGlobalStatusObj(), 0))
            {
                stock::ReplaceTexture(model, nullptr, slot, texture);
                stock::HandleClose(reinterpret_cast<HOBJECT__*>(texture));
            }
            TellSlot(look.chrModel, slot, count, first->materialResourceId, name);
        }
    }
}
