// SPDX-License-Identifier: GPL-3.0-or-later
// DecalQueryCache: a projected batch's query of the map objects under its box made once for its box.
//
// A projected batch (a newer model's projected decal, ProjectedDecals 2, or the client's own) projects its texture onto the
// world under its box through World::ProjectTextureCallback (0x0077F500) -> ProjectTex2dDrawShaderEffect (0x007E3AA0) ->
// ProjectTex2d__QueryWorldTris -> CMap::QueryTris (0x007A6AF0) -> CMap::QueryTrisMapObjDefs (0x007A6940). That walks every
// map object placement of the map (CMap::mapObjDefHash's full list, head 0x00D25440, link offset 0x00D25438), puts the box in
// each one's space (its inverse at +0xB0: the centre through it, the extents through its 3 x 3, CWorldMath::TransformAABox
// 0x007F93D0) and asks CMapObj::TestBounds (0x007AE7E0) of its root (+0xF4; +0x0C flag 0x20 left out), then CMapObj::GetTris
// (0x007AEF00) of those it reaches. DrawStats measured 150 to 230 us a projected batch in that query (1 to 7 batches a frame: up to
// 1.7 ms a frame).
//
// DecalQueryCache: inside a projected batch's draw only (CM2SceneRender::DrawBatchProj 0x00820720), the placements whose
// bounds a box reached are kept for that box (its six floats and the flags, to the bit); the next frames ask TestBounds and
// GetTris of those alone, in the list's order, with the client's own steps (the same calls on the same values): the same
// triangles in the same order, so the same picture. The kept lists are thrown away whenever the map objects' list changes
// (a signature made once a frame from every placement's pointer, root, flags and translation: one added, removed, moved,
// or a root changed), and each is made again after 64 frames (a root whose bounds were not loaded yet when its list was
// made is then found within a second). Off: every placement walked at each projected batch, as the client does. Followed
// at once; the log counts each minute the queries made whole and from a kept list, and their time ("decal query").

#pragma once

namespace wxl_modern_m2::render::decalquery
{
    bool Install();
    void Configure(bool on);
    /// DecalTriangleCache: the map object triangles a projected batch's query gives kept for its decal (its model and
    /// batch) and given back while its box (to 0.02 yd), the groups under it and the placements' list stay as they were;
    /// the log's "decal triangles" line each minute. Followed at once.
    void ConfigureTriangles(bool on);
    /// Each world frame: the map objects' list signed again before the frame's first projected batch.
    void NewFrame();
}
