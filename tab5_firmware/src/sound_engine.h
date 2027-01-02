#pragma once
#include <Arduino.h>
#include <atomic>
#include "config.h"

enum SoundEffectId : uint8_t {
    SFX_NONE = 0,
    SFX_DOOR_OPEN,
    SFX_DOOR_CLOSE,
    SFX_UMBRELLA_OPEN,
    SFX_SNOW_FALL,
    SFX_CAT_MEOW,
    SFX_FOX_YIP,
    SFX_TANUKI,
    SFX_BIRD_CHIRP,
    SFX_OWL_HOOT,
    SFX_HIGURASHI,
    SFX_WIND_GUST,
    SFX_THUNDER,
    SFX_FIREWORK_LAUNCH,
    SFX_FIREWORK_BOOM,
    SFX_ROPE_SWISH,
    SFX_TAG_POP,
    SFX_UFO_BEAM,
    SFX_UFO_ZOOM,
    SFX_ALIEN_CHIRP,
    SFX_DOG_BARK,
    SFX_SHEEP_BAA,
    SFX_HORSE_NEIGH,
    SFX_CHICKEN_CLUCK,
    SFX_BEAR_GROWL,
    SFX_SQUIRREL_CHIRP,
    SFX_SNOW_PAT,
    SFX_CICADA_DAY,
    SFX_RADIO_TAISO,
    SFX_SUZUMUSHI,
    SFX_CRICKET,
    SFX_SANTA_BELLS,
    SFX_UMBRELLA_SHAKE,
    SFX_CROW_CAW,
    SFX_SPARROW_CHIRP,
    SFX_UGUISU_CALL,
    SFX_SWAN_CALL,
    SFX_PUDDLE_SPLASH,
    SFX_ANIMAL_STARTLE,
    SFX_PIGEON_COO,
    SFX_DOOR_KNOCK,
    SFX_FROG_CROAK,
    SFX_WIND_CHIME,
    SFX_BOBBER_PLOP,
    SFX_STONE_SKIP,
    SFX_CAR_DOOR,
    SFX_FRISBEE_THROW
};

struct AmbientAudioState {
    float hourFloat = 12.0f;
    float sunriseHour = 6.0f;
    float sunsetHour = 18.0f;
    SeasonType season = SEASON_SUMMER;
    WeatherType weather = WEATHER_CLEAR;
    float windSpeed = 0.25f;        // 0.1 .. 3.8
    float snowLevel = 0.0f;         // 0.0 .. 1.0
    bool umbrellaActive = false;    // Resident outside holding umbrella in wet weather
    float airplaneIntensity = 0.0f; // 0.0 .. 1.0 based on airplane proximity to center
    float airplaneDoppler = 0.0f;   // -1.0 (receding) .. +1.0 (approaching)
    float helicopterIntensity = 0.0f;// 0.0 .. 1.0 based on helicopter proximity ("バタバタバタ…")
    float helicopterDoppler = 0.0f;  // -1.0 (receding) .. +1.0 (approaching)
    float ufoBeamIntensity = 0.0f;  // 0.0 .. 1.0 active UFO yellow tractor beam ("ういーん")
    float ufoBeamPitch = 1.0f;      // 1.0 normal, >1.0 pulling human up!
    float carEngineIntensity = 0.0f;// 0.0 .. 1.0 gentle approaching/departing car engine
    bool hasFurinChime = false;     // Summer porch wind chime swaying
    bool hasFireflies = false;
    bool hasSummerCicada = false;
    bool hasNightCrickets = false;
    bool isNight = false;
};

class SoundEngine {
public:
    bool begin(AppSettings* settings);
    void updateOnMainCore(const AmbientAudioState& state);
    void triggerSfx(SoundEffectId id, float gain = 1.0f);
    bool isHardwareReady() const { return hwReady; }

private:
    static constexpr int SAMPLE_RATE = 16000; // Exact 3:1 divisor of 48kHz ES8388 -> zero aliasing, ultra-light!
    static constexpr int CHUNK_SAMPLES = 512; // 32ms per chunk -> silky gapless DMA streaming!
    static constexpr int NUM_BUFS = 4;        // Quad-buffered (128ms cushion) -> zero crackles!
    static constexpr int SFX_QUEUE_CAP = 16;
    static constexpr int MAX_VOICES = 8;

    struct SfxCmd {
        SoundEffectId id;
        float gain;
    };

