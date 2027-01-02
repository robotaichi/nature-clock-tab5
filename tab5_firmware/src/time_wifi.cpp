#include "time_wifi.h"
#include <M5Unified.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <esp_wifi.h>
#include <esp_sntp.h>
#include <sys/time.h>

static volatile bool g_sntpSyncedFlag = false;
static void onSntpTimeSync(struct timeval* tv) {
    (void)tv;
    // Keep callback ISR/lwIP-safe: set flag only (never call Serial.printf inside tcpip thread!)
    g_sntpSyncedFlag = true;
}

// Pure thread-safe UTC broken-down time -> Unix epoch (never touches TZ env / tzset!)
static time_t utcTmToEpoch(int year, int mon1, int day, int hour, int min, int sec) {
    // Howard Hinnant's civil-from-days algorithm (exact 1970..2099+)
    int y = year - (mon1 <= 2 ? 1 : 0);
    int era = (y >= 0 ? y : y - 399) / 400;
    unsigned yoe = (unsigned)(y - era * 400);
    unsigned doy = (153U * (unsigned)(mon1 + (mon1 > 2 ? -3 : 9)) + 2U) / 5U + (unsigned)day - 1U;
    unsigned doe = yoe * 365U + yoe / 4U - yoe / 100U + doy;
    int64_t days = (int64_t)era * 146097LL + (int64_t)doe - 719468LL;
    return (time_t)(days * 86400LL + (int64_t)hour * 3600LL + (int64_t)min * 60LL + (int64_t)sec);
}

static const char* WEEKDAYS_JA[7] = { "日", "月", "火", "水", "木", "金", "土" };

// Lightweight zero-dependency JSON field extractors
static bool extractJsonFloat(const String& json, const char* key, float& outVal, int searchFrom = 0) {
    String pat = String("\"") + key + "\":";
    int idx = json.indexOf(pat, searchFrom);
    if (idx < 0) return false;
    idx += pat.length();
    while (idx < (int)json.length() && (json[idx] == ' ' || json[idx] == '\t')) ++idx;
    if (idx >= (int)json.length()) return false;
    char* endPtr = nullptr;
    float v = strtof(json.c_str() + idx, &endPtr);
    if (endPtr == json.c_str() + idx) return false;
    outVal = v;
    return true;
}

static bool extractJsonString(const String& json, const char* key, String& outVal, int searchFrom = 0) {
    String pat = String("\"") + key + "\":\"";
    int idx = json.indexOf(pat, searchFrom);
    if (idx < 0) return false;
    idx += pat.length();
    int end = json.indexOf('"', idx);
    if (end < 0) return false;
    outVal = json.substring(idx, end);
    return true;
}

void TimeWifiManager::begin(AppSettings* s) {
    settings = s;
    mutex = xSemaphoreCreateMutex();
    if (settings && settings->wifiSsid.length() > 0 && settings->wifiEverConnected) {
        wifiConnectedOk = true;
        statusMsg = "接続済 (保存済): " + settings->wifiSsid;
    }
    applyTimezone();
    initSystemTimeFromRtc();
}

void TimeWifiManager::applyTimezone() {
    if (!settings) return;
    int idx = constrain((int)settings->timezoneIdx, 0, TIMEZONE_COUNT - 1);
    setenv("TZ", TIMEZONES[idx].posixTz, 1);
    tzset();
}

void TimeWifiManager::initSystemTimeFromRtc() {
    if (M5.Rtc.isEnabled()) {
        auto dt = M5.Rtc.getDateTime();
        if (dt.date.year >= 2024 && dt.date.year <= 2099 &&
            dt.date.month >= 1 && dt.date.month <= 12 &&
            dt.date.date >= 1 && dt.date.date <= 31) {
            struct tm utcTm = {};
            utcTm.tm_year = dt.date.year - 1900;
            utcTm.tm_mon  = dt.date.month - 1;
            utcTm.tm_mday = dt.date.date;
            utcTm.tm_hour = dt.time.hours;
            utcTm.tm_min  = dt.time.minutes;
            utcTm.tm_sec  = dt.time.seconds;

            setenv("TZ", "UTC0", 1);
            tzset();
            time_t epoch = mktime(&utcTm);
            applyTimezone();

            struct timeval tv = { epoch, 0 };
            settimeofday(&tv, nullptr);
            rtcSyncedFromHw = true;
            Serial.printf("[RTC] Loaded UTC %04d-%02d-%02d %02d:%02d:%02d\n",
                          dt.date.year, dt.date.month, dt.date.date,
                          dt.time.hours, dt.time.minutes, dt.time.seconds);
            return;
        }
    }

    struct tm defTm = {};
    defTm.tm_year = 2026 - 1900;
    defTm.tm_mon  = 11;
    defTm.tm_mday = 23;
    defTm.tm_hour = 13;
    defTm.tm_min  = 25;
    defTm.tm_sec  = 0;
    setenv("TZ", "UTC0", 1);
    tzset();
    time_t epoch = mktime(&defTm);
    applyTimezone();
    struct timeval tv = { epoch, 0 };
    settimeofday(&tv, nullptr);
    Serial.println("[RTC] Uninitialized, set fallback clock");
}

