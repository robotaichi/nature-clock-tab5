#include <Arduino.h>
#include <M5Unified.h>
#include <driver/ppa.h>
#include <esp_heap_caps.h>
#include <esp_cache.h>
#include <lgfx/v1/panel/Panel_FrameBufferBase.hpp>
#include "config.h"
#include "nature_scene.h"
#include "time_wifi.h"
#include "ui_manager.h"
#include "sound_engine.h"

static AppSettings g_settings;
static TimeWifiManager g_timeWifi;
static NatureScene g_scene;
static UiManager g_ui;
static SoundEngine g_sound;

// Dual-Resolution Architecture:
// 1) Two 640x360 (450KB each, fits 100% inside ESP32-P4's 512KB L2 cache!) scene buffers ->
//    ESP32-P4 Hardware PPA simultaneously 2x upscales + 90/270-deg rotates directly to 720x1280 MIPI-DSI!
// 2) One 1280x720 native HD canvas + cached backdrop for instant-response Settings / Debug / Keyboard modals!
static M5Canvas g_sceneCanvas[2] = { M5Canvas(&M5.Display), M5Canvas(&M5.Display) };
static uint16_t* g_sceneBuf[2] = { nullptr, nullptr };
static int g_curSceneBuf = 0;
static int g_curSceneW = SCREEN_W;
static int g_curSceneH = SCREEN_H;

static M5Canvas g_hdCanvas(&M5.Display);
static uint16_t* g_hdBuf = nullptr;
static bool g_modalBackdropReady = false;
static uint32_t g_lastModalRedrawMs = 0;
static bool g_modalDirty = true;

// ESP32-P4 Hardware PPA 2D Scale-Rotate-Mirror handle & async completion semaphore
static ppa_client_handle_t g_ppaSrm = nullptr;
static SemaphoreHandle_t g_ppaDoneSem = nullptr;
static bool g_ppaInFlight = false;
static void* g_dsiFb = nullptr;
static size_t g_dsiFbSize = 0;

static SystemTelemetry g_tel;
static uint32_t g_lastTouchMs = 0;
static float g_smoothBrightness = 180.0f;
static uint32_t g_lastTelemetryMs = 0;
static uint32_t g_fpsFrameCount = 0;
static uint32_t g_fpsWindowStartMs = 0;

// Touch state (100Hz responsive polling!)
static bool g_touchDown = false;
static bool g_touchActionHappened = false;

static bool IRAM_ATTR onPpaTransDone(ppa_client_handle_t, ppa_event_data_t*, void* user_data) {
    if (!user_data) return false;
    BaseType_t woken = pdFALSE;
    xSemaphoreGiveFromISR((SemaphoreHandle_t)user_data, &woken);
    return woken == pdTRUE;
}

static void applyDisplayRotation() {
    M5.Display.setRotation(g_settings.flipRotation ? 1 : 3);
}

static bool initHardwarePpaBlit() {
    auto* fbPanel = static_cast<lgfx::Panel_FrameBufferBase*>(M5.Display.getPanel());
    if (!fbPanel) return false;
    g_dsiFb = fbPanel->getBuffer(0);
    if (!g_dsiFb) return false;

    const auto& pcfg = fbPanel->config();
    g_dsiFbSize = (size_t)pcfg.panel_width * (size_t)pcfg.panel_height * 2;
    Serial.printf("[PPA] DSI panel=%dx%d offset_rot=%d fb=%p size=%u\n",
                  pcfg.panel_width, pcfg.panel_height, pcfg.offset_rotation,
                  g_dsiFb, (unsigned)g_dsiFbSize);

    ppa_client_config_t ppaCfg = {};
    ppaCfg.oper_type = PPA_OPERATION_SRM;
    ppaCfg.max_pending_trans_num = 1;
    ppaCfg.data_burst_length = PPA_DATA_BURST_LENGTH_128;
    esp_err_t err = ppa_register_client(&ppaCfg, &g_ppaSrm);
    if (err != ESP_OK) {
        Serial.printf("[PPA] Register failed: %d\n", (int)err);
        g_ppaSrm = nullptr;
        return false;
    }

    g_ppaDoneSem = xSemaphoreCreateBinary();
    ppa_event_callbacks_t cbs = {};
    cbs.on_trans_done = onPpaTransDone;
    ppa_client_register_event_callbacks(g_ppaSrm, &cbs);

    Serial.println("[PPA] Async Hardware 2D Scale+Rotate Accelerator READY!");
    return true;
}

static void waitPpaIdle() {
    if (g_ppaInFlight && g_ppaDoneSem) {
        xSemaphoreTake(g_ppaDoneSem, pdMS_TO_TICKS(200));
        g_ppaInFlight = false;
    }
}

// Direct, ultra-responsive touch poller (125Hz max, zero cross-core I2C contention!)
static uint32_t g_lastTouchPollMs = 0;

