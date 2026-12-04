// SPDX-License-Identifier: GPL-3.0-or-later
// Our model programs compiled at start: the HLSL of programs/ (embedded at build time) compiled to shader model 3.0
// through the SDK's compiler helper, or read back from the cache on disk, with the core's progress window shown while
// something compiles. No device is needed.

#pragma once

#include "render/ProgramCode.hpp"

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace wxl_modern_m2::programs
{
    struct Options
    {
        bool cache = true;                ///< read and write the cache on disk
        std::filesystem::path folder;     ///< the cache folder; empty: ProgramCache in the extension's folder
        bool progress = true;             ///< show the core's progress window while programs compile
        bool tests = false;               ///< the tests' families too (render/ProgramFamilies.hpp, Use::Test)
    };

    /// Every family's programs, by family (render/ProgramFamilies.hpp).
    struct Library
    {
        std::vector<Blob> blobs;                      ///< the distinct programs
        std::vector<std::vector<uint32_t>> blobOf;    ///< for each family, the blob of each permutation; empty: not made

        bool Ready(uint32_t family) const { return family < blobOf.size() && !blobOf[family].empty(); }
    };

    struct BuildStats
    {
        uint32_t programs = 0;       ///< distinct programs the families need
        uint32_t cached = 0;         ///< read back from the cache
        uint32_t compiled = 0;       ///< compiled now
        uint32_t failed = 0;         ///< that did not compile (or could not, with no compiler)
        uint32_t familiesReady = 0, families = 0;
        bool compiler = false;       ///< d3dcompiler_47.dll was there when something had to compile
    };

    /// Makes every family's programs. A family whose program did not compile is left empty and logged once (the reason
    /// the first time); the others are made.
    Library Build(const Options& options, BuildStats* stats = nullptr);

    /// The complete source of one permutation, macros first.
    std::string SourceText(uint32_t family, uint32_t permutation);
}
