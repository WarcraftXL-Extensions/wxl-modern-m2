// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Model_ReplaceTexture: the texture of every slot of one type (M2Texture::m_type; 0 the file's fixed textures) on
// a model. On an initialized model, three passes:
// - each texture of the file of that type has its handle closed (when it has one), then takes its own reference to
//   the new texture (or none); a new texture whose device texture is not ready yet clears M2_DRAWABLE (0x2);
// - every ribbon emitter is handed the type and the texture (it picks its own slots);
// - each particle emitter whose texture is of that type is given the texture;
// then bit 0x10 of the model's flags is cleared. A model still loading gets the request queued as a deferred call (type 0, with its
// own reference to the texture) that CM2Model_InitializeLoaded replays; a failed allocation drops it. No emitter is
// checked, as in the client.
//
// Particle records are read at their model's stride (format::ParticleAt), and a particle's texture is the one the
// particle draws (bind::ParticleTexture): the record's index on the client's models, a newer multi-texture particle's first,
// an index past the model's textures taken as 0.

#include "native/Natives.hpp"

#include "client/Types.hpp"
#include "format/Records.hpp"
#include "bind/Records.hpp"

#include "wxl/offsets/CParticleEmitter2.hpp"
#include "wxl/offsets/CRibbonEmitter.hpp"
#include "wxl/offsets/free/H.hpp"
#include "wxl/offsets/free/S.hpp"
#include "wxl/offsets/free/T.hpp"

#include <cstddef>
#include <cstdint>

namespace wxl_modern_m2::native
{
    namespace
    {
        using namespace client;
        namespace off = ::wxl::offsets;

        constexpr uint32_t kInitialized = 0x1; ///< CM2Model::m_fFlags: M2_INITIALIZED
        constexpr uint32_t kDrawable = 0x2;    ///< CM2Model::m_fFlags: M2_DRAWABLE
        constexpr uint32_t kFlag10 = 0x10;     ///< CM2Model::m_fFlags: cleared by every replacement
        constexpr uint32_t kCallTexture = 0;   ///< CM2ModelCall::m_type of this request
        constexpr const char* kAllocName = ".\\M2Model.cpp";

        using AllocFn = void*(__stdcall*)(size_t size, const char* fileName, int32_t line, uint32_t flags);
        using DuplicateFn = CTexture*(__cdecl*)(CTexture*);
        using CloseFn = void(__cdecl*)(CTexture*);
        using GxTexFn = void*(__cdecl*)(CTexture*, int32_t, CStatus*);
        using RibbonReplaceFn = void(__fastcall*)(CRibbonEmitter*, void*, uint32_t type, CTexture*);
        using SetTextureFn = void(__fastcall*)(CParticleEmitter2*, void*, CTexture*);

        CTexture* Duplicate(CTexture* texture) { return reinterpret_cast<DuplicateFn>(off::HandleDuplicate)(texture); }

        /// The file's texture `index` (counted from the array's address, unchecked: a client record's index is read as it is).
        const M2Texture& TextureAt(const M2Data& data, uint32_t index)
        {
            return *reinterpret_cast<const M2Texture*>(static_cast<uintptr_t>(data.m_textures.m_offset) + sizeof(M2Texture) * index);
        }

        /// The request queued at the end of a loading model's deferred calls.
        void Defer(CM2Model* self, uint32_t type, CTexture* texture)
        {
            auto* call = static_cast<CM2ModelCall*>(reinterpret_cast<AllocFn>(off::SMemAlloc)(sizeof(CM2ModelCall), kAllocName, 0, 0));
            if (!call)
                return;
            call->m_type = kCallTexture;
            call->m_next = nullptr;
            call->m_time = self->m_scene->m_time;
            call->m_args[0] = type;
            call->m_args[1] = texture ? reinterpret_cast<uintptr_t>(Duplicate(texture)) : 0;
            *self->m_modelCallTail = call;
            self->m_modelCallTail = &call->m_next;
        }

        /// The model's own handles of that type: the old one closed, then a reference to the new one (or none).
        void ModelTextures(CM2Model* self, const M2Data& data, uint32_t type, CTexture* texture)
        {
            for (uint32_t i = 0; i < data.m_textures.m_count; ++i)
            {
                if (TextureAt(data, i).m_type != type)
                    continue;
                if (self->m_textures[i])
                    reinterpret_cast<CloseFn>(off::HandleClose)(self->m_textures[i]);
                if (!texture)
                {
                    self->m_textures[i] = nullptr;
                    continue;
                }
                CTexture* own = Duplicate(texture);
                self->m_textures[i] = own;
                if (!reinterpret_cast<GxTexFn>(off::TextureGetGxTex)(own, 0, nullptr))
                    self->m_fFlags &= ~kDrawable;
            }
        }
    }

    void __fastcall CM2Model_ReplaceTexture(CM2Model* self, void* /*edx*/, uint32_t type, CTexture* texture)
    {
        if (!(self->m_fFlags & kInitialized))
            return Defer(self, type, texture);
        CM2Shared* shared = self->m_shared;
        M2Data& data = *shared->m_data;
        ModelTextures(self, data, type, texture);
        const auto ribbonReplace = reinterpret_cast<RibbonReplaceFn>(off::CRibbonEmitter::ReplaceTexture);
        for (uint32_t i = 0; i < data.m_ribbons.m_count; ++i)
            ribbonReplace(self->m_ribbonEmitters[i], nullptr, type, texture);
        const auto setTexture = reinterpret_cast<SetTextureFn>(off::CParticleEmitter2::SetTexture);
        // A newer model without textures has none for its particles to draw: they are left alone.
        const bool none = data.m_textures.m_count == 0 && bind::Newer(shared);
        for (uint32_t i = 0; i < data.m_particles.m_count && !none; ++i)
            if (TextureAt(data, bind::ParticleTexture(shared, format::ParticleAt(&data.m_particles, i))).m_type == type)
                setTexture(self->m_particleEmitters[i], nullptr, texture);
        self->m_fFlags &= ~kFlag10;
    }
}