void TimeWifiManager::update(float dt) {
    if (debugTimeActive && debugTimeSpeed != 0.0f) {
        debugHourFloat += debugTimeSpeed * dt;
        while (debugHourFloat >= 24.0f) debugHourFloat -= 24.0f;
        while (debugHourFloat < 0.0f) debugHourFloat += 24.0f;
    }
    checkAutoSync();
}

void TimeWifiManager::getLocalTimeStruct(struct tm& outTm) const {
    time_t now = time(nullptr);
    localtime_r(&now, &outTm);
    if (debugTimeActive) {
        int h = (int)debugHourFloat % 24;
        float remMin = (debugHourFloat - floorf(debugHourFloat)) * 60.0f;
        int m = (int)remMin % 60;
        int s = (int)((remMin - floorf(remMin)) * 60.0f) % 60;
        outTm.tm_hour = h;
        outTm.tm_min = m;
        outTm.tm_sec = s;
    }
}

float TimeWifiManager::getHourFloat() const {
    if (debugTimeActive) return debugHourFloat;
    struct tm t;
    getLocalTimeStruct(t);
    return t.tm_hour + t.tm_min / 60.0f + t.tm_sec / 3600.0f;
}

int TimeWifiManager::getMonth1Based() const {
    struct tm t;
    getLocalTimeStruct(t);
    return t.tm_mon + 1;
}

int TimeWifiManager::getDayOfMonth() const {
    struct tm t;
    getLocalTimeStruct(t);
    return t.tm_mday;
}

String TimeWifiManager::getFormattedDateJa() const {
    struct tm t;
    getLocalTimeStruct(t);
    int wday = constrain(t.tm_wday, 0, 6);
    char buf[40];
    snprintf(buf, sizeof(buf), "%04d/%02d/%02d (%s)",
             t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, WEEKDAYS_JA[wday]);
    return String(buf);
}

String TimeWifiManager::getFormattedTime(bool use24h, bool showSeconds) const {
    struct tm t;
    getLocalTimeStruct(t);
    int h = t.tm_hour;
    const char* suffix = "";
    if (!use24h) {
        suffix = (h >= 12) ? " PM" : " AM";
        h = h % 12;
        if (h == 0) h = 12;
    }
    char buf[24];
    if (showSeconds) {
        snprintf(buf, sizeof(buf), "%02d:%02d:%02d%s", h, t.tm_min, t.tm_sec, suffix);
    } else {
        snprintf(buf, sizeof(buf), "%02d:%02d%s", h, t.tm_min, suffix);
    }
    return String(buf);
}

String TimeWifiManager::getCityLabel() const {
    if (!settings) return "Tokyo";
    if (settings->useAutoLocation) {
        RealWeatherData w = getWeatherData();
        if (w.valid && w.locationName.length() > 0) return w.locationName;
        if (settings->cachedLocName.length() > 0) return settings->cachedLocName;
    }
    int idx = constrain((int)settings->timezoneIdx, 0, TIMEZONE_COUNT - 1);
    return String(TIMEZONES[idx].cityEn);
}

void TimeWifiManager::setDebugTime(float hourFloat, float speedMultiplier) {
    debugTimeActive = true;
    debugHourFloat = fmodf(hourFloat, 24.0f);
    if (debugHourFloat < 0.0f) debugHourFloat += 24.0f;
    debugTimeSpeed = speedMultiplier;
}

void TimeWifiManager::clearDebugTime() {
    debugTimeActive = false;
    debugTimeSpeed = 0.0f;
}

bool TimeWifiManager::isBusy() const {
    return taskState == WIFI_SCANNING || taskState == WIFI_SYNCING;
}

String TimeWifiManager::getStatusMessage() const {
    String out;
    if (mutex && xSemaphoreTake(mutex, pdMS_TO_TICKS(20)) == pdTRUE) {
        out = statusMsg;
        xSemaphoreGive(mutex);
    }
    return out;
}

String TimeWifiManager::getLastSyncString() const {
    if (lastNtpSyncEpoch == 0) return "未同期";
    struct tm t;
    localtime_r(&lastNtpSyncEpoch, &t);
    char buf[32];
    snprintf(buf, sizeof(buf), "%02d/%02d %02d:%02d",
             t.tm_mon + 1, t.tm_mday, t.tm_hour, t.tm_min);
    return String(buf);
}

String TimeWifiManager::getLastIp() const {
    if (settings && settings->lastWifiIp.length() > 0) return settings->lastWifiIp;
    return "";
}

bool TimeWifiManager::isWifiConnectedOk() const {
    return wifiConnectedOk;
}

std::vector<WifiNetworkInfo> TimeWifiManager::getScannedNetworks() const {
    std::vector<WifiNetworkInfo> copy;
    if (mutex && xSemaphoreTake(mutex, pdMS_TO_TICKS(20)) == pdTRUE) {
        copy = scannedNetworks;
        xSemaphoreGive(mutex);
    }
    return copy;
}

