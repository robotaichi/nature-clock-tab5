#pragma once
#include <Arduino.h>
#include <time.h>
#include <vector>
#include "config.h"

struct WifiNetworkInfo {
    String ssid;
    int32_t rssi;
    bool secure;
};

struct RealWeatherData {
    bool valid = false;
    WeatherType weather = WEATHER_CLEAR;
    int wmoCode = 0;
    float temperatureC = 0.0f;
    float windSpeedKmh = 0.0f;
    float windGustsKmh = 0.0f;
    float pressureHpa = 1013.0f;
    int cloudCoverPct = 0;
    bool hasSolarTimes = false;
    float sunriseHour = 6.0f;   // Real local sunrise hour (e.g. 6.85 = 06:51)
    float sunsetHour = 18.0f;   // Real local sunset hour (e.g. 16.65 = 16:39)
    int solarMonth = 0;
    int solarDay = 0;
    String locationName = "";
    time_t updatedEpoch = 0;
};

enum WifiTaskState : uint8_t {
    WIFI_IDLE = 0,
    WIFI_SCANNING,
    WIFI_SYNCING,
    WIFI_DONE_OK,
    WIFI_DONE_ERR
};

class TimeWifiManager {
public:
    void begin(AppSettings* settings);
    void applyTimezone();
    void update(float dt);

    // Current local time accessors (respects debug override!)
    void getLocalTimeStruct(struct tm& outTm) const;
    float getHourFloat() const;
    int getMonth1Based() const;
    int getDayOfMonth() const;
    String getFormattedDateJa() const;
    String getFormattedTime(bool use24h, bool showSeconds) const;
    String getCityLabel() const;

    // Debug time override
    void setDebugTime(float hourFloat, float speedMultiplier = 0.0f);
    void clearDebugTime();
    bool isDebugTimeActive() const { return debugTimeActive; }
    float getDebugSpeed() const { return debugTimeSpeed; }

    // Async Wi-Fi / NTP + Real-time Weather operations (run in background FreeRTOS task)
    bool requestWifiScan();
    bool requestNtpSync(bool forceWeather = true);
    bool requestTimeOnly();
    bool requestWeatherOnly();
    bool isBusy() const;
    WifiTaskState getState() const { return taskState; }
    String getStatusMessage() const;
    String getLastSyncString() const;
    String getLastIp() const;
    bool isWifiActive() const { return wifiRadioOn; }
    bool isWifiConnectedOk() const;
    std::vector<WifiNetworkInfo> getScannedNetworks() const;

    // Real-time weather accessors
    RealWeatherData getWeatherData() const;
    bool consumeWeatherUpdated(RealWeatherData& outData);
    // Called safely on Core 0 (same core as Touch/Power I2C0!) to persist RTC & GeoIP location without cross-core I2C races
    void serviceMainThreadHooks();

    // Periodic auto-sync check (NTP + Weather)
    void checkAutoSync();

private:
    AppSettings* settings = nullptr;
    bool rtcSyncedFromHw = false;
    bool pinsConfigured = false;
    volatile bool wifiRadioOn = false;

    // Debug time simulation
    bool debugTimeActive = false;
    float debugHourFloat = 12.0f;
    float debugTimeSpeed = 0.0f;

    // Async state
    volatile WifiTaskState taskState = WIFI_IDLE;
    volatile bool doNtpInSync = true;
    volatile bool doWeatherInSync = true;
    String statusMsg = "待機中 (省エネOFF)";
    time_t lastNtpSyncEpoch = 0;
    uint32_t lastNtpAttemptMs = 0;
    uint32_t lastWeatherAttemptMs = 0;
    bool bootAutoSyncDone = false;
    bool ipLocResolvedThisBoot = false;
    std::vector<WifiNetworkInfo> scannedNetworks;
    RealWeatherData weatherData;
    bool weatherUpdatedFlag = false;
    bool pendingRtcWrite = false;
    time_t pendingRtcEpoch = 0;
    bool pendingLocSave = false;
    float pendingLat = 35.6812f;
    float pendingLon = 139.7671f;
    String pendingLocName = "";
    bool pendingWifiSave = false;
    String pendingIpStr = "";
    bool wifiConnectedOk = false;
    SemaphoreHandle_t mutex = nullptr;
    TaskHandle_t workerTask = nullptr;

    void initSystemTimeFromRtc();
    void ensureWifiPins();
    void powerOffWifi();
    static void scanTaskEntry(void* arg);
    static void syncTaskEntry(void* arg);
    void runScan();
    void runSync();
    bool fetchCurrentLocation(float& outLat, float& outLon, String& outCity);
    bool fetchOpenMeteoWeather(float lat, float lon, const String& locName, RealWeatherData& outW);
    static WeatherType mapWmoToWeather(int wmo, int cloudPct, float windKmh, float gustsKmh, float pressureHpa);
};
