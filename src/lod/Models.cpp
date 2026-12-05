// SPDX-License-Identifier: GPL-3.0-or-later
// Each model's level, its cross-fades and holds, the occlusion hook, the counters and the summary.

#include "lod/Models.hpp"

#include "bind/ModelSide.hpp"
#include "lod/Config.hpp"
#include "lod/Effects.hpp"
#include "lod/Levels.hpp"
#include "lod/Occlusion.hpp"
#include "lod/Select.hpp"
#include "lod/Track.hpp"
#include "render/DrawTag.hpp"
#include "render/LateFog.hpp"

#include "wxl/Log.hpp"
#include "wxl/offsets/CShaderEffect.hpp"
#include "wxl/offsets/CWorldScene.hpp"
#include "wxl/offsets/World.hpp"
#include "wxl/offsets/free/H.hpp"

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <unordered_map>
#include <unordered_set>

namespace wxl_modern_m2::lod
{
    using namespace wxl_modern_m2::client;

    namespace
    {
        namespace off = ::wxl::offsets;
        namespace blend = ::wxl::lod::blend;

        constexpr float kForgetSeconds = 1.0f;

        /// A model's level over the frames (lod/Track.hpp), for the shared model it was made for.
        struct State
        {
            const CM2Shared* shared = nullptr;
            Track track;
            float unseen = 0.0f;
            bool moved = false;   ///< its level moved in its last step
            Particles particles;
        };
        std::unordered_map<const CM2Model*, State> g_states;

        struct Counts
        {
            uint64_t frames = 0, models[kMaxLevels] = {}, loading = 0, fading = 0, hidden = 0, outside = 0;
            uint64_t fadesStarted = 0, fadesEnded = 0, fadesReversed = 0, fadesReplaced = 0, fadesCut = 0, fadesRefused = 0;
            uint64_t dithered = 0, whole = 0, triangles = 0, baseTriangles = 0, batches[kMaxLevels] = {};
            // The steps of the levels shown: taken at once (first sight), held back by the fade's pace or by a level not
            // ready; models whose level moved, and those of them with the player still and the camera alone moving; models
            // drawn at two levels with their level at rest (in a band, standing).
            uint64_t snapped = 0, timed = 0, held = 0, moved = 0, movedCameraOnly = 0, resting = 0;
            // Levels that came ready while the level shown waited for them, and the levels it then had to catch up.
            uint64_t late = 0;
            double lateGap = 0.0;
        };
        Counts g_counts;
        float g_sinceSummary = 0.0f;

        // The draw counts: measured at the draw (every frame), and the client's combining as it is and as it would be at
        // the profiles alone (estimated one frame in eight, lod/Track.hpp DrawTally).
        struct Draws
        {
            uint64_t frames = 0, draws = 0, levelDraws = 0, groups = 0, grouped = 0, levelGroups = 0;
            uint64_t sampled = 0, withDraws = 0, withGroups = 0, withGrouped = 0, withoutDraws = 0, withoutGroups = 0, withoutGrouped = 0;
        };
        Draws g_draws;
        DrawTally g_with, g_without;
        bool g_sampling = false;
        inline const auto HashDoodadElement = reinterpret_cast<uint32_t(__stdcall*)(const M2Element*)>(off::HashDoodadElement);

        // The frame's time and the viewer: the camera's distance from the player held (wxl/lod/Blend.hpp), whether the camera
        // alone moved since the last frame (the player still).
        float g_seconds = 0.0f, g_orbit = 0.0f;
        bool g_cameraOnly = false;
        C3Vector g_lastPlayer{}, g_lastCamera{};

        OcclusionFn g_occlusion = nullptr;
        void* g_occlusionUser = nullptr;

