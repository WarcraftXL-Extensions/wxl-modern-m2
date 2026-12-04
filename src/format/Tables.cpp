// SPDX-License-Identifier: GPL-3.0-or-later
// Handler lookup by file kind, scope, tag and version; file kinds by name; chunk layouts against their counts.

#include "format/Tables.hpp"

#include <algorithm>
#include <cstring>
#include <tuple>
#include <vector>

namespace wxl_modern_m2::format
{
    namespace
    {
        auto Key(const Handler& h) { return std::make_tuple(h.kind, h.scope, h.tag); }

        /// Every handler sorted by kind, scope and tag (versions side by side), built on the first lookup.
        const std::vector<const Handler*>& Index()
        {
            static const std::vector<const Handler*> index = [] {
                std::vector<const Handler*> all;
                EachHandler([&](const Handler& h) { all.push_back(&h); });
                std::sort(all.begin(), all.end(), [](const Handler* a, const Handler* b) {
                    return std::make_tuple(a->kind, a->scope, a->tag, a->version) <
                           std::make_tuple(b->kind, b->scope, b->tag, b->version);
                });
                return all;
            }();
            return index;
        }

        uint32_t Read32(std::span<const uint8_t> data, size_t at)
        {
            uint32_t v = 0;
            std::memcpy(&v, data.data() + at, 4);
            return v;
        }

        /// Whether `size` bytes hold exactly `n` records, or them padded to 16 bytes.
        bool Holds(size_t size, size_t n, uint32_t record, bool padded)
        {
            const size_t need = n * record;
            return size == need || (padded && size == (need + 15) / 16 * 16);
        }
    }

    const Handler* Find(FileKind kind, Scope scope, uint32_t tag, uint32_t version)
    {
        const auto& index = Index();
        const auto want = std::make_tuple(kind, scope, tag);
        auto it = std::lower_bound(index.begin(), index.end(), want,
                                   [](const Handler* h, const auto& key) { return Key(*h) < key; });
        for (; it != index.end() && Key(**it) == want; ++it)
            if (version >= (*it)->version && version <= (*it)->versionMax)
                return *it;
        return nullptr;
    }

    const char* LayoutProblem(const Handler& h, std::span<const uint8_t> data, const Counts& counts)
    {
        const size_t size = data.size();
        if (h.fixedSize)
            return size == h.fixedSize ? nullptr : "size is not the fixed size";
        if (!h.recordSize)
            return nullptr;
        uint32_t want = 0;
        switch (h.count)
        {
        case CountOf::Textures: want = counts.textures; break;
        case CountOf::Particles: want = counts.particles; break;
        case CountOf::Lights: want = counts.lights; break;
        case CountOf::MaterialsAndParticles: want = counts.materials + counts.particles; break;
        default: break;
        }
        if (h.array)
        {
            if (size < 8)
                return "no count and offset";
            const uint32_t n = Read32(data, 0), at = Read32(data, 4);
            if (n && (at < 8 || at > size || (size - at) / h.recordSize < n))
                return "records outside the chunk";
            if (h.count != CountOf::None && n != want)
                return "record count is not the header's";
            return nullptr;
        }
        if (h.count == CountOf::SkinProfilesAtLeast)
            return size % h.recordSize == 0 && size / h.recordSize >= counts.skinProfiles ? nullptr
                                                                                          : "fewer ids than skin profiles";
        if (h.count != CountOf::None)
            return Holds(size, want, h.recordSize, h.padded) ? nullptr : "record count is not the header's";
        return size % h.recordSize == 0 || (h.padded && size % 16 == 0) ? nullptr : "size is not whole records";
    }

    const char* KindName(FileKind kind)
    {
        static const char* const kNames[] = {"m2", "skin", "lod_skin", "anim", "skel", "bone", "phys"};
        return kind < FileKind::Count ? kNames[static_cast<size_t>(kind)] : "?";
    }

    namespace
    {
        bool EndsWith(const char* name, size_t length, const char* suffix)
        {
            const size_t n = std::strlen(suffix);
            return length >= n && _strnicmp(name + length - n, suffix, n) == 0;
        }
    }

    bool KindOf(const char* name, FileKind& kind)
    {
        const size_t length = std::strlen(name);
        if (EndsWith(name, length, ".skin"))
        {
            // <model>_lodNN.skin: the distance profiles.
            const bool lod = length >= 11 && _strnicmp(name + length - 11, "_lod", 4) == 0;
            return kind = lod ? FileKind::LodSkin : FileKind::Skin, true;
        }
        static const struct
        {
            const char* suffix;
            FileKind kind;
        } kSuffixes[] = {{".m2", FileKind::Model},   {".anim", FileKind::Anim}, {".skel", FileKind::Skel},
                         {".bone", FileKind::Bone},  {".phys", FileKind::Phys}};
        for (const auto& s : kSuffixes)
            if (EndsWith(name, length, s.suffix))
                return kind = s.kind, true;
        return false;
    }

    wxl::formats::TagOrder TagOrderOf(FileKind kind)
    {
        return kind == FileKind::Phys ? wxl::formats::TagOrder::Reversed : wxl::formats::TagOrder::AsRead;
    }
}
