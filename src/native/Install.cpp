// SPDX-License-Identifier: GPL-3.0-or-later
// The client's model functions replaced whole by the native ones, group by group (low_level).

#include "FixedSettings.hpp"
#include "anim/RetailAnimIds.hpp"
#include "render/DecalQueryCache.hpp"
#include "render/BlendAdd.hpp"
#include "physics/Physics.hpp"
#include "wind/Wind.hpp"
#include "render/DepthFade.hpp"
#include "render/GroundConform.hpp"
#include "render/ParticleScratch.hpp"
#include "render/InstanceLights.hpp"
#include "render/LateFog.hpp"
#include "render/MultiTexture.hpp"
#include "render/RibbonCurve.hpp"
#include "render/TextureMatrices.hpp"
#include "native/RibbonTrace.hpp"
#include "native/Install.hpp"

#include "native/HitTestGuard.hpp"
#include "native/Natives.hpp"
#include "character/looks/CharacterGeosets.hpp"
#include "character/looks/FaceBones.hpp"
#include "character/looks/SkinnedModels.hpp"
#include "character/looks/PlayerModel.hpp"
#include "character/items/RetailItems.hpp"
#include "character/sheet/SkinSheet.hpp"
#include "character/sheet/SheetCompose.hpp"
#include "character/sheet/SlotTextures.hpp"
#include "character/items/BeltBuckles.hpp"
#include "native/Skeletons.hpp"
#include "native/Newer.hpp"
#include "lod/Config.hpp"
#include "lod/Draw.hpp"

#include "wxl/Hook.hpp"
#include "wxl/Log.hpp"
#include "wxl/offsets/CM2Model.hpp"
#include "wxl/offsets/CM2Scene.hpp"
#include "wxl/offsets/CM2Shared.hpp"

namespace wxl_modern_m2
{
    namespace
    {
        template <class H, class F>
        bool Replace(H& hook, const char* name, uintptr_t address, F* with)
        {
            if (hook.Attach(name, address, with))
                return true;
            wxl::Log::Warn("{}: not replaced", name);
            return false;
        }
        // Each replacement is the whole function: the hooks' next links are never called.
        wxl::Hook<decltype(&native::CM2Shared_Load)> g_load;
        wxl::Hook<decltype(&native::CM2Shared_FinishLoading)> g_finishLoading;
        wxl::Hook<decltype(&native::CM2Shared_dtor)> g_dtor;
        wxl::Hook<decltype(&native::CM2Shared_Initialize)> g_initialize;
        wxl::Hook<decltype(&native::CM2Shared_LoadSkinProfile)> g_loadSkin;
        wxl::Hook<decltype(&native::CM2Shared_InitializeSkinProfile)> g_initializeSkin;
        wxl::Hook<decltype(&native::CM2Shared_SubstituteSimpleShaders)> g_simpleShaders;
        wxl::Hook<decltype(&native::CM2Shared_GetEffect_00836C90)> g_batchEffect;
        wxl::Hook<decltype(&native::CM2Shared_GetEffect_00836600)> g_countEffect;
        wxl::Hook<decltype(&native::CM2Model_InitializeLoaded)> g_initializeLoaded;
        wxl::Hook<decltype(&native::CM2Model_AnimateMT)> g_animateMT;
        wxl::Hook<decltype(&native::CM2Model_AnimateST)> g_animateST;
        wxl::Hook<decltype(&native::CM2Model_AnimateParticlesMT)> g_animateParticlesMT;
        wxl::Hook<decltype(&native::CM2Model_AnimateParticleST)> g_animateParticleST;
        wxl::Hook<decltype(&native::CM2Scene_Animate)> g_sceneAnimate;
        wxl::Hook<decltype(&native::CM2Model_ReplaceTexture)> g_replaceTexture;
        wxl::Hook<decltype(&native::CM2Model_ReplaceParticleColor)> g_replaceParticleColor;
        wxl::Hook<decltype(&native::CM2Model_SetPrimaryBoneSequence)> g_primarySequence;
        wxl::Hook<decltype(&native::CM2Model_GetNumGeometryBatches)> g_geometryBatches;
        wxl::Hook<decltype(&native::CM2Model_GetNumCombinableDoodadBatches)> g_combinableBatches;
        wxl::Hook<decltype(&native::CM2Model_GetNumPrimitives)> g_primitives;
        wxl::Hook<decltype(&native::CM2Model_GatherModelBatchesShadowMap)> g_shadowBatches;
        wxl::Hook<decltype(&native::CM2Model_RenderBatchShadowMap)> g_shadowBatchRender;
        wxl::Hook<decltype(&native::CM2Model_SetGeometryVisible)> g_geometryVisible;
        wxl::Hook<decltype(&native::CM2Shared_LoadLowPrioritySequence)> g_loadSequence;
        wxl::Hook<decltype(&native::CM2Shared_FinishLoadingLowPrioritySequence)> g_finishSequence;

