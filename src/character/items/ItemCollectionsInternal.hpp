// SPDX-License-Identifier: GPL-3.0-or-later
// What the two pieces of the client's part of a retail item's collection model and 3D cloak share (ItemCollections.cpp,
// ItemCollectionsCloak.cpp): the stock functions they call, the attachment flag, the installed flag and the helpers
// both use.

#pragma once

#include "bind/FileNames.hpp"

#include "character/items/ItemCollections.hpp"

#include "client/Types.hpp"

#include "wxl/offsets/CGxTexFlags.hpp"
#include "wxl/offsets/CM2Model.hpp"
#include "wxl/offsets/CM2Scene.hpp"
#include "wxl/offsets/SFile.hpp"
#include "wxl/offsets/free/G.hpp"
#include "wxl/offsets/free/H.hpp"
#include "wxl/offsets/free/S.hpp"
#include "wxl/offsets/free/T.hpp"

#include <cstdint>
#include <string>

namespace wxl_modern_m2::character::items::collections::detail
{
    using namespace wxl_modern_m2::client;

    namespace off = ::wxl::offsets;

    namespace stock
    {
        inline const auto FileExists = reinterpret_cast<int32_t(__stdcall*)(const char*)>(off::SFile::FileExists);
        inline const auto CreateModel = reinterpret_cast<CM2Model*(__fastcall*)(CM2Scene*, void*, const char*, uint32_t)>(off::CM2Scene::CreateModel);
        /// CM2Model::AttachToParent (0x00831630): parent, attachment id, position, attachToRoot.
        inline const auto AttachToParent = reinterpret_cast<void(__fastcall*)(CM2Model*, void*, CM2Model*, uint32_t, const C3Vector*, int32_t)>(off::CM2Model::AttachToParent);
        inline const auto DetachAllChildrenById = reinterpret_cast<void(__fastcall*)(CM2Model*, void*, uint32_t)>(off::CM2Model::DetachAllChildrenById);
        inline const auto Release = reinterpret_cast<void(__fastcall*)(CM2Model*, void*)>(off::CM2Model::Release);
        inline const auto SetGeometryVisible = reinterpret_cast<void(__fastcall*)(CM2Model*, void*, uint32_t, uint32_t, int32_t)>(off::CM2Model::SetGeometryVisible);
        inline const auto ReplaceTexture = reinterpret_cast<void(__fastcall*)(CM2Model*, void*, uint32_t, CTexture*)>(off::CM2Model::ReplaceTexture);
        inline const auto HandleClose = reinterpret_cast<void(__cdecl*)(HOBJECT__*)>(off::HandleClose);
        inline const auto CGxTexFlags_ctor = reinterpret_cast<void(__fastcall*)(CGxTexFlags*, void*, EGxTexFilter, uint32_t, uint32_t, uint32_t, uint32_t,
                                                                               uint32_t, uint32_t, uint32_t, uint32_t, uint32_t)>(off::CGxTexFlags::ctor);
        inline const auto TextureCreate = reinterpret_cast<CTexture*(__cdecl*)(const char*, CGxTexFlags, CStatus*, uint32_t)>(off::TextureCreate_4B9760);
        inline const auto GetGlobalStatusObj = reinterpret_cast<CStatus&(__cdecl*)()>(off::GetGlobalStatusObj);
        /// CM2Model::DetachFromParent (0x008274F0, thiscall): unlinked, released, freed at its last reference.
        inline const auto DetachFromParent = reinterpret_cast<void(__fastcall*)(CM2Model*, void*)>(off::CM2Model::DetachFromParent);
        /// CM2Model::SetBoneSequence (0x00832AB0): bone id, sequence id, variation, time, speed, blend, primary.
        inline const auto SetBoneSequence = reinterpret_cast<void(__fastcall*)(CM2Model*, void*, uint32_t, uint32_t, uint32_t, uint32_t, float, int32_t, int32_t)>(off::CM2Model::SetBoneSequence);
        inline const auto IsLoaded = reinterpret_cast<uint32_t(__fastcall*)(CM2Model*, void*, int32_t, int32_t)>(off::CM2Model::IsLoaded);
        inline const auto HasAttachment = reinterpret_cast<int32_t(__fastcall*)(CM2Model*, void*, uint32_t)>(off::CM2Model::HasAttachment);
        inline const auto SFile_OpenEx = reinterpret_cast<int32_t(__stdcall*)(SArchive*, const char*, uint32_t, SFileImpl**)>(off::SFile::OpenEx);
        inline const auto SFileReadFile = reinterpret_cast<int32_t(__stdcall*)(SFileImpl*, void*, uint32_t, uint32_t*, void*, uint32_t)>(off::SFileReadFile);
        inline const auto SFileGetFileSize = reinterpret_cast<uint32_t(__stdcall*)(SFileImpl*, uint32_t*)>(off::SFileGetFileSize);
        inline const auto SFileCloseFile = reinterpret_cast<int32_t(__stdcall*)(SFileImpl*)>(off::SFileCloseFile);
    }

    /// CM2Model m_fFlags 0x40000: attached at its parent's root (AttachToParent's attachToRoot).
    inline constexpr uint32_t kAtRoot = 0x40000;

    /// Set by Install: the hooks do their work only once it is on.
    extern bool g_installed;

    /// One line per key and kind, at most 256 of a kind.
    void Tell(bool warn, const char* kind, uint64_t key, const std::string& line);

    bool FileOf(uint32_t fdid, const char* extension, char (&out)[bind::kNameSize]);

    /// A texture as the client makes a model's (CM2Shared::Initialize: linear, mipmapped, wrapped), null when not made.
    CTexture* MakeTexture(const char* path);

    /// A collection's or 3D cloak's runtime textures past its object skin (Choice::runtime: its display's
    /// ItemDisplayInfoModelMatRes types 3, 4, 24...), bound by type as its object skin is (CM2Model::ReplaceTexture
    /// 0x00825260, which a model still loading queues). Unbound, such a texture is the shared model's solid white
    /// (CM2Shared::Initialize, TextureCreateSolid 0xFFFFFFFF). A model kept from a former display (the same
    /// file, loaded) first gets its shared model's own back for the runtime types the new display does not give: 97
    /// of the 594 retail collection and cloak resources have displays that give different ones. What the item's line
    /// says is returned.
    std::string BindRuntimeTextures(CM2Model* child, const Choice& choice, bool kept, const std::string& what, uint64_t key);

    CM2Model* ChildAt(const CM2Model* parent, uint32_t id);

    std::string Stem(const char* name);

    bool DetachLink(CM2Model* model, uint32_t id);

    /// The particle colour its display's row gives, laid on a model of its own (RetailItemsAttachedParticleColor).
    /// The client recolours AddLink's models alone: ReplaceParticleColor (0x004EA9E0) has two callers,
    /// AddLink (0x004EAB2F, the row's +0x60) and ReplaceMonsterSkin; a model of CreateModel and AttachToParent kept
    /// its file's own colours on its emitters 11 to 13 (3D cloak 276163, ParticleColorID 2726: its sparks' middle
    /// key the file's (185, 237, 52), the row's (170, 0, 0)). The text the model's line takes ("" for none).
    std::string LayColor(CM2Model* child, uint32_t tag);

    std::string Who(const Wearer& w);

    /// The cloaks of a character's model taken off, at the back and following its bones.
    bool DetachCapes(CM2Model* parent);

    /// The cloak slot's 3D cloak laid again: the former one detached unless it is the same file at the same place.
    void LayCape(uint8_t* component, CM2Model* model, const Display& display, uint32_t tag, uint32_t item, const Wearer& w, uint64_t key);
}
