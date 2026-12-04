// SPDX-License-Identifier: GPL-3.0-or-later
// A projected batch's query of the map objects under its box made once for its box (render/DecalQueryCache.hpp).

#include "render/DecalQueryCache.hpp"

#include "client/Types.hpp"

#include "wxl/Hook.hpp"
#include "wxl/Log.hpp"
#include "wxl/offsets/C33Matrix.hpp"
#include "wxl/offsets/C44Matrix.hpp"
#include "wxl/offsets/CM2SceneRender.hpp"
#include "wxl/offsets/CMap.hpp"
#include "wxl/offsets/CMapBaseObj.hpp"
#include "wxl/offsets/CMapObj.hpp"
#include "wxl/offsets/CMapObjDef.hpp"
#include "wxl/offsets/CMapObjGroup.hpp"
#include "wxl/offsets/CWorldMath.hpp"
#include "wxl/offsets/SMOGroupInfo.hpp"
#include "wxl/offsets/World.hpp"
#include "wxl/offsets/free/O.hpp"

#include <windows.h>
#include <intrin.h>

#include <cfloat>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <unordered_map>
#include <vector>

namespace wxl_modern_m2::render::decalquery
{
    namespace
    {
        namespace off = ::wxl::offsets;

        // The client's functions, called by their SDK names: CMap::QueryTrisMapObjDefs (cdecl: box, triData, flags) -> bool;
        // CM2SceneRender::DrawBatchProj (thiscall); operator*(C3Vector, C44Matrix) (operator_mul_4C21B0, cdecl: out, vector,
        // matrix); C33Matrix::operator=(C44Matrix) (ctor_4C51B0, thiscall: matrix); CWorldMath::TransformAABox (cdecl:
        // rotation, box, out); CMapObj::TestBounds (thiscall: box) -> bool; CMapObj::GetTris (thiscall: box, flags, triData,
        // def) -> bool. CMap::mapObjDefHash's full list: its head and the offset of a placement's link.
        constexpr uintptr_t kListHead = off::CMap::mapObjDefFullListHead, kListLink = off::CMap::mapObjDefFullListLinkOffset;
        constexpr uintptr_t kDefFlags = off::CMapBaseObj::fields::m_flags, kDefMat = off::CMapObjDef::fields::m_mat,
                            kDefInvMat = off::CMapObjDef::fields::m_invMat, kDefOwner = off::CMapObjDef::fields::m_owner;
        /// The boxes kept at most (chosen: a frame's projected batches are a few; moving decals make new boxes).
        constexpr size_t kMaxBoxes = 512;

        struct Vec3
        {
            float x, y, z;
        };
        struct Box
        {
            Vec3 b, t;
        };
        struct C33
        {
            float m[9];
        };

        using MulVecMatFn = Vec3*(__cdecl*)(Vec3*, const Vec3*, const void*);
        using C33FromC44Fn = C33*(__fastcall*)(C33*, void*, const void*);
        using TransformFn = void(__cdecl*)(const C33*, const Box*, Box*);
        using TestBoundsFn = bool(__fastcall*)(void*, void*, const Box*);
        using GetTrisFn = bool(__fastcall*)(void*, void*, const Box*, uint32_t, void*, void*);
        using QueryFn = bool(__cdecl*)(const Box*, void*, uint32_t);
        using ProjFn = void(__fastcall*)(void*, void*);

        wxl::Hook<QueryFn> g_query;
        wxl::Hook<ProjFn> g_proj;

        bool g_on = true, g_told = false;
        int g_inDecal = 0;
        uint32_t g_frame = 1, g_signedFrame = 0;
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

