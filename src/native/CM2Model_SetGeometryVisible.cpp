// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Model::SetGeometryVisible: a newer skin section's geoset id is its 16 low bits.
//
// The client reads a section's id as 32 bits (M2SkinSection::m_skinSectionId, Wow.exe 0x0082C7C0 compares the dword at
// the section's start); a newer skin holds the id in 16 bits and the section's level above them (the documented skin
// layout adds level << 16 to startTriangle). goblinmale00.skin: 84 sections of 128 at level 1 (their triangles past
// 65,535), whose ids the client never matches: every ear, nose and chin left as loaded.

#include "bind/Newer.hpp"
#include "client/Types.hpp"
#include "native/Natives.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/CM2Model.hpp"
#include "wxl/offsets/free/S.hpp"

namespace wxl_modern_m2::native
{
    using namespace wxl_modern_m2::client;

    namespace
    {
        namespace stock
        {
            inline const auto SMemAlloc = reinterpret_cast<void *(__stdcall*)(size_t, const char *, int32_t, uint32_t)>(::wxl::offsets::SMemAlloc);
            inline const auto CM2Model_UnoptimizeVisibleGeometry = reinterpret_cast<void(__fastcall*)(CM2Model*, void*)>(::wxl::offsets::CM2Model::UnoptimizeVisibleGeometry);
        }

        constexpr uint32_t kSetGeometryVisible = 1; // CM2ModelCall type (MODEL_SET_GEOMETRY_VISIBLE)
    }

    // CM2Model::SetGeometryVisible, Wow.exe 0x0082C7C0 (thiscall).
    void __fastcall CM2Model_SetGeometryVisible(CM2Model* self, void* /* edx */, uint32_t first, uint32_t last, int32_t visible)
    {
        if (!(self->m_fFlags & 1)) {
            // Not loaded: the call kept for CM2Model::InitializeLoaded to make again, as the client does.
            auto* call = static_cast<CM2ModelCall*>(stock::SMemAlloc(sizeof(CM2ModelCall), ".\\M2Model.cpp", 0x97A, 0));

            if (call) {
                call->m_type = kSetGeometryVisible;
                call->m_next = nullptr;
                call->m_time = self->m_scene->m_time;
                call->m_args[0] = first;
                call->m_args[1] = last;
                call->m_args[2] = static_cast<uintptr_t>(visible);
                *self->m_modelCallTail = call;
                self->m_modelCallTail = &call->m_next;
            }

            return;
        }

        const M2SkinProfile* skin = self->m_shared->m_skinData;
        const auto* sections = reinterpret_cast<const M2SkinSection*>(static_cast<uintptr_t>(skin->m_skinSections.m_offset));
        const uint32_t mask = bind::Newer(self->m_shared) ? 0xFFFFu : 0xFFFFFFFFu;
        bool changed = false;

        for (uint32_t i = 0; i < skin->m_skinSections.m_count; i++) {
            const uint32_t id = sections[i].m_skinSectionId & mask;

            if (first <= id && id <= last) {
                uint32_t& shown = self->m_skinSections[i];

                if ((shown == 0) != (visible == 0)) {
                    shown = static_cast<uint32_t>(visible);
                    changed = true;
                }
            }
        }

        if (changed) {
            stock::CM2Model_UnoptimizeVisibleGeometry(self, nullptr);
        }
    }
}
