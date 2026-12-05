// SPDX-License-Identifier: GPL-3.0-or-later
// CCharacterComponent_GeosRenderPrep: the geosets a character component's model shows, in three parts: the body (the
// client's rule, or the retail look when the model is a newer one of a ChrModel), the client's equipment rule (the
// groups below 2000, the client's constants), then the retail additions (the feet, the items of the groups past 20).
// Every geoset is set through CM2Model::SetGeometryVisible's entry point, in the order below (a model still loading
// queues the calls and replays them in that order); CM2Model::OptimizeVisibleGeometry once at the end, then the
// component's flag 0x4 (geosets to decide) cleared, its other bits kept. Nothing tests that flag on entry: the caller
// does.
//
// Beside the client's rule: the retail look (its body, textures, face bones, skinned models and the looks service's
// notice); the fallback of a newer model of no ChrModel; the feet at 2002 and the retail items past group 20; the
// cloak's value as the look changes it; an item's group replaced only when the model's read skin has the item's
// geoset (ShowItemGeoset), the boots' 901 shown before 501 to 599 are hidden (the same state, the calls in another
// order). With retail characters off, only the item groups' replacement differs from the client's.

#include "character/looks/CharacterGeosets.hpp"

#include "character/items/RetailItems.hpp"
#include "character/looks/CharacterGeosetsInternal.hpp"
#include "character/looks/FaceBones.hpp"
#include "character/looks/Looks.hpp"
#include "character/looks/SkinnedModels.hpp"
#include "character/sheet/SkinSheet.hpp"

#include <cstdint>

namespace wxl_modern_m2::character
{
    using namespace wxl_modern_m2::client;
    using namespace detail;

    namespace
    {
        constexpr uint32_t kGeosetsPending = 0x4; ///< m_flags: the geosets are to be decided again
        constexpr uint32_t kPantsHidden = 0x20;   ///< m_flags: the pants and the belt are hidden
        constexpr uint32_t kTabardPreview = 0x40; ///< m_flags: the tabard is previewed
        constexpr uint32_t kForearmCover = 0x7E;  ///< bits 1 to 6 of the forearm section's layer mask
        constexpr uint32_t kBodyGeosets = 19;     ///< m_data_m_geosets' length
        constexpr uint32_t kEyeEffects = 17;      ///< the body geoset of the eye effects
        constexpr uint32_t kEyeGlow = 1703;       ///< shown there for a glow

        /// A worn item's three geoset groups (ItemDisplayInfoRec m_geosetGroup), each 0 for an empty slot or a display
        /// of no row.
        struct Worn
        {
            uint32_t g0 = 0, g1 = 0, g2 = 0;

            Worn(const Component& c, uint32_t slot)
            {
                ItemDisplay rec;
                if (!ItemRecord(c.Item(slot), rec))
                    return;
                g0 = rec.Group(0);
                g1 = rec.Group(1);
                g2 = rec.Group(2);
            }
        };

        /// The items the equipment rule reads, each read once.
        struct Outfit
        {
            Worn shirt, chest, belt, pants, boots, gloves, tabard, cape;

            explicit Outfit(const Component& c)
                : shirt(c, kShirt), chest(c, kChest), belt(c, kBelt), pants(c, kPants), boots(c, kBoots), gloves(c, kGloves),
                  tabard(c, kTabard), cape(c, kCape)
            {
            }
        };

        void ShowOne(CM2Model* model, uint32_t geoset) { Show(model, geoset, geoset, 1); }

        /// The client's body: every geoset up to 2000 hidden, geoset 0 and the component's 19 shown (the glow's 1703 for
        /// the eye effects); then the fallback of a newer model of no ChrModel. True when that fallback applied.
        bool ShowClientBody(CM2Model* model, const Component& c, bool eyeGlow)
        {
            Show(model, 0, 2000, 0);
            ShowOne(model, 0);
            for (uint32_t i = 0; i < kBodyGeosets; ++i)
                ShowOne(model, i == kEyeEffects && eyeGlow ? kEyeGlow : c.Geoset(i));
            return FallbackPastStock(model, c);
        }

        /// The retail body: every geoset hidden, the look shown, the helmet's groups hidden (the retail helmet's, else the
        /// client's table's); the look's textures, face bones and skinned models; the looks service told.
        void ShowRetailBody(CM2Model* model, const Component& c, const Look& look)
        {
            Show(model, 0, 0xFFFF, 0);
            ShowLook(model, look);
            if (!items::HideUnderRetailHelm(model, c.Item(kHead), c.Race(), c.Sex()))
                HideUnderHelm(model, c);
            BindLookTextures(model, look);
            face::Apply(model, look);
            skinned::Apply(model, look);
            looks::GeosetsDecided(c.p, look, skin::Composes(c.p));
        }

