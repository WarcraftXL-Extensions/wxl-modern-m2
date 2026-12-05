// SPDX-License-Identifier: GPL-3.0-or-later
// The doodads' fade distances brought to the view's end (DoodadFadeFarClipReference, DoodadFadeExponent, DoodadFadeBand).
//
// The client (Wow.exe 3.3.5a 12340):
//   - CMapDoodadDef::UpdateBounds (0x007BDB10) gives each doodad a fade level by the largest side of its world box:
//     0 up to 1 yard, 1 up to 4, 2 up to 15, 3 up to 100, 4 above (CWorldView::s_fadeSize 0x00ADF378).
//   - The cull (CullDoodads 0x007987A0, CullDoodadsExterior 0x00799980, CullDoodadsInterior 0x00799B70) keeps a doodad
//     while the level of its distance (CWorldView::GetFadeLevelForDistance 0x0078FB60: the first level whose
//     s_fadeDistSqr exceeds the distance squared; the 33.3 yard sort bucket's, the chunk's or the map object group's)
//     is not above its own: a level-k doodad is drawn up to s_fadeDist[k], a level-4 one always.
//   - CWorldScene::AddDoodadDefModelToModelScene (0x00791CB0): with CWorld::enables & 0x4000 (the objectFade CVar,
//     CWorldParam::ObjectFadeCallback 0x0078DB90) the doodad fades out over its own distance from s_fadeDistMin[k]
//     (s_fadeDist - s_fadeRangeDefault: 5, 10, 15, 20, 50 yards) to s_fadeDist[k], written to CM2Model::m_fadeAlpha;
//     without it, it pops.
//   - CWorldScene::ScaleFadeDist (0x0078F570), the environmentDetail CVar's callback (0.5 to 1.5), sets levels 1 to 3
//     to s_fadeDistDefault (30, 100, 200, 750, 1250) times it, levels 0 and 4 as they are.
// Here levels 1 to 4 are multiplied once more by min(1, World::s_farClip / reference) ^ exponent: the client's own values
// (its CVars' result, taken again whenever it writes them) brought down with the view's end; and each fades out over
// `band` of its distance when that is wider than the client's range (s_fadeRangeDefault, which the fade itself reads).
// Level 0 is left as it is.
//
// The fade is the doodad's distance fade lod/FadeSource.hpp tells from a unit's alpha: the levels' screen door draws it
// (lod/FadeAlpha.hpp), a wider band a longer screen door, never the blended pass a unit's alpha gets.

#pragma once

#include <algorithm>
#include <cmath>

struct ModernM2LodSettings;

namespace wxl_modern_m2::lod::doodadfade
{
    /// The client's fade levels (CWorldScene::s_fadeDist and its neighbours hold 5 floats each).
    inline constexpr int kLevels = 5;
    /// The least distance between the fade's start and the camera: the fade starts ahead of it.
    inline constexpr float kNearMargin = 5.0f;

    /// The fade of levels 1 to 4 (level 0 left as the client has it).
    struct Fade
    {
        float end[kLevels] = {};  ///< where a doodad of the level is gone (s_fadeDist)
        float band[kLevels] = {}; ///< the width of its fade out (s_fadeRangeDefault)
        float factor = 1.0f;      ///< min(1, farClip / reference) ^ exponent
        float exponent = 0.0f;    ///< the exponent used (within 0 to 1)
        float share = 0.0f;       ///< the band's share used (within 0 to 0.5)
    };

    /// The rule alone, device-free: the client's ends and ranges brought down with the far clip. `reference` 0 (or a far
    /// clip that is not a positive number) keeps the client's ends; the band is the client's range, or `share` of the
    /// end when wider; the end is at least the band and kNearMargin more.
    inline Fade Scale(const float clientEnd[kLevels], const float clientRange[kLevels], float farClip, float reference,
                      float exponent, float share)
    {
        Fade fade;
        fade.exponent = std::clamp(exponent, 0.0f, 1.0f);
        fade.share = std::clamp(share, 0.0f, 0.5f);
        const float ratio =
            reference > 0.0f && std::isfinite(farClip) && farClip > 0.0f ? std::min(1.0f, farClip / reference) : 1.0f;
        fade.factor = std::pow(ratio, fade.exponent);
        for (int k = 1; k < kLevels; ++k)
        {
            const float end = clientEnd[k] * fade.factor;
            fade.band[k] = std::max(clientRange[k], fade.share * end);
            fade.end[k] = std::max(end, fade.band[k] + kNearMargin);
        }
        return fade;
    }

    /// Takes the settings, read live at each world pass; logs the rule.
    void Install(const ModernM2LodSettings* settings);

    /// At the start of each world pass, before the client's cull: the client's ends taken again when it wrote them, the
    /// fade written when it differs from what is there; logs each change.
    void NewFrame();
}
