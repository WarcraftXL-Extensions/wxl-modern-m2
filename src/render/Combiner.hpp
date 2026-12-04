// SPDX-License-Identifier: GPL-3.0-or-later
// The client's name of a pixel program, from a CGxShader's hash key: CGxDevice::ShaderCreate (Wow.exe 0x006897C0) keys
// each permutation of a family made by name "%s:%d" ("Combiners_Opaque:0"), so the family is the key without its
// permutation (and without a folder, should one be there). Device-free.

#pragma once

#include <cstdint>
#include <cstring>

namespace wxl_modern_m2::render::combiner
{
    inline constexpr uint32_t kCombinerNameSize = 64;

    /// The family name of a program key; false (and `out` empty) for none or one too long.
    inline bool FamilyOf(const char* key, char (&out)[kCombinerNameSize])
    {
        out[0] = 0;
        if (!key)
            return false;
        if (const char* slash = std::strrchr(key, '\\'))
            key = slash + 1;
        size_t length = std::strlen(key);
        if (const char* colon = std::strrchr(key, ':')) {
            bool digits = colon[1] != 0;
            for (const char* p = colon + 1; *p; ++p)
                digits = digits && *p >= '0' && *p <= '9';
            if (digits)
                length = static_cast<size_t>(colon - key);
        }
        if (!length || length >= kCombinerNameSize)
            return false;
        std::memcpy(out, key, length);
        out[length] = 0;
        return true;
    }
}
