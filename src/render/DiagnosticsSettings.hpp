// SPDX-License-Identifier: GPL-3.0-or-later
// The settings of the diagnostics: the traces of the fade source, the fog, the depth fade, the ribbons and the
// retail items, and the draw statistics. Read by render and the modules above it.

#pragma once

#include <wxl/Annotate.hpp>

#include <string>

struct WXL_SETTINGS("ModernM2") ModernM2DiagnosticsSettings
{
    /// Debug: comma-separated parts of model file names (any case). For each world batch of those models, one
    /// `fade source decision` line per frame says the model's alpha, whether a unit marked it, the level role and mix,
    /// and whether the Bayer screen door was taken (at most 200 lines a world). Empty: no trace.
    WXL_SETTING() std::string FadeSourceTraceModels = "";
    /// Debug: one log line ("model fog trace") for each case of a world model's batch past 30 yards that the newer
    /// fog's pass does not fog by its depth (drawn after it, or before it writing no depth with the client's fog off)
    /// or that is unlit: the model, its level, pass, blend, material flags, alphas, fog mode, the lighting's fog, sun
    /// and flags, its lighting callback. At most this many lines, and no longer than 5 minutes without a new case; 0:
    /// off. Another value traces afresh. Followed live.
    WXL_SETTING(range(0, 5000), step = 50) int FogTrace = 0;
    /// Debug: comma-separated parts of model file names (any case) whose every batch is traced by FogTrace, at any pass
    /// and distance (e.g. "fog_volume"). Followed live.
    WXL_SETTING() std::string FogTraceModels = "";
    /// Debug: comma-separated parts of model file names (any case) whose blended batches the depth fade tells in the log,
    /// each batch once ("depth fade trace": its effect, material, pass, and whether it was faded or why not); at most 400
    /// lines. Empty: off. Followed live.
    WXL_SETTING() std::string DepthFadeTrace = "";
    /// Debug: the models whose file name holds one of these comma-separated parts (any case) log once a second their first
    /// ribbon's frames drawn, its edges, its alpha and the model's sequence, and each change of sequence (120 lines at
    /// most). Empty: none. Takes effect at once.
    WXL_SETTING() std::string RibbonTrace = "";
    /// With RetailItems, the trace of where a retail item's layers go: who asks its display
    /// (VisibleItem_C::GetDisplayID's caller), AddItem's layers and the component's state, ItemsLoaded's layers to
    /// load, LoadItemComponentTexture's sections; a line each "trace:", at most 256 of a kind. Read at start.
    WXL_SETTING() bool RetailItemsTrace = false;
    /// The log, once a minute ("model draws"), from one frame in eight: the processor time of the world's model draws
    /// part by part (the extensions' links, the client's effect, lighting, material, textures, vertices, programs, the
    /// device's draw with its constants' flush and render states), the rows of constants each draw sends, particles and
    /// ribbons. Nothing drawn changes; its links cost a little on every frame (estimated at 0.1 to 0.3 ms in the city).
    /// Off (the default, a measuring tool): no link. Read at start.
    WXL_SETTING() bool DrawStats = false;
};
