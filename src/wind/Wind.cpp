// SPDX-License-Identifier: GPL-3.0-or-later
// The wind service (wind/Wind.hpp).

#include "wind/Wind.hpp"

#include "api/WindApi.h"
#include "wind/Field.hpp"
#include "wind/Tables.hpp"

#include "wxl/Db2.hpp"
#include "wxl/Hook.hpp"
#include "wxl/Log.hpp"
#include "wxl/Service.hpp"
#include "wxl/offsets/CGGameUI.hpp"
#include "wxl/offsets/Weather.hpp"
#include "wxl/offsets/World.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstring>
#include <string>

namespace wxl_modern_m2::wind
{
    namespace
    {
        namespace off = ::wxl::offsets;

        Config g_config;
        std::atomic<bool> g_on{true};
        Field g_field;

        // ---- The published state: one writer (the main thread), readers anywhere (a sequence lock) -------------
        std::atomic<uint32_t> g_seq{0};
        WXL_WindState g_state{};
        std::atomic<bool> g_ready{false};

        bool Read(WXL_WindState& out)
        {
            if (!g_ready.load(std::memory_order_acquire))
                return false;
            for (;;)
            {
                const uint32_t a = g_seq.load(std::memory_order_acquire);
                if (a & 1)
                    continue;
                std::memcpy(&out, &g_state, sizeof out);
                std::atomic_thread_fence(std::memory_order_acquire);
                if (g_seq.load(std::memory_order_relaxed) == a)
                    return true;
            }
        }

        void Write(const WXL_WindState& s)
        {
            g_seq.fetch_add(1, std::memory_order_acq_rel);
            std::atomic_thread_fence(std::memory_order_release);
            std::memcpy(&g_state, &s, sizeof s);
            g_seq.fetch_add(1, std::memory_order_release);
            g_ready.store(true, std::memory_order_release);
        }

        // ---- Retail's tables (the wxl.db2 service, wind/Tables.hpp), read once, each only when deployed -------------------------
        const wxl::Service<wxl::Db2> g_db2;
        bool g_tablesTried = false;
        std::atomic<bool> g_tablesReady{false};
        Tables g_tables;

        void LoadTables()
        {
            if (g_tablesTried)
                return;
            const wxl::Db2* db2 = g_db2.Get();
            if (!db2)
                return;
            g_tablesTried = true;
            g_tables.Read(db2);
            g_tablesReady.store(true, std::memory_order_release);
            wxl::Log::Info("wind: retail tables read natively through wxl.db2: {}", g_tables.Report());
        }

        // ---- The client: the weather's row id (Weather::SetType), its type and intensity, the area ------------------
        using SetTypeFn = void(__fastcall*)(void*, void*, uint32_t, float, const void*, uint32_t, float);
        wxl::Hook<SetTypeFn> g_setType;
        std::atomic<uint32_t> g_weatherId{0};
        std::atomic<bool> g_clientSeen{false};

        void __fastcall SetType(void* self, void* edx, uint32_t type, float intensity, const void* rec, uint32_t immediate, float transition)
        {
            // The row the handler found (WeatherRec: m_id at +0x00), or none: an id the client's table lacks is no weather.
            g_weatherId.store(rec && type ? *static_cast<const uint32_t*>(rec) : 0u, std::memory_order_relaxed);
            g_setType(self, edx, type, intensity, rec, immediate, transition);
        }

        struct Weather
        {
            uint32_t type = 0;
            float intensity = 0.0f;
        };

        Weather ClientWeather()
        {
            Weather w;
            const auto* weather = *reinterpret_cast<const uint8_t* const*>(off::World::s_weather);
            if (!weather)
                return w;
            // Weather::GetType 0x00783B60: m_rain, then m_snow, then m_sand.
            if (*reinterpret_cast<void* const*>(weather + 0x13C))
                w.type = 1;
            else if (*reinterpret_cast<void* const*>(weather + 0x140))
                w.type = 2;
            else if (*reinterpret_cast<void* const*>(weather + 0x144))
                w.type = 3;
            w.intensity = w.type ? std::clamp(*reinterpret_cast<const float*>(weather + 0x08), 0.0f, 1.0f) : 0.0f;
            return w;
        }

        uint32_t ClientArea()
        {
            const uint32_t sub = *reinterpret_cast<const uint32_t*>(off::CGGameUI::m_subzoneID);
            return sub ? sub : *reinterpret_cast<const uint32_t*>(off::CGGameUI::m_areaID);
        }

