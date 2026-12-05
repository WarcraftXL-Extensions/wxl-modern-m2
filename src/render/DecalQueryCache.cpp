// SPDX-License-Identifier: GPL-3.0-or-later
// A projected batch's query of the map objects under its box made once for its box (render/DecalQueryCache.hpp).
// The client's walk is made again in DecalQueryWalk.cpp, the triangles kept in DecalTriangleCache.cpp.

#include "render/DecalQueryCache.hpp"
#include "render/DecalQueryCacheInternal.hpp"

#include "client/Types.hpp"

#include "wxl/Hook.hpp"
#include "wxl/Log.hpp"
#include "wxl/offsets/CM2SceneRender.hpp"
#include "wxl/offsets/CMap.hpp"

#include <windows.h>
#include <intrin.h>

#include <cstring>
#include <unordered_map>
#include <vector>

namespace wxl_modern_m2::render::decalquery
{
    using namespace detail;

    uint32_t detail::g_frame = 1;

    namespace
    {
        wxl::Hook<QueryFn> g_query;
        wxl::Hook<ProjFn> g_proj;

        bool g_on = true, g_told = false;
        int g_inDecal = 0;
        uint32_t g_signedFrame = 0;
        uint64_t g_signature = 0, g_keptSignature = 0;

        struct Key
        {
            uint32_t bits[7];
            bool operator==(const Key& o) const { return std::memcmp(bits, o.bits, sizeof bits) == 0; }
        };
        struct KeyHash
        {
            size_t operator()(const Key& k) const
            {
                size_t h = 0x811C9DC5u;
                for (uint32_t b : k.bits)
                    h = (h ^ b) * 0x01000193u;
                return h;
            }
        };
        /// A kept list is made again after this many frames (chosen), so a root whose bounds were not loaded yet when it was
        /// made (TestBounds then false, the root's pointer the same) is found within a second.
        constexpr uint32_t kKeepFrames = 64;
        struct Kept
        {
            std::vector<uint8_t*> defs;
            uint32_t frame = 0;
        };
        std::unordered_map<Key, Kept, KeyHash> g_kept;

        struct Minute
        {
            uint64_t whole = 0, kept = 0, wholeTicks = 0, keptTicks = 0, placements = 0, keptPlacements = 0, resets = 0;
        } g_minute;
        uint64_t g_since = 0, g_tscSince = 0;
        LARGE_INTEGER g_qpcSince{};

        struct TriKey
        {
            const void* model;
            uint32_t index, flags;
            bool operator==(const TriKey& o) const { return model == o.model && index == o.index && flags == o.flags; }
        };
        struct TriKeyHash
        {
            size_t operator()(const TriKey& k) const
            {
                size_t h = 0x811C9DC5u;
                for (uint32_t b : {static_cast<uint32_t>(reinterpret_cast<uintptr_t>(k.model)), k.index, k.flags})
                    h = (h ^ b) * 0x01000193u;
                return h;
            }
        };
        std::unordered_map<TriKey, TriKept, TriKeyHash> g_triKept;
        bool g_tris = true, g_trisTold = false;
        const void* g_decalModel = nullptr;
        uint32_t g_decalIndex = 0;

        struct TriMinute
        {
            uint64_t given = 0, givenNear = 0, givenTicks = 0, made = 0, madeTicks = 0;
            uint64_t first = 0, moved = 0, changed = 0, aged = 0, unkept = 0, full = 0;
        } g_triMinute;

        void Tell()
        {
            const uint64_t now = GetTickCount64();
            LARGE_INTEGER qpc, hz;
            QueryPerformanceCounter(&qpc);
            QueryPerformanceFrequency(&hz);
            const uint64_t tsc = __rdtsc();
            if (!g_since) {
                g_since = now, g_qpcSince = qpc, g_tscSince = tsc;
                return;
            }
            if (now - g_since < 60000)
                return;
            const double seconds = static_cast<double>(qpc.QuadPart - g_qpcSince.QuadPart) / static_cast<double>(hz.QuadPart);
            const double usPerTick = tsc > g_tscSince ? seconds * 1.0e6 / static_cast<double>(tsc - g_tscSince) : 0.0;
            g_since = now, g_qpcSince = qpc, g_tscSince = tsc;
            const Minute m = g_minute;
            g_minute = {};
            if (!m.whole && !m.kept && !g_triMinute.given && !g_triMinute.made)
                return;
            const auto us = [&](uint64_t ticks, uint64_t n) { return n ? static_cast<double>(ticks) * usPerTick / static_cast<double>(n) : 0.0; };
            const TriMinute t = g_triMinute;
            g_triMinute = {};
            if (t.given || t.made)
                wxl::Log::Info("decal triangles: last minute: {} projected batches given the map object triangles kept for their decal "
                               "({:.1f} us each; {} of them with a box moved under {} yd), {} queried ({:.1f} us each): {} a first time, {} "
                               "their box moved, {} the groups under them changed, {} kept {} frames ago, {} World::TriData without room; "
                               "{} queries not kept (liquid, overflow or no map object batch of the usual kind); {} decals kept "
                               "(DecalTriangleCache {})",
                               t.given, us(t.givenTicks, t.given), t.givenNear, kNearYards, t.made, us(t.madeTicks, t.made), t.first, t.moved,
                               t.changed, t.aged, kKeepFrames, t.full, t.unkept, g_triKept.size(), g_tris ? "on" : "off");
            wxl::Log::Info("decal query: last minute: {} projected batches' map object queries walked the whole list ({:.1f} us each, {:.0f} "
                           "placements), {} walked the placements kept for their box ({:.1f} us each, {:.1f} placements); the kept lists "
                           "thrown away {} times (the map objects' list changed); {} boxes kept (DecalQueryCache {})",
                           m.whole, us(m.wholeTicks, m.whole), m.whole ? static_cast<double>(m.placements) / static_cast<double>(m.whole) : 0.0,
                           m.kept, us(m.keptTicks, m.kept), m.kept ? static_cast<double>(m.keptPlacements) / static_cast<double>(m.kept) : 0.0,
                           m.resets, g_kept.size(), g_on ? "on" : "off");
        }

