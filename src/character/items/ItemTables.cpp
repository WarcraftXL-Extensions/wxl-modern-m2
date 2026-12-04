// SPDX-License-Identifier: GPL-3.0-or-later
// The retail item tables through the wxl.db2 service (character/items/ItemTables.hpp).

#include "character/items/ItemTables.hpp"

#include "wxl/Db2.hpp"
#include "wxl/Log.hpp"
#include "wxl/db2/CharacterLoadout.h"
#include "wxl/db2/CharacterLoadoutItem.h"
#include "wxl/db2/ChrRaces.h"
#include "wxl/db2/ComponentModelFileData.h"
#include "wxl/db2/ComponentTextureFileData.h"
#include "wxl/db2/HelmetGeosetData.h"
#include "wxl/db2/Item.h"
#include "wxl/db2/ItemAppearance.h"
#include "wxl/db2/ItemDisplayInfo.h"
#include "wxl/db2/ItemDisplayInfoMaterialRes.h"
#include "wxl/db2/ItemDisplayInfoModelMatRes.h"
#include "wxl/db2/ItemModifiedAppearance.h"
#include "wxl/db2/ModelFileData.h"
#include "wxl/db2/TextureFileData.h"

#include <algorithm>
#include <chrono>
#include <mutex>
#include <string>
#include <tuple>
#include <unordered_map>
#include <utility>

namespace wxl_modern_m2::character::items
{
    namespace
    {
        const wxl::Service<wxl::Db2> g_db2;
        wxl::Db2 g_given; ///< UseDb2's table, else none
        std::recursive_mutex g_lock;

        /// The table's typed API when its file is read (Status 1), else null and the file with why in `missing`:
        /// Status 0 (or no such table in the service) not deployed, Status -1 refused.
        template <class Api>
        const Api* Open(const wxl::Db2& db2, const char* file, std::string& missing)
        {
            const Api* api = db2.Get<Api>();
            const int status = api ? api->Status() : 0;
            if (status == 1)
                return api;
            missing += (missing.empty() ? "" : "; ") + std::string(file) +
                       (status < 0 ? " (refused: the file does not match the declaration)" : " (not deployed)");
            return nullptr;
        }

        /// A row to fill: its structSize set, as every typed call asks.
        template <class Row>
        Row Fresh()
        {
            Row row{};
            row.structSize = sizeof row;
            return row;
        }

        using Pairs = std::vector<std::pair<uint32_t, uint32_t>>;

        template <class T>
        auto Range(const std::vector<T>& v, uint32_t key)
        {
            return std::equal_range(v.begin(), v.end(), key, [](const auto& a, const auto& b) {
                if constexpr (std::is_same_v<std::decay_t<decltype(a)>, uint32_t>)
                    return a < std::get<0>(b);
                else if constexpr (std::is_same_v<std::decay_t<decltype(b)>, uint32_t>)
                    return std::get<0>(a) < b;
                else
                    return std::get<0>(a) < std::get<0>(b);
            });
        }

        class Db2Tables final : public Source
        {
        public:
            bool Ready()
            {
                std::lock_guard<std::recursive_mutex> guard(g_lock);
                if (!m_tried)
                    Load();
                return m_ready;
            }

            uint32_t DisplayOfItem(uint32_t itemId) override
            {
                if (!Ready())
                    return 0;
                const auto it = std::lower_bound(m_itemAppearance.begin(), m_itemAppearance.end(), std::make_pair(itemId, 0u));
                if (it == m_itemAppearance.end() || it->first != itemId)
                    return 0;
                auto row = Fresh<WXL_Db2ItemAppearanceRow>();
                return m_ia->Find(it->second, &row) ? row.itemDisplayInfoId : 0;
            }

            bool Display(uint32_t displayId, items::Display& out) override
            {
                if (!Ready() || !displayId)
                    return false;
                auto row = Fresh<WXL_Db2ItemDisplayInfoRow>();
                if (!m_idi->Find(displayId, &row))
                    return false;
                out = {};
                out.id = displayId;
                out.geosetOverride = static_cast<int32_t>(row.geosetGroupOverride);
                for (uint32_t i = 0; i < 2; ++i)
                {
                    out.modelRes[i] = row.modelResourcesId[i];
                    out.modelMat[i] = row.modelMaterialResourcesId[i];
                    out.modelType[i] = static_cast<int32_t>(row.modelType[i]);
                    out.helmVis[i] = row.helmetGeosetVis[i];
                }
                for (uint32_t i = 0; i < 6; ++i)
                {
                    out.geoset[i] = row.geosetGroup[i];
                    out.attachGeoset[i] = row.attachmentGeosetGroup[i];
                }
                out.flags = row.flags;
                out.itemVisual = row.itemVisual;
                out.particleColor = row.particleColorId;
                return true;
            }

