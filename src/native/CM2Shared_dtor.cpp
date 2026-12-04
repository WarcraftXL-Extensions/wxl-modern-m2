// SPDX-License-Identifier: GPL-3.0-or-later
// CM2Shared::~CM2Shared: a newer model's buffer freed from where it was allocated.

// baseline: gen/CM2Shared_dtor.gen.cpp 0xd1b9cc474c5578d6

#include "gen/Types.gen.hpp"
#include "physics/Physics.hpp"
#include "native/Newer.hpp"
#include "bind/ModelExtras.hpp"
#include "bind/Skeleton.hpp"
#include "bind/WideSkins.hpp"
#include "native/Skeletons.hpp"
#include "lod/Effects.hpp"
#include "lod/Levels.hpp"
#include "lod/Models.hpp"

#include <new>
#include <typeinfo>
#include "wxl/offsets/AsyncFile.hpp"
#include "wxl/offsets/CM2Shared.hpp"
#include "wxl/offsets/SIMD.hpp"
#include "wxl/offsets/TSList.hpp"
#include "wxl/offsets/free/A.hpp"
#include "wxl/offsets/free/H.hpp"
#include "wxl/offsets/free/S.hpp"

namespace wxl_modern_m2::native
{
    using namespace wxl_modern_m2::gen;

    namespace
    {
        namespace stock
        {
            inline const auto TSList_CM2SequenceLoad_TSGetLink_CM2SequenceLoad_UnlinkAll = reinterpret_cast<void(__fastcall*)(TSList_CM2SequenceLoad_TSGetLink_CM2SequenceLoad*, void*)>(::wxl::offsets::TSList_CSimpleRegion_TSGetExplicitLink_CSimpleRegion::UnlinkAll);
            inline const auto CM2Shared_CancelAllDeferredSequences = reinterpret_cast<void(__fastcall*)(CM2Shared*, void*)>(::wxl::offsets::CM2Shared::CancelAllDeferredSequences_);
            inline const auto AsyncFile_Cancel = reinterpret_cast<int32_t(__cdecl*)(CAsyncObject *, void*)>(::wxl::offsets::AsyncFile::Cancel);
            inline const auto HandleClose = reinterpret_cast<void(__cdecl*)(HOBJECT__ *)>(::wxl::offsets::HandleClose);
            inline const auto SMemFree = reinterpret_cast<int32_t(__stdcall*)(void *, const char *, int32_t, uint32_t)>(::wxl::offsets::SMemFree);
            inline const auto CM2Shared_DestroyBuffers = reinterpret_cast<void(__fastcall*)(CM2Shared*, void*)>(::wxl::offsets::CM2Shared::DestroyBuffers);
            inline const auto AsyncFileReadDestroyObject = reinterpret_cast<void(__cdecl*)(CAsyncObject *)>(::wxl::offsets::AsyncFileReadDestroyObject);
            inline const auto SIMD_FreeA16 = reinterpret_cast<void(__cdecl*)(void *)>(::wxl::offsets::SIMD::FreeA16);
            inline const auto AsyncFileReadFreeA16 = reinterpret_cast<void*>(::wxl::offsets::AsyncFileReadFreeA16);
        }
    }