        /// The record group: every reader of particles and cameras (CM2Scene::Animate, which also reads the
        /// merged-layer mark, goes in with the load group), and the blend times, or none of them.
        bool InstallRecords()
        {
            namespace off = wxl::offsets;
            return Replace(g_initializeLoaded, "CM2Model::InitializeLoaded", off::CM2Model::InitializeLoaded, &native::CM2Model_InitializeLoaded) &&
                   Replace(g_animateMT, "CM2Model::AnimateMT", off::CM2Model::AnimateMT, &native::CM2Model_AnimateMT) &&
                   Replace(g_animateST, "CM2Model::AnimateST", off::CM2Model::AnimateST, &native::CM2Model_AnimateST) &&
                   Replace(g_animateParticlesMT, "CM2Model::AnimateParticlesMT", off::CM2Model::AnimateParticlesMT,
                           &native::CM2Model_AnimateParticlesMT) &&
                   Replace(g_animateParticleST, "CM2Model::AnimateParticleST", off::CM2Model::AnimateParticleST,
                           &native::CM2Model_AnimateParticleST) &&
                   Replace(g_replaceTexture, "CM2Model::ReplaceTexture", off::CM2Model::ReplaceTexture, &native::CM2Model_ReplaceTexture) &&
                   Replace(g_replaceParticleColor, "CM2Model::ReplaceParticleColor", off::CM2Model::ReplaceParticleColor,
                           &native::CM2Model_ReplaceParticleColor) &&
                   Replace(g_primarySequence, "CM2Model::SetPrimaryBoneSequence", off::CM2Model::SetPrimaryBoneSequence,
                           &native::CM2Model_SetPrimaryBoneSequence);
        }

    }

    namespace
    {
        uint8_t RibbonMode(int v) { return static_cast<uint8_t>(v < 0 ? 0 : v > 2 ? 2 : v); }

        void TellMultiTexture()
        {
            wxl::Log::Info("models: newer particles of several textures {}; newer ribbons' textures past their materials {}",
                           native::g_switches.multiTextureParticles ? "combined as retail (MultiTextureParticles)" : "drawn with their first texture",
                           native::g_switches.ribbonTextures == 0   ? "drawn as the client does, with the materials read past the record (RibbonTextures 0)"
                           : native::g_switches.ribbonTextures == 1 ? "left out (RibbonTextures 1)"
                                                                    : "combined in one pass as retail (RibbonTextures 2)");
        }

        void TellOpaqueRibbons()
        {
            wxl::Log::Info("models: newer ribbons of an opaque material (blend 0) whose texture has an alpha channel {}",
                           native::g_switches.opaqueRibbonsAdditive
                               ? "drawn additive, without writing depth (OpaqueRibbonsAdditive; not confirmed for retail)"
                               : "drawn opaque, as the client draws them (OpaqueRibbonsAdditive off)");
        }

        void TellRuns()
        {
            const int mode = render::instancelights::Runs();
            wxl::Log::Info("models: instanced runs (InstancedRuns {}): {}", mode,
                           mode == 0   ? "none, every combinable batch drawn alone (as the module did since its table was read as one slot)"
                           : mode == 1 ? "the client's own, its table of 251 keys"
                                       : "every batch grouped with the batches of its key (a table of our own, no key lost past 251)");
        }
    }

