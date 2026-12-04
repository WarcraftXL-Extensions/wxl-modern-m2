// SPDX-License-Identifier: GPL-3.0-or-later
// The wind's tables (wind/Tables.hpp) without the client, through a made-up wxl.db2 (a WXL_Db2Api whose Table hands out
// typed tables holding made-up rows): the tables asked for (id and version), the row it picks (the weather's, the area's
// or a parent's, the default, the built-in breeze), and what it reports (read, not deployed, refused). The rows are
// 12.1.7's (Weather 21 -> 13, AreaTable 9621 -> 13 under 9042, Weather 5 -> none) and some made up (an area under a windy
// one, a loop of parents).

#include "wind/Tables.hpp"

#include "api/WindApi.h"

#include "wxl/Db2.hpp"
#include "wxl/db2/AreaTable.h"
#include "wxl/db2/BoneWindModifierModel.h"
#include "wxl/db2/BoneWindModifiers.h"
#include "wxl/db2/Weather.h"
#include "wxl/db2/WindSettings.h"

#include <cstdio>
#include <string>
#include <utility>
#include <vector>

using namespace wxl_modern_m2;

namespace
{
    int g_checks = 0, g_failures = 0;

    void Check(bool ok, const std::string& what)
    {
        ++g_checks;
        if (!ok)
            ++g_failures;
        std::printf("%s %s\n", ok ? "ok  " : "FAIL", what.c_str());
    }

    /// A made-up typed table: its rows, and the Status it answers (1 read, 0 absent, -1 refused).
    template <class Api, class Row>
    struct Fake
    {
        static inline std::vector<Row> rows;
        static inline int status = 0;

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

        static Api Make()
        {
            Api api{};
            api.structSize = sizeof api;
            api.apiVersion = 1;
            api.Status = &Status;
            api.Count = &Count;
            api.At = &At;
            api.Find = &Find;
            api.Prefetch = &Prefetch;
            return api;
        }
    };

    using WindSettingsTable = Fake<WXL_Db2WindSettingsApi, WXL_Db2WindSettingsRow>;
    using WeatherTable = Fake<WXL_Db2WeatherApi, WXL_Db2WeatherRow>;
    using AreaTableTable = Fake<WXL_Db2AreaTableApi, WXL_Db2AreaTableRow>;
    using ModifiersTable = Fake<WXL_Db2BoneWindModifiersApi, WXL_Db2BoneWindModifiersRow>;
    using ModelsTable = Fake<WXL_Db2BoneWindModifierModelApi, WXL_Db2BoneWindModifierModelRow>;

    // BoneWindModifierModel's FileDataID is not in its typed row: the fake keeps it by row id, for FindByFileDataID.
    std::vector<std::pair<uint32_t, uint32_t>> g_modelFiles; // FileDataID -> row id

    int __cdecl FindByFileDataID(uint32_t value, WXL_Db2BoneWindModifierModelRow* out)
    {
        for (const auto& f : g_modelFiles)
            if (f.first == value)
                return ModelsTable::Find(f.second, out);
        return 0;
    }
    uint32_t __cdecl FindAllByFileDataID(uint32_t value, WXL_Db2BoneWindModifierModelRow* out, uint32_t capacity)
    {
        uint32_t count = 0;
        for (const auto& f : g_modelFiles)
        {
            if (f.first != value)
                continue;
            if (count < capacity && out)
            {
                const size_t size = out[0].structSize;
                ModelsTable::Find(f.second, reinterpret_cast<WXL_Db2BoneWindModifierModelRow*>(reinterpret_cast<char*>(out) + count * size));
            }
            ++count;
        }
        return count;
    }

    /// The tables the made-up service was asked for: id and version.
    std::vector<std::pair<uint32_t, uint32_t>> g_asked;
    bool g_hasModelTable = true; // false: the service holds no BoneWindModifierModel (Table answers null for it)

    WXL_Db2WindSettingsApi g_windSettingsApi;
    WXL_Db2WeatherApi g_weatherApi;
    WXL_Db2AreaTableApi g_areaApi;
    WXL_Db2BoneWindModifiersApi g_modifiersApi;
    WXL_Db2BoneWindModifierModelApi g_modelsApi;

