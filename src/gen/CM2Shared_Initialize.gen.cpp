// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Shared::Initialize. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#include "gen/Types.gen.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/CGxDevice.hpp"
#include "wxl/offsets/CGxTexFlags.hpp"
#include "wxl/offsets/CM2Shared.hpp"
#include "wxl/offsets/free/G.hpp"
#include "wxl/offsets/free/S.hpp"
#include "wxl/offsets/free/T.hpp"

namespace wxl_modern_m2::gen
{
    namespace
    {
        namespace stock
        {
            inline auto& s_skinProfileBoneCounts = *reinterpret_cast<const uint32_t(*)[4]>(::wxl::offsets::s_skinProfileBoneCounts);
            inline const auto CGxDevice_Caps = reinterpret_cast<CGxCaps &(__fastcall*)(CGxDevice*, void*)>(::wxl::offsets::BSN::BSNEncodedObject_Battlenet_Presence_FieldVal_Protocol::GetEncoder);
            inline const auto CM2Shared_LoadSkinProfile = reinterpret_cast<int32_t(__fastcall*)(CM2Shared*, void*, uint32_t)>(::wxl::offsets::CM2Shared::LoadSkinProfile);
            inline const auto SMemAlloc = reinterpret_cast<void *(__stdcall*)(size_t, const char *, int32_t, uint32_t)>(::wxl::offsets::SMemAlloc);
            inline const auto CGxTexFlags_ctor = reinterpret_cast<void(__fastcall*)(CGxTexFlags*, void*, EGxTexFilter, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t)>(::wxl::offsets::CGxTexFlags::ctor);
            inline const auto TextureCreate = reinterpret_cast<CTexture *(__cdecl*)(const char *, CGxTexFlags, CStatus *, uint32_t)>(::wxl::offsets::TextureCreate_4B9760);
            inline const auto GetGlobalStatusObj = reinterpret_cast<CStatus &(__cdecl*)()>(::wxl::offsets::GetGlobalStatusObj);
            inline const auto TextureCreateSolid = reinterpret_cast<CTexture *(__cdecl*)(const CImVector &)>(::wxl::offsets::TextureCreateSolid);
            inline auto& g_theGxDevicePtr = *reinterpret_cast<CGxDevice **>(::wxl::offsets::g_theGxDevicePtr);
        }
    }

    // CM2Shared::GetSkinProfileIndex, inlined in Wow.exe: a function of its own here.
    static uint32_t __cdecl CM2Shared_GetSkinProfileIndex(CM2Shared* self, uint32_t maxBones)
    {
        for (uint32_t i = 0; i < self->m_data->m_numSkinProfiles; i++) {
            if (stock::s_skinProfileBoneCounts[4 - self->m_data->m_numSkinProfiles + i] <= maxBones) {
                return i;
            }
        }

        return 0xFFFFFFFF;
    }