    static void ConfigurePhysics(const ModernM2Settings& s)
    {
        physics::Config c;
        c.on = s.Physics;
        c.stepHz = s.PhysicsStepHz;
        c.gravity = s.PhysicsGravity;
        c.damping = s.PhysicsDamping;
        c.bodyDamping = s.PhysicsBodyDamping;
        c.restSpring = s.PhysicsRestSpring;
        c.weightless = s.PhysicsWeightless;
        c.idleMotors = s.PhysicsIdleMotors;
        c.maxDistance = float(s.PhysicsDistance);
        c.maxModels = s.PhysicsMaxModels;
        c.resetDistance = s.PhysicsResetDistance;
        c.collisions = s.PhysicsCollisions;
        c.legRadius = s.PhysicsLegRadius;
        c.airDensity = s.PhysicsAirDensity;
        c.runDrag = s.PhysicsRunDrag;
        physics::Configure(c);
        wind::Config w;
        w.on = s.Wind;
        w.speedScale = s.WindSpeedScale;
        w.stormGain = s.WindStormGain;
        w.defaultSettings = s.WindDefaultSettings;
        w.gustWave = s.WindGustWave;
        w.gustWavelength = s.WindGustWavelength;
        w.forceSpeed = s.WindForceSpeed;
        w.forceHeading = s.WindForceHeading;
        wind::Configure(w);
    }

