// SPDX-License-Identifier: GPL-3.0-or-later
// The arena's free list: first-fit takes, and give-backs merged with their neighbours.

#include "Check.hpp"

#include "memory/FreeList.hpp"

namespace
{
    using wxl_modern_m2::FreeList;

    constexpr uint32_t kPage = 0x1000;

    void TakesFirstFit()
    {
        FreeList list;
        list.Reset(16 * kPage, 4);
        uint32_t a = 0, b = 0, c = 0;
        CHECK(list.Take(4 * kPage, a) && a == 0);
        CHECK(list.Take(4 * kPage, b) && b == 4 * kPage);
        CHECK(list.Take(8 * kPage, c) && c == 8 * kPage);
        CHECK(list.Ranges().empty());
        uint32_t d = 0;
        CHECK(!list.Take(kPage, d));
    }

    void MergesNeighbours()
    {
        FreeList list;
        list.Reset(16 * kPage, 4);
        uint32_t a = 0, b = 0, c = 0;
        list.Take(4 * kPage, a);
        list.Take(4 * kPage, b);
        list.Take(4 * kPage, c);

        list.GiveBack(a, 4 * kPage);
        CHECK(list.Ranges().size() == 2);
        // A hole too small for the request is skipped; the tail fits.
        uint32_t big = 0;
        CHECK(list.Take(4 * kPage + 1, big) == false);
        list.GiveBack(c, 4 * kPage);
        CHECK(list.Ranges().size() == 2 && list.Ranges()[1].offset == 8 * kPage && list.Ranges()[1].size == 8 * kPage);
        // The middle range joins both sides into one.
        list.GiveBack(b, 4 * kPage);
        CHECK(list.Ranges().size() == 1 && list.Ranges()[0].offset == 0 && list.Ranges()[0].size == 16 * kPage);
    }
}

int main()
{
    TakesFirstFit();
    MergesNeighbours();
    std::printf("%d failure(s)\n", g_failures);
    return g_failures ? 1 : 0;
}
