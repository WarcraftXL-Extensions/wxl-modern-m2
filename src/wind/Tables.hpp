// SPDX-License-Identifier: GPL-3.0-or-later
// Retail's wind tables read through the wxl.db2 service (wxl/Db2.hpp), and the wind's row picked from them: client-free
// (tested in tests/WindTablesTest.cpp with a made-up wxl.db2).
//
// The files are retail's own DB2 (DBFilesClient\WindSettings.db2, Weather.db2, AreaTable.db2, BoneWindModifiers.db2,
// BoneWindModifierModel.db2), deployed as they are: never converted to a .dbc. They are other files than the client's
// own Weather.dbc and AreaTable.dbc, which Wow.exe keeps reading for itself.
//
// The row (the fields AreaTable.WindSettingsID, Weather.WindSettingsID and AreaTable.ParentAreaID are the files' own;
// the order is not confirmed: retail's binary is not read): the weather's row, else the area's (its own, else its
// parents', 8 levels at most), else the default row (WindDefaultSettings), else the built-in breeze (wind/Field.hpp
// Breeze, id 0). A row a table names but WindSettings.db2 lacks is skipped.

#pragma once

#include "wind/Field.hpp"

#include "wxl/Db2.hpp"
#include "wxl/db2/BoneWindModifierModel.h"
#include "wxl/db2/BoneWindModifiers.h"

#include <cstdint>
#include <string>
#include <unordered_map>
#include <utility>

namespace wxl_modern_m2::wind
{
    /// Where the row in force came from.
    inline constexpr uint32_t kSourceDefault = 0; ///< WindDefaultSettings (or the built-in breeze while WindSettings.db2 is not deployed)
    inline constexpr uint32_t kSourceArea = 1;    ///< the area's AreaTable.WindSettingsID
    inline constexpr uint32_t kSourceWeather = 2; ///< the weather's Weather.WindSettingsID
    inline constexpr uint32_t kSourceForced = 3;  ///< the developer setting WindForceSpeed

    /// The row the wind blows by, and where it came from (a kSource*: default, area or weather).
    struct Choice
    {
        uint32_t row = 0;    ///< a WindSettings id; 0: the built-in breeze
        uint32_t source = 0; ///< kSourceDefault, kSourceArea or kSourceWeather
    };

    /// A bone's wind modifier (BoneWindModifiers through BoneWindModifierModel).
    struct BoneWind
    {
        float multiplier[3] = {};
        float phase = 1.0f;
    };

    class Tables
    {
    public:
        /// Reads the five tables, each only when it is deployed (null: no wxl.db2). Not thread-safe: once, on the main
        /// thread, before any reader; the maps are only read afterwards.
        void Read(const wxl::Db2* db2);

        /// What Read found: "WindSettings.db2, Weather.db2 ... (16 wind rows, ...); not deployed: ...; refused: ...".
        const std::string& Report() const { return m_report; }

        /// The row for a weather id (the client's Weather row, 0: none) and an area (the subzone, else the zone).
        Choice Pick(uint32_t weatherId, uint32_t areaId, int defaultRow) const;

        /// A WindSettings row, null when the table lacks it (or is not deployed).
        const Settings* Row(uint32_t id) const;

        /// The area's own row or its parents' (8 levels at most), 0 when none.
        uint32_t AreaRow(uint32_t areaId) const;

        /// The bone wind of a model's FileDataID (BoneWindModifierModel's FileDataID is not in the typed row: it is
        /// asked of the table by FindByFileDataID, then the modifier by its id); false when none or not deployed.
        bool Bone(uint32_t fileDataId, BoneWind& out) const;

        size_t WindRows() const { return m_windSettings.size(); }
        size_t WeathersWithWind() const { return m_weatherWind.size(); }
        size_t Areas() const { return m_areas; }
        size_t AreasWithWind() const { return m_areasWithWind; }
        size_t BoneModels() const { return m_boneModels; }

    private:
        std::unordered_map<uint32_t, Settings> m_windSettings;                  // WindSettings.db2
        std::unordered_map<uint32_t, uint32_t> m_weatherWind;                   // Weather.db2: id -> WindSettingsID (non-zero)
        // AreaTable.db2: id -> (WindSettingsID, ParentAreaID), only the rows naming either (the others end the walk anyway).
        std::unordered_map<uint32_t, std::pair<uint32_t, uint32_t>> m_areaWind;
        const WXL_Db2BoneWindModifiersApi* m_modifiers = nullptr;               // set when both bone tables are read
        const WXL_Db2BoneWindModifierModelApi* m_modifierModels = nullptr;
        size_t m_boneModels = 0;                                                // the model rows naming a modifier that exists
        size_t m_areas = 0, m_areasWithWind = 0;
        std::string m_report;
    };
}
