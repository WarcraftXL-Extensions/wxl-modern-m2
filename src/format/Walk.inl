// SPDX-License-Identifier: GPL-3.0-or-later
// The walk of Walk.hpp: chunks by tag, header arrays by offset, each held to its handler.

#pragma once

namespace wxl_modern_m2::format
{
    namespace walk
    {
        inline uint32_t U32(std::span<const uint8_t> b, size_t at)
        {
            uint32_t v = 0;
            if (at + 4 <= b.size())
                std::memcpy(&v, b.data() + at, 4);
            return v;
        }

        inline constexpr uint32_t kMagicMD20 = wxl::formats::Tag("MD20", wxl::formats::TagOrder::AsRead);
        inline constexpr uint32_t kMagicMD21 = wxl::formats::Tag("MD21", wxl::formats::TagOrder::AsRead);
        inline constexpr uint32_t kMagicSkin = wxl::formats::Tag("SKIN", wxl::formats::TagOrder::AsRead);
        inline constexpr uint32_t kHeaderMD20 = 0x130;   ///< the header without its optional combiner array
        inline constexpr uint32_t kFlagCombiners = 0x8;  ///< the header carries the combiner array at 0x130
        inline constexpr uint32_t kFlagLongParticles = 0x200;

        /// The MD20 header's arrays, each against its handler for the block's version.
        template <class Fn>
        const char* Header(std::span<const uint8_t> block, uint32_t version, Fn& fn)
        {
            const uint32_t flags = U32(block, 0x10);
            for (uint32_t at = 0x08; at <= 0x130; at += 4)
            {
                if (at == 0x130 && !(flags & kFlagCombiners))
                    break;
                // Particles in the newer layout from 264 on when the header says so.
                const uint32_t asVersion = at == 0x128 && (flags & kFlagLongParticles) && version < 272 ? 272 : version;
                const Handler* h = Find(FileKind::Model, Scope::Header, at, asVersion);
                if (!h)
                    continue;
                const uint32_t count = U32(block, at), offset = U32(block, at + 4);
                if (!count)
                    continue;
                const bool inside = offset <= block.size() && (block.size() - offset) / h->recordSize >= count;
                const auto data = inside ? block.subspan(offset, size_t(count) * h->recordSize) : std::span<const uint8_t>{};
                fn(Visit{FileKind::Model, Scope::Header, at, data, h, inside ? nullptr : "array outside the block"});
            }
            return nullptr;
        }

        template <class Fn>
        WalkResult Model(std::span<const uint8_t> bytes, Fn& fn)
        {
            WalkResult r;
            if (bytes.size() < kHeaderMD20)
                return r.error = "shorter than a header", r;
            if (U32(bytes, 0) == kMagicMD20)
            {
                r.version = U32(bytes, 4);
                if (!Find(FileKind::Model, Scope::Header, 0x08, r.version))
                    return r.error = "a version no handler holds", r;
                r.error = Header(bytes, r.version, fn);
                return r;
            }
            const std::span<const uint8_t> block = ModelBlock(bytes);
            if (block.size() < kHeaderMD20 || U32(block, 0) != kMagicMD20)
                return r.error = "no MD20 block", r;
            r.version = U32(block, 4);
            const Counts counts{U32(block, 0x50), U32(block, 0x128), U32(block, 0x108), U32(block, 0x70), U32(block, 0x44)};
            const wxl::formats::Chunks list(bytes);
            for (const wxl::formats::Chunk& c : list)
            {
                const Handler* h = Find(FileKind::Model, Scope::Chunk, c.tag, r.version);
                fn(Visit{FileKind::Model, Scope::Chunk, c.tag, c.data, h, h ? LayoutProblem(*h, c.data, counts) : nullptr});
            }
            if (list.Error() != wxl::formats::ChunkError::None)
                return r.error = "a chunk runs past the end", r;
            if (!Find(FileKind::Model, Scope::Header, 0x08, r.version))
                return r.error = "a version no handler holds", r;
            r.error = Header(block, r.version, fn);
            return r;
        }

        template <class Fn>
        WalkResult Skin(FileKind kind, std::span<const uint8_t> bytes, Fn& fn)
        {
            WalkResult r;
            if (bytes.size() < 0x30 || U32(bytes, 0) != kMagicSkin)
                return r.error = "no SKIN header", r;
            // The lowest data offset says how long the header is: 0x30, or 0x38 and more with shadow batches.
            uint32_t lowest = UINT32_MAX;
            for (uint32_t at = 0x04; at <= 0x24; at += 8)
                if (U32(bytes, at) && U32(bytes, at + 4) < lowest)
                    lowest = U32(bytes, at + 4);
            const uint32_t last = lowest != UINT32_MAX && lowest >= 0x38 ? 0x30 : 0x24;
            for (uint32_t at = 0x04; at <= last; at += at == 0x24 ? 0x0C : 8)
            {
                const Handler* h = Find(kind, Scope::Header, at, 0);
                const uint32_t count = U32(bytes, at), offset = U32(bytes, at + 4);
                if (!h || !count)
                    continue;
                const bool inside = offset <= bytes.size() && (bytes.size() - offset) / h->recordSize >= count;
                const auto data = inside ? bytes.subspan(offset, size_t(count) * h->recordSize) : std::span<const uint8_t>{};
                fn(Visit{kind, Scope::Header, at, data, h, inside ? nullptr : "array outside the file"});
            }
            return r;
        }

        template <class Fn>
        WalkResult Chunked(FileKind kind, std::span<const uint8_t> bytes, size_t start, uint32_t version, Fn& fn)
        {
            WalkResult r;
            r.version = version;
            const wxl::formats::Chunks list(bytes, start);
            for (const wxl::formats::Chunk& c : list)
            {
                const Handler* h = Find(kind, Scope::Chunk, c.tag, version);
                fn(Visit{kind, Scope::Chunk, c.tag, c.data, h, h ? LayoutProblem(*h, c.data, Counts{}) : nullptr});
            }
            if (list.Error() != wxl::formats::ChunkError::None)
                r.error = "a chunk runs past the end";
            return r;
        }
    }

    inline std::span<const uint8_t> ModelBlock(std::span<const uint8_t> file)
    {
        if (walk::U32(file, 0) == walk::kMagicMD20)
            return file;
        for (const wxl::formats::Chunk& c : wxl::formats::Chunks(file))
            if (c.tag == walk::kMagicMD21)
                return c.data;
        return {};
    }

    template <class Fn>
    WalkResult Walk(FileKind kind, std::span<const uint8_t> bytes, Fn&& fn)
    {
        using wxl::formats::Tag;
        using wxl::formats::TagOrder;
        switch (kind)
        {
        case FileKind::Model: return walk::Model(bytes, fn);
        case FileKind::Skin:
        case FileKind::LodSkin: return walk::Skin(kind, bytes, fn);
        case FileKind::Anim:
        {
            const uint32_t first = walk::U32(bytes, 0);
            if (first == Tag("AFM2", TagOrder::AsRead) || first == Tag("AFSA", TagOrder::AsRead) ||
                first == Tag("AFSB", TagOrder::AsRead))
                return walk::Chunked(kind, bytes, 0, 0, fn);
            fn(Visit{kind, Scope::Chunk, kRawAnim, bytes, Find(kind, Scope::Chunk, kRawAnim, 0), nullptr});
            return {};
        }
        case FileKind::Bone:
            if (bytes.size() < 4)
                return WalkResult{"no version", 0};
            return walk::Chunked(kind, bytes, 4, walk::U32(bytes, 0), fn);
        default: return walk::Chunked(kind, bytes, 0, 0, fn);
        }
    }
}
