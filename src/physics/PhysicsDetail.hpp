// SPDX-License-Identifier: GPL-3.0-or-later
// Declarations shared by the pieces of the physics hooks (Physics.cpp: rigs and settings; PhysicsStep.cpp: the frame
// stepping; PhysicsLegs.cpp: a wearer's legs; PhysicsSpace.cpp: the bone spaces): the settings, the rigs made of the files
// read and the lock over them, the legs, the affine transforms between bone matrices and poses. Not part of the
// module's interface.

#pragma once

#include "physics/Physics.hpp"
#include "physics/Solver.hpp"

#include <memory>
#include <shared_mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace wxl_modern_m2::physics
{
    namespace detail
    {
        extern Config g_config;
        extern Params g_params;

        /// A shared model's rig, made bodies (kept until the shared model goes).
        struct Rig
        {
            Prepared prepared;
            std::string file;
        };

        extern std::shared_mutex g_rigLock;
        extern std::unordered_map<const void*, std::unique_ptr<Rig>> g_rigs;

        /// A wearer's legs (retail's files give no such shape; see Physics.hpp): per leg, the bones whose
        /// pivots make it, foot first, up to the bone below the one both feet hang from (the pelvis).
        struct Legs
        {
            std::vector<std::vector<uint16_t>> chains;
        };

        extern std::shared_mutex g_legLock;
        extern std::unordered_map<const void*, std::unique_ptr<Legs>> g_legs; ///< by the wearer's shared model

        /// The rig made of a shared model's file, or null.
        const Rig* RigOf(const void* shared);

        /// A wearer's legs, found from its shared model's bones at the first call and kept (PhysicsLegs.cpp).
        const Legs* LegsOf(const client::CM2Shared* shared);

        /// A row-vector affine transform (C44Matrix without its last column): p' = p * m + t.
        struct Affine
        {
            float m[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
            float t[3] = {};
        };

        // PhysicsSpace.cpp
        Affine FromMatrix(const client::C44Matrix& c);
        void ToMatrix(const Affine& a, client::C44Matrix& c);
        Affine Then(const Affine& a, const Affine& b);
        bool Inverse(const Affine& a, Affine& o);
        V3 Point(const float* p, const Affine& a);
        Pose PoseFromView(const client::C44Matrix& bone, const Affine& viewInv, const double* origin, const V3& rest);
        Affine ViewFromPose(const Pose& pose, const V3& rest, const double* origin, const Affine& view);
    }
}
