// SPDX-License-Identifier: GPL-3.0-or-later
// Whether a display known alone is drawn with the retail ItemDisplayInfo of its id (character/items/RetailDisplayRule.hpp).

#include "character/items/RetailDisplayRule.hpp"

#include "wxl/offsets/ItemDisplayInfoRec.hpp"

#include <cstring>

// The client's record holds 32-bit pointers (Wow.exe is x86): read as this module is built.
static_assert(sizeof(const char*) == 4, "ItemDisplayInfoRec is read with 32-bit string pointers");

namespace wxl_modern_m2::character::items::retail_display
{
    using namespace ::wxl::offsets::ItemDisplayInfoRec::fields;

    namespace
    {
        bool Empty(const uint8_t* record, uint32_t at)
        {
            const char* s;
            std::memcpy(&s, record + at, sizeof s);
            return !s || !*s;
        }
    }

    bool DrawsNothing(const uint8_t* record)
    {
        for (uint32_t m = 0; m < 2; ++m)
            if (!Empty(record, m_modelName_0 + 4 * m) || !Empty(record, m_modelTexture_0 + 4 * m))
                return false;
        for (uint32_t s = 0; s < 8; ++s)
            if (!Empty(record, m_texture + 4 * s))
                return false;
        return true;
    }

    Verdict Judge(const uint8_t* record, bool namedByItem, bool retail, bool iconOnlyRows)
    {
        if (!retail)
            return Verdict::NoRetail;
        if (!record)
            return Verdict::Absent;
        if (!DrawsNothing(record))
            return Verdict::Drawn;
        if (namedByItem)
            return Verdict::NamedByItem;
        return iconOnlyRows ? Verdict::IconOnly : Verdict::IconOnlyOff;
    }

    const char* Name(Verdict v)
    {
        switch (v)
        {
            case Verdict::NoRetail: return "no retail row";
            case Verdict::Absent: return "no row of ItemDisplayInfo.dbc";
            case Verdict::IconOnly: return "a row of ItemDisplayInfo.dbc that draws nothing, named by no item of Item.dbc";
            case Verdict::Drawn: return "a row of ItemDisplayInfo.dbc that draws";
            case Verdict::NamedByItem: return "a row of ItemDisplayInfo.dbc that draws nothing, named by an item of Item.dbc";
            case Verdict::IconOnlyOff: return "a row of ItemDisplayInfo.dbc that draws nothing (RetailItemsIconOnlyRows off)";
        }
        return "?";
    }

    Effects EffectsOf(uint32_t visual, uint32_t particleColor, bool visualKnown, bool colorKnown)
    {
        Effects e;
        e.visual = visual && visualKnown ? visual : 0;
        e.particleColor = particleColor && colorKnown ? particleColor : 0;
        e.visualDropped = visual && !visualKnown;
        e.colorDropped = particleColor && !colorKnown;
        return e;
    }

    Effects MergeEffects(const Effects& retail, uint32_t rowVisual, uint32_t rowColor)
    {
        Effects e = retail;
        if (!e.visual)
            e.visual = rowVisual;
        if (!e.particleColor)
            e.particleColor = rowColor;
        return e;
    }

    void WriteEffects(uint8_t* record, const Effects& effects)
    {
        std::memcpy(record + m_itemVisual, &effects.visual, sizeof effects.visual);
        std::memcpy(record + m_particleColorID, &effects.particleColor, sizeof effects.particleColor);
    }
}
