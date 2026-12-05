// SPDX-License-Identifier: GPL-3.0-or-later
// The client's walk of the map object placements (CMap::QueryTrisMapObjDefs) made again for a projected batch's box,
// over the whole list or over the placements kept for the box, and the list's signature (DecalQueryCacheInternal.hpp).

#include "render/DecalQueryCacheInternal.hpp"

#include "wxl/offsets/C33Matrix.hpp"
#include "wxl/offsets/C44Matrix.hpp"
#include "wxl/offsets/CMapObj.hpp"
#include "wxl/offsets/CWorldMath.hpp"
#include "wxl/offsets/free/O.hpp"

#include <cfloat>
#include <cstdint>
#include <cstring>
#include <vector>

namespace wxl_modern_m2::render::decalquery::detail
{
    namespace
    {
        uint8_t* First() { return *reinterpret_cast<uint8_t* const*>(kListHead); }
        uint8_t* Next(uint8_t* def) { return *reinterpret_cast<uint8_t* const*>(def + *reinterpret_cast<const int32_t*>(kListLink) + 4); }
        bool End(const uint8_t* def) { return !def || (reinterpret_cast<uintptr_t>(def) & 1); }
    }

    uint64_t Sign(uint64_t& count)
    {
        uint64_t h = 1469598103934665603ull;
        count = 0;
        for (uint8_t* def = First(); !End(def); def = Next(def)) {
            uint32_t v[6];
            v[0] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(def));
            v[1] = *(def + kDefFlags);
            v[2] = *reinterpret_cast<const uint32_t*>(def + kDefOwner);
            std::memcpy(&v[3], def + kDefInvMat + off::C44Matrix::fields::d0, 12);   // its inverse's translation row (d0, d1, d2)
            for (uint32_t x : v)
                h = (h ^ x) * 1099511628211ull;
            ++count;
        }
        return h;
    }

    bool Walk(const Box& box, void* triData, uint32_t flags, const std::vector<uint8_t*>* defs, std::vector<uint8_t*>* reached,
              uint64_t& walked, std::vector<Reach>* reach)
    {
        // The centre and the extents as the client's x87 code makes them (0x007A6971 on): (b + t) * 0.5 kept in a register,
        // the box less it, each stored to a float. The register's precision is the thread's x87 control word: 24 bits
        // (Direct3D's default) rounds the sum and the difference to floats; 53 or 64 bits hold them exactly (two floats'
        // sum and half difference are exact in a double), each rounded once when stored.
        unsigned int x87 = 0, sse = 0;
        __control87_2(0, 0, &x87, &sse);
        const bool single = (x87 & _MCW_PC) == _PC_24;
        Vec3 centre;
        Box extents;
        const float* lo = &box.b.x;
        const float* hi = &box.t.x;
        float* outC = &centre.x;
        float* outB = &extents.b.x;
        float* outT = &extents.t.x;
        for (int a = 0; a < 3; ++a) {
            if (single) {
                const float cf = (lo[a] + hi[a]) * 0.5f;
                outC[a] = cf, outB[a] = lo[a] - cf, outT[a] = hi[a] - cf;
            } else {
                const double cd = (static_cast<double>(lo[a]) + static_cast<double>(hi[a])) * 0.5;
                outC[a] = static_cast<float>(cd);
                outB[a] = static_cast<float>(static_cast<double>(lo[a]) - cd);
                outT[a] = static_cast<float>(static_cast<double>(hi[a]) - cd);
            }
        }
        Box local{};   // zero once before the loop, as the client's
        bool result = false;
        size_t at = 0;
        uint8_t* def = defs ? (defs->empty() ? nullptr : (*defs)[0]) : First();
        while (defs ? at < defs->size() : !End(def)) {
            if (defs)
                def = (*defs)[at];
            ++walked;
            void* root = *reinterpret_cast<void* const*>(def + kDefOwner);
            if (!(*(def + kDefFlags) & 0x20) && root) {
                Vec3 localCentre;
                reinterpret_cast<MulVecMatFn>(off::operator_mul_4C21B0)(&localCentre, &centre, def + kDefInvMat);
                C33 rotation;
                reinterpret_cast<C33FromC44Fn>(off::C33Matrix::ctor_4C51B0)(&rotation, nullptr, def + kDefInvMat);
                reinterpret_cast<TransformFn>(off::CWorldMath::TransformAABox)(&rotation, &extents, &local);
                local.b.x = local.b.x + localCentre.x, local.b.y = local.b.y + localCentre.y, local.b.z = local.b.z + localCentre.z;
                local.t.x = local.t.x + localCentre.x, local.t.y = local.t.y + localCentre.y, local.t.z = local.t.z + localCentre.z;
                if (reinterpret_cast<TestBoundsFn>(off::CMapObj::TestBounds)(root, nullptr, &local)) {
                    if (reached)
                        reached->push_back(def);
                    if (reach) {
                        Reach r;
                        r.def = def, r.root = static_cast<const uint8_t*>(root), r.local = local;
                        GroupsUnder(r.root, local, r.groups);
                        reach->push_back(std::move(r));
                    }
                    result |= reinterpret_cast<GetTrisFn>(off::CMapObj::GetTris)(root, nullptr, &local, flags, triData, def);
                }
            }
            if (defs)
                ++at;
            else
                def = Next(def);
        }
        return result;
    }
}
