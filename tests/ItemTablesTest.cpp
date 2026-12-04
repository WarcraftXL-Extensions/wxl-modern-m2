// SPDX-License-Identifier: GPL-3.0-or-later
// The retail item tables' joins (character/items/ItemTables.hpp) without the client, through a made-up wxl.db2 (a
// WXL_Db2Api whose Table hands out typed tables holding made-up rows): the tables asked for (id and version), an item's
// appearance (modifier 0 by its lowest OrderIndex, else its lowest modifier), a display's row, materials, model
// materials, texture and model files with their component rows, the helmet's hidden groups, a race's fallbacks, an
// item's inventory type, a creation outfit by class and race bit; the tables missing or refused.

#include "Check.hpp"

#include "character/items/ItemTables.hpp"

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
#include <utility>
#include <vector>

using namespace wxl_modern_m2::character::items;
namespace items = wxl_modern_m2::character::items;

namespace
{
    /// A made-up typed table: its rows, and the Status it answers (1 read, 0 absent, -1 refused).
    template <class Api, class Row>
    struct Fake
    {
        static inline std::vector<Row> rows;
        static inline int status = 0;
        static inline Api api{};

        static int __cdecl Status() { return status; }
        static uint32_t __cdecl Count() { return status == 1 ? uint32_t(rows.size()) : 0u; }
        static int __cdecl At(uint32_t index, Row* out)
        {
            if (status != 1 || index >= rows.size())
                return 0;
            const uint32_t size = out->structSize;
            *out = rows[index];
            out->structSize = size;
            return 1;
        }
        static int __cdecl Find(uint32_t id, Row* out)
        {
            for (uint32_t i = 0; status == 1 && i < rows.size(); ++i)
                if (rows[i].id == id)
                    return At(i, out);
            return 0;
        }
        static void __cdecl Prefetch() {}

        static const void* Make()
        {
            api = Api{};
            api.structSize = sizeof api;
            api.apiVersion = wxl::Db2TableTraits<Api>::kVersion;
            api.Status = &Status;
            api.Count = &Count;
            api.At = &At;
            api.Find = &Find;
            api.Prefetch = &Prefetch;
            return &api;
        }
        static void Clear() { rows.clear(), status = 0; }
        /// Rows given: the table read.
        static void Set(std::vector<Row> given)
        {
            rows = std::move(given);
            for (Row& r : rows)
                r.structSize = sizeof(Row);
            status = 1;
        }
    };

    using ItemTable = Fake<WXL_Db2ItemApi, WXL_Db2ItemRow>;
    using LoadoutTable = Fake<WXL_Db2CharacterLoadoutApi, WXL_Db2CharacterLoadoutRow>;
    using LoadoutItemTable = Fake<WXL_Db2CharacterLoadoutItemApi, WXL_Db2CharacterLoadoutItemRow>;
    using ModifiedTable = Fake<WXL_Db2ItemModifiedAppearanceApi, WXL_Db2ItemModifiedAppearanceRow>;
    using AppearanceTable = Fake<WXL_Db2ItemAppearanceApi, WXL_Db2ItemAppearanceRow>;
    using DisplayTable = Fake<WXL_Db2ItemDisplayInfoApi, WXL_Db2ItemDisplayInfoRow>;
    using MaterialTable = Fake<WXL_Db2ItemDisplayInfoMaterialResApi, WXL_Db2ItemDisplayInfoMaterialResRow>;
    using ModelMatTable = Fake<WXL_Db2ItemDisplayInfoModelMatResApi, WXL_Db2ItemDisplayInfoModelMatResRow>;
    using TextureFileTable = Fake<WXL_Db2TextureFileDataApi, WXL_Db2TextureFileDataRow>;
    using ModelFileTable = Fake<WXL_Db2ModelFileDataApi, WXL_Db2ModelFileDataRow>;
    using ComponentTextureTable = Fake<WXL_Db2ComponentTextureFileDataApi, WXL_Db2ComponentTextureFileDataRow>;
    using ComponentModelTable = Fake<WXL_Db2ComponentModelFileDataApi, WXL_Db2ComponentModelFileDataRow>;
    using HelmetTable = Fake<WXL_Db2HelmetGeosetDataApi, WXL_Db2HelmetGeosetDataRow>;
    using RacesTable = Fake<WXL_Db2ChrRacesApi, WXL_Db2ChrRacesRow>;

