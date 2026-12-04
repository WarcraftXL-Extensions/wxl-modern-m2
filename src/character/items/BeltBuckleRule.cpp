// SPDX-License-Identifier: GPL-3.0-or-later
// Which model of a waist display is its buckle (character/items/BeltBuckles.hpp), without the client.

#include "character/items/BeltBuckles.hpp"

#include <utility>

namespace wxl_modern_m2::character::items::buckles
{
    namespace
    {
        bool AttachedSlot(const Display& display, uint32_t m) { return display.modelRes[m] && display.modelType[m] == 0; }
    }

    Choice Choose(Source& source, const Display& display, const Wearer& wearer, SkinnedFile skinned, void* context)
    {
        Choice out;
        bool taken = false;
        for (uint32_t m = 0; m < 2; ++m)
        {
            if (!AttachedSlot(display, m))
                continue;
            Model model;
            const bool found = AttachedModel(source, display, m, wearer, -1, model);
            // A file skinned to the character is the belt's collection: neither the buckle nor a second one.
            if (found && skinned && skinned(context, model.fdid))
            {
                out.skinnedIndex = static_cast<int32_t>(m);
                out.skinnedFile = model.fdid;
                continue;
            }
            if (taken)
            {
                out.otherLeft = true;
                continue;
            }
            taken = true;
            out.modelIndex = m;
            out.kind = found ? Kind::Attached : Kind::NoFile;
            out.model = std::move(model);
        }
        return out;
    }

    uint16_t ShownGeoset(const Display& display)
    {
        const int32_t variant = display.geosetOverride ? display.geosetOverride : static_cast<int32_t>(display.attachGeoset[0]);
        const int32_t value = 1 + variant;
        return value >= 1 && value <= 99 ? static_cast<uint16_t>(1800 + value) : uint16_t{0};
    }
}