    const void* __cdecl Table(uint32_t id, uint32_t version)
    {
        g_asked.push_back({id, version});
        switch (id)
        {
        case WXL_DB2_TABLE_WIND_SETTINGS: return &g_windSettingsApi;
        case WXL_DB2_TABLE_WEATHER: return &g_weatherApi;
        case WXL_DB2_TABLE_AREA_TABLE: return &g_areaApi;
        case WXL_DB2_TABLE_BONE_WIND_MODIFIERS: return &g_modifiersApi;
        case WXL_DB2_TABLE_BONE_WIND_MODIFIER_MODEL: return g_hasModelTable ? &g_modelsApi : nullptr;
        default: return nullptr;
        }
    }

    WXL_Db2Api FakeApi()
    {
        g_windSettingsApi = WindSettingsTable::Make();
        g_weatherApi = WeatherTable::Make();
        g_areaApi = AreaTableTable::Make();
        g_modifiersApi = ModifiersTable::Make();
        g_modelsApi = ModelsTable::Make();
        g_modelsApi.FindByFileDataID = &FindByFileDataID;
        g_modelsApi.FindAllByFileDataID = &FindAllByFileDataID;
        WXL_Db2Api api{};
        api.structSize = sizeof api;
        api.apiVersion = WXL_DB2_API_VERSION;
        api.Table = &Table;
        return api;
    }

    // The tables the made-up service must be asked for: the file, its id and version.
    struct Expected
    {
        const char* file;
        uint32_t id;
        uint32_t version;
    };
    const Expected kExpected[] = {{"WindSettings.db2", WXL_DB2_TABLE_WIND_SETTINGS, WXL_DB2_WIND_SETTINGS_API_VERSION},
                                  {"Weather.db2", WXL_DB2_TABLE_WEATHER, WXL_DB2_WEATHER_API_VERSION},
                                  {"AreaTable.db2", WXL_DB2_TABLE_AREA_TABLE, WXL_DB2_AREA_TABLE_API_VERSION},
                                  {"BoneWindModifiers.db2", WXL_DB2_TABLE_BONE_WIND_MODIFIERS, WXL_DB2_BONE_WIND_MODIFIERS_API_VERSION},
                                  {"BoneWindModifierModel.db2", WXL_DB2_TABLE_BONE_WIND_MODIFIER_MODEL, WXL_DB2_BONE_WIND_MODIFIER_MODEL_API_VERSION}};

    /// Every table absent (Status 0, no rows).
    void Clear()
    {
        WindSettingsTable::rows.clear(), WindSettingsTable::status = 0;
        WeatherTable::rows.clear(), WeatherTable::status = 0;
        AreaTableTable::rows.clear(), AreaTableTable::status = 0;
        ModifiersTable::rows.clear(), ModifiersTable::status = 0;
        ModelsTable::rows.clear(), ModelsTable::status = 0;
        g_modelFiles.clear();
        g_asked.clear();
        g_hasModelTable = true;
    }

    WXL_Db2WindSettingsRow Settings(uint32_t id, float dx, float dy, float mag)
    {
        WXL_Db2WindSettingsRow r{};
        r.id = id;
        r.baseDir[0] = dx;
        r.baseDir[1] = dy;
        r.baseMag = mag;
        r.varianceMagOver = 1.0f;
        r.varianceMagUnder = 1.0f;
        r.maxStepMag = 0.5f;
        return r;
    }
    WXL_Db2WeatherRow Weather(uint32_t id, uint32_t wind)
    {
        WXL_Db2WeatherRow r{};
        r.id = id;
        r.windSettingsId = wind;
        return r;
    }
    WXL_Db2AreaTableRow Area(uint32_t id, uint32_t wind, uint32_t parent)
    {
        WXL_Db2AreaTableRow r{};
        r.id = id;
        r.windSettingsId = wind;
        r.parentAreaId = parent;
        return r;
    }

