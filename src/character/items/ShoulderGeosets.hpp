// SPDX-License-Identifier: GPL-3.0-or-later
// Which of a retail shoulder model's geoset group 26 variants a display shows, device-free.
//
// A shoulder file may hold two variants of its group 26, 2601 and 2602 (12.1.7: shoulder_plate_raidwarriorgoblin_d_01,
// item 228855: the same 828-triangle body twice, 2601 plain, 2602 with an emissive layer of texture type 3 and glowing
// cards). The client shows every geoset of an attached model, so both are drawn: in the 00 skin they lie on each other
// and the plain one, listed transparent by its animated texture weight, is drawn last and hides the glow; in the
// _lod01 to _lod03 skins they are cut apart differently and cross. One of them is shown here.
//
// The rule (not confirmed: the retail client's code is not read): AttachmentGeosetGroup[0] not 0 names the variant
// (2601 + value, the collections' rule, as the helm's); at 0, the variant whose batches draw a runtime texture type
// (past 0) the other variant's do not, and that the display gives (ItemDisplayInfoModelMatRes, or ModelMaterialResources
// for type 2), else 2601. Borne out by the 12.1.7 tables (the 212 shoulder displays of a file holding both):
// none has an AttachmentGeosetGroup[0] other than 0; the goblin file's 19 displays all give type 3, which only 2602's
// body draws (2601's draw type 2 alone); shoulder_mail_raidshamanmidnight_d_01's 2602 alone draws type 4, which 73 of
// its 85 displays give and 12 do not; the 108 others (raidevokerdragon, raidevokermidnight, raidshamannerubian,
// raidwarrioremerald, raidpaladindragon) have variants drawing the same types: 2601.
// The documented ItemDisplayInfo geoset group values (8.3.0): 26 "0 No Geoset; 1 Show Shoulders; >= 2 Non-Mythic only;
// 3 Mythic", not enough to name the variant of a display.

#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace wxl_modern_m2::character::items::shoulders
{
    /// A file's group 26 variants and the runtime texture types (past 0) each one's batches draw.
    struct Variants
    {
        struct Variant
        {
            uint16_t geoset = 0;
            std::vector<uint32_t> types;   ///< sorted, unique
        };
        std::vector<Variant> list;   ///< sorted by geoset
        bool readable = false;
    };

    /// Read from a chunked or plain M2 (its MD21 or MD20 data: textures 0x50, textureCombos 0x80) and its 00 skin
    /// (submeshes 0x1C of 48 bytes, batches 0x24 of 24: section +4, texture count +0x0E, combo index +0x10).
    Variants Read(const uint8_t* m2, size_t m2Size, const uint8_t* skin, size_t skinSize);

    /// The variant a display shows: 0 to leave the group as the file has it (fewer than two variants, or the file
    /// unreadable). `attach0` is AttachmentGeosetGroup[0]; `given` the texture types the display gives.
    uint16_t Choose(const Variants& v, int32_t attach0, const std::vector<uint32_t>& given);
}
