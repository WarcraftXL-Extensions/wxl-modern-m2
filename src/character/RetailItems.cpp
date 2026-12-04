// SPDX-License-Identifier: GPL-3.0-or-later
// Worn items drawn with their retail appearance (character/RetailItems.hpp).

#include "character/RetailItems.hpp"

#include "character/BeltBuckles.hpp"
#include "character/ItemCollections.hpp"
#include "character/CharacterGeosets.hpp"
#include "character/HandRowCallers.hpp"
#include "character/ItemTables.hpp"
#include "character/OwnTextures.hpp"
#include "character/RetailDisplayRule.hpp"
#include "character/ShoulderGeosets.hpp"
#include "character/SkinSheet.hpp"

#include "api/CreationOutfitApi.h"
#include "bind/FileNames.hpp"

#include "wxl/Hook.hpp"
#include "wxl/Log.hpp"
#include "wxl/game/World.hpp"
#include "wxl/offsets/CCharacterComponent.hpp"
#include "wxl/offsets/CCharacterCreation.hpp"
#include "wxl/offsets/CGxTexFlags.hpp"
#include "wxl/offsets/CGUnit_C.hpp"
#include "wxl/offsets/CM2Model.hpp"
#include "wxl/offsets/SFile.hpp"
#include "wxl/offsets/VisibleItem_C.hpp"
#include "wxl/offsets/free/G.hpp"
#include "wxl/offsets/free/H.hpp"
#include "wxl/offsets/free/T.hpp"

#include <cstdio>
#include <intrin.h>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include <tuple>
#include <unordered_map>
#include <unordered_set>

namespace wxl_modern_m2::character::items
{
    using namespace wxl_modern_m2::gen;

    namespace
    {
        namespace off = ::wxl::offsets;

        // The client's functions (Wow.exe 3.3.5a; the calling
        // conventions read from the code: GetRecord `mov edx, [ecx + 10h]` and two stack arguments, SFile::FileExists
        // called with no stack cleanup after it in LoadItemComponentTexture 0x004E6FE5, TextureCacheCreateTexture with
        // `add esp, 4` there).
        namespace stock
        {
            /// WowClientDB_RLE<ItemDisplayInfoRec>::GetRecord (0x004CFD90, thiscall): the 100-byte record copied.
            constexpr uintptr_t kGetRecord = 0x004CFD90;
            inline const auto FileExists = reinterpret_cast<int32_t(__stdcall*)(const char*)>(off::SFile::FileExists);
            inline const auto TextureCacheCreateTexture = reinterpret_cast<void*(__cdecl*)(const char*)>(off::TextureCacheCreateTexture);
            inline const auto AddLink = reinterpret_cast<void(__cdecl*)(CM2Model*, uint32_t, const char*, const char*, int32_t, const uint8_t*)>(
                off::CCharacterComponent::AddLink);
            inline const auto GetSheatheLink = reinterpret_cast<uint32_t(__cdecl*)(uint32_t, uint32_t)>(off::CCharacterComponent::GetSheatheLink);
            inline const auto RemoveLinkpt = reinterpret_cast<void(__cdecl*)(CM2Model*, uint32_t)>(off::CCharacterComponent::RemoveLinkpt);
            inline const auto IsLoaded = reinterpret_cast<uint32_t(__fastcall*)(CM2Model*, void*, int32_t, int32_t)>(off::CM2Model::IsLoaded);
            inline const auto SetGeometryVisible = reinterpret_cast<void(__fastcall*)(CM2Model*, void*, uint32_t, uint32_t, int32_t)>(
                off::CM2Model::SetGeometryVisible);
            inline const auto HasAttachment = reinterpret_cast<int32_t(__fastcall*)(CM2Model*, void*, uint32_t)>(off::CM2Model::HasAttachment);
            inline const auto ReplaceTexture = reinterpret_cast<void(__fastcall*)(CM2Model*, void*, uint32_t, CTexture*)>(off::CM2Model::ReplaceTexture);
            inline const auto HandleClose = reinterpret_cast<void(__cdecl*)(HOBJECT__*)>(off::HandleClose);
            inline const auto SFile_OpenEx = reinterpret_cast<int32_t(__stdcall*)(SArchive*, const char*, uint32_t, SFileImpl**)>(off::SFile::OpenEx);
            inline const auto SFileReadFile = reinterpret_cast<int32_t(__stdcall*)(SFileImpl*, void*, uint32_t, uint32_t*, void*, uint32_t)>(off::SFileReadFile);
            inline const auto SFileGetFileSize = reinterpret_cast<uint32_t(__stdcall*)(SFileImpl*, uint32_t*)>(off::SFileGetFileSize);
            inline const auto SFileCloseFile = reinterpret_cast<int32_t(__stdcall*)(SFileImpl*)>(off::SFileCloseFile);
            inline const auto CGxTexFlags_ctor = reinterpret_cast<void(__fastcall*)(CGxTexFlags*, void*, EGxTexFilter, uint32_t, uint32_t, uint32_t, uint32_t,
                                                                                   uint32_t, uint32_t, uint32_t, uint32_t, uint32_t)>(off::CGxTexFlags::ctor);
            inline const auto TextureCreate = reinterpret_cast<CTexture*(__cdecl*)(const char*, CGxTexFlags, CStatus*, uint32_t)>(off::TextureCreate_4B9760);
            inline const auto GetGlobalStatusObj = reinterpret_cast<CStatus&(__cdecl*)()>(off::GetGlobalStatusObj);
            /// CCharacterComponent::RemoveItem (0x004EE460, thiscall slot), RemoveHandItem (0x004EB070, cdecl model, slot,
            /// sheathe type, shield), AddItemByType (0x004F29C0, thiscall inventory type, display).
            inline const auto RemoveItem = reinterpret_cast<void(__fastcall*)(uint8_t*, void*, int32_t)>(off::CCharacterComponent::RemoveItem);
            inline const auto RemoveHandItem = reinterpret_cast<void(__cdecl*)(CM2Model*, uint32_t, uint32_t, uint32_t)>(0x004EB070);
            inline const auto AddItemByType = reinterpret_cast<void(__fastcall*)(uint8_t*, void*, uint32_t, int32_t)>(0x004F29C0);
        }

        /// The tables the client reads (WowClientDB: max id +0x0C, min id +0x10, rows by id +0x20).
        void* const kItemDisplayInfoDb = reinterpret_cast<void*>(off::g_itemDisplayInfoDB);
        const uint8_t* const kItemDb = reinterpret_cast<const uint8_t*>(off::g_itemDB);

        /// ItemDisplayInfoRec (3.3.5, 100 bytes).
        namespace rec
        {
            constexpr size_t kSize = 100, kId = 0x00, kModelName = 0x04, kModelTexture = 0x0C, kIcon = 0x14, kGeosetGroup = 0x1C,
                             kFlags = 0x28, kHelmetVis = 0x34, kTexture = 0x3C, kItemVisual = 0x5C;
            uint32_t& U32(uint8_t* r, size_t at) { return *reinterpret_cast<uint32_t*>(r + at); }
            uint32_t U32(const uint8_t* r, size_t at) { return *reinterpret_cast<const uint32_t*>(r + at); }
            const char*& Str(uint8_t* r, size_t at) { return *reinterpret_cast<const char**>(r + at); }
            const char* Str(const uint8_t* r, size_t at) { return *reinterpret_cast<const char* const*>(r + at); }
        }

        /// The component's fields (CCharacterComponent: preferences +0x18 race, +0x1C sex, +0x20 class; model +0x38;
        /// m_itemDisplayID[12] +0x428).
        struct Component
        {
            uint8_t* p;
            uint32_t Race() const { return *reinterpret_cast<const uint32_t*>(p + 0x18); }
            uint32_t Sex() const { return *reinterpret_cast<const uint32_t*>(p + 0x1C); }
            uint32_t Class() const { return *reinterpret_cast<const uint32_t*>(p + 0x20); }
            CM2Model* Model() const { return *reinterpret_cast<CM2Model**>(p + 0x38); }
            uint32_t Item(uint32_t slot) const { return reinterpret_cast<const uint32_t*>(p + 0x428)[slot]; }
        };

        /// The tags: display ids of their own, past every real one (the deployment's largest 3.3.5 display is far
        /// below; chosen as a bound, any value under 2^31 the client keeps as a positive int32_t).
        constexpr uint32_t kTagBase = 0x40000000u;

        /// Strings a made row points at: nothing, and each tag's marker of a section its retail display paints and of
        /// a model it names (non-empty, so the client lays the layer out and asks for the model's path). One string a
        /// tag: CCharacterComponent::UpdateTextureSlot (0x004EE380) keeps a layer when the new row's texture string is
        /// the old row's by address, so two items may not share one.
        const char kEmpty[1] = "";

        struct Entry
        {
            uint32_t item = 0, display3 = 0;
            items::Display display;
            uint32_t sections = 0; ///< the body sections its retail display paints
            const char* marker = nullptr; ///< its marker string (g_markers)
            bool ownEffects = false; ///< its row takes `effects` (RetailItemsVisualsFromRetail): a retail display's tag
                                     ///< as they are, an item's over its 3.3.5 row's (MergeEffects)
            retail_display::Effects effects; ///< the retail row's ItemVisual and ParticleColorID the client's tables hold
        };

        Config g_config;
        bool g_installed = false;
        /// The creation outfit asked last (Enum.NewCharGear; wxl.creation-outfit), from RetailCreationOutfit until asked.
        uint32_t g_gear = WXL_NEW_CHAR_GEAR_PREVIEW;
        std::recursive_mutex g_lock;
        std::vector<Entry> g_entries;                                  // by tag - kTagBase
        std::deque<std::string> g_markers;                             // the tags' markers, never moved
        std::map<std::pair<uint32_t, uint32_t>, uint32_t> g_tagOf;     // (item, display3) -> tag
        std::unordered_map<uint32_t, uint32_t> g_displayOfItem;        // item -> retail display (0 none)
        bool g_byDisplayBuilt = false;
        bool g_namedBuilt = false;
        std::unordered_set<uint32_t> g_namedDisplays;                  // the displays some item of Item.dbc names
        std::unordered_map<uint32_t, std::pair<uint32_t, bool>> g_itemOfDisplay; // 3.3.5 display -> (an item, ambiguous)