            void Materials(uint32_t displayId, std::vector<Material>& out) override
            {
                out.clear();
                if (!Ready())
                    return;
                const auto [b, e] = Range(m_materials, displayId);
                for (auto it = b; it != e; ++it)
                    out.push_back({std::get<1>(*it), std::get<2>(*it)});
            }

            void ModelMaterials(uint32_t displayId, std::vector<ModelMaterial>& out) override
            {
                out.clear();
                if (!Ready())
                    return;
                const auto [b, e] = Range(m_modelMaterials, displayId);
                for (auto it = b; it != e; ++it)
                    out.push_back({std::get<1>(*it), std::get<2>(*it), std::get<3>(*it)});
            }

            void Textures(uint32_t matRes, std::vector<FileInfo>& out) override
            {
                out.clear();
                if (!Ready())
                    return;
                const auto [b, e] = Range(m_textures, matRes);
                auto row = Fresh<WXL_Db2ComponentTextureFileDataRow>();
                for (auto it = b; it != e; ++it)
                {
                    FileInfo f;
                    f.fdid = it->second;
                    if (m_ctfd && m_ctfd->Find(f.fdid, &row))
                    {
                        f.known = true;
                        f.gender = static_cast<int32_t>(row.genderIndex);
                        f.cls = static_cast<int32_t>(row.classId);
                        f.race = static_cast<int32_t>(row.raceId);
                    }
                    out.push_back(f);
                }
            }

            void Models(uint32_t modelRes, std::vector<FileInfo>& out) override
            {
                out.clear();
                if (!Ready())
                    return;
                const auto [b, e] = Range(m_models, modelRes);
                auto row = Fresh<WXL_Db2ComponentModelFileDataRow>();
                for (auto it = b; it != e; ++it)
                {
                    FileInfo f;
                    f.fdid = it->second;
                    if (m_cmfd && m_cmfd->Find(f.fdid, &row))
                    {
                        f.known = true;
                        f.gender = static_cast<int32_t>(row.genderIndex);
                        f.cls = static_cast<int32_t>(row.classId);
                        f.race = static_cast<int32_t>(row.raceId);
                        f.position = static_cast<int32_t>(row.positionIndex);
                    }
                    out.push_back(f);
                }
            }

            void HelmetHides(uint32_t visId, uint32_t race, std::vector<uint32_t>& out) override
            {
                out.clear();
                if (!Ready())
                    return;
                const auto [b, e] = Range(m_helmet, visId);
                for (auto it = b; it != e; ++it)
                    if (std::get<1>(*it) == race)
                        out.push_back(std::get<2>(*it));
            }

            void Fallbacks(uint32_t race, uint32_t sex, uint32_t& modelRace, uint32_t& textureRace) override
            {
                modelRace = textureRace = 0;
                if (!Ready() || !m_races)
                    return;
                auto row = Fresh<WXL_Db2ChrRacesRow>();
                if (m_races->Find(race, &row))
                {
                    modelRace = sex ? row.femaleModelFallbackRaceId : row.maleModelFallbackRaceId;
                    textureRace = sex ? row.femaleTextureFallbackRaceId : row.maleTextureFallbackRaceId;
                }
            }

            uint32_t RaceBit(uint32_t race)
            {
                if (Ready() && m_races)
                {
                    auto row = Fresh<WXL_Db2ChrRacesRow>();
                    if (m_races->Find(race, &row))
                        return row.playableRaceBit;
                }
                return race >= 1 && race <= 32 ? race - 1 : 0xFFFFFFFFu;
            }

