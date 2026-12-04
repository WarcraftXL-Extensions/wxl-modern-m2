// SPDX-License-Identifier: GPL-3.0-or-later
// A walk over a model file's chunks and header arrays, each met with its handler (or none) and its layout.

#pragma once

#include "format/Tables.hpp"

#include <cstring>

namespace wxl_modern_m2::format
{
    /// One chunk or header array met: where, its data, its handler (null when it has none) and what is wrong.
    struct Visit
    {
        FileKind kind;
        Scope scope;
        uint32_t tag;                    ///< chunk tag, or header offset
        std::span<const uint8_t> data;
        const Handler* handler;
        const char* problem;             ///< the layout problem, or null
    };

    /// What stopped a walk (null when it went through), and the file's version as its handlers take it.
    struct WalkResult
    {
        const char* error = nullptr;
        uint32_t version = 0;
    };

    /// The MD20 block of a model file: the file itself (MD20), or the MD21 chunk's data. Empty when neither.
    std::span<const uint8_t> ModelBlock(std::span<const uint8_t> file);

    /// Visits every chunk of a file of that kind and, for models and skins, every non-empty header array.
    template <class Fn>
    WalkResult Walk(FileKind kind, std::span<const uint8_t> bytes, Fn&& fn);
}

#include "format/Walk.inl"