RealWeatherData TimeWifiManager::getWeatherData() const {
    RealWeatherData copy;
    if (mutex && xSemaphoreTake(mutex, pdMS_TO_TICKS(20)) == pdTRUE) {
        copy = weatherData;
        xSemaphoreGive(mutex);
    }
    return copy;
}

bool TimeWifiManager::consumeWeatherUpdated(RealWeatherData& outData) {
    bool changed = false;
    if (mutex && xSemaphoreTake(mutex, pdMS_TO_TICKS(20)) == pdTRUE) {
        if (weatherUpdatedFlag) {
            outData = weatherData;
            weatherUpdatedFlag = false;
            changed = true;
        }
        xSemaphoreGive(mutex);
    }
    return changed;
}

void TimeWifiManager::serviceMainThreadHooks() {
    bool doRtc = false;
    time_t rtcEp = 0;
    bool doLoc = false;
    float lat = 0, lon = 0;
    String locName;
    bool doWifiSave = false;
    String ipStr;

    if (mutex && xSemaphoreTake(mutex, pdMS_TO_TICKS(5)) == pdTRUE) {
        if (pendingRtcWrite) {
            doRtc = true;
            rtcEp = pendingRtcEpoch;
            pendingRtcWrite = false;
        }
        if (pendingLocSave) {
            doLoc = true;
            lat = pendingLat;
            lon = pendingLon;
            locName = pendingLocName;
            pendingLocSave = false;
        }
        if (pendingWifiSave) {
            doWifiSave = true;
            ipStr = pendingIpStr;
            pendingWifiSave = false;
        }
        xSemaphoreGive(mutex);
    }

    if (doRtc) {
        struct tm utcTm = {};
        gmtime_r(&rtcEp, &utcTm);
        if (M5.Rtc.isEnabled()) {
            M5.Rtc.setDateTime(&utcTm);
            Serial.printf("[RTC] Synced safely on Core0: %04d-%02d-%02d %02d:%02d:%02d UTC\n",
                          utcTm.tm_year + 1900, utcTm.tm_mon + 1, utcTm.tm_mday,
                          utcTm.tm_hour, utcTm.tm_min, utcTm.tm_sec);
        }
        applyTimezone();
    }
    if ((doLoc || doWifiSave) && settings) {
        if (doLoc) {
            settings->cachedLat = lat;
            settings->cachedLon = lon;
            settings->cachedLocName = locName;
        }
        if (doWifiSave) {
            settings->wifiEverConnected = true;
            settings->lastWifiIp = ipStr;
        }
        settings->save();
        Serial.printf("[NVS] Saved WiFi/Loc SSID='%s' IP='%s' ok=%d\n",
                      settings->wifiSsid.c_str(), settings->lastWifiIp.c_str(),
                      settings->wifiEverConnected ? 1 : 0);
    }
}

void TimeWifiManager::ensureWifiPins() {
    if (!pinsConfigured) {
        Serial.println("[WiFi] Setting Tab5 ESP32-C6 SDIO pins...");
        bool ok = WiFi.setPins(TAB5_WIFI_CLK, TAB5_WIFI_CMD,
                               TAB5_WIFI_D0, TAB5_WIFI_D1, TAB5_WIFI_D2, TAB5_WIFI_D3,
                               TAB5_WIFI_RST);
        Serial.printf("[WiFi] WiFi.setPins(12,13,11,10,9,8,15) -> %d\n", ok ? 1 : 0);
        pinsConfigured = true;
        vTaskDelay(pdMS_TO_TICKS(250));
    }
}

void TimeWifiManager::powerOffWifi() {
    // Keep ESP-Hosted STA initialized so Arduino WiFiGeneric internal state stays in sync;
    // disconnect + WIFI_PS_MAX_MODEM puts the ESP32-C6 radio into deep modem sleep without breaking re-scans.
    WiFi.disconnect(false, false);
    WiFi.setSleep(WIFI_PS_MAX_MODEM);
    wifiRadioOn = false;
    Serial.println("[WiFi] Radio idle (WIFI_PS_MAX_MODEM low-power standby)");
}

bool TimeWifiManager::requestWifiScan() {
    if (isBusy()) return false;
    taskState = WIFI_SCANNING;
    if (mutex && xSemaphoreTake(mutex, pdMS_TO_TICKS(50)) == pdTRUE) {
        statusMsg = "Wi-Fiスキャン中...";
        xSemaphoreGive(mutex);
    }
    if (xTaskCreatePinnedToCore(scanTaskEntry, "wifi_scan", 20480, this, 1, &workerTask, 1) != pdPASS) {
        taskState = WIFI_DONE_ERR;
        return false;
    }
    return true;
}

