// SPDX-License-Identifier: GPL-3.0-or-later
// The settings of the model physics (physics/Physics.hpp).

#pragma once

#include <wxl/Annotate.hpp>

struct WXL_SETTINGS("ModernM2") ModernM2PhysicsSettings
{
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
    /// the wind at its place as a rigid-body engine's wind force pushes a shape: 0.5 x this density x the shape's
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
};