        // The level path's own clock: one frame in eight is timed (two counter reads a model on those frames only).
        uint64_t Now()
        {
            LARGE_INTEGER t;
            QueryPerformanceCounter(&t);
            return static_cast<uint64_t>(t.QuadPart);
        }
        bool g_timed = false;
        uint64_t g_frameNo = 0, g_frameTicks = 0, g_ticks = 0, g_timedFrames = 0, g_timedCalls = 0, g_frameCalls = 0;
        struct Timer
        {
            uint64_t start = g_timed ? Now() : 0;
            ~Timer()
            {
                if (start)
                    g_frameTicks += Now() - start;
            }
        };

        bool WorldScene(const CM2Scene* scene)
        {
            return scene && *reinterpret_cast<CM2Scene* const*>(off::World::s_m2Scene) == scene;
        }

        C3Vector Apply(const C44Matrix& m, const C3Vector& p)
        {
            return {p.x * m.a0 + p.y * m.b0 + p.z * m.c0 + m.d0, p.x * m.a1 + p.y * m.b1 + p.z * m.c1 + m.d1,
                    p.x * m.a2 + p.y * m.b2 + p.z * m.c2 + m.d2};
        }
        float Length(const C3Vector& v) { return std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z); }
        float Between(const C3Vector& a, const C3Vector& b) { return Length({a.x - b.x, a.y - b.y, a.z - b.z}); }

        // The attached models whose two places were told (a few, one line each).
        std::unordered_set<const CM2Shared*> g_toldAttached;
        constexpr size_t kTellAttached = 8;

        /// Where a model's centre is in the world, for its level and the occlusion hook. Its own transform is its world
        /// place for a model of its own only: a model attached to another keeps there its place on the attachment
        /// (CM2Model::AttachToParent, Wow.exe 0x00831630) and is drawn from its parent's bone (CM2Model::Animate
        /// 0x00830DC0, AnimateAttachmentsMT 0x0082E550: its view matrix m_matrixF4 = own transform x the bone's). Where it
        /// is drawn is right for both: its centre in the view (`inView`, by m_matrixF4) taken back by the scene's inverse
        /// view (CM2Scene::Animate makes m_view and m_viewInv before the models are listed). LodPositionFromView.
        C3Vector WorldPlace(const CM2Scene* scene, const CM2Model* model, const C3Vector& centre, const C3Vector& inView)
        {
            const C3Vector own = Apply(model->m_worldTransform, centre);
            if (!Current().positionFromView)
                return own;
            const C3Vector drawn = Apply(scene->m_viewInv, inView);
            if (model->m_attachParent && g_toldAttached.size() < kTellAttached && Between(own, drawn) > 1.0f &&
                g_toldAttached.insert(model->m_shared).second) {
                const CM2Shared* parent = model->m_attachParent->m_shared;
                wxl::Log::Info("model LOD: {}, attached to {}: placed where it is drawn ({:.1f}, {:.1f}, {:.1f}), {:.0f} yd from the place "
                               "its own transform gives, its place on the attachment (LodPositionFromView)",
                               model->m_shared->m_fileName, parent ? parent->m_fileName : "?", drawn.x, drawn.y, drawn.z, Between(own, drawn));
            }
            return drawn;
        }

        void TickStates(float seconds)
        {
            for (auto it = g_states.begin(); it != g_states.end();) {
                State& s = it->second;
                s.unseen += seconds;
                it = s.unseen > kForgetSeconds ? g_states.erase(it) : std::next(it);
            }
        }