        /// The client's equipment rule (the groups below 2000), each item group replaced through ShowItemGeoset. `look`:
        /// the retail look (the cloak's value as it changes it), null for the client's body. Sums wrap at 32 bits.
        void ShowEquipment(CM2Model* model, const Component& c, const Outfit& o, const Look* look)
        {
            const uint32_t flags = c.Flags();
            const bool pantsShown = !(flags & kPantsHidden);

            // Hands: the gloves in place of their group, else the chest's sleeves.
            if (o.gloves.g0)
                ShowItemGeoset(model, 401, 499, 401 + o.gloves.g0);
            else if (o.chest.g0)
                ShowOne(model, 801 + o.chest.g0);

            // The shirt's sleeves, when no layer of the forearm section covers them.
            if (!(c.ArmLowerLayers() & kForearmCover) && o.shirt.g0)
                ShowOne(model, 801 + o.shirt.g0);

            // The lower body: a robe or a skirt, else the boots or the pants' legs, then the tabard worn.
            const bool robe = o.chest.g2 != 0;
            const bool skirt = pantsShown && o.pants.g2 != 0;
            bool tabardWorn = false;
            if (robe || skirt)
            {
                Show(model, 501, 599, 0);
                Show(model, 902, 999, 0);
                Show(model, 1100, 1199, 0);
                Show(model, 1300, 1399, 0);
                ShowOne(model, 1301 + (robe ? o.chest.g2 : o.pants.g2));
            }
            else
            {
                if (o.boots.g0)
                {
                    ShowOne(model, 901);
                    ShowItemGeoset(model, 501, 599, 501 + o.boots.g0);
                }
                else if (pantsShown && o.pants.g1)
                    ShowOne(model, 901 + o.pants.g1);
                else
                    ShowOne(model, 901);
                if (o.tabard.g0)
                {
                    ShowOne(model, 1201 + o.tabard.g0);
                    tabardWorn = true;
                }
            }

            // The tabard previewed.
            if (flags & kTabardPreview)
            {
                ShowOne(model, 1201);
                if (!robe && !skirt)
                    ShowOne(model, 1202);
            }

            // Without a robe: the shirt's lower part, then the pants' (a large value, compared signed, over the robe group).
            if (!robe)
            {
                if (o.shirt.g1 && !tabardWorn)
                    ShowOne(model, 1001 + o.shirt.g1);
                if (pantsShown && o.pants.g0)
                {
                    if (static_cast<int32_t>(o.pants.g0) >= 3)
                    {
                        Show(model, 1300, 1399, 0);
                        ShowOne(model, 1101 + o.pants.g0);
                    }
                    else if (!tabardWorn)
                        ShowOne(model, 1101 + o.pants.g0);
                }
            }

            if (o.cape.g0)
                ShowItemGeoset(model, 1500, 1599, 1500 + ItemGeosetValue(look, kCloakGroup, o.cape.g0 + 1));
            if (o.belt.g0)
                ShowItemGeoset(model, 1800, 1899, 1801 + o.belt.g0);
        }
    }

    void __fastcall CCharacterComponent_GeosRenderPrep(void* self, void* /*edx*/)
    {
        const Component c{static_cast<uint8_t*>(self)};
        CM2Model* model = c.Model();
        const bool eyeGlow = EyeGlowOf(c);

        Look look;
        const bool retail = RetailLookOf(c, eyeGlow, look);
        bool fallback = false;
        if (retail)
            ShowRetailBody(model, c, look);
        else
            fallback = ShowClientBody(model, c, eyeGlow);

        const Outfit outfit(c);
        ShowEquipment(model, c, outfit, retail ? &look : nullptr);

        // The retail additions: the feet under boots, then the items' groups past 20.
        if ((retail || fallback) && outfit.boots.g0)
            ShowItemGeoset(model, 2001, 2099, 2002);
        if (retail)
        {
            uint32_t worn[12];
            for (uint32_t slot = 0; slot < 12; ++slot)
                worn[slot] = c.Item(slot);
            items::ShowRetailGeosets(model, worn, c.Race(), c.Sex());
        }

        stock::OptimizeVisibleGeometry(model, nullptr);
        c.Flags() &= ~kGeosetsPending;
    }
}