    struct SynthVoice {
        bool active = false;
        SoundEffectId id = SFX_NONE;
        float t = 0.0f;
        float duration = 0.0f;
        float gain = 1.0f;
        float phase1 = 0.0f;
        float phase2 = 0.0f;
        float phase3 = 0.0f;
        float lpState = 0.0f;
        float lpState2 = 0.0f;
        float bpState = 0.0f;
        // 3-band 2nd-order State-Variable Formant Resonators (F1, F2, F3 vocal tract!) + breath/jitter LP
        float f1Lp = 0.0f, f1Bp = 0.0f;
        float f2Lp = 0.0f, f2Bp = 0.0f;
        float f3Lp = 0.0f, f3Bp = 0.0f;
        float jitLp = 0.0f;
        // Real recorded 16kHz 4-bit IMA-ADPCM playback state (variable pitch, random slice & distance air-LP!)
        int8_t  sampleId = -1;
        uint32_t samplePos = 0;
        uint32_t sampleLen = 0;
        uint32_t playEndSample = 0;
        uint32_t dataOffset = 0;
        int32_t adpcmPred = 0;
        int8_t  adpcmIdx = 0;
        float sampleRateMul = 1.0f;
        float sampleFrac = 0.0f;
        float prevAdpcm = 0.0f;
        float curAdpcm = 0.0f;
        float fadeInDur = 0.0f;
        float fadeOutDur = 0.0f;
        float distLpAlpha = 1.0f;
        float seed = 0.0f;
        uint8_t variant = 0;
    };

    AppSettings* settings = nullptr;
    bool hwReady = false;
    bool prevEnabled = false;
    uint8_t prevVolume = 0;

    // Thread-safe atomic/snapshot bridge (Core 0 writer -> Core 1 audio task reader)
    std::atomic<bool> enabledAtom{false};
    std::atomic<uint8_t> volumeAtom{60};
    portMUX_TYPE stateMux = portMUX_INITIALIZER_UNLOCKED;
    AmbientAudioState sharedState;

    // Lock-free SPSC ring queue for triggered SFX
    SfxCmd sfxQueue[SFX_QUEUE_CAP];
    std::atomic<uint8_t> sfxHead{0};
    std::atomic<uint8_t> sfxTail{0};

    // Audio streaming buffers (DMA-safe internal RAM, tiny 3KB total!)
    int16_t pcmBuf[NUM_BUFS][CHUNK_SAMPLES];
    int curBufIdx = 0;
    TaskHandle_t taskHandle = nullptr;

    // Continuous DSP filter states (Core 1 only)
    uint32_t rngState = 0x12345678u;
    float pinkB0 = 0, pinkB1 = 0, pinkB2 = 0, pinkB3 = 0, pinkB4 = 0;
    float windLp1 = 0, windBp1 = 0, windLp2 = 0, windBp2 = 0;
    float grassHp = 0, grassBp = 0, grassPrev = 0;
    float rainLp = 0, rainHp = 0, rainPrev = 0;
    float umbDropEnv = 0, umbDropPhase = 0, umbDropFreq = 900.0f;
    float rainDropEnv = 0, rainDropPhase = 0, rainDropFreq = 1600.0f;
    float planeLp1 = 0, planeLp2 = 0, planePhase = 0;
    float ufoPhase1 = 0, ufoPhase2 = 0, ufoLfo = 0;
    float dcX1 = 0, dcY1 = 0;
    float warmLp = 0;
    float sinLut[1024];

    // Lightweight outdoor forest air reverb / early-reflection delay buffer (4096 samples = 256ms, 8KB)
    static constexpr int REV_LEN = 4096;
    int16_t revBuf[REV_LEN];
    int revIdx = 0;
    float revLp = 0.0f;

    inline uint32_t nextRandU32();
    inline float fastSinA(float rad) const;

    // Smoothed continuous gains
    float smWind = 0.0f, smRain = 0.0f, smDrizzle = 0.0f, smStorm = 0.0f;
    float smUmbRain = 0.0f, smInsect = 0.0f, smPlane = 0.0f, smUfoBeam = 0.0f, smMaster = 0.0f;
    float smStream = 0.0f, smCar = 0.0f, smHeli = 0.0f;
    uint32_t brookPos = 0;
    int32_t  brookPred = 0;
    int8_t   brookIdx = 0;
    float    brookFrac = 0.0f, brookPrev = 0.0f, brookCur = 0.0f;
    float streamLp = 0.0f, streamBp = 0.0f, streamLp2 = 0.0f, streamBp2 = 0.0f;
    float streamBubEnv = 0.0f, streamBubPhase = 0.0f, streamBubFreq = 720.0f;
    float carLp = 0.0f, carPhase = 0.0f;
    float heliRotorPhase = 0.0f, heliTurbPhase = 0.0f, heliLp = 0.0f, heliBp = 0.0f;
    float lfoPhase = 0.0f;
    float insectPhase1 = 0.0f, insectPhase2 = 0.0f, insectEnvPhase = 0.0f;
    float autoCallTimerOwl = 4.0f;
    bool  owlEchoPending = false;
    float autoCallTimerHigurashi = 4.0f;
    float autoCallTimerBird = 11.0f;
    float autoCallTimerInsect = 0.8f;
    float autoCallTimerFrog = 2.0f;
    float autoCallTimerChime = 9.0f;
    float planeTurbineLp = 0.0f;
    float planeTurbineBp = 0.0f;

    SynthVoice voices[MAX_VOICES];

    static void audioTaskEntry(void* arg);
    void audioTaskLoop();
    void renderChunk(int16_t* out, int nSamples);
    void spawnVoice(SoundEffectId id, float gain);
    float renderVoiceSample(SynthVoice& v, float dt, float whiteNoise);
    inline float nextWhiteNoise();
    inline float nextPinkNoise(float white);
};