            uint32_t InventoryType(uint32_t itemId)
            {
                std::lock_guard<std::recursive_mutex> guard(g_lock);
                if (!Ready())
                    return 0;
                if (!m_itemTried)
                {
                    m_itemTried = true;
                    std::string missing;
                    m_item = Open<WXL_Db2ItemApi>(*m_db2, "item.db2", missing);
                    if (!m_item)
                        wxl::Log::Info("items: {}: a creation outfit's item of no 3.3.5 row takes its slot from its ItemAppearance.DisplayType",
                                       missing.c_str());
                }
                auto row = Fresh<WXL_Db2ItemRow>();
                return m_item && m_item->Find(itemId, &row) ? row.inventoryType : 0;
            }

            uint32_t DisplayType(uint32_t itemId)
            {
                if (!Ready())
                    return 0xFFFFFFFFu;
                const auto it = std::lower_bound(m_itemAppearance.begin(), m_itemAppearance.end(), std::make_pair(itemId, 0u));
                if (it == m_itemAppearance.end() || it->first != itemId)
                    return 0xFFFFFFFFu;
                auto row = Fresh<WXL_Db2ItemAppearanceRow>();
                return m_ia->Find(it->second, &row) ? row.displayType : 0xFFFFFFFFu;
            }

            std::vector<uint32_t> Loadout(uint32_t purpose, uint32_t classId, uint32_t race)
            {
                std::lock_guard<std::recursive_mutex> guard(g_lock);
                std::vector<uint32_t> out;
                if (!Ready())
                    return out;
                if (!m_loadoutTried)
                {
                    m_loadoutTried = true;
                    std::string missing;
                    m_loadout = Open<WXL_Db2CharacterLoadoutApi>(*m_db2, "characterloadout.db2", missing);
                    m_loadoutItem = Open<WXL_Db2CharacterLoadoutItemApi>(*m_db2, "characterloadoutitem.db2", missing);
                    if (!m_loadout || !m_loadoutItem)
                        wxl::Log::Warn("items: {}: the creation screen keeps CharStartOutfit", missing.c_str());
                }
                if (!m_loadout || !m_loadoutItem)
                    return out;
                const uint32_t bit = RaceBit(race);
                std::vector<uint32_t> loadouts;
                auto loadout = Fresh<WXL_Db2CharacterLoadoutRow>();
                for (uint32_t i = 0, n = m_loadout->Count(); i < n; ++i)
                {
                    if (!m_loadout->At(i, &loadout) || loadout.purpose != purpose || loadout.chrClassId != classId)
                        continue;
                    const uint32_t mask = bit < 64 ? loadout.racemask[bit / 32] : 0;
                    if (bit < 64 && ((mask >> (bit % 32)) & 1))
                        loadouts.push_back(loadout.id);
                }
                auto item = Fresh<WXL_Db2CharacterLoadoutItemRow>();
                for (uint32_t i = 0, n = m_loadoutItem->Count(); i < n; ++i)
                    if (m_loadoutItem->At(i, &item) && std::find(loadouts.begin(), loadouts.end(), item.characterLoadoutId) != loadouts.end())
                        out.push_back(item.itemId);
                return out;
            }

