// SPDX-License-Identifier: GPL-3.0-or-later
// The "wxl.m2arena" service in C++: `Service<M2Arena> arena;`. A consumer keeps a copy of it.

#pragma once

#include "M2ArenaApi.h"

#include <wxl/Service.hpp>

/// The large-model address range of wxl-modern-m2, reserved before world loading fragments the address space.
class M2Arena
{
public:
    /// A range Alloc committed: Free takes it back.
    struct Block
    {
        void*    data   = nullptr; ///< null when the arena is off, full or the commit failed
        uint32_t offset = 0;
        uint32_t size   = 0;
    };

    M2Arena() = default;
    explicit M2Arena(const WXL_M2ArenaApi* api) : m_api(api) {}

    /// Commits a range for `size` bytes; an empty Block tells the caller to allocate on its own.
    Block Alloc(uint32_t size) const
    {
        Block block;
        block.data = m_api->Alloc(size, &block.offset, &block.size);
        return block;
    }

    /// Decommits a range Alloc gave and returns it to the arena.
    void Free(const Block& block) const { m_api->Free(block.offset, block.size); }

    /// Logs the process's committed, reserved and free address space and the arena's, under `reason`.
    void LogAddressSpace(const char* reason) const { m_api->LogAddressSpace(reason); }

private:
    const WXL_M2ArenaApi* m_api = nullptr;
};

template <>
struct wxl::ServiceTraits<M2Arena>
{
    using Table                           = WXL_M2ArenaApi;
    static constexpr const char* kName    = WXL_M2ARENA_API_NAME;
    static constexpr uint32_t    kVersion = WXL_M2ARENA_API_VERSION;
};