bool TimeWifiManager::requestNtpSync(bool forceWeather) {
    if (isBusy()) return false;
    if (!settings || settings->wifiSsid.length() == 0) {
        if (mutex && xSemaphoreTake(mutex, pdMS_TO_TICKS(50)) == pdTRUE) {
            statusMsg = "SSIDが未設定です";
            xSemaphoreGive(mutex);
        }
        taskState = WIFI_DONE_ERR;
        return false;
    }
    doNtpInSync = true;
    doWeatherInSync = forceWeather || settings->realWeatherEnabled;
    taskState = WIFI_SYNCING;
    if (mutex && xSemaphoreTake(mutex, pdMS_TO_TICKS(50)) == pdTRUE) {
        statusMsg = "Wi-Fi接続中: " + settings->wifiSsid;
        xSemaphoreGive(mutex);
    }
    if (xTaskCreatePinnedToCore(syncTaskEntry, "wifi_sync", 24576, this, 1, &workerTask, 1) != pdPASS) {
        taskState = WIFI_DONE_ERR;
        return false;
    }
    return true;
}

bool TimeWifiManager::requestTimeOnly() {
    if (isBusy()) return false;
    if (!settings || settings->wifiSsid.length() == 0) {
        if (mutex && xSemaphoreTake(mutex, pdMS_TO_TICKS(50)) == pdTRUE) {
            statusMsg = "SSIDが未設定です";
            xSemaphoreGive(mutex);
        }
        taskState = WIFI_DONE_ERR;
        return false;
    }
    doNtpInSync = true;
    doWeatherInSync = false;
    taskState = WIFI_SYNCING;
    if (mutex && xSemaphoreTake(mutex, pdMS_TO_TICKS(50)) == pdTRUE) {
        statusMsg = "NTP時刻を同期中...";
        xSemaphoreGive(mutex);
    }
    if (xTaskCreatePinnedToCore(syncTaskEntry, "wifi_sync", 24576, this, 1, &workerTask, 1) != pdPASS) {
        taskState = WIFI_DONE_ERR;
        return false;
    }
    return true;
}

bool TimeWifiManager::requestWeatherOnly() {
    if (isBusy()) return false;
    if (!settings || settings->wifiSsid.length() == 0) {
        if (mutex && xSemaphoreTake(mutex, pdMS_TO_TICKS(50)) == pdTRUE) {
            statusMsg = "SSIDが未設定です";
            xSemaphoreGive(mutex);
        }
        taskState = WIFI_DONE_ERR;
        return false;
    }
    doNtpInSync = false;
    doWeatherInSync = true;
    taskState = WIFI_SYNCING;
    if (mutex && xSemaphoreTake(mutex, pdMS_TO_TICKS(50)) == pdTRUE) {
        statusMsg = "現在地天気を取得中...";
        xSemaphoreGive(mutex);
    }
    if (xTaskCreatePinnedToCore(syncTaskEntry, "wifi_sync", 24576, this, 1, &workerTask, 1) != pdPASS) {
        taskState = WIFI_DONE_ERR;
        return false;
    }
    return true;
}

void TimeWifiManager::scanTaskEntry(void* arg) {
    static_cast<TimeWifiManager*>(arg)->runScan();
    vTaskDelete(nullptr);
}

void TimeWifiManager::syncTaskEntry(void* arg) {
    static_cast<TimeWifiManager*>(arg)->runSync();
    vTaskDelete(nullptr);
}

void TimeWifiManager::runScan() {
    ensureWifiPins();
    wifiRadioOn = true;
    bool modeOk = WiFi.mode(WIFI_STA);
    WiFi.setSleep(WIFI_PS_NONE);
    WiFi.disconnect(false, false);
    vTaskDelay(pdMS_TO_TICKS(400));

    Serial.printf("[WiFi] runScan: modeOk=%d mode=%d mac=%s\n",
                  modeOk ? 1 : 0, (int)WiFi.getMode(), WiFi.macAddress().c_str());

    int n = WiFi.scanNetworks(false, false);
    if (n < 0) {
        Serial.printf("[WiFi] scanNetworks #1 returned %d, retrying after 600ms...\n", n);
        WiFi.scanDelete();
        WiFi.disconnect(false, false);
        vTaskDelay(pdMS_TO_TICKS(600));
        n = WiFi.scanNetworks(false, false);
    }
    Serial.printf("[WiFi] scanNetworks final n=%d\n", n);
    std::vector<WifiNetworkInfo> found;
    if (n > 0) {
        for (int i = 0; i < n; ++i) {
            String ssid = WiFi.SSID(i);
            if (ssid.length() == 0) continue;
            bool exists = false;
            for (auto& e : found) {
                if (e.ssid == ssid) {
                    if (WiFi.RSSI(i) > e.rssi) e.rssi = WiFi.RSSI(i);
                    exists = true;
                    break;
                }
            }
            if (!exists) {
                found.push_back({ ssid, WiFi.RSSI(i), WiFi.encryptionType(i) != WIFI_AUTH_OPEN });
            }
        }
        for (size_t i = 0; i < found.size(); ++i) {
            for (size_t j = i + 1; j < found.size(); ++j) {
                if (found[j].rssi > found[i].rssi) std::swap(found[i], found[j]);
            }
        }
        if (found.size() > 16) found.resize(16);
    }
    WiFi.scanDelete();
    powerOffWifi();

    if (mutex && xSemaphoreTake(mutex, pdMS_TO_TICKS(100)) == pdTRUE) {
        scannedNetworks = found;
        if (n >= 0) {
            statusMsg = String(found.size()) + "件のネットワークを検出 (省エネ待機)";
            taskState = WIFI_DONE_OK;
        } else {
            statusMsg = "スキャン失敗 (C6接続確認)";
            taskState = WIFI_DONE_ERR;
        }
        xSemaphoreGive(mutex);
    }
}

