// SPDX-License-Identifier: GPL-3.0-or-later
// What the pieces of RetailItems (RetailItems*.cpp) share: the client's functions, the records and the tags' entries, the
// settings and the hooks, and what resolves a display to a tag.

#pragma once

#include "api/CreationOutfitApi.h"
#include "bind/FileNames.hpp"
#include "character/items/ItemAppearance.hpp"
#include "character/items/RetailDisplayRule.hpp"
#include "character/items/RetailItems.hpp"
#include "client/Types.hpp"
#include "wxl/Hook.hpp"
#include "wxl/game/World.hpp"
#include "wxl/offsets/CCharacterComponent.hpp"
#include "wxl/offsets/CGxTexFlags.hpp"
#include "wxl/offsets/CM2Model.hpp"
#include "wxl/offsets/ItemDisplayInfoRec.hpp"
#include "wxl/offsets/SFile.hpp"
#include "wxl/offsets/WowClientDB_RLE.hpp"
#include "wxl/offsets/free/G.hpp"
#include "wxl/offsets/free/H.hpp"
#include "wxl/offsets/free/S.hpp"
#include "wxl/offsets/free/T.hpp"

#include <cstddef>
#include <cstdint>
#include <string>

namespace wxl_modern_m2::character::items
{
    namespace detail
    {
        using namespace wxl_modern_m2::client;

        namespace off = ::wxl::offsets;

        // The client's functions (Wow.exe 3.3.5a; the calling
        // conventions read from the code: GetRecord `mov edx, [ecx + 10h]` and two stack arguments, SFile::FileExists
        // called with no stack cleanup after it in LoadItemComponentTexture 0x004E6FE5, TextureCacheCreateTexture with
        // `add esp, 4` there).
        namespace stock
        {
            /// WowClientDB_RLE<ItemDisplayInfoRec>::GetRecord (0x004CFD90, thiscall): the 100-byte record copied.
            inline constexpr uintptr_t kGetRecord = off::WowClientDB_RLE_ItemDisplayInfoRec::GetRecord;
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
            inline const auto RemoveHandItem = reinterpret_cast<void(__cdecl*)(CM2Model*, uint32_t, uint32_t, uint32_t)>(off::CCharacterComponent::RemoveHandItem);
            inline const auto AddItemByType = reinterpret_cast<void(__fastcall*)(uint8_t*, void*, uint32_t, int32_t)>(off::CCharacterComponent::AddItemByType);
        }

        /// The tables the client reads (off::WowClientDB_T::fields, off::WowClientDB_ItemRec::fields).
        inline void* const kItemDisplayInfoDb = reinterpret_cast<void*>(off::g_itemDisplayInfoDB);
        inline const uint8_t* const kItemDb = reinterpret_cast<const uint8_t*>(off::g_itemDB);

        /// ItemDisplayInfoRec (3.3.5): its fields by the SDK's names (off::ItemDisplayInfoRec::fields), the row id at +0x00
        /// (kId) the SDK does not name.
        namespace rec
        {
            using namespace ::wxl::offsets::ItemDisplayInfoRec::fields;
            inline constexpr size_t kId = 0x00;
            inline uint32_t& U32(uint8_t* r, size_t at) { return *reinterpret_cast<uint32_t*>(r + at); }
            inline uint32_t U32(const uint8_t* r, size_t at) { return *reinterpret_cast<const uint32_t*>(r + at); }
            inline const char*& Str(uint8_t* r, size_t at) { return *reinterpret_cast<const char**>(r + at); }
            inline const char* Str(const uint8_t* r, size_t at) { return *reinterpret_cast<const char* const*>(r + at); }
        }

        /// The component's fields (CCharacterComponent: preferences +0x18 race, +0x1C sex, +0x20 class; model +0x38;
        /// m_itemDisplayID[12] +0x428).
        struct Component
        {
            uint8_t* p;
            uint32_t Race() const { return *reinterpret_cast<const uint32_t*>(p + off::CCharacterComponent::fields::m_data_m_preferences_m_raceID); }
            uint32_t Sex() const { return *reinterpret_cast<const uint32_t*>(p + off::CCharacterComponent::fields::m_data_m_preferences_m_sexID); }
            uint32_t Class() const { return *reinterpret_cast<const uint32_t*>(p + 0x20); }
            CM2Model* Model() const { return *reinterpret_cast<CM2Model**>(p + off::CCharacterComponent::fields::m_data_m_model); }
            uint32_t Item(uint32_t slot) const { return reinterpret_cast<const uint32_t*>(p + off::CCharacterComponent::fields::m_itemDisplayID)[slot]; }
        };

