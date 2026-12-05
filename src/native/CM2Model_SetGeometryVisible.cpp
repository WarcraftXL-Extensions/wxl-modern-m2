// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Model_SetGeometryVisible: shows or hides the skin sections of a model whose geoset id lies between two bounds
// (both included, compared unsigned). A loaded model's matching sections not already in the asked state (shown: any
// non-zero word) take `visible` as it is; when any section changed, CM2Model::UnoptimizeVisibleGeometry is called
// once, after the writes. A model still loading gets the request queued as a deferred call (type 1) that
// CM2Model_InitializeLoaded replays once the model is ready; a failed allocation drops it.
//
// A newer model's section id is its 16 low bits (bind/SkinSplit.cpp puts the section's level above them); a client
// model's is the whole word.

#include "native/Natives.hpp"

#include "bind/Newer.hpp"
#include "client/Types.hpp"

#include "wxl/offsets/CM2Model.hpp"
#include "wxl/offsets/free/S.hpp"

#include <cstdint>

namespace wxl_modern_m2::native
{
    namespace
    {
        using namespace client;
        namespace off = ::wxl::offsets;

        constexpr uint32_t kInitialized = 0x1;         ///< CM2Model::m_fFlags: M2_INITIALIZED
        constexpr uint32_t kCallGeometryVisible = 1;   ///< CM2ModelCall::m_type of this request
        constexpr const char* kAllocName = ".\\M2Model.cpp";
        constexpr int32_t kAllocLine = 0x97A;

        using AllocFn = void*(__stdcall*)(size_t size, const char* fileName, int32_t line, uint32_t flags);
        using UnoptimizeFn = void(__fastcall*)(CM2Model*, void*);

        /// The request queued at the end of a loading model's deferred calls.
        void Defer(CM2Model* self, uint32_t first, uint32_t last, int32_t visible)
        {
            auto* call = static_cast<CM2ModelCall*>(reinterpret_cast<AllocFn>(off::SMemAlloc)(sizeof(CM2ModelCall), kAllocName, kAllocLine, 0));
            if (!call)
                return;
            call->m_type = kCallGeometryVisible;
            call->m_next = nullptr;
            call->m_time = self->m_scene->m_time;
            call->m_args[0] = first;
            call->m_args[1] = last;
            call->m_args[2] = static_cast<uint32_t>(visible);
            *self->m_modelCallTail = call;
            self->m_modelCallTail = &call->m_next;
        }
    }

    void __fastcall CM2Model_SetGeometryVisible(CM2Model* self, void* /*edx*/, uint32_t first, uint32_t last, int32_t visible)
    {
        if (!(self->m_fFlags & kInitialized))
            return Defer(self, first, last, visible);

        const M2SkinProfile& skin = *self->m_shared->m_skinData;
        const auto* sections = reinterpret_cast<const M2SkinSection*>(static_cast<uintptr_t>(skin.m_skinSections.m_offset));
        const uint32_t idMask = bind::Newer(self->m_shared) ? 0xFFFFu : 0xFFFFFFFFu;
        const bool show = visible != 0;
        bool changed = false;
        for (uint32_t i = 0; i < skin.m_skinSections.m_count; ++i)
        {
            const uint32_t id = sections[i].m_skinSectionId & idMask;
            if (id < first || id > last || (self->m_skinSections[i] != 0) == show)
                continue;
            self->m_skinSections[i] = static_cast<uint32_t>(visible);
            changed = true;
        }
        if (changed)
            reinterpret_cast<UnoptimizeFn>(off::CM2Model::UnoptimizeVisibleGeometry)(self, nullptr);
    }
}
