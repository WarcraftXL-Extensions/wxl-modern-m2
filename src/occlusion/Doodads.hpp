// SPDX-License-Identifier: GPL-3.0-or-later
// Doodads left out of the frame when the scene (wxl.scene.occlusion of wxl-modern-scene) says their bounds are surely
// hidden behind the terrain and the map objects drawn in the frames before (the scene takes that depth itself, at the end
// of the client's map object groups pass, while boxes are tested): CWorldScene::AddDoodadDefModelToModelScene
// (0x00791CB0), which puts a doodad that passed the client's frustum and distance tests into the model scene for the
// frame, asked first; the world's model pass (CM2Scene::Draw 0 from CGWorldFrame::OnWorldRender) timed; the counters and
// their log line.

#pragma once

#include <cstdint>

struct ModernM2OcclusionSettings;

namespace wxl_modern_m2::occlusion
{
    /// The settings (read again every frame: a change is followed at once) and the hooks. False when a hook is refused.
    bool Install(const ModernM2OcclusionSettings* settings);
    /// A world pass starts (OnWorldRender): the occlusion of the frame is asked for at the first doodad.
    void NewFrame();
    /// The counters of the whole session.
    void Summary();
}