WeatherType TimeWifiManager::mapWmoToWeather(int wmo, int cloudPct, float windKmh, float gustsKmh, float pressureHpa) {
    // Real-world Typhoon / Tropical Storm detection (JMA >= 17.2m/s (~62km/h), violent gusts, or deep low pressure + gale + rain)
    bool hasPrecip = (wmo >= 51);
    if (windKmh >= 62.0f ||
        (gustsKmh >= 75.0f && hasPrecip) ||
        (pressureHpa > 800.0f && pressureHpa <= 992.0f && windKmh >= 42.0f && hasPrecip)) {
        return WEATHER_TYPHOON;
    }
    if (wmo >= 95) return WEATHER_THUNDERSTORM; // 95, 96, 99 Thunderstorm
    if ((wmo >= 71 && wmo <= 77) || wmo == 85 || wmo == 86) return WEATHER_SNOW;
    if ((wmo >= 61 && wmo <= 67) || (wmo >= 80 && wmo <= 82)) return WEATHER_RAIN;
    if (wmo >= 51 && wmo <= 57) return WEATHER_DRIZZLE;
    if (wmo == 45 || wmo == 48) return WEATHER_FOG;
    // Accurate sky-cover matching so cloudy skies ALWAYS animate cloudy (not sunny clear!)
    if (wmo == 3 || cloudPct >= 82) return WEATHER_CLOUDY;
    // Real-world strong wind / gale on clear/partly-cloudy days -> WEATHER_WINDY!
    if (windKmh >= 34.0f || gustsKmh >= 50.0f) return WEATHER_WINDY;
    if (wmo == 2 || cloudPct >= 42) return WEATHER_PARTLY_CLOUDY;
    if (wmo == 1) return (cloudPct >= 28) ? WEATHER_PARTLY_CLOUDY : WEATHER_CLEAR;
    return WEATHER_CLEAR; // 0 = Clear sky
}

bool TimeWifiManager::fetchCurrentLocation(float& outLat, float& outLon, String& outCity) {
    HTTPClient http;
    http.setConnectTimeout(6000);
    http.setTimeout(6000);
    if (!http.begin("http://ip-api.com/json/?fields=status,lat,lon,city")) {
        return false;
    }
    int code = http.GET();
    if (code != HTTP_CODE_OK) {
        http.end();
        return false;
    }
    String body = http.getString();
    http.end();

    float lat = 0, lon = 0;
    String city = "";
    if (body.indexOf("\"success\"") >= 0 &&
        extractJsonFloat(body, "lat", lat) &&
        extractJsonFloat(body, "lon", lon)) {
        extractJsonString(body, "city", city);
        outLat = lat;
        outLon = lon;
        outCity = city;
        Serial.printf("[GeoIP] Current location: %s (%.4f, %.4f)\n", city.c_str(), lat, lon);
        return true;
    }
    return false;
}