    /// The tables the made-up service was asked for: id and version.
    std::vector<std::pair<uint32_t, uint32_t>> g_asked;

    const void* __cdecl Table(uint32_t id, uint32_t version)
    {
        g_asked.push_back({id, version});
        switch (id)
        {
        case WXL_DB2_TABLE_ITEM: return ItemTable::Make();
        case WXL_DB2_TABLE_CHARACTER_LOADOUT: return LoadoutTable::Make();
        case WXL_DB2_TABLE_CHARACTER_LOADOUT_ITEM: return LoadoutItemTable::Make();
        case WXL_DB2_TABLE_ITEM_MODIFIED_APPEARANCE: return ModifiedTable::Make();
        case WXL_DB2_TABLE_ITEM_APPEARANCE: return AppearanceTable::Make();
        case WXL_DB2_TABLE_ITEM_DISPLAY_INFO: return DisplayTable::Make();
        case WXL_DB2_TABLE_ITEM_DISPLAY_INFO_MATERIAL_RES: return MaterialTable::Make();
        case WXL_DB2_TABLE_ITEM_DISPLAY_INFO_MODEL_MAT_RES: return ModelMatTable::Make();
        case WXL_DB2_TABLE_TEXTURE_FILE_DATA: return TextureFileTable::Make();
        case WXL_DB2_TABLE_MODEL_FILE_DATA: return ModelFileTable::Make();
        case WXL_DB2_TABLE_COMPONENT_TEXTURE_FILE_DATA: return ComponentTextureTable::Make();
        case WXL_DB2_TABLE_COMPONENT_MODEL_FILE_DATA: return ComponentModelTable::Make();
        case WXL_DB2_TABLE_HELMET_GEOSET_DATA: return HelmetTable::Make();
        case WXL_DB2_TABLE_CHR_RACES: return RacesTable::Make();
        default: return nullptr;
        }
    }

    WXL_Db2Api g_api;

    /// Every table absent, then the made-up service given (the tables read again at the next item asked).
    void Clear()
    {
        ItemTable::Clear(), LoadoutTable::Clear(), LoadoutItemTable::Clear(), ModifiedTable::Clear(), AppearanceTable::Clear();
        DisplayTable::Clear(), MaterialTable::Clear(), ModelMatTable::Clear(), TextureFileTable::Clear(), ModelFileTable::Clear();
        ComponentTextureTable::Clear(), ComponentModelTable::Clear(), HelmetTable::Clear(), RacesTable::Clear();
        g_asked.clear();
        g_api = WXL_Db2Api{};
        g_api.structSize = sizeof g_api;
        g_api.apiVersion = WXL_DB2_API_VERSION;
        g_api.Table = &Table;
        UseDb2(&g_api);
    }

    bool Asked(uint32_t id, uint32_t version) { return std::find(g_asked.begin(), g_asked.end(), std::make_pair(id, version)) != g_asked.end(); }

    WXL_Db2ItemModifiedAppearanceRow Modified(uint32_t id, uint32_t item, uint32_t modifier, uint32_t appearance, uint32_t order)
    {
        WXL_Db2ItemModifiedAppearanceRow r{};
        r.id = id, r.itemId = item, r.itemAppearanceModifierId = modifier, r.itemAppearanceId = appearance, r.orderIndex = order;
        return r;
    }

    WXL_Db2ItemAppearanceRow Appearance(uint32_t id, uint32_t displayType, uint32_t display)
    {
        WXL_Db2ItemAppearanceRow r{};
        r.id = id, r.displayType = displayType, r.itemDisplayInfoId = display;
        return r;
    }

    WXL_Db2ChrRacesRow Race(uint32_t id, uint32_t bit, uint32_t maleModel, uint32_t femaleModel, uint32_t maleTexture, uint32_t femaleTexture)
    {
        WXL_Db2ChrRacesRow r{};
        r.id = id, r.playableRaceBit = bit;
        r.maleModelFallbackRaceId = maleModel, r.femaleModelFallbackRaceId = femaleModel;
        r.maleTextureFallbackRaceId = maleTexture, r.femaleTextureFallbackRaceId = femaleTexture;
        return r;
    }