    // M2Array<M2Vertex>::Data, inlined in Wow.exe: a function of its own here.
    static M2Vertex * __cdecl M2Array_M2Vertex_Data(M2Array_M2Vertex* self)
    {
        using T [[maybe_unused]] = M2Vertex;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // M2Array<unsigned short>::Data, inlined in Wow.exe: a function of its own here.
    static unsigned short * __cdecl M2Array_unsigned_short_Data(M2Array_unsignedshort* self)
    {
        using T [[maybe_unused]] = unsigned short;
        return reinterpret_cast<T*>(static_cast<uintptr_t>(self->m_offset));
    }

    // TSLink<CM2Shared>::NextLink, inlined in Wow.exe: a function of its own here.
    static TSLink_CM2Shared * __cdecl TSLink_CM2Shared_NextLink(TSLink_CM2Shared* self, ptrdiff_t linkoffset)
    {
        using T [[maybe_unused]] = CM2Shared;
        uintptr_t next = reinterpret_cast<uintptr_t>(self->m_next);

        if ((next & 1) || !next) {
            return reinterpret_cast<TSLink_CM2Shared*>(next & ~static_cast<uintptr_t>(1));
        }

        if (linkoffset < 0) {
            linkoffset = reinterpret_cast<uint8_t*>(self) - reinterpret_cast<uint8_t*>(self->m_prevLink->m_next);
        }

        return reinterpret_cast<TSLink_CM2Shared*>(reinterpret_cast<uint8_t*>(self->m_next) + linkoffset);
    }

    // TSLink<CM2Shared>::Unlink, inlined in Wow.exe: a function of its own here.
    static void __cdecl TSLink_CM2Shared_Unlink(TSLink_CM2Shared* self)
    {
        using T [[maybe_unused]] = CM2Shared;
        if (self->m_prevLink) {
            TSLink_CM2Shared_NextLink(self, -1)->m_prevLink = self->m_prevLink;
            self->m_prevLink->m_next = self->m_next;
            self->m_prevLink = nullptr;
            self->m_next = nullptr;
        }
    }

    // TSLink<CM2Shared>::~TSLink, inlined in Wow.exe: a function of its own here.
    static void __cdecl TSLink_CM2Shared_TSLink(TSLink_CM2Shared* self)
    {
        using T [[maybe_unused]] = CM2Shared;
        TSLink_CM2Shared_Unlink(self);
    }

    // TSLink<CM2SequenceLoad>::NextLink, inlined in Wow.exe: a function of its own here.
    static TSLink_CM2SequenceLoad * __cdecl TSLink_CM2SequenceLoad_NextLink(TSLink_CM2SequenceLoad* self, ptrdiff_t linkoffset)
    {
        using T [[maybe_unused]] = CM2SequenceLoad;
        uintptr_t next = reinterpret_cast<uintptr_t>(self->m_next);

        if ((next & 1) || !next) {
            return reinterpret_cast<TSLink_CM2SequenceLoad*>(next & ~static_cast<uintptr_t>(1));
        }

        if (linkoffset < 0) {
            linkoffset = reinterpret_cast<uint8_t*>(self) - reinterpret_cast<uint8_t*>(self->m_prevLink->m_next);
        }

        return reinterpret_cast<TSLink_CM2SequenceLoad*>(reinterpret_cast<uint8_t*>(self->m_next) + linkoffset);
    }

    // TSLink<CM2SequenceLoad>::Unlink, inlined in Wow.exe: a function of its own here.
    static void __cdecl TSLink_CM2SequenceLoad_Unlink(TSLink_CM2SequenceLoad* self)
    {
        using T [[maybe_unused]] = CM2SequenceLoad;
        if (self->m_prevLink) {
            TSLink_CM2SequenceLoad_NextLink(self, -1)->m_prevLink = self->m_prevLink;
            self->m_prevLink->m_next = self->m_next;
            self->m_prevLink = nullptr;
            self->m_next = nullptr;
        }
    }

    // TSLink<CM2SequenceLoad>::~TSLink, inlined in Wow.exe: a function of its own here.
    static void __cdecl TSLink_CM2SequenceLoad_TSLink(TSLink_CM2SequenceLoad* self)
    {
        using T [[maybe_unused]] = CM2SequenceLoad;
        TSLink_CM2SequenceLoad_Unlink(self);
    }

    // TSList<CM2SequenceLoad, TSGetLink<CM2SequenceLoad>>::~TSList, inlined in Wow.exe: a function of its own here.
    static void __cdecl TSList_CM2SequenceLoad_TSGetLink_TSList(TSList_CM2SequenceLoad_TSGetLink_CM2SequenceLoad* self)
    {
        using T [[maybe_unused]] = CM2SequenceLoad;
        using TGetLink [[maybe_unused]] = TSGetLink_CM2SequenceLoad;
        stock::TSList_CM2SequenceLoad_TSGetLink_CM2SequenceLoad_UnlinkAll((TSList_CM2SequenceLoad_TSGetLink_CM2SequenceLoad*)(self), nullptr);

        TSLink_CM2SequenceLoad_TSLink(&(*self).m_terminator);
    }

    // CM2Shared::~CM2Shared, Wow.exe 0x0083D5B0 (thiscall).
    /// The cleanup of a newer model's read cancelled in flight: its buffer starts 16 bytes before the block.
    static void __cdecl FreeNewerRead(CAsyncObject* object)
    {
        uint8_t* base = static_cast<uint8_t*>(object->m_buffer) - 16;
        stock::AsyncFileReadDestroyObject(object);
        stock::SIMD_FreeA16(base);
    }

    void __fastcall CM2Shared_dtor(CM2Shared* self, void* /* edx */)
    {
        stock::CM2Shared_CancelAllDeferredSequences(self, nullptr);

        // Its distance skins first (their reads cancelled, their buffers given back while its fields still hold the base's);
        // the last shared model with levels gone, the LOD summary.
        if (const bind::ModelSide* lodSide = bind::FindModel(self); lodSide && lodSide->lod) {
            lod::ReleaseShared(self);
            if (!lod::LiveLevels()) {
                lod::Summary();
                lod::ForgetTwins();
            }
        }

        // A newer model's MD20 block lies 16 bytes into its buffer.
        bind::ModelExtras* extras = nullptr;
        bind::Skeleton* skeleton = nullptr;
        uint8_t* newerBase = bind::RemoveModel(self, &extras, &skeleton);
        physics::Forget(self);
        bind::FreeExtras(extras);

        int32_t pending = 0;

        if (self->m_asyncObject) {
            const bool newerRead = newerBase && self->m_asyncObject->m_buffer == self->m_data;
            pending = !stock::AsyncFile_Cancel(self->m_asyncObject, newerRead ? reinterpret_cast<void*>(&FreeNewerRead)
                                                                              : stock::AsyncFileReadFreeA16);
        }

        if (self->m_cache) {
            if (self->m_previous) {
                *self->m_previous = self->m_next;
            }

            if (self->m_next) {
                self->m_next->m_previous = self->m_previous;
            }

            self->m_previous = nullptr;
            self->m_next = nullptr;
            TSLink_CM2Shared_Unlink(&(self->m_updateLink));
        }

        if (self->m_textures) {
            for (uint32_t i = 0; i < self->m_data->m_textures.m_count; i++) {
                if (self->m_textures[i]) {
                    stock::HandleClose(reinterpret_cast<HOBJECT__ *>(self->m_textures[i]));
                }
            }

            stock::SMemFree(self->m_textures, ".\\M2Shared.cpp", 0, 0);
        }

        stock::CM2Shared_DestroyBuffers(self, nullptr);

        if (self->m_skinSections) {
            stock::SMemFree(self->m_skinSections, ".\\M2Shared.cpp", 0, 0);
        }

        if (self->m_skinData) {
            // The mouse's triangle test no longer moves ranges inside it (bind/WideSkins).
            bind::ForgetWideSkin(self->m_skinData);
            if (pending) {
                pending = 0;
            } else {
                stock::SIMD_FreeA16(self->m_skinData);
            }
        }

        if (self->m_lowPrioritySequenceCapacity) {
            for (uint32_t i = 0; i < self->m_lowPrioritySequenceCount; i++) {
                stock::SIMD_FreeA16(self->m_lowPrioritySequenceBuffers[i]);
            }

            stock::SMemFree(self->m_lowPrioritySequenceBuffers, ".\\M2Shared.cpp", 0, 0);
            self->m_lowPrioritySequenceBuffers = nullptr;
            self->m_lowPrioritySequenceCapacity = 0;
        }

        if (self->m_flags & 8) {
            [&](void* wxl_d) { if (wxl_d) stock::SMemFree(wxl_d, "delete[]", -1, 0); }(M2Array_M2Vertex_Data(&(self->m_data->m_vertices)));
        }

        if (self->m_flags & 1) {
            if (self->m_data->m_flags & 0x20) {
                stock::SMemFree(M2Array_unsigned_short_Data(&(self->m_data->m_textureCombos)), ".\\M2Shared.cpp", 0, 0);
            }

            if (self->m_data->m_flags & 0x40) {
                stock::SMemFree(M2Array_unsigned_short_Data(&(self->m_data->m_textureTransformCombos)), ".\\M2Shared.cpp", 0, 0);
            }
        }

        if (!pending) {
            stock::SIMD_FreeA16(newerBase ? newerBase : static_cast<void*>(self->m_data));
        }

        // Its skeleton files last: its bones, sequences and attachments lay in them (read at once: never in flight).
        bind::FreeSkeleton(skeleton, &FreeA16);

        TSLink_CM2Shared_TSLink(&(*self).m_updateLink);
        TSList_CM2SequenceLoad_TSGetLink_TSList(&(*self).m_sequenceLoads);
    }
}