        private:
            void Load()
            {
                m_tried = true;
                m_db2 = g_given ? &g_given : g_db2.Get();
                if (!m_db2)
                {
                    wxl::Log::Warn("items: no wxl.db2 service (wxl-db2 not loaded): every worn item keeps its 3.3.5 appearance");
                    return;
                }
                const auto start = std::chrono::steady_clock::now();
                std::string missing, optional;
                const auto* ima = Open<WXL_Db2ItemModifiedAppearanceApi>(*m_db2, "itemmodifiedappearance.db2", missing);
                m_ia = Open<WXL_Db2ItemAppearanceApi>(*m_db2, "itemappearance.db2", missing);
                m_idi = Open<WXL_Db2ItemDisplayInfoApi>(*m_db2, "itemdisplayinfo.db2", missing);
                const auto* matRes = Open<WXL_Db2ItemDisplayInfoMaterialResApi>(*m_db2, "itemdisplayinfomaterialres.db2", optional);
                const auto* modelMatRes = Open<WXL_Db2ItemDisplayInfoModelMatResApi>(*m_db2, "itemdisplayinfomodelmatres.db2", optional);
                const auto* tfd = Open<WXL_Db2TextureFileDataApi>(*m_db2, "texturefiledata.db2", optional);
                const auto* mfd = Open<WXL_Db2ModelFileDataApi>(*m_db2, "modelfiledata.db2", optional);
                m_ctfd = Open<WXL_Db2ComponentTextureFileDataApi>(*m_db2, "componenttexturefiledata.db2", optional);
                m_cmfd = Open<WXL_Db2ComponentModelFileDataApi>(*m_db2, "componentmodelfiledata.db2", optional);
                const auto* helmet = Open<WXL_Db2HelmetGeosetDataApi>(*m_db2, "helmetgeosetdata.db2", optional);
                m_races = Open<WXL_Db2ChrRacesApi>(*m_db2, "chrraces.db2", optional);

                // ItemModifiedAppearance: an item's modifier 0, its lowest OrderIndex; an item of no modifier 0, its
                // lowest modifier (not confirmed against the retail client). 3 901 items of 12.1.7 have rows of other
                // modifiers alone, among them the rogue's Preview gear (180556, 180559, 180560, 180561: modifier 3
                // only).
                if (ima)
                {
                    std::unordered_map<uint32_t, std::tuple<uint32_t, uint32_t, uint32_t>> best; // item -> (modifier, order, appearance)
                    auto row = Fresh<WXL_Db2ItemModifiedAppearanceRow>();
                    for (uint32_t i = 0, n = ima->Count(); i < n; ++i)
                    {
                        if (!ima->At(i, &row))
                            continue;
                        const uint32_t modifier = row.itemAppearanceModifierId;
                        const uint32_t item = row.itemId, order = row.orderIndex;
                        const uint32_t appearance = row.itemAppearanceId;
                        const auto it = best.find(item);
                        if (it == best.end() || std::make_pair(modifier, order) < std::make_pair(std::get<0>(it->second), std::get<1>(it->second)))
                            best[item] = {modifier, order, appearance};
                    }
                    m_itemAppearance.reserve(best.size());
                    for (const auto& [item, v] : best)
                    {
                        m_itemAppearance.push_back({item, std::get<2>(v)});
                        m_otherModifier += std::get<0>(v) != 0;
                    }
                    std::sort(m_itemAppearance.begin(), m_itemAppearance.end());
                }
                if (matRes)
                {
                    auto row = Fresh<WXL_Db2ItemDisplayInfoMaterialResRow>();
                    for (uint32_t i = 0, n = matRes->Count(); i < n; ++i)
                        if (matRes->At(i, &row))
                            m_materials.push_back({row.itemDisplayInfoId, row.componentSection, row.materialResourcesId});
                    std::stable_sort(m_materials.begin(), m_materials.end(), [](const auto& a, const auto& b) { return std::get<0>(a) < std::get<0>(b); });
                }
                if (modelMatRes)
                {
                    auto row = Fresh<WXL_Db2ItemDisplayInfoModelMatResRow>();
                    for (uint32_t i = 0, n = modelMatRes->Count(); i < n; ++i)
                        if (modelMatRes->At(i, &row))
                            m_modelMaterials.push_back({row.itemDisplayInfoId, row.materialResourcesId, row.textureType, row.modelIndex});
                    std::stable_sort(m_modelMaterials.begin(), m_modelMaterials.end(), [](const auto& a, const auto& b) { return std::get<0>(a) < std::get<0>(b); });
                }
                if (tfd)
                {
                    // The files of usage 0 only.
                    auto row = Fresh<WXL_Db2TextureFileDataRow>();
                    for (uint32_t i = 0, n = tfd->Count(); i < n; ++i)
                        if (tfd->At(i, &row) && row.usageType == 0)
                            m_textures.push_back({row.materialResourcesId, row.id});
                    std::stable_sort(m_textures.begin(), m_textures.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
                }
                if (mfd)
                {
                    auto row = Fresh<WXL_Db2ModelFileDataRow>();
                    for (uint32_t i = 0, n = mfd->Count(); i < n; ++i)
                        if (mfd->At(i, &row))
                            m_models.push_back({row.modelResourcesId, row.id});
                    std::stable_sort(m_models.begin(), m_models.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
                }
                if (helmet)
                {
                    auto row = Fresh<WXL_Db2HelmetGeosetDataRow>();
                    for (uint32_t i = 0, n = helmet->Count(); i < n; ++i)
                        if (helmet->At(i, &row))
                            m_helmet.push_back({row.helmetGeosetVisDataId, row.raceId, row.hideGeosetGroup});
                    std::stable_sort(m_helmet.begin(), m_helmet.end(), [](const auto& a, const auto& b) { return std::get<0>(a) < std::get<0>(b); });
                }
                m_ready = m_itemAppearance.size() && m_ia && m_idi;
                const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
                if (!m_ready)
                    wxl::Log::Warn("items: the retail item tables are not read ({}): every worn item keeps its 3.3.5 appearance (RetailItems)",
                                   missing.empty() ? "no item of modifier 0" : missing.c_str());
                else
                    wxl::Log::Info("items: retail item tables read in {:.0f} ms: {} items of an appearance ({} of no modifier 0: their lowest), {} body textures, {} model textures, "
                                   "{} texture files, {} model files, {} helmet rows{}{}",
                                   ms, m_itemAppearance.size(), m_otherModifier, m_materials.size(), m_modelMaterials.size(), m_textures.size(), m_models.size(),
                                   m_helmet.size(), optional.empty() ? "" : "; not read: ", optional.c_str());
            }

            const wxl::Db2* m_db2 = nullptr;
            bool m_tried = false, m_ready = false, m_itemTried = false, m_loadoutTried = false;
            size_t m_otherModifier = 0;
            const WXL_Db2ItemAppearanceApi* m_ia = nullptr;
            const WXL_Db2ItemDisplayInfoApi* m_idi = nullptr;
            const WXL_Db2ComponentTextureFileDataApi* m_ctfd = nullptr;
            const WXL_Db2ComponentModelFileDataApi* m_cmfd = nullptr;
            const WXL_Db2ChrRacesApi* m_races = nullptr;
            const WXL_Db2ItemApi* m_item = nullptr;
            const WXL_Db2CharacterLoadoutApi* m_loadout = nullptr;
            const WXL_Db2CharacterLoadoutItemApi* m_loadoutItem = nullptr;
            Pairs m_itemAppearance;                                         // item -> ItemAppearance
            std::vector<std::tuple<uint32_t, uint32_t, uint32_t>> m_materials; // display, section, material
            std::vector<std::tuple<uint32_t, uint32_t, uint32_t, uint32_t>> m_modelMaterials; // display, material, type, model
            Pairs m_textures;                                               // material -> file
            Pairs m_models;                                                 // model resource -> file
            std::vector<std::tuple<uint32_t, uint32_t, uint32_t>> m_helmet; // vis, race, group
        };

        Db2Tables g_tables;
    }