bool TimeWifiManager::fetchOpenMeteoWeather(float lat, float lon, const String& locName, RealWeatherData& outW) {
    char query[288];
    snprintf(query, sizeof(query),
             "api.open-meteo.com/v1/forecast?latitude=%.4f&longitude=%.4f"
             "&current=temperature_2m,weather_code,cloud_cover,wind_speed_10m,wind_gusts_10m,surface_pressure"
             "&daily=sunrise,sunset&forecast_days=1&timezone=auto",
             lat, lon);

    String body;
    bool ok = false;

    // 1) Try ultra-lightweight plain HTTP first (zero mbedTLS heap/stack spike while audio & PPA run!)
    {
        String httpUrl = String("http://") + query;
        HTTPClient http;
        http.setConnectTimeout(7000);
        http.setTimeout(7000);
        if (http.begin(httpUrl)) {
            int code = http.GET();
            if (code == HTTP_CODE_OK) {
                body = http.getString();
                ok = (body.length() > 20);
            } else {
                Serial.printf("[Weather] HTTP plain returned %d, trying HTTPS fallback...\n", code);
            }
            http.end();
        }
    }

    // 2) Safe HTTPS fallback (runs comfortably inside 24KB wifi_sync stack!)
    if (!ok) {
        WiFiClientSecure client;
        client.setInsecure();
        String httpsUrl = String("https://") + query;
        HTTPClient http;
        http.setConnectTimeout(8000);
        http.setTimeout(8000);
        if (!http.begin(client, httpsUrl)) {
            return false;
        }
        int code = http.GET();
        if (code != HTTP_CODE_OK) {
            Serial.printf("[Weather] HTTPS error: %d\n", code);
            http.end();
            return false;
        }
        body = http.getString();
        http.end();
    }

    // Locate "current":{ section so we don't match "current_units"
    int curIdx = body.indexOf("\"current\":{");
    if (curIdx < 0) curIdx = 0;

    float temp = 0.0f, wmoF = 0.0f, cloudF = 0.0f, windF = 0.0f, gustsF = 0.0f, pressF = 1013.0f;
    if (!extractJsonFloat(body, "weather_code", wmoF, curIdx)) {
        return false;
    }
    extractJsonFloat(body, "temperature_2m", temp, curIdx);
    extractJsonFloat(body, "cloud_cover", cloudF, curIdx);
    extractJsonFloat(body, "wind_speed_10m", windF, curIdx);
    extractJsonFloat(body, "wind_gusts_10m", gustsF, curIdx);
    extractJsonFloat(body, "surface_pressure", pressF, curIdx);

    outW.valid = true;
    outW.wmoCode = (int)roundf(wmoF);
    outW.temperatureC = temp;
    outW.cloudCoverPct = constrain((int)roundf(cloudF), 0, 100);
    outW.windSpeedKmh = windF;
    outW.windGustsKmh = gustsF;
    outW.pressureHpa = pressF;
    outW.weather = mapWmoToWeather(outW.wmoCode, outW.cloudCoverPct, windF, gustsF, pressF);
    outW.locationName = locName;
    outW.updatedEpoch = time(nullptr);

    // Parse daily real-world sunrise & sunset ("YYYY-MM-DDTHH:MM") from Open-Meteo daily section!
    outW.hasSolarTimes = false;
    int dailyIdx = body.indexOf("\"daily\":{");
    if (dailyIdx >= 0) {
        auto parseIsoTime = [&](const char* key, float& outH, int& outM, int& outD) -> bool {
            String pat = String("\"") + key + "\":[\"";
            int p = body.indexOf(pat, dailyIdx);
            if (p < 0) return false;
            p += pat.length();
            if (p + 16 > (int)body.length()) return false;
            String iso = body.substring(p, p + 16); // e.g. "2027-01-02T06:51"
            int yr = 0, mo = 0, dy = 0, hr = 0, mn = 0;
            if (sscanf(iso.c_str(), "%d-%d-%dT%d:%d", &yr, &mo, &dy, &hr, &mn) == 5) {
                outH = (float)hr + (float)mn / 60.0f;
                outM = mo;
                outD = dy;
                return true;
            }
            return false;
        };
        float srH = 6.0f, ssH = 18.0f;
        int srM = 0, srD = 0, ssM = 0, ssD = 0;
        if (parseIsoTime("sunrise", srH, srM, srD) && parseIsoTime("sunset", ssH, ssM, ssD) &&
            srH >= 2.5f && srH <= 10.5f && ssH >= 13.5f && ssH <= 22.5f && ssH > srH + 2.0f) {
            outW.hasSolarTimes = true;
            outW.sunriseHour = srH;
            outW.sunsetHour = ssH;
            outW.solarMonth = srM;
            outW.solarDay = srD;
        }
    }

    Serial.printf("[Weather] %s: WMO=%d (%s) %.1fC cloud=%d%% wind=%.1fkm/h gust=%.1fkm/h %.0fhPa%s\n",
                  locName.c_str(), outW.wmoCode, weatherLabelJa(outW.weather),
                  outW.temperatureC, outW.cloudCoverPct, outW.windSpeedKmh, outW.windGustsKmh, outW.pressureHpa,
                  outW.hasSolarTimes ? " (+Solar)" : "");
    if (outW.hasSolarTimes) {
        int srh = (int)outW.sunriseHour, srm = (int)roundf((outW.sunriseHour - srh) * 60.0f);
        int ssh = (int)outW.sunsetHour,  ssm = (int)roundf((outW.sunsetHour  - ssh) * 60.0f);
        Serial.printf("[Solar/API] %02d/%02d Sunrise=%02d:%02d Sunset=%02d:%02d\n",
                      outW.solarMonth, outW.solarDay, srh, srm, ssh, ssm);
    }
    return true;
}