        // --- DecalTriangleCache: the triangles themselves kept for a decal -------------------------------------------
        //
        // The placements' walk is the small part of a projected batch's query (15 to 120 us of 160 to 290, "decal query"
        // in the log): the rest is CMapObj::GetTris (0x007AEF00) over the reached roots' groups and each
        // group's BSP query (CMapObjGroup::GetTris 0x007CB7B0), which copies the triangles' indices into World::TriData's
        // static pools, the same triangles frame after frame for a decal that does not move. Kept for the decal (its model
        // and batch): the batches the query appended (World::TriData::Batch, 0x24 bytes: the placement's matrix, the
        // group's vertices and normals by pointer, its own indices and face indices in the pools) and those indices.
        // Given back, appended as the query appends them, while (1) the placements' list is as it was (its signature,
        // once a frame), (2) the decal's box is the one kept, to kNearYards (CM2Model::GetRegionBounds 0x008292A0 makes it
        // from the bones in view space times the inverse view: its last bits move with the camera, so a box's own bits
        // are met again only by a still camera), (3) every group under the box, in each reached root, is the same group
        // in the same state (pointer, loaded bit, flag 0x80, its vertex, normal and index arrays) as when the triangles
        // were kept, and (4) the keep is under kKeepFrames old. Else the client's query, kept anew.
        constexpr uintptr_t kTriStatus = off::World::TriData::statusFlags, kTriBatchCount = off::World::TriData::nBatches,
                            kTriFaceCursor = off::World::TriData::faceIndexCursor, kTriIndexCursor = off::World::TriData::indexCursor,
                            kTriMatrixCount = off::World::TriData::matrixPoolCount, kTriFacePool = off::World::TriData::faceIndexPool,
                            kTriIndexPool = off::World::TriData::indexPool, kTriBatches = off::World::TriData::batches;
        constexpr uint32_t kTriMaxBatches = 32, kTriMaxIndices = 0xC000, kTriMaxFaces = 0x4000;
        // CMapObj (the root) and CMapObjGroup as CMapObj::GetTris reads them (Wow.exe 0x007AEF18 to 0x007AEFAF); the
        // group's arrays as CMapObjGroup::GetTrisFromQuery (0x007C7AE0) hands them to the batch.
        namespace mapobj = off::CMapObj::fields;
        namespace groupinfo = off::SMOGroupInfo::fields;
        namespace mapgroup = off::CMapObjGroup::fields;
        /// A box within this of the kept one, on every side, is the same decal standing still (chosen: the camera's
        /// rounding moves it by thousandths of a yard at most; a triangle the two boxes would not share touches the decal
        /// by less than this at its rim).
        constexpr float kNearYards = 0.02f;

        struct TriBatch
        {
            void* matrix;
            void* vertexList;
            void* normalList;
            float* heightList;
            uint16_t* indices;
            uint16_t* faceIndices;
            uint16_t indexCount, faceCount, minVertex, maxVertex;
            void* def;
        };
        static_assert(sizeof(TriBatch) == 0x24, "World::TriData::Batch");

        /// A placement the box reached: its root then, the box in the root's space, the groups it touches there.
        struct Reach
        {
            uint8_t* def = nullptr;
            const uint8_t* root = nullptr;
            Box local{};
            std::vector<uint32_t> groups;
        };
        struct TriState
        {
            uint32_t status, batches, faceCursor, indexCursor, matrixCount;
        };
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
        struct TriKept
        {
            bool usable = false, result = false;
            Box box{};
            uint32_t frame = 0;
            uint64_t state = 0;
            std::vector<Reach> reach;
            std::vector<TriBatch> batches;        ///< indices / faceIndices: their place in `indices` / `faces`, not pointers
            std::vector<uint16_t> indices, faces;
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

        template <class T>
        T& TriAt(uintptr_t address) { return *reinterpret_cast<T*>(address); }

        TriState ReadTri()
        {
            return {TriAt<uint32_t>(kTriStatus), TriAt<uint32_t>(kTriBatchCount), TriAt<uint32_t>(kTriFaceCursor), TriAt<uint32_t>(kTriIndexCursor),
                    TriAt<uint32_t>(kTriMatrixCount)};
        }

