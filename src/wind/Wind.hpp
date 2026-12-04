// SPDX-License-Identifier: GPL-3.0-or-later
// The wind service, wxl.wind (api/WindApi.h): the field of wind/Field.hpp fed by the client and retail's tables,
// refreshed once a frame and published for every extension. Kept out of the physics on purpose: the physics is one
// reader among others (grass, foliage, decor).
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

    void Configure(const Config& c);

    /// Publishes wxl.wind and hooks Weather::SetType. From the module's start.
    bool Install();

    /// Once a frame on the main thread (the module's OnUpdate): the area, the weather, the walk, the published state;
    /// the minute's "wind:" line.
    void Frame(float dt);

    /// From the native CM2Scene::Animate (the client itself at work): only then are the client's weather and area read
    /// (the SDK's fake host raises OnUpdate with no client in memory).
    void ClientSeen();

    /// The wind at a world point (any thread): velocity in yards a second. False before the first refresh or when off.
    bool At(double x, double y, double z, float (&velocity)[3]);
}
