// SPDX-License-Identifier: GPL-3.0-or-later
// The chunks of a physics file (.phys, tags reversed on disk): bodies, shapes and joints, none of them the
// client's (it has no model physics).

#include "format/Tables.hpp"

namespace wxl_modern_m2::format::phys
{
    namespace
    {
        constexpr uint32_t T(const char (&text)[5]) { return wxl::formats::Tag(text); }

        constexpr Handler Row(const char (&tag)[5], uint32_t fixed, const char* name)
        {
            return {FileKind::Phys, Scope::Chunk, T(tag), 0, 0, 0, fixed, CountOf::None, false, false,
                    Destination::Extension, name};
        }

        const Handler kPhys[] = {
            Row("PHYS", 2, "PhysicsVersion"), Row("PHYT", 4, "PhysicsType"),   Row("PHYV", 0, "PhysicsV"),
            Row("BODY", 0, "Bodies"),         Row("BDY2", 0, "BodiesV2"),      Row("BDY3", 0, "BodiesV3"),
            Row("BDY4", 0, "BodiesV4"),       Row("SHAP", 0, "Shapes"),        Row("SHP2", 0, "ShapesV2"),
            Row("BOXS", 0, "Boxes"),          Row("CAPS", 0, "Capsules"),      Row("SPHS", 0, "Spheres"),
            Row("PLYT", 0, "Polytopes"),      Row("JOIN", 0, "Joints"),        Row("WELJ", 0, "WeldJoints"),
            Row("WLJ2", 0, "WeldJointsV2"),   Row("WLJ3", 0, "WeldJointsV3"),  Row("SPHJ", 0, "SphericalJoints"),
            Row("SHOJ", 0, "ShoulderJoints"), Row("SHJ2", 0, "ShoulderJointsV2"), Row("PRSJ", 0, "PrismaticJoints"),
            Row("PRS2", 0, "PrismaticJointsV2"), Row("REVJ", 0, "RevoluteJoints"), Row("REV2", 0, "RevoluteJointsV2"),
            Row("DSTJ", 0, "DistanceJoints"),
        };
    }

    std::span<const Handler> PhysHandlers() { return kPhys; }
}