        wxl::Hook<decltype(&ItemDisplayInfo_GetRecord)> g_getRecord;
        wxl::Hook<decltype(&VisibleItem_C_GetDisplayID)> g_getDisplayId;
        wxl::Hook<decltype(&CGUnit_C_GetVirtualItemDisplayRec)> g_virtualItemRec;
        wxl::Hook<decltype(&CCharacterComponent_AddItem)> g_addItem;
        wxl::Hook<decltype(&CCharacterComponent_AddItemById)> g_addItemById;
        wxl::Hook<decltype(&CCharacterComponent_LoadItemComponentTexture)> g_loadTexture;
        wxl::Hook<decltype(&CCharacterComponent_ComposeHelmModelFilePath)> g_composeHelm;
        wxl::Hook<decltype(&CCharacterComponent_AddHelm)> g_addHelm;
        wxl::Hook<decltype(&CCharacterComponent_BuildShoulderItemPaths)> g_shoulderPaths;
        wxl::Hook<decltype(&CCharacterComponent_AddShoulders)> g_addShoulders;
        wxl::Hook<decltype(&CCharacterComponent_AddCape)> g_addCape;
        wxl::Hook<decltype(&CCharacterComponent_AddHandItem)> g_addHandItem;
        wxl::Hook<decltype(&CCharacterCreation_Dress)> g_dress;

        /// One line per key and kind, at most 256 of a kind (a kind's lines never silence another's).
        void Tell(bool warn, const char* kind, uint64_t key, const std::string& line)
        {
            static std::mutex lock;
            static std::set<std::pair<std::string, uint64_t>> told;
            static std::map<std::string, uint32_t> perKind;
            std::lock_guard<std::mutex> guard(lock);
            uint32_t& count = perKind[kind];
            if (count >= 256 || !told.insert({kind, key}).second)
                return;
            ++count;
            if (warn)
                wxl::Log::Warn("items: {}", line.c_str());
            else
                wxl::Log::Info("items: {}", line.c_str());
        }

        /// Whether a table of the client's (WowClientDB: max id +0x0C, min id +0x10, rows by id +0x20; the same reads inline in
        /// ReplaceParticleColor 0x004EA9E0 and GetItemEnchantmentVisualID 0x00759050) has a row of an id.
        bool InClientTable(uintptr_t db, uint32_t id)
        {
            const auto* p = reinterpret_cast<const uint8_t*>(db);
            const int32_t maxId = *reinterpret_cast<const int32_t*>(p + 0x0C), minId = *reinterpret_cast<const int32_t*>(p + 0x10);
            const auto* const* byId = *reinterpret_cast<const void* const* const*>(p + 0x20);
            if (!id || !byId || static_cast<int32_t>(id) < minId || static_cast<int32_t>(id) > maxId)
                return false;
            return byId[static_cast<int32_t>(id) - minId] != nullptr;
        }

        /// The client's 3.3.5 row of a display (the hook's next link: never a tag).
        bool Row3(int32_t display, uint8_t* out) { return display > 0 && g_getRecord.Original() && g_getRecord(kItemDisplayInfoDb, nullptr, display, out); }

        /// A tag's effects (character/RetailDisplayRule.hpp): the retail row's ItemVisual and
        /// ParticleColorID, each the client's table holds (wxl-db2 fills ItemVisuals and ParticleColor before the
        /// world; read as the client reads them), and what its row will give: a retail display's tag (no ItemID) as
        /// they are, an item's tag over its 3.3.5 row's own. One line a tag.
        void SetEffects(Entry& e, uint32_t retailDisplay)
        {
            uint8_t row3[rec::kSize];
            const bool have3 = Row3(static_cast<int32_t>(e.display3), row3);
            const uint32_t visual3 = have3 ? rec::U32(row3, rec::kItemVisual) : 0, color3 = have3 ? rec::U32(row3, retail_display::kParticleColor) : 0;
            e.ownEffects = g_config.visualsFromRetail;
            e.effects = retail_display::EffectsOf(e.display.itemVisual, e.display.particleColor, InClientTable(off::g_itemVisualsDB, e.display.itemVisual),
                                                  InClientTable(off::g_particleColorDB, e.display.particleColor));
            const retail_display::Effects given = e.item ? retail_display::MergeEffects(e.effects, visual3, color3) : e.effects;
            const std::string who = e.item ? "item " + std::to_string(e.item) + " (display " + std::to_string(e.display3) + ", retail " +
                                                 std::to_string(retailDisplay) + ")"
                                           : "display " + std::to_string(e.display3);
            const uint64_t key = (uint64_t{e.item} << 32) | e.display3;
            if (e.ownEffects && (e.display.itemVisual || e.display.particleColor || visual3 || color3))
                Tell(e.effects.visualDropped || e.effects.colorDropped, e.item ? "effects-item" : "effects", key,
                     who + ": the retail row's ItemVisual " + std::to_string(e.display.itemVisual) +
                         (e.effects.visualDropped ? " (not in the client's ItemVisuals: 0)" : "") + " and ParticleColorID " +
                         std::to_string(e.display.particleColor) +
                         (e.effects.colorDropped ? " (not in the client's ParticleColor: 0, else every emitter green)" : "") + ", the 3.3.5 row's " +
                         std::to_string(visual3) + " and " + std::to_string(color3) + ": its row gives " + std::to_string(given.visual) + " and " +
                         std::to_string(given.particleColor) + (e.item ? ", the 3.3.5 row's where retail has none" : "") + " (RetailItemsVisualsFromRetail)");
            else if (!e.ownEffects && (e.display.itemVisual || e.display.particleColor))
                Tell(false, e.item ? "effects-item-off" : "effects-off", key,
                     who + ": the retail row's ItemVisual " + std::to_string(e.display.itemVisual) + " and ParticleColorID " +
                         std::to_string(e.display.particleColor) + " left, the 3.3.5 row's " + std::to_string(visual3) + " and " + std::to_string(color3) +
                         " kept (RetailItemsVisualsFromRetail off)");
        }

        /// Item.dbc's row of an item (ItemRec: display +0x14, inventory type +0x18), null for none.
        const uint8_t* ItemRow(uint32_t item)
        {
            const int32_t maxId = *reinterpret_cast<const int32_t*>(kItemDb + 0x0C), minId = *reinterpret_cast<const int32_t*>(kItemDb + 0x10);
            const auto* const* byId = *reinterpret_cast<const uint8_t* const* const*>(kItemDb + 0x20);
            if (!byId || static_cast<int32_t>(item) < minId || static_cast<int32_t>(item) > maxId)
                return nullptr;
            return byId[static_cast<int32_t>(item) - minId];
        }

        /// Item.dbc's rows as its file gave them: WowClientDB<ItemRec>'s records (+0x1C, 0x20 bytes each) over
        /// numRecords (+0x08), each with its id (+0x00). From the bytes of Wow.exe 3.3.5a: g_itemDB's vtable 0x00A27EF0 (set
        /// at 0x009D82C7), its LoadRecords 0x0065C760 allocates numRecords << 5 bytes into +0x1C, reads each row at
        /// +0x1C + i * 0x20 while i < [+0x08] and only then makes the index by id (+0x20); GetRecordByIndex 0x0065F690
        /// reads +0x1C + index * 0x20 for index < [+0x08]. No code of Wow.exe names them by address (only +0x0C, +0x10,
        /// +0x20: 39 inlined reads). The index is not the file: an extension may give it rows of items Item.dbc lacks
        /// (wxl-procedural-items: its generated items, and with MissingItemRecords every item of the item cache, from
        /// itemcache.wdb at start), kept in its own storage, never in `records`. Whether an item of Item.dbc names a
        /// display is the file's alone. False when the table is not loaded yet.
        template <class F>
        bool ForEachFileRow(F&& each)
        {
            const int32_t count = *reinterpret_cast<const int32_t*>(kItemDb + 0x08);
            const uint8_t* records = *reinterpret_cast<const uint8_t* const*>(kItemDb + 0x1C);
            if (!records || count <= 0)
                return false;
            for (int32_t i = 0; i < count; ++i)
            {
                const uint8_t* row = records + 0x20 * static_cast<size_t>(i);
                if (const uint32_t id = rec::U32(row, 0x00))
                    each(id, row);
            }
            return true;
        }

        uint32_t DisplayOfItem(uint32_t item)
        {
            const auto it = g_displayOfItem.find(item);
            if (it != g_displayOfItem.end())
                return it->second;
            const uint32_t display = Ready() ? Tables().DisplayOfItem(item) : 0;
            return g_displayOfItem[item] = display;
        }

        /// The tag of an item worn with a 3.3.5 display (0: none), made the first time; 0 when the item has no retail
        /// appearance (no ItemModifiedAppearance of modifier 0, or its ItemDisplayInfo row absent): logged once.
        uint32_t Tag(uint32_t item, uint32_t display3)
        {
            if (!item)
                return 0;
            std::lock_guard<std::recursive_mutex> guard(g_lock);
            if (const auto it = g_tagOf.find({item, display3}); it != g_tagOf.end())
                return it->second;
            Entry e;
            e.item = item, e.display3 = display3;
            const uint32_t display = DisplayOfItem(item);
            if (!display || !Tables().Display(display, e.display))
            {
                g_tagOf[{item, display3}] = 0;
                if (Ready())
                    Tell(false, "no-retail", item,
                         "item " + std::to_string(item) + " (display " + std::to_string(display3) + "): " +
                             (display ? "ItemDisplayInfo " + std::to_string(display) + " not in the deployed table"
                                      : std::string("no ItemModifiedAppearance in the deployed tables")) +
                             ": its 3.3.5 appearance");
                return 0;
            }
            e.sections = TextureSections(Tables(), display);
            const uint32_t tag = kTagBase + static_cast<uint32_t>(g_entries.size());
            g_markers.push_back("wxl-retail-item-" + std::to_string(tag));
            e.marker = g_markers.back().c_str();
            // Its effects: its retail row's ItemVisual and ParticleColorID where the client's tables hold
            // them, over the 3.3.5 row's own (character/RetailDisplayRule.hpp, MergeEffects).
            SetEffects(e, display);
            g_entries.push_back(e);
            g_tagOf[{item, display3}] = tag;
            Tell(false, "tag", tag,
                 "item " + std::to_string(item) + " (display " + std::to_string(display3) + ") drawn with retail ItemDisplayInfo " +
                     std::to_string(display) + " (body sections " + std::to_string(e.sections) + " as a mask, models " +
                     std::to_string(e.display.modelRes[0]) + "/" + std::to_string(e.display.modelRes[1]) + " of ModelType " +
                     std::to_string(e.display.modelType[0]) + "/" + std::to_string(e.display.modelType[1]) + "), display id " + std::to_string(tag));
            // A collection (ModelType 1) and a 3D cloak (ModelType 4) are drawn on a retail body in the cloak slot
            // (character/ItemCollections.hpp).
            for (uint32_t m = 0; m < 2; ++m)
                if (e.display.modelRes[m] && e.display.modelType[m] == 4)
                    Tell(false, "bones-model", (uint64_t{item} << 1) | m,
                         "item " + std::to_string(item) + ": model " + std::to_string(m) + " (resource " + std::to_string(e.display.modelRes[m]) +
                             ") is ModelType 4, a 3D cloak: drawn in the cloak slot on a retail body (its line \"3D cloak\")");
            return tag;
        }

