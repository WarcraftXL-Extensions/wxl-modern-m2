// SPDX-License-Identifier: GPL-3.0-or-later
// Physics (setting Physics): a newer model's rig (its PFDC chunk, or the .phys file its PFID names) read when the model
// loads, and the model's bodies simulated in CM2Model::AnimateMT, once its bones are done, by the shared solver
// (physics/Solver.hpp). One model the client draws, one simulation: an item, a 3D cloak, a creature, a doodad, the
// copies in a portrait or a model frame each their own.
//
// The world's place of a bone is its matrix (the scene's view space, as AnimateMT makes every bone) times the scene's
// m_viewInv (CM2Scene +0xC4, written by CM2Scene::Animate before any model is animated: Wow.exe 0x00821AA9 to
// 0x00821ABB, before CM2Cache::BeginThread 0x00821ADB), as the client places its own particles (CM2Model::
// AnimateParticleST 0x00830C3C to 0x00830C6F) and CM2Model::GetAnimatedWorldTransform (0x006F1D20). The simulated
// bodies are written back to their bones (and their bones' descendants) in view space; the bones of no other model
// are touched: an attached model's bones are its own, never its parent's.
//
// The simulation starts again from the animated pose when the model's scene, file, parent or attachment changes, when
// its scene's clock jumps or stalls (over kResetGapMs) and when a body that follows its bone jumps (PhysicsResetDistance).
//
// Collisions (PhysicsCollisions): the rig's own shapes (Solver.hpp), and the wearer's legs. Retail's files carry the
// wearer's body only as shapes on the bodies that follow their bones (centaur capes: a capsule up the back and one along
// the horse; a kobold onesie, a turtle shell, belts: the back or the belly); none of the 628 collections, capes and belts
// of the 12.1.7 references has a leg, and the character models (humanmale_hd and the others) have no PFDC. The legs
// are therefore made here (PhysicsLegRadius): from the wearer's foot attachments (47, 48) up its bones to the
// pelvis, each pivot where its bone carries it this frame.
//
// Wind: the moving shapes of a model of the world's scene are pushed by the air of the wind (wind/Wind.hpp) at the
// model's place, by quadratic drag on the projected area (Solver.hpp WindForce; PhysicsAirDensity, PhysicsRunDrag). A
// model of another scene (a portrait, the character frame, the selection and creation screens) has no wind: its space
// is not the world's.

#pragma once

#include "client/Types.hpp"

#include <cstdint>

struct ModernM2PhysicsSettings;

namespace wxl_modern_m2::bind
{
    struct ModelSide;
}

namespace wxl_modern_m2::physics
{
    /// The settings (followed live, but `weightless`: read as a rig loads).
    struct Config
    {
        bool on = true;
        int stepHz = 240;
        float gravity = 10.7f;
        float damping = 0.0f;
        float bodyDamping = 1.25f; ///< chosen by eye
        float restSpring = 1.0f;
        bool weightless = true;
        bool idleMotors = false;
        float maxDistance = 100.0f; ///< yards from the camera; 0: no limit
        int maxModels = 64;         ///< models simulated a frame at most
        float resetDistance = 4.0f;
        bool collisions = true;   ///< the rig's shapes kept apart and off the wearer's legs
        float legRadius = 0.09f;  ///< the wearer's legs' thickness, of a leg's length; 0: none
        float airDensity = 12.0f; ///< the wind's push on the moving shapes (the wind's; chosen on the bench); 0: no wind
        float runDrag = 0.0f;     ///< the share of the body's own run the air resists (the drag factor); 0: the validated look
    };

    /// A clock gap after which a model starts again from its animated pose (a quarter second, a choice).
    inline constexpr uint32_t kResetGapMs = 250;

    void Configure(const Config& c);
    /// The settings (physics/PhysicsSettings.hpp) read into a Config, at start and at each change.
    void Configure(const ModernM2PhysicsSettings& settings);
    bool On();

    /// From CM2Shared::FinishLoading, a newer model's bones parsed and its global flag 0x20 set (the
    /// client's own flag for loading the model's physics data): its rig read from its PFDC chunk or its PFID's .phys file and kept for its models. Never from AnimateMT.
    void Load(client::CM2Shared* shared, const bind::ModelSide& side);

    /// From CM2Shared's destructor: its rig dropped.
    void Forget(const void* shared);

    /// From CM2Model::AnimateMT, its bones done, when one of its bones has flag 0x400 (the physics drives it). Any
    /// thread: one model at a time on it.
    void Animate(client::CM2Model* model);

    /// Once a frame on the main thread, outside the animation phase: the minute's line, the states of models gone.
    void Frame();

    /// At the start of every scene's CM2Scene::Animate (main thread, before its animation phase): PhysicsMaxModels
    /// counts afresh for that scene's models.
    void SceneAnimated();

    /// Rigs read and refused (no body to move, a file not read) since start (for the tests).
    struct LoadCounts
    {
        uint32_t read = 0, refused = 0, bodies = 0, moving = 0;
    };
    LoadCounts Loaded();
}