static bool pollTouchOnce(bool forceNow = false) {
    uint32_t nowMs = millis();
    if (!forceNow && (nowMs - g_lastTouchPollMs < 8)) return false;
    g_lastTouchPollMs = nowMs;

    int32_t tx = 0, ty = 0;
    bool pressed = (M5.Display.getTouch(&tx, &ty) > 0);

    if (pressed) {
        if (!g_touchDown) {
            g_touchDown = true;
            g_lastTouchMs = nowMs;
            Serial.printf("[Touch] DOWN x=%d y=%d modal=%d dimmed=%d\n",
                          (int)tx, (int)ty, g_ui.isModalOpen() ? 1 : 0, g_tel.isDimmed ? 1 : 0);

            if (g_tel.isDimmed) {
                g_tel.isDimmed = false;
                g_ui.ensureClockVisible();
                g_touchActionHappened = true;
                return true;
            }
            if (g_ui.handleTouchDown((int)tx, (int)ty)) {
                g_modalDirty = true;
                g_touchActionHappened = true;
                return true;
            }
        } else {
            g_lastTouchMs = nowMs;
            if (g_ui.handleTouchDrag((int)tx, (int)ty)) {
                g_modalDirty = true;
                g_touchActionHappened = true;
                return true;
            }
        }
    } else if (g_touchDown) {
        g_touchDown = false;
        g_ui.handleTouchUp();
    }
    return false;
}

static void applySceneResolution(bool preserveWeather) {
    waitPpaIdle();
    WeatherType prevW = g_scene.getWeather();
    float prevSnow = g_scene.getSnowLevel();
    getResolutionDims(g_settings.resolutionMode, g_curSceneW, g_curSceneH);

    // Clear MIPI-DSI framebuffer cleanly on resolution switch so zero stale edge pixels can ever remain
    if (g_dsiFb && g_dsiFbSize > 0) {
        memset(g_dsiFb, 0, g_dsiFbSize);
        esp_cache_msync(g_dsiFb, g_dsiFbSize, ESP_CACHE_MSYNC_FLAG_DIR_C2M | ESP_CACHE_MSYNC_FLAG_UNALIGNED);
    }

    for (int i = 0; i < 2; ++i) {
        if (g_sceneBuf[i]) {
            // GOLDEN INVARIANT: setColorDepth MUST be called BEFORE setBuffer(..., 0)!
            g_sceneCanvas[i].setColorDepth(lgfx::color_depth_t::rgb565_nonswapped);
            g_sceneCanvas[i].setBuffer(g_sceneBuf[i], g_curSceneW, g_curSceneH, 0);
        }
    }
    g_scene.init(g_curSceneW, g_curSceneH);
    if (preserveWeather) {
        g_scene.setWeather(prevW, false);
        g_scene.setSnowLevel(prevSnow);
        RealWeatherData rw = g_timeWifi.getWeatherData();
        if (rw.valid && g_settings.realWeatherEnabled) {
            g_scene.setRealWindSpeedKmh(rw.windSpeedKmh);
            g_scene.setRealTemperatureC(rw.temperatureC);
        }
    }
    Serial.printf("[Res] Active scene resolution: %dx%d (mode=%u, match0=%d)\n",
                  g_curSceneW, g_curSceneH, (unsigned)g_settings.resolutionMode,
                  g_sceneCanvas[0].getBuffer() == g_sceneBuf[0] ? 1 : 0);
}

static void submitSceneAsync(int bufIdx) {
    if (g_ppaSrm && g_dsiFb && g_sceneBuf[bufIdx]) {
        waitPpaIdle();
        auto* fbPanel = static_cast<lgfx::Panel_FrameBufferBase*>(M5.Display.getPanel());
        const auto& pcfg = fbPanel->config();
        int internalRot = (M5.Display.getRotation() + pcfg.offset_rotation) & 3;

        esp_cache_msync(g_sceneBuf[bufIdx], (size_t)g_curSceneW * g_curSceneH * 2,
                        ESP_CACHE_MSYNC_FLAG_DIR_C2M | ESP_CACHE_MSYNC_FLAG_UNALIGNED);

        ppa_srm_oper_config_t srm = {};
        srm.in.buffer = g_sceneBuf[bufIdx];
        srm.in.pic_w = g_curSceneW;
        srm.in.pic_h = g_curSceneH;
        srm.in.block_w = g_curSceneW;
        srm.in.block_h = g_curSceneH;
        srm.in.srm_cm = PPA_SRM_COLOR_MODE_RGB565;

        srm.out.buffer = g_dsiFb;
        srm.out.buffer_size = g_dsiFbSize;
        srm.out.pic_w = pcfg.panel_width;
        srm.out.pic_h = pcfg.panel_height;
        srm.out.srm_cm = PPA_SRM_COLOR_MODE_RGB565;

        srm.rotation_angle = (internalRot == 1) ? PPA_SRM_ROTATION_ANGLE_270 : PPA_SRM_ROTATION_ANGLE_90;
        srm.scale_x = (float)SCREEN_W / (float)g_curSceneW;
        srm.scale_y = (float)SCREEN_H / (float)g_curSceneH;
        srm.mode = PPA_TRANS_MODE_NON_BLOCKING;
        srm.user_data = g_ppaDoneSem;

        if (ppa_do_scale_rotate_mirror(g_ppaSrm, &srm) == ESP_OK) {
            g_ppaInFlight = true;
            return;
        }
    }
}

