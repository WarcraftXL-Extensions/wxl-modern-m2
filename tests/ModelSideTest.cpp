// SPDX-License-Identifier: GPL-3.0-or-later
// The newer models' side table (bind/ModelSide.cpp) without the client: its lookups take no lock, so a model that
// stays in the table must be found by every reader while a writer adds and removes others in the same probe chains
// (backward-shift deletion moves slots under the readers), and a model never added is never found.

#include "bind/ModelSide.hpp"

#include "Check.hpp"

#include <atomic>
#include <cstdint>
#include <thread>
#include <vector>

using namespace wxl_modern_m2::bind;

namespace
{
    // As ModelSide.cpp places a model (its home slot).
    uint32_t Home(uintptr_t p) { return (static_cast<uint32_t>(p) >> 4) * 2654435761u % 16384u; }

    const void* At(uintptr_t p) { return reinterpret_cast<const void*>(p); }
}

int main()
{
    // Addresses whose homes fall in a few slots: long chains, every removal shifting the slots after it.
    std::vector<uintptr_t> crowded;
    for (uintptr_t k = 1; crowded.size() < 600; ++k)
    {
        const uintptr_t p = 0x10000000u + k * 16u;
        if (Home(p) >= 40 && Home(p) < 48)
            crowded.push_back(p);
    }
    std::vector<uintptr_t> stay, churn;
    for (size_t i = 0; i < crowded.size(); ++i)
        (i % 3 == 0 ? stay : churn).push_back(crowded[i]);
    const uintptr_t never = 0x7000000Cu & ~0xFu;

    for (uintptr_t p : stay)
        CHECK(AddModel(At(p), nullptr, static_cast<uint32_t>(p)));
    CHECK(ModelCount() == stay.size());

    std::atomic<bool> done{false};
    std::atomic<uint64_t> lookups{0}, misses{0}, wrong{0}, ghosts{0};
    std::vector<std::thread> readers;
    for (int t = 0; t < 4; ++t)
        readers.emplace_back([&, t] {
            uint64_t n = 0;
            while (!done.load(std::memory_order_relaxed))
            {
                for (size_t i = t; i < stay.size(); i += 4, ++n)
                {
                    const ModelSide* side = FindModel(At(stay[i]));
                    if (!side)
                        ++misses;
                    else if (side->fileSize != static_cast<uint32_t>(stay[i]))
                        ++wrong;
                }
                if (FindModel(At(never)))
                    ++ghosts;
            }
            lookups += n;
        });

    // The writer: the churn models in and out, in an order that is not their order of insertion.
    for (int round = 0; round < 400; ++round)
    {
        for (uintptr_t p : churn)
            AddModel(At(p), nullptr, static_cast<uint32_t>(p));
        for (size_t i = 0; i < churn.size(); ++i)
            RemoveModel(At(churn[(i * 7 + round) % churn.size()]));
    }
    done = true;
    for (std::thread& r : readers)
        r.join();

    std::printf("model side: %llu lookups of models kept while %zu others went in and out 400 times: %llu missed, %llu wrong, "
                "%llu ghosts\n",
                static_cast<unsigned long long>(lookups.load()), churn.size(), static_cast<unsigned long long>(misses.load()),
                static_cast<unsigned long long>(wrong.load()), static_cast<unsigned long long>(ghosts.load()));
    CHECK(lookups.load() > 0);
    CHECK(misses.load() == 0);
    CHECK(wrong.load() == 0);
    CHECK(ghosts.load() == 0);
    CHECK(ModelCount() == stay.size());
    for (uintptr_t p : stay)
        CHECK(FindModel(At(p)) != nullptr);
    for (uintptr_t p : churn)
        CHECK(FindModel(At(p)) == nullptr);

    if (g_failures)
        std::printf("%d failure(s)\n", g_failures);
    return g_failures ? 1 : 0;
}