        /// The tags: display ids of their own, past every real one (the deployment's largest 3.3.5 display is far
        /// below; chosen as a bound, any value under 2^31 the client keeps as a positive int32_t).
        inline constexpr uint32_t kTagBase = 0x40000000u;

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

        /// The settings, from Configure.
        extern Config g_config;
        /// Whether Install laid the hooks.
        extern bool g_installed;
        /// The creation outfit asked last (Enum.NewCharGear; wxl.creation-outfit), from RetailCreationOutfit until asked.
        extern uint32_t g_gear;
        /// The wxl.creation-outfit service table (SetPreviewGearType, GetPreviewGearType).
        extern const WXL_CreationOutfitApi g_outfitApi;

        extern wxl::Hook<decltype(&ItemDisplayInfo_GetRecord)> g_getRecord;
        extern wxl::Hook<decltype(&VisibleItem_C_GetDisplayID)> g_getDisplayId;
        extern wxl::Hook<decltype(&CGUnit_C_GetVirtualItemDisplayRec)> g_virtualItemRec;
        extern wxl::Hook<decltype(&CCharacterComponent_AddItem)> g_addItem;
        extern wxl::Hook<decltype(&CCharacterComponent_AddItemById)> g_addItemById;
        extern wxl::Hook<decltype(&CCharacterComponent_LoadItemComponentTexture)> g_loadTexture;
        extern wxl::Hook<decltype(&CCharacterComponent_ComposeHelmModelFilePath)> g_composeHelm;
        extern wxl::Hook<decltype(&CCharacterComponent_AddHelm)> g_addHelm;
        extern wxl::Hook<decltype(&CCharacterComponent_BuildShoulderItemPaths)> g_shoulderPaths;
        extern wxl::Hook<decltype(&CCharacterComponent_AddShoulders)> g_addShoulders;
        extern wxl::Hook<decltype(&CCharacterComponent_AddCape)> g_addCape;
        extern wxl::Hook<decltype(&CCharacterComponent_AddHandItem)> g_addHandItem;
        extern wxl::Hook<decltype(&CCharacterComponent_ItemsLoaded)> g_itemsLoaded;
        extern wxl::Hook<decltype(&CCharacterCreation_Dress)> g_dress;

        /// One line per key and kind, at most 256 of a kind (a kind's lines never silence another's).
        void Tell(bool warn, const char* kind, uint64_t key, const std::string& line);

        /// Whether a table of the client's (WowClientDB) has a row of an id.
        bool InClientTable(uintptr_t db, uint32_t id);

        /// The client's 3.3.5 row of a display (the hook's next link: never a tag).
        bool Row3(int32_t display, uint8_t* out);

        /// The tag of an item worn with a 3.3.5 display (0: none), made the first time.
        uint32_t Tag(uint32_t item, uint32_t display3);

        /// The entry of a tag; false for any other id.
        bool EntryOf(uint32_t tag, Entry& out);

        /// The tag of a display known alone (0 otherwise).
        uint32_t TagOfRetailDisplay(uint32_t display3);

        /// The tag of a 3.3.5 display when all its items of Item.dbc with a retail appearance have the same one (0 otherwise).
        uint32_t TagByDisplay(uint32_t display3);

        /// Whether the client is in the world (the glue screens have no active player).
        inline bool InWorld() { return wxl::game::world::ActivePlayerGuid() != 0; }

        /// A FileDataID's name when the client's files hold it.
        bool FileOf(uint32_t fdid, const char* extension, char (&out)[bind::kNameSize]);

        inline Wearer WearerOf(const Component& c) { return {c.Race(), c.Sex(), c.Class()}; }
    }
}