    /// The three tables the chain cannot do without, holding: item 100 (modifier 0 at OrderIndex 1 and 0, modifier 3),
    /// item 200 (modifiers 3 and 1 alone), item 400 (an appearance ItemAppearance lacks).
    void Chain()
    {
        ModifiedTable::Set({Modified(1, 100, 0, 11, 1), Modified(2, 100, 3, 12, 0), Modified(3, 100, 0, 10, 0), Modified(4, 200, 3, 20, 0),
                            Modified(5, 200, 1, 21, 5), Modified(6, 400, 0, 40, 0)});
        AppearanceTable::Set({Appearance(10, 4, 1000), Appearance(11, 5, 1100), Appearance(12, 6, 1200), Appearance(20, 0, 2000),
                              Appearance(21, 11, 2100)});
        WXL_Db2ItemDisplayInfoRow d{};
        d.id = 1000;
        d.geosetGroupOverride = 2, d.itemVisual = 130, d.particleColorId = 1143, d.flags = 0x10;
        d.modelResourcesId[0] = 501, d.modelResourcesId[1] = 502;
        d.modelMaterialResourcesId[0] = 601, d.modelMaterialResourcesId[1] = 602;
        d.modelType[0] = 0, d.modelType[1] = 0xFFFFFFFFu;
        d.helmetGeosetVis[0] = 71, d.helmetGeosetVis[1] = 72;
        for (uint32_t i = 0; i < 6; ++i)
            d.geosetGroup[i] = 1 + i, d.attachmentGeosetGroup[i] = 11 + i;
        WXL_Db2ItemDisplayInfoRow other{};
        other.id = 2100;
        DisplayTable::Set({d, other});
    }

    void Missing()
    {
        // No service: nothing read, nothing found.
        UseDb2(nullptr);
        CHECK(!Ready());
        CHECK(Tables().DisplayOfItem(100) == 0);
        CHECK(RetailInventoryType(100) == 0);
        CHECK(AppearanceDisplayType(100) == 0xFFFFFFFFu);
        CHECK(LoadoutItems(1, 1, 1).empty());

        // ItemAppearance not deployed: the chain is not read; the next UseDb2 reads again.
        Clear();
        Chain();
        AppearanceTable::Clear();
        CHECK(!Ready());
        CHECK(Tables().DisplayOfItem(100) == 0);
        Clear();
        Chain();
        CHECK(Ready());

        // ItemDisplayInfo refused (its file does not match the declaration): not read either.
        Clear();
        Chain();
        DisplayTable::status = -1;
        CHECK(!Ready());
    }

    void Asks()
    {
        Clear();
        Chain();
        CHECK(Ready());
        // The tables read at the first item asked, each at its header's id and version.
        CHECK(Asked(WXL_DB2_TABLE_ITEM_MODIFIED_APPEARANCE, WXL_DB2_ITEM_MODIFIED_APPEARANCE_API_VERSION));
        CHECK(Asked(WXL_DB2_TABLE_ITEM_APPEARANCE, WXL_DB2_ITEM_APPEARANCE_API_VERSION));
        CHECK(Asked(WXL_DB2_TABLE_ITEM_DISPLAY_INFO, WXL_DB2_ITEM_DISPLAY_INFO_API_VERSION));
        CHECK(Asked(WXL_DB2_TABLE_ITEM_DISPLAY_INFO_MATERIAL_RES, WXL_DB2_ITEM_DISPLAY_INFO_MATERIAL_RES_API_VERSION));
        CHECK(Asked(WXL_DB2_TABLE_ITEM_DISPLAY_INFO_MODEL_MAT_RES, WXL_DB2_ITEM_DISPLAY_INFO_MODEL_MAT_RES_API_VERSION));
        CHECK(Asked(WXL_DB2_TABLE_TEXTURE_FILE_DATA, WXL_DB2_TEXTURE_FILE_DATA_API_VERSION));
        CHECK(Asked(WXL_DB2_TABLE_MODEL_FILE_DATA, WXL_DB2_MODEL_FILE_DATA_API_VERSION));
        CHECK(Asked(WXL_DB2_TABLE_COMPONENT_TEXTURE_FILE_DATA, WXL_DB2_COMPONENT_TEXTURE_FILE_DATA_API_VERSION));
        CHECK(Asked(WXL_DB2_TABLE_COMPONENT_MODEL_FILE_DATA, WXL_DB2_COMPONENT_MODEL_FILE_DATA_API_VERSION));
        CHECK(Asked(WXL_DB2_TABLE_HELMET_GEOSET_DATA, WXL_DB2_HELMET_GEOSET_DATA_API_VERSION));
        CHECK(Asked(WXL_DB2_TABLE_CHR_RACES, WXL_DB2_CHR_RACES_API_VERSION));
        // Item and the two loadout tables only when asked for.
        CHECK(!Asked(WXL_DB2_TABLE_ITEM, WXL_DB2_ITEM_API_VERSION));
        CHECK(!Asked(WXL_DB2_TABLE_CHARACTER_LOADOUT, WXL_DB2_CHARACTER_LOADOUT_API_VERSION));
        RetailInventoryType(100);
        LoadoutItems(1, 1, 1);
        CHECK(Asked(WXL_DB2_TABLE_ITEM, WXL_DB2_ITEM_API_VERSION));
        CHECK(Asked(WXL_DB2_TABLE_CHARACTER_LOADOUT, WXL_DB2_CHARACTER_LOADOUT_API_VERSION));
        CHECK(Asked(WXL_DB2_TABLE_CHARACTER_LOADOUT_ITEM, WXL_DB2_CHARACTER_LOADOUT_ITEM_API_VERSION));
    }

