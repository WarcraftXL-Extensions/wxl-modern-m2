// SPDX-License-Identifier: GPL-3.0-or-later
// Retail's wind tables through the wxl.db2 service, and the row picked from them (wind/Tables.hpp).

#include "wind/Tables.hpp"

#include "api/WindApi.h"

#include "wxl/db2/AreaTable.h"
#include "wxl/db2/Weather.h"
#include "wxl/db2/WindSettings.h"

#include <chrono>
#include <cstdio>

namespace wxl_modern_m2::wind
{
    namespace
    {
        void Add(std::string& list, const std::string& item) { list += (list.empty() ? "" : ", ") + item; }

        /// The lists of the line: read, not deployed (wxl-db2 found no file), refused (a file that does not match the
        /// table's declaration).
        struct Lists
        {
            std::string found, missing, refused;
        };

        /// The table's typed API when its file is read (Status 1), else null and the file in the list it belongs to:
        /// Status 0 (or no such table in the service) not deployed, Status -1 refused.
        template <class Api>
        const Api* Open(const wxl::Db2& db2, const char* file, Lists& lists)
        {
            const Api* api = db2.Get<Api>();
            const int status = api ? api->Status() : 0;
            if (status == 1)
            {
                Add(lists.found, file);
                return api;
            }
            if (status < 0)
                Add(lists.refused, std::string(file) + " (the file does not match the declaration)");
            else
                Add(lists.missing, file);
            return nullptr;
        }

        template <class Row>
        Row Fresh()
        {
            Row row{};
            row.structSize = sizeof row;
            return row;
        }
    }

    void Tables::Read(const wxl::Db2* db2)
    {
        *this = Tables{};
        if (!db2 || !*db2)
        {
            m_report = "no wxl.db2 (wxl-db2 not loaded): none read";
            return;
        }
        const auto start = std::chrono::steady_clock::now();
        Lists lists;

        if (const auto* t = Open<WXL_Db2WindSettingsApi>(*db2, "WindSettings.db2", lists))
        {
            auto r = Fresh<WXL_Db2WindSettingsRow>();
            for (uint32_t i = 0, n = t->Count(); i < n; ++i)
            {
                if (!t->At(i, &r))
                    continue;
                Settings s;
                s.id = r.id;
                for (uint32_t k = 0; k < 3; ++k)
                {
                    s.baseDir[k] = r.baseDir[k];
                    s.varianceDir[k] = r.varianceDir[k];
                    s.maxStepDir[k] = r.maxStepDir[k];
                }
                s.baseMag = r.baseMag;
                s.varianceMagOver = r.varianceMagOver;
                s.varianceMagUnder = r.varianceMagUnder;
                s.maxStepMag = r.maxStepMag;
                s.frequency = r.frequency;
                s.duration = r.duration;
                s.flags = r.flags;
                m_windSettings[s.id] = s;
            }
        }

        if (const auto* t = Open<WXL_Db2WeatherApi>(*db2, "Weather.db2", lists))
        {
            auto r = Fresh<WXL_Db2WeatherRow>();
            for (uint32_t i = 0, n = t->Count(); i < n; ++i)
                if (t->At(i, &r) && r.windSettingsId)
                    m_weatherWind[r.id] = r.windSettingsId;
        }

        if (const auto* t = Open<WXL_Db2AreaTableApi>(*db2, "AreaTable.db2", lists))
        {
            auto r = Fresh<WXL_Db2AreaTableRow>();
            m_areas = t->Count();
            for (uint32_t i = 0; i < m_areas; ++i)
            {
                if (!t->At(i, &r))
                    continue;
                m_areasWithWind += r.windSettingsId ? 1 : 0;
                if (r.windSettingsId || r.parentAreaId)
                    m_areaWind[r.id] = {r.windSettingsId, r.parentAreaId};
            }
        }

        const auto* mods = Open<WXL_Db2BoneWindModifiersApi>(*db2, "BoneWindModifiers.db2", lists);
        const auto* models = Open<WXL_Db2BoneWindModifierModelApi>(*db2, "BoneWindModifierModel.db2", lists);
        if (mods && models)
        {
            m_modifiers = mods;
            m_modifierModels = models;
            auto r = Fresh<WXL_Db2BoneWindModifierModelRow>();
            auto m = Fresh<WXL_Db2BoneWindModifiersRow>();
            for (uint32_t i = 0, n = models->Count(); i < n; ++i)
                if (models->At(i, &r) && mods->Find(r.boneWindModifierId, &m))
                    ++m_boneModels;
        }

        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
        char counts[256];
        std::snprintf(counts, sizeof counts, " (%zu wind rows, %zu weathers with a wind, %zu areas of which %zu with a wind, %zu models with a bone wind; %.0f ms)",
                      m_windSettings.size(), m_weatherWind.size(), m_areas, m_areasWithWind, m_boneModels, ms);
        m_report = (lists.found.empty() ? std::string("none") : lists.found) + counts + "; not deployed: " +
                   (lists.missing.empty() ? std::string("none") : lists.missing);
        if (!lists.refused.empty())
            m_report += "; refused: " + lists.refused;
    }

    const Settings* Tables::Row(uint32_t id) const
    {
        const auto it = m_windSettings.find(id);
        return it == m_windSettings.end() ? nullptr : &it->second;
    }

    uint32_t Tables::AreaRow(uint32_t area) const
    {
        for (int depth = 0; area && depth < 8; ++depth)
        {
            const auto it = m_areaWind.find(area);
            if (it == m_areaWind.end())
                return 0;
            if (it->second.first)
                return it->second.first;
            area = it->second.second;
        }
        return 0;
    }

    Choice Tables::Pick(uint32_t weatherId, uint32_t areaId, int defaultRow) const
    {
        if (const auto it = m_weatherWind.find(weatherId); weatherId && it != m_weatherWind.end() && Row(it->second))
            return {it->second, WXL_WIND_SOURCE_WEATHER};
        if (const uint32_t a = AreaRow(areaId); a && Row(a))
            return {a, WXL_WIND_SOURCE_AREA};
        if (defaultRow > 0 && Row(uint32_t(defaultRow)))
            return {uint32_t(defaultRow), WXL_WIND_SOURCE_DEFAULT};
        return {0, WXL_WIND_SOURCE_DEFAULT};
    }

    bool Tables::Bone(uint32_t fileDataId, BoneWind& out) const
    {
        if (!m_modifiers || !m_modifierModels)
            return false;
        auto model = Fresh<WXL_Db2BoneWindModifierModelRow>();
        auto modifier = Fresh<WXL_Db2BoneWindModifiersRow>();
        if (!m_modifierModels->FindByFileDataID(fileDataId, &model) || !m_modifiers->Find(model.boneWindModifierId, &modifier))
            return false;
        BoneWind b;
        for (uint32_t k = 0; k < 3; ++k)
            b.multiplier[k] = modifier.multiplier[k];
        b.phase = modifier.phaseMultiplier;
        out = b;
        return true;
    }
}