        bool EntryOf(uint32_t tag, Entry& out)
        {
            if (tag < kTagBase)
                return false;
            std::lock_guard<std::recursive_mutex> guard(g_lock);
            const uint32_t i = tag - kTagBase;
            if (i >= g_entries.size())
                return false;
            out = g_entries[i];
            return true;
        }

        /// Whether an item of Item.dbc names a display (its rows' display +0x14), the set made once.
        bool NamedByItem(uint32_t display3)
        {
            std::lock_guard<std::recursive_mutex> guard(g_lock);
            // Item.dbc's file rows alone (ForEachFileRow): an item an extension adds to the index (a generated
            // item, an item of the cache) names no display here, whenever the set is made.
            if (!g_namedBuilt)
                g_namedBuilt = ForEachFileRow([](uint32_t, const uint8_t* row) { g_namedDisplays.insert(rec::U32(row, 0x14)); });
            return g_namedDisplays.count(display3) != 0;
        }

        /// The tag of a display known alone (an item the client's Item.dbc lacks: its ItemID has no retail appearance)
        /// drawn with the retail ItemDisplayInfo of that id (0 otherwise; character/RetailDisplayRule.hpp):
        ///  - the client's ItemDisplayInfo.dbc has no row of it: a retail item the server knows and the client does not
        ///    (the imported items: item_template's display is the retail one, e.g. item 124319 sent with 141212, which
        ///    the deployed ItemDisplayInfo.dbc, ids up to 800010, had no row of; from a script over patch-D's
        ///    ItemDisplayInfo.dbc and Item.dbc). On the glue screens, which give the display alone, it named nothing:
        ///    the item was not drawn at all;
        ///  - its row draws nothing and no item of Item.dbc names it (RetailItemsIconOnlyRows): the added rows at the
        ///    retail ids of the generated items' appearances (entry 1 000 000 and up), the icon alone, the drawing left
        ///    to the retail files. The tag's row is that row (its icon kept), as an item's is its 3.3.5 one.
        /// A row that draws is never taken over. No ItemID: the entry's item is 0.
        uint32_t TagOfRetailDisplay(uint32_t display3)
        {
            if (!display3 || display3 >= kTagBase || !Ready())
                return 0;
            std::lock_guard<std::recursive_mutex> guard(g_lock);
            if (const auto it = g_tagOf.find({0u, display3}); it != g_tagOf.end())
                return it->second;
            uint8_t row3[rec::kSize];
            Entry e;
            e.display3 = display3;
            const bool retail = Tables().Display(display3, e.display);
            const bool have3 = Row3(static_cast<int32_t>(display3), row3);
            const retail_display::Verdict verdict =
                retail_display::Judge(have3 ? row3 : nullptr, have3 && retail && NamedByItem(display3), retail, g_config.iconOnlyRows);
            if (!retail_display::Retail(verdict))
            {
                g_tagOf[{0u, display3}] = 0;
                // A row that draws nothing, left: told (the others are every display the client draws itself).
                if (verdict == retail_display::Verdict::NamedByItem || verdict == retail_display::Verdict::IconOnlyOff)
                    Tell(false, "display-kept", display3,
                         "display " + std::to_string(display3) + ": " + retail_display::Name(verdict) +
                             ", the retail ItemDisplayInfo of that id left: the client's (RetailItemsIconOnlyRows)");
                return 0;
            }
            e.sections = TextureSections(Tables(), display3);
            const uint32_t tag = kTagBase + static_cast<uint32_t>(g_entries.size());
            g_markers.push_back("wxl-retail-item-" + std::to_string(tag));
            e.marker = g_markers.back().c_str();
            // Its effects: the retail row's ItemVisual and ParticleColorID, each the client's table holds.
            SetEffects(e, display3);
            g_entries.push_back(e);
            g_tagOf[{0u, display3}] = tag;
            Tell(false, "tag-display", tag,
                 "display " + std::to_string(display3) + " (" + retail_display::Name(verdict) +
                     ") drawn with the retail ItemDisplayInfo of that id (body sections " + std::to_string(e.sections) + " as a mask, models " +
                     std::to_string(e.display.modelRes[0]) + "/" + std::to_string(e.display.modelRes[1]) + " of ModelType " +
                     std::to_string(e.display.modelType[0]) + "/" + std::to_string(e.display.modelType[1]) + "), display id " + std::to_string(tag) +
                     (verdict == retail_display::Verdict::IconOnly ? ", its icon the row's (RetailItemsIconOnlyRows)" : ""));
            return tag;
        }

        /// The tag of a 3.3.5 display when all its items of Item.dbc with a retail appearance have the same one
        /// (99.6 % of the displays of the 3.3.5 items with one: 64 of 17 309 are shared by items of different retail
        /// appearances, from a script over Item.dbc 3.3.5 and the 12.1.7 tables); 0 otherwise (logged once).
        uint32_t TagByDisplay(uint32_t display3)
        {
            if (!g_config.byDisplay || !display3 || display3 >= kTagBase || !Ready())
                return 0;
            std::lock_guard<std::recursive_mutex> guard(g_lock);
            if (!g_byDisplayBuilt)
            {
                g_byDisplayBuilt = true;
                std::unordered_map<uint32_t, uint32_t> displayOfDisplay; // 3.3.5 display -> its retail display
                // Item.dbc's file rows alone (ForEachFileRow); a display's item is its smallest id, as the
                // walk of the index by id gave it (the deployed Item.dbc: 46 107 rows sorted by id, none twice).
                ForEachFileRow([&](uint32_t id, const uint8_t* row) {
                    const uint32_t d3 = rec::U32(row, 0x14);
                    const uint32_t retail = d3 ? Tables().DisplayOfItem(id) : 0;
                    if (!retail)
                        return;
                    const auto [it, made] = g_itemOfDisplay.insert({d3, {id, false}});
                    const auto [rt, rmade] = displayOfDisplay.insert({d3, retail});
                    if (!made && id < it->second.first)
                        it->second.first = id;
                    if (!made && rt->second != retail)
                        it->second.second = true;
                });
                size_t ambiguous = 0;
                for (const auto& [d, v] : g_itemOfDisplay)
                    ambiguous += v.second;
                wxl::Log::Info("items: {} 3.3.5 displays named by their items of a retail appearance, {} of them by items of different "
                               "ones (kept 3.3.5) (RetailItemsByDisplay)", g_itemOfDisplay.size(), ambiguous);
            }
            const auto it = g_itemOfDisplay.find(display3);
            if (it == g_itemOfDisplay.end())
                return TagOfRetailDisplay(display3);
            if (it->second.second)
            {
                Tell(false, "ambiguous", display3, "display " + std::to_string(display3) +
                                                       ": its items have different retail appearances, no ItemID here: its 3.3.5 appearance");
                return 0;
            }
            return Tag(it->second.first, display3);
        }

        /// Whether the client is in the world (the glue screens have no active player).
        bool InWorld() { return wxl::game::world::ActivePlayerGuid() != 0; }

        /// A FileDataID's name when the client's files hold it.
        bool FileOf(uint32_t fdid, const char* extension, char (&out)[bind::kNameSize])
        {
            return fdid && bind::NameOf(fdid, extension, out) && stock::FileExists(out);
        }

        /// A texture as the client makes a model's (CM2Shared::Initialize: linear, mipmapped, wrapped), null when not made.
        CTexture* MakeTexture(const char* path)
        {
            CGxTexFlags flags;
            stock::CGxTexFlags_ctor(&flags, nullptr, GxTex_Linear, 0, 0, 0, 0, 0, 1, 0, 0, 0);
            flags.m_filter = GxTex_LinearMipLinear;
            flags.m_wrapU = 1;
            flags.m_wrapV = 1;
            return stock::TextureCreate(path, flags, &stock::GetGlobalStatusObj(), 0);
        }

        /// The model a parent has attached at a link (CM2Model m_attachList +0x58, m_attachNext +0x60, m_attachmentId +0x50).
        CM2Model* Attached(CM2Model* parent, uint32_t link)
        {
            for (CM2Model* child = parent ? parent->m_attachList : nullptr; child; child = child->m_attachNext)
                if (child->m_attachmentId == link)
                    return child;
            return nullptr;
        }

        /// A model's textures past its object skin (ItemDisplayInfoModelMatRes types 3, 4...: a weapon's blade and
        /// handle), bound to the model attached at a link.
        void BindExtraTextures(CM2Model* parent, uint32_t link, const Model& model, uint32_t item)
        {
            CM2Model* child = Attached(parent, link);
            for (const Model::Texture& t : model.textures)
            {
                if (t.type == 2)
                    continue;
                char path[bind::kNameSize];
                if (!child || !FileOf(t.fdid, "blp", path))
                {
                    Tell(true, "extra", (uint64_t{item} << 8) | t.type,
                         "item " + std::to_string(item) + ": texture type " + std::to_string(t.type) + " (file " + std::to_string(t.fdid) +
                             (child ? ") missing" : "): no model at its link") + ": not bound");
                    continue;
                }
                if (CTexture* texture = MakeTexture(path))
                {
                    stock::ReplaceTexture(child, nullptr, t.type, texture);
                    stock::HandleClose(reinterpret_cast<HOBJECT__*>(texture));
                }
            }
        }

        /// A file of the client's read whole (at most 16 MiB), empty when absent.
        std::vector<uint8_t> ReadWhole(const char* path)
        {
            std::vector<uint8_t> bytes;
            SFileImpl* file = nullptr;
            if (!stock::SFile_OpenEx(nullptr, path, 0, &file) || !file)
                return bytes;
            const uint32_t size = stock::SFileGetFileSize(file, nullptr);
            bytes.resize(size <= (16u << 20) ? size : 0);
            uint32_t got = 0;
            if (bytes.empty() || !stock::SFileReadFile(file, bytes.data(), size, &got, nullptr, 0) || got != size)
                bytes.clear();
            stock::SFileCloseFile(file);
            return bytes;
        }

