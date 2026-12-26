#pragma once
#include <Arduino.h>
#include <Preferences.h>

static constexpr int SCREEN_W = 1280;
static constexpr int SCREEN_H = 720;
// L2-cache-resident render resolution for ultra-smooth 30fps Nature Scene (Hardware PPA 2x scales to 1280x720!)
static constexpr int SCENE_W  = 640;
static constexpr int SCENE_H  = 360;

// M5Stack Tab5 ESP32-P4 -> ESP32-C6 SDIO Wi-Fi Pins
static constexpr int TAB5_WIFI_CLK = 12;
static constexpr int TAB5_WIFI_CMD = 13;
static constexpr int TAB5_WIFI_D0  = 11;
static constexpr int TAB5_WIFI_D1  = 10;
static constexpr int TAB5_WIFI_D2  = 9;
static constexpr int TAB5_WIFI_D3  = 8;
static constexpr int TAB5_WIFI_RST = 15;

struct TimezoneInfo {
    const char* id;
    const char* cityEn;
    const char* labelJa;
    const char* posixTz;
    float lat;
    float lon;
    bool southernHemisphere;
};

static constexpr int TIMEZONE_COUNT = 6;
static const TimezoneInfo TIMEZONES[TIMEZONE_COUNT] = {
    { "Asia/Tokyo",       "Tokyo",    "東京 (JST)",           "JST-9",                    35.6812f,  139.7671f, false },
    { "America/New_York", "New York", "ニューヨーク (EST/EDT)", "EST5EDT,M3.2.0,M11.1.0",   40.7128f,  -74.0060f, false },
    { "Europe/London",    "London",   "ロンドン (GMT/BST)",     "GMT0BST,M3.5.0/1,M10.5.0", 51.5074f,   -0.1278f, false },
    { "UTC",              "UTC",      "世界協定時 (UTC)",      "UTC0",                     51.4769f,    0.0005f, false },
    { "Australia/Sydney", "Sydney",   "シドニー (AEST/AEDT)",  "AEST-10AEDT,M10.1.0,M4.1.0/3", -33.8688f, 151.2093f, true },
    { "Pacific/Honolulu", "Honolulu", "ホノルル (HST)",        "HST10",                    21.3069f, -157.8583f, false }
};

enum PowerMode : uint8_t {
    POWER_SMOOTH   = 0, // Always 30 FPS
    POWER_ADAPTIVE = 1, // 30 FPS when active/events/touch, 15 FPS when calm (Recommended)
    POWER_ULTRAECO = 2  // 12 FPS max + aggressive dimming
};

enum ResolutionMode : uint8_t {
    RES_ECO_640     = 0, // 640x360  (2.0x PPA exact 32/16, lightest/fastest)
    RES_HD_960      = 1, // 1024x576 (1.25x PPA exact 20/16, zero border gap, crisp HD!)
    RES_NATIVE_1280 = 2  // 1280x720 (1.0x native MIPI-DSI, sharpest!)
};

static inline void getResolutionDims(uint8_t mode, int& outW, int& outH) {
    if (mode == RES_ECO_640)     { outW = 640;  outH = 360; }
    else if (mode == RES_HD_960) { outW = 1024; outH = 576; }
    else                         { outW = 1280; outH = 720; }
}

static inline const char* resolutionLabelJa(uint8_t mode) {
    if (mode == RES_ECO_640)     return "画質: 軽量(640p)";
    if (mode == RES_HD_960)      return "画質: 高画質(1024p)";
    return "画質: 最高(1280p)";
}

enum WeatherType : uint8_t {
    WEATHER_CLEAR         = 0,
    WEATHER_PARTLY_CLOUDY = 1,
    WEATHER_CLOUDY        = 2,
    WEATHER_FOG           = 3,
    WEATHER_DRIZZLE       = 4,
    WEATHER_RAIN          = 5,
    WEATHER_SNOW          = 6,
    WEATHER_THUNDERSTORM  = 7,
    WEATHER_TYPHOON       = 8,
    WEATHER_WINDY         = 9
};

