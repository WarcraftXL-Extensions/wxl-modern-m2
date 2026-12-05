// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Shared::~CM2Shared: a newer model's buffer freed from where it was allocated.

#include "client/Types.hpp"
#include "physics/Physics.hpp"
#include "bind/Newer.hpp"
#include "bind/ModelExtras.hpp"
#include "bind/Skeleton.hpp"
#include "bind/WideSkins.hpp"
#include "native/Natives.hpp"
#include "native/Skeletons.hpp"
#include "lod/Effects.hpp"
#include "lod/Levels.hpp"
#include "lod/Models.hpp"

namespace wxl_modern_m2::native
{
    using namespace wxl_modern_m2::client;

    namespace
    {
        /// The client's 16-aligned allocator keeps, in the byte before a block, the block's distance to its allocation
        /// (SIMD::AllocA16), and frees a block from there (SIMD::FreeA16). A newer model's MD20 block lies 16 bytes into
        /// the buffer read: the byte before it, the last of the MD21 header (no longer read), takes the block's distance
        /// to the buffer's allocation, so that the client's frees of the block (its own, and its read's when cancelled in
        /// flight) free the buffer.
        void PutBackBase(uint8_t* base, void* block)
        {
            uint8_t* at = static_cast<uint8_t*>(block);
            at[-1] = static_cast<uint8_t>(at - base + base[-1]);
        }
    }

    // CM2Shared::~CM2Shared, Wow.exe 0x0083D5B0 (thiscall): this extension's data of the model, then the client's own.
    void __fastcall CM2Shared_dtor(CM2Shared* self, void* /* edx */)
    {
        // Its distance skins first (their reads cancelled, their buffers given back while its fields still hold the base's);
        // the last shared model with levels gone, the LOD summary.
        if (const bind::ModelSide* lodSide = bind::FindModel(self); lodSide && lodSide->lod) {
            lod::ReleaseShared(self);
            if (!lod::LiveLevels()) {
                lod::Summary();
                lod::ForgetTwins();
            }
        }

        bind::ModelExtras* extras = nullptr;
        bind::Skeleton* skeleton = nullptr;
        uint8_t* newerBase = bind::RemoveModel(self, &extras, &skeleton);
        physics::Forget(self);
        bind::FreeExtras(extras);
        // Its skeleton files: the client's destructor reads none of the bones, sequences and attachments in them.
        bind::FreeSkeleton(skeleton, &FreeA16);
        // The mouse's triangle test no longer moves ranges inside its skin (bind/WideSkins).
        if (self->m_skinData)
            bind::ForgetWideSkin(self->m_skinData);
        if (newerBase && self->m_data)
            PutBackBase(newerBase, self->m_data);

        g_original.sharedDtor(self, nullptr);
    }
}
