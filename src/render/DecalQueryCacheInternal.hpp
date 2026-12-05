// SPDX-License-Identifier: GPL-3.0-or-later
// What the units of the decal query share (DecalQueryCache.cpp: the hooks, the kept lists and the log;
// DecalQueryWalk.cpp: the client's walk of the placements; DecalTriangleCache.cpp: the triangles kept for a decal): the
// client's functions and fields, the box, a placement reached, the triangles kept and the frame's count.

#pragma once

#include "wxl/offsets/CMap.hpp"
#include "wxl/offsets/CMapBaseObj.hpp"
#include "wxl/offsets/CMapObjDef.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace wxl_modern_m2::render::decalquery::detail
{
    namespace off = ::wxl::offsets;

    // The client's functions, called by their SDK names: CMap::QueryTrisMapObjDefs (cdecl: box, triData, flags) -> bool;
    // CM2SceneRender::DrawBatchProj (thiscall); operator*(C3Vector, C44Matrix) (operator_mul_4C21B0, cdecl: out, vector,
    // matrix); C33Matrix::operator=(C44Matrix) (ctor_4C51B0, thiscall: matrix); CWorldMath::TransformAABox (cdecl:
    // rotation, box, out); CMapObj::TestBounds (thiscall: box) -> bool; CMapObj::GetTris (thiscall: box, flags, triData,
    // def) -> bool. CMap::mapObjDefHash's full list: its head and the offset of a placement's link.
    inline constexpr uintptr_t kListHead = off::CMap::mapObjDefFullListHead, kListLink = off::CMap::mapObjDefFullListLinkOffset;
    inline constexpr uintptr_t kDefFlags = off::CMapBaseObj::fields::m_flags, kDefMat = off::CMapObjDef::fields::m_mat,
                               kDefInvMat = off::CMapObjDef::fields::m_invMat, kDefOwner = off::CMapObjDef::fields::m_owner;
    /// The boxes kept at most (chosen: a frame's projected batches are a few; moving decals make new boxes).
    inline constexpr size_t kMaxBoxes = 512;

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

    /// The world frame's count, one more at each NewFrame (DecalQueryCache.cpp).
    extern uint32_t g_frame;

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

    /// A box within this of the kept one, on every side, is the same decal standing still (chosen: the camera's
    /// rounding moves it by thousandths of a yard at most; a triangle the two boxes would not share touches the decal
    /// by less than this at its rim).
    inline constexpr float kNearYards = 0.02f;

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

    /// World::TriData's status, batch count, cursors and matrix count (DecalTriangleCache.cpp).
    TriState ReadTri();

    /// The groups of `root` the box touches, as CMapObj::GetTris tests them (0x007AEF48 to 0x007AEF92)
    /// (DecalTriangleCache.cpp).
    void GroupsUnder(const uint8_t* root, const Box& local, std::vector<uint32_t>& out);

    /// The state of the groups under the box in every reached root: what the kept triangles point into
    /// (DecalTriangleCache.cpp).
    uint64_t GroupsState(const std::vector<Reach>& reach);

    /// Whether `a` is within kNearYards of `b` on every side (DecalTriangleCache.cpp).
    bool Near(const Box& a, const Box& b);

    /// What the query appended between `before` and `after`, kept: only map object triangles as GetTrisFromQuery makes
    /// them (the placement's own matrix, no height list, its indices in the pools, no overflow told)
    /// (DecalTriangleCache.cpp).
    void Keep(TriKept& kept, const Box& box, bool result, const TriState& before, const TriState& after, std::vector<Reach>&& reach);

    /// The kept triangles appended to World::TriData as the query appends them; false when its pools have no room
    /// (World::TriData::AllocBatch 0x007C7710 then tells an overflow: left to the client) (DecalTriangleCache.cpp).
    bool Give(const TriKept& kept);

    /// Every placement's pointer, root, flags and translation folded: the list as the queries walk it
    /// (DecalQueryWalk.cpp).
    uint64_t Sign(uint64_t& count);

    /// The client's loop (0x007A6940) over `defs` (null: the whole list), each placement whose bounds the box reaches
    /// recorded in `reached` (when given), with the client's own calls on the same values (DecalQueryWalk.cpp).
    bool Walk(const Box& box, void* triData, uint32_t flags, const std::vector<uint8_t*>* defs, std::vector<uint8_t*>* reached,
              uint64_t& walked, std::vector<Reach>* reach = nullptr);
}