void TimeWifiManager::runSync() {
    // Snapshot all needed settings upfront on entry to avoid cross-core String mutations
    String ssid = settings ? settings->wifiSsid : "";
    String pass = settings ? settings->wifiPass : "";
    int tzIdx = settings ? constrain((int)settings->timezoneIdx, 0, TIMEZONE_COUNT - 1) : 0;
    bool useAutoLoc = settings ? settings->useAutoLocation : true;
    float cachedLatCopy = settings ? settings->cachedLat : TIMEZONES[tzIdx].lat;
    float cachedLonCopy = settings ? settings->cachedLon : TIMEZONES[tzIdx].lon;
    String cachedLocCopy = settings ? settings->cachedLocName : "";
    bool runNtp = doNtpInSync;
    bool runWeather = doWeatherInSync;

    ensureWifiPins();
    wifiRadioOn = true;
    bool modeOk = WiFi.mode(WIFI_STA);
    WiFi.setSleep(WIFI_PS_NONE);
    WiFi.setAutoReconnect(false);
    if (WiFi.status() == WL_CONNECTED) {
        WiFi.disconnect(false, false);
        vTaskDelay(pdMS_TO_TICKS(250));
    } else {
        vTaskDelay(pdMS_TO_TICKS(150));
    }
    Serial.printf("[WiFi] runSync: modeOk=%d mac=%s ssid='%s'\n",
                  modeOk ? 1 : 0, WiFi.macAddress().c_str(), ssid.c_str());
    WiFi.begin(ssid.c_str(), pass.c_str());

    uint32_t startMs = millis();
    while (WiFi.status() != WL_CONNECTED && (millis() - startMs) < 15000) {
        vTaskDelay(pdMS_TO_TICKS(250));
    }

    if (WiFi.status() != WL_CONNECTED) {
        powerOffWifi();
        if (mutex && xSemaphoreTake(mutex, pdMS_TO_TICKS(100)) == pdTRUE) {
            wifiConnectedOk = false;
            statusMsg = "Wi-Fi接続失敗 (PASS確認)";
            taskState = WIFI_DONE_ERR;
            xSemaphoreGive(mutex);
        }
        return;
    }

    // Connected! Persist connection info cleanly via Core 0 hook
    String curIp = WiFi.localIP().toString();
    if (mutex && xSemaphoreTake(mutex, pdMS_TO_TICKS(100)) == pdTRUE) {
        wifiConnectedOk = true;
        pendingIpStr = curIp;
        pendingWifiSave = true;
        statusMsg = "Wi-Fi接続成功 (" + curIp + ")";
        xSemaphoreGive(mutex);
    }

    bool ntpOk = !runNtp;
    if (runNtp) {
        if (mutex && xSemaphoreTake(mutex, pdMS_TO_TICKS(100)) == pdTRUE) {
            statusMsg = "NTP時刻取得中...";
            xSemaphoreGive(mutex);
        }
        g_sntpSyncedFlag = false;
        // CRITICAL: Never call configTzTime() / setenv("TZ") / tzset() from Core 1!
        // Core 0 calls localtime_r() every frame; mutating newlib TZ env on Core 1 races and crashes!
        // Use pure ESP-IDF SNTP API which updates system UTC epoch cleanly without touching TZ env!
        if (esp_sntp_enabled()) {
            esp_sntp_stop();
            vTaskDelay(pdMS_TO_TICKS(40));
        }
        esp_sntp_setoperatingmode(ESP_SNTP_OPMODE_POLL);
        esp_sntp_setservername(0, "ntp.nict.jp");
        esp_sntp_setservername(1, "time.google.com");
        esp_sntp_setservername(2, "pool.ntp.org");
        sntp_set_time_sync_notification_cb(onSntpTimeSync);
        esp_sntp_init();

        uint32_t ntpStart = millis();
        while (!g_sntpSyncedFlag && (millis() - ntpStart) < 10000) {
            vTaskDelay(pdMS_TO_TICKS(100));
        }
        ntpOk = g_sntpSyncedFlag;
        if (ntpOk) {
            Serial.printf("[NTP] Real SNTP synced cleanly! epoch=%ld\n", (long)time(nullptr));
        }

        // Fallback if UDP port 123 is blocked: parse exact UTC time from HTTP Date header (zero TZ env mutation!)
        if (!ntpOk) {
            Serial.println("[NTP] UDP SNTP timed out, trying HTTP Date header fallback...");
            HTTPClient http;
            http.setConnectTimeout(4500);
            http.setTimeout(4500);
            const char* hdrs[1] = { "Date" };
            http.collectHeaders(hdrs, 1);
            if (http.begin("http://clients3.google.com/generate_204")) {
                int code = http.GET();
                String dateHdr = http.header("Date");
                http.end();
                if (code > 0 && dateHdr.length() >= 25) {
                    struct tm gtm = {};
                    if (strptime(dateHdr.c_str(), "%a, %d %b %Y %H:%M:%S", &gtm) != nullptr) {
                        time_t ep = utcTmToEpoch(gtm.tm_year + 1900, gtm.tm_mon + 1, gtm.tm_mday,
                                                 gtm.tm_hour, gtm.tm_min, gtm.tm_sec);
                        if (ep > 1700000000L) {
                            struct timeval tv = { ep, 0 };
                            settimeofday(&tv, nullptr);
                            ntpOk = true;
                            Serial.printf("[NTP] HTTP Date synced: %s (epoch=%ld)\n", dateHdr.c_str(), (long)ep);
                        }
                    }
                }
            }
        }
        if (esp_sntp_enabled()) {
            esp_sntp_stop();
        }

        if (ntpOk) {
            time_t now = time(nullptr);
            lastNtpSyncEpoch = now;
            // Defer M5.Rtc.setDateTime() to Core 0 so it never collides with Touch I2C0!
            if (mutex && xSemaphoreTake(mutex, pdMS_TO_TICKS(100)) == pdTRUE) {
                pendingRtcEpoch = now;
                pendingRtcWrite = true;
                xSemaphoreGive(mutex);
            }
        }
    }

    bool weatherOk = false;
    RealWeatherData freshW;
    if (runWeather && settings) {
        float lat = TIMEZONES[tzIdx].lat;
        float lon = TIMEZONES[tzIdx].lon;
        String locName = TIMEZONES[tzIdx].cityEn;

        if (useAutoLoc) {
            if (mutex && xSemaphoreTake(mutex, pdMS_TO_TICKS(100)) == pdTRUE) {
                statusMsg = "現在地を特定中...";
                xSemaphoreGive(mutex);
            }
            float gLat = 0, gLon = 0;
            String gCity = "";
            if (!ipLocResolvedThisBoot || cachedLocCopy.length() == 0) {
                if (fetchCurrentLocation(gLat, gLon, gCity)) {
                    lat = gLat; lon = gLon;
                    locName = (gCity.length() > 0) ? gCity : locName;
                    // Defer NVS save to Core 0!
                    if (mutex && xSemaphoreTake(mutex, pdMS_TO_TICKS(100)) == pdTRUE) {
                        pendingLat = lat;
                        pendingLon = lon;
                        pendingLocName = locName;
                        pendingLocSave = true;
                        xSemaphoreGive(mutex);
                    }
                    ipLocResolvedThisBoot = true;
                } else if (cachedLocCopy.length() > 0) {
                    lat = cachedLatCopy;
                    lon = cachedLonCopy;
                    locName = cachedLocCopy;
                }
            } else {
                lat = cachedLatCopy;
                lon = cachedLonCopy;
                locName = cachedLocCopy;
            }
        }

        if (mutex && xSemaphoreTake(mutex, pdMS_TO_TICKS(100)) == pdTRUE) {
            statusMsg = "天気取得中 (" + locName + ")...";
            xSemaphoreGive(mutex);
        }
        weatherOk = fetchOpenMeteoWeather(lat, lon, locName, freshW);
    }

    powerOffWifi();

    if (mutex && xSemaphoreTake(mutex, pdMS_TO_TICKS(100)) == pdTRUE) {
        if (weatherOk) {
            weatherData = freshW;
            weatherUpdatedFlag = true;
        }
        if (ntpOk && weatherOk) {
            char buf[96];
            snprintf(buf, sizeof(buf), "同期完了: %s %s %.1f℃ (省エネ待機)",
                     freshW.locationName.c_str(), weatherLabelJa(freshW.weather), freshW.temperatureC);
            statusMsg = String(buf);
            taskState = WIFI_DONE_OK;
        } else if (ntpOk && !runWeather) {
            statusMsg = "時刻同期完了・RTC保存済 (省エネ待機)";
            taskState = WIFI_DONE_OK;
        } else if (weatherOk) {
            char buf[96];
            snprintf(buf, sizeof(buf), "天気更新: %s %s %.1f℃",
                     freshW.locationName.c_str(), weatherLabelJa(freshW.weather), freshW.temperatureC);
            statusMsg = String(buf);
            taskState = WIFI_DONE_OK;
        } else if (ntpOk) {
            statusMsg = "時刻同期完了 (天気取得のみ失敗)";
            taskState = WIFI_DONE_OK;
        } else {
            statusMsg = "同期タイムアウト (省エネ待機)";
            taskState = WIFI_DONE_ERR;
        }
        xSemaphoreGive(mutex);
    }
}

