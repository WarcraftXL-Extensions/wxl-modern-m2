// SPDX-License-Identifier: GPL-3.0-or-later
// The wind: the field of wind/Field.hpp fed by the client and retail's tables, refreshed once a frame and read from any
// thread. Kept out of the physics on purpose: the physics is one reader of it, not its owner.
//
// Where the client's part comes from (Wow.exe 3.3.5a):
//   - the weather: SMSG_WEATHER's handler (0x00526A69..0x00526AD1) reads the weather id, its intensity and an
//     "abrupt" byte, looks the id up in Weather.dbc (0x00AD4EB0) and calls Weather::SetType(type = the row's
//     EffectType, intensity, row, !abrupt, TransitionSkyBox) on World::s_weather (0x00CD7544); an id the client's table
//     lacks gives SetType(0) (no weather). Hooked here (0x007846A0) to keep the row's id; the type and the blended
//     intensity are read each frame from the Weather itself (Weather: m_intensity +0x08, m_rain +0x13C, m_snow +0x140,
//     m_sand +0x144; Weather::GetType 0x00783B60 tests them in that order);
//   - the area: CGGameUI::NewZoneFeedback (0x005204C0) keeps the zone (0x00BD080C) and the subzone (0x00BD0810),
//     the subzone first as CGGameUI::GetCurrentSubzoneRec (0x00519CA0) takes them.
// Retail's part (WindSettings.db2, Weather.db2, AreaTable.db2, BoneWindModifiers.db2, BoneWindModifierModel.db2)
// read through the wxl.db2 service by wind/Tables.hpp, each table only when it is deployed (none: the built-in breeze).
// The weather's id is the client's own Weather.dbc row's: retail's Weather.db2 rows of the same id (1:1) name the wind.

#pragma once

#include <cstdint>

struct ModernM2WindSettings;

namespace wxl_modern_m2::wind
{
    struct Config
    {
        bool on = true;
        float speedScale = 1.0f;       ///< WindSettings' BaseMag to yards a second (chosen)
        float stormGain = 2.0f;        ///< speed x (1 + gain x intensity) under a weather that names no row (chosen)
        int defaultSettings = 1;       ///< the WindSettings row where neither weather nor area names one
        float gustWave = 0.3f;         ///< Sample's travelling gusts (chosen)
        float gustWavelength = 12.0f;
        float forceSpeed = -1.0f;      ///< developer: a fixed speed (yards a second); < 0: the field's
        float forceHeading = 0.0f;     ///< developer: its heading, degrees (0: +x, 90: +y)
    };

    /// One wind for the zone the player is in, refreshed once a frame on the main thread and read from any thread.
    /// Axes are the world's (x, y on the ground, z up), speeds in yards a second, the direction where the air goes.
    struct State
    {
        uint32_t frame;            ///< +1 at each refresh
        float    time;             ///< seconds since the field started: a clock for phases
        float    direction[3];     ///< unit, where the air goes (0 when there is no wind)
        float    speed;            ///< now, gusts included (yards a second)
        float    velocity[3];      ///< direction x speed
        float    baseSpeed;        ///< the row's BaseMag (x WindSpeedScale, x the storm)
        float    minSpeed;         ///< the gusts' range: BaseMag - VarianceMagUnder ...
        float    maxSpeed;         ///< ... BaseMag + VarianceMagOver (same scales)
        float    gust;             ///< 0 .. 1: where speed is in that range
        uint32_t source;           ///< wind::kSource*
        uint32_t windSettingsId;   ///< the WindSettings row in force (0: the built-in breeze)
        uint32_t areaId;           ///< the area the client says the player is in (subzone, else zone)
        uint32_t weatherId;        ///< the weather row the server named (0: none)
        uint32_t weatherType;      ///< the client's weather: 0 none, 1 rain, 2 snow, 3 sand
        float    weatherIntensity; ///< 0 .. 1, as the client blends it
        float    storm;            ///< the speed's multiple for the weather (1: none)
        float    gustWave;         ///< Sample: the travelling gusts' amplitude, of the speed
        float    gustWavelength;   ///< Sample: their length along the wind, in yards
    };

    /// The wind at one point: the zone's, with the travelling gusts (Sample).
    struct Point
    {
        float velocity[3]; ///< yards a second
        float speed;
        float gust;        ///< 0 .. 1, as State::gust, at this point
    };

    void Configure(const Config& c);
    /// The settings (wind/WindSettings.hpp) read into a Config, at start and at each change.
    void Configure(const ModernM2WindSettings& settings);

    /// Hooks Weather::SetType. From the module's start; false when the hook is not in.
    bool Install();

    /// Once a frame on the main thread (the module's OnUpdate): the area, the weather, the walk, the state; the minute's
    /// "wind:" line.
    void Frame(float dt);

    /// From the native CM2Scene::Animate (the client itself at work): only then are the client's weather and area read
    /// (the SDK's fake host raises OnUpdate with no client in memory).
    void ClientSeen();

    /// A copy of the state (any thread). False before the first refresh (`out` left as it was).
    bool Get(State& out);

    /// The wind at a world point (any thread): the zone's, its speed times 1 + gustWave x a smooth noise carried along
    /// the wind at its own speed (a gust crosses a field as a wave). All zero before the first refresh.
    void Sample(float x, float y, float z, Point& out);

    /// A model's bone wind (BoneWindModifierModel.db2 -> BoneWindModifiers.db2, trees and shrubs of Legion on): its
    /// multipliers per axis and of its phase. False when the model has none or the tables are not deployed.
    bool BoneModifier(uint32_t fileDataId, float multiplier[3], float* phaseMultiplier);

    /// The wind at a world point (any thread): velocity in yards a second. False before the first refresh or when off.
    bool At(double x, double y, double z, float (&velocity)[3]);
}