    void FollowSettings(const ModernM2Settings& s)
    {
        ConfigurePhysics(s);
        native::SetHitTestGuard(s.HitTestGuard);
        if (s.Enabled)
            anim::Configure(s.RetailAnimationIds);
        if (render::instancelights::On() != s.MapLightInstances)
        {
            render::instancelights::Configure(s.MapLightInstances);
            wxl::Log::Info("models: instanced runs {}", s.MapLightInstances ? "split by their models' point lights (MapLightInstances)"
                                                                            : "lit by their first model's point lights, as the client draws them");
        }
        if (render::instancelights::Runs() != s.InstancedRuns)
        {
            render::instancelights::ConfigureRuns(s.InstancedRuns);
            TellRuns();
        }
        render::latefog::SetTrace(s.FogTrace);
        render::latefog::SetTraceModels(s.FogTraceModels.c_str());
        render::particlescratch::Configure(s.ParticleScratch);
        render::depthfade::Configure(s.DepthFade, s.DepthFadeScale, s.DepthFadeExponent, s.DepthFadeTrace.c_str());
        render::depthfade::ConfigureModels(s.DepthFadeModels, s.DepthFadeAttached);
        if (native::g_switches.emitterGuard != s.EmitterGuard)
        {
            native::g_switches.emitterGuard = s.EmitterGuard;
            wxl::Log::Info("models: particles without an emitter {}", s.EmitterGuard ? "left out and logged (EmitterGuard)" : "read as the client does");
        }
        if (native::g_switches.refractionParticles != s.RefractionParticles)
        {
            native::g_switches.refractionParticles = s.RefractionParticles;
            wxl::Log::Info("models: refraction particles {}", s.RefractionParticles ? "drawn as plain particles" : "not emitted");
        }
        if (native::g_switches.multiTextureParticles != s.MultiTextureParticles ||
            native::g_switches.ribbonTextures != RibbonMode(s.RibbonTextures))
        {
            native::g_switches.multiTextureParticles = s.MultiTextureParticles;
            native::g_switches.ribbonTextures = RibbonMode(s.RibbonTextures);
            TellMultiTexture();
        }
        native::SetRibbonTrace(s.RibbonTrace.c_str());
        render::ribboncurve::Configure(s.RibbonCurve, s.RibbonCurveSteps);
        if (native::g_switches.opaqueRibbonsAdditive != s.OpaqueRibbonsAdditive)
        {
            native::g_switches.opaqueRibbonsAdditive = s.OpaqueRibbonsAdditive;
            TellOpaqueRibbons();
        }
        render::blendadd::Configure(s.ParticleBlendAdd, s.BlendAddRule);
        if (native::g_switches.addAlphaEffects != s.AddAlphaEffects)
        {
            native::g_switches.addAlphaEffects = s.AddAlphaEffects;
            wxl::Log::Info("models: a newer model's effects 4 and 6 loaded from now drawn {}",
                           s.AddAlphaEffects ? "with retail's Combiners_Mod_AddAlpha (AddAlphaEffects)"
                                             : "with the client's Mod_Add, its alpha adding the second texture's");
        }
        if (native::g_switches.opaqueAlphaEffects != s.OpaqueAlphaEffects)
        {
            native::g_switches.opaqueAlphaEffects = s.OpaqueAlphaEffects;
            wxl::Log::Info("models: a newer model's effect 23 loaded from now drawn {}",
                           s.OpaqueAlphaEffects ? "with retail's Combiners_Opaque_Alpha (OpaqueAlphaEffects)"
                                                : "with the client's fallback, Mod_Mod on its second coordinate set");
        }
        if (native::g_switches.firstSetEffects != s.FirstSetEffects)
        {
            native::g_switches.firstSetEffects = s.FirstSetEffects;
            wxl::Log::Info("models: a newer model's effects 5, 10, 14 and 29 loaded from now drawn {}",
                           s.FirstSetEffects ? "with their second texture on the first coordinate set (FirstSetEffects)"
                                             : "with their second texture on the second coordinate set, as their stand-in's");
        }
        if (native::g_switches.newerLightAttenuation != s.NewerLightAttenuation)
        {
            native::g_switches.newerLightAttenuation = s.NewerLightAttenuation;
            wxl::Log::Info("models: a newer model's point lights reach {}",
                           s.NewerLightAttenuation ? "as far as their file says, 1 / (1 + (d / m)^2), m the middle of its attenuation start and end (NewerLightAttenuation; curve not confirmed)"
                                                   : "as the client's, 1 / (0.7 d + 0.03 d^2), whatever their file says");
        }
        if (native::g_switches.ribbonEdges != s.RibbonEdges)
        {
            native::g_switches.ribbonEdges = s.RibbonEdges;
            wxl::Log::Info("models: newer ribbons loaded from now {}",
                           s.RibbonEdges ? "emit at least 8 edges a life" : "emit at their record's rate");
        }
        character::SetForcedChoices(s.ForcedChoices.c_str());
        character::looks::Configure(character::On() && s.CharacterLooks, s.LookModelRebuild);
        static std::string s_hidden;
        if (s_hidden != s.HideModels)
        {
            s_hidden = s.HideModels;
            native::SetHiddenModels(s_hidden.c_str());
            if (s_hidden.empty())
                wxl::Log::Info("models: HideModels empty: every model drawn");
        }
        if (native::g_switches.unitAlphaBlend != s.InvisibilityFadeBlend)
        {
            native::g_switches.unitAlphaBlend = s.InvisibilityFadeBlend;
            wxl::Log::Info("fade source: a unit's alpha drawn {}", s.InvisibilityFadeBlend ? "blended, not screen-doored"
                                                                                         : "screen-doored as before (InvisibilityFadeBlend off)");
        }
        if (native::g_switches.hideFadeEffects == s.HideFadeEffects)
            return;
        native::g_switches.hideFadeEffects = s.HideFadeEffects;
        wxl::Log::Info("models: edge-fade and depth-fade batches {}", s.HideFadeEffects ? "not drawn" : "drawn with the client's fallback");
    }

