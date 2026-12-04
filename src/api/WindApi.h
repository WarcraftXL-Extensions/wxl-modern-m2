// SPDX-License-Identifier: GPL-3.0-or-later
// The "wxl.wind" service (published by wxl-modern-m2, src/wind): the air's motion where the player is, for anything
// that sways: the physics of the models (cloaks, pendants), and grass, foliage and decor in other extensions.

#ifndef WXL_WIND_API_H
#define WXL_WIND_API_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// One wind for the zone the player is in, refreshed once a frame on the main thread, and read from any thread. A
// consumer copies this header and asks for the service:
//     const wxl::Service<WXL_WindApi> wind;
//     WXL_WindState s; if (wind && wind->Get(&s)) { ... s.velocity ... }
//     WXL_WindSample at; if (wind) wind->Sample(x, y, z, &at);     // a point of the world, any thread
// and reads the fields it knows: a later version only adds fields at the end (check structSize).
//
// Where it comes from (retail's tables, read when they are deployed; see wind/Field.hpp for every rule and what is not
// confirmed):
//   - WindSettings.db2: a base direction and speed, and how far and how fast each wanders (BaseDir, VarianceDir,
//     MaxStepDir, BaseMag, VarianceMagOver, VarianceMagUnder, MaxStepMag);
//   - which row: the weather's (Weather.db2 WindSettingsID, by the id the server's weather message names), else the
//     area's (AreaTable.db2 WindSettingsID, the subzone's then its parents'), else the setting WindDefaultSettings;
//   - the client's weather (rain, snow, sand) and its intensity, which blow it harder when the row gives no wind of
//     its own (WindStormGain).
// Axes are the world's (x, y on the ground, z up), speeds in yards a second, the direction where the air goes.

#define WXL_WIND_API_VERSION 1

#define WXL_WIND_SOURCE_DEFAULT 0 // WindDefaultSettings (or the built-in breeze while WindSettings.db2 is not deployed)
#define WXL_WIND_SOURCE_AREA    1 // the area's AreaTable.WindSettingsID
#define WXL_WIND_SOURCE_WEATHER 2 // the weather's Weather.WindSettingsID
#define WXL_WIND_SOURCE_FORCED  3 // the developer setting WindForceSpeed

typedef struct WXL_WindState
{
    uint32_t structSize;       // sizeof(WXL_WindState) of the publisher
    uint32_t frame;            // +1 at each refresh
    float    time;             // seconds since the field started: a clock for phases
    float    direction[3];     // unit, where the air goes (0 when there is no wind)
    float    speed;            // now, gusts included (yards a second)
    float    velocity[3];      // direction x speed
    float    baseSpeed;        // the row's BaseMag (x WindSpeedScale, x the storm)
    float    minSpeed;         // the gusts' range: BaseMag - VarianceMagUnder ...
    float    maxSpeed;         // ... BaseMag + VarianceMagOver (same scales)
    float    gust;             // 0 .. 1: where speed is in that range
    uint32_t source;           // WXL_WIND_SOURCE_*
    uint32_t windSettingsId;   // the WindSettings row in force (0: the built-in breeze)
    uint32_t areaId;           // the area the client says the player is in (subzone, else zone)
    uint32_t weatherId;        // the weather row the server named (0: none)
    uint32_t weatherType;      // the client's weather: 0 none, 1 rain, 2 snow, 3 sand
    float    weatherIntensity; // 0 .. 1, as the client blends it
    float    storm;            // the speed's multiple for the weather (1: none)
    float    gustWave;         // Sample: the travelling gusts' amplitude, of the speed
    float    gustWavelength;   // Sample: their length along the wind, in yards
} WXL_WindState;

/// The wind at one point: the zone's, with the travelling gusts (Sample).
typedef struct WXL_WindSample
{
    float velocity[3]; // yards a second
    float speed;
    float gust;        // 0 .. 1, as WXL_WindState.gust, at this point
} WXL_WindSample;

typedef struct WXL_WindApi
{
    uint32_t structSize;
    uint32_t apiVersion;
    /// A copy of the state (any thread). 0 before the first refresh (out left as it was).
    int32_t(__cdecl* Get)(WXL_WindState* out);
    /// The wind at a world point (any thread): the zone's, its speed times 1 + gustWave x a smooth noise carried
    /// along the wind at its own speed (a gust crosses a field as a wave). All zero before the first refresh.
    void(__cdecl* Sample)(float x, float y, float z, WXL_WindSample* out);
    /// A model's bone wind (BoneWindModifierModel.db2 -> BoneWindModifiers.db2, trees and shrubs of Legion on): its
    /// multipliers per axis and of its phase. 0 when the model has none or the tables are not deployed.
    int32_t(__cdecl* BoneModifier)(uint32_t fileDataId, float multiplier[3], float* phaseMultiplier);
} WXL_WindApi;

#ifdef __cplusplus
}

#include <wxl/Service.hpp>

template <>
struct wxl::ServiceTraits<WXL_WindApi>
{
    using Table = WXL_WindApi;
    static constexpr const char* kName = "wxl.wind";
    static constexpr uint32_t kVersion = WXL_WIND_API_VERSION;
};
#endif

#endif // WXL_WIND_API_H