        /// The viewer this frame: the camera's orbit held, and whether only the camera moved.
        void Viewer(float seconds)
        {
            const Config& config = Current();
            const C3Vector& player = *reinterpret_cast<const C3Vector*>(off::World::s_currentWorldPos);
            const C3Vector& camera = *reinterpret_cast<const C3Vector*>(off::CWorldScene::s_camPos);
            // The point the camera turns round: its target (CWorldScene::Update, Wow.exe 0x00795400), above the feet, so the
            // feet's distance to the camera moves with its pitch.
            const C3Vector& pivot = *reinterpret_cast<const C3Vector*>(off::CWorldScene::camTarget);
            g_orbit = blend::HoldOrbit(g_orbit, Between(camera, pivot), seconds, config.orbitFall, config.orbitRise);
            constexpr float kStill = 0.01f;   // yards: a position that moved less stood still
            g_cameraOnly = Between(player, g_lastPlayer) < kStill && Between(camera, g_lastCamera) >= kStill;
            g_lastPlayer = player, g_lastCamera = camera;
        }
    }

    void SetOcclusion(OcclusionFn fn, void* user)
    {
        g_occlusion = fn;
        g_occlusionUser = user;
    }
    bool HasOcclusion() { return g_occlusion != nullptr; }
    bool Hidden(const OcclusionQuery& query) { return g_occlusion && g_occlusion(g_occlusionUser, query); }

    void BeginFrame(CM2Scene* scene)
    {
        if (!Current().enabled || !WorldScene(scene))
            return;
        render::latefog::NoteFrame();
        Refresh();
        if (g_timed)
            g_ticks += g_frameTicks, ++g_timedFrames, g_timedCalls += g_frameCalls;
        g_frameTicks = 0, g_frameCalls = 0;
        if (g_sampling) {
            const DrawTally::Result with = g_with.Count(), without = g_without.Count();
            ++g_draws.sampled;
            g_draws.withDraws += with.draws, g_draws.withGroups += with.groups, g_draws.withGrouped += with.grouped;
            g_draws.withoutDraws += without.draws, g_draws.withoutGroups += without.groups, g_draws.withoutGrouped += without.grouped;
            g_with.Clear(), g_without.Clear();
        }
        ++g_draws.frames;
        g_timed = (++g_frameNo & 7) == 0;
        g_sampling = g_timed;
        const Timer timer;
        // The time since the scene's last animate, by the clock (not the client's frame time: a scene animated twice in a
        // frame would advance its fades twice), at most a quarter second.
        static uint64_t last = 0, frequency = 0;
        if (!frequency) {
            LARGE_INTEGER f;
            QueryPerformanceFrequency(&f);
            frequency = static_cast<uint64_t>(f.QuadPart);
        }
        const uint64_t now = Now();
        const float seconds = last ? std::min(static_cast<float>(static_cast<double>(now - last) / static_cast<double>(frequency)), 0.25f) : 0.0f;
        last = now;
        ++g_counts.frames;
        g_seconds = seconds;
        Viewer(seconds);
        TickStates(seconds);
        TickLevels(seconds);
        g_sinceSummary += seconds;
        if (Current().logSeconds && g_sinceSummary >= static_cast<float>(Current().logSeconds)) {
            g_sinceSummary = 0.0f;
            Summary();
        }
    }

    Choice Choose(CM2Scene* scene, CM2Model* model)
    {
        Choice choice;
        const Config& config = Current();
        if (!config.enabled || !WorldScene(scene))
            return choice;
        const Timer timer;
        g_frameCalls += g_timed;
        const M2Data* data = model->m_shared->m_data;
        const C3Vector centre{(data->m_bounds.m_extent.b.x + data->m_bounds.m_extent.t.x) * 0.5f,
                              (data->m_bounds.m_extent.b.y + data->m_bounds.m_extent.t.y) * 0.5f,
                              (data->m_bounds.m_extent.b.z + data->m_bounds.m_extent.t.z) * 0.5f};
        const C44Matrix& view = model->m_matrixF4;
        const float radius = std::sqrt(view.a0 * view.a0 + view.a1 * view.a1 + view.a2 * view.a2) * data->m_bounds.m_radius;
        const C3Vector inView = Apply(view, centre);
        const C3Vector inWorld = WorldPlace(scene, model, centre, inView);
        if (g_occlusion) {
            const OcclusionQuery query{{inView.x, inView.y, inView.z}, {inWorld.x, inWorld.y, inWorld.z}, radius, model, scene};
            if (Hidden(query)) {
                ++g_counts.hidden;
                choice.hidden = true;
                return choice;
            }
        }
        // Geometry made per model (character geosets: CM2Model::m_optGeo) keeps the base, as does the client drawing without
        // programs (its batches skinned on the CPU from the profile).
        if (model->m_optGeo || !*reinterpret_cast<const int32_t*>(off::CShaderEffect::s_enableShaders))
            return choice;
        bind::LodLevels* levels = LevelsOf(model->m_shared);
        if (!levels || levels->count <= 1)
            return choice;

        // How far the camera and the player stand from the model's sphere (0 inside it), in yards: the camera's from the
        // view-space centre, the player's from the world-space one; the level's distance from them (wxl/lod/Blend.hpp).
        const C3Vector& player = *reinterpret_cast<const C3Vector*>(config.orbit ? off::CWorldScene::camTarget : off::World::s_currentWorldPos);
        const float fromPlayer = std::max(0.0f, Between(inWorld, player) - radius), fromCamera = std::max(0.0f, Length(inView) - radius);
        const float distance = blend::ViewDistance(fromPlayer, fromCamera, g_orbit, config.orbitMax, config.orbit);

        State& s = g_states[model];
        // Not drawn just before (out of the view): nothing of it on screen to fade from.
        const bool fresh = s.shared != model->m_shared || s.unseen > config.snapUnseen;
        if (s.shared != model->m_shared)
            s = State{model->m_shared};
        s.unseen = 0.0f;
        const float scale = config.fileScale ? levels->scale : 1.0f;
        Track& t = s.track;
        if (t.frame != g_frameNo) {
            t.frame = g_frameNo;
            const bool wanted = config.fadeSeconds > 0.0f, fades = wanted && FadesDrawable();
            float starts[blend::kMaxLevels] = {}, widths[blend::kMaxLevels] = {};
            const uint32_t count = std::min<uint32_t>(levels->count, kMaxLevels);
            for (uint32_t l = 1; l < count; ++l) {
                starts[l - 1] = Start(config.thresholds, l, radius, scale);
                widths[l - 1] = fades ? blend::BandWidth(starts[l - 1], l > 1 ? starts[l - 2] : 0.0f, config.bandYards, config.bandShare) : 0.0f;
            }
            const float target = config.forceLevel >= 0 ? static_cast<float>(std::min<uint32_t>(config.forceLevel, count - 1))
                                                        : blend::Target(starts, widths, count, distance, config.thresholds.hysteresis, t.shown.level);
            // The levels it draws or passes through next asked (their files read in the background), the ones read readied.
            uint32_t ready = Want(*levels, 0);
            uint32_t needed = blend::Needed(t.shown.level, target);
            if (config.forceLevel < 0)
                needed |= blend::Ahead(starts, widths, count, distance, config.preloadYards, config.thresholds.hysteresis, t.shown.level);
            // The level its distance asks first, then the others by how near they are to it: LodOpenBudget opens what the
            // model shows before what it passes through or meets ahead.
            for (uint32_t done = 0; needed >> 1;) {
                uint32_t best = 0;
                for (uint32_t l = 1; l < count; ++l)
                    if ((needed >> l & 1) && (!best || std::fabs(static_cast<float>(l) - target) < std::fabs(static_cast<float>(best) - target)))
                        best = l;
                if (!best || ++done > kMaxLevels)
                    break;
                needed &= ~(1u << best);
                ready = Want(*levels, best);
            }
            const float before = t.shown.level;
            const blend::Moved m = blend::Step(t.shown, target, ready, g_seconds, fades ? 1.0f / config.fadeSeconds : 0.0f, fresh);
            s.moved = t.shown.level != before;
            g_counts.loading += m.held;
            g_counts.fadesStarted += m.started, g_counts.fadesEnded += m.ended, g_counts.fadesReversed += m.reversed;
            g_counts.fadesCut += m.cut, g_counts.snapped += m.snapped, g_counts.timed += m.timed, g_counts.held += m.held;
            g_counts.late += m.late, g_counts.lateGap += m.lateGap;
            g_counts.fadesRefused += wanted && !fades && s.moved && !fresh;
            g_counts.moved += s.moved && !fresh, g_counts.movedCameraOnly += s.moved && !fresh && g_cameraOnly;
        }

        const blend::Pair p = blend::PairOf(t.shown.level);
        choice.levels = levels;
        choice.level[0] = p.both ? p.hi : p.lo;
        const uint32_t nearer = p.both && p.mix < 0.5f ? p.lo : choice.level[0];
        ++g_counts.models[nearer < kMaxLevels ? nearer : kMaxLevels - 1];
        if (p.both) {
            ++g_counts.fading;
            g_counts.resting += !s.moved;
            choice.passes = 2;
            choice.level[1] = p.lo;
            choice.role[0] = render::drawtag::Role::kEnter, choice.role[1] = render::drawtag::Role::kLeave;
            choice.mix = p.mix, choice.mirrored = false;
        }
        const format::lod::LodData* lodData = levels->hasData ? &levels->data : nullptr;
        if (!config.particles) {
            s.particles = {};
        } else if (p.both && config.particleFade) {
            s.particles = {format::lod::ParticleBoneMask(lodData, p.lo), format::lod::ParticleBoneMask(lodData, p.hi), p.mix};
        } else {
            const uint32_t mask = format::lod::ParticleBoneMask(lodData, nearer);
            s.particles = {mask, mask, 0.0f};
        }
        return choice;
    }

    Particles ParticleLevels(CM2Scene* scene, const CM2Model* model)
    {
        if (!Current().enabled || !Current().particles || g_states.empty() || !WorldScene(scene))
            return {};
        const auto it = g_states.find(model);
        return it == g_states.end() ? Particles{} : it->second.particles;
    }

    void NoteElement(CM2Scene* scene, const M2Element& element, bool combinable, uint32_t maxInstances, M2Batch* profileBatch,
                     bool profileCombinable, uint32_t profileMaxInstances)
    {
        if (!g_sampling || !WorldScene(scene))
            return;
        // The client's own key (HashDoodadElement: the shared model, the element's index, the lighting, the colours): the
        // level rides in the index; the profile's batch keyed with its own index.
        const uint32_t level = wxl::m2::drawtag::LevelOfIndex(static_cast<uint32_t>(element.m_index));
        g_with.Add(static_cast<uint64_t>(HashDoodadElement(&element)) | static_cast<uint64_t>(level) << 32, maxInstances, combinable);
        if (!profileBatch)
            return;
        M2Element profile = element;
        profile.m_index = static_cast<int32_t>(static_cast<uint32_t>(element.m_index) & 0xFFFF);
        profile.m_batch = profileBatch;
        g_without.Add(HashDoodadElement(&profile), profileMaxInstances, profileCombinable);
    }

    void NoteGroups(CM2Scene* scene, const M2Element* elements, const uint32_t* indices, uint32_t count)
    {
        if (!Current().enabled || !WorldScene(scene))
            return;
        for (uint32_t i = 0; i < count;) {
            const M2Element& head = elements[indices[i]];
            const uint32_t n = head.m_count > 1 ? head.m_count : 1;
            ++g_draws.groups, g_draws.grouped += n;
            g_draws.levelGroups += wxl::m2::drawtag::LevelOfIndex(static_cast<uint32_t>(head.m_index)) != 0;
            i += n;
        }
    }

    void NoteDrawn(const CM2Scene* scene, uint32_t draws, uint32_t level)
    {
        if (!Current().enabled || !WorldScene(scene))
            return;
        g_draws.draws += draws;
        if (level)
            g_draws.levelDraws += draws;
    }

    void NoteBatch(uint32_t level, uint32_t triangles, uint32_t baseTriangles, render::drawtag::Role role, bool dithered)
    {
        ++g_counts.batches[level < kMaxLevels ? level : kMaxLevels - 1];
        // The frame's triangles counted once a model: the level coming in (or the only one) against the base's.
        if (role != render::drawtag::Role::kLeave)
            g_counts.triangles += triangles, g_counts.baseTriangles += baseTriangles;
        if (role != render::drawtag::Role::kNone)
            ++(dithered ? g_counts.dithered : g_counts.whole);
    }

    void Summary()
    {
        const Counts& c = g_counts;
        const LevelCounters& l = Counters();
        if (!c.frames && !l.sharedWithLevels)
            return;
        const double frames = c.frames ? static_cast<double>(c.frames) : 1.0;
        wxl::Log::Info("model LOD: {} frames; models a frame at the base / level 1 / 2 / 3: {:.1f} / {:.1f} / {:.1f} / {:.1f} ({:.1f} drawing a "
                       "lower level while theirs loads), {:.1f} in a cross-fade; batches listed a frame at the base / 1 / 2 / 3: "
                       "{:.0f} / {:.0f} / {:.0f} / {:.0f}; models hidden by the occlusion hook {:.1f}",
                       c.frames, c.models[0] / frames, c.models[1] / frames, c.models[2] / frames, c.models[3] / frames, c.loading / frames,
                       c.fading / frames, c.batches[0] / frames, c.batches[1] / frames, c.batches[2] / frames, c.batches[3] / frames,
                       c.hidden / frames);
        wxl::Log::Info("model LOD: triangles a frame of the models with distance skins {:.0f}, where their profiles draw {:.0f} ({:.1f} % "
                       "fewer)", c.triangles / frames, c.baseTriangles / frames,
                       c.baseTriangles ? 100.0 * (1.0 - static_cast<double>(c.triangles) / static_cast<double>(c.baseTriangles)) : 0.0);
        if (const Draws& d = g_draws; d.frames) {
            const double f = static_cast<double>(d.frames), s = d.sampled ? static_cast<double>(d.sampled) : 1.0;
            wxl::Log::Info("model LOD draws: model batch draws a frame {:.0f} (measured at the draw), {:.0f} of them at a level; doodad "
                           "groups a frame {:.1f} ({:.1f} batches in them), {:.1f} of them at a level",
                           d.draws / f, d.levelDraws / f, d.groups / f, d.grouped / f, d.levelGroups / f);
            wxl::Log::Info("model LOD draws, estimated on {} frames (one in eight) by the client's own combining key: {:.0f} draws a frame "
                           "with the levels, {:.0f} at the profiles alone ({:+.1f} %); doodad groups {:.1f} ({:.1f} batches) with the "
                           "levels, {:.1f} ({:.1f} batches) at the profiles",
                           d.sampled, d.withDraws / s, d.withoutDraws / s,
                           d.withoutDraws ? 100.0 * (static_cast<double>(d.withDraws) / static_cast<double>(d.withoutDraws) - 1.0) : 0.0,
                           d.withGroups / s, d.withGrouped / s, d.withoutGroups / s, d.withoutGrouped / s);
        }
        if (Current().fadeSeconds > 0.0f || c.fadesStarted) {
            const EffectCounters& e = EffectCountsNow();
            auto miss = [&](TwinMiss m) { return e.miss[static_cast<uint32_t>(m)]; };
            wxl::Log::Info("model LOD cross-fade ({} s, band {} yards): {} started, {} ended, {} turned round, {} replaced, {} cut (the "
                           "level going out not drawable), {} refused (no shader model 3, or the client without programs); batches "
                           "dithered {}, drawn whole by one level (their effect without a twin) {}; effects twinned {}, without a twin {} "
                           "(no pixel program {}, not a combiner {}, no program of ours for the combiner {}, refused by the device {}, "
                           "no effect made {})",
                           Current().fadeSeconds, Current().bandYards, c.fadesStarted, c.fadesEnded, c.fadesReversed, c.fadesReplaced,
                           c.fadesCut, c.fadesRefused, c.dithered, c.whole, e.twins, e.without, miss(TwinMiss::NoPixel),
                           miss(TwinMiss::NotCombiner), miss(TwinMiss::NotEmbedded), miss(TwinMiss::Refused), miss(TwinMiss::NoEffect));
            wxl::Log::Info("model LOD cross-fade: effects twinned / not, by the family of their pixel program: {}", EffectsByCombiner());
            wxl::Log::Info("model LOD transitions: a frame, models whose level moved {:.2f}, of them with the player still and the camera "
                           "alone moving {:.2f} (the camera turning: 0 with LodOrbit, but for a zoom); models at two levels {:.1f}, at rest "
                           "in a band {:.1f}; steps held back by the fade's pace {:.2f}, by a level not ready {:.2f}; levels taken at once "
                           "on coming into view {:.2f} (distance {}, band {} yd or {} of the start, pace {} s)",
                           c.moved / frames, c.movedCameraOnly / frames, c.fading / frames, c.resting / frames, c.timed / frames,
                           c.held / frames, c.snapped / frames, Current().orbit ? "camera's target less orbit" : "nearer of camera and player",
                           Current().bandYards, Current().bandShare, Current().fadeSeconds);
            wxl::Log::Info("model LOD jumps: levels that came ready while the level shown waited for them {} ({:.2f} a frame), the "
                           "level shown then {:.2f} levels short of its distance's on average, caught up at the fade's pace "
                           "(the pop before a fade; levels asked for {} yards ahead, LodPreloadYards)",
                           c.late, c.late / frames, c.late ? c.lateGap / static_cast<double>(c.late) : 0.0, Current().preloadYards);
        }
        wxl::Log::Info("model LOD: distance skins' opens left to a later frame {} (LodOpenBudget {} ms)", l.opensPutOff, Current().openBudgetMs);
        wxl::Log::Info("model LOD: shared models with distance skins {} (alive {}); skins read {}, failed {}, ready {}; not drawn: absent "
                       "or unreadable {}, other sections {}, other batches {}, out of their arrays {}, sections past the palette {}, past 16 bits {}; "
                       "device buffers given back after 30 s unused {}; {:.1f} MB of distance skins resident",
                       l.sharedWithLevels, LiveLevels(), l.reads, l.readsFailed, l.ready,
                       l.refused[static_cast<uint32_t>(format::lod::Mismatch::Unreadable)],
                       l.refused[static_cast<uint32_t>(format::lod::Mismatch::Sections)],
                       l.refused[static_cast<uint32_t>(format::lod::Mismatch::Batches)],
                       l.refused[static_cast<uint32_t>(format::lod::Mismatch::Ranges)],
                       l.refused[static_cast<uint32_t>(format::lod::Mismatch::Palette)],
                       l.refused[static_cast<uint32_t>(format::lod::Mismatch::Wide)], l.buffersFreed, l.residentBytes / 1048576.0);
        if (g_timedFrames) {
            const double perFrame = 1e6 * static_cast<double>(g_ticks) / static_cast<double>(g_timedFrames);
            LARGE_INTEGER f;
            QueryPerformanceFrequency(&f);
            const double us = perFrame / static_cast<double>(f.QuadPart);
            const double models = static_cast<double>(g_timedCalls) / static_cast<double>(g_timedFrames);
            wxl::Log::Info("model LOD: the level path takes {:.1f} microseconds a frame on average ({:.0f} models a frame, {:.3f} microseconds "
                           "a model; {} frames timed, one in eight)",
                           us, models, models > 0 ? us / models : 0.0, g_timedFrames);
        }
        g_counts = {};
        g_draws = {};
        g_ticks = g_timedFrames = g_timedCalls = 0;
    }
}