static void renderAndSubmitHdModal(int sceneBufIdx) {
    (void)sceneBufIdx;
    if (!g_hdBuf) return;
    waitPpaIdle();

    // Clean dark backdrop + razor-sharp native 1280x720 modal UI (explicit uint32_t so M5GFX uses RGB888, NOT truncated RGB565!)
    g_hdCanvas.fillScreen(0x0C1018U);
    g_ui.draw(g_hdCanvas, g_tel);

    if (g_ppaSrm && g_dsiFb) {
        auto* fbPanel = static_cast<lgfx::Panel_FrameBufferBase*>(M5.Display.getPanel());
        const auto& pcfg = fbPanel->config();
        int internalRot = (M5.Display.getRotation() + pcfg.offset_rotation) & 3;

        esp_cache_msync(g_hdBuf, (size_t)SCREEN_W * SCREEN_H * 2,
                        ESP_CACHE_MSYNC_FLAG_DIR_C2M | ESP_CACHE_MSYNC_FLAG_UNALIGNED);

        ppa_srm_oper_config_t rot = {};
        rot.in.buffer = g_hdBuf;
        rot.in.pic_w = SCREEN_W;
        rot.in.pic_h = SCREEN_H;
        rot.in.block_w = SCREEN_W;
        rot.in.block_h = SCREEN_H;
        rot.in.srm_cm = PPA_SRM_COLOR_MODE_RGB565;
        rot.out.buffer = g_dsiFb;
        rot.out.buffer_size = g_dsiFbSize;
        rot.out.pic_w = pcfg.panel_width;
        rot.out.pic_h = pcfg.panel_height;
        rot.out.srm_cm = PPA_SRM_COLOR_MODE_RGB565;
        rot.rotation_angle = (internalRot == 1) ? PPA_SRM_ROTATION_ANGLE_270 : PPA_SRM_ROTATION_ANGLE_90;
        rot.scale_x = 1.0f;
        rot.scale_y = 1.0f;
        rot.mode = PPA_TRANS_MODE_NON_BLOCKING;
        rot.user_data = g_ppaDoneSem;
        if (ppa_do_scale_rotate_mirror(g_ppaSrm, &rot) == ESP_OK) {
            g_ppaInFlight = true;
            return;
        }
    }
    g_hdCanvas.pushSprite(0, 0);
}

// External Grove Port.A BH1750 / M5Stack DLight Unit lightweight driver
static bool g_alsPortPowered = false;
static uint8_t g_bh1750Addr = 0;
static float g_smoothedLux = -1.0f;
static uint32_t g_lastAlsPollMs = 0;

static bool bh1750WriteCmd(uint8_t addr, uint8_t cmd) {
    if (!M5.Ex_I2C.start(addr, false, 100000)) return false;
    bool ok = M5.Ex_I2C.write(cmd);
    return M5.Ex_I2C.stop() && ok;
}

static bool bh1750ReadRaw(uint8_t addr, uint16_t& outRaw) {
    uint8_t buf[2] = {0, 0};
    if (!M5.Ex_I2C.start(addr, true, 100000)) return false;
    bool ok = M5.Ex_I2C.read(buf, 2, true);
    bool st = M5.Ex_I2C.stop();
    if (!ok || !st) return false;
    outRaw = ((uint16_t)buf[0] << 8) | buf[1];
    return true;
}

static void syncExternalLightSensorPower() {
    if (g_settings.autoLightSensor && !g_alsPortPowered) {
        M5.Power.setExtOutput(true, m5::ext_port_mask_t::ext_PA);
        g_alsPortPowered = true;
        g_bh1750Addr = 0;
        g_smoothedLux = -1.0f;
        g_tel.lightSensorFound = false;
        g_tel.ambientLux = -1.0f;
        vTaskDelay(pdMS_TO_TICKS(30));
        M5.Ex_I2C.begin();
    } else if (!g_settings.autoLightSensor && g_alsPortPowered) {
        M5.Power.setExtOutput(false);
        g_alsPortPowered = false;
        g_bh1750Addr = 0;
        g_smoothedLux = -1.0f;
        g_tel.lightSensorFound = false;
        g_tel.ambientLux = -1.0f;
    }
}