        /// A shoulder model's group 26 variant its display shows (character/ShoulderGeosets.hpp, RetailShoulderGeosets),
        /// the others of the group hidden on the model attached at `link` (SetGeometryVisible keeps the calls for a model
        /// not loaded yet). Its files read once (the model and its 00 skin). What the item's line adds, empty when the
        /// file has fewer than two variants.
        std::string ShoulderVariant(CM2Model* parent, uint32_t link, const Model& model, const Entry& e, const char* side)
        {
            static std::map<uint32_t, shoulders::Variants> known;
            CM2Model* child = Attached(parent, link);
            if (!child || !g_config.shoulderGeosets)
                return {};
            auto it = known.find(model.fdid);
            if (it == known.end())
            {
                char path[bind::kNameSize];
                shoulders::Variants v;
                if (FileOf(model.fdid, "m2", path))
                {
                    const std::vector<uint8_t> m2 = ReadWhole(path);
                    std::string skinPath(path);
                    skinPath.resize(skinPath.size() - 3);
                    skinPath += "00.skin";
                    const std::vector<uint8_t> skin = ReadWhole(skinPath.c_str());
                    v = shoulders::Read(m2.data(), m2.size(), skin.data(), skin.size());
                }
                it = known.emplace(model.fdid, std::move(v)).first;
            }
            std::vector<uint32_t> given;
            for (const Model::Texture& t : model.textures)
                given.push_back(t.type);
            const uint16_t shown = shoulders::Choose(it->second, e.display.attachGeoset[0], given);
            if (!shown)
                return {};
            stock::SetGeometryVisible(child, nullptr, 2600, 2699, 0);
            stock::SetGeometryVisible(child, nullptr, shown, shown, 1);
            std::string of;
            for (const shoulders::Variants::Variant& x : it->second.list)
                of += " " + std::to_string(x.geoset);
            return std::string(", ") + side + " geoset " + std::to_string(shown) + " of" + of + " shown (RetailShoulderGeosets; the variant drawing "
                   "the runtime textures its display gives, not confirmed against retail)";
        }

        /// A model file's texture table (character/OwnTextures.hpp), read once a FileDataID.
        const own::Textures& OwnTexturesOf(uint32_t fdid, const char* path)
        {
            static std::mutex lock;
            static std::map<uint32_t, own::Textures> known;
            std::lock_guard<std::mutex> guard(lock);
            auto it = known.find(fdid);
            if (it == known.end())
            {
                const std::vector<uint8_t> m2 = ReadWhole(path);
                it = known.emplace(fdid, own::Read(m2.data(), m2.size())).first;
            }
            return it->second;
        }

        /// An attached model's files for a wearer: its model and object skin (type 2) present, or no object skin
        /// named and none drawn by its file (RetailItemsOwnTextures). False (logged once): the caller draws the
        /// 3.3.5 model.
        bool ModelFiles(const Entry& e, uint32_t modelIndex, const Wearer& w, int32_t position, Model& model, char (&modelPath)[bind::kNameSize],
                        char (&texturePath)[bind::kNameSize], const char* what)
        {
            if (!AttachedModel(Tables(), e.display, modelIndex, w, position, model))
                return false;
            uint32_t skin = 0;
            for (const Model::Texture& t : model.textures)
                if (t.type == 2)
                    skin = t.fdid;
            const bool haveModel = FileOf(model.fdid, "m2", modelPath);
            const bool haveSkin = FileOf(skin, "blp", texturePath);
            if (haveModel && haveSkin)
                return true;
            // No object skin named: a model whose file draws none is drawn with its own textures.
            if (haveModel && !skin && g_config.ownTextures)
            {
                const own::Textures& t = OwnTexturesOf(model.fdid, modelPath);
                if (t.readable && !t.ObjectSkin())
                {
                    // AddLink binds this texture as the object skin, which no batch of the file draws: one of the
                    // file's own, else a name no file has (TextureCreate 0x004B9760 then gives its solid default
                    // colour; nothing draws it either).
                    if (!FileOf(t.FirstFile(), "blp", texturePath))
                        std::snprintf(texturePath, sizeof texturePath, "%s", "Item\\ObjectComponents\\Weapon\\wxl-retail-item-none.blp");
                    Tell(false, "own-textures", (uint64_t{e.display.id} << 8) | modelIndex,
                         std::string(what) + " of item " + std::to_string(e.item) + " (ItemDisplayInfo " + std::to_string(e.display.id) +
                             "): no object skin named, its file " + modelPath + " draws none (" + std::to_string(t.types.size()) +
                             " textures, all its own): drawn with them (RetailItemsOwnTextures)");
                    return true;
                }
                if (t.readable)
                    Tell(true, "own-textures-skin", (uint64_t{e.display.id} << 8) | modelIndex,
                         std::string(what) + " of item " + std::to_string(e.item) + " (ItemDisplayInfo " + std::to_string(e.display.id) +
                             "): no object skin named but its file " + modelPath + " draws one: its 3.3.5 model (not confirmed: what retail binds there)");
            }
            Tell(true, "model-file", (uint64_t{e.item} << 32) | (modelIndex << 8) | w.race << 1 | w.sex,
                 std::string(what) + " of item " + std::to_string(e.item) + " (ItemDisplayInfo " + std::to_string(e.display.id) + ", race " +
                     std::to_string(w.race) + " sex " + std::to_string(w.sex) + "): " + (haveModel ? "" : "model " + std::to_string(model.fdid) + " ") +
                     (haveSkin ? "" : "texture " + std::to_string(skin) + " ") + "not in the client's files: its 3.3.5 model");
            return false;
        }

        Wearer WearerOf(const Component& c) { return {c.Race(), c.Sex(), c.Class()}; }

        // ---- the trace of a retail item's layers (worn in the world, no layer of it painted) ----

        /// CCharacterComponent's fields the layers go through (ItemsLoaded 0x004ED6D0: m_dirtySections +0x0C,
        /// 10 CharacterSections from +0x1D0 of 0x3C bytes: m_layerTex[7] +0x00, m_layerItemDisplayId[7] +0x1C,
        /// m_layerMask +0x38; m_flags +0x08; ComponentData m_flags +0x3C, its bit 0 an NPC's baked skin: AddItem and
        /// UpdateTextureSlot lay no layer out then).
        uint32_t U32At(const uint8_t* p, size_t at) { return *reinterpret_cast<const uint32_t*>(p + at); }
        uint32_t LayerDisplay(const uint8_t* p, uint32_t section, uint32_t layer) { return U32At(p, 0x1D0 + section * 0x3C + 0x1C + layer * 4); }
        const void* LayerTexture(const uint8_t* p, uint32_t section, uint32_t layer)
        {
            return *reinterpret_cast<const void* const*>(p + 0x1D0 + section * 0x3C + layer * 4);
        }

        std::string Hex(uint32_t v)
        {
            char b[16];
            std::snprintf(b, sizeof b, "0x%X", v);
            return b;
        }

        /// The layers holding a display: "section/layer(texture made or not)" each.
        std::string LayersOf(const uint8_t* p, uint32_t display)
        {
            std::string out;
            for (uint32_t s = 0; s < 10; ++s)
                for (uint32_t l = 0; l < 7; ++l)
                    if (LayerDisplay(p, s, l) == display)
                        out += (out.empty() ? "" : " ") + std::to_string(s) + "/" + std::to_string(l) + (LayerTexture(p, s, l) ? "(texture)" : "(none yet)") +
                               (((U32At(p, 0x1D0 + s * 0x3C + 0x38) >> l) & 1) ? "(shown)" : "");
            return out.empty() ? "none" : out;
        }

        std::string StateOf(const uint8_t* p)
        {
            return "component " + Hex(static_cast<uint32_t>(reinterpret_cast<uintptr_t>(p))) + " flags " + Hex(U32At(p, 0x08)) + " dirty " +
                   Hex(U32At(p, 0x0C)) + " data flags " + Hex(U32At(p, 0x3C)) + (RetailBody(p) ? ", a retail body" : ", not a retail body") +
                   (skin::Composes(p) ? ", its sheet ours" : ", its sheet the client's") + (InWorld() ? ", in the world" : ", on a glue screen");
        }

        wxl::Hook<decltype(&CCharacterComponent_ItemsLoaded)> g_itemsLoaded;
    }