    void InstallNative(const ModernM2Settings& s)
    {
        namespace off = wxl::offsets;
        if (!s.Enabled)
            return;
        native::g_switches.wideIndices = s.WideIndices;
        ConfigurePhysics(s);
        native::g_switches.hideFadeEffects = s.HideFadeEffects;
        native::g_switches.unitAlphaBlend = s.InvisibilityFadeBlend;
        native::g_switches.legacyEdgeFade = true;
        native::g_switches.projectedDecals = static_cast<uint8_t>(fixed::kProjectedDecals);
        native::g_switches.refractionParticles = s.RefractionParticles;
        native::g_switches.multiTextureParticles = s.MultiTextureParticles;
        native::g_switches.ribbonTextures = RibbonMode(s.RibbonTextures);
        native::g_switches.ribbonEdges = s.RibbonEdges;
        native::g_switches.opaqueRibbonsAdditive = s.OpaqueRibbonsAdditive;
        TellOpaqueRibbons();
        native::SetRibbonTrace(s.RibbonTrace.c_str());
        native::g_switches.emitterGuard = s.EmitterGuard;
        native::SetHiddenModels(s.HideModels.c_str());
        native::g_switches.splitPalettes = s.SplitPalettes;
        native::g_switches.addAlphaEffects = s.AddAlphaEffects;
        native::g_switches.opaqueAlphaEffects = s.OpaqueAlphaEffects;
        native::g_switches.firstSetEffects = s.FirstSetEffects;
        native::g_switches.newerLightAttenuation = s.NewerLightAttenuation;
        // The record readers go in first: a newer model with particles or cameras loads only once they are in.
        native::g_switches.records = InstallRecords();
        if (!native::g_switches.records)
            wxl::Log::Warn("models: the record readers are not all in: newer models with particles or cameras stay unread");
        // The load group goes together: a model the native load reads is only freed, parsed and drawn by natives.
        const bool all =
            Replace(g_dtor, "CM2Shared::~CM2Shared", off::CM2Shared::CancelAllDeferredSequences::CM2Shared::dtor, &native::CM2Shared_dtor) &&
            Replace(g_finishLoading, "CM2Shared::FinishLoading", off::CM2Shared::FinishLoading, &native::CM2Shared_FinishLoading) &&
            Replace(g_initialize, "CM2Shared::Initialize", off::CM2Shared::Initialize, &native::CM2Shared_Initialize) &&
            Replace(g_loadSkin, "CM2Shared::LoadSkinProfile", off::CM2Shared::LoadSkinProfile, &native::CM2Shared_LoadSkinProfile) &&
            Replace(g_initializeSkin, "CM2Shared::InitializeSkinProfile", off::CM2Shared::InitializeSkinProfile,
                    &native::CM2Shared_InitializeSkinProfile) &&
            Replace(g_simpleShaders, "CM2Shared::SubstituteSimpleShaders", off::CM2Shared::SubstituteSimpleShaders,
                    &native::CM2Shared_SubstituteSimpleShaders) &&
            Replace(g_batchEffect, "CM2Shared::GetEffect (batch)", off::CM2Shared::GetEffect_836C90, &native::CM2Shared_GetEffect_00836C90) &&
            Replace(g_countEffect, "CM2Shared::GetEffect (count)", off::CM2Shared::GetEffect, &native::CM2Shared_GetEffect_00836600) &&
            // Every reader of the merged-layer mark: a newer model's effect 0 drawn, counted and shadowed.
            Replace(g_sceneAnimate, "CM2Scene::Animate", off::CM2Scene::Animate, &native::CM2Scene_Animate) &&
            Replace(g_geometryBatches, "CM2Model::GetNumGeometryBatches", off::CM2Model::GetNumGeometryBatches,
                    &native::CM2Model_GetNumGeometryBatches) &&
            Replace(g_combinableBatches, "CM2Model::GetNumCombinableDoodadBatches", off::CM2Model::GetNumCombinableDoodadBatches,
                    &native::CM2Model_GetNumCombinableDoodadBatches) &&
            Replace(g_primitives, "CM2Model::GetNumPrimitives", off::CM2Model::GetNumPrimitives, &native::CM2Model_GetNumPrimitives) &&
            Replace(g_shadowBatches, "CM2Model::GatherModelBatchesShadowMap", off::CM2Model::GatherModelBatchesShadowMap,
                    &native::CM2Model_GatherModelBatchesShadowMap) &&
            Replace(g_shadowBatchRender, "CM2Model::RenderBatchShadowMap", off::CM2Model::RenderBatchShadowMap,
                    &native::CM2Model_RenderBatchShadowMap);
        // Skeleton files (SKID) read with their model; streamed sequences' key files (.anim) named by AFID and parsed
        // from their chunks, through the natives of the client's two sequence functions (or none: such models refused).
        native::g_switches.skeletons = true;
        native::g_switches.streamedSequences =
            all &&
            Replace(g_loadSequence, "CM2Shared::LoadLowPrioritySequence", off::CM2Shared::CancelAllDeferredSequences::CM2Shared::LoadLowPrioritySequence,
                    &native::CM2Shared_LoadLowPrioritySequence) &&
            Replace(g_finishSequence, "CM2Shared::FinishLoadingLowPrioritySequence", off::CM2Shared::FinishLoadingLowPrioritySequence,
                    &native::CM2Shared_FinishLoadingLowPrioritySequence);
        native::g_switches.skeletonParents = s.SkeletonParents;
        native::g_switches.skeletonParentPivots = s.SkeletonParentPivots;
        wxl::Log::Info("models: chunked models' skeleton files (SKID) {}; their streamed sequences (.anim by AFID) {}; a "
                       "skeleton's parent (SKPD) {}",
                       native::g_switches.skeletons ? "read with them (Skeletons)" : "not read: such models are not loaded",
                       native::g_switches.streamedSequences ? "read when first played (StreamedSequences)" : "not read: such models are not loaded",
                       native::g_switches.skeletonParents
                           ? "read with it, the sequences its skeleton leaves to it played on the parent's keys (SkeletonParents)"
                           : "not read: such a model plays its own skeleton's sequences alone");
        // A unit's animation past 505 its model has kept (anim/RetailAnimIds.hpp): the hooks go in whatever the setting,
        // which is followed live.
        anim::Install(s.RetailAnimationIds);
        // A newer section's geoset id read as its 16 low bits, before any newer model loads.
        const bool geosets = all && Replace(g_geometryVisible, "CM2Model::SetGeometryVisible", off::CM2Model::SetGeometryVisible,
                                            &native::CM2Model_SetGeometryVisible);
        // The load last: no newer model is read unless everything that handles one is in.
        const bool loaded = all && geosets && Replace(g_load, "CM2Shared::Load", off::CM2Shared::Load, &native::CM2Shared_Load);
        // Retail character models' geosets decided where the client decides a character's (character/looks/CharacterGeosets.hpp).
        character::Configure(s.RetailCharacters, s.RetailCharacterTextures, true);
        character::ConfigureLooks(s.RetailNpcLooks, s.RetailHdFallback, s.RetailHdFallbackHideCustom);
        character::ConfigureRaces(s.RetailRaceNpcs);
        character::face::Configure(s.RetailCharacters && s.RetailFaceBones);
        character::skinned::Configure(s.RetailCharacters && s.RetailSkinnedModels);
        character::face::ConfigureCopies(s.RetailCopyLooks);
        character::ConfigureItemGeosets(s.RetailItemGeosetChanges);
        character::ConfigureConditionalModels(s.RetailConditionalModels);
        character::ConfigureFixes(true, true);
        character::slots::Configure(true, static_cast<uint32_t>(fixed::kRetailSlotLayersMax));
        character::SetForcedChoices(s.ForcedChoices.c_str());
        // The lists other modules set (character/looks/Looks.hpp), before the hooks that tell a unit's component its player.
        character::looks::Configure(loaded && s.RetailCharacters && s.CharacterLooks, s.LookModelRebuild);
        if (loaded && !character::Install())
        {
            character::Configure(false, false, false);
            character::looks::Configure(false, s.LookModelRebuild);
            character::face::Configure(false);
            character::skinned::Configure(false);
            wxl::Log::Warn("models: CCharacterComponent::GeosRenderPrep or ApplyMonsterGeosets not replaced: retail characters show the client's geosets");
        }
        // The retail player model and its skin sheet (character/looks/PlayerModel.hpp, character/sheet/SkinSheet.hpp).
        character::skin::Configure({s.PlayerHdSheet, uint32_t(s.PlayerHdSheetActiveFormat), uint32_t(s.PlayerHdSheetOtherFormat),
                                    uint32_t(s.PlayerHdSheetDivisor), uint32_t(s.PlayerHdFileCacheMb), s.PlayerHdSheetShare,
                                    uint32_t(std::max(s.PlayerHdSheetCacheMb, 0))});
        character::skin::ConfigureKeepHidden(true);
        character::sheet::ConfigureOverlay(s.RetailSkinOverlay);
        const bool sheets = loaded && character::On() && s.PlayerHdSheet && character::skin::Install();
        if (s.PlayerHdSheet && !sheets)
            wxl::Log::Warn("models: the skin sheet compositor is not in: retail characters keep the client's sheet");
        // A mirror image of a race of no CharSections row (the Kul Tirans): its bytes and its component, its sheet the
        // compositor's.
        const bool composedRaces = character::ConfigureComposedRaces(sheets && s.RetailRaceComposed);
        wxl::Log::Info("models: a character of a race of no CharSections row whose skin is not baked (a mirror image) {}",
                       composedRaces ? "keeps its appearance bytes (ChrCustomizationConversion's values) and is composed as a retail "
                                       "character (RetailRaceComposed)"
                                     : "is the client's: its bytes put to 0, its component left as its constructor made it");
        character::player::Configure(sheets ? uint32_t(s.PlayerHdModel) : 0u);
        const bool players = sheets && s.PlayerHdModel && character::player::Install();
        if (s.PlayerHdModel && !players)
            wxl::Log::Warn("models: the retail player model is not in (it needs PlayerHdSheet): players keep their display");
        // A retail belt's buckle: its textures past the object skin and its group 18 (character/items/BeltBuckles.hpp), a
        // body model of ModelType 0 skinned to the character drawn as a collection, set before items::Install lays the
        // buckles.
        character::items::buckles::Configure(s.RetailBuckleTextures, s.RetailBuckleGeosets, s.RetailSkinnedAttachedModels);
        // Worn items drawn with their retail appearance (character/items/RetailItems.hpp): on the bodies of the retail
        // characters (it needs RetailCharacters for their geosets).
        character::items::Configure({loaded && character::On() && s.RetailItems, s.RetailItemsByDisplay, uint32_t(s.RetailCreationOutfit), s.RetailItemsNpcWeapons, s.RetailItemsTrace,
                                      true, true, true, true, true, s.RetailItemsIconOnlyRows, s.RetailItemsVisualsFromRetail,
                                      s.RetailCapesOwnSkeleton, s.RetailItemsHandRows,
                                      uint32_t(s.RetailCapesAnimations), s.RetailItemsOwnTextures, s.RetailItemsAttachedParticleColor});
        if (loaded && character::On() && s.RetailItems)
            character::items::Install();
        // The service is published whatever the settings: off, it refuses the lists.
        if (loaded)
            character::looks::Install();
        static const char* const kFormats[] = {"A8R8G8B8", "DXT1", "DXT5"};
        wxl::Log::Info("models: players {}; retail characters' skin sheets {}",
                       !players ? "drawn by their display" : s.PlayerHdModel == 1 ? "drawn by their race's retail model: the active player and the selection screens (PlayerHdModel 1)"
                                                                                   : "drawn by their race's retail model (PlayerHdModel 2)",
                       sheets ? ("composed on a worker at their layout's size / " + std::to_string(s.PlayerHdSheetDivisor) + ", the active player's " +
                                 kFormats[std::clamp(s.PlayerHdSheetActiveFormat, 0, 2)] + ", the others' " + kFormats[std::clamp(s.PlayerHdSheetOtherFormat, 0, 2)] +
                                 " (PlayerHdSheet); " +
                                 (character::skin::Shares() ? "every sheet but the active player's shared by its request, one composition and one texture "
                                                              "for all the components of the same look and outfit, those no component shows kept up to " +
                                                                  std::to_string(s.PlayerHdSheetCacheMb) + " MiB (PlayerHdSheetShare, PlayerHdSheetCacheMb); "
                                                            : std::string("one sheet per component (PlayerHdSheetShare off); ")) +
                                 "their overlay layers (BlendMode 6) " +
                                 (s.RetailSkinOverlay ? "as the retail compositor's, the skin below deciding (RetailSkinOverlay)"
                                                      : "as the plain reading, the layer deciding (RetailSkinOverlay off)"))
                                    .c_str()
                              : "the client's");
        wxl::Log::Info("models: retail character models (a ChrModel of wxl.appearance) {}",
                       character::On() ? (s.RetailCharacterTextures ? "show the geosets and the hair, eye and jewelry textures of their customization recipe (RetailCharacters, RetailCharacterTextures)"
                                                                     : "show the geosets of their customization recipe (RetailCharacters)")
                                       : "show the client's geosets");
        wxl::Log::Info("models: retail characters' faces {}",
                       character::On() && character::face::On()
                           ? "take their Face choice's bone set (ChrCustomizationBoneSet of wxl.appearance, a .bone file) as their bones' "
                             "procedural transforms (RetailFaceBones)"
                           : "keep their model's rest shape (RetailFaceBones off, or no retail characters)");
        wxl::Log::Info("models: retail characters' skinned models (ChrCustomizationSkinnedModel: collection files) {}",
                       character::On() && character::skinned::On()
                           ? "are attached at their character's root and follow its bones by name (RetailSkinnedModels)"
                           : "are not drawn (RetailSkinnedModels off, or no retail characters)");
        if (loaded)
            wxl::Log::Info("models: chunked models (MD21, 272-274) read natively");
        else
            wxl::Log::Warn("models: the native model load is not in: chunked models stay unread");
        // Particles and ribbons of several textures (render/MultiTexture.hpp).
        if (loaded && !render::multitexture::Install())
            wxl::Log::Warn("models: the particle and ribbon draws are not all followed: particles and ribbons of several textures draw their first texture");
        TellMultiTexture();
        // Ribbons drawn as a cubic between each two edges (render/RibbonCurve.hpp), through the multi-texture link on
        // CM2SceneRender::DrawRibbon.
        if (loaded && !render::ribboncurve::Install())
            wxl::Log::Warn("models: CRibbonEmitter::Render not followed: ribbons drawn with straight chords, as the client draws them");
        render::ribboncurve::Configure(s.RibbonCurve, s.RibbonCurveSteps);
        // A projected batch's map object query made once for its box (render/DecalQueryCache.hpp).
        render::decalquery::Configure(true);
        render::decalquery::ConfigureTriangles(true);
        if (!render::decalquery::Install())
            wxl::Log::Warn("models: the projected batches' map object query not followed: every placement walked, as the client does");
        // The blended batches faded where they near the world's depth (render/DepthFade.hpp), any model's.
        render::depthfade::Configure(s.DepthFade, s.DepthFadeScale, s.DepthFadeExponent, s.DepthFadeTrace.c_str());
        render::depthfade::ConfigureModels(s.DepthFadeModels, s.DepthFadeAttached);
        render::depthfade::Install();
        // Flat spell sheets laid over the ground's relief (render/GroundConform.hpp), through the same batch draw.
        render::groundconform::Configure(true, fixed::kGroundConformFlatness, fixed::kGroundConformReach, fixed::kGroundConformResolution);
        render::groundconform::Install();
        // A batch of three textures or more given two texture matrices, the client's programs' (render/TextureMatrices.hpp).
        render::texturematrices::Configure(true);
        render::texturematrices::ConfigureLayers(true);
        if (loaded)
            render::texturematrices::Install();
        // Particle vertices built in ordinary memory (render/ParticleScratch.hpp).
        render::particlescratch::Configure(s.ParticleScratch);
        if (!render::particlescratch::Install())
            wxl::Log::Warn("models: the particle vertex writer not followed: particles built in the device's buffer, as the client does");
        wxl::Log::Info("models: newer ribbons {}", s.RibbonEdges ? "emit at least 8 edges a life (RibbonEdges)" : "emit at their record's rate");
        // Their distance skins, drawn through the client's batch draw (lod/Draw.cpp) and listed by the native scene animate.
        lod::Configure(s, loaded && lod::InstallDraw());
        // The world's mesh draws counted and traced (render/LateFog.hpp).
        render::latefog::SetTrace(s.FogTrace);
        render::latefog::SetTraceModels(s.FogTraceModels.c_str());
        native::g_switches.ditherFade = true;
        wxl::Log::Info("models: opaque batches faded by their model's alpha drawn opaque, screen-door, before the fog passes");
        // Instanced doodads lit by their own point lights (render/InstanceLights.hpp), counted at their draw.
        render::instancelights::Configure(s.MapLightInstances);
        render::instancelights::ConfigureRuns(s.InstancedRuns);
        TellRuns();
        if (!render::instancelights::Install())
            wxl::Log::Warn("models: CM2SceneRender::DrawBatchDoodad not observed: the instanced runs' lights not counted");
        wxl::Log::Info("models: instanced runs {}", s.MapLightInstances ? "split by their models' point lights (MapLightInstances)"
                                                                        : "lit by their first model's point lights, as the client draws them");
    }
}