static void pollExternalLightSensor(uint32_t nowMs) {
    if (!g_settings.autoLightSensor) return;
    if (!g_alsPortPowered) syncExternalLightSensorPower();
    if (nowMs - g_lastAlsPollMs < 1200) return;
    g_lastAlsPollMs = nowMs;

    if (g_bh1750Addr == 0) {
        static const uint8_t CANDIDATES[2] = { 0x23, 0x5C };
        for (int i = 0; i < 2; ++i) {
            if (bh1750WriteCmd(CANDIDATES[i], 0x01) &&
                bh1750WriteCmd(CANDIDATES[i], 0x10)) {
                g_bh1750Addr = CANDIDATES[i];
                g_tel.lightSensorFound = true;
                Serial.printf("[ALS] BH1750 DLight detected on Port.A addr=0x%02X\n", g_bh1750Addr);
                break;
            }
        }
        if (g_bh1750Addr == 0) {
            g_tel.lightSensorFound = false;
            g_tel.ambientLux = -1.0f;
        }
        return;
    }

    uint16_t raw = 0;
    if (bh1750ReadRaw(g_bh1750Addr, raw)) {
        float lux = (float)raw / 1.2f;
        if (g_smoothedLux < 0.0f) g_smoothedLux = lux;
        else g_smoothedLux = g_smoothedLux * 0.72f + lux * 0.28f;
        g_tel.ambientLux = g_smoothedLux;
        g_tel.lightSensorFound = true;
    } else {
        g_bh1750Addr = 0;
        g_tel.lightSensorFound = false;
        g_tel.ambientLux = -1.0f;
    }
}

// Applies hardware backlight brightness down to true physical minimum (1/512..4/512 LEDC PWM duty — 0.0ms CPU!)
static void applyHardwareBrightness(uint8_t bri) {
    M5.Display.setBrightness(bri);
    if (bri >= 1 && bri <= 4) {
        // Fine 9-bit LEDC PWM steps: bri 1..4 -> 1/512 (0.19%) .. 4/512 (0.78%) natively in hardware!
        ledcWrite(22, bri);
    }
}

// Ultra-fast 4-pixel-at-a-time 64-bit shift-dim ONLY at absolute minimum bri==1 (pitch-black bedroom!)
static void applySoftwareUltraDim(uint16_t* buf, int count, uint8_t curBri) {
    if (curBri > 1 || !buf) return;
    uint64_t* p64 = (uint64_t*)buf;
    int quads = count >> 2;
    for (int i = 0; i < quads; ++i) {
        p64[i] = (p64[i] >> 1) & 0x7BEF7BEF7BEF7BEFULL;
    }
}

static float getLocalUtcOffsetHours(time_t ep) {
    if (ep < 1700000000L) ep = 1735776000L;
    struct tm lt = {}, gt = {};
    if (!localtime_r(&ep, &lt) || !gmtime_r(&ep, &gt)) return 9.0f;
    auto civilDays = [](int y, int m, int d) -> int32_t {
        y -= (m <= 2) ? 1 : 0;
        int32_t era = (y >= 0 ? y : y - 399) / 400;
        uint32_t yoe = (uint32_t)(y - era * 400);
        uint32_t doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
        uint32_t doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
        return era * 146097 + (int32_t)doe - 719468;
    };
    int32_t dDiff = civilDays(lt.tm_year + 1900, lt.tm_mon + 1, lt.tm_mday)
                  - civilDays(gt.tm_year + 1900, gt.tm_mon + 1, gt.tm_mday);
    int diffMin = dDiff * 1440 + (lt.tm_hour - gt.tm_hour) * 60 + (lt.tm_min - gt.tm_min);
    return (float)diffMin / 60.0f;
}

