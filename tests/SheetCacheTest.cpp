// SPDX-License-Identifier: GPL-3.0-or-later
// The shared skin sheets without the client (character/sheet/SheetCache.hpp): one composition per key whatever the number of
// holders, a holder joining a composition under way, the last holder letting go (idle within the budget, the oldest
// let go past it, a composition under way dropped), ids never reused, a failed composition made again.
//
// The crowd bench (WXL_SHEET_MANIFESTS: manifests of SheetComposeTest's form, ';' between them): each manifest is two
// outfits (its armour, and none), the crowd (WXL_SHEET_CROWD NPCs, 60 by default) spread over them in turn; composed one
// sheet per NPC (the client's way, PlayerHdSheetShare off) then shared, in A8R8G8B8 and DXT1, timed on this thread as
// the worker would be.

#include "Check.hpp"

#include "character/sheet/SheetCache.hpp"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

using namespace wxl_modern_m2::character::sheet;

namespace
{
    void Put32(std::vector<uint8_t>& v, size_t at, uint32_t x) { std::memcpy(v.data() + at, &x, 4); }

    /// A BLP2 file of one A8R8G8B8 level.
    std::vector<uint8_t> Blp(uint32_t w, uint32_t h, uint32_t colour)
    {
        const size_t header = 0x94 + 0x400, data = size_t{w} * h * 4;
        std::vector<uint8_t> v(header + data, 0);
        Put32(v, 0, 0x32504C42u);
        Put32(v, 4, 1);
        v[8] = 3, v[9] = 8, v[10] = 8;
        Put32(v, 0x0C, w);
        Put32(v, 0x10, h);
        Put32(v, 0x14, static_cast<uint32_t>(header));
        Put32(v, 0x54, static_cast<uint32_t>(data));
        for (size_t i = 0; i < size_t{w} * h; ++i)
            Put32(v, header + i * 4, colour);
        return v;
    }