void TimeWifiManager::checkAutoSync() {
    if (!settings || settings->wifiSsid.length() == 0) return;
    if (isBusy()) return;

    uint32_t nowMs = millis();
    if (!bootAutoSyncDone) {
        if (nowMs > 4000) {
            bootAutoSyncDone = true;
            lastNtpAttemptMs = nowMs;
            lastWeatherAttemptMs = nowMs;
            if (settings->autoNtpSync || settings->realWeatherEnabled) {
                requestNtpSync(settings->realWeatherEnabled);
            }
        }
        return;
    }

    if (settings->autoNtpSync) {
        uint32_t ntpIntMs = (uint32_t)settings->ntpIntervalHours * 3600UL * 1000UL;
        if ((nowMs - lastNtpAttemptMs) >= ntpIntMs) {
            lastNtpAttemptMs = nowMs;
            lastWeatherAttemptMs = nowMs;
            requestNtpSync(settings->realWeatherEnabled);
            return;
        }
    }

    if (settings->realWeatherEnabled && settings->weatherIntervalMin > 0) {
        uint32_t wIntMs = (uint32_t)settings->weatherIntervalMin * 60UL * 1000UL;
        if ((nowMs - lastWeatherAttemptMs) >= wIntMs) {
            lastWeatherAttemptMs = nowMs;
            requestWeatherOnly();
        }
    }
}