        /// The groups of `root` the box touches, as CMapObj::GetTris tests them (0x007AEF48 to 0x007AEF92).
        void GroupsUnder(const uint8_t* root, const Box& local, std::vector<uint32_t>& out)
        {
            const uint32_t count = *reinterpret_cast<const uint32_t*>(root + mapobj::m_groupInfoCount);
            const uint8_t* info = *reinterpret_cast<const uint8_t* const*>(root + mapobj::m_groupInfo);
            if (!info)
                return;
            for (uint32_t i = 0; i < count; ++i) {
                const float* b = reinterpret_cast<const float*>(info + i * groupinfo::kSize + groupinfo::m_boundingBox); // b.x b.y b.z t.x t.y t.z
                if (local.t.x < b[0] || local.t.y < b[1] || local.t.z < b[2] || local.b.x > b[3] || local.b.y > b[4] || local.b.z > b[5])
                    continue;
                out.push_back(i);
            }
        }

        /// The state of the groups under the box in every reached root: what the kept triangles point into.
        uint64_t GroupsState(const std::vector<Reach>& reach)
        {
            uint64_t h = 1469598103934665603ull;
            const auto mix = [&](uint64_t v) { h = (h ^ v) * 1099511628211ull; };
            for (const Reach& r : reach) {
                const uint8_t* root = *reinterpret_cast<const uint8_t* const*>(r.def + kDefOwner);
                mix(reinterpret_cast<uintptr_t>(root));
                mix(*(r.def + kDefFlags) & 0x20u);
                if (!root || root != r.root)
                    continue;
                mix(*reinterpret_cast<const uint32_t*>(root + mapobj::m_isGroupLoaded) != 0);
                mix(*reinterpret_cast<const uint32_t*>(root + mapobj::m_groupInfoCount));
                mix(*reinterpret_cast<const uint32_t*>(root + mapobj::m_groupInfo));
                if (!*reinterpret_cast<const uint32_t*>(root + mapobj::m_isGroupLoaded))
                    continue;
                const uint8_t* const* groups = reinterpret_cast<const uint8_t* const*>(root + mapobj::m_mapObjGroupArray);
                const uint32_t count = *reinterpret_cast<const uint32_t*>(root + mapobj::m_groupInfoCount);
                for (uint32_t i : r.groups) {
                    if (i >= count) {
                        mix(~0ull);   // a root with fewer groups than when kept: its slot is not read
                        continue;
                    }
                    const uint8_t* group = groups[i];
                    mix(reinterpret_cast<uintptr_t>(group));
                    if (!group)
                        continue;
                    mix((*(group + mapgroup::m_unkLoadedFlag) & 1u) | (*(group + mapgroup::m_flags) & 0x80u));
                    mix(*reinterpret_cast<const uint32_t*>(group + mapgroup::m_vertexList));
                    mix(*reinterpret_cast<const uint32_t*>(group + mapgroup::m_normalList));
                    mix(*reinterpret_cast<const uint32_t*>(group + mapgroup::m_indices));
                }
            }
            return h;
        }

        bool Near(const Box& a, const Box& b)
        {
            const float* x = &a.b.x;
            const float* y = &b.b.x;
            for (int k = 0; k < 6; ++k)
                if (!(std::fabs(x[k] - y[k]) <= kNearYards))
                    return false;
            return true;
        }

