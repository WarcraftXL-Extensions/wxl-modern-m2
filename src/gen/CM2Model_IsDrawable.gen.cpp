// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Model::IsDrawable. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#include "gen/Types.gen.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/CM2Model.hpp"
#include "wxl/offsets/free/A.hpp"
#include "wxl/offsets/free/T.hpp"

namespace wxl_modern_m2::gen
{
    namespace
    {
        namespace stock
        {
            inline const auto AsyncFileReadWait = reinterpret_cast<void(__cdecl*)(CAsyncObject *)>(::wxl::offsets::AsyncFileReadWait_);
            inline const auto CM2Model_InitializeLoaded = reinterpret_cast<int32_t(__fastcall*)(CM2Model*, void*)>(::wxl::offsets::CM2Model::InitializeLoaded);
            inline const auto TextureGetGxTex = reinterpret_cast<CGxTex *(__cdecl*)(CTexture *, int32_t, CStatus *)>(::wxl::offsets::TextureGetGxTex);
            inline const auto CM2Model_IsDrawable = reinterpret_cast<int32_t(__fastcall*)(CM2Model*, void*, int32_t, int32_t)>(::wxl::offsets::CM2Model::IsDrawable);
        }
    }

    // CM2Model::WaitForLoad, inlined in Wow.exe: a function of its own here.
    static void __cdecl CM2Model_WaitForLoad(CM2Model* self, const char * reason)
    {
        if (self->m_shared->m_asyncObject) {
            stock::AsyncFileReadWait(self->m_shared->m_asyncObject);
        }

        if (self->m_shared->m_asyncObject) {
            stock::AsyncFileReadWait(self->m_shared->m_asyncObject);
        }

        if (self->m_flags & 0x20) {
            stock::CM2Model_InitializeLoaded(self, nullptr);
        }
    }

    // CM2Model::IsDrawable, Wow.exe 0x00824FC0 (thiscall).
    int32_t __fastcall CM2Model_IsDrawable(CM2Model* self, void* /* edx */, int32_t wait, int32_t recursive)
    {
        if (!(self->m_fFlags & 1) && wait) {
            CM2Model_WaitForLoad(self, nullptr);
        }

        if (!(self->m_fFlags & 2)) {
            if (!(self->m_fFlags & 1)) {
                return 0;
            }

            for (uint32_t i = 0; i < self->m_shared->m_data->m_textures.m_count; i++) {
                if (self->m_textures[i] && !stock::TextureGetGxTex(self->m_textures[i], wait, nullptr)) {
                    return 0;
                }
            }

            self->m_fFlags |= 2;
        }

        if (recursive && !(self->m_fFlags & 0x200)) {
            for (CM2Model* model = self->m_attachList; model; model = model->m_attachNext) {
                if (!stock::CM2Model_IsDrawable(model, nullptr, wait, 1)) {
                    return 0;
                }
            }

            self->m_fFlags |= 0x200;
        }

        return 1;
    }
}