    // M2Array<char>::Data, inlined in Wow.exe: a function of its own here.
    static char * __cdecl M2Array_char_Data(M2Array_char* self)
    {
        using T [[maybe_unused]] = char;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2Material>::Data, inlined in Wow.exe: a function of its own here.
    static M2Material * __cdecl M2Array_M2Material_Data(M2Array_M2Material* self)
    {
        using T [[maybe_unused]] = M2Material;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2Material>::operator[], inlined in Wow.exe: a function of its own here.
    static M2Material & __cdecl M2Array_M2Material_operator(M2Array_M2Material* self, uint32_t index)
    {
        using T [[maybe_unused]] = M2Material;
        return M2Array_M2Material_Data(const_cast<M2Array_M2Material*>(self))[index];
    }

    // M2Array<M2Texture>::Data, inlined in Wow.exe: a function of its own here.
    static M2Texture * __cdecl M2Array_M2Texture_Data(M2Array_M2Texture* self)
    {
        using T [[maybe_unused]] = M2Texture;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2Texture>::operator[], inlined in Wow.exe: a function of its own here.
    static M2Texture & __cdecl M2Array_M2Texture_operator(M2Array_M2Texture* self, uint32_t index)
    {
        using T [[maybe_unused]] = M2Texture;
        return M2Array_M2Texture_Data(const_cast<M2Array_M2Texture*>(self))[index];
    }

    // M2Array<M2CompBone>::Data, inlined in Wow.exe: a function of its own here.
    static M2CompBone * __cdecl M2Array_M2CompBone_Data(M2Array_M2CompBone* self)
    {
        using T [[maybe_unused]] = M2CompBone;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<M2CompBone>::operator[], inlined in Wow.exe: a function of its own here.
    static M2CompBone & __cdecl M2Array_M2CompBone_operator(M2Array_M2CompBone* self, uint32_t index)
    {
        using T [[maybe_unused]] = M2CompBone;
        return M2Array_M2CompBone_Data(const_cast<M2Array_M2CompBone*>(self))[index];
    }

    // CM2Shared::Initialize, Wow.exe 0x0083CC80 (thiscall).
    int32_t __fastcall CM2Shared_Initialize(CM2Shared* self, void* /* edx */)
    {
        uint32_t maxBones = 256;

        if (self->m_cache->m_flags & 8) {
            uint32_t constants = stock::CGxDevice_Caps(stock::g_theGxDevicePtr, nullptr).m_shaderConstants[0];
            uint32_t bones = (constants > 0xC0 ? constants - 64 : constants - 32) / 3;

            if (bones < maxBones) {
                maxBones = bones;
            }
        }

        self->m_skinData = nullptr;

        uint32_t profile = CM2Shared_GetSkinProfileIndex(self, maxBones);

        if (profile == 0xFFFFFFFF) {
            (void)0;
            return 0;
        }

        if (!stock::CM2Shared_LoadSkinProfile(self, nullptr, profile)) {
            (void)0;
            return 0;
        }

        self->m_textures = static_cast<CTexture**>(stock::SMemAlloc(sizeof(CTexture*) * self->m_data->m_textures.m_count, ".\\M2Shared.cpp", 0, 8));

        if (!self->m_textures) {
            (void)0;
            return 0;
        }

        for (uint32_t i = 0; i < self->m_data->m_materials.m_count; i++) {
            M2Material* material = &M2Array_M2Material_operator(&(self->m_data->m_materials), i);

            if (material->m_blendMode >= 5) {
                material->m_flags |= 1;
            }
        }

        for (uint32_t i = 0; i < self->m_data->m_textures.m_count; i++) {
            M2Texture* texture = &M2Array_M2Texture_operator(&(self->m_data->m_textures), i);

            if (texture->m_filename.m_count > 1) {
                CGxTexFlags texFlags = [&] { CGxTexFlags wxl_t; stock::CGxTexFlags_ctor(&wxl_t, nullptr, GxTex_Linear, 0, 0, 0, 0, 0, 1, 0, 0, 0); return wxl_t; }();
                texFlags.m_filter = GxTex_LinearMipLinear;
                texFlags.m_wrapU = 1;
                texFlags.m_wrapV = 1;

                uint32_t flags = (self->m_flags & 4) ? 2 : 0;

                if (self->m_flags & 0x40) {
                    flags |= 0x30;
                }

                self->m_textures[i] = stock::TextureCreate(M2Array_char_Data(&(texture->m_filename)), texFlags, &stock::GetGlobalStatusObj(), flags);
            } else {
                static const uint32_t white = 0xFFFFFFFF;
                self->m_textures[i] = stock::TextureCreateSolid(*reinterpret_cast<const CImVector*>(&white));
            }
        }

        for (uint32_t i = 0; i < self->m_data->m_bones.m_count; i++) {
            if (M2Array_M2CompBone_operator(&(self->m_data->m_bones), i).m_flags & 0x2F8) {
                self->m_billboardBoneCount++;
            }
        }

        return 1;
    }
}