        /// What the query appended between `before` and `after`, kept: only map object triangles as GetTrisFromQuery makes
        /// them (the placement's own matrix, no height list, its indices in the pools, no overflow told).
        void Keep(TriKept& kept, const Box& box, bool result, const TriState& before, const TriState& after, std::vector<Reach>&& reach)
        {
            kept.usable = false;
            kept.batches.clear(), kept.indices.clear(), kept.faces.clear();
            if (after.batches < before.batches || after.batches > kTriMaxBatches || after.indexCursor < before.indexCursor ||
                after.faceCursor < before.faceCursor || after.indexCursor > kTriMaxIndices || after.faceCursor > kTriMaxFaces ||
                (after.status & ~before.status) || after.matrixCount != before.matrixCount)
                return;
            const uint16_t* indexPool = reinterpret_cast<const uint16_t*>(kTriIndexPool);
            const uint16_t* facePool = reinterpret_cast<const uint16_t*>(kTriFacePool);
            const TriBatch* batches = reinterpret_cast<const TriBatch*>(kTriBatches);
            for (uint32_t i = before.batches; i < after.batches; ++i) {
                TriBatch b = batches[i];
                bool known = false;
                for (const Reach& r : reach)
                    known = known || (b.def == r.def && b.matrix == r.def + kDefMat);
                if (!known || b.heightList || !b.indices || !b.faceIndices)
                    return;
                const size_t indexAt = static_cast<size_t>(b.indices - indexPool), faceAt = static_cast<size_t>(b.faceIndices - facePool);
                if (indexAt < before.indexCursor || indexAt + b.indexCount > after.indexCursor || faceAt < before.faceCursor ||
                    faceAt + b.faceCount > after.faceCursor)
                    return;
                b.indices = reinterpret_cast<uint16_t*>(indexAt - before.indexCursor);
                b.faceIndices = reinterpret_cast<uint16_t*>(faceAt - before.faceCursor);
                kept.batches.push_back(b);
            }
            kept.indices.assign(indexPool + before.indexCursor, indexPool + after.indexCursor);
            kept.faces.assign(facePool + before.faceCursor, facePool + after.faceCursor);
            kept.reach = std::move(reach);
            kept.state = GroupsState(kept.reach);
            kept.box = box, kept.result = result, kept.frame = g_frame;
            kept.usable = true;
        }

        /// The kept triangles appended to World::TriData as the query appends them; false when its pools have no room
        /// (World::TriData::AllocBatch 0x007C7710 then tells an overflow: left to the client).
        bool Give(const TriKept& kept)
        {
            const TriState now = ReadTri();
            if (now.batches + kept.batches.size() + 1 > kTriMaxBatches || now.indexCursor + kept.indices.size() >= kTriMaxIndices ||
                now.faceCursor + kept.faces.size() >= kTriMaxFaces)
                return false;
            uint16_t* indexPool = reinterpret_cast<uint16_t*>(kTriIndexPool) + now.indexCursor;
            uint16_t* facePool = reinterpret_cast<uint16_t*>(kTriFacePool) + now.faceCursor;
            if (!kept.indices.empty())
                std::memcpy(indexPool, kept.indices.data(), kept.indices.size() * sizeof(uint16_t));
            if (!kept.faces.empty())
                std::memcpy(facePool, kept.faces.data(), kept.faces.size() * sizeof(uint16_t));
            TriBatch* batches = reinterpret_cast<TriBatch*>(kTriBatches) + now.batches;
            for (size_t i = 0; i < kept.batches.size(); ++i) {
                TriBatch b = kept.batches[i];
                b.indices = indexPool + reinterpret_cast<uintptr_t>(b.indices);
                b.faceIndices = facePool + reinterpret_cast<uintptr_t>(b.faceIndices);
                batches[i] = b;
            }
            TriAt<uint32_t>(kTriBatchCount) = now.batches + static_cast<uint32_t>(kept.batches.size());
            TriAt<uint32_t>(kTriIndexCursor) = now.indexCursor + static_cast<uint32_t>(kept.indices.size());
            TriAt<uint32_t>(kTriFaceCursor) = now.faceCursor + static_cast<uint32_t>(kept.faces.size());
            return true;
        }

        uint8_t* First() { return *reinterpret_cast<uint8_t* const*>(kListHead); }
        uint8_t* Next(uint8_t* def) { return *reinterpret_cast<uint8_t* const*>(def + *reinterpret_cast<const int32_t*>(kListLink) + 4); }
        bool End(const uint8_t* def) { return !def || (reinterpret_cast<uintptr_t>(def) & 1); }

        /// Every placement's pointer, root, flags and translation folded: the list as the queries walk it.
        uint64_t Sign(uint64_t& count)
        {
            uint64_t h = 1469598103934665603ull;
            count = 0;
            for (uint8_t* def = First(); !End(def); def = Next(def)) {
                uint32_t v[6];
                v[0] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(def));
                v[1] = *(def + kDefFlags);
                v[2] = *reinterpret_cast<const uint32_t*>(def + kDefOwner);
                std::memcpy(&v[3], def + kDefInvMat + off::C44Matrix::fields::d0, 12);   // its inverse's translation row (d0, d1, d2)
                for (uint32_t x : v)
                    h = (h ^ x) * 1099511628211ull;
                ++count;
            }
            return h;
        }