static inline const char* weatherLabelJa(WeatherType w) {
    switch (w) {
        case WEATHER_CLEAR:         return "快晴";
        case WEATHER_PARTLY_CLOUDY: return "薄曇";
        case WEATHER_CLOUDY:        return "くもり";
        case WEATHER_FOG:           return "霧";
        case WEATHER_DRIZZLE:       return "小雨";
        case WEATHER_RAIN:          return "雨";
        case WEATHER_SNOW:          return "雪";
        case WEATHER_THUNDERSTORM:  return "雷雨";
        case WEATHER_TYPHOON:       return "台風";
        case WEATHER_WINDY:         return "強風";
        default:                    return "晴";
    }
}

enum SeasonType : uint8_t {
    SEASON_AUTO   = 0,
    SEASON_SPRING = 1,
    SEASON_SUMMER = 2,
    SEASON_AUTUMN = 3,
    SEASON_WINTER = 4
};

static inline const char* seasonLabelJa(SeasonType s) {
    switch (s) {
        case SEASON_AUTO:   return "自動";
        case SEASON_SPRING: return "春";
        case SEASON_SUMMER: return "夏";
        case SEASON_AUTUMN: return "秋";
        case SEASON_WINTER: return "冬";
        default:            return "自動";
    }
}

struct AppSettings {
    int8_t timezoneIdx = 0;         // 0 = Asia/Tokyo
    bool use24Hour = true;
    bool showSeconds = true;
    bool showStatusBar = true;
    bool flipRotation = false;      // false = rot 3, true = rot 1
    uint8_t seasonOverride = SEASON_AUTO;
    uint8_t resolutionMode = RES_HD_960; // Balanced crisp 960x540 HD & silky-smooth FPS! (640p/960p/1280p selectable)
    bool soundEnabled = true;       // Procedural nature ambient & foley soundscape ON/OFF
    uint8_t soundVolume = 55;       // 0..100% master volume

    uint8_t brightness = 180;       // 1..255 (1 = ultra-low night mode!)
    uint8_t nightBrightness = 15;   // 1..180
    bool nightAutoDim = true;       // Smooth dusk->night->dawn auto dim
    bool autoLightSensor = false;   // External Grove Port.A BH1750 / DLight Unit auto-brightness
    uint8_t powerMode = POWER_ADAPTIVE;
    uint16_t idleDimMinutes = 5;    // 0=off, 1, 5, 15
    bool lowBatteryEco = true;      // auto eco when <25% & discharging

    String wifiSsid = "";
    String wifiPass = "";
    bool wifiEverConnected = false;
    String lastWifiIp = "";
    bool autoNtpSync = true;
    uint8_t ntpIntervalHours = 12;  // 6, 12, 24

    // Real-time current-location weather settings
    bool realWeatherEnabled = true;
    bool useAutoLocation = true;    // true = IP auto-detect current location, false = selected city coords
    uint16_t weatherIntervalMin = 15; // 15, 30, 60
    float cachedLat = 35.6812f;
    float cachedLon = 139.7671f;
    String cachedLocName = "";
    // Persisted last-known weather across reboots / firmware flashes (restored before first Wi-Fi sync!)
    bool hasSavedWeather = false;
    uint8_t savedWeather = WEATHER_CLEAR;
    float savedTempC = 18.0f;
    float savedWindKmh = 6.0f;

