// SPDX-License-Identifier: GPL-3.0-or-later
// The item geosets of the retail character models: the helmet, the cloak and the geosets an item shows
// (CharacterGeosets.hpp).

#include "character/looks/CharacterGeosets.hpp"

#include "character/items/RetailItems.hpp"
#include "character/looks/CharacterGeosetsInternal.hpp"

#include "bind/Newer.hpp"
#include "format/Newer.hpp"

#include "wxl/Log.hpp"
#include "wxl/offsets/WowClientDB.hpp"
#include "wxl/offsets/free/G.hpp"

#include <mutex>
#include <set>
#include <tuple>
#include <utility>
#include <vector>

namespace wxl_modern_m2::character
{
    using namespace wxl_modern_m2::client;
    using namespace detail;

    namespace
    {
        /// The client's helmet geoset visibility table the prep reads (WowClientDB: m_maxID, m_minID, m_recordsById).
        const uint8_t* const kHelmetGeosetVisDb = reinterpret_cast<const uint8_t*>(off::g_helmetGeosetVisDataDB);

        /// The groups HelmetGeosetVisData's seven columns hide (CCharacterComponent::AddHelm, Wow.exe 0x004EF0D0: hair,
        /// beard, sideburns, moustache, ears, facial jewelry, eye effects).
        constexpr uint32_t kHelmGroups[7] = {0, 1, 2, 3, 7, 16, 17};

        /// The item groups past 2000 (the documented meaning of ItemDisplayInfo's geoset group field, 8.3: 20 feet,
        /// 21 head, 22 torso, 23 hands, 26 shoulders, 27 helm, 28 chest), each shown at its default x01.
        constexpr uint32_t kItemGroupsPast2000[] = {20, 21, 22, 23, 26, 27, 28};
    }

    namespace detail
    {
        void HideUnderHelm(CM2Model* model, const Component& c)
        {
            ItemDisplay rec;
            if (!ItemRecord(c.Item(kHead), rec))
                return;
            const uint32_t vis = rec.HelmVis(c.Sex());
            namespace table = off::WowClientDB_T::fields;
            const int32_t maxId = *reinterpret_cast<const int32_t*>(kHelmetGeosetVisDb + table::m_maxID);
            const int32_t minId = *reinterpret_cast<const int32_t*>(kHelmetGeosetVisDb + table::m_minID);
            const auto* const* byId = *reinterpret_cast<const uint32_t* const* const*>(kHelmetGeosetVisDb + table::m_recordsById);
            if (!vis || !byId || static_cast<int32_t>(vis) < minId || static_cast<int32_t>(vis) > maxId)
                return;
            const uint32_t* row = byId[static_cast<int32_t>(vis) - minId];
            if (!row)
                return;
            const uint32_t race = 1u << c.Race();
            for (uint32_t k = 0; k < 7; ++k)
                if (row[1 + k] & race)
                    Show(model, kHelmGroups[k] ? kHelmGroups[k] * 100 + 1 : 1, kHelmGroups[k] * 100 + 99, 0);
        }

        bool FallbackPastStock(CM2Model* model, const Component& c)
        {
            if (!g_on || !g_hdFallback || !model || !bind::Newer(model->m_shared))
                return false;
            if (g_hideCustom)
                Show(model, 2001, 0xFFFF, 0);
            else
                for (uint32_t group : kItemGroupsPast2000)
                    Show(model, group * 100, group * 100 + 99, 0);
            for (uint32_t group : kItemGroupsPast2000)
                Show(model, group * 100 + 1, group * 100 + 1, 1);

            static std::mutex lock;
            static std::set<std::pair<uint32_t, uint32_t>> told;
            std::lock_guard<std::mutex> guard(lock);
            if (told.size() < 64 && told.insert({c.Race(), c.Sex()}).second)
                wxl::Log::Info("characters: race {} sex {} on a chunked model of no ChrModel (wxl.appearance has none for it): the client's "
                               "geosets below 2000, the item groups 20 to 23 and 26 to 28 at x01 (ItemDisplayInfo){} (RetailHdFallback{})",
                               c.Race(), c.Sex(),
                               g_hideCustom ? ", every other geoset past 2000 hidden (no recipe says which shows)" : ", the other geosets past 2000 left shown",
                               g_hideCustom ? ", RetailHdFallbackHideCustom" : "");
            return true;
        }

        uint32_t ItemGeosetValue(const Look* look, uint32_t group, uint32_t value)
        {
            if (!look || !g_itemGeosets)
                return value;
            for (const WXL_ItemGeoModify& change : look->itemGeoModifies)
            {
                if (change.geosetType != group || change.original != value)
                    continue;
                static std::mutex lock;
                static std::set<std::tuple<uint32_t, uint32_t, uint32_t>> told;
                std::lock_guard<std::mutex> guard(lock);
                if (told.size() < 256 && told.insert({look->chrModel, group, value}).second)
                    wxl::Log::Info("characters: ChrModel {}: an item's geoset {} shown as {} (ChrCustItemGeoModify of the look's "
                                   "choices, RetailItemGeosetChanges)", look->chrModel, group * 100 + value,
                                   group * 100 + change.replacement);
                return change.replacement;
            }
            return value;
        }
    }

    bool ShowItemGeoset(CM2Model* model, uint32_t first, uint32_t last, uint32_t geoset)
    {
        // The skin's ids once it is read (CM2Shared::Initialize clears m_skinData; the client's SetGeometryVisible
        // keeps its call for later until the model is loaded): a newer skin's ids are their 16 low bits.
        const CM2Shared* shared = model ? model->m_shared : nullptr;
        const M2SkinProfile* skin = shared ? shared->m_skinData : nullptr;
        std::vector<uint32_t> ids;
        if (skin)
        {
            const auto* sections = reinterpret_cast<const M2SkinSection*>(static_cast<uintptr_t>(skin->m_skinSections.m_offset));
            const uint32_t mask = bind::Newer(shared) ? 0xFFFFu : 0xFFFFFFFFu;
            ids.reserve(skin->m_skinSections.m_count);
            for (uint32_t i = 0; i < skin->m_skinSections.m_count; ++i)
                ids.push_back(sections[i].m_skinSectionId & mask);
        }
        if (items::ItemGeosetTakesGroup(geoset, ids.data(), ids.size(), skin != nullptr))
        {
            Show(model, first, last, 0);
            Show(model, geoset, geoset, 1);
            return true;
        }
        static std::mutex lock;
        static std::set<std::pair<const void*, uint32_t>> told;
        std::lock_guard<std::mutex> guard(lock);
        if (told.size() < 256 && told.insert({shared, geoset}).second)
            wxl::Log::Info("items: geoset {} an item asks is not in {}: its group ({} to {}) left as the look set it (not confirmed: "
                           "the retail client's rule is not read; a retail mechagnome's heavy belt)",
                           geoset, shared->m_fileName, first, last);
        return false;
    }
}