        /// The client's loop (0x007A6940) over `defs` (null: the whole list), each placement whose bounds the box reaches
        /// recorded in `reached` (when given), with the client's own calls on the same values.
        bool Walk(const Box& box, void* triData, uint32_t flags, const std::vector<uint8_t*>* defs, std::vector<uint8_t*>* reached,
                  uint64_t& walked, std::vector<Reach>* reach = nullptr)
        {
            // The centre and the extents as the client's x87 code makes them (0x007A6971 on): (b + t) * 0.5 kept in a register,
            // the box less it, each stored to a float. The register's precision is the thread's x87 control word: 24 bits
            // (Direct3D's default) rounds the sum and the difference to floats; 53 or 64 bits hold them exactly (two floats'
            // sum and half difference are exact in a double), each rounded once when stored.
            unsigned int x87 = 0, sse = 0;
            __control87_2(0, 0, &x87, &sse);
            const bool single = (x87 & _MCW_PC) == _PC_24;
            Vec3 centre;
            Box extents;
            const float* lo = &box.b.x;
            const float* hi = &box.t.x;
            float* outC = &centre.x;
            float* outB = &extents.b.x;
            float* outT = &extents.t.x;
            for (int a = 0; a < 3; ++a) {
                if (single) {
                    const float cf = (lo[a] + hi[a]) * 0.5f;
                    outC[a] = cf, outB[a] = lo[a] - cf, outT[a] = hi[a] - cf;
                } else {
                    const double cd = (static_cast<double>(lo[a]) + static_cast<double>(hi[a])) * 0.5;
                    outC[a] = static_cast<float>(cd);
                    outB[a] = static_cast<float>(static_cast<double>(lo[a]) - cd);
                    outT[a] = static_cast<float>(static_cast<double>(hi[a]) - cd);
                }
            }
            Box local{};   // zero once before the loop, as the client's
            bool result = false;
            size_t at = 0;
            uint8_t* def = defs ? (defs->empty() ? nullptr : (*defs)[0]) : First();
            while (defs ? at < defs->size() : !End(def)) {
                if (defs)
                    def = (*defs)[at];
                ++walked;
                void* root = *reinterpret_cast<void* const*>(def + kDefOwner);
                if (!(*(def + kDefFlags) & 0x20) && root) {
                    Vec3 localCentre;
                    reinterpret_cast<MulVecMatFn>(off::operator_mul_4C21B0)(&localCentre, &centre, def + kDefInvMat);
                    C33 rotation;
                    reinterpret_cast<C33FromC44Fn>(off::C33Matrix::ctor_4C51B0)(&rotation, nullptr, def + kDefInvMat);
                    reinterpret_cast<TransformFn>(off::CWorldMath::TransformAABox)(&rotation, &extents, &local);
                    local.b.x = local.b.x + localCentre.x, local.b.y = local.b.y + localCentre.y, local.b.z = local.b.z + localCentre.z;
                    local.t.x = local.t.x + localCentre.x, local.t.y = local.t.y + localCentre.y, local.t.z = local.t.z + localCentre.z;
                    if (reinterpret_cast<TestBoundsFn>(off::CMapObj::TestBounds)(root, nullptr, &local)) {
                        if (reached)
                            reached->push_back(def);
                        if (reach) {
                            Reach r;
                            r.def = def, r.root = static_cast<const uint8_t*>(root), r.local = local;
                            GroupsUnder(r.root, local, r.groups);
                            reach->push_back(std::move(r));
                        }
                        result |= reinterpret_cast<GetTrisFn>(off::CMapObj::GetTris)(root, nullptr, &local, flags, triData, def);
                    }
                }
                if (defs)
                    ++at;
                else
                    def = Next(def);
            }
            return result;
        }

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