    void load() {
        Preferences prefs;
        if (!prefs.begin("natclock", true)) return;
        timezoneIdx        = constrain(prefs.getChar("tz", 0), 0, TIMEZONE_COUNT - 1);
        use24Hour          = prefs.getBool("h24", true);
        showSeconds        = prefs.getBool("sec", true);
        showStatusBar      = prefs.getBool("stat", true);
        flipRotation       = prefs.getBool("flip", false);
        seasonOverride     = constrain(prefs.getUChar("seas", SEASON_AUTO), 0, 4);
        resolutionMode     = constrain(prefs.getUChar("res2", RES_HD_960), 0, 2);
        soundEnabled       = prefs.getBool("snd_en", true);
        soundVolume        = constrain(prefs.getUChar("snd_vol", 55), 0, 100);
        brightness         = constrain(prefs.getUChar("bri", 180), 1, 255);
        nightBrightness    = constrain(prefs.getUChar("nbri", 15), 1, 180);
        nightAutoDim       = prefs.getBool("ndim", true);
        autoLightSensor    = prefs.getBool("als", false);
        powerMode          = constrain(prefs.getUChar("pmode", POWER_ADAPTIVE), 0, 2);
        idleDimMinutes     = prefs.getUShort("idim", 5);
        lowBatteryEco      = prefs.getBool("lbeco", true);
        wifiSsid           = prefs.getString("ssid", "");
        wifiPass           = prefs.getString("pass", "");
        wifiEverConnected  = prefs.getBool("w_ok", false);
        lastWifiIp         = prefs.getString("w_ip", "");
        autoNtpSync        = prefs.getBool("antp", true);
        ntpIntervalHours   = prefs.getUChar("ntpi", 12);
        if (ntpIntervalHours != 6 && ntpIntervalHours != 12 && ntpIntervalHours != 24) ntpIntervalHours = 12;
        realWeatherEnabled = prefs.getBool("rw_en", true);
        useAutoLocation    = prefs.getBool("rw_loc", true);
        weatherIntervalMin = prefs.getUShort("rw_int2", 15);
        if (weatherIntervalMin != 15 && weatherIntervalMin != 30 && weatherIntervalMin != 60) weatherIntervalMin = 15;
        cachedLat          = prefs.getFloat("rw_lat", 35.6812f);
        cachedLon          = prefs.getFloat("rw_lon", 139.7671f);
        cachedLocName      = prefs.getString("rw_city", "");
        hasSavedWeather    = prefs.getBool("rw_has", false);
        savedWeather       = constrain(prefs.getUChar("rw_w", WEATHER_CLEAR), 0, 9);
        savedTempC         = prefs.getFloat("rw_tmp", 18.0f);
        savedWindKmh       = prefs.getFloat("rw_wnd", 6.0f);
        prefs.end();
    }

    void save() const {
        Preferences prefs;
        if (!prefs.begin("natclock", false)) return;
        prefs.putChar("tz", timezoneIdx);
        prefs.putBool("h24", use24Hour);
        prefs.putBool("sec", showSeconds);
        prefs.putBool("stat", showStatusBar);
        prefs.putBool("flip", flipRotation);
        prefs.putUChar("seas", seasonOverride);
        prefs.putUChar("res2", resolutionMode);
        prefs.putBool("snd_en", soundEnabled);
        prefs.putUChar("snd_vol", soundVolume);
        prefs.putUChar("bri", brightness);
        prefs.putUChar("nbri", nightBrightness);
        prefs.putBool("ndim", nightAutoDim);
        prefs.putBool("als", autoLightSensor);
        prefs.putUChar("pmode", powerMode);
        prefs.putUShort("idim", idleDimMinutes);
        prefs.putBool("lbeco", lowBatteryEco);
        prefs.putString("ssid", wifiSsid);
        prefs.putString("pass", wifiPass);
        prefs.putBool("w_ok", wifiEverConnected);
        prefs.putString("w_ip", lastWifiIp);
        prefs.putBool("antp", autoNtpSync);
        prefs.putUChar("ntpi", ntpIntervalHours);
        prefs.putBool("rw_en", realWeatherEnabled);
        prefs.putBool("rw_loc", useAutoLocation);
        prefs.putUShort("rw_int2", weatherIntervalMin);
        prefs.putFloat("rw_lat", cachedLat);
        prefs.putFloat("rw_lon", cachedLon);
        prefs.putString("rw_city", cachedLocName);
        prefs.putBool("rw_has", hasSavedWeather);
        prefs.putUChar("rw_w", savedWeather);
        prefs.putFloat("rw_tmp", savedTempC);
        prefs.putFloat("rw_wnd", savedWindKmh);
        prefs.end();
    }
};