    Source& Tables() { return g_tables; }
    bool Ready() { return g_tables.Ready(); }
    uint32_t RetailInventoryType(uint32_t itemId) { return g_tables.InventoryType(itemId); }
    uint32_t AppearanceDisplayType(uint32_t itemId) { return g_tables.DisplayType(itemId); }

    uint32_t InventoryTypeOfDisplayType(uint32_t displayType)
    {
        // ItemAppearance.DisplayType -> Item.InventoryType, counted over every 12.1.7 item of an appearance of modifier 0
        // (item.db2, itemmodifiedappearance.db2 and itemappearance.db2): 0 head (1), 1 shoulders (3), 2 shirt (4), 3
        // chest (5; or robe 20, the same slot), 4 waist (6), 5 legs (7), 6 feet (8), 7 wrists (9), 8 hands (10), 9 back
        // (16), 10 tabard (19), 13 shield (14), 14 ammo (24), 15 held in the off hand (23). 11 is any melee weapon (13
        // one-hand 12 819, 17 two-hand 8 914, 21 main hand, 22 off hand...): read as one-hand, the client's main hand
        // (an off-hand weapon, 201 items, goes to the main hand: not confirmed against retail); 12 any ranged weapon (26
        // gun or crossbow 2 662, 15 bow 1 151, 25 thrown): read as a bow (not confirmed against retail).
        static constexpr uint32_t kTypes[] = {1, 3, 4, 5, 6, 7, 8, 9, 10, 16, 19, 13, 15, 14, 24, 23};
        return displayType < sizeof(kTypes) / sizeof(kTypes[0]) ? kTypes[displayType] : 0;
    }
    std::vector<uint32_t> LoadoutItems(uint32_t purpose, uint32_t classId, uint32_t race) { return g_tables.Loadout(purpose, classId, race); }

    void UseDb2(const WXL_Db2Api* table)
    {
        std::lock_guard<std::recursive_mutex> guard(g_lock);
        g_given = wxl::Db2(table);
        g_tables = Db2Tables{};
    }
}