    void Appearances()
    {
        Clear();
        Chain();
        // Item 100: modifier 0, its lowest OrderIndex (appearance 10, not 11); item 200: no modifier 0, its lowest (1).
        CHECK(Tables().DisplayOfItem(100) == 1000);
        CHECK(Tables().DisplayOfItem(200) == 2100);
        CHECK(Tables().DisplayOfItem(300) == 0); // no row
        CHECK(Tables().DisplayOfItem(400) == 0); // an appearance ItemAppearance lacks
        CHECK(AppearanceDisplayType(100) == 4 && AppearanceDisplayType(200) == 11);
        CHECK(AppearanceDisplayType(300) == 0xFFFFFFFFu);
        CHECK(InventoryTypeOfDisplayType(4) == 6 && InventoryTypeOfDisplayType(11) == 13 && InventoryTypeOfDisplayType(16) == 0);

        // The display's row, field by field.
        items::Display d;
        CHECK(Tables().Display(1000, d));
        CHECK(d.id == 1000 && d.geosetOverride == 2 && d.itemVisual == 130 && d.particleColor == 1143 && d.flags == 0x10);
        CHECK(d.modelRes[0] == 501 && d.modelRes[1] == 502 && d.modelMat[0] == 601 && d.modelMat[1] == 602);
        CHECK(d.modelType[0] == 0 && d.modelType[1] == -1);
        CHECK(d.helmVis[0] == 71 && d.helmVis[1] == 72);
        CHECK(d.geoset[0] == 1 && d.geoset[5] == 6 && d.attachGeoset[0] == 11 && d.attachGeoset[5] == 16);
        CHECK(!Tables().Display(0, d) && !Tables().Display(999, d));
    }