    /// Retail's rows the wind needs (12.1.7 values where they exist), and some made up.
    void Deploy()
    {
        Clear();
        WindSettingsTable::status = WeatherTable::status = AreaTableTable::status = ModifiersTable::status = ModelsTable::status = 1;
        WindSettingsTable::rows = {Settings(1, 0, 1, 5), Settings(11, 1, 0, 8), Settings(13, -1, 10, 12)};
        // 21: a rain both clients hold (Weather.dbc 3.3.5 too), naming 13; 5: the server's heavy rain, naming none; 300: a
        // weather naming a row WindSettings lacks.
        WeatherTable::rows = {Weather(21, 13), Weather(5, 0), Weather(300, 99)};
        // 9621 (Stormsong) -> 13 under 9042 (none); 70001 (made up) under 9621; 87 (Goldshire, 3.3.5) -> none under 12;
        // 70002 <-> 70003: a loop of parents (made up).
        AreaTableTable::rows = {Area(9621, 13, 9042), Area(9042, 0, 0), Area(70001, 0, 9621), Area(87, 0, 12),
                                Area(12, 0, 0), Area(70002, 0, 70003), Area(70003, 0, 70002), Area(9734, 11, 0)};
        WXL_Db2BoneWindModifiersRow m{};
        m.id = 4;
        m.multiplier[0] = 0.5f;
        m.multiplier[2] = 2.0f;
        m.phaseMultiplier = 3.0f;
        ModifiersTable::rows = {m};
        WXL_Db2BoneWindModifierModelRow model{};
        model.id = 1;
        model.boneWindModifierId = 4;
        ModelsTable::rows = {model};
        g_modelFiles = {{1234567, 1}};
    }

    const char* Source(uint32_t s)
    {
        return s == WXL_WIND_SOURCE_WEATHER ? "weather" : s == WXL_WIND_SOURCE_AREA ? "area" : "default";
    }

    void Picks(const wind::Tables& t, uint32_t weather, uint32_t area, int def, uint32_t row, uint32_t source, const std::string& what)
    {
        const wind::Choice c = t.Pick(weather, area, def);
        Check(c.row == row && c.source == source,
              what + " (got row " + std::to_string(c.row) + " from the " + Source(c.source) + ")");
    }
}

