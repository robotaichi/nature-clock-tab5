#pragma once
#include <Arduino.h>
#include <M5Unified.h>
#include <functional>
#include "config.h"
#include "nature_scene.h"
#include "time_wifi.h"
#include "sound_engine.h"

enum UiModalMode : uint8_t {
    UI_NONE = 0,
    UI_SETTINGS,
    UI_DEBUG,
    UI_KEYBOARD
};

enum SettingsTab : uint8_t {
    TAB_CLOCK   = 0,
    TAB_WEATHER = 1,
    TAB_POWER   = 2,
    TAB_WIFI    = 3,
    TAB_DEBUG   = 4
};

struct SystemTelemetry {
    float fps = 0.0f;
    int targetFps = 30;
    int batteryLevel = -1;
    int batteryVoltageMv = 0;
    int batteryCurrentMa = 0;
    bool isCharging = false;
    bool isDimmed = false;
    uint8_t currentBrightness = 180;
    bool lightSensorFound = false;
    float ambientLux = -1.0f;
    uint32_t freeHeapKb = 0;
    uint32_t freePsramKb = 0;
};

class UiManager {
public:
    void begin(AppSettings* settings, NatureScene* scene, TimeWifiManager* timeWifi, SoundEngine* sound = nullptr);

    void update(float dt);
    // Immediate touch-down handling for snappy <10ms response; returns true if UI state changed
    bool handleTouchDown(int tx, int ty);
    bool handleTouchDrag(int tx, int ty);
    void handleTouchUp();
    void ensureClockVisible() { uiHidden = false; }
    bool isClockHidden() const { return uiHidden; }
    void drawSceneClock(M5Canvas& sceneCanvas, const SystemTelemetry& tel); // Fast scene clock overlay
    void draw(M5Canvas& canvas, const SystemTelemetry& tel);                // Crisp 1280x720 modal UI
    uint32_t profDateUs = 0, profTimeUs = 0, profCityUs = 0, profHudUs = 0;

    bool isModalOpen() const { return modalMode != UI_NONE; }
    UiModalMode getModalMode() const { return modalMode; }
    bool hasActiveToast() const { return toastTimer > 0.0f; }
    bool consumeSettingsChanged() { bool r = settingsChanged; settingsChanged = false; return r; }
    bool consumeRotationChanged() { bool r = rotationChanged; rotationChanged = false; return r; }
    bool consumeResolutionChanged() { bool r = resolutionChanged; resolutionChanged = false; return r; }
    void showToast(const String& msg, float durationSec = 2.2f);

private:
    AppSettings* settings = nullptr;
    NatureScene* scene = nullptr;
    TimeWifiManager* timeWifi = nullptr;
    SoundEngine* sound = nullptr;

    UiModalMode modalMode = UI_NONE;
    SettingsTab settingsTab = TAB_CLOCK;
    bool debugKeepOpen = false;
    uint8_t debugPage = 0; // 0: 天気・時間, 1: 家族・レア, 2: 動物・鳥・虫, 3: 音・システム
    bool pendingSliderSave = false;

    // Smooth UI hide/show fade (like ui-hidden in style.css)
    bool uiHidden = false;
    float uiAlpha = 1.0f;

    // Toast feedback
    String toastMsg = "";
    float toastTimer = 0.0f;

    // Keyboard state
    bool kbForPassword = false;
    bool kbAutoConnect = false;
    bool kbShift = false;
    bool kbSymbols = false;
    bool kbMaskText = false;
    String kbTitle = "";
    String kbBuffer = "";

    // Debounce & Wi-Fi state tracking
    uint32_t lastTapActionMs = 0;
    uint32_t wifiClearConfirmUntilMs = 0; // 2-step confirmation guard for Clear Wi-Fi!
    bool wifiCardExpanded = false;        // Show SSID/PASS/Delete actions ONLY after tapping the connected SSID card!
    WifiTaskState lastSeenWifiState = WIFI_IDLE;

    // Wi-Fi list scroll offset
    int wifiScrollOffset = 0;

    // Dirty flags
    bool settingsChanged = false;
    bool rotationChanged = false;
    bool resolutionChanged = false;

    // Drawing helpers
    void drawClockOverlay(M5Canvas& canvas, const SystemTelemetry& tel);
    void drawCornerButtons(M5Canvas& canvas);
    void drawSettingsModal(M5Canvas& canvas, const SystemTelemetry& tel);
    void drawSettingsClockTab(M5Canvas& canvas, int ox, int oy, int ow, int oh);
    void drawSettingsWeatherTab(M5Canvas& canvas, int ox, int oy, int ow, int oh);
    void drawSettingsPowerTab(M5Canvas& canvas, int ox, int oy, int ow, int oh, const SystemTelemetry& tel);
    void drawSettingsWifiTab(M5Canvas& canvas, int ox, int oy, int ow, int oh);
    void drawSettingsDebugTab(M5Canvas& canvas, int ox, int oy, int ow, int oh, const SystemTelemetry& tel);
    void drawDebugModal(M5Canvas& canvas, const SystemTelemetry& tel);
    void drawKeyboardModal(M5Canvas& canvas);
    void drawToast(M5Canvas& canvas);

    // Touch handlers per mode
    bool handleMainTouch(int tx, int ty);
    bool handleSettingsTouch(int tx, int ty, bool isDragging);
    bool handleDebugTouch(int tx, int ty);
    bool handleKeyboardTouch(int tx, int ty);

    void openKeyboard(const String& title, const String& initial, bool isPass, bool autoConnect = false);
    void commitKeyboard();

    // Small UI widget helpers
    static bool hitRect(int tx, int ty, int x, int y, int w, int h) {
        return tx >= x && tx <= (x + w) && ty >= y && ty <= (y + h);
    }
    static void drawButton(M5Canvas& canvas, int x, int y, int w, int h,
                           const char* label, uint32_t bgRgb, uint32_t borderRgb,
                           uint32_t textRgb = 0xFFFFFF, const lgfx::IFont* font = &fonts::lgfxJapanGothicP_24);
    static void drawSlider(M5Canvas& canvas, int x, int y, int w, int h,
                           float value01, uint32_t fillRgb);
};