        // ---- The service's table --------------------------------------------------------------------------------
        int32_t __cdecl ApiGet(WXL_WindState* out)
        {
            if (!out)
                return 0;
            WXL_WindState s;
            if (!Read(s))
                return 0;
            *out = s;
            return 1;
        }

        void __cdecl ApiSample(float x, float y, float z, WXL_WindSample* out)
        {
            if (!out)
                return;
            *out = {};
            WXL_WindState s;
            if (!Read(s))
                return;
            const float k = GustAt(s.direction, s.speed, s.time, x, y, z, s.gustWave, s.gustWavelength);
            out->speed = s.speed * k;
            for (int i = 0; i < 3; ++i)
                out->velocity[i] = s.direction[i] * out->speed;
            const float span = s.maxSpeed - s.minSpeed;
            out->gust = span > 1e-6f ? std::clamp((out->speed - s.minSpeed) / span, 0.0f, 1.0f) : 0.0f;
        }

        int32_t __cdecl ApiBoneModifier(uint32_t fileDataId, float multiplier[3], float* phaseMultiplier)
        {
            if (!g_tablesReady.load(std::memory_order_acquire))
                return 0;
            BoneWind b;
            if (!g_tables.Bone(fileDataId, b))
                return 0;
            if (multiplier)
                std::memcpy(multiplier, b.multiplier, sizeof b.multiplier);
            if (phaseMultiplier)
                *phaseMultiplier = b.phase;
            return 1;
        }

        const WXL_WindApi g_api{sizeof(WXL_WindApi), WXL_WIND_API_VERSION, &ApiGet, &ApiSample, &ApiBoneModifier};

        // ---- The minute's line ----------------------------------------------------------------------------------
        uint32_t g_frame = 0;
        uint32_t g_lastRow = 0xFFFFFFFFu, g_lastSource = 0xFFFFFFFFu;
        double g_sumSpeed = 0.0;
        float g_minSpeed = 1e9f, g_maxSpeed = 0.0f;
        uint32_t g_samples = 0;
        std::chrono::steady_clock::time_point g_lastLine = std::chrono::steady_clock::now();
        const char* SourceName(uint32_t s)
        {
            return s == WXL_WIND_SOURCE_WEATHER ? "the weather's" : s == WXL_WIND_SOURCE_AREA ? "the area's"
                                                         : s == WXL_WIND_SOURCE_FORCED ? "forced (WindForceSpeed)"
                                                                                       : "the default (WindDefaultSettings)";
        }
    }

    void Configure(const Config& c)
    {
        const bool was = g_on.load();
        g_config = c;
        g_on.store(c.on);
        if (was != c.on || !g_frame)
            wxl::Log::Info("wind: {} (Wind; WindSpeedScale {}, WindStormGain {}, WindDefaultSettings {}, WindGustWave {} over {} yd{})",
                           c.on ? "blowing (wxl.wind)" : "still (Wind off: speed 0)", c.speedScale, c.stormGain, c.defaultSettings,
                           c.gustWave, c.gustWavelength, c.forceSpeed >= 0.0f ? ", WindForceSpeed set" : "");
    }

    bool Install()
    {
        const bool hooked = g_setType.Attach("Weather::SetType", off::Weather::SetType, &SetType);
        if (!hooked)
            wxl::Log::Warn("wind: Weather::SetType not hooked: the weather's own wind rows are not followed");
        const bool published = wxl::Publish<WXL_WindApi>(&g_api);
        wxl::Log::Info("wind: wxl.wind v{} {}", WXL_WIND_API_VERSION, published ? "published" : "NOT published");
        return published;
    }

