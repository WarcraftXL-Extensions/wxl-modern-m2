// SPDX-License-Identifier: GPL-3.0-or-later
// What every source file of wxl-modern-m2 shares: the SDK's hooks and patches, the log, the installers.

#pragma once

#include "wxl/Hook.hpp"
#include "wxl/Log.hpp"
#include "wxl/Patch.hpp"

#include <cstdint>

namespace wxl_modern_m2
{
    using namespace wxl;

    /// memory/Arena.cpp: publishes wxl.m2arena; its range is reserved now (`atStart`) or for the first buffer asked.
    void InstallArena(bool enabled, uint32_t sizeMb, bool atStart);
    void ArenaSummary(const char* moment);            // memory/Arena.cpp: what is reserved and committed, and since when
    bool InstallWideIndices();                        // render/WideIndices.cpp
    bool InstallBlendStates();                        // render/BlendStates.cpp
    bool InstallBlendModes(bool premultipliedState);  // render/BlendStates.cpp
}
