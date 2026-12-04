// SPDX-License-Identifier: GPL-3.0-or-later
// wxl-modern-m2: newer model files read natively, wide submesh starts, added blend states, a large-buffer range.

#include "ModernM2Settings.settings.hpp"
#include "animate/RetailAnimIds.hpp"
#include "character/looks/LookScript.hpp"
#include "character/looks/Looks.hpp"
#include "lod/FadeSource.hpp"
#include "memory/Arena.hpp"
#include "native/HitTestGuard.hpp"
#include "native/Install.hpp"
#include "occlusion/Doodads.hpp"
#include "render/BlendAdd.hpp"
#include "render/DrawStats.hpp"
#include "render/DecalQueryCache.hpp"
#include "render/DepthFade.hpp"
#include "render/BlendStates.hpp"
#include "render/GroundConform.hpp"
#include "render/SceneStats.hpp"
#include "render/WideIndices.hpp"
#include "wind/Wind.hpp"

#include "wxl/wxl.hpp"

using namespace wxl;

class ModernM2 : public Extension
{
    Settings<ModernM2Settings> settings;
    Listener follow;
    Service<WXL_LuaApi> lua;

    void OnStart() override
    {
        settings.Start();
        wxl_modern_m2::InstallArena(settings->Arena, uint32_t(settings->ArenaMb), settings->ArenaAtStart);
        if (settings->WideIndices && !wxl_modern_m2::InstallWideIndices()) Log::Warn("wide indices: not installed");
        const bool states = wxl_modern_m2::InstallBlendStates();
        if (!states) Log::Warn("blend states: not installed");
        // Always: a newer model's material blend mode past the client's seven reads past its table.
        const bool modes = wxl_modern_m2::InstallBlendModes(states);
        if (!modes) Log::Warn("blend modes: not installed");
        // Before any model loads: a newer particle of blend 7 keeps the blend add state only once its reads are in.
        wxl_modern_m2::render::blendadd::Install(states && modes, settings->ParticleBlendAdd, settings->BlendAddRule);
        wxl_modern_m2::InstallNative(settings.Values());
        // A unit's alpha must be told apart from a doodad's distance fade before the levels list their batches.
        wxl_modern_m2::lod::fadesource::Install();
        wxl_modern_m2::lod::fadesource::ConfigureTrace(settings->FadeSourceTraceModels.c_str());
        // The wind: the physics reads it.
        wxl_modern_m2::wind::Install();
        wxl_modern_m2::native::InstallHitTestGuard(settings->HitTestGuard);
        wxl_modern_m2::occlusion::Install(&settings.Values());
        wxl_modern_m2::render::drawstats::Install(settings->DrawStats);
        wxl_modern_m2::render::scenestats::Configure(settings->DrawStats);
        follow = On(settings.Changed(), [this](const auto&) { wxl_modern_m2::FollowSettings(settings.Values()); });
        // The developer's script functions over wxl.character-look (LookScript), through the core's wxl.lua.
        if (settings->Enabled && settings->LookScript)
            lua.OnReady([](auto& api) { wxl_modern_m2::character::looks::RegisterScript(api); });
    }

    // Once a frame, between the client's own work: the models a changed look has made again (wxl.character-look), the
    // wind's walk and its state.
    void OnUpdate(float dt, uint32_t) override
    {
        wxl_modern_m2::character::looks::Frame();
        wxl_modern_m2::wind::Frame(dt);
        wxl_modern_m2::animate::Frame();
    }

    void OnWorldRender(void* device) override
    {
        wxl_modern_m2::render::depthfade::NewFrame(device);
        wxl_modern_m2::render::groundconform::NewFrame();
        wxl_modern_m2::occlusion::NewFrame();
        wxl_modern_m2::lod::fadesource::NewFrame();
        wxl_modern_m2::render::drawstats::NewFrame();
        wxl_modern_m2::render::decalquery::NewFrame();
    }
    // The ground conform's target and its depth (default pool) before a Reset; the client's own release goes first.
    void OnDeviceLost(void*, void*) override { wxl_modern_m2::render::groundconform::DeviceLost(); }
    void OnWorldEnter(MapId) override { wxl_modern_m2::character::looks::WorldEntered(); }
    void OnWorldLeave(MapId) override
    {
        wxl_modern_m2::occlusion::Summary();
        wxl_modern_m2::lod::fadesource::Summary();
        wxl_modern_m2::animate::Summary("world leave");
        wxl_modern_m2::character::looks::WorldLeft();
        wxl_modern_m2::ArenaSummary("world leave");
    }
};

Export<ModernM2> extension;