    std::vector<uint8_t> ReadFile(const std::string& path)
    {
        std::ifstream f(path, std::ios::binary);
        return std::vector<uint8_t>((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    }

    uint32_t g_evicted = 0;
    void CountEvict(SharedSheets::Entry& e)
    {
        ++g_evicted;
        e.texture = nullptr;
    }

    std::shared_ptr<Job> JobOf(uint32_t w, uint32_t h, uint32_t colour)
    {
        auto job = std::make_shared<Job>();
        job->request.w = w, job->request.h = h, job->request.format = Mips::Dxt1;
        job->request.layers.push_back({std::make_shared<const std::vector<uint8_t>>(Blp(8, 8, colour)), Blend::Copy, {0, 0, w, h}});
        return job;
    }

    /// An outfit of the bench: its request (files read once, shared by the requests as the compositor's file cache
    /// shares them) and its key.
    struct Outfit
    {
        std::string key;
        Request request;
    };

    bool LoadManifest(const std::string& path, bool armour, Outfit& out)
    {
        std::ifstream list(path);
        std::string line;
        out.request.w = 2048, out.request.h = 1024;
        out.key = path + (armour ? "+armour" : "");
        while (std::getline(list, line))
        {
            if (line.size() < 3 || (line[0] != 'L' && line[0] != 'I') || (line[0] == 'I' && !armour))
                continue;
            std::vector<std::string> f;
            size_t from = 2;
            for (size_t bar; (bar = line.find('|', from)) != std::string::npos; from = bar + 1)
                f.push_back(line.substr(from, bar - from));
            f.push_back(line.substr(from));
            std::vector<uint8_t> bytes = ReadFile(f[0]);
            if (bytes.empty())
                return false;
            if (line[0] == 'L' && f.size() == 6)
                out.request.layers.push_back({std::make_shared<const std::vector<uint8_t>>(std::move(bytes)), BlendOf(uint32_t(std::stoul(f[1]))),
                                              {uint32_t(std::stoul(f[2])), uint32_t(std::stoul(f[3])), uint32_t(std::stoul(f[4])), uint32_t(std::stoul(f[5]))}});
            else if (line[0] == 'I' && f.size() == 5)
                out.request.items.push_back({std::move(bytes),
                                             {uint32_t(std::stoul(f[1])), uint32_t(std::stoul(f[2])), uint32_t(std::stoul(f[3])), uint32_t(std::stoul(f[4]))}});
        }
        return !out.request.layers.empty();
    }
}

int main()
{
    // ---- one composition per key ----
    {
        SharedSheets cache;
        cache.SetEvict(&CountEvict);
        cache.SetIdleBudget(0);
        std::vector<SharedSheets::Entry*> held;
        uint32_t submitted = 0;
        std::vector<std::shared_ptr<Job>> toRun;
        for (uint32_t npc = 0; npc < 60; ++npc)
        {
            bool submit = false;
            auto job = JobOf(64, 32, 0xFF000000u | (npc % 6) * 0x111111u);
            SharedSheets::Entry* e = cache.Acquire("outfit " + std::to_string(npc % 6), job, submit);
            if (submit)
                ++submitted, toRun.push_back(job);
            held.push_back(e);
        }
        CHECK(submitted == 6);
        CHECK(cache.Seen().joined == 54 && cache.Seen().reused == 0);
        CHECK(!held[0]->Ready());
        for (auto& job : toRun)
            Run(*job);
        for (SharedSheets::Entry* e : held)
            CHECK(e->Ready() && cache.Take(*e) && e->mips);
        CHECK(cache.Seen().composed == 6);
        CHECK(held[0] == held[6] && held[0] != held[1] && held[0]->refs == 10 && held[0]->peakRefs == 10);
        uint32_t entries = 0, holders = 0;
        const size_t bytes = cache.HeldBytes(&entries, &holders);
        CHECK(entries == 6 && holders == 60 && bytes == 6 * SheetBytes(64, 32, Mips::Dxt1));
        // A late holder: the composed sheet given at once.
        bool submit = true;
        SharedSheets::Entry* late = cache.Acquire("outfit 2", JobOf(64, 32, 0), submit);
        CHECK(!submit && late == held[2] && late->mips && cache.Seen().reused == 1);
        cache.Release(late);
        // The ids answer while held, never after.
        const uint32_t id = held[0]->id;
        CHECK(cache.ById(id) == held[0]);
        for (SharedSheets::Entry* e : held)
            cache.Release(e);
        CHECK(cache.HeldBytes() == 0 && cache.IdleBytes() == 0 && g_evicted == 6 && cache.Seen().evicted == 6);
        CHECK(!cache.ById(id));
        // Made again: a new id.
        auto pending = JobOf(64, 32, 0);
        SharedSheets::Entry* again = cache.Acquire("outfit 0", pending, submit);
        const uint32_t againId = again->id;
        CHECK(submit && againId != id && againId > 6);
        cache.Release(again); // under way, no holder: dropped, the worker skips it
        CHECK(cache.Seen().dropped == 1 && !cache.ById(againId) && pending->dropped.load());
        Run(*pending);
        CHECK(pending->done.load() && !pending->out && !pending->started.load());
    }

    // ---- idle within the budget, the oldest let go past it ----
    {
        g_evicted = 0;
        SharedSheets cache;
        cache.SetEvict(&CountEvict);
        const size_t one = SheetBytes(64, 32, Mips::Dxt1);
        cache.SetIdleBudget(2 * one);
        SharedSheets::Entry* e[3];
        for (uint32_t i = 0; i < 3; ++i)
        {
            bool submit = false;
            auto job = JobOf(64, 32, 0xFF101010u * (i + 1));
            e[i] = cache.Acquire("k" + std::to_string(i), job, submit);
            Run(*job);
            CHECK(cache.Take(*e[i]));
        }
        const uint32_t first = e[0]->id;
        for (uint32_t i = 0; i < 3; ++i)
            cache.Release(e[i]);
        uint32_t idle = 0;
        CHECK(cache.IdleBytes(&idle) == 2 * one && idle == 2 && g_evicted == 1 && !cache.ById(first));
        // An idle one held again: reused, nothing composed.
        bool submit = true;
        SharedSheets::Entry* back = cache.Acquire("k2", JobOf(64, 32, 0), submit);
        CHECK(!submit && back->mips && cache.Seen().reused == 1 && cache.Seen().composed == 3);
        cache.Release(back);
        cache.SetIdleBudget(0);
        CHECK(cache.IdleBytes() == 0 && g_evicted == 3);
    }

    // ---- a composition that gave nothing is made again by the next holder ----
    {
        SharedSheets cache;
        bool submit = false;
        auto bad = std::make_shared<Job>();
        bad->request.w = 3, bad->request.h = 3; // no power of two: Compose may give nothing
        SharedSheets::Entry* e = cache.Acquire("bad", bad, submit);
        bad->done = true; // as if the worker gave nothing
        CHECK(e->Ready() && !cache.Take(*e));
        auto good = JobOf(16, 16, 0xFF204060u);
        SharedSheets::Entry* f = cache.Acquire("bad", good, submit);
        CHECK(submit && f == e && f->job == good);
        Run(*good);
        CHECK(cache.Take(*f) && f->mips && f->mips->w == 16);
        cache.Release(e);
        cache.Release(f);
    }

    // ---- the crowd bench: 60 dressed NPCs of 6 outfits, from the deployed files ----
    if (const char* manifests = std::getenv("WXL_SHEET_MANIFESTS"); manifests && *manifests)
    {
        std::vector<Outfit> outfits;
        std::string all(manifests);
        for (size_t from = 0, semi; from < all.size(); from = semi + 1)
        {
            semi = all.find(';', from);
            if (semi == std::string::npos)
                semi = all.size();
            const std::string path = all.substr(from, semi - from);
            for (const bool armour : {true, false})
            {
                Outfit o;
                CHECK(LoadManifest(path, armour, o));
                outfits.push_back(std::move(o));
            }
        }
        const uint32_t crowd = std::getenv("WXL_SHEET_CROWD") ? uint32_t(std::stoul(std::getenv("WXL_SHEET_CROWD"))) : 60u;
        std::printf("crowd bench: %u NPCs over %zu outfits\n", crowd, outfits.size());
        for (const Mips::Format format : {Mips::Argb, Mips::Dxt1})
        {
            const char* name = format == Mips::Argb ? "A8R8G8B8" : "DXT1";
            // Before: one sheet per NPC.
            {
                double ms = 0;
                size_t bytes = 0;
                for (uint32_t npc = 0; npc < crowd; ++npc)
                {
                    Job job;
                    job.request = outfits[npc % outfits.size()].request;
                    job.request.format = format;
                    Run(job);
                    CHECK(job.out != nullptr);
                    ms += job.stats.ms;
                    bytes += job.out ? job.out->bytes.size() : 0;
                }
                std::printf("  %s, one sheet per NPC: %u compositions, %.0f ms on the worker (%.1f ms each), %.1f MiB of sheets\n", name, crowd,
                            ms, ms / crowd, bytes / 1048576.0);
            }
            // After: shared.
            {
                SharedSheets cache;
                cache.SetIdleBudget(16u << 20);
                std::vector<SharedSheets::Entry*> held;
                const auto t0 = std::chrono::steady_clock::now();
                for (uint32_t npc = 0; npc < crowd; ++npc)
                {
                    const Outfit& o = outfits[npc % outfits.size()];
                    auto job = std::make_shared<Job>();
                    job->request = o.request;
                    job->request.format = format;
                    bool submit = false;
                    SharedSheets::Entry* e = cache.Acquire(o.key + (format == Mips::Argb ? " argb" : " dxt1"), job, submit);
                    if (submit)
                        Run(*job);
                    CHECK(cache.Take(*e));
                    held.push_back(e);
                }
                const double wall = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
                uint32_t entries = 0, holders = 0;
                const size_t bytes = cache.HeldBytes(&entries, &holders);
                const SharedSheets::Totals& t = cache.Seen();
                std::printf("  %s, shared: %llu compositions, %llu reused, %.0f ms on the worker (%.0f ms in all with the keys), %u sheets for %u "
                            "NPCs, %.1f MiB of sheets\n",
                            name, static_cast<unsigned long long>(t.composed), static_cast<unsigned long long>(t.reused), t.workerMs, wall,
                            entries, holders, bytes / 1048576.0);
                CHECK(t.composed == outfits.size() && t.reused + t.composed == crowd && entries == outfits.size());
                for (SharedSheets::Entry* e : held)
                    cache.Release(e);
                uint32_t idle = 0;
                const size_t idleBytes = cache.IdleBytes(&idle);
                std::printf("  %s, all let go: %.1f MiB idle in %u sheets (budget 16 MiB), %llu let go\n", name, idleBytes / 1048576.0, idle,
                            static_cast<unsigned long long>(cache.Seen().evicted));
            }
        }
    }
    else
        std::printf("no WXL_SHEET_MANIFESTS: the crowd bench left out\n");

    std::printf("%s (%d failures)\n", g_failures ? "FAILED" : "ok", g_failures);
    return g_failures ? 1 : 0;
}