    // WowClientDB_RLE<ItemDisplayInfoRec>::GetRecord, Wow.exe 0x004CFD90 (thiscall: id, record out).
    int32_t __fastcall ItemDisplayInfo_GetRecord(void* db, void* edx, int32_t id, uint8_t* out)
    {
        if (static_cast<uint32_t>(id) < kTagBase || !out)
        {
            const int32_t found = g_getRecord(db, edx, id, out);
            if (found || !out || id <= 0 || !g_config.on || !g_config.handRows)
                return found;
            // A weapon's display the client has no row of (a retail item the server knows and the client does not:
            // 237739's 709255): the selection screen, the creation screen and the DressUpModels read its row
            // before AddHandItem and draw nothing without one, where the world asks its tag (VisibleItem_C::GetDisplayID).
            // Those calls alone get the row of its retail display's tag, which AddHandItem draws with the retail files.
            const auto from = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(_ReturnAddress()));
            const char* who = hand_rows::CallerName(from);
            const uint32_t tag = who ? TagOfRetailDisplay(static_cast<uint32_t>(id)) : 0;
            if (!tag || !ItemDisplayInfo_GetRecord(db, edx, static_cast<int32_t>(tag), out))
                return found;
            Tell(false, "hand-row", (uint64_t{static_cast<uint32_t>(id)} << 32) | from,
                 "display " + std::to_string(id) + " (no row of ItemDisplayInfo.dbc) asked by " + who +
                     " before AddHandItem: the row of display id " + std::to_string(tag) + " given, its weapon drawn (RetailItemsHandRows)");
            return 1;
        }
        Entry e;
        if (!EntryOf(static_cast<uint32_t>(id), e))
            return g_getRecord(db, edx, id, out);
        if (!e.display3 || !g_getRecord(db, edx, static_cast<int32_t>(e.display3), out))
        {
            // An item of no 3.3.5 row (the creation screen's retail outfit): a row of nothing but the retail one.
            std::memset(out, 0, rec::kSize);
            for (size_t at : {rec::kModelName, rec::kModelName + 4, rec::kModelTexture, rec::kModelTexture + 4, rec::kIcon, rec::kIcon + 4})
                rec::Str(out, at) = kEmpty;
            for (uint32_t s = 0; s < 8; ++s)
                rec::Str(out, rec::kTexture + 4 * s) = kEmpty;
        }
        rec::U32(out, rec::kId) = static_cast<uint32_t>(id);
        // The client's three geoset groups (sleeves or gloves, the legs and the robe: GeosRenderPrep, UpdateItem's
        // layers) are the retail display's first three.
        for (uint32_t g = 0; g < 3; ++g)
            rec::U32(out, rec::kGeosetGroup + 4 * g) = e.display.geoset[g];
        // Its body textures: a section the retail display paints, the marker; any other, none.
        for (uint32_t s = 0; s < 8; ++s)
            rec::Str(out, rec::kTexture + 4 * s) = (e.sections >> s) & 1 ? e.marker : kEmpty;
        // Its attached models: named (the client asks for a name before it composes a helm's path), the retail files
        // given where the path is made.
        for (uint32_t m = 0; m < 2; ++m)
            if (e.display.modelRes[m] && e.display.modelType[m] == 0 && !*rec::Str(out, rec::kModelName + 4 * m))
                rec::Str(out, rec::kModelName + 4 * m) = e.marker;
        // Its glow and particle colour, the retail row's: every reader of them reads this row
        // (AddLink's ItemVisual and ParticleColorID, GetItemEnchantmentVisualID).
        if (e.ownEffects)
            retail_display::WriteEffects(out, e.item ? retail_display::MergeEffects(e.effects, rec::U32(out, rec::kItemVisual),
                                                                                    rec::U32(out, retail_display::kParticleColor))
                                                     : e.effects);
        return 1;
    }

    // VisibleItem_C::GetDisplayID, Wow.exe 0x00758E50 (thiscall): a player's visible item's display, from its ItemID.
    uint32_t __fastcall VisibleItem_C_GetDisplayID(const int32_t* item, void* edx)
    {
        const uint32_t display = g_getDisplayId(item, edx);
        if (!g_config.on || !item || static_cast<int32_t>(display) <= 0 || display >= kTagBase)
            return display;
        // An item of no retail appearance by its ItemID (the server's own entries, which the client's Item.dbc lacks):
        // its display, when that is a retail one the client has no drawing of (TagOfRetailDisplay). Its
        // weapons too: CGPlayer_C::GetVirtualItemDisplayID (0x006E05D0) asks here (0x006E062A), and
        // GetVirtualItemDisplayRec (0x006DC7E0) reads the tag's row, which AddHandItem draws.
        uint32_t tag = Tag(static_cast<uint32_t>(std::abs(item[0])), display);
        if (!tag)
            tag = TagOfRetailDisplay(display);
        // Who asked (once per item and caller: EquipVisibleItem 0x006E08C0 lays it on the world's model).
        if (tag && g_config.trace)
        {
            const auto from = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(_ReturnAddress()));
            Tell(false, "trace-display", (uint64_t{static_cast<uint32_t>(std::abs(item[0]))} << 32) | from,
                 "trace: VisibleItem_C::GetDisplayID of item " + std::to_string(std::abs(item[0])) + " (display " + std::to_string(display) +
                     ") -> display id " + std::to_string(tag) +
                     ", asked from " + Hex(from) + (InWorld() ? " in the world" : " on a glue screen") + " (RetailItemsTrace)");
        }
        return tag ? tag : display;
    }

    // CGUnit_C::GetVirtualItemDisplayRec, Wow.exe 0x0071F540 (thiscall: slot, record out): a unit's (not a player's:
    // CGPlayer_C has its own, 0x006DC7E0) weapon of its virtual item slot. 7 613 retail models of the deployment take
    // a 3.3.5 model's path, 356 of them with no texture to replace: their ItemID's retail display names
    // the model of the right colour.
    int32_t __fastcall CGUnit_C_GetVirtualItemDisplayRec(uint8_t* unit, void* edx, uint32_t slot, uint8_t* record)
    {
        const int32_t found = g_virtualItemRec(unit, edx, slot, record);
        if (!found || !g_config.on || !g_config.npcWeapons || slot > 2 || !unit || !record)
            return found;
        const auto* data = *reinterpret_cast<const uint8_t* const*>(unit + 0xD0); // CGUnit_C m_unit
        const uint32_t item = data ? reinterpret_cast<const uint32_t*>(data + 0xC8)[slot] : 0;
        if (const uint32_t tag = Tag(item, rec::U32(record, rec::kId)))
            ItemDisplayInfo_GetRecord(kItemDisplayInfoDb, nullptr, static_cast<int32_t>(tag), record);
        return found;
    }

    namespace
    {
        /// After the client's AddItem of a tag: where its layers went (once per tag, component and screen).
        void TraceAdd(uint8_t* self, int32_t slot, const uint8_t* record)
        {
            const uint32_t id = record ? rec::U32(record, rec::kId) : 0;
            Entry e;
            if (!g_config.trace || !self || !EntryOf(id, e))
                return;
            uint32_t painted = 0;
            for (uint32_t s = 0; s < 8; ++s)
                if (rec::Str(record, rec::kTexture + 4 * s) == e.marker)
                    painted |= 1u << s;
            Tell(false, "trace-add", (uint64_t{id} << 33) ^ (uint64_t{static_cast<uint32_t>(reinterpret_cast<uintptr_t>(self))} << 1) ^ (InWorld() ? 1u : 0u),
                 "trace: AddItem slot " + std::to_string(slot) + " of item " + std::to_string(e.item) + " (display id " + std::to_string(id) +
                     ", ItemDisplayInfo " + std::to_string(e.display.id) + "): its row's marked sections " + Hex(painted) + " (of " +
                     Hex(e.sections) + "); its layers (section/layer) " + LayersOf(self, id) + "; " + StateOf(self) + " (RetailItemsTrace)");
        }
    }

    // CCharacterComponent::ItemsLoaded, Wow.exe 0x004ED6D0 (thiscall: wait; its result in al): the dirty sections'
    // layers loaded. Traced only: a tag's layer still to load (once per tag, section and component).
    uint32_t __fastcall CCharacterComponent_ItemsLoaded(uint8_t* self, void* edx, int32_t wait)
    {
        if (g_config.trace && self)
        {
            const uint32_t dirty = U32At(self, 0x0C);
            for (uint32_t s = 0; s < 10; ++s)
                if ((dirty >> s) & 1)
                    for (uint32_t l = 0; l < 7; ++l)
                        if (const uint32_t d = LayerDisplay(self, s, l); d >= kTagBase && !LayerTexture(self, s, l))
                            Tell(false, "trace-load", (uint64_t{d} << 36) ^ (uint64_t{s} << 32) ^ static_cast<uint32_t>(reinterpret_cast<uintptr_t>(self)),
                                 "trace: ItemsLoaded(" + std::to_string(wait) + ") to load section " + std::to_string(s) + " layer " + std::to_string(l) +
                                     " of display id " + std::to_string(d) + "; " + StateOf(self) + " (RetailItemsTrace)");
        }
        return g_itemsLoaded(self, edx, wait);
    }

    // CCharacterComponent::AddItem, Wow.exe 0x004F2640 (thiscall: item slot, record, item visual).
    void __fastcall CCharacterComponent_AddItem(uint8_t* self, void* edx, int32_t slot, const uint8_t* record, int32_t visual)
    {
        // The glue screens give displays alone: a display all of whose items have the same retail appearance takes it.
        if (g_config.on && record && !InWorld() && !NpcComponent(self))
        {
            const uint32_t id = rec::U32(record, rec::kId);
            if (id && id < kTagBase)
                if (const uint32_t tag = TagByDisplay(id))
                {
                    uint8_t tagged[rec::kSize];
                    if (ItemDisplayInfo_GetRecord(kItemDisplayInfoDb, nullptr, static_cast<int32_t>(tag), tagged))
                    {
                        g_addItem(self, edx, slot, tagged, visual);
                        TraceAdd(self, slot, tagged);
                        buckles::AfterAddItem(self, slot, visual);
                        return collections::AfterAddItem(self, slot);
                    }
                }
        }
        g_addItem(self, edx, slot, record, visual);
        TraceAdd(self, slot, record);
        // A belt's buckle: a model the client attaches to no belt (character/BeltBuckles.hpp); an item's collection
        // model, which follows the character's bones (character/ItemCollections.hpp).
        buckles::AfterAddItem(self, slot, visual);
        collections::AfterAddItem(self, slot);
    }

    // CCharacterComponent::AddItem(slot, display id, visual), Wow.exe 0x004F2830 (thiscall, ret 0xC): the record of the
    // display read (GetRecord), then AddItem(record) (0x004F2640); nothing when the client's table has no row of it
    // (its code: CopyRowData then a jump past the call). AddItemBySlot (0x004F2880), the selection screen's
    // dressing, takes this way: a retail item the client does not know (its display the retail one) was
    // never drawn there. So do the dressing room (CGDressUpModelFrame::TryOnWithVisual, 11 calls) and the
    // mirror images. Such a display takes the retail ItemDisplayInfo of its id (TagOfRetailDisplay): one the client has
    // no row of, or one whose row draws nothing and no item names (the added rows for the generated items).
    void __fastcall CCharacterComponent_AddItemById(uint8_t* self, void* edx, int32_t slot, int32_t display, int32_t visual)
    {
        if (g_config.on && display > 0 && static_cast<uint32_t>(display) < kTagBase)
            if (const uint32_t tag = TagOfRetailDisplay(static_cast<uint32_t>(display)))
                display = static_cast<int32_t>(tag);
        g_addItemById(self, edx, slot, display, visual);
    }

    // CCharacterComponent::LoadItemComponentTexture, Wow.exe 0x004E6FB0 (thiscall: record, section): a layer's texture.
    void* __fastcall CCharacterComponent_LoadItemComponentTexture(uint8_t* self, void* edx, const uint8_t* record, uint32_t section)
    {
        Entry e;
        if (!record || section >= 8 || !EntryOf(rec::U32(record, rec::kId), e) || rec::Str(record, rec::kTexture + 4 * section) != e.marker)
        {
            if (g_config.trace && record && rec::U32(record, rec::kId) >= kTagBase)
                Tell(true, "trace-skip", (uint64_t{rec::U32(record, rec::kId)} << 8) | section,
                     "trace: LoadItemComponentTexture section " + std::to_string(section) + " of display id " + std::to_string(rec::U32(record, rec::kId)) +
                         ": " + (EntryOf(rec::U32(record, rec::kId), e) ? "its texture string not the tag's marker" : "no entry of that tag") +
                         ": the client's path (RetailItemsTrace)");
            return g_loadTexture(self, edx, record, section);
        }
        if (g_config.trace && self)
            Tell(false, "trace-tex", (uint64_t{rec::U32(record, rec::kId)} << 36) ^ (uint64_t{section} << 32) ^ static_cast<uint32_t>(reinterpret_cast<uintptr_t>(self)),
                 "trace: LoadItemComponentTexture section " + std::to_string(section) + " of item " + std::to_string(e.item) + " (display id " +
                     std::to_string(rec::U32(record, rec::kId)) + "); " + StateOf(self) + " (RetailItemsTrace)");
        const Component c{self};
        const Wearer w = WearerOf(c);
        uint32_t extra = 0;
        const uint32_t fdid = SectionTexture(Tables(), e.display.id, section, w, &extra);
        char path[bind::kNameSize];
        if (FileOf(fdid, "blp", path))
        {
            Tell(false, "texture", (uint64_t{e.item} << 40) | (uint64_t{section} << 32) | (w.race << 8) | (w.sex << 4) | (w.cls & 0xF),
                 "item " + std::to_string(e.item) + " section " + std::to_string(section) + " (race " + std::to_string(w.race) + " sex " +
                     std::to_string(w.sex) + " class " + std::to_string(w.cls) + "): " + path);
            if (extra)
                Tell(true, "extra-section", (uint64_t{e.display.id} << 8) | section,
                     "ItemDisplayInfo " + std::to_string(e.display.id) + " section " + std::to_string(section) + ": " + std::to_string(extra) +
                         " more material(s), the first painted");
            return stock::TextureCacheCreateTexture(path);
        }
        // The file missing (or no file for this wearer): the section's 3.3.5 texture, when the item has one.
        uint8_t row3[rec::kSize];
        const bool have3 = Row3(static_cast<int32_t>(e.display3), row3) && *rec::Str(row3, rec::kTexture + 4 * section);
        Tell(true, "texture-file", (uint64_t{e.item} << 40) | (uint64_t{section} << 32) | (w.race << 8) | (w.sex << 4),
             "item " + std::to_string(e.item) + " section " + std::to_string(section) + " (race " + std::to_string(w.race) + " sex " +
                 std::to_string(w.sex) + " class " + std::to_string(w.cls) + "): " +
                 (fdid ? "file " + std::to_string(fdid) + " not in the client's files" : std::string("no file of TextureFileData for it")) +
                 (have3 ? ": its 3.3.5 texture" : ": none (no 3.3.5 texture there)"));
        if (have3)
            return g_loadTexture(self, edx, row3, section);
        // A texture the client cannot read: its layer is left out, as a 3.3.5 file missing is (TextureCacheHasMips 0).
        return stock::TextureCacheCreateTexture(fdid ? path : "Item\\TextureComponents\\wxl-retail-item-none.blp");
    }

    // CCharacterComponent::ComposeHelmModelFilePath, Wow.exe 0x004E7800 (thiscall: ChrRaces row, record, buffer, size):
    // its one caller GetHelmModelFilePath (0x004EEFA0), whose path AddHelm draws and IsHelmModelCorrect compares.
    int32_t __fastcall CCharacterComponent_ComposeHelmModelFilePath(uint8_t* self, void* edx, const void* raceRec, const uint8_t* record,
                                                                    char* buffer, uint32_t size)
    {
        Entry e;
        if (!record || !buffer || !EntryOf(rec::U32(record, rec::kId), e) || !RetailBody(self))
            return g_composeHelm(self, edx, raceRec, record, buffer, size);
        Model model;
        char modelPath[bind::kNameSize], texturePath[bind::kNameSize];
        if (!ModelFiles(e, 0, WearerOf(Component{self}), -1, model, modelPath, texturePath, "the helm") || std::strlen(modelPath) >= size)
            return g_composeHelm(self, edx, raceRec, record, buffer, size);
        std::memcpy(buffer, modelPath, std::strlen(modelPath) + 1);
        return 1;
    }

    // CCharacterComponent::AddHelm, Wow.exe 0x004EF0D0 (thiscall: item visual).
    void __fastcall CCharacterComponent_AddHelm(uint8_t* self, void* edx, int32_t visual)
    {
        const Component c{self};
        Entry e;
        uint8_t row[rec::kSize];
        if (!EntryOf(c.Item(0), e) || !RetailBody(self) || !ItemDisplayInfo_GetRecord(kItemDisplayInfoDb, nullptr, static_cast<int32_t>(c.Item(0)), row))
            return g_addHelm(self, edx, visual);
        Model model;
        char modelPath[bind::kNameSize], texturePath[bind::kNameSize];
        if (!ModelFiles(e, 0, WearerOf(c), -1, model, modelPath, texturePath, "the helm"))
            return g_addHelm(self, edx, visual);
        // As the client's AddHelm: its model at the helm's link (11) with its texture; the hidden groups are
        // HelmetGeosetData's, in GeosRenderPrep (HideUnderRetailHelm), not HelmetGeosetVisData's.
        stock::AddLink(c.Model(), 11, modelPath, texturePath, visual, row);
        BindExtraTextures(c.Model(), 11, model, e.item);
        std::string geosets = "all of its file";
        std::vector<collections::GroupChoice> groups;
        if (CM2Model* helm = Attached(c.Model(), 11); helm && g_config.helmGeosets && collections::AttachedGeosets(0, e.display, groups))
        {
            // Each group the display names: its geosets hidden, the display's shown (SetGeometryVisible keeps the
            // calls for a model not loaded yet); geoset 0 and the other groups as the file has them.
            geosets = "groups";
            for (const collections::GroupChoice& g : groups)
            {
                stock::SetGeometryVisible(helm, nullptr, g.group * 100u, g.group * 100u + 99u, 0);
                if (g.shown)
                    stock::SetGeometryVisible(helm, nullptr, g.shown, g.shown, 1);
                geosets += " " + std::to_string(g.group) + "xx: " + (g.shown ? std::to_string(g.shown) : std::string("none"));
            }
            geosets += " (AttachmentGeosetGroup, RetailHelmGeosets; the collection rule on the attachment, not confirmed against retail)";
        }
        Tell(false, "helm", e.item, "item " + std::to_string(e.item) + ": retail helm " + modelPath + ", ItemDisplayInfo " +
                                        std::to_string(e.display.id) + ", geosets shown: " + geosets);
    }

    // CCharacterComponent::BuildShoulderItemPaths, Wow.exe 0x004EF4B0 (thiscall: record out, its pointer out, left and
    // right model paths, left and right texture paths or null).
    int32_t __fastcall CCharacterComponent_BuildShoulderItemPaths(uint8_t* self, void* edx, uint8_t* record, const uint8_t** displayRec,
                                                                  char* leftModel, char* rightModel, char* leftTexture, char* rightTexture)
    {
        const Component c{self};
        Entry e;
        if (!EntryOf(c.Item(1), e) || !RetailBody(self) || !record || !displayRec || !leftModel || !rightModel)
            return g_shoulderPaths(self, edx, record, displayRec, leftModel, rightModel, leftTexture, rightTexture);
        // Each side its model slot and that slot's position: slot 0 the left shoulder (position 0, link 6), slot 1 the
        // right one (position 1, link 5), as the client's modelName[0] and [1] (12.1.7: every shoulder
        // resource's files have a PositionIndex 0 or 1; 448 displays name slot 0 alone and 281 slot 1 alone, as the
        // 3.3.5 rows of the same items do, e.g. item 7718, display 15809: modelName[1] only).
        const Wearer w = WearerOf(c);
        Model left, right;
        char lm[bind::kNameSize], lt[bind::kNameSize], rm[bind::kNameSize], rt[bind::kNameSize];
        const bool haveLeft = ModelFiles(e, 0, w, 0, left, lm, lt, "the left shoulder");
        const bool haveRight = ModelFiles(e, 1, w, 1, right, rm, rt, "the right shoulder");
        if ((!haveLeft && e.display.modelRes[0]) || (!haveRight && e.display.modelRes[1]) ||
            !ItemDisplayInfo_GetRecord(kItemDisplayInfoDb, nullptr, static_cast<int32_t>(c.Item(1)), record))
            return g_shoulderPaths(self, edx, record, displayRec, leftModel, rightModel, leftTexture, rightTexture);
        // The client's paths are MAX_PATH buffers (AddShoulders: char[260] each; s_path, s_path2).
        *displayRec = record;
        std::strcpy(leftModel, haveLeft ? lm : "");
        std::strcpy(rightModel, haveRight ? rm : "");
        if (leftTexture)
            std::strcpy(leftTexture, haveLeft ? lt : "");
        if (rightTexture)
            std::strcpy(rightTexture, haveRight ? rt : "");
        return 1;
    }

    // CCharacterComponent::AddShoulders, Wow.exe 0x004EF840 (thiscall: item visual): the client's (its paths ours),
    // then the models' other textures.
    void __fastcall CCharacterComponent_AddShoulders(uint8_t* self, void* edx, int32_t visual)
    {
        g_addShoulders(self, edx, visual);
        const Component c{self};
        Entry e;
        if (!EntryOf(c.Item(1), e) || !RetailBody(self))
            return;
        const Wearer w = WearerOf(c);
        Model left, right;
        std::string variants;
        if (AttachedModel(Tables(), e.display, 0, w, 0, left))
        {
            BindExtraTextures(c.Model(), 6, left, e.item);
            variants += ShoulderVariant(c.Model(), 6, left, e, "left");
        }
        if (AttachedModel(Tables(), e.display, 1, w, 1, right))
        {
            BindExtraTextures(c.Model(), 5, right, e.item);
            variants += ShoulderVariant(c.Model(), 5, right, e, "right");
        }
        Tell(false, "shoulders", e.item, "item " + std::to_string(e.item) + ": retail shoulders (ItemDisplayInfo " + std::to_string(e.display.id) + ")" +
                                             variants);
    }

    // CCharacterComponent::AddCape, Wow.exe 0x004F21E0 (thiscall): the cloak's texture on the character's object skin
    // (M2 texture type 2).
    void __fastcall CCharacterComponent_AddCape(uint8_t* self, void* edx)
    {
        const Component c{self};
        Entry e;
        if (!EntryOf(c.Item(10), e) || !RetailBody(self) || !c.Model())
            return g_addCape(self, edx);
        const uint32_t fdid = ModelTexture(Tables(), e.display, 0, 2, WearerOf(c));
        char path[bind::kNameSize];
        CTexture* texture = FileOf(fdid, "blp", path) ? MakeTexture(path) : nullptr;
        if (!texture)
        {
            // A 3D cloak's display (180940, 276163: models [0, n] of ModelType [-1, 4]) names no texture for the body's
            // cloak (its model slot 0 has none): not a missing file.
            const bool cape3d = e.display.modelType[0] == 4 || e.display.modelType[1] == 4;
            if (!fdid && cape3d)
                Tell(false, "cape", e.item, "item " + std::to_string(e.item) + ": a 3D cloak (ModelType 4) whose display names no texture for "
                                                "the body's cloak: its 3.3.5 texture there, its model in ItemCollections");
            else
                Tell(true, "cape", e.item, "item " + std::to_string(e.item) + ": cloak texture " + std::to_string(fdid) +
                                               (fdid ? " not in the client's files" : " (none named)") + ": its 3.3.5 texture");
            return g_addCape(self, edx);
        }
        stock::ReplaceTexture(c.Model(), nullptr, 2, texture);
        stock::HandleClose(reinterpret_cast<HOBJECT__*>(texture));
        if (e.display.modelType[0] == 4 || e.display.modelType[1] == 4)
            Tell(false, "cape3d", e.item, "item " + std::to_string(e.item) + ": a 3D cloak (ModelType 4): its texture here, its model in "
                                                                             "ItemCollections");
    }

    // CCharacterComponent::AddHandItem, Wow.exe 0x004EACD0 (cdecl, static: model, record, inventory slot, sheathe type,
    // sheathed, shield, main hand, item visual; returns the link).
    int32_t __cdecl CCharacterComponent_AddHandItem(CM2Model* model, const uint8_t* record, uint32_t invSlot, uint32_t sheathe,
                                                    uint32_t sheathed, uint32_t shield, uint32_t mainHand, int32_t visual)
    {
        if (!g_config.on || !model || !record || invSlot > 19)
            return g_addHandItem(model, record, invSlot, sheathe, sheathed, shield, mainHand, visual);
        uint32_t id = rec::U32(record, rec::kId);
        const void* component = ComponentOfModel(model);
        // A display alone: on the glue screens by its items (TagByDisplay); anywhere, a retail display the client has no
        // drawing of (the dressing room's CGDressUpModelFrame::TryOnWithVisual 0x005980D0 gives the item cache's display
        // to AddHandItem at 0x0059874D: a generated item's).
        if (id < kTagBase)
        {
            uint32_t tag = !InWorld() && component && !NpcComponent(component) ? TagByDisplay(id) : 0;
            if (!tag)
                tag = TagOfRetailDisplay(id);
            if (tag)
                id = tag;
        }
        Entry e;
        uint8_t row[rec::kSize];
        if (!EntryOf(id, e) || !ItemDisplayInfo_GetRecord(kItemDisplayInfoDb, nullptr, static_cast<int32_t>(id), row))
            return g_addHandItem(model, record, invSlot, sheathe, sheathed, shield, mainHand, visual);
        // A weapon is no race's: the wearer's race and sex when its model is a component's (ComponentModelFileData has
        // a few), else none.
        Wearer w;
        if (component)
            w = WearerOf(Component{static_cast<uint8_t*>(const_cast<void*>(component))});
        Model weapon;
        char modelPath[bind::kNameSize], texturePath[bind::kNameSize];
        if (!ModelFiles(e, 0, w, -1, weapon, modelPath, texturePath, "the weapon"))
            return g_addHandItem(model, record, invSlot, sheathe, sheathed, shield, mainHand, visual);

        // The client's AddHandItem, its paths the retail files (0x004EACD0).
        const bool isShield = (shield & 0xFF) != 0, isMainHand = (mainHand & 0xFF) != 0;
        uint32_t hand, sheath;
        if (invSlot == 15 || (invSlot == 17 && isMainHand))
            hand = 1, sheath = stock::GetSheatheLink(sheathe, 1);
        else if (invSlot == 16)
            hand = isShield ? 0 : 2, sheath = stock::GetSheatheLink(sheathe, 0);
        else if (invSlot == 17)
            hand = 2, sheath = stock::GetSheatheLink(sheathe, 0);
        else
            return -1;
        stock::RemoveLinkpt(model, hand);
        stock::RemoveLinkpt(model, sheath);
        const uint32_t link = (sheathed & 0xFF) ? sheath : hand;
        if (stock::IsLoaded(model, nullptr, 0, 0) && !stock::HasAttachment(model, nullptr, link))
            return -1;
        stock::AddLink(model, link, modelPath, texturePath, visual ? visual : static_cast<int32_t>(rec::U32(row, rec::kItemVisual)), row);
        BindExtraTextures(model, link, weapon, e.item);
        Tell(false, "weapon", e.item, "item " + std::to_string(e.item) + ": retail weapon " + modelPath);
        return static_cast<int32_t>(link);
    }

    // CCharacterCreation::Dress, Wow.exe 0x004E0FD0 (cdecl): a new character's outfit, the retail one
    // (RetailCreationOutfit: CharacterLoadout Purpose 1, Enum.NewCharGear Preview; 9, Start; provisional).
    void __cdecl CCharacterCreation_Dress()
    {
        const int32_t existing = *reinterpret_cast<const int32_t*>(off::CCharacterCreation::m_existingCharacterIndex);
        uint8_t* character = *reinterpret_cast<uint8_t**>(off::CCharacterCreation::m_character);
        if (!g_config.on || !g_config.outfit || existing >= 0 || !character)
            return g_dress();
        const Component c{character};
        CM2Model* model = c.Model();
        const uint32_t classId = *reinterpret_cast<const uint32_t*>(off::CCharacterCreation::m_selectedClassID);
        const uint32_t purpose = g_gear == WXL_NEW_CHAR_GEAR_START ? 9 : 1;
        const std::vector<uint32_t> outfit = model ? LoadoutItems(purpose, classId, c.Race()) : std::vector<uint32_t>{};
        if (outfit.empty())
        {
            Tell(false, "outfit-none", (uint64_t{purpose} << 16) | (classId << 8) | c.Race(),
                 "creation outfit: no CharacterLoadout of purpose " + std::to_string(purpose) + " for class " + std::to_string(classId) +
                     " and race " + std::to_string(c.Race()) + ": CharStartOutfit");
            return g_dress();
        }
        // As the client undresses a new character (0x004E0FD0): every item slot, then the hands.
        for (int32_t slot = 0; slot < 12; ++slot)
            stock::RemoveItem(character, nullptr, slot);
        stock::RemoveHandItem(model, 15, 0, 0);
        stock::RemoveHandItem(model, 16, 0, 0);
        stock::RemoveHandItem(model, 16, 0, 1);
        stock::RemoveHandItem(model, 17, 0, 0);
        uint32_t worn = 0, skipped = 0, byAppearance = 0;
        bool mainHand = false;
        for (uint32_t item : outfit)
        {
            const uint8_t* row3 = ItemRow(item);
            const uint32_t display3 = row3 ? rec::U32(row3, 0x14) : 0;
            // Its slot: Item.dbc's, else the retail Item row's (item.db2, when deployed), else its appearance's
            // DisplayType (ItemAppearance, which the chain reads anyway).
            uint32_t type = row3 ? rec::U32(row3, 0x18) : RetailInventoryType(item);
            if (!type)
                if (const uint32_t displayType = AppearanceDisplayType(item); displayType != 0xFFFFFFFFu)
                    type = InventoryTypeOfDisplayType(displayType), ++byAppearance;
            const uint32_t tag = Tag(item, display3);
            const uint32_t display = tag ? tag : display3;
            // The client leaves the head out (INVTYPE_HEAD) and, for a hunter, the melee weapons; a hunter's bow goes
            // to its ranged slot (INVTYPE_RANGED 15, RANGEDRIGHT 26).
            if (!display || type == 1 || type == 0 || type == 18 /* bag */)
            {
                ++skipped;
                continue;
            }
            if (classId == 3 && (type == 13 || type == 17 || type == 21 || type == 22))
                continue;
            if (type == 15 || type == 26)
            {
                uint8_t row[rec::kSize];
                if (classId == 3 && ItemDisplayInfo_GetRecord(kItemDisplayInfoDb, nullptr, static_cast<int32_t>(display), row))
                    CCharacterComponent_AddHandItem(model, row, 17, 0, 0, 0, type == 26, 0), ++worn;
                continue;
            }
            // A second one-hand weapon (the rogue's two daggers: the loadout names 124365 twice) goes to the off hand:
            // the client's AddItemByType puts every INVTYPE_WEAPON in the main hand. Not confirmed: whether retail shows
            // it there.
            const bool oneHand = type == 13 || type == 21;
            if (oneHand && mainHand)
                type = 22;
            mainHand = mainHand || oneHand || type == 17;
            stock::AddItemByType(character, nullptr, type, static_cast<int32_t>(display));
            ++worn;
        }
        Tell(false, "outfit", (uint64_t{purpose} << 16) | (classId << 8) | c.Race() | (uint64_t{c.Sex()} << 24),
             "creation outfit: CharacterLoadout purpose " + std::to_string(purpose) + " for class " + std::to_string(classId) + ", race " +
                 std::to_string(c.Race()) + " sex " + std::to_string(c.Sex()) + ": " + std::to_string(outfit.size()) + " items, " +
                 std::to_string(worn) + " worn (" + std::to_string(byAppearance) + " slotted by ItemAppearance.DisplayType), " +
                 std::to_string(skipped) + " left out (RetailCreationOutfit)" + (worn ? "" : ": none worn, CharStartOutfit"));
        // Nothing of it could be worn: the client's own outfit rather than none.
        if (!worn)
            g_dress();
    }

    namespace
    {
        // wxl.creation-outfit: the new character's outfit as retail's screen asks it.
        int __cdecl SetPreviewGearType(uint32_t gear)
        {
            if (gear != WXL_NEW_CHAR_GEAR_START && gear != WXL_NEW_CHAR_GEAR_PREVIEW)
            {
                Tell(true, "gear-unknown", gear, "creation outfit: Enum.NewCharGear " + std::to_string(gear) + " unknown: kept");
                return 0;
            }
            if (!g_installed || !g_config.outfit || !g_dress.Original())
            {
                Tell(false, "gear-off", gear, std::string("creation outfit: ") + (gear == WXL_NEW_CHAR_GEAR_START ? "Start" : "Preview") +
                                                  " asked; the retail outfit is off (RetailCreationOutfit 0, or RetailItems off): CharStartOutfit");
                return 0;
            }
            const bool changed = gear != g_gear;
            g_gear = gear;
            wxl::Log::Info("items: creation outfit: {} asked (CharacterLoadout Purpose {}){}", gear == WXL_NEW_CHAR_GEAR_START ? "Start" : "Preview",
                           gear == WXL_NEW_CHAR_GEAR_START ? 9 : 1, changed ? ", the character dressed again" : "");
            // Dressed again through the client's own function (0x004E0FD0, ours first in its chain), so every extension
            // that follows it does as for any dressing; only for a new character on screen (as the hook dresses it).
            const int32_t existing = *reinterpret_cast<const int32_t*>(off::CCharacterCreation::m_existingCharacterIndex);
            if (changed && existing < 0 && *reinterpret_cast<uint8_t**>(off::CCharacterCreation::m_character))
                reinterpret_cast<void(__cdecl*)()>(off::CCharacterCreation::Dress)();
            return 1;
        }

        uint32_t __cdecl GetPreviewGearType() { return g_gear; }

        const WXL_CreationOutfitApi g_outfitApi = {sizeof(WXL_CreationOutfitApi), WXL_CREATION_OUTFIT_API_VERSION, &SetPreviewGearType,
                                                   &GetPreviewGearType};
    }

    bool IsTag(uint32_t displayId) { return displayId >= kTagBase; }

    bool RetailDisplay(uint32_t displayId, Display& out)
    {
        Entry e;
        if (!EntryOf(displayId, e))
            return false;
        out = e.display;
        return true;
    }

    uint32_t ItemOfTag(uint32_t displayId)
    {
        Entry e;
        return EntryOf(displayId, e) ? e.item : 0;
    }

    void ShowRetailGeosets(CM2Model* model, const uint32_t (&worn)[12], uint32_t race, uint32_t sex)
    {
        if (!g_installed || !model)
            return;
        // Each group in turn; a geoset the model lacks leaves its group as the look set it (ShowItemGeoset; not confirmed
        // against retail).
        for (uint32_t slot = 0; slot < 12; ++slot)
        {
            Entry e;
            if (!EntryOf(worn[slot], e))
                continue;
            for (const Geoset& g : RetailGeosets(slot, e.display))
                character::ShowItemGeoset(model, g.group * 100 + 1, g.group * 100 + 99, g.group * 100 + g.value);
        }
        HideUnderRetailHelm(model, worn[0], race, sex);
    }

    bool HideUnderRetailHelm(CM2Model* model, uint32_t head, uint32_t race, uint32_t sex)
    {
        Entry e;
        if (!g_installed || !model || !EntryOf(head, e))
            return false;
        const uint32_t vis = e.display.helmVis[sex & 1];
        std::vector<uint32_t> groups;
        if (vis)
            Tables().HelmetHides(vis, race, groups);
        const auto show = reinterpret_cast<void(__fastcall*)(CM2Model*, void*, uint32_t, uint32_t, int32_t)>(off::CM2Model::SetGeometryVisible);
        for (uint32_t group : groups)
            show(model, nullptr, group ? group * 100 + 1 : 1, group * 100 + 99, 0);
        return true;
    }

    void Configure(const Config& config)
    {
        g_config = config;
        g_gear = config.outfit == 2 ? WXL_NEW_CHAR_GEAR_START : WXL_NEW_CHAR_GEAR_PREVIEW;
    }
    bool On() { return g_installed && g_config.on; }
    bool WristGeosets() { return g_config.wristGeosets; }
    bool EmptiedSlots() { return g_config.emptiedSlots; }
    bool Tracing() { return g_config.trace; }
    bool CollectionTextures() { return g_config.collectionTextures; }
    bool CapesOwnSkeleton() { return g_config.capesOwnSkeleton; }
    uint32_t CapesAnimations() { return g_config.capesAnimations; }
    bool AttachedParticleColor() { return g_config.attachedParticleColor; }

    uint32_t ParticleColorOfTag(uint32_t displayId)
    {
        if (!g_installed || displayId < kTagBase)
            return 0;
        uint8_t row[rec::kSize];
        // The row the client reads for the tag (our GetRecord), its +0x60 the one AddLink hands ReplaceParticleColor.
        if (!ItemDisplayInfo_GetRecord(kItemDisplayInfoDb, nullptr, static_cast<int32_t>(displayId), row))
            return 0;
        return rec::U32(row, retail_display::kParticleColor);
    }

    bool LayParticleColor(CM2Model* model, uint32_t particleColor)
    {
        if (!model || !InClientTable(off::g_particleColorDB, particleColor))
            return false;
        // ParticleColorRec (ReplaceParticleColor 0x004EAA44: `lea esi, [eax+10h]`,
        // then [esi-0Ch], [esi], [esi+0Ch], esi += 4): id, start[3] +0x04, mid[3] +0x10, end[3] +0x1C.
        const auto* p = reinterpret_cast<const uint8_t*>(off::g_particleColorDB);
        const int32_t minId = *reinterpret_cast<const int32_t*>(p + 0x10);
        const auto* const* byId = *reinterpret_cast<const uint8_t* const* const*>(p + 0x20);
        const uint8_t* row = byId[static_cast<int32_t>(particleColor) - minId];
        const auto replace = reinterpret_cast<void(__fastcall*)(CM2Model*, void*, uint32_t, CImVector, CImVector, CImVector)>(off::CM2Model::ReplaceParticleColor);
        for (uint32_t i = 0; i < 3; ++i)
            replace(model, nullptr, 11 + i, *reinterpret_cast<const CImVector*>(row + 0x04 + 4 * i), *reinterpret_cast<const CImVector*>(row + 0x10 + 4 * i),
                    *reinterpret_cast<const CImVector*>(row + 0x1C + 4 * i));
        return true;
    }

    bool Install()
    {
        if (!g_config.on)
            return false;
        namespace o = off::CCharacterComponent;
        const bool in =
            g_getRecord.Attach("WowClientDB_RLE<ItemDisplayInfoRec>::GetRecord", stock::kGetRecord, &ItemDisplayInfo_GetRecord) &&
            g_loadTexture.Attach("CCharacterComponent::LoadItemComponentTexture", o::LoadItemComponentTexture, &CCharacterComponent_LoadItemComponentTexture) &&
            g_composeHelm.Attach("CCharacterComponent::ComposeHelmModelFilePath", o::ComposeHelmModelFilePath, &CCharacterComponent_ComposeHelmModelFilePath) &&
            g_addHelm.Attach("CCharacterComponent::AddHelm", o::AddHelm, &CCharacterComponent_AddHelm) &&
            g_shoulderPaths.Attach("CCharacterComponent::BuildShoulderItemPaths", o::BuildShoulderItemPaths, &CCharacterComponent_BuildShoulderItemPaths) &&
            g_addShoulders.Attach("CCharacterComponent::AddShoulders", o::AddShoulders, &CCharacterComponent_AddShoulders) &&
            g_addCape.Attach("CCharacterComponent::AddCape", o::AddCape, &CCharacterComponent_AddCape) &&
            g_addHandItem.Attach("CCharacterComponent::AddHandItem", o::AddHandItem, &CCharacterComponent_AddHandItem) &&
            g_addItem.Attach("CCharacterComponent::AddItem", o::AddItem, &CCharacterComponent_AddItem) &&
            g_addItemById.Attach("CCharacterComponent::AddItem(display id)", 0x004F2830, &CCharacterComponent_AddItemById) &&
            g_getDisplayId.Attach("VisibleItem_C::GetDisplayID", off::VisibleItem_C::GetDisplayID, &VisibleItem_C_GetDisplayID) &&
            (!g_config.trace || g_itemsLoaded.Attach("CCharacterComponent::ItemsLoaded", o::ItemsLoaded, &CCharacterComponent_ItemsLoaded));
        if (!in)
        {
            wxl::Log::Warn("items: not all hooks in: worn items keep their 3.3.5 appearance (RetailItems)");
            return false;
        }
        if (g_config.npcWeapons &&
            !g_virtualItemRec.Attach("CGUnit_C::GetVirtualItemDisplayRec", off::CGUnit_C::GetVirtualItemDisplayRec, &CGUnit_C_GetVirtualItemDisplayRec))
            wxl::Log::Warn("items: CGUnit_C::GetVirtualItemDisplayRec not hooked: NPCs' weapons keep their 3.3.5 display (RetailItemsNpcWeapons)");
        if (g_config.outfit && !g_dress.Attach("CCharacterCreation::Dress", off::CCharacterCreation::Dress, &CCharacterCreation_Dress))
            wxl::Log::Warn("items: CCharacterCreation::Dress not hooked: a new character wears CharStartOutfit (RetailCreationOutfit)");
        g_installed = true;
        if (buckles::Install())
            collections::Install();
        const bool published = wxl::Publish<WXL_CreationOutfitApi>(&g_outfitApi);
        wxl::Log::Info("items: wxl.creation-outfit version {} {} (C_CharacterCreation.SetSelectedPreviewGearType)", WXL_CREATION_OUTFIT_API_VERSION,
                       published ? "published" : "not published");
        wxl::Log::Info("items: worn items drawn with their retail appearance where their ItemID has one (RetailItems){}; the creation "
                       "screen's outfit: {}",
                       std::string(g_config.byDisplay ? ", the glue screens' displays by their items (RetailItemsByDisplay)" : "") +
                           (g_config.iconOnlyRows ? ", a display whose row draws nothing and no item names by the retail row of its id "
                                                    "(RetailItemsIconOnlyRows)"
                                                  : "") +
                           (g_config.handRows ? ", a weapon's display of no row the selection and creation screens and the DressUpModels read "
                                                "before AddHandItem by its tag's row (RetailItemsHandRows)"
                                              : ""),
                       g_config.outfit == 0 ? "CharStartOutfit" : g_config.outfit == 2 ? "CharacterLoadout Start (9)" : "CharacterLoadout Preview (1)");
        return true;
    }
}
