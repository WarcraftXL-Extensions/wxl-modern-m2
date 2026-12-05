// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Shared::Initialize: a newer model's textures by FileDataID, the device's bone budget kept.

#include "client/Types.hpp"
#include "bind/FileNames.hpp"
#include "bind/Newer.hpp"
#include "native/Natives.hpp"
#include "render/BlendModes.hpp"

#include <span>
#include <vector>
#include "wxl/offsets/CGxDevice.hpp"
#include "wxl/offsets/free/G.hpp"

namespace wxl_modern_m2::native
{
    using namespace wxl_modern_m2::client;

    namespace
    {
        namespace stock
        {
            inline const auto CGxDevice_Caps = reinterpret_cast<CGxCaps &(__fastcall*)(CGxDevice*, void*)>(::wxl::offsets::BSN::BSNEncodedObject_Battlenet_Presence_FieldVal_Protocol::GetEncoder);
            inline auto& g_theGxDevicePtr = *reinterpret_cast<CGxDevice **>(::wxl::offsets::g_theGxDevicePtr);
        }

        /// The bones a skin may use on the device: with shaders (the cache's flag 8), the device's first count of vertex
        /// constants less those its programs keep, three a bone; at most 256.
        uint32_t DeviceBones(const CM2Shared* self)
        {
            uint32_t maxBones = 256;
            if (self->m_cache->m_flags & 8) {
                const uint32_t constants = stock::CGxDevice_Caps(stock::g_theGxDevicePtr, nullptr).m_shaderConstants[0];
                const uint32_t bones = (constants > 0xC0 ? constants - 64 : constants - 32) / 3;
                if (bones < maxBones)
                    maxBones = bones;
            }
            return maxBones;
        }

        /// A texture's name array lent a name for the client's call, the array it had kept to be put back.
        struct LentName
        {
            M2Array_char* filename;
            M2Array_char kept;
            char name[bind::kNameSize];
        };
    }

    // CM2Shared::Initialize, Wow.exe 0x0083CC80 (thiscall): the client's own, its materials' blend modes bounded and a
    // newer model's textures named before it, the device's bone budget kept for a newer model's skins after it.
    int32_t __fastcall CM2Shared_Initialize(CM2Shared* self, void* /* edx */)
    {
        bind::ModelSide* side = bind::Newer(self);
        M2Data& data = *self->m_data;

        // The device reads a blend mode through a table of sixteen modes (render/BlendModes.hpp): past it is alpha.
        auto* materials = reinterpret_cast<M2Material*>(static_cast<uintptr_t>(data.m_materials.m_offset));
        for (uint32_t i = 0; i < data.m_materials.m_count; i++) {
            if (materials[i].m_blendMode >= blend::kRowEntries)
                materials[i].m_blendMode = blend::kStateAlpha;
        }

        // A newer model names its textures by FileDataID: a texture of no name (the client's draws white) and of an id
        // is lent its name for the call, its array the whole name buffer (the client reads a name of more than one).
        std::vector<LentName> lent;
        if (side) {
            const std::span<const uint8_t> txid = bind::ChunkOf(*side, "TXID");
            auto* textures = reinterpret_cast<M2Texture*>(static_cast<uintptr_t>(data.m_textures.m_offset));
            for (uint32_t i = 0; i < data.m_textures.m_count; i++) {
                const uint32_t id = bind::IdAt(txid, i);
                if (textures[i].m_filename.m_count > 1 || !id)
                    continue;
                LentName& l = lent.emplace_back();
                l.filename = &textures[i].m_filename;
                l.kept = textures[i].m_filename;
                if (!bind::NameOf(id, "blp", l.name))
                    bind::NoteOnce(*side, bind::kNoteNames, self->m_fileName, "a texture FileDataID no pack names takes its fallback name");
            }
            for (LentName& l : lent) {
                l.filename->m_count = bind::kNameSize;
                l.filename->m_offset = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(l.name));
            }
        }

        const int32_t initialized = g_original.initialize(self, nullptr);

        for (const LentName& l : lent)
            *l.filename = l.kept;
        if (side)
            side->bones = static_cast<uint16_t>(DeviceBones(self)); // what its skins are instanced by (their own budget is 0)
        return initialized;
    }
}
