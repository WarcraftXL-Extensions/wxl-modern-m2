// SPDX-License-Identifier: GPL-3.0-or-later
// The settings of the wind (wind/Wind.hpp).

#pragma once

#include <wxl/Annotate.hpp>

struct WXL_SETTINGS("ModernM2") ModernM2WindSettings
{
    /// The wind the models' physics reads: one wind for the player's zone, from retail's WindSettings rows (the
    /// weather's, else the area's, else WindDefaultSettings), walking within each row's variances (the rows' fields are
    /// named, their use is not confirmed), blown harder by the client's rain, snow and sand. Off: still air (speed 0).
    /// Followed live; the log's "wind" lines give the row and the speeds each minute.
    WXL_SETTING() bool Wind = true;
    /// Wind: retail's BaseMag (and its gusts) to yards a second (retail's unit is not known). Followed live.
    WXL_SETTING(range(0, 5), step = 0.05) float WindSpeedScale = 1.0f;
    /// Wind: under a weather that names no wind row of its own (every weather the server sends today: Weather.db2 3 to
    /// 8, 22, 41, 42, 86 have none), the speed times 1 + this x the weather's intensity (0 to 1, as the client blends
    /// it): a heavy storm blows three times harder at 2. 0: the weather does not change the wind. Followed live.
    WXL_SETTING(range(0, 10), step = 0.1) float WindStormGain = 2.0f;
    /// Wind: the WindSettings row where neither the weather nor the area names one (what retail blows there is not
    /// known; 1: base 5, gusts 0 to 11, toward +y). While WindSettings.db2 is not deployed, row 1's numbers are built
    /// in. Followed live.
    WXL_SETTING(range(0, 200), step = 1) int WindDefaultSettings = 1;
    /// Wind: the travelling gusts of a point's wind (the wind sampled at a point, what the models feel): its speed times 1 + this x
    /// a smooth noise carried along the wind at the wind's speed. 0: the zone's wind everywhere. Followed live.
    WXL_SETTING(range(0, 1), step = 0.05) float WindGustWave = 0.3f;
    /// Wind: the travelling gusts' length along the wind, yards. Followed live.
    WXL_SETTING(range(4, 200), step = 1) float WindGustWavelength = 12.0f;
    /// Wind (developer, to look at it): a fixed speed in yards a second, toward WindForceHeading, in place of the
    /// field's (still gusting along WindGustWave). -1: the field's. Followed live.
    WXL_SETTING(range(-1, 60), step = 1) float WindForceSpeed = -1.0f;
    /// Wind (developer): WindForceSpeed's heading, degrees from the world's +x toward +y. Followed live.
    WXL_SETTING(range(0, 360), step = 15) float WindForceHeading = 0.0f;
};
