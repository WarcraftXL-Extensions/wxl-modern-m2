// SPDX-License-Identifier: GPL-3.0-or-later
// DrawStats: where the processor time of the world's model draws goes, one frame in eight, logged once a minute
// ("model draws"). Nothing drawn changes.
//
// The world scene's model scene (0x00CD754C) is timed at each CM2Scene::Draw pass (0x00823CB0); inside it, every
// CM2SceneRender::DrawBatch (0x008203B0) and DrawBatchDoodad (0x00820AE0, an instanced run) twice: outermost (every
// extension's detour on it included) and innermost (the client's function alone), and the client's parts of a batch's
// draw at their own innermost link: CShaderEffect::SetCurrent (0x00872F90), CM2SceneRender::SetupLighting (0x0081FB10,
// also outermost: LateFog and the others there), SetupMaterial (0x0081FE90), SetupTextures (0x0081F450), SetBatchVertices
// (0x0081F700), CShaderEffect::SetShaders (0x00873060) and the device's draw (CGxDeviceD3d::Draw 0x006A3620, outermost and
// innermost), and in that draw its constants' flush (IShaderConstantsFlush 0x006A9FE0, with the vertex and pixel rows it
// sends: the dirty range, CGxDevice's minimum and maximum at 0x00C5FFEC / 0x00C5FFE8 and 0x00C5EFE4 / 0x00C5EFE0) and its
// render states' sync (CGxDevice::IRsSync 0x00685B50). The bones are sent inside DrawBatch itself (ShaderConstantsLock /
// Unlock, rows c31 on, 3 a bone) and reach Direct3D in the flush: the rows count them. Particles (DrawParticle 0x008214E0)
// and ribbons (DrawRibbon 0x00820F40) are timed apart.
//
// The time is read with the processor's counter (rdtsc), its rate measured against QueryPerformanceCounter over the minute.
// The measure's own links run on every frame (a jump and a test, measured at some 0.1 to 0.3 ms a frame in the city); off
// (DrawStats 0 at start) none is attached.

#pragma once

namespace wxl_modern_m2::render::drawstats
{
    /// DrawStats: attaches the links (at start only).
    bool Install(bool on);
    /// Each world frame: the frames measured chosen (one in eight).
    void NewFrame();
}