        bool __cdecl Query(const Box* box, void* triData, uint32_t flags)
        {
            if (!g_inDecal || (!g_on && !g_tris) || !box)
                return g_query(box, triData, flags);
            const uint64_t t0 = __rdtsc();
            if (g_signedFrame != g_frame) {
                uint64_t count = 0;
                g_signature = Sign(count);
                g_signedFrame = g_frame;
                if (g_signature != g_keptSignature) {
                    if (!g_kept.empty() || !g_triKept.empty())
                        ++g_minute.resets;
                    g_kept.clear();
                    g_triKept.clear();
                    g_keptSignature = g_signature;
                }
            }
            // The decal's triangles, kept: given back while its box, its groups and its age allow.
            TriKept* tri = nullptr;
            if (g_tris && g_decalModel) {
                if (g_triKept.size() >= kMaxBoxes)
                    g_triKept.clear();
                tri = &g_triKept[TriKey{g_decalModel, g_decalIndex, flags}];
                if (!tri->usable) {
                    ++(tri->frame ? g_triMinute.unkept : g_triMinute.first);
                } else if (g_frame - tri->frame >= kKeepFrames) {
                    ++g_triMinute.aged;
                } else if (!Near(*box, tri->box)) {
                    ++g_triMinute.moved;
                } else if (GroupsState(tri->reach) != tri->state) {
                    ++g_triMinute.changed;
                } else if (!Give(*tri)) {
                    ++g_triMinute.full;
                } else {
                    ++g_triMinute.given;
                    g_triMinute.givenNear += std::memcmp(box, &tri->box, sizeof(Box)) != 0;
                    g_triMinute.givenTicks += __rdtsc() - t0;
                    Tell();
                    return tri->result;
                }
            }
            const TriState before = ReadTri();
            std::vector<Reach> reach;
            bool result;
            uint64_t walked = 0;
            Key key{};
            std::memcpy(key.bits, box, sizeof(Box));
            key.bits[6] = flags;
            const auto it = g_on ? g_kept.find(key) : g_kept.end();
            if (it != g_kept.end() && g_frame - it->second.frame < kKeepFrames) {
                result = Walk(*box, triData, flags, &it->second.defs, nullptr, walked, tri ? &reach : nullptr);
                ++g_minute.kept, g_minute.keptTicks += __rdtsc() - t0, g_minute.keptPlacements += walked;
            } else {
                std::vector<uint8_t*> reached;
                result = Walk(*box, triData, flags, nullptr, &reached, walked, tri ? &reach : nullptr);
                if (g_on) {
                    if (g_kept.size() >= kMaxBoxes)
                        g_kept.clear();
                    g_kept[key] = Kept{std::move(reached), g_frame};
                }
                ++g_minute.whole, g_minute.wholeTicks += __rdtsc() - t0, g_minute.placements += walked;
            }
            if (tri) {
                Keep(*tri, *box, result, before, ReadTri(), std::move(reach));
                if (!tri->usable)
                    tri->frame = g_frame ? g_frame : 1;   // asked before, not kept
                ++g_triMinute.made, g_triMinute.madeTicks += __rdtsc() - t0;
            }
            Tell();
            return result;
        }

        void __fastcall Proj(void* self, void* edx)
        {
            // The decal: the batch's model and its element's index (a batch of the profile: projected batches are listed
            // once, from the profile).
            const client::M2Element* element = self ? static_cast<const client::CM2SceneRender*>(self)->m_curElement : nullptr;
            const void* const model = g_decalModel;
            const uint32_t index = g_decalIndex;
            g_decalModel = element ? element->m_model : nullptr;
            g_decalIndex = element ? static_cast<uint32_t>(element->m_index) : 0;
            ++g_inDecal;
            g_proj(self, edx);
            --g_inDecal;
            g_decalModel = model, g_decalIndex = index;
        }
    }

    bool Install()
    {
        return g_proj.Attach("CM2SceneRender::DrawBatchProj (decal query)", off::CM2SceneRender::DrawBatchProj, &Proj) &&
               g_query.Attach("CMap::QueryTrisMapObjDefs (decal query)", off::CMap::QueryTrisMapObjDefs, &Query);
    }

    void Configure(bool on)
    {
        if (on != g_on || !g_told)
            wxl::Log::Info("decal query: DecalQueryCache {} -> {} (a projected batch's map object query {})", g_on ? "on" : "off", on ? "on" : "off",
                           on ? "walks the placements its box reached before, the list signed once a frame" : "walks every placement, as the client does");
        g_on = on, g_told = true;
        g_kept.clear();
    }

    void ConfigureTriangles(bool on)
    {
        if (on != g_tris || !g_trisTold)
            wxl::Log::Info("decal triangles: DecalTriangleCache {} -> {} (a projected batch's map object triangles {})", g_tris ? "on" : "off",
                           on ? "on" : "off",
                           on ? "kept for its decal and given back while its box, the groups under it and the placements' list stay as "
                                "they were, the query made again every 64 frames"
                              : "queried at every draw, as the client does");
        g_tris = on, g_trisTold = true;
        g_triKept.clear();
    }

    void NewFrame() { ++g_frame; }
}
