// SPDX-License-Identifier: GPL-3.0-or-later
// What wxl-modern-m2 turns on. Read once at start: a change takes effect on the next launch.

#pragma once

#include <wxl/Annotate.hpp>

#include <string>

struct WXL_SETTINGS("ModernM2") ModernM2Settings
{
    /// The wxl.m2arena service gives large model buffers out of an address range of its own, reserved for the first
    /// buffer asked of it. Nothing in this extension asks: without a consumer of the service nothing is reserved.
    /// Off: the service gives no buffer.
    WXL_SETTING() bool Arena = true;
    /// The size of that range, in MB.
    WXL_SETTING(range(64, 2048), step = 64) int ArenaMb = 128;
    /// Reserve that range at start, before the world's loads break the address space up, rather than for the first
    /// buffer asked: ArenaMb of the 32-bit address space held from the start, used or not. Needs Arena.
    WXL_SETTING() bool ArenaAtStart = false;
    /// Read a submesh's triangle start as (level << 16) | indexStart, and draw models past 65535
    /// vertices one submesh window at a time.
    WXL_SETTING() bool WideIndices = true;
    /// Read newer model files natively. Off: the client's own model functions only.
    WXL_SETTING() bool Enabled = true;
    /// Chunked models' batches of edge-fade and depth-fade effects (fog volumes, soft glows) left undrawn. Off: drawn
    /// with the edge fade of the model's EDGF chunk. Takes effect at once.
    WXL_SETTING() bool HideFadeEffects = false;
    /// A unit's alpha (an invisibility aura, its fade in and out) drawn with the client's own alpha blending instead of
    /// the levels' Bayer screen door: the model fades as a whole rather than turning into small dots. The levels'
    /// cross-fade, and a doodad's fade by size and distance, keep their screen door. Off: the old screen door for every
    /// model alpha (for comparison). Followed live; the log's "fade source" line says what was drawn either way.
    WXL_SETTING() bool InvisibilityFadeBlend = true;
    /// Debug: comma-separated parts of model file names (any case). For each world batch of those models, one
    /// `fade source decision` line per frame says the model's alpha, whether a unit marked it, the level role and mix,
    /// and whether the Bayer screen door was taken (at most 200 lines a world). Empty: no trace.
    WXL_SETTING() std::string FadeSourceTraceModels = "";
    /// Instanced doodads (the client draws a run of the same model's batches in one call, lit by the run's first model's
    /// point lights and sun) grouped only with models lit by the same point lights and the same sun (its direction, the
    /// interior and shadow flags): every model of a run lit by its own, the map's lights near it included (a level of
    /// detail's models combine the most). Fewer models a run, more draws. Off: the client's runs. Followed live.
    WXL_SETTING() bool MapLightInstances = true;
    /// The instanced runs themselves: the copies of one model's batch the client draws in one call (CM2SceneRender::
    /// DrawBatchDoodad) instead of one call each. 0: none, every batch drawn alone (the client's table of 251 keys read
    /// as one slot; "0.0 instanced runs a frame" in the log). 1: the client's own table of 251 keys (a city holds more:
    /// the keys past them draw alone, and each batch walks the full table). 2: every batch finds the batches of its key
    /// (a table of our own): the client's runs and those its table had no room for. The same pixels at 0, 1 and 2;
    /// fewer draws at 1 and 2 ("model scene" and "model draws" in the log). Followed live.
    WXL_SETTING(range(0, 2), step = 1) int InstancedRuns = 2;
    /// Debug: one log line ("model fog trace") for each case of a world model's batch past 30 yards that the newer
    /// fog's pass does not fog by its depth (drawn after it, or before it writing no depth with the client's fog off)
    /// or that is unlit: the model, its level, pass, blend, material flags, alphas, fog mode, the lighting's fog, sun
    /// and flags, its lighting callback. At most this many lines, and no longer than 5 minutes without a new case; 0:
    /// off. Another value traces afresh. Followed live.
    WXL_SETTING(range(0, 5000), step = 50) int FogTrace = 0;
    /// Debug: comma-separated parts of model file names (any case) whose every batch is traced by FogTrace, at any pass
    /// and distance (e.g. "fog_volume"). Followed live.
    WXL_SETTING() std::string FogTraceModels = "";
    /// Retail's depth fade on the world's blended model batches that write no depth (spell effects, glows, smoke): a
    /// batch fades where it nears what is drawn behind it (terrain, map objects, opaque models) instead of being cut along
    /// a hard line where it enters them, as retail's model programs fade it. Reads the world's depth from
    /// wxl-modern-scene (wxl.scene; nothing without it, or with multisampling). Off: cut as the client draws it. Followed
    /// live; the log's "depth fade" line counts the batches and the processor time each minute.
    WXL_SETTING() bool DepthFade = true;
    /// The depth fade's steepness, per yard: the batch is whole from 1 / DepthFadeScale yards in front of what is
    /// behind it (1: one yard). Retail's value is chosen by its processor code and is not confirmed. Followed live.
    WXL_SETTING(range(0.1, 10), step = 0.1) float DepthFadeScale = 1.0f;
    /// The depth fade's curve: 1 a straight ramp, above 1 a fade that stays faint longer, under 1 one that comes back
    /// sooner (retail's exponent, not confirmed, as DepthFadeScale). Followed live.
    WXL_SETTING(range(0.25, 4), step = 0.05) float DepthFadeExponent = 1.0f;
    /// The models whose blended batches DepthFade fades, by the first folder of their file: 0 every world model (worn
    /// items too: a glowing blade then fades in front of the body or a wall behind it); 1 spell effects (spells\),
    /// particle models (particles\) and the world's doodads (world\); 2 spell effects and particle models only. No
    /// field of the data tells apart the batches retail fades: the batch and material flags of worn items and spell
    /// effects are the same, so this choice of models is an approximation. Followed live.
    WXL_SETTING(range(0, 2), step = 1) int DepthFadeModels = 1;
    /// DepthFade on models attached to another too (a unit's spell auras and hand glows, of the kinds DepthFadeModels
    /// keeps). Off: only the models standing on their own (ground effects, doodads). Followed live.
    WXL_SETTING() bool DepthFadeAttached = true;
    /// Debug: comma-separated parts of model file names (any case) whose blended batches the depth fade tells in the log,
    /// each batch once ("depth fade trace": its effect, material, pass, and whether it was faded or why not); at most 400
    /// lines. Empty: off. Followed live.
    WXL_SETTING() std::string DepthFadeTrace = "";
    /// Newer models' refraction particles (a particle record's flag 0x100000 without multi-texture: the ripples and mist
    /// at the foot of waterfalls, splashes, vents) drawn as the client's plain particles. Retail draws them with a
    /// refraction program that bends the scene behind each quad by its texture, a distortion map (red the pattern, green
    /// and blue full, alpha full), never as colours; drawn plain they are flat cyan squares with sharp edges. Off: not
    /// emitted (the client has no refraction program). Takes effect at once.
    WXL_SETTING() bool RefractionParticles = false;
    /// Newer models' particles of several textures (a record's flag 0x10000000: two or three textures, smoke and flames
    /// broken up by a mask, the masks scrolling): on, their textures multiplied as retail combines them (12.1.7
    /// particle_3colortex_3alphatex: colour t0 t1 (t2) times 2 or 4, alpha t0 t1 t2 times 2 or 4), each mask at its own
    /// scale and drift; off, their first texture alone, as before. Takes effect at once.
    WXL_SETTING() bool MultiTextureParticles = true;
    /// Newer models' ribbons that name more textures than materials (light trails: three textures, one material): 0 as
    /// the client draws them, one pass a texture, the passes past the materials taking a material read past the record
    /// (opaque, lit: grey bands); 1 only the passes with a material (the first texture); 2 their textures multiplied in
    /// one pass as retail's ribbons (12.1.7 gpuribbon: t0 t1 t2 colour times 4), with the record's life when shorter than
    /// the client's 0.25 s. 0 and 1 take effect for the models loaded after; 2 and 1 swap at once.
    WXL_SETTING(range(0, 2), step = 1) int RibbonTextures = 2;
    /// Newer models' ribbons emit at least 8 edges a life: the client drops a ribbon's edges whole once older than their
    /// life and draws nothing while none is left, so a record of fewer edges a second than its life holds (light trails:
    /// 3 a second for 0.15 s) is drawn a part of the time only, a trail that blinks; retail draws its trails whole. Off:
    /// the record's rate. For the models loaded after the change.
    WXL_SETTING() bool RibbonEdges = true;
    /// Ribbons drawn as retail draws them, a cubic between each two edges cut into RibbonCurveSteps points (12.1.7
    /// vertex\gpuribbon.bls: a cubic polynomial of each side a segment, its colour and coordinates read linearly
    /// between the two edges), instead of the client's straight chords (a fast trail, 12 edges a second, bent at each
    /// edge). The cubic's tangents are Catmull-Rom over the edges' ages (not confirmed: retail makes its polynomials on
    /// its CPU). 0 the client's chords, 1 newer models' ribbons, 2 every ribbon. Takes effect at once.
    WXL_SETTING(range(0, 2), step = 1) int RibbonCurve = 1;
    /// The points a ribbon's curve takes between two edges (RibbonCurve). Retail's count (cb1[0].y of gpuribbon) is set
    /// by its CPU and is not confirmed. Takes effect at once.
    WXL_SETTING(range(1, 16), step = 1) int RibbonCurveSteps = 4;
    /// Newer models' ribbons of an opaque material (blend 0) whose texture has an alpha channel drawn additive, without
    /// writing depth (the client draws blend 0 opaque: the frostbolt missile's ribbonne1_white.blp, black where its
    /// alpha is 0, made a solid band with black edges). The texture's colour follows its alpha (black under alpha 0):
    /// added, it leaves neither edge nor band. Not confirmed: what retail does (gpuribbon has no alpha test; the one
    /// blend 0 ribbon of the 12.1.7 spells). Off: the client's opaque draw. Takes effect at once.
    WXL_SETTING() bool OpaqueRibbonsAdditive = true;
    /// Newer models' particles of blend 7 (sparks, embers, flares of retail's spells and armours) drawn as retail's
    /// blend add, One + InvSrcAlpha: the texture's colour added and its alpha darkening what is behind, the same blend
    /// as the materials' mode 7 (the documented particle blend table; the client's particle switch maps 0..6 as the
    /// materials'). Off: as the client's additive, SrcAlpha + One, as before. Takes effect at once.
    WXL_SETTING() bool ParticleBlendAdd = true;
    /// Blend 7 (newer materials and particles) drawn as retail draws it: no alpha test (the client tests at 1/255 and
    /// cuts off the glow its alpha 0 adds; retail's particle_mod and combiners_mod test none outside alpha keys),
    /// fogged toward black (the client read past its fog table: unfogged; retail fogs colour (1 - f) + alpha f fog, an
    /// approximation), and a fading model's particles of blend 7 dimmed with it (the blend factor; retail multiplies
    /// their colour by its fades; not confirmed: that the model's alpha is one). Off: as the client read it. Takes
    /// effect at once.
    WXL_SETTING() bool BlendAddRule = true;
    /// Debug: the models whose file name holds one of these comma-separated parts (any case) log once a second their first
    /// ribbon's frames drawn, its edges, its alpha and the model's sequence, and each change of sequence (120 lines at
    /// most). Empty: none. Takes effect at once.
    WXL_SETTING() std::string RibbonTrace = "";
    /// Debug: the models whose file name holds one of these comma-separated parts (any case) are not drawn, to tell
    /// which model draws what (e.g. "ripple01_misty,fog_volume"). Each one left out is logged once. Empty: none. Takes
    /// effect at once.
    WXL_SETTING() std::string HideModels = "";
    /// The mouse's sphere test of the models (CM2Scene::SphereTestModels) leaves out a model whose shared data cannot
    /// answer it (no sequences, its data unreadable or not an MD20 block), each one logged with what its shared model
    /// holds. Off: every model read as the client does, and such a model ends the game. Takes effect at once.
    WXL_SETTING() bool HitTestGuard = true;
    /// A loaded model's particle found with no emitter (its instance block not what its shared data says) left out of
    /// the animation and the draw, the first 16 logged with what the model and its shared model hold. Off: read as the
    /// client does, and such a model ends the game (CParticleEmitter2::HasLiveParticles on null). Takes effect at once.
    WXL_SETTING() bool EmitterGuard = true;
    /// Chunked models' skin sections with more bones than the device draws at once split at load into parts
    /// that fit, drawn in turn. Off: such models are not loaded.
    WXL_SETTING() bool SplitPalettes = true;
    /// Retail character models (the ChrModel wxl.appearance pairs with a race and sex, a chunked model) show the
    /// geosets of their customization recipe: the client's appearance bytes made retail choices
    /// (ChrCustomizationConversion), each option without one given its first choice; their equipment then as the
    /// client sets it. Off: the client's geosets (0 to 2000 only). Read at start.
    WXL_SETTING() bool RetailCharacters = true;
    /// With RetailCharacters, a retail character's texture slots its component leaves empty (hair, eyes, jewelry:
    /// every slot but the skin sheet) given their recipe's texture (ChrCustomizationMaterial, TextureFileData). Off:
    /// left white. Read at start.
    WXL_SETTING() bool RetailCharacterTextures = true;
    /// With RetailCharacters, an NPC whose extra row names its look (CreatureDisplayInfoOption, wxl.appearance) takes
    /// those choices as they are, the options they leave out resolved as a character's. Off: its choices from the
    /// client's appearance bytes, as before. Read at start.
    WXL_SETTING() bool RetailNpcLooks = true;
    /// A character or NPC drawn by a chunked model whose race and sex wxl.appearance pairs with no ChrModel (a race not
    /// exported): the client's geosets below 2000, then the item groups of ItemDisplayInfo (20 to 23, 26 to 28) at
    /// their default x01, the boots' toes as a retail character's. Off: every geoset past 2000 left shown (earrings,
    /// necklaces and the rest all at once). Read at start.
    WXL_SETTING() bool RetailHdFallback = true;
    /// With RetailHdFallback, every other geoset past 2000 hidden too (the customization groups, 24, 25 and 29 on:
    /// chosen, as no recipe says which one shows). Off: only the item groups set, the others left shown. Read at start.
    WXL_SETTING() bool RetailHdFallbackHideCustom = true;
    /// With RetailCharacters, an NPC of a race CharSections has no row for (a race wxl-db2 adds to ChrRaces, the Kul
    /// Tirans' 32) whose race has a ChrModel and whose model is chunked: its component made ready from its baked skin,
    /// as the client makes one past its CharSections check. Off: such an NPC's component stays unready (the client's).
    /// Read at start.
    WXL_SETTING() bool RetailRaceNpcs = true;
    /// With RetailCharacters and PlayerHdSheet, a character of such a race whose skin is not baked (a mirror image,
    /// SMSG_MIRRORIMAGE_DATA: a unit dressed as a player): its five appearance bytes held to the values
    /// ChrCustomizationConversion gives them (wxl.appearance) where CCharacterComponent::ValidateComponentData, finding
    /// no CharSections row, puts all five to 0; and its component made ready past Init's CharSections check, its skin
    /// sheet the compositor's. Off: the client's (the bytes 0, the component left with its constructor's flags). Read
    /// at start.
    WXL_SETTING() bool RetailRaceComposed = true;
    /// With RetailCharacters, a retail character's face shape: its Face choice's bone set (ChrCustomizationBoneSet,
    /// wxl.appearance: a .bone file, one matrix a face bone) given to its model's bones as their procedural transforms,
    /// which the client's animation applies after each bone's animated rotation and scale (that order is not confirmed
    /// for the retail client). Off: every face of a race and sex keeps the model's rest shape. Read at start.
    WXL_SETTING() bool RetailFaceBones = true;
    /// With RetailCharacters, a retail character's skinned models (ChrCustomizationSkinnedModel: a mechagnome's arms,
    /// legs and head modifications, a demon hunter's horns and blindfold): each collection file of its look made a
    /// model of its own, attached at the character's root, its geosets the look's alone, its bones given the
    /// character's bone matrices of the same name every frame; the character's own geosets of the groups it covers
    /// hidden (a choice not confirmed for retail). Off: no skinned model is drawn. Read at start.
    WXL_SETTING() bool RetailSkinnedModels = true;
    /// With RetailCharacters, a look's changes to its items' geosets (ChrCustItemGeoModify, wxl.appearance): the
    /// cloak's geoset value shown as the one the look's choices name (an undead of "Mottled" or "Fresh" skin: 1502 to
    /// 1510 shown as 1511 to 1519). Off: the item's own geoset. Read at start.
    WXL_SETTING() bool RetailItemGeosetChanges = true;
    /// With RetailFaceBones and RetailSkinnedModels, a copy the client makes of a retail character's model (the unit
    /// frames' portrait, the character frame, dress-up: CM2Model::Initialize with a source) keeps its source's look:
    /// the bones its face's pose moved are given the same matrices and its skinned models stay attached (the client
    /// itself copies the geosets and the textures). Off: a copy has the model's rest face and no skinned model until
    /// a component of its own decides its geosets (a portrait has none). Read at start.
    WXL_SETTING() bool RetailCopyLooks = true;
    /// With PlayerHdModel, a player whose look's choices name a conditional model (ChrCustomizationCondModel,
    /// wxl.appearance: an orc man's "Upright" names CreatureModelData 10882, orcmaleupright.m2) is drawn by that model
    /// instead of its display's, in the world and on the selection and creation screens. No appearance byte decides it:
    /// until the retail choices travel, only ForcedChoices gives one (439). Off: the display's model. Read at start; a
    /// model is chosen when it is made (a new login, a race chosen again).
    WXL_SETTING() bool RetailConditionalModels = true;
    /// Developer: ChrCustomizationChoice ids (separated by spaces or commas) put in the look of the active player
    /// and of the interface's character models (selection, creation, paper doll, dress-up) in place of their
    /// option's choice, whatever their requirements, to see a choice the client's appearance bytes cannot give (an
    /// orc's "Upright" 439, an undead's "Mottled" skin 6528). A choice of another ChrModel's option does nothing;
    /// no other unit's look changes. Shown at the character's next geosets (an item put on or taken off, a new
    /// login). Empty: nothing forced. Followed live.
    WXL_SETTING() std::string ForcedChoices = "";
    /// With RetailCharacters, the lists of the "wxl.character-look" service (src/api/CharacterLookApi.h: a character's
    /// retail customization choices, one ChrCustomizationChoice an option, set by another module for the creation
    /// screen's character or for a player's GUID) are drawn: a kept entry stands for its option over the client's five
    /// appearance bytes, the other options keep the bytes' look (wxl.appearance); ForcedChoices still goes over them.
    /// Without a list a character is drawn exactly as before. Off: the lists are refused or kept and not drawn, every
    /// character its bytes' look. Followed live (every drawn character of a list is decided again).
    WXL_SETTING() bool CharacterLooks = true;
    /// With CharacterLooks, a list that names another model than the one drawn (ChrCustomizationCondModel: an orc
    /// man's "Upright") has the character's model made again at the next frame, through the client's own functions:
    /// in the world CGUnit_C::UpdateDisplayInfo(1), what a forced display update does; on the creation screen
    /// CCharacterCreation::InitCharacterComponents, what a change of sex does. Never on the selection screen. Off:
    /// the model is the look's at its next creation only (a new login, a race chosen again). Followed live.
    WXL_SETTING() bool LookModelRebuild = true;
    /// Developer: the script functions WXL_SetCharacterLook("choice ids" [, unit]), WXL_ClearCharacterLook([unit]),
    /// WXL_GetCharacterLook([unit]) and WXL_ListCharacterLook([unit]) (the options and choices of a character,
    /// written to the log), which set and read a list of the wxl.character-look service on the active player, the
    /// target, the selected character or the creation screen's. Read at start.
    WXL_SETTING() bool LookScript = true;
    /// Players drawn by the retail model of their race and sex (ChrModel.DisplayID, wxl.appearance) instead of their
    /// race's stock display, chosen by the client alone (the server still sends the stock display; no table changed): 0
    /// off, 1 the active player and the selection and creation screens, 2 every player too. A morph or a shapeshift is
    /// drawn as before. Needs PlayerHdSheet for its skin. Read at start.
    WXL_SETTING(range(0, 2)) int PlayerHdModel = 2;
    /// A character drawn by a chunked model of a ChrModel whose skin is not baked (the players of PlayerHdModel, NPCs
    /// of no baked skin) gets its skin sheet at its layout's size (2048x1024) from its recipe's layers and the client's
    /// armour, composed on a worker thread; its CPU copy given back at each upload (a device reset composes nothing).
    /// Off: the client's 256 or 512 sheet, on the wrong places of a retail model. Read at start.
    WXL_SETTING() bool PlayerHdSheet = true;
    /// The active player's sheet format: 0 A8R8G8B8 (10.7 MiB with its levels), 1 DXT1 (1.3 MiB), 2 DXT5 (2.7 MiB).
    /// Read at start.
    WXL_SETTING(range(0, 2)) int PlayerHdSheetActiveFormat = 0;
    /// Every other sheet's format (the other players, dress-up and selection models, NPCs): as above. DXT1: the retail
    /// body's batches (opaque material, one texture) never read the sheet's alpha. Read at start.
    WXL_SETTING(range(0, 2)) int PlayerHdSheetOtherFormat = 1;
    /// The sheet's size: the layout's divided by 1, 2 or 4 (2048x1024, 1024x512, 512x256). Read at start.
    WXL_SETTING(range(1, 4)) int PlayerHdSheetDivisor = 1;
    /// Recipe files (skins, faces, underwear) kept read once no sheet needs them, in MiB. Read at start.
    WXL_SETTING(range(0, 256), step = 8) int PlayerHdFileCacheMb = 32;
    /// Every sheet but the active player's (the other players, the dressed NPCs of a mirror image, dress-up and
    /// selection models) shared by what it is composed of (its size, format, recipe layers and armour layers): one
    /// composition and one texture for all the components of the same look and outfit, let go when none shows it. The
    /// client makes one per component (CCharacterComponent::CreateBaseTexture). Off: one sheet per component. The
    /// active player keeps its own. Read at start.
    WXL_SETTING() bool PlayerHdSheetShare = true;
    /// Shared sheets no component shows any more kept, up to this many MiB (an NPC that comes back into view, a
    /// respawn), the oldest let go first; 0: let go at once. A DXT1 sheet is 1.3 MiB. Read at start.
    WXL_SETTING(range(0, 512), step = 4) int PlayerHdSheetCacheMb = 16;
    /// A sheet's overlay layers (ChrModelTextureLayer.BlendMode 6: the human skin tones, the human woman's makeup, the
    /// night elves' eye glows, the orcs' and night elves' scars) painted as the retail compositor paints them
    /// (texturecompositing.bls, case 6: the skin below decides between darkening and lightening). Off: the plain
    /// reading, where the layer decides (a dark-red tone over a light skin turns it green). Read at start.
    WXL_SETTING() bool RetailSkinOverlay = true;
    /// A worn item drawn with its retail appearance (12.1.7): its ItemID's ItemModifiedAppearance (modifier 0) ->
    /// ItemAppearance -> ItemDisplayInfo, its body textures (ItemDisplayInfoMaterialRes, ComponentTextureFileData by
    /// race, sex and class), its helm, shoulders, weapons and cloak texture (ModelFileData, ComponentModelFileData), its
    /// geosets and its helmet's hidden groups (HelmetGeosetData); an item of no retail row, or a file the client lacks,
    /// keeps its 3.3.5 appearance (a log line each). Needs RetailCharacters. Read at start.
    WXL_SETTING() bool RetailItems = true;
    /// With RetailItems, on the selection and creation screens (which know an item's display, not its ItemID): a 3.3.5
    /// display whose items of Item.dbc all have the same retail appearance takes it (64 displays of 17 309 have
    /// several: they stay 3.3.5). Read at start.
    WXL_SETTING() bool RetailItemsByDisplay = true;
    /// With RetailItems, a new character's outfit on the creation screen: 0 CharStartOutfit (each item drawn retail by
    /// its display), 1 retail's preview gear (CharacterLoadout Purpose 1, Enum.NewCharGear Preview: the race and class
    /// choice), 2 retail's start gear (Purpose 9, Start: the customization). 1 and 2 are the first outfit: retail's
    /// screen then asks Preview or Start itself (C_CharacterCreation.SetSelectedPreviewGearType, through the
    /// wxl.creation-outfit service). Provisional. Read at start.
    WXL_SETTING(range(0, 2)) int RetailCreationOutfit = 1;
    /// With RetailItems, an NPC's weapons drawn by their ItemID's retail display too (its virtual items; weapons are no
    /// race's): the deployment gives 7 613 retail models a 3.3.5 model's path, 356 of them with no texture the 3.3.5
    /// display can replace (one colour for every variant) and 98 whose 3.3.5 texture is not the model's. Off: the 3.3.5
    /// display. Read at start.
    WXL_SETTING() bool RetailItemsNpcWeapons = true;
    /// With RetailItems, a retail belt's buckle (an attached model at BeltBuckle) gets its display's textures past its
    /// object skin (ItemDisplayInfoModelMatRes types 3, 4...), as a weapon's: the type 3 of the goblin warrior's buckle
    /// 228873 is the emissive third layer of its 0x8003 batches, drawn by ThirdLayers. Off: its object skin alone, that
    /// layer left out. Read at start.
    WXL_SETTING() bool RetailBuckleTextures = true;
    /// With RetailItems, a retail buckle shows one variant of its group 18: 1801 + its display's GeosetGroupOverride
    /// (AttachmentGeosetGroup[0] when 0), the group's others hidden. Off: every geoset of the file (the client's
    /// AddLink): a buckle of two variants (1801 and 1802 at the same place on 228873's) draws both. Chosen because the
    /// 12.1.7 displays come in pairs differing by GeosetGroupOverride alone, the mythic look's 1. Read at start.
    WXL_SETTING() bool RetailBuckleGeosets = true;
    /// With RetailItems, a body item's model of ModelType 0 (chest, belt, legs, feet, wrists, hands) whose file is
    /// skinned to the character (key bones, its SpineLow at a character's height: a whole outfit's collection file) is
    /// drawn as the slot's collection, following the bones, its slot's geosets alone (a belt's group 18), never at the
    /// buckle attachment 53 (the belts 173880 and 174049 of dressed Kul Tiras NPCs name
    /// collections_armor_kultirasnpccivilian_c_01 so; laid at the buckle, the whole outfit stood again about the waist,
    /// its collar above the head). Off: such a belt model is laid at attachment 53 whole, the other slots draw none.
    /// Not confirmed: that the retail client reads the file, not ModelType (its code is not read). Read at start.
    WXL_SETTING() bool RetailSkinnedAttachedModels = true;
    /// With RetailItems, a 3D cloak (ModelType 4) whose key bones are a skeleton of its own, about its origin (its
    /// SpineLow below 0.2 yd: wings, a murloc or a chicken on the back; 8 of the 12.1.7 cape files, item 276163's
    /// cape_special_ulatek_d_01_red) is drawn at the back attachment 12, all of its file, its own bones animated by its
    /// own sequences, as a cloak without key bones. Off: it follows the character's bones at its root as a skinned
    /// cloak, its geoset 0 hidden (only its particles drawn). Not confirmed: that retail draws such a file at the back.
    /// Read at start.
    WXL_SETTING() bool RetailCapesOwnSkeleton = true;
    /// With RetailCapesOwnSkeleton, how such a cloak takes its character's animation: 0 its Stand alone (the client
    /// starts any model on it); 1 the character's animation by id, from the sequence's start, blended by its blend
    /// time, the client's AnimationData fallback (Stand at the end) where the file lacks it: a murloc or a chicken on
    /// the back runs; 2 as 1, and a display without flag 0x40 (inherit animation: the wings) whose file lacks the
    /// character's animation plays its CustomSpell03 (215, wings opened) in the air (JumpStart, Jump, Fall) and its
    /// CustomSpell01 (213, its Stand twice as fast) moving (walk, run, sprint, JumpEnd...). 2's substitutes follow the
    /// creatures' AnimReplacement sets 70, 72 and 104 (not confirmed for retail). Read at start.
    WXL_SETTING(range(0, 2)) int RetailCapesAnimations = 2;
    /// With RetailItems, the trace of where a retail item's layers go: who asks its display
    /// (VisibleItem_C::GetDisplayID's caller), AddItem's layers and the component's state, ItemsLoaded's layers to
    /// load, LoadItemComponentTexture's sections; a line each "trace:", at most 256 of a kind. Read at start.
    WXL_SETTING() bool RetailItemsTrace = false;
    /// With RetailItems, an item the client's Item.dbc lacks (the server's own entries: a generated item takes a retail
    /// item's name and look) drawn with the retail ItemDisplayInfo of its display's id when the client's row of that id
    /// draws nothing (no model, no texture: the icon alone, as with rows at retail ids) and no item of Item.dbc names
    /// it: in the world (armour and weapons), on the selection screen and in the dressing room. The icon stays the
    /// row's. A row that draws is never taken over. Off: such a row draws nothing. Read at start.
    WXL_SETTING() bool RetailItemsIconOnlyRows = true;
    /// With RetailItems, a retail appearance's glow and particle colour are its retail row's: the retail
    /// ItemDisplayInfo's ItemVisual and ParticleColorID, each only when the client's table (ItemVisuals, ParticleColor)
    /// has its row (an unknown particle colour paints every emitter green). A display drawn by the retail row of its id
    /// (RetailItemsIconOnlyRows) takes them as they are, else none; an item drawn by its ItemID's retail appearance (an
    /// imported retail item, a stock one) takes them where it has them, else keeps its 3.3.5 row's. The enchantment's
    /// glow is then left out by the client for an item with a glow of its own, as for any. Off: the 3.3.5 row's columns
    /// (ItemVisual only where the deployed data has it, the particle colour never for a retail display). Read at start.
    WXL_SETTING() bool RetailItemsVisualsFromRetail = true;
    /// With RetailItems, a weapon whose display the client's ItemDisplayInfo.dbc has no row of (a retail item the
    /// server knows and the client does not, e.g. 237739's 709255) drawn on the selection screen, on the creation
    /// screen (an existing character) and in every DressUpModel (the dressing room, the character sheet): their reading
    /// of its row before AddHandItem gets the row of its retail display's tag, as the world's
    /// VisibleItem_C::GetDisplayID does. Off: such a weapon is drawn in the world alone. Read at start.
    WXL_SETTING() bool RetailItemsHandRows = true;
    /// With RetailItems, an attached item model (weapon, shield, helm, shoulder) whose retail display names no object
    /// skin (ModelMaterialResourcesID 0, no ItemDisplayInfoModelMatRes row of type 2) and whose file draws none (its
    /// textures all its own, type 0: e.g. display 184694, knife_1h_stratholme_d_03.m2) drawn with its own textures.
    /// Off: such a model falls back to its 3.3.5 row, which for a display known alone draws nothing: the client's error
    /// cube. Read at start.
    WXL_SETTING() bool RetailItemsOwnTextures = true;
    /// With RetailItems, a retail item's collection model (ModelType 1) and 3D cloak (ModelType 4) take the particle
    /// colour their display's row gives (RetailItemsVisualsFromRetail) on their emitters of colour index 11 to 13, as
    /// the client gives it to the models it attaches itself (helm, shoulders, weapons, belt buckle: AddLink's
    /// ReplaceParticleColor). For example cloak 276163's sparks are red (ParticleColor 2726), not its file's yellow
    /// green. Off: such a model keeps its file's own colours. Read at start.
    WXL_SETTING() bool RetailItemsAttachedParticleColor = true;
    /// A skeleton file's parent (SKPD) read with it, as shipped: the sequences the model's own skeleton does not hold
    /// (a mechagnome's holds its Stand, swims and emotes; its walk, run, jump and fights are the gnome's) become the
    /// model's too, played on the parent's keys; their events come from the model's PEDC chunk, their bounds from
    /// its PSBC. Off: such a model plays its own skeleton's sequences alone. Read at start.
    WXL_SETTING() bool SkeletonParents = true;
    /// A parent skeleton is used only when every bone's pivot lies within this many yards of the parent's: the
    /// parent's keys turn the model's bones about the model's own pivots (the mechagnomes' lie within 1e-7 of the
    /// gnomes'; 5 helper bones of the upright orc's up to 0.17 from the orc's, 6 of the goblin skeleton's up to 0.07
    /// from the goblin's). Read at start.
    WXL_SETTING(range(0, 2), step = 0.01) float SkeletonParentPivots = 0.2f;
    /// A unit's animation past the client's 505 (retail's AnimationData ids: a guard at rest 1240, leaning 1260,
    /// scrubbing 1272...) kept when its model has the sequence, on the ground: a state emote (UNIT_NPC_EMOTESTATE) of such
    /// an animation loops on it, a one-shot emote (SMSG_EMOTE) of one plays. Off: the client's, which plays its tier's
    /// default (Stand) for a state and nothing for a one-shot. The log's "retail animation ids" lines tell each model and
    /// id the first time, and a summary each minute. Followed live.
    WXL_SETTING() bool RetailAnimationIds = true;
    /// 1: the levels follow the end of the view's fog (wxl-modern-adt's ramp, RetailViewFogStart x the far clip in use,
    /// read from its settings and from World::s_farClip): each level's near term is LodFog1 to LodFog3 x where that fog
    /// starts, in place of LodMin1 to LodMin3 (the radii's term stays), and no level starts past it: the coarsest is
    /// reached at the latest where the fog begins. 0: the fixed yards. The map objects' rule (wxl-modern-wmo). Followed
    /// at once; the log gives the levels' starts each time the fog's start moves by 10 yards. Needs Lod.
    WXL_SETTING(range(0, 1), step = 1) int LodDistanceMode = 1;
    /// Level 1's near term as a share of where the view's fog starts (LodDistanceMode 1). 0.08: 39 yards at 490 (700 x
    /// 0.7), where LodMin1 puts it (40). Followed at once.
    WXL_SETTING(range(0, 1), step = 0.01) float LodFog1 = 0.08f;
    /// Level 2's, the same way (no earlier than level 1): 0.16, 78 yards at 490 (LodMin2 80). Followed at once.
    WXL_SETTING(range(0, 1), step = 0.01) float LodFog2 = 0.16f;
    /// Level 3's, the same way (no earlier than level 2): 0.29, 142 yards at 490 (LodMin3 140); a large model's (its
    /// radii's term) no later than the fog's start. Followed at once.
    WXL_SETTING(range(0, 1), step = 0.01) float LodFog3 = 0.29f;
    /// The processor time a frame may spend opening distance skin files, in milliseconds: a file's open (SFile::OpenEx,
    /// some 0.3 ms, up to 10) is made on the main thread before its read goes to the background, and a frame that met
    /// new models opened tens of them at once (12 to 34 ms in CM2Scene::Animate, "model scene" in the log). Past the
    /// budget the frame's other files wait for the next frames (one a frame at least, the level a model needs first, the
    /// levels ahead after); meanwhile the model draws the nearest level it has, as while a file is read. 0: every file
    /// opened in the frame that asks for it. Followed live.
    WXL_SETTING(range(0, 20), step = 0.25) float LodOpenBudget = 1.0f;
    /// Each model's starts scaled by its LDV1 factor (clamp(740 / factor, 0.5, 5), the documented formula; what retail
    /// does with it is not known). Needs Lod.
    WXL_SETTING() bool LodFileScale = false;
    /// Debug: every model with distance skins drawn at this level (its highest when it has fewer); -1: by distance.
    WXL_SETTING(range(-1, 3), step = 1) int LodForceLevel = -1;
    /// The LOD summary (models by level, fades, the level path's time) logged every this many seconds; 0: only
    /// when the last model with distance skins goes.
    WXL_SETTING(range(0, 3600), step = 10) int LodLogSeconds = 120;
    /// Doodads whose bounds are surely hidden behind the terrain and the map objects drawn in the frames before are left
    /// out of the frame (the depth of those frames read through wxl-modern-scene's wxl.scene.occlusion, taken by
    /// wxl-modern-wmo; without them nothing changes): 0 off, 1 counted only (every doodad drawn, the log says what would
    /// be left out), 2 left out. A model with particles, ribbons or lights, or one found seen by the scene's check not
    /// long ago, is always drawn. 0 by default: wxl-modern-wmo's own default (Occlusion 0) gives the scene no depth, and
    /// then 1 or 2 here hide nothing while their checks and timers run on every doodad; at 0 nothing is asked, timed or
    /// remembered. To try it: Occlusion 3 in wxl-modern-wmo (the depth only) with 2 here. Followed at once.
    WXL_SETTING(range(0, 2), step = 1) int Occlusion = 0;
    /// To see it in game: 2 draws the box of every doodad left out (orange) over the world. 0 nothing. Followed at once.
    WXL_SETTING(range(0, 2), step = 1) int OcclusionDebug = 0;
    /// The log, once a minute ("model draws"), from one frame in eight: the processor time of the world's model draws
    /// part by part (the extensions' links, the client's effect, lighting, material, textures, vertices, programs, the
    /// device's draw with its constants' flush and render states), the rows of constants each draw sends, particles and
    /// ribbons. Nothing drawn changes; its links cost a little on every frame (estimated at 0.1 to 0.3 ms in the city).
    /// Off (the default, a measuring tool): no link. Read at start.
    WXL_SETTING() bool DrawStats = false;
    /// An emitter's particle vertices built in a scratch buffer of ordinary memory, then copied whole into the device's
    /// vertex buffer (the same bytes), instead of built straight into the device's buffer one field at a time (some 1.3
    /// to 1.8 us a particle there, DrawStats). Off: as the client builds them. Followed at once.
    WXL_SETTING() bool ParticleScratch = true;
    /// A newer model's effects 4 and 6 (retail's Combiners_Mod_AddAlpha, the first with VS_Diffuse_T1_Env, the second with
    /// VS_Diffuse_T1_T1) drawn with retail's program, which the client lacks: colour t0 + t1 * t1.a, lit, alpha t0.a alone
    /// (12.1.7 combiners_uber_2_2, case 16), effect 6's second texture on the first coordinate set as the first's (our
    /// vertex program WxlModelDiffuse_T1_T1). Off: the client's Mod_Add, whose alpha adds the second texture's, effect 6's
    /// second texture on the second set, as before: on the Progenitor raid polearm (polearm_2h_progenitorraid_d_01, item
    /// 189861) the glowing blade, of alpha blend, then drew whole and opaque, in hard-edged blocks, its scrolling glow one
    /// flat colour (its second set is all zero). Read when a model loads.
    WXL_SETTING() bool AddAlphaEffects = true;
    /// A newer model's effect 23 (retail's Combiners_Opaque_Alpha with VS_Diffuse_T1_T1) drawn with retail's program,
    /// which the client lacks: colour lerp(t0, t1, t1.a), lit (12.1.7 combiners_uber_2_2, case 29), both textures on
    /// the first coordinate set (our vertex program WxlModelDiffuse_T1_T1). Off: the client's fallback, Mod_Mod on
    /// Diffuse_T1_T2, as before: its second texture read at a second coordinate set the files leave at zero, so the
    /// Stratholme dagger (knife_1h_stratholme_d_03, display 184694) drew all black; 170 deployed skins have such
    /// batches (weapons, helms, the mechagnome, creatures). Read when a model loads.
    WXL_SETTING() bool OpaqueAlphaEffects = true;
    /// A newer model's effects 5, 10, 14 and 29 (retail's VS_Diffuse_T1_T1: 5 Opaque_AddAlpha, 10 Opaque_AddAlpha_Wgt,
    /// 14 Mod_AddAlpha_Wgt, 29 Illum; the documented skin layout) read their second texture on the first coordinate
    /// set, as the first (our vertex program WxlModelDiffuse_T1_T1), with the client's program they stand in for. Off:
    /// their stand-in's Diffuse_T1_T2, as before: the second texture read at a second set the files leave at zero, its
    /// corner's colour over the whole batch; a glow map's grey corner, added after the light, washed the batch out near
    /// white (Kul Tiras signposts, signpost01glow 0.47; the warden's judgement pool at Quillgrave, moonglow 0.46). The
    /// second texture's weight (retail's _Wgt, cb0[24].y, a flicker on these lamps) stays 1 (not confirmed). Read when
    /// a model loads.
    WXL_SETTING() bool FirstSetEffects = true;
    /// A newer model's point lights reach as far as their file says (its attenuation start and end), as 1 / (1 + (d /
    /// m)^2), m the middle of the two (the curve is not confirmed: retail's is not read, and the client's programs draw
    /// no cut-off). Off: the client's 1 / (0.7 d + 0.03 d^2) for every model light, whatever its file says, as before:
    /// 20 yards from a light, 4 % of it; the mechagnome's selection background, lit by its nine point lights alone
    /// (four reaching 84 yards), drew its far half (the lamp post, the crates) black. Followed at once.
    WXL_SETTING() bool NewerLightAttenuation = true;
    /// Retail physics on newer models: a model whose file holds a rig (its PFDC chunk, or the .phys file its PFID
    /// names: pendants, chains, cloth strips of cloaks, belts, shoulders, weapons, some creatures and doodads) has its
    /// moving bodies simulated in the world, hung from the bones its rig follows, and drawn where they swing: the
    /// character's running, turning and jumping move them. Only the model's own bones move (never its parent's). The
    /// rig is read as the model loads (models loaded with this off are not simulated until they load again). Retail's
    /// solver is not read: its step, gravity, damping and springs are chosen (the settings below). Off: every bone as
    /// its animation puts it, as before. Followed live; the log's "physics" line counts the models, the steps and the
    /// processor time each minute.
    WXL_SETTING() bool Physics = true;
    /// Physics: the steps a second (a frame cut into steps no longer than this; chosen, not read from retail). Followed
    /// live.
    WXL_SETTING(range(30, 960), step = 30) int PhysicsStepHz = 240;
    /// Physics: gravity, in yards per second squared (10.7: 9.81 m/s^2 in yards). Followed live.
    WXL_SETTING(range(0, 40), step = 0.1) float PhysicsGravity = 10.7f;
    /// Physics: each moving body's own damping in its file, as a multiple: BDY4 0x20 on its motion, 0x24 on its turn,
    /// per second, against the body it hangs from (not confirmed: the two fields read as a linear and an angular
    /// damping, as a rigid body usually has; values 0 to 5 and 0 to 10, 180940's pendants 1 and 10, 250104's strips 1
    /// and 5). The turn's damping is what stops a pendant going round after a stop. 0: none. 1.25: chosen by eye on
    /// 180940 and 250104, after trying 2 and 1.5. Followed live.
    WXL_SETTING(range(0, 4), step = 0.05) float PhysicsBodyDamping = 1.25f;
    /// Physics: a damping of every moving body added to its file's, per second, on its motion and its turn against the
    /// body it hangs from (never against the world's, which would blow it back as a wind of the character's speed). 0:
    /// the files' alone. Followed live.
    WXL_SETTING(range(0, 20), step = 0.1) float PhysicsDamping = 0.0f;
    /// Physics: a joint's pull back to its modelled pose, as a multiple of the frequency its file gives (a weld's
    /// spring, a shoulder's or hinge's motor when the file gives it a torque; not confirmed: retail's use of these is
    /// not read). 0: no pull, gravity and the limits alone. Followed live.
    WXL_SETTING(range(0, 4), step = 0.05) float PhysicsRestSpring = 1.0f;
    /// Physics: a moving body (type 1) whose BDY4 field 0x24 is 0 moves too (on: chosen on the Draenor raid mace
    /// 113979, mace_2h_draenorraid_d_02_blackhand, whose bodies all have it). Off: it follows its bone, as the
    /// documented layout describes the field (its transform comes from the parent bone; 67 deployed files, Draenor
    /// shoulders and shields among them, have only such bodies; not confirmed for retail). Read as a model loads.
    WXL_SETTING() bool PhysicsWeightless = true;
    /// Physics: a shoulder's or hinge's motor of any mode pulls its body back to its pose (at its file's frequency and
    /// damping ratio, times PhysicsRestSpring). Off: only a motor in position mode (motorMode 1, documented as
    /// "frequency > 0") pulls, as a rigid-body joint's spring; 180940's and 250104's (mode 0) pull nothing (not
    /// confirmed). Read as a model loads.
    WXL_SETTING() bool PhysicsIdleMotors = false;
    /// Physics: models further than this many yards from the camera are not simulated (their bones as their animation
    /// puts them; started again when they come nearer). 0: no limit. Followed live.
    WXL_SETTING(range(0, 500), step = 10) int PhysicsDistance = 100;
    /// Physics: at most this many models simulated a frame (a crowd of creatures with rigs); the others' bones stay as
    /// their animation puts them that frame. Followed live.
    WXL_SETTING(range(1, 1000), step = 1) int PhysicsMaxModels = 64;
    /// Physics: a body that follows its bone moving more than this many yards in a frame (a teleport, a model moved)
    /// starts the simulation again from the animated pose. Followed live.
    WXL_SETTING(range(0.5, 50), step = 0.5) float PhysicsResetDistance = 4.0f;
    /// Physics: a rig's shapes kept apart (its files' capsules, spheres, boxes and hulls; a hull as a rounded box, an
    /// approximation): a moving body off the others and off the shapes of the bodies that follow their bones (in
    /// retail's files, the wearer's back, belly or horse body: centaur and kobold capes, belts), two bodies joined to
    /// each other never (as rigid-body joints do), a pair already crossing at the rig's rest never (the modelled look
    /// is kept). No friction nor bounce. Off: as before. Followed live; the minute's "physics" line counts the
    /// contacts.
    WXL_SETTING() bool PhysicsCollisions = true;
    /// Physics: the wearer's legs as capsules the moving bodies of what it carries are kept off (a cloak, a belt's
    /// pendants), as thick as this much of a leg's length (0.09: 0.08 yd for a human's 0.93), along its pivots from the
    /// foot attachments (47, 48) up to the pelvis. Retail's files give no leg shape (0 of 628 collections, capes and
    /// belts read), so this is a chosen approximation. 0: legs not kept off. Needs PhysicsCollisions. Followed live.
    WXL_SETTING(range(0, 0.3), step = 0.01) float PhysicsLegRadius = 0.09f;
    /// Physics: the wind's push on the moving pieces: each moving shape of a model of the world is pushed by the air of
    /// wxl.wind at its place as a rigid-body engine's wind force pushes a shape: 0.5 x this density x the shape's
    /// shadow across the air x the air's speed relative to it, squared. A reference air is 1.225 kg/m^3; the files'
    /// masses and retail's wind speeds are in units not known, so this is chosen on the bench. 0: no wind on the
    /// models. Followed live; the minute's "physics" line counts the models in the wind.
    WXL_SETTING(range(0, 100), step = 1) float PhysicsAirDensity = 12.0f;
    /// Physics: how much of a piece's own run through the world the air resists (a `drag` factor: the air relative to a
    /// shape is the wind minus drag x the shape's velocity, the world's still air dragging it back as a wind of the
    /// character's speed). 0: the air moves with the body the piece hangs from, as the look before the wind was added;
    /// 1: the whole drag, the cloak pulled back when running (not confirmed: retail's Domino is not read). Needs
    /// PhysicsAirDensity. Followed live.
    WXL_SETTING(range(0, 1), step = 0.05) float PhysicsRunDrag = 0.0f;
    /// The wind (wxl.wind, published for every extension: the models' physics, and grass and foliage elsewhere): one
    /// wind for the player's zone, from retail's WindSettings rows (the weather's, else the area's, else
    /// WindDefaultSettings), walking within each row's variances (the rows' fields are named, their use is not
    /// confirmed), blown harder by the client's rain, snow and sand. Off: still air (speed 0). Followed live; the log's
    /// "wind" lines give the row and the speeds each minute.
    WXL_SETTING() bool Wind = true;
    /// Wind: retail's BaseMag (and its gusts) to yards a second (retail's unit is not known). Followed live.
    WXL_SETTING(range(0, 5), step = 0.05) float WindSpeedScale = 1.0f;
    /// Wind: under a weather that names no wind row of its own (every weather the server sends today: Weather.db2 3 to
    /// 8, 22, 41, 42, 86 have none), the speed times 1 + this x the weather's intensity (0 to 1, as the client blends
    /// it): a heavy storm blows three times harder at 2. 0: the weather does not change the wind. Followed live.
    WXL_SETTING(range(0, 10), step = 0.1) float WindStormGain = 2.0f;
    /// Wind: the WindSettings row where neither the weather nor the area names one (what retail blows there is not
    /// known; 1: base 5, gusts 0 to 11, toward +y). While WindSettings.db2 is not deployed, row 1's numbers are built
    /// in. Followed live.
    WXL_SETTING(range(0, 200), step = 1) int WindDefaultSettings = 1;
    /// Wind: the travelling gusts of a point's wind (wxl.wind Sample, what the models feel): its speed times 1 + this x
    /// a smooth noise carried along the wind at the wind's speed. 0: the zone's wind everywhere. Followed live.
    WXL_SETTING(range(0, 1), step = 0.05) float WindGustWave = 0.3f;
    /// Wind: the travelling gusts' length along the wind, yards. Followed live.
    WXL_SETTING(range(4, 200), step = 1) float WindGustWavelength = 12.0f;
    /// Wind (developer, to look at it): a fixed speed in yards a second, toward WindForceHeading, in place of the
    /// field's (still gusting along WindGustWave). -1: the field's. Followed live.
    WXL_SETTING(range(-1, 60), step = 1) float WindForceSpeed = -1.0f;
    /// Wind (developer): WindForceSpeed's heading, degrees from the world's +x toward +y. Followed live.
    WXL_SETTING(range(0, 360), step = 15) float WindForceHeading = 0.0f;
};
