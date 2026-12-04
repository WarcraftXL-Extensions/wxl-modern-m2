// SPDX-License-Identifier: GPL-3.0-or-later
// A model file's texture table (character/sheet/OwnTextures.hpp).

#include "character/sheet/OwnTextures.hpp"

#include <algorithm>
#include <cstring>

namespace wxl_modern_m2::character::items::own
{
    namespace
    {
        bool U32(const uint8_t* p, size_t size, size_t at, uint32_t& out)
        {
            if (at > size || size - at < 4)
                return false;
            std::memcpy(&out, p + at, 4);
            return true;
        }
    }

    bool Textures::ObjectSkin() const { return std::find(types.begin(), types.end(), 2u) != types.end(); }

    uint32_t Textures::FirstFile() const
    {
        for (uint32_t f : files)
            if (f)
                return f;
        return 0;
    }

    Textures Read(const uint8_t* m2, size_t size)
    {
        Textures out;
        if (!m2 || size < 8)
            return out;
        const uint8_t* d = nullptr;
        size_t ds = 0;
        const uint8_t* txid = nullptr;
        size_t txidSize = 0;
        if (std::memcmp(m2, "MD20", 4) == 0)
            d = m2, ds = size;
        else
            for (size_t at = 0; at + 8 <= size;)
            {
                uint32_t length = 0;
                U32(m2, size, at + 4, length);
                if (size - at - 8 < length)
                    return out;
                if (std::memcmp(m2 + at, "MD21", 4) == 0)
                    d = m2 + at + 8, ds = length;
                else if (std::memcmp(m2 + at, "TXID", 4) == 0)
                    txid = m2 + at + 8, txidSize = length;
                at += 8 + size_t{length};
            }
        uint32_t count = 0, at = 0;
        if (!d || !U32(d, ds, 0x50, count) || !U32(d, ds, 0x54, at) || count > 4096)
            return out;
        for (uint32_t i = 0; i < count; ++i)
        {
            uint32_t type = 0, file = 0;
            if (!U32(d, ds, size_t{at} + 16u * i, type))
                return Textures{};
            if (txid)
                U32(txid, txidSize, 4u * i, file);
            out.types.push_back(type);
            out.files.push_back(type == 0 ? file : 0);
        }
        out.readable = true;
        return out;
    }
}