static uint8_t computeTargetBrightness(float hourFloat, bool& outIsDimmed) {
    outIsDimmed = false;
    float baseF = (float)g_settings.brightness;
    float minNightF = (float)min(g_settings.nightBrightness, g_settings.brightness);

    // 1. External BH1750 / DLight ambient light sensor overrides time curve when detected
    if (g_settings.autoLightSensor && g_tel.lightSensorFound && g_tel.ambientLux >= 0.0f) {
        // Log10 curve: 0 lx -> 0.0, 10 lx -> 0.35, 100 lx -> 0.67, 1000+ lx -> 1.0
        float t = constrain(log10f(g_tel.ambientLux + 1.0f) / 3.0f, 0.0f, 1.0f);
        baseF = minNightF + (baseF - minNightF) * (t * t * 0.4f + t * 0.6f);
    } else if (g_settings.nightAutoDim) {
        // 2. Smooth 24h solar twilight dimming curve synced to today's real-world sunrise & sunset!
        float sr = g_scene.getSunriseHour();
        float ss = g_scene.getSunsetHour();
        float duskStart = constrain(ss - 0.25f, 15.0f, 20.5f);
        float duskEnd   = fmaxf(21.5f, duskStart + 2.5f);
        float dawnStart = constrain(sr - 0.60f, 3.5f, 7.5f);
        float dawnEnd   = dawnStart + 2.4f;
        float nightWeight = 0.0f;
        if (hourFloat >= duskEnd || hourFloat < dawnStart) {
            nightWeight = 1.0f;
        } else if (hourFloat >= duskStart && hourFloat < duskEnd) {
            float u = (hourFloat - duskStart) / fmaxf(0.5f, duskEnd - duskStart);
            nightWeight = 0.5f - 0.5f * cosf(u * 3.14159265f);
        } else if (hourFloat >= dawnStart && hourFloat < dawnEnd) {
            float u = (hourFloat - dawnStart) / fmaxf(0.5f, dawnEnd - dawnStart);
            nightWeight = 0.5f + 0.5f * cosf(u * 3.14159265f);
        }
        baseF = baseF + (minNightF - baseF) * nightWeight;
    }

    uint8_t base = (uint8_t)constrain((int)roundf(baseF), 1, 255);

    if (g_settings.lowBatteryEco && g_tel.batteryLevel >= 0 && g_tel.batteryLevel < 25 && !g_tel.isCharging) {
        base = min(base, (uint8_t)45);
    }

    if (g_settings.idleDimMinutes > 0 && !g_ui.isModalOpen()) {
        uint32_t idleMs = millis() - g_lastTouchMs;
        if (idleMs > (uint32_t)g_settings.idleDimMinutes * 60000UL) {
            base = min(base, (uint8_t)max(1, (int)g_settings.nightBrightness / 2));
            outIsDimmed = true;
        }
    }

    return constrain(base, 1, 255);
}

static int computeTargetFps(bool isDimmed) {
    if (g_ui.isModalOpen() || (millis() - g_lastTouchMs) < 3000) {
        return 30;
    }
    if (isDimmed) {
        return g_scene.hasLivelyAnimations() ? 20 : 12;
    }
    if (g_settings.lowBatteryEco && g_tel.batteryLevel >= 0 && g_tel.batteryLevel < 25 && !g_tel.isCharging) {
        return 16;
    }
    // Always stay buttery smooth 30-40 FPS when undimmed so swaying grass & rain NEVER look choppy!
    return (g_settings.resolutionMode == RES_ECO_640) ? 40 : 30;
}

void setup() {
    auto cfg = M5.config();
    cfg.external_speaker_value = 0;
    cfg.internal_spk = true; // Enable Tab5 built-in ES8388 speaker for real-time nature soundscape!
    cfg.internal_mic = false;
    cfg.output_power = false;
    M5.begin(cfg);
    Serial.begin(115200);

    M5.Power.setExtOutput(false);

    g_settings.load();
    applyDisplayRotation();
    syncExternalLightSensorPower();

    g_smoothBrightness = (float)g_settings.brightness;
    g_tel.currentBrightness = g_settings.brightness;
    applyHardwareBrightness(g_settings.brightness);

    // Allocate both double-buffered scene canvases at full native 1280x720 capacity in 32MB PSRAM
    // so switching between 640p / 960p / 1280p is instant and zero-fragmentation!
    size_t maxSceneBytes = (size_t)SCREEN_W * SCREEN_H * 2;
    for (int i = 0; i < 2; ++i) {
        g_sceneBuf[i] = (uint16_t*)heap_caps_aligned_alloc(128, maxSceneBytes, MALLOC_CAP_SPIRAM);
    }

    size_t hdBytes = (size_t)SCREEN_W * SCREEN_H * 2;
    g_hdBuf = (uint16_t*)heap_caps_aligned_alloc(128, hdBytes, MALLOC_CAP_SPIRAM);
    if (g_hdBuf) {
        g_hdCanvas.setColorDepth(lgfx::color_depth_t::rgb565_nonswapped);
        g_hdCanvas.setBuffer(g_hdBuf, SCREEN_W, SCREEN_H, 0);
        Serial.printf("[Canvas] hd buf=%p canvasBuf=%p match=%d\n",
                      g_hdBuf, g_hdCanvas.getBuffer(),
                      g_hdCanvas.getBuffer() == g_hdBuf ? 1 : 0);
    }

    initHardwarePpaBlit();

    g_timeWifi.begin(&g_settings);
    g_sound.begin(&g_settings);
    g_scene.setSoundEngine(&g_sound);
    applySceneResolution(false);
    // Restore previous persisted weather immediately on boot so reboot/flash never abruptly resets to Clear!
    if (g_settings.hasSavedWeather) {
        g_scene.setWeather((WeatherType)constrain((int)g_settings.savedWeather, 0, 9), g_settings.realWeatherEnabled);
        g_scene.setRealTemperatureC(g_settings.savedTempC);
        g_scene.setRealWindSpeedKmh(g_settings.savedWindKmh);
        Serial.printf("[Weather] Restored saved weather=%u (%s) temp=%.1fC wind=%.1fkm/h\n",
                      (unsigned)g_settings.savedWeather,
                      weatherLabelJa((WeatherType)g_settings.savedWeather),
                      g_settings.savedTempC, g_settings.savedWindKmh);
    }
    g_ui.begin(&g_settings, &g_scene, &g_timeWifi, &g_sound);

    g_lastTouchMs = millis();
    g_fpsWindowStartMs = millis();

    // Ensure touch controller is awake & active
    if (M5.Display.touch()) {
        M5.Display.touch()->wakeup();
    }

    Serial.printf("[NatureClock] Tab5 Ready! Board=%d Display=%dx%d Touch=%d RTC=%d\n",
                  (int)M5.getBoard(), M5.Display.width(), M5.Display.height(),
                  M5.Touch.isEnabled() ? 1 : 0, M5.Rtc.isEnabled() ? 1 : 0);
}