    void Resources()
    {
        Clear();
        Chain();
        MaterialTable::Set({{0, 1, 1000, 3, 801}, {0, 2, 2100, 0, 900}, {0, 3, 1000, 0, 802}});
        ModelMatTable::Set({{0, 1, 1000, 601, 2, 0}, {0, 2, 1000, 602, 2, 1}, {0, 3, 2100, 603, 1, 0}});
        TextureFileTable::Set({{0, 7001, 801, 0}, {0, 7002, 801, 1}, {0, 7003, 801, 0}});
        ComponentTextureTable::Set({{0, 7001, 1, 0, 4}});
        WXL_Db2ModelFileDataRow m1{}, m2{};
        m1.id = 8001, m1.modelResourcesId = 501;
        m2.id = 8002, m2.modelResourcesId = 501;
        ModelFileTable::Set({m1, m2});
        ComponentModelTable::Set({{0, 8002, 0, 0, 10, 1}});
        HelmetTable::Set({{0, 1, 71, 1, 3}, {0, 2, 71, 2, 1}, {0, 3, 71, 1, 7}});
        RacesTable::Set({Race(1, 0, 0, 0, 0, 0), Race(25, 24, 26, 27, 28, 29)});

        // The materials of a display in the table's order, the others left.
        std::vector<Material> materials;
        Tables().Materials(1000, materials);
        CHECK(materials.size() == 2 && materials[0].section == 3 && materials[0].matRes == 801 && materials[1].section == 0 &&
              materials[1].matRes == 802);
        std::vector<ModelMaterial> modelMaterials;
        Tables().ModelMaterials(1000, modelMaterials);
        CHECK(modelMaterials.size() == 2 && modelMaterials[0].matRes == 601 && modelMaterials[0].textureType == 2 &&
              modelMaterials[1].matRes == 602 && modelMaterials[1].modelIndex == 1);

        // The files of usage 0 alone, each with its component row (7001) or none (7003).
        std::vector<FileInfo> files;
        Tables().Textures(801, files);
        CHECK(files.size() == 2 && files[0].fdid == 7001 && files[1].fdid == 7003);
        CHECK(files.size() == 2 && files[0].known && files[0].gender == 1 && files[0].cls == 0 && files[0].race == 4 && !files[1].known);
        Tables().Models(501, files);
        CHECK(files.size() == 2 && files[0].fdid == 8001 && !files[0].known && files[1].fdid == 8002);
        CHECK(files.size() == 2 && files[1].known && files[1].race == 10 && files[1].position == 1);

        // The groups a helmet hides for a race; the fallbacks of a race by sex.
        std::vector<uint32_t> hides;
        Tables().HelmetHides(71, 1, hides);
        CHECK(hides == std::vector<uint32_t>({3, 7}));
        Tables().HelmetHides(71, 5, hides);
        CHECK(hides.empty());
        uint32_t model = 9, texture = 9;
        Tables().Fallbacks(25, 0, model, texture);
        CHECK(model == 26 && texture == 28);
        Tables().Fallbacks(25, 1, model, texture);
        CHECK(model == 27 && texture == 29);
        Tables().Fallbacks(2, 0, model, texture);
        CHECK(model == 0 && texture == 0);

        // An optional table refused: the chain still reads, that table gives nothing.
        Clear();
        Chain();
        HelmetTable::Set({{0, 1, 71, 1, 3}});
        HelmetTable::status = -1;
        CHECK(Ready());
        Tables().HelmetHides(71, 1, hides);
        CHECK(hides.empty());
    }

    void Outfits()
    {
        Clear();
        Chain();
        // The retail Item row's InventoryType, CharacterLoadout by purpose, class and race bit (ChrRaces'
        // PlayableRaceBit, else race - 1), then its items in CharacterLoadoutItem's order.
        WXL_Db2ItemRow sword{};
        sword.id = 100, sword.inventoryType = 13;
        ItemTable::Set({sword});
        RacesTable::Set({Race(70, 33, 0, 0, 0, 0)});
        WXL_Db2CharacterLoadoutRow a{}, b{}, c{};
        a.id = 1, a.purpose = 1, a.chrClassId = 4, a.racemask[0] = 1u << 2;     // race 3 (no ChrRaces row: bit 2)
        b.id = 2, b.purpose = 1, b.chrClassId = 4, b.racemask[1] = 1u << 1;     // race 70 (bit 33)
        c.id = 3, c.purpose = 9, c.chrClassId = 4, c.racemask[0] = 0xFFFFFFFFu; // another purpose
        LoadoutTable::Set({a, b, c});
        LoadoutItemTable::Set({{0, 1, 1, 5001}, {0, 2, 2, 6001}, {0, 3, 1, 5002}, {0, 4, 3, 9001}, {0, 5, 2, 6002}});
        CHECK(RetailInventoryType(100) == 13 && RetailInventoryType(101) == 0);
        CHECK(LoadoutItems(1, 4, 3) == std::vector<uint32_t>({5001, 5002}));
        CHECK(LoadoutItems(1, 4, 70) == std::vector<uint32_t>({6001, 6002}));
        CHECK(LoadoutItems(1, 5, 3).empty());
        CHECK(LoadoutItems(9, 4, 3) == std::vector<uint32_t>({9001}));

        // The loadout tables not deployed: no outfit (the creation screen keeps CharStartOutfit).
        Clear();
        Chain();
        CHECK(LoadoutItems(1, 4, 3).empty());
        CHECK(RetailInventoryType(100) == 0);
    }
}

int main()
{
    Missing();
    Asks();
    Appearances();
    Resources();
    Outfits();
    UseDb2(nullptr);
    if (g_failures)
        std::printf("%d failure(s)\n", g_failures);
    else
        std::printf("item tables: ok\n");
    return g_failures ? 1 : 0;
}
