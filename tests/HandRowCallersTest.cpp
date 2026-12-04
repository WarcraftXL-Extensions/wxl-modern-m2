// SPDX-License-Identifier: GPL-3.0-or-later
// The three GetRecord calls that gate AddHandItem on a display alone (character/items/HandRowCallers.hpp), in
// Wow.exe's own image: each is `mov ecx, g_itemDisplayInfoDB ; call GetRecord`, its result tested right after, and
// AddHandItem called further on in the same function.

#include "StockImage.hpp"
#include "character/items/HandRowCallers.hpp"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

namespace
{
    namespace stock = wxl::stock;
    namespace hr    = wxl_modern_m2::character::items::hand_rows;
    using stock::Check;

    uint8_t Byte(uint32_t at) { return *reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(at)); }
    uint32_t U32(uint32_t at)
    {
        uint32_t v;
        std::memcpy(&v, reinterpret_cast<const void*>(static_cast<uintptr_t>(at)), 4);
        return v;
    }

    /// Whether a `call rel32` to `target` starts within `span` bytes after `from`.
    bool CallsWithin(uint32_t from, uint32_t span, uint32_t target)
    {
        for (uint32_t at = from; at < from + span; ++at)
            if (Byte(at) == 0xE8 && at + 5 + U32(at + 1) == target)
                return true;
        return false;
    }
}

int main(int argc, char** argv)
{
    const char* exe = stock::ExePath(argc, argv);
    std::string why;
    if (!exe || !stock::Map(exe, why))
    {
        std::printf("skipped: %s\n", exe ? why.c_str() : "no Wow.exe");
        return stock::kSkipped;
    }

    constexpr uint32_t kAddHandItem = 0x004EACD0;
    for (const hr::Caller& c : hr::kCallers)
    {
        const uint32_t call = c.returnsTo - 5;
        const std::string at = std::string(" (") + c.who + ")";
        Check(Byte(call) == 0xE8 && call + 5 + U32(call + 1) == hr::kGetRecord, ("a call of GetRecord returns there" + at).c_str());
        Check(Byte(call - 5) == 0xB9 && U32(call - 4) == hr::kItemDisplayInfoDb, ("its table is g_itemDisplayInfoDB" + at).c_str());
        // `test eax, eax` (85 C0) right after, or `mov ebx|edx, eax` (8B D8 / 8B D0) then its test.
        const uint8_t b0 = Byte(c.returnsTo), b1 = Byte(c.returnsTo + 1);
        Check((b0 == 0x85 && b1 == 0xC0) || (b0 == 0x8B && (b1 == 0xD8 || b1 == 0xD0)), ("its result is tested" + at).c_str());
        Check(CallsWithin(c.returnsTo, 0x300, kAddHandItem), ("AddHandItem follows in the function" + at).c_str());
    }
    Check(hr::CallerName(0x004E3F90) != nullptr && hr::CallerName(0x004F2858) == nullptr, "a caller is named, any other is not");
    return stock::Result();
}
