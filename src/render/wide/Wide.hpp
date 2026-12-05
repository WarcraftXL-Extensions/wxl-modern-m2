// SPDX-License-Identifier: GPL-3.0-or-later
// What the wide-index files share: field access, the buffer fills, the picking notes, the hook installers.

#pragma once

#include "SkinLayout.hpp"

#include "wxl/Hook.hpp"
#include "wxl/Log.hpp"

#include <cstddef>
#include <cstdint>

namespace wxl_modern_m2::wide
{

    /// The field at `offset` of a client object.
    template <class T>
    T* At(void* base, size_t offset)
    {
        return reinterpret_cast<T*>(static_cast<uint8_t*>(base) + offset);
    }

    /// True while a client buffer's contents still stand, which is when the client skips its fill.
    bool BufferHolds(void* buffer);

    /// Locks a buffer for writing through the device, as the client's fill does.
    void* LockBuffer(void* device, void* buffer);

    /// Unlocks a refilled buffer, marks it filled and re-arms the device's index binding.
    void CommitBuffer(void* device, void* buffer);

    /// The client's choice for this model between the skin's indices as they are and per-submesh rebasing.
    bool UsesGlobalIndices(void* model);

    /// Refills an instance's index buffer: the draw list the client just compacted, from the wide starts.
    void RefillInstanceIndices(void* instance, const M2SkinProfile& skin, bool globalIndices);

    /// Refills a model's shared index buffer: each submesh once per instance copy, from the wide starts.
    void RefillSharedIndices(void* model, const M2SkinProfile& skin, bool globalIndices);

    /// Refills the vertex buffer of a model past 16-bit vertex addresses, slot for slot in skin order.
    void RefillWideVertices(void* model, const M2SkinProfile& skin);

    /// Remembers a skin whose index buffers were refilled, for picking.
    void NoteWideSkin(const M2SkinProfile* skin);

    /// Scopes the active submesh section and skin for a shadow-map draw so wide triangle starts and vertex windows apply.
    struct ScopedDrawSection
    {
        const void* prevSection = nullptr;
        const void* prevSkin    = nullptr;
        ScopedDrawSection(const void* section, const void* skin);
        ~ScopedDrawSection();
        ScopedDrawSection(const ScopedDrawSection&) = delete;
        ScopedDrawSection& operator=(const ScopedDrawSection&) = delete;
    };

    bool AttachDrawHooks();    // DrawWiden.cpp
    void DetachRoutedDraws();  // DrawWiden.cpp
    bool AttachPickingHook();  // Picking.cpp
}