void loop() {
    static uint32_t lastFrameUs = micros();
    static float s_smoothDt = 0.025f;
    uint32_t frameStartMs = millis();
    uint32_t nowUs = micros();
    float rawDt = (float)(nowUs - lastFrameUs) * 1e-6f;
    lastFrameUs = nowUs;
    if (rawDt < 0.004f) rawDt = 0.004f;
    if (rawDt > 0.08f)  rawDt = 0.08f;
    // Lightly smooth dt so occasional I2C telemetry reads never cause visible particle jitter!
    s_smoothDt = s_smoothDt * 0.65f + rawDt * 0.35f;
    float dt = s_smoothDt;

    // 1. Poll touch (if not already woken by touch during idle sleep)
    if (!g_touchActionHappened) {
        pollTouchOnce();
    }
    g_touchActionHappened = false;

    if (g_ui.consumeRotationChanged()) {
        waitPpaIdle();
        applyDisplayRotation();
        g_modalDirty = true;
    }
    if (g_ui.consumeResolutionChanged()) {
        applySceneResolution(true);
        g_modalDirty = true;
    }
    if (g_ui.consumeSettingsChanged()) {
        syncExternalLightSensorPower();
        // Immediately re-sync scene weather when real-time weather option is enabled
        if (g_settings.realWeatherEnabled) {
            RealWeatherData rwNow = g_timeWifi.getWeatherData();
            if (rwNow.valid) {
                g_scene.setWeather(rwNow.weather, true);
                g_scene.setRealWindSpeedKmh(rwNow.windSpeedKmh);
                g_scene.setRealTemperatureC(rwNow.temperatureC);
            }
        }
    }
    pollExternalLightSensor(frameStartMs);

    // 2. Stagger hardware I2C battery reads + bulletproof glitch rejection (NEVER flashes 0%!)
    static uint8_t s_telStep = 0;
    static int s_mv = 0, s_ma = 0, s_lv = -1;
    static bool s_chg = false;
    if (frameStartMs - g_lastTelemetryMs >= 500) {
        g_lastTelemetryMs = frameStartMs;
        switch (s_telStep & 3) {
            case 0: s_mv  = M5.Power.getBatteryVoltage(); break;
            case 1: s_ma  = M5.Power.getBatteryCurrent(); break;
            case 2: s_chg = M5.Power.isCharging();        break;
            case 3:
                s_lv = M5.Power.getBatteryLevel();
                if (s_mv >= 5500) g_tel.batteryVoltageMv = s_mv;
                g_tel.batteryCurrentMa = s_ma;
                g_tel.isCharging = s_chg;
                {
                    static int stableBatLv = -1;
                    static int pendingJumpLv = -1;
                    static uint8_t pendingJumpCount = 0;

                    // Physically impossible on 2S Li-ion: 0% while voltage >= 6200mV -> reject spurious I2C/IP2326 glitch!
                    bool readingValid = (s_mv >= 5800 && s_lv >= 0 && s_lv <= 100) && !(s_lv == 0 && s_mv >= 6200);
                    if (readingValid) {
                        if (stableBatLv < 0) {
                            stableBatLv = s_lv;
                            pendingJumpCount = 0;
                        } else if (abs(s_lv - stableBatLv) <= 10) {
                            stableBatLv = s_lv;
                            pendingJumpCount = 0;
                        } else {
                            // Require 3 consecutive agreeing readings before accepting any >10% jump
                            if (pendingJumpCount > 0 && abs(s_lv - pendingJumpLv) <= 6) {
                                pendingJumpCount++;
                                if (pendingJumpCount >= 3) {
                                    stableBatLv = s_lv;
                                    pendingJumpCount = 0;
                                }
                            } else {
                                pendingJumpLv = s_lv;
                                pendingJumpCount = 1;
                            }
                        }
                        g_tel.batteryLevel = stableBatLv;
                    } else if (stableBatLv >= 0) {
                        g_tel.batteryLevel = stableBatLv;
                    }
                }
                g_tel.freeHeapKb = ESP.getFreeHeap() / 1024;
                g_tel.freePsramKb = ESP.getFreePsram() / 1024;
                if (g_ui.isModalOpen()) g_modalDirty = true;
                break;
        }
        s_telStep++;
    }

    // 3. Update Time/Wi-Fi, safely commit Core 0 RTC/NVS hooks, apply real-time weather
    g_timeWifi.serviceMainThreadHooks();
    g_timeWifi.update(dt);
    RealWeatherData rw;
    if (g_timeWifi.consumeWeatherUpdated(rw) && rw.valid) {
        if (rw.hasSolarTimes) {
            g_scene.setRealSolarTimes(rw.sunriseHour, rw.sunsetHour, rw.solarMonth, rw.solarDay);
        }
        if (g_settings.realWeatherEnabled) {
            g_scene.setWeather(rw.weather, true);
            g_scene.setRealWindSpeedKmh(rw.windSpeedKmh);
            g_scene.setRealTemperatureC(rw.temperatureC);
            bool changed = !g_settings.hasSavedWeather ||
                           g_settings.savedWeather != (uint8_t)rw.weather ||
                           fabsf(g_settings.savedTempC - rw.temperatureC) >= 1.0f ||
                           fabsf(g_settings.savedWindKmh - rw.windSpeedKmh) >= 3.0f;
            if (changed) {
                g_settings.hasSavedWeather = true;
                g_settings.savedWeather = (uint8_t)rw.weather;
                g_settings.savedTempC = rw.temperatureC;
                g_settings.savedWindKmh = rw.windSpeedKmh;
                g_settings.save();
            }
        }
    }
    // Also remember active weather if changed manually / before next reboot (writes ONLY on actual change!)
    {
        uint8_t curW = (uint8_t)g_scene.getWeather();
        if (!g_settings.hasSavedWeather || g_settings.savedWeather != curW) {
            g_settings.hasSavedWeather = true;
            g_settings.savedWeather = curW;
            g_settings.savedTempC = g_scene.getEffectiveTempC();
            g_settings.save();
        }
    }

    float hourFloat = g_timeWifi.getHourFloat();
    int tzIdx = constrain((int)g_settings.timezoneIdx, 0, TIMEZONE_COUNT - 1);
    float obsLat = g_settings.useAutoLocation ? g_settings.cachedLat : TIMEZONES[tzIdx].lat;
    float obsLon = g_settings.useAutoLocation ? g_settings.cachedLon : TIMEZONES[tzIdx].lon;
    bool isSouthern = (obsLat < 0.0f);
    // Keep daily real-world Sunrise & Sunset synchronized with live observer location & timezone!
    g_scene.setObserverLocation(obsLat, obsLon, getLocalUtcOffsetHours(time(nullptr)));
    g_scene.update(dt, hourFloat, g_timeWifi.getMonth1Based(), g_timeWifi.getDayOfMonth(),
                   (SeasonType)g_settings.seasonOverride, isSouthern);
    AmbientAudioState audioState;
    g_scene.fillAudioState(audioState);
    g_sound.updateOnMainCore(audioState);
    g_ui.update(dt);

    // 4. Smooth backlight brightness control (down to true ultra-low 1/512 PWM + software dim veil!)
    bool isDimmed = false;
    uint8_t targetBri = computeTargetBrightness(hourFloat, isDimmed);
    g_tel.isDimmed = isDimmed;
    if (!g_ui.isModalOpen()) {
        g_smoothBrightness += ((float)targetBri - g_smoothBrightness) * fminf(1.0f, dt * 6.0f);
        uint8_t curBri = (uint8_t)constrain((int)roundf(g_smoothBrightness), 1, 255);
        if (curBri != g_tel.currentBrightness) {
            g_tel.currentBrightness = curBri;
            applyHardwareBrightness(curBri);
        }
    } else {
        if (g_tel.currentBrightness != g_settings.brightness) {
            g_tel.currentBrightness = g_settings.brightness;
            g_smoothBrightness = (float)g_settings.brightness;
            applyHardwareBrightness(g_settings.brightness);
        }
    }

    // 5. Render Frame!
    static uint32_t s_profDrawUs = 0, s_profClkUs = 0, s_profPpaUs = 0;
    int idx = g_curSceneBuf;
    if (g_sceneBuf[idx]) {
        if (!g_ui.isModalOpen()) {
            g_modalBackdropReady = false;
            g_modalDirty = true;
            uint32_t t0 = micros();
            g_scene.draw(g_sceneBuf[idx]);
            uint32_t t1 = micros();
            s_profDrawUs = t1 - t0;
            // Poll touch right after heavy scene draw so quick taps on clock screen are NEVER missed!
            pollTouchOnce(true);
            if (!g_ui.isModalOpen()) {
                uint32_t t2 = micros();
                g_ui.drawSceneClock(g_sceneCanvas[idx], g_tel);
                if (g_tel.currentBrightness <= 1) {
                    applySoftwareUltraDim(g_sceneBuf[idx], g_curSceneW * g_curSceneH, g_tel.currentBrightness);
                }
                uint32_t t3 = micros();
                s_profClkUs = t3 - t2;
                submitSceneAsync(idx);
                s_profPpaUs = micros() - t3;
                g_curSceneBuf = 1 - g_curSceneBuf;
            } else {
                // User just tapped Settings/Sync->Wi-Fi: render crisp modal immediately this very frame!
                g_modalDirty = false;
                g_lastModalRedrawMs = frameStartMs;
                renderAndSubmitHdModal(idx);
            }
        } else {
            // Instant event-driven modal redraw on every touch, plus smart low-overhead periodic refresh!
            // (Keyboard blinks cursor @ 450ms; Wi-Fi/Toast updates @ 350ms; static Settings refreshes @ 1000ms -> zero CPU stall!)
            uint32_t modalRefreshMs = (g_ui.getModalMode() == UI_KEYBOARD) ? 450U
                                    : ((g_timeWifi.isBusy() || g_ui.hasActiveToast()) ? 320U : 1000U);
            if (g_modalDirty || (frameStartMs - g_lastModalRedrawMs >= modalRefreshMs)) {
                g_modalDirty = false;
                g_lastModalRedrawMs = frameStartMs;
                renderAndSubmitHdModal(idx);
            }
        }
    }

    // 6. FPS measurement + periodic performance log
    g_fpsFrameCount++;
    uint32_t fpsElapsed = millis() - g_fpsWindowStartMs;
    if (fpsElapsed >= 1000) {
        g_tel.fps = (float)g_fpsFrameCount * 1000.0f / (float)fpsElapsed;
        g_fpsFrameCount = 0;
        g_fpsWindowStartMs = millis();
        static uint8_t perfLogCnt = 0;
        if ((++perfLogCnt % 5) == 0) {
            Serial.printf("[Perf] %dx%d FPS=%.1f/%d draw=%.1f(sky=%.1f ter=%.1f hs=%.1f tr=%.1f gr=%.1f ent=%.1f pr=%.1f) clk=%.1f(d=%.1f t=%.1f c=%.1f hud=%.1f) ppa=%.1f Ent=%d bri=%u Bat=%d%% Heap=%uKB\n",
                          g_curSceneW, g_curSceneH, g_tel.fps, g_tel.targetFps,
                          s_profDrawUs * 0.001f,
                          g_scene.profSkyUs * 0.001f, g_scene.profTerUs * 0.001f,
                          g_scene.profHouseUs * 0.001f, g_scene.profTreeUs * 0.001f,
                          g_scene.profGrassUs * 0.001f, g_scene.profEntUs * 0.001f,
                          g_scene.profPrecipUs * 0.001f,
                          s_profClkUs * 0.001f,
                          g_ui.profDateUs * 0.001f, g_ui.profTimeUs * 0.001f,
                          g_ui.profCityUs * 0.001f, g_ui.profHudUs * 0.001f,
                          s_profPpaUs * 0.001f, g_scene.getTotalEntityCount(),
                          (unsigned)g_tel.currentBrightness,
                          g_tel.batteryLevel, (unsigned)g_tel.freeHeapKb);
        }
    }

    // 7. Ultra-responsive 125Hz (8ms) touch polling during frame pacing!
    if (g_ui.isModalOpen()) {
        // When modal is open and idle, yield 8ms at a time for instant ~10ms tap-to-screen response!
        g_tel.targetFps = 60;
        vTaskDelay(pdMS_TO_TICKS(8));
        pollTouchOnce(true);
    } else {
        int targetFps = computeTargetFps(isDimmed);
        g_tel.targetFps = targetFps;
        uint32_t targetFrameMs = 1000U / (uint32_t)targetFps;
        while ((millis() - frameStartMs) < targetFrameMs) {
            uint32_t rem = targetFrameMs - (millis() - frameStartMs);
            vTaskDelay(pdMS_TO_TICKS(min((uint32_t)8, rem)));
            if (pollTouchOnce()) {
                break;
            }
        }
        if ((millis() - frameStartMs) >= targetFrameMs) {
            vTaskDelay(pdMS_TO_TICKS(1));
        }
    }
}