int main()
{
    const WXL_Db2Api api = FakeApi();
    const wxl::Db2 db2(&api);

    // No wxl.db2 (no service, or an absent one): nothing read, the built-in breeze.
    {
        wind::Tables t;
        t.Read(nullptr);
        Check(t.Report().find("no wxl.db2") != std::string::npos, "without wxl.db2: the line says so");
        Picks(t, 21, 9621, 1, 0, WXL_WIND_SOURCE_DEFAULT, "without wxl.db2: the built-in breeze (row 0)");
        const wxl::Db2 absent;
        wind::Tables a;
        a.Read(&absent);
        Check(a.Report().find("no wxl.db2") != std::string::npos, "an absent service: the line says so");
    }

    // Nothing deployed: the five files named as not deployed, the built-in breeze.
    {
        Clear();
        wind::Tables t;
        t.Read(&db2);
        std::printf("     %s\n", t.Report().c_str());
        Check(t.Report().rfind("none (", 0) == 0 && t.Report().find("not deployed: WindSettings.db2, Weather.db2, AreaTable.db2") != std::string::npos,
              "nothing deployed: the files are named as not deployed");
        Picks(t, 21, 9621, 1, 0, WXL_WIND_SOURCE_DEFAULT, "nothing deployed: the built-in breeze (row 0)");
    }

    // Deployed: the tables asked, the rows picked.
    Deploy();
    wind::Tables t;
    t.Read(&db2);
    std::printf("     %s\n", t.Report().c_str());
    for (const Expected& e : kExpected)
    {
        bool asked = false;
        for (const auto& a : g_asked)
            asked = asked || (a.first == e.id && a.second == e.version);
        Check(asked, std::string(e.file) + ": asked of wxl.db2 as table " + std::to_string(e.id) + ", version " + std::to_string(e.version));
    }
    Check(t.WindRows() == 3 && t.WeathersWithWind() == 2 && t.Areas() == 8 && t.AreasWithWind() == 2 && t.BoneModels() == 1,
          "the rows kept: 3 wind rows, 2 weathers naming one, 8 areas (2 naming one), 1 model");
    Check(t.Report().find("not deployed: none") != std::string::npos, "all deployed: the line names none missing");

    Picks(t, 21, 87, 1, 13, WXL_WIND_SOURCE_WEATHER, "weather 21 (rain) in Goldshire: WindSettings 13, the weather's");
    Picks(t, 21, 9734, 1, 13, WXL_WIND_SOURCE_WEATHER, "weather 21 in an area naming 11: the weather wins");
    Picks(t, 5, 9621, 1, 13, WXL_WIND_SOURCE_AREA, "weather 5 (naming none) in 9621: the area's 13");
    Picks(t, 0, 9734, 1, 11, WXL_WIND_SOURCE_AREA, "no weather in 9734: the area's 11");
    Picks(t, 0, 70001, 1, 13, WXL_WIND_SOURCE_AREA, "an area naming none under 9621: its parent's 13");
    Picks(t, 0, 87, 1, 1, WXL_WIND_SOURCE_DEFAULT, "Goldshire (none, nor its parent): the default row 1, from the table");
    Picks(t, 300, 87, 1, 1, WXL_WIND_SOURCE_DEFAULT, "a weather naming a row WindSettings lacks: skipped, the default row");
    Picks(t, 0, 70002, 1, 1, WXL_WIND_SOURCE_DEFAULT, "a loop of parents: ends, the default row");
    Picks(t, 0, 2706, 1, 1, WXL_WIND_SOURCE_DEFAULT, "an area the table lacks: the default row");
    Picks(t, 0, 87, 0, 0, WXL_WIND_SOURCE_DEFAULT, "WindDefaultSettings 0: the built-in breeze");
    Picks(t, 0, 87, 42, 0, WXL_WIND_SOURCE_DEFAULT, "WindDefaultSettings naming a missing row: the built-in breeze");
    const wind::Settings* s13 = t.Row(13);
    Check(s13 && s13->baseDir[0] == -1.0f && s13->baseDir[1] == 10.0f && s13->baseMag == 12.0f && s13->maxStepMag == 0.5f,
          "WindSettings 13 read field by field (BaseDir, BaseMag, MaxStepMag as floats)");
    wind::BoneWind b, other;
    Check(t.Bone(1234567, b) && b.multiplier[0] == 0.5f && b.multiplier[2] == 2.0f && b.phase == 3.0f && !t.Bone(7, other),
          "a model's bone wind through BoneWindModifierModel");

    // A table whose file the service refuses (it does not match): named with the reason, apart from those not deployed.
    Deploy();
    AreaTableTable::status = -1;
    wind::Tables r;
    r.Read(&db2);
    std::printf("     %s\n", r.Report().c_str());
    Check(r.Report().find("refused: AreaTable.db2 (the file does not match the declaration)") != std::string::npos &&
              r.Report().find("not deployed: none") != std::string::npos,
          "a refused file: named with the reason, not as missing");
    Picks(r, 0, 9621, 1, 1, WXL_WIND_SOURCE_DEFAULT, "AreaTable refused: the default row");
    Picks(r, 21, 9621, 1, 13, WXL_WIND_SOURCE_WEATHER, "AreaTable refused: the weather's row still");

    // A service that holds no BoneWindModifierModel: the others are read, no model has a bone wind.
    Deploy();
    g_hasModelTable = false;
    wind::Tables n;
    n.Read(&db2);
    std::printf("     %s\n", n.Report().c_str());
    Check(n.Report().find("not deployed: BoneWindModifierModel.db2") != std::string::npos && !n.Bone(1234567, other) && n.WindRows() == 3,
          "a service without the table: named as not deployed, the rest read");

    std::printf("%d checks, %d failures\n", g_checks, g_failures);
    return g_failures ? 1 : 0;
}