    void Frame(float dt)
    {
        ++g_frame;
        LoadTables();

        // The row: the weather's, else the area's, else the default.
        const bool client = g_clientSeen.load(std::memory_order_relaxed);
        const Weather weather = client ? ClientWeather() : Weather{};
        const uint32_t weatherId = weather.type ? g_weatherId.load(std::memory_order_relaxed) : 0u;
        const uint32_t area = client ? ClientArea() : 0u;
        const Choice choice = g_tables.Pick(weatherId, area, g_config.defaultSettings);
        const uint32_t source = choice.source, row = choice.row;
        if (row != g_lastRow || source != g_lastSource)
        {
            const Settings* settings = g_tables.Row(row);
            g_field.Use(settings ? *settings : Breeze());
            wxl::Log::Info("wind: row {} ({}{}), area {}, weather {} (type {}, intensity {:.2f}): base {} yd/s, gusts {} to {}",
                           row, SourceName(source),
                           settings ? ", from WindSettings.db2" : ", the built-in breeze: WindSettings.db2 row 1's numbers", area, weatherId,
                           weather.type, weather.intensity, g_field.Row().baseMag * g_config.speedScale, g_field.Min() * g_config.speedScale,
                           g_field.Max() * g_config.speedScale);
            g_lastRow = row, g_lastSource = source;
        }
        g_field.Step(dt);

        // The storm: a weather that names no row of its own blows the area's harder (chosen).
        const float storm = source == WXL_WIND_SOURCE_WEATHER ? 1.0f : 1.0f + std::max(g_config.stormGain, 0.0f) * weather.intensity;
        const float scale = std::max(g_config.speedScale, 0.0f) * storm;

        WXL_WindState s{};
        s.structSize = sizeof s;
        s.frame = g_frame;
        s.time = g_field.Time();
        float speed = 0.0f;
        g_field.Now(s.direction, speed);
        s.speed = speed * scale;
        s.baseSpeed = std::max(g_field.Row().baseMag, 0.0f) * scale;
        s.minSpeed = g_field.Min() * scale;
        s.maxSpeed = g_field.Max() * scale;
        s.source = source;
        s.windSettingsId = row;
        s.areaId = area;
        s.weatherId = weatherId;
        s.weatherType = weather.type;
        s.weatherIntensity = weather.intensity;
        s.storm = storm;
        s.gustWave = std::max(g_config.gustWave, 0.0f);
        s.gustWavelength = std::max(g_config.gustWavelength, 1.0f);
        if (g_config.forceSpeed >= 0.0f)
        {
            const float a = g_config.forceHeading * 0.0174532925f;
            s.direction[0] = std::cos(a), s.direction[1] = std::sin(a), s.direction[2] = 0.0f;
            s.speed = s.baseSpeed = s.minSpeed = s.maxSpeed = g_config.forceSpeed;
            s.source = WXL_WIND_SOURCE_FORCED;
        }
        if (!g_on.load(std::memory_order_relaxed))
            s.speed = s.baseSpeed = s.minSpeed = s.maxSpeed = 0.0f;
        for (int k = 0; k < 3; ++k)
            s.velocity[k] = s.direction[k] * s.speed;
        const float span = s.maxSpeed - s.minSpeed;
        s.gust = span > 1e-6f ? std::clamp((s.speed - s.minSpeed) / span, 0.0f, 1.0f) : 0.0f;
        Write(s);

        g_sumSpeed += s.speed;
        g_minSpeed = std::min(g_minSpeed, s.speed);
        g_maxSpeed = std::max(g_maxSpeed, s.speed);
        ++g_samples;
        const auto now = std::chrono::steady_clock::now();
        if (now - g_lastLine < std::chrono::seconds(60))
            return;
        g_lastLine = now;
        const float heading = std::atan2(s.direction[1], s.direction[0]) * 57.29578f;
        wxl::Log::Info("wind: a minute of {} frames: {} row {}, area {}, weather {} (type {}, intensity {:.2f}, x{:.2f}): speed {:.1f} to "
                       "{:.1f} yd/s, {:.1f} on average, now {:.1f} toward {:.0f} deg (Wind {})",
                       g_samples, SourceName(s.source), row, area, weatherId, weather.type, weather.intensity, storm, g_minSpeed, g_maxSpeed,
                       g_samples ? g_sumSpeed / g_samples : 0.0, s.speed, heading, g_on.load() ? "on" : "off");
        g_sumSpeed = 0.0, g_minSpeed = 1e9f, g_maxSpeed = 0.0f, g_samples = 0;
    }

    void ClientSeen() { g_clientSeen.store(true, std::memory_order_relaxed); }

    bool At(double x, double y, double z, float (&velocity)[3])
    {
        velocity[0] = velocity[1] = velocity[2] = 0.0f;
        WXL_WindState s;
        if (!g_on.load(std::memory_order_relaxed) || !Read(s) || !(s.speed > 0.0f))
            return false;
        const float k = GustAt(s.direction, s.speed, s.time, x, y, z, s.gustWave, s.gustWavelength);
        for (int i = 0; i < 3; ++i)
            velocity[i] = s.direction[i] * s.speed * k;
        return true;
    }
}
