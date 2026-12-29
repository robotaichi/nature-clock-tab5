#include "sound_engine.h"
#include "sound_samples.h"
#include <M5Unified.h>
#include <math.h>

static constexpr float TWO_PI_F = 6.283185307f;

// Standard 4-bit IMA-ADPCM tables (ultra-fast integer decoding -> 100% authentic real field recordings!)
static const int8_t IMA_INDEX_TABLE[16] = {
    -1, -1, -1, -1, 2, 4, 6, 8, -1, -1, -1, -1, 2, 4, 6, 8
};
static const int16_t IMA_STEP_TABLE[89] = {
    7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31,
    34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143,
    157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658,
    724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024,
    3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899,
    15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767
};

static inline float decodeNextAdpcmSample(uint32_t dataOffset, uint32_t samplePos, int32_t& pred, int8_t& idx) {
    uint8_t byteVal = REAL_ADPCM_DATA[dataOffset + (samplePos >> 1)];
    uint8_t nibble = (samplePos & 1U) ? (byteVal >> 4) : (byteVal & 0x0FU);
    int32_t step = IMA_STEP_TABLE[idx];
    int32_t vpdiff = step >> 3;
    if (nibble & 4) vpdiff += step;
    if (nibble & 2) vpdiff += step >> 1;
    if (nibble & 1) vpdiff += step >> 2;
    if (nibble & 8) pred -= vpdiff;
    else            pred += vpdiff;
    if (pred > 32767) pred = 32767;
    else if (pred < -32768) pred = -32768;
    int32_t ni = (int32_t)idx + IMA_INDEX_TABLE[nibble];
    if (ni < 0) ni = 0;
    else if (ni > 88) ni = 88;
    idx = (int8_t)ni;
    return (float)pred * (1.0f / 32768.0f);
}

static inline RealSampleId mapSfxToRealSample(SoundEffectId id) {
    switch (id) {
        case SFX_OWL_HOOT:      return PCM_OWL;
        case SFX_CAT_MEOW:      return PCM_CAT;
        case SFX_DOG_BARK:      return PCM_DOG;
        case SFX_SHEEP_BAA:     return PCM_SHEEP;
        case SFX_HORSE_NEIGH:   return PCM_HORSE;
        case SFX_CHICKEN_CLUCK: return PCM_ROOSTER;
        case SFX_BEAR_GROWL:    return PCM_BEAR;
        case SFX_BIRD_CHIRP:    return PCM_BIRD;
        case SFX_HIGURASHI:     return PCM_HIGURASHI;
        case SFX_CICADA_DAY:    return PCM_CICADA;
        case SFX_SUZUMUSHI:     return PCM_SUZUMUSHI;
        case SFX_CRICKET:       return PCM_CRICKET;
        case SFX_FROG_CROAK:    return PCM_FROG;
        case SFX_STONE_SKIP:    return PCM_WATER_SKIP;
        case SFX_PUDDLE_SPLASH: return PCM_WATER_SPLASH;
        case SFX_BOBBER_PLOP:   return PCM_WATER_DROP;
        default:                return PCM_NONE;
    }
}

inline uint32_t SoundEngine::nextRandU32() {
    uint32_t x = rngState;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rngState = x;
    return x;
}

inline float SoundEngine::nextWhiteNoise() {
    return ((int32_t)nextRandU32()) * (1.0f / 2147483648.0f);
}

inline float SoundEngine::fastSinA(float rad) const {
    int idx = (int)(rad * (1024.0f / TWO_PI_F)) & 1023;
    return sinLut[idx];
}

inline float SoundEngine::nextPinkNoise(float w) {
    // Paul Kellet's economical 5-pole pink noise filter
    pinkB0 = 0.99765f * pinkB0 + w * 0.0990460f;
    pinkB1 = 0.96300f * pinkB1 + w * 0.2965164f;
    pinkB2 = 0.57000f * pinkB2 + w * 1.0526913f;
    pinkB3 = 0.99900f * pinkB3 + w * 0.0299500f;
    pinkB4 = w * 0.1848f;
    return (pinkB0 + pinkB1 + pinkB2 + pinkB3 + pinkB4) * 0.22f;
}

bool SoundEngine::begin(AppSettings* s) {
    settings = s;
    rngState = esp_random() ^ 0xA5A55A5Au;
    if (rngState == 0) rngState = 0x12345678u;
    for (int i = 0; i < 1024; ++i) {
        sinLut[i] = sinf((float)i * (TWO_PI_F / 1024.0f));
    }
    memset(revBuf, 0, sizeof(revBuf));
    revIdx = 0;
    revLp = 0.0f;

    // Configure M5.Speaker cleanly on Core 0 (ES8388 codec I2C setup happens here!)
    // CRITICAL FIX: Tab5 board default sets magnification=4 which causes 4x digital clipping!
    // Setting magnification=1 gives 100% clean, distortion-free headroom on Tab5's built-in speaker!
    auto spkCfg = M5.Speaker.config();
    spkCfg.sample_rate = 48000;      // ES8388 native 48kHz (our 16kHz PCM is exact 3:1!)
    spkCfg.magnification = 2;        // Clean 2x headroom (half of default 4x -> loud enough & ZERO digital clipping!)
    spkCfg.task_pinned_core = 1;     // Keep I2S audio mixing off Core 0 UI/render loop!
    spkCfg.task_priority = 4;
    spkCfg.dma_buf_len = 512;
    spkCfg.dma_buf_count = 8;
    M5.Speaker.config(spkCfg);

    if (!M5.Speaker.begin()) {
        Serial.println("[Sound] M5.Speaker.begin() failed!");
        hwReady = false;
        return false;
    }

    hwReady = true;
    prevEnabled = settings ? settings->soundEnabled : true;
    prevVolume  = settings ? settings->soundVolume  : 55;
    enabledAtom.store(prevEnabled, std::memory_order_relaxed);
    volumeAtom.store(prevVolume, std::memory_order_relaxed);

    float norm = (float)prevVolume / 100.0f;
    uint8_t hwVol = prevEnabled ? (uint8_t)constrain((int)roundf(powf(norm, 1.05f) * 232.0f), 0, 232) : 0;
    M5.Speaker.setVolume(hwVol);
    M5.Speaker.setChannelVolume(0, 240);

    xTaskCreatePinnedToCore(audioTaskEntry, "nat_audio", 6144, this, 3, &taskHandle, 1);
    Serial.printf("[Sound] Nature Soundscape READY! 16kHz mag=1 enabled=%d vol=%u%% hwVol=%u\n",
                  prevEnabled ? 1 : 0, (unsigned)prevVolume, (unsigned)hwVol);
    return true;
}

void SoundEngine::updateOnMainCore(const AmbientAudioState& state) {
    if (!hwReady || !settings) return;

    // Sync hardware ES8388 volume strictly on Core 0 whenever user toggles/drags volume!
    bool en = settings->soundEnabled;
    uint8_t vol = constrain(settings->soundVolume, (uint8_t)0, (uint8_t)100);
    if (en != prevEnabled || vol != prevVolume) {
        prevEnabled = en;
        prevVolume = vol;
        enabledAtom.store(en, std::memory_order_relaxed);
        volumeAtom.store(vol, std::memory_order_relaxed);
        // Rich clean perceptual volume curve (noticeably fuller at the same % while staying distortion-free!)
        float norm = (float)vol / 100.0f;
        uint8_t hwVol = en ? (uint8_t)constrain((int)roundf(powf(norm, 1.05f) * 232.0f), 0, 232) : 0;
        M5.Speaker.setVolume(hwVol);
    }

    taskENTER_CRITICAL(&stateMux);
    sharedState = state;
    taskEXIT_CRITICAL(&stateMux);
}

void SoundEngine::triggerSfx(SoundEffectId id, float gain) {
    if (!hwReady || id == SFX_NONE) return;
    if (!enabledAtom.load(std::memory_order_relaxed) || volumeAtom.load(std::memory_order_relaxed) == 0) return;
    uint8_t head = sfxHead.load(std::memory_order_relaxed);
    uint8_t next = (uint8_t)((head + 1) % SFX_QUEUE_CAP);
    if (next == sfxTail.load(std::memory_order_acquire)) return; // queue full
    sfxQueue[head] = { id, constrain(gain, 0.1f, 1.5f) };
    sfxHead.store(next, std::memory_order_release);
}

void SoundEngine::audioTaskEntry(void* arg) {
    static_cast<SoundEngine*>(arg)->audioTaskLoop();
}

void SoundEngine::spawnVoice(SoundEffectId id, float gain) {
    // Pick a free voice slot, or steal the oldest/quietest slot
    int slot = -1;
    float maxProgress = -1.0f;
    for (int i = 0; i < MAX_VOICES; ++i) {
        if (!voices[i].active) { slot = i; break; }
        float prog = (voices[i].duration > 0.01f) ? (voices[i].t / voices[i].duration) : 1.0f;
        if (prog > maxProgress) { maxProgress = prog; slot = i; }
    }
    if (slot < 0) return;

    SynthVoice& v = voices[slot];
    v = SynthVoice{};
    v.active = true;
    v.id = id;
    v.gain = gain;
    v.seed = (float)(esp_random() & 0xFFFF) / 65535.0f;
    v.variant = (uint8_t)(esp_random() % 3);

    // Map authentic wildlife/nature calls directly to embedded 16kHz real field recordings
    // with organic per-trigger pitch, random phrase slice & 3D forest distance air-absorption (ZERO robotic repeats!)
    RealSampleId realId = mapSfxToRealSample(id);
    if (realId >= 0 && realId < PCM_COUNT) {
        v.sampleId   = (int8_t)realId;
        v.dataOffset = REAL_CLIPS[realId].offset;
        v.sampleLen  = REAL_CLIPS[realId].sampleCount;
        v.samplePos  = 0;
        v.adpcmPred  = 0;
        v.adpcmIdx   = 0;

        uint32_t r2 = esp_random();
        float uPitch = (float)(r2 & 0xFF) / 255.0f;
        float uStart = (float)((r2 >> 8) & 0xFF) / 255.0f;
        float uLen   = (float)((r2 >> 16) & 0xFF) / 255.0f;

        uint32_t skipSamples = 0;
        uint32_t playSamples = v.sampleLen;

        if (realId == PCM_OWL) {
            // Different individual forest owls across distant/near trees!
            v.sampleRateMul = 0.88f + uPitch * 0.25f;
            v.fadeInDur  = 0.04f;
            v.fadeOutDur = 0.14f;
        } else if (realId == PCM_FROG) {
            // Random slice & individual pitch from the Japanese rice-paddy chorus -> never repeats identically!
            v.sampleRateMul = 0.90f + uPitch * 0.21f;
            skipSamples = (uint32_t)(uStart * (float)v.sampleLen * 0.44f);
            uint32_t minPlay = 27200U; // ~1.7s
            uint32_t avail = (v.sampleLen > skipSamples) ? (v.sampleLen - skipSamples) : v.sampleLen;
            playSamples = minPlay + (uint32_t)(uLen * (float)(avail > minPlay ? (avail - minPlay) : 0U));
            if (playSamples > avail) playSamples = avail;
            v.fadeInDur  = 0.42f;
            v.fadeOutDur = 0.56f;
        } else if (realId == PCM_SUZUMUSHI || realId == PCM_CRICKET) {
            // Organic insect phrase variations (different start point, duration & subtle cricket pitch!)
            v.sampleRateMul = 0.91f + uPitch * 0.19f;
            skipSamples = (uint32_t)(uStart * (float)v.sampleLen * 0.46f);
            uint32_t minPlay = 22400U; // ~1.4s
            uint32_t avail = (v.sampleLen > skipSamples) ? (v.sampleLen - skipSamples) : v.sampleLen;
            playSamples = minPlay + (uint32_t)(uLen * (float)(avail > minPlay ? (avail - minPlay) : 0U));
            if (playSamples > avail) playSamples = avail;
            v.fadeInDur  = 0.34f;
            v.fadeOutDur = 0.48f;
        } else if (realId == PCM_HIGURASHI || realId == PCM_CICADA) {
            v.sampleRateMul = 0.93f + uPitch * 0.15f;
            v.fadeInDur  = 0.18f;
            v.fadeOutDur = 0.30f;
        } else if (realId == PCM_WATER_SKIP) {
            // Real recorded water-surface stone skip ("ピチャッ！") with organic bounce pitch variation!
            v.sampleRateMul = 0.95f + uPitch * 0.24f;
            v.fadeInDur  = 0.004f;
            v.fadeOutDur = 0.025f;
        } else if (realId == PCM_WATER_SPLASH) {
            // Real recorded open-air water plunge / splash ("バシャ・ポチャンッ！")
            v.sampleRateMul = 0.92f + uPitch * 0.16f;
            v.fadeInDur  = 0.006f;
            v.fadeOutDur = 0.060f;
        } else if (realId == PCM_WATER_DROP) {
            // Real recorded crystal-clear water drop / bobber plop ("ポチャンッ！")
            v.sampleRateMul = 0.90f + uPitch * 0.22f;
            v.fadeInDur  = 0.003f;
            v.fadeOutDur = 0.035f;
        } else {
            v.sampleRateMul = 0.94f + uPitch * 0.12f;
            v.fadeInDur  = 0.01f;
            v.fadeOutDur = 0.04f;
        }

        // Fast silent ADPCM seek to skipSamples (keeps predictor exact, <15us on 360MHz ESP32-P4!)
        for (uint32_t k = 0; k < skipSamples; ++k) {
            (void)decodeNextAdpcmSample(v.dataOffset, v.samplePos++, v.adpcmPred, v.adpcmIdx);
        }
        v.playEndSample = min(v.sampleLen, v.samplePos + playSamples);
        v.prevAdpcm = (v.samplePos < v.playEndSample)
                          ? decodeNextAdpcmSample(v.dataOffset, v.samplePos++, v.adpcmPred, v.adpcmIdx)
                          : 0.0f;
        v.curAdpcm  = (v.samplePos < v.playEndSample)
                          ? decodeNextAdpcmSample(v.dataOffset, v.samplePos++, v.adpcmPred, v.adpcmIdx)
                          : v.prevAdpcm;
        v.sampleFrac = 0.0f;
        v.duration   = (float)playSamples / ((float)SAMPLE_RATE * v.sampleRateMul);
        // Natural outdoor air-absorption LP for softer/farther sounds (creates genuine 3D forest depth!)
        v.distLpAlpha = constrain(0.30f + v.gain * 0.88f, 0.30f, 1.0f);
        return;
    }

    switch (id) {
        case SFX_DOOR_OPEN:     v.duration = 0.58f; break;
        case SFX_DOOR_CLOSE:    v.duration = 0.24f; break;
        case SFX_UMBRELLA_OPEN: v.duration = 0.36f; break;
        case SFX_SNOW_FALL:     v.duration = 0.42f; break;
        case SFX_CAT_MEOW:      v.duration = 0.88f; break;
        case SFX_FOX_YIP:       v.duration = 0.92f; break;
        case SFX_TANUKI:        v.duration = 0.96f; break;
        case SFX_BIRD_CHIRP:    v.duration = 1.25f; break;
        case SFX_OWL_HOOT:      v.duration = 0.78f; break;
        case SFX_HIGURASHI:     v.duration = 3.60f; break;
        case SFX_WIND_GUST:     v.duration = 2.60f; break;
        case SFX_THUNDER:         v.duration = 3.40f; break;
        case SFX_FIREWORK_LAUNCH: v.duration = 0.85f; break;
        case SFX_FIREWORK_BOOM:   v.duration = 1.85f; break;
        case SFX_ROPE_SWISH:    v.duration = 0.26f; break;
        case SFX_TAG_POP:       v.duration = 0.28f; break;
        case SFX_UFO_BEAM:      v.duration = 1.80f; break;
        case SFX_UFO_ZOOM:      v.duration = 1.15f; break;
        case SFX_ALIEN_CHIRP:   v.duration = 0.55f; break;
        case SFX_DOG_BARK:      v.duration = 0.64f; break;
        case SFX_SHEEP_BAA:     v.duration = 1.08f; break;
        case SFX_HORSE_NEIGH:   v.duration = 1.38f; break;
        case SFX_CHICKEN_CLUCK: v.duration = 1.32f; break;
        case SFX_BEAR_GROWL:    v.duration = 1.28f; break;
        case SFX_SQUIRREL_CHIRP:v.duration = 0.56f; break;
        case SFX_SNOW_PAT:      v.duration = 0.24f; break;
        case SFX_CICADA_DAY:    v.duration = 3.10f; break;
        case SFX_RADIO_TAISO:   v.duration = 3.85f; break;
        case SFX_SANTA_BELLS:   v.duration = 1.65f; break;
        case SFX_UMBRELLA_SHAKE:v.duration = 0.28f; break;
        case SFX_CROW_CAW:      v.duration = 1.48f; break;
        case SFX_SPARROW_CHIRP: v.duration = 0.92f; break;
        case SFX_UGUISU_CALL:   v.duration = 1.38f; break;
        case SFX_SWAN_CALL:     v.duration = 1.25f; break;
        case SFX_PUDDLE_SPLASH: v.duration = 0.44f; break;
        case SFX_ANIMAL_STARTLE:v.duration = 0.36f; break;
        case SFX_PIGEON_COO:    v.duration = 1.45f; break;
        case SFX_DOOR_KNOCK:    v.duration = 0.22f; break;
        case SFX_FROG_CROAK:    v.duration = 1.32f; break;
        case SFX_WIND_CHIME:    v.duration = 1.85f; break;
        case SFX_BOBBER_PLOP:   v.duration = 0.34f; break;
        case SFX_CAR_DOOR:      v.duration = 0.24f; break;
        case SFX_FRISBEE_THROW: v.duration = 0.18f; break;
        default:                v.active = false; break;
    }
}

// =========================================================================
// PHYSICAL VOCAL-TRACT DSP HELPERS (Real Mammalian & Avian Bioacoustics!)
// =========================================================================
// Differentiated Rosenberg glottal pulse (rich natural harmonic roll-off, zero harsh synth buzz!)
static inline float glottalWave(float phaseRad, float openRatio = 0.56f) {
    float p = fmodf(phaseRad * (1.0f / TWO_PI_F), 1.0f);
    if (p < 0.0f) p += 1.0f;
    float tp = openRatio * 0.68f;
    if (p < tp) {
        float u = p / tp;
        return 0.72f * sinf(u * 3.1415926f);
    } else if (p < openRatio) {
        float u = (p - tp) / (openRatio - tp);
        // Sharp glottal closure impulse -> drives vocal-tract formant resonators naturally!
        return -1.35f * sinf(u * 3.1415926f);
    }
    return 0.0f;
}

// Numerically rock-solid 2nd-order State-Variable Bandpass Formant Resonator (16kHz)
static inline float svfFormant(float in, float freqHz, float q, float& lp, float& bp) {
    float f = constrain(TWO_PI_F * freqHz * (1.0f / 16000.0f), 0.018f, 1.12f);
    float damp = constrain(1.0f / fmaxf(0.8f, q), 0.11f, 0.92f);
    float hp = in - lp - damp * bp;
    bp += f * hp;
    lp += f * bp;
    // Soft safety clamp against extreme transients
    if (bp > 4.0f) bp = 4.0f; else if (bp < -4.0f) bp = -4.0f;
    if (lp > 4.0f) lp = 4.0f; else if (lp < -4.0f) lp = -4.0f;
    return bp;
}

float SoundEngine::renderVoiceSample(SynthVoice& v, float dt, float wNoise) {
    // Authentic 16kHz real field recordings with smooth linear pitch resampling, organic slice fades & 3D distance LP!
    if (v.sampleId >= 0) {
        if (v.t >= v.duration || (v.samplePos >= v.playEndSample && v.sampleFrac >= 1.0f)) {
            v.active = false;
            return 0.0f;
        }
        float s = v.prevAdpcm + (v.curAdpcm - v.prevAdpcm) * v.sampleFrac;
        v.sampleFrac += v.sampleRateMul;
        while (v.sampleFrac >= 1.0f) {
            v.sampleFrac -= 1.0f;
            v.prevAdpcm = v.curAdpcm;
            if (v.samplePos < v.playEndSample) {
                v.curAdpcm = decodeNextAdpcmSample(v.dataOffset, v.samplePos++, v.adpcmPred, v.adpcmIdx);
            } else {
                v.curAdpcm = 0.0f;
                v.active = false;
                break;
            }
        }
        // Smooth raised-cosine fade-in & fade-out so random phrase slices bloom & dissolve seamlessly!
        float env = 1.0f;
        if (v.fadeInDur > 0.005f && v.t < v.fadeInDur) {
            float u = v.t / v.fadeInDur;
            env *= u * u * (3.0f - 2.0f * u);
        }
        float rem = v.duration - v.t;
        if (v.fadeOutDur > 0.005f && rem < v.fadeOutDur) {
            float u = constrain(rem / v.fadeOutDur, 0.0f, 1.0f);
            env *= u * u * (3.0f - 2.0f * u);
        }
        // Natural distance air absorption (farther creatures sound softly muffled by night trees!)
        if (v.distLpAlpha < 0.99f) {
            v.lpState += v.distLpAlpha * (s - v.lpState);
            s = v.lpState;
        }
        v.t += dt;
        if (v.t >= v.duration) v.active = false;
        return s * env * v.gain * 0.52f;
    }

    float t = v.t;
    float p = (v.duration > 0.001f) ? (t / v.duration) : 1.0f;
    float out = 0.0f;
    // Smooth organic vocal-fold micro-jitter (~60Hz filtered random)
    v.jitLp += 0.025f * (wNoise - v.jitLp);

    switch (v.id) {
        case SFX_DOOR_OPEN: {
            // 0.00-0.06s: warm metallic latch click ("ガチャ")
            if (t < 0.06f) {
                float e = expf(-t * 90.0f);
                v.phase1 += TWO_PI_F * 1450.0f * dt;
                v.phase2 += TWO_PI_F * 290.0f * dt;
                out += (sinf(v.phase1) * 0.32f + sinf(v.phase2) * 0.45f + wNoise * 0.35f) * e * 0.55f;
            }
            // 0.08-0.55s: gentle cozy wooden hinge creak ("ギィー")
            if (t >= 0.08f) {
                float ct = (t - 0.08f) / 0.48f;
                float env = sinf(constrain(ct, 0.0f, 1.0f) * 3.14159f);
                float freq = 230.0f + 125.0f * sinf(ct * 4.5f) + ct * 70.0f;
                v.phase1 += TWO_PI_F * freq * dt;
                // Saw-like woody timbre filtered softly
                float raw = sinf(v.phase1) * 0.55f + sinf(v.phase1 * 2.0f) * 0.28f + sinf(v.phase1 * 3.0f) * 0.14f;
                float pulse = 0.65f + 0.35f * sinf(ct * 42.0f);
                out += raw * env * pulse * 0.24f;
            }
            break;
        }
        case SFX_DOOR_CLOSE: {
            // Cozy soft wooden thud ("パタン")
            float env = expf(-t * 28.0f);
            float f = 145.0f * expf(-t * 14.0f) + 52.0f;
            v.phase1 += TWO_PI_F * f * dt;
            v.lpState += 0.18f * (wNoise - v.lpState);
            out = (sinf(v.phase1) * 0.65f + v.lpState * 0.55f) * env * 0.52f;
            break;
        }
        case SFX_UMBRELLA_OPEN: {
            // Springy fabric whoosh + latch snap ("バサッ・カチッ")
            float whooshEnv = sinf(constrain(t / 0.22f, 0.0f, 1.0f) * 3.14159f);
            float cutoff = 0.08f + 0.35f * whooshEnv;
            v.lpState += cutoff * (wNoise - v.lpState);
            float fabric = (wNoise - v.lpState) * 0.45f + v.lpState * 0.55f;
            out += fabric * whooshEnv * 0.48f;
            if (t > 0.15f && t < 0.24f) {
                float st = t - 0.15f;
                float se = expf(-st * 110.0f);
                v.phase1 += TWO_PI_F * 1950.0f * dt;
                out += (sinf(v.phase1) * 0.45f + wNoise * 0.3f) * se * 0.42f;
            }
            break;
        }
        case SFX_SNOW_FALL: {
            // Soft muffled pillowy snow clump thump ("ボフッ・ドサッ")
            float env = (t < 0.03f) ? (t / 0.03f) : expf(-(t - 0.03f) * 11.5f);
            v.lpState  += 0.065f * (wNoise - v.lpState);
            v.lpState2 += 0.045f * (v.lpState - v.lpState2);
            v.phase1   += TWO_PI_F * (78.0f - t * 35.0f) * dt;
            out = (v.lpState2 * 1.45f + sinf(v.phase1) * 0.26f) * env * 0.58f;
            break;
        }
        case SFX_CAT_MEOW: {
            // Authentic feline 3-formant vocal tract ("ミャーオゥ…" / "ニャーオ"):
            // Glottal pulse + soft breath aspiration swept through real feline mouth formants (F1/F2/F3)!
            float env = (p < 0.10f) ? (p / 0.10f) : ((p > 0.72f) ? (1.0f - p) / 0.28f : 1.0f);
            env = constrain(env, 0.0f, 1.0f);
            env = env * (1.0f - 0.12f * p);
            float pitchMul = 0.88f + v.seed * 0.28f;
            // Realistic cat intonation: rise into "aa", gentle vocal vibrato, tender fall into "oo"
            float f0 = (470.0f + 295.0f * sinf(powf(p, 0.72f) * 3.14159f) - 115.0f * p * p
                      + sinf(t * TWO_PI_F * 6.2f) * 11.0f * p) * pitchMul;
            f0 *= (1.0f + v.jitLp * 0.035f);
            v.phase1 += TWO_PI_F * f0 * dt;

            // Breath noise strongest at onset ("m/n") & breathy tail
            float breathAmt = 0.10f + 0.16f * (1.0f - sinf(p * 3.14159f));
            float exc = glottalWave(v.phase1, 0.54f) + wNoise * breathAmt;

            // Mouth articulation: closed nasal "m/n" -> wide open "a" -> rounded "o/u"
            float openA = sinf(constrain((p - 0.05f) / 0.75f, 0.0f, 1.0f) * 3.14159f);
            float f1 = (430.0f + 560.0f * openA) * (0.95f + v.seed * 0.10f);
            float f2 = (2280.0f - 540.0f * openA - 780.0f * p * p) * (0.95f + v.seed * 0.10f);
            float f3 = 3150.0f - 450.0f * p;

            float s1 = svfFormant(exc, f1, 5.2f, v.f1Lp, v.f1Bp);
            float s2 = svfFormant(exc, f2, 7.0f, v.f2Lp, v.f2Bp);
            float s3 = svfFormant(exc, f3, 8.5f, v.f3Lp, v.f3Bp);
            out = (s1 * 0.60f + s2 * 0.42f + s3 * 0.18f) * env * 0.30f;
            break;
        }
        case SFX_FOX_YIP: {
            // Authentic Japanese Red Fox contact bark ("キャンッ！ケンッ！コンッ！" — Vulpes vulpes schrencki / japonica)
            // Hoarse, dry, raspy canine staccato bark with crisp consonant attack, subharmonic vocal-fry & rapid pitch drop!
            static const float FX_T[3] = { 0.00f, 0.28f, 0.57f };
            int nBarks = (v.variant == 0) ? 2 : 3;
            for (int k = 0; k < nBarks; ++k) {
                float segT = t - FX_T[k];
                float barkLen = (k == nBarks - 1) ? 0.21f : 0.175f;
                if (segT >= 0.0f && segT < barkLen) {
                    float sp = segT / barkLen;
                    // Sharp canine explosive onset -> dry rapid decay
                    float env = (sp < 0.09f) ? (sp / 0.09f) : expf(-(sp - 0.09f) * 3.8f);
                    float pitchMul = (0.93f + v.seed * 0.15f) * (k == 0 ? 1.04f : (k == 1 ? 1.00f : 0.91f));
                    // Authentic fox bark contour: tight quick rise (430->520Hz) then steep hoarse drop down to ~245Hz!
                    float f0 = (sp < 0.18f)
                        ? (430.0f + (sp / 0.18f) * 95.0f)
                        : (525.0f - ((sp - 0.18f) / 0.82f) * 280.0f);
                    f0 *= pitchMul * (1.0f + v.jitLp * 0.11f);
                    v.phase1 += TWO_PI_F * f0 * dt;
                    v.phase2 += TWO_PI_F * (f0 * 0.50f) * dt; // Hoarse canine subharmonic vocal-fry roughness!
                    float glot = glottalWave(v.phase1, 0.36f) + fastSinA(v.phase2) * 0.34f;
                    // Crisp unvoiced "K-/G-" burst at onset + dry breathy rasp throughout
                    float attackBurst = expf(-sp * 16.0f) * 0.85f;
                    float rasp = tanhf(glot * 1.95f) + wNoise * (0.28f + attackBurst);
                    // Natural low-Q canine snout formants (earthy & raspy — ZERO metallic flute ring!)
                    float s1 = svfFormant(rasp, 780.0f - 220.0f * sp, 2.5f, v.f1Lp, v.f1Bp);
                    float s2 = svfFormant(rasp, 1680.0f - 480.0f * sp, 3.1f, v.f2Lp, v.f2Bp);
                    float s3 = svfFormant(rasp, 2750.0f - 420.0f * sp, 3.6f, v.f3Lp, v.f3Bp);
                    out = (s1 * 0.58f + s2 * 0.36f + s3 * 0.14f) * env * 0.52f;
                }
            }
            break;
        }
        case SFX_TANUKI: {
            // Authentic Japanese Tanuki / Raccoon Dog (ホンドタヌキ) vocalization ("クッ…クゥーン…" / soft husky tremulous whimper-mew)
            // Real tanuki do NOT bark or squeak sharply — they make warm, low-mid, breathy, gently warbling nasal whimpers!
            float pitchMul = 0.93f + v.seed * 0.14f;
            if (t < 0.16f) {
                // Soft breathy preparatory throat murmur ("クッ…")
                float sp = t / 0.16f;
                float env = sinf(sp * 3.14159f);
                float f0 = (220.0f + 55.0f * sinf(sp * 3.14159f)) * pitchMul;
                v.phase1 += TWO_PI_F * f0 * dt;
                float exc = glottalWave(v.phase1, 0.52f) * 0.72f + wNoise * 0.30f;
                float s1 = svfFormant(exc, 520.0f + 70.0f * sp, 2.3f, v.f1Lp, v.f1Bp);
                float s2 = svfFormant(exc, 1180.0f, 2.8f, v.f2Lp, v.f2Bp);
                out = (s1 * 0.72f + s2 * 0.24f) * env * 0.44f;
            } else if (t >= 0.22f && t < 0.90f) {
                // Signature plaintive husky tanuki nasal whine ("クゥーン…") with gentle 23Hz throat tremor!
                float sp = (t - 0.22f) / 0.68f;
                float env = (sp < 0.16f) ? (sp / 0.16f) : powf(fmaxf(0.0f, 1.0f - (sp - 0.16f) / 0.84f), 1.35f);
                float tremor = 1.0f + 0.045f * fastSinA(t * TWO_PI_F * 23.0f);
                float f0 = (245.0f + 98.0f * sinf(powf(sp, 0.75f) * 3.14159f) - 40.0f * sp) * pitchMul * tremor;
                f0 *= (1.0f + v.jitLp * 0.06f);
                v.phase1 += TWO_PI_F * f0 * dt;
                v.phase2 += TWO_PI_F * (f0 * 0.50f) * dt;
                // Slightly husky/breathy voice + gentle amplitude warble
                float ampWarble = 0.86f + 0.14f * fastSinA(t * TWO_PI_F * 21.0f);
                float exc = glottalWave(v.phase1, 0.54f) + fastSinA(v.phase2) * 0.22f + wNoise * 0.24f;
                float s1 = svfFormant(exc, 560.0f + 110.0f * sinf(sp * 3.14159f), 2.4f, v.f1Lp, v.f1Bp);
                float s2 = svfFormant(exc, 1320.0f - 240.0f * sp, 2.9f, v.f2Lp, v.f2Bp);
                out = (s1 * 0.70f + s2 * 0.30f) * env * ampWarble * 0.64f;
            }
            break;
        }
        case SFX_BIRD_CHIRP: {
            // Authentic Japanese wild birdsong via avian syrinx + subtle breath air (Uguisu / Tit / Sparrow!)
            float pitchMul = 0.94f + v.seed * 0.14f;
            if (v.variant == 0) {
                // Iconic Japanese Bush Warbler — ウグイス ("ホー…… ホ・ケ・キョ！")
                float env = 0.0f, f0 = 1800.0f;
                if (t < 0.56f) {
                    // Long pure wistful "ホー…" slowly rising
                    float u = t / 0.56f;
                    env = (u < 0.15f) ? (u / 0.15f) : ((u > 0.85f) ? (1.0f - u) / 0.15f : 1.0f);
                    f0 = (1680.0f + 260.0f * u * u + sinf(t * 34.0f) * 18.0f) * pitchMul;
                } else if (t >= 0.66f && t < 0.78f) {
                    float u = (t - 0.66f) / 0.12f; // "ホ"
                    env = sinf(u * 3.14159f);
                    f0 = (2350.0f + 650.0f * u) * pitchMul;
                } else if (t >= 0.80f && t < 0.92f) {
                    float u = (t - 0.80f) / 0.12f; // "ケ"
                    env = sinf(u * 3.14159f);
                    f0 = (3450.0f - 850.0f * u) * pitchMul;
                } else if (t >= 0.94f && t < 1.18f) {
                    float u = (t - 0.94f) / 0.24f; // "キョ！" crisp liquid trill
                    env = sinf(u * 3.14159f) * (0.75f + 0.25f * sinf(u * 32.0f));
                    f0 = (2650.0f + 1350.0f * sinf(u * 3.14159f) + sinf(u * 45.0f) * 180.0f) * pitchMul;
                }
                if (env > 0.001f) {
                    v.phase1 += TWO_PI_F * f0 * dt;
                    float air = svfFormant(wNoise, f0, 6.0f, v.f1Lp, v.f1Bp) * 0.16f;
                    out = (fastSinA(v.phase1) * 0.82f + fastSinA(v.phase1 * 2.0f) * 0.14f + air) * env * 0.20f;
                }
            } else if (v.variant == 1) {
                // Japanese Great Tit — シジュウカラ ("ツピー・ツピー・ツピー！")
                int rep = (int)(t / 0.36f);
                float rt = fmodf(t, 0.36f);
                if (rep < 3) {
                    float env = 0.0f, f0 = 3200.0f;
                    if (rt < 0.085f) {
                        float u = rt / 0.085f;
                        env = sinf(u * 3.14159f);
                        f0 = (3950.0f - 450.0f * u) * pitchMul;
                    } else if (rt >= 0.11f && rt < 0.24f) {
                        float u = (rt - 0.11f) / 0.13f;
                        env = sinf(u * 3.14159f);
                        f0 = (2650.0f + 350.0f * sinf(u * 3.14159f)) * pitchMul;
                    }
                    if (env > 0.001f) {
                        v.phase1 += TWO_PI_F * f0 * dt;
                        float air = svfFormant(wNoise, f0, 5.0f, v.f1Lp, v.f1Bp) * 0.18f;
                        out = (fastSinA(v.phase1) * 0.80f + fastSinA(v.phase1 * 2.0f) * 0.18f + air) * env * 0.19f;
                    }
                }
            } else {
                // Friendly Japanese Tree Sparrow — スズメ ("チュン・チュン・チュチュン！")
                static const float ST[4] = { 0.02f, 0.28f, 0.56f, 0.72f };
                for (int k = 0; k < 4; ++k) {
                    float st = t - ST[k];
                    if (st >= 0.0f && st < 0.11f) {
                        float u = st / 0.11f;
                        float env = sinf(u * 3.14159f) * expf(-u * 1.3f);
                        float f0 = (4450.0f - 1850.0f * powf(u, 0.65f) + sinf(u * 65.0f) * 240.0f) * pitchMul;
                        v.phase1 += TWO_PI_F * f0 * dt;
                        float chirp = fastSinA(v.phase1) * 0.62f + fastSinA(v.phase1 * 1.52f) * 0.20f;
                        float rasp = svfFormant(wNoise, 3600.0f, 3.2f, v.f1Lp, v.f1Bp) * 0.42f;
                        out = (chirp + rasp) * env * 0.21f;
                    }
                }
            }
            break;
        }
        case SFX_OWL_HOOT: {
            // Short, bright, cute storybook owl ("ホッ・ホゥ♪") — warm high ocarina 2-note, ZERO eerie echo/groan!
            float pitchMul = 0.97f + v.seed * 0.06f;
            float env = 0.0f;
            float f0 = 640.0f;
            if (t < 0.16f) {
                // Cute crisp soft "ホッ"
                float sp = t / 0.16f;
                env = sinf(sp * 3.14159f) * 0.80f;
                f0 = (660.0f + 18.0f * sp) * pitchMul;
            } else if (t > 0.24f && t < 0.68f) {
                // Warm gentle resolving "ホゥ♪" (pleasant major-2nd interval, bright & friendly!)
                float sp = (t - 0.24f) / 0.44f;
                env = sinf(sp * 3.14159f);
                f0 = (588.0f - 8.0f * sp) * pitchMul;
            }
            if (env > 0.001f) {
                v.phase1 += TWO_PI_F * f0 * dt;
                float core = fastSinA(v.phase1) * 0.90f + fastSinA(v.phase1 * 2.0f) * 0.10f;
                out = core * env * 0.16f;
            }
            break;
        }
        case SFX_HIGURASHI: {
            // Nostalgic, soothing Japanese summer-twilight Higurashi ("カナカナカナカナ…")!
            // Pure crystalline bell-like high-register alternating notes — ZERO harsh FM wobble, serene fade-out!
            float macroEnv = (p < 0.14f) ? (p / 0.14f) : ((p > 0.62f) ? (1.0f - p) / 0.38f : 1.0f);
            macroEnv = constrain(macroEnv, 0.0f, 1.0f);
            macroEnv *= macroEnv; // ultra-gentle breathy fade-in & wistful sunset fade-out!
            float pulseRate = 4.5f - 0.55f * p; // calm, natural dusk rhythm
            v.phase3 += TWO_PI_F * pulseRate * dt;
            float cyc = fmodf(v.phase3 / TWO_PI_F, 1.0f);
            float syll = 0.0f;
            float noteHz = 3480.0f;
            if (cyc < 0.46f) {
                // Soft bell-chime "カ" (clean attack + smooth exponential ring)
                float u = cyc / 0.46f;
                syll = sinf(fminf(1.0f, u * 4.0f) * 1.5708f) * expf(-u * 2.6f);
                noteHz = 3580.0f;
            } else if (cyc >= 0.50f && cyc < 0.94f) {
                // Gentle mellow "ナ" (slightly softer & warm major-second lower)
                float u = (cyc - 0.50f) / 0.44f;
                syll = sinf(fminf(1.0f, u * 4.0f) * 1.5708f) * expf(-u * 2.8f) * 0.82f;
                noteHz = 3180.0f;
            }
            float baseF = (noteHz - 140.0f * p) * (0.97f + v.seed * 0.06f);
            v.phase1 += TWO_PI_F * baseF * dt;
            // Pure serene crystalline sine + faint airy octave shimmer (zero eerie dissonance!)
            float tone = fastSinA(v.phase1) * 0.88f + fastSinA(v.phase1 * 2.0f) * 0.10f;
            out = tone * syll * macroEnv * 0.13f;
            break;
        }
        case SFX_WIND_GUST: {
            // Dramatic sweeping wind gust whoosh ("ビューッ…")
            float env = sinf(constrain(p, 0.0f, 1.0f) * 3.14159f);
            env = env * env;
            float centerF = 240.0f + 560.0f * env;
            float fc = constrain(TWO_PI_F * centerF / (float)SAMPLE_RATE, 0.01f, 0.45f);
            v.lpState += fc * (wNoise - v.lpState);
            v.bpState += (fc * 0.5f) * (v.lpState - v.bpState);
            float bp = v.lpState - v.bpState;
            out = bp * env * 0.95f;
            break;
        }
        case SFX_THUNDER: {
            // Deep atmospheric rolling thunder ("ゴロゴロ…")
            float env = (t < 0.12f) ? (t / 0.12f) : expf(-(t - 0.12f) * 1.15f);
            float rumbleMod = 0.65f + 0.35f * sinf(t * 7.5f + v.seed * 6.0f) * cosf(t * 3.2f);
            v.lpState  += 0.032f * (wNoise - v.lpState);
            v.lpState2 += 0.020f * (v.lpState - v.lpState2);
            out = v.lpState2 * env * rumbleMod * 1.95f;
            break;
        }
        case SFX_FIREWORK_LAUNCH: {
            // Soft distant mortar thump ("ポンッ") + rising airy firework whistle ("ヒュルルルル…")!
            if (t < 0.12f) {
                float me = expf(-t * 28.0f);
                v.phase2 += TWO_PI_F * (95.0f - t * 280.0f) * dt;
                out += sinf(v.phase2) * me * 0.42f;
            }
            if (t > 0.04f) {
                float wt = (t - 0.04f) / 0.80f;
                float env = sinf(constrain(wt, 0.0f, 1.0f) * 3.14159f) * (1.0f - 0.35f * wt);
                float pitchMul = 0.90f + v.seed * 0.24f;
                float f0 = (780.0f + 1550.0f * wt + sinf(t * 44.0f) * 35.0f) * pitchMul;
                v.phase1 += TWO_PI_F * f0 * dt;
                v.lpState += 0.14f * (wNoise - v.lpState);
                out += (sinf(v.phase1) * 0.65f + (wNoise - v.lpState) * 0.25f) * env * 0.20f;
            }
            break;
        }
        case SFX_FIREWORK_BOOM: {
            // Authentic distant festival firework burst ("ドーンッ！…パチパチパチ")!
            float attack = (t < 0.018f) ? (t / 0.018f) : 1.0f;
            float boomEnv = attack * expf(-t * 2.4f);
            v.lpState  += 0.048f * (wNoise - v.lpState);
            v.lpState2 += 0.028f * (v.lpState - v.lpState2);
            v.phase2   += TWO_PI_F * (68.0f * expf(-t * 3.8f) + 34.0f) * dt;
            float boom = (v.lpState2 * 1.65f + sinf(v.phase2) * 0.48f) * boomEnv * 0.82f;
            // Sparkling distant golden crackle/shimmer tail!
            float crackle = 0.0f;
            if (t > 0.16f && t < 1.55f) {
                float crEnv = expf(-(t - 0.16f) * 2.2f);
                if (fabsf(wNoise) > 0.89f) crackle = wNoise * crEnv * 0.28f;
            }
            out = boom + crackle;
            break;
        }
        case SFX_ROPE_SWISH: {
            // Subtle rhythmic jump-rope whoosh + soft meadow footstep tap ("シュッ・トン")
            float swEnv = sinf(constrain(t / 0.15f, 0.0f, 1.0f) * 3.14159f);
            v.lpState += 0.25f * (wNoise - v.lpState);
            out += (wNoise - v.lpState) * swEnv * 0.16f;
            if (t > 0.14f) {
                float lt = t - 0.14f;
                float le = expf(-lt * 45.0f);
                v.phase1 += TWO_PI_F * 130.0f * dt;
                out += sinf(v.phase1) * le * 0.22f;
            }
            break;
        }
        case SFX_TAG_POP: {
            // Warm, gentle acoustic wooden-marimba double tap (replaces harsh 8-bit gameboy beep!)
            float s = 0.0f;
            if (t < 0.14f) {
                float atk = fminf(1.0f, t / 0.006f);
                float e1 = atk * expf(-t * 24.0f);
                v.phase1 += TWO_PI_F * 523.25f * dt;
                v.phase2 += TWO_PI_F * (523.25f * 3.92f) * dt;
                s += (fastSinA(v.phase1) * 0.82f + fastSinA(v.phase2) * expf(-t * 65.0f) * 0.18f) * e1 * 0.26f;
            }
            if (t >= 0.085f) {
                float lt = t - 0.085f;
                float atk = fminf(1.0f, lt / 0.006f);
                float e2 = atk * expf(-lt * 20.0f);
                v.phase3 += TWO_PI_F * 659.25f * dt;
                s += fastSinA(v.phase3) * e2 * 0.28f;
            }
            out = s;
            break;
        }
        case SFX_UFO_BEAM: {
            // Iconic wobbling sci-fi "ういーん…" yellow tractor beam!
            float env = sinf(constrain(p, 0.0f, 1.0f) * 3.14159f);
            float wob = sinf(t * TWO_PI_F * 6.5f) * 48.0f;
            float f0 = 330.0f + 120.0f * sinf(p * 3.14159f) + wob;
            v.phase1 += TWO_PI_F * f0 * dt;
            v.phase2 += TWO_PI_F * (f0 * 1.502f) * dt;
            out = (sinf(v.phase1) * 0.65f + sinf(v.phase2) * 0.35f) * env * 0.28f;
            break;
        }
        case SFX_UFO_ZOOM: {
            // Playful saucer zip-away ("びゅいーんっ！")
            float env = sinf(constrain(p, 0.0f, 1.0f) * 3.14159f);
            float f0 = 260.0f + 980.0f * p * p + sinf(t * 48.0f) * 32.0f;
            v.phase1 += TWO_PI_F * f0 * dt;
            v.lpState += 0.14f * (wNoise - v.lpState);
            out = (sinf(v.phase1) * 0.62f + v.lpState * 0.45f) * env * 0.28f;
            break;
        }
        case SFX_ALIEN_CHIRP: {
            // Cute bubbly alien greeting/giggle ("ピポパポッ♪")
            int step = (int)(t / 0.13f);
            float st = fmodf(t, 0.13f) / 0.13f;
            static const float NOTES[4] = { 740.0f, 1180.0f, 920.0f, 1480.0f };
            float baseF = NOTES[step & 3] * (0.92f + v.seed * 0.18f);
            float env = sinf(constrain(st, 0.0f, 1.0f) * 3.14159f);
            v.phase1 += TWO_PI_F * (baseF + sinf(t * 90.0f) * 45.0f) * dt;
            out = sinf(v.phase1) * env * 0.22f;
            break;
        }
        case SFX_DOG_BARK: {
            // Authentic Shiba / medium dog double bark ("ワォンッ！ワンッ！")
            // Explosive glottal onset + chest grunt + dynamic "w-a-o-n" 3-formant vocal tract!
            float segT = (t < 0.30f) ? t : (t - 0.32f);
            if (segT >= 0.0f && segT < 0.25f) {
                float sp = segT / 0.25f;
                float env = (sp < 0.07f) ? (sp / 0.07f) : expf(-(sp - 0.07f) * 4.8f);
                float pitchMul = 0.88f + v.seed * 0.26f;
                // Canine bark pitch contour: punchy rise on attack then deep chest drop
                float f0 = (195.0f + 220.0f * sinf(fminf(1.0f, sp * 2.2f) * 3.14159f) - 75.0f * sp) * pitchMul;
                f0 *= (1.0f + v.jitLp * 0.09f);
                v.phase1 += TWO_PI_F * f0 * dt;
                // Aggressive nonlinear glottal burst + breathy huff
                float glot = tanhf(glottalWave(v.phase1, 0.45f) * 1.85f);
                float huff = wNoise * (0.35f + 0.55f * expf(-sp * 14.0f));
                float exc = glot + huff;
                // Mouth sweeps "w" (low F1/F2) -> "aa" (open F1/F2) -> "n" (closing)
                float mouth = sinf(fminf(1.0f, sp * 1.45f) * 3.14159f);
                float f1 = (380.0f + 440.0f * mouth) * (0.94f + v.seed * 0.12f);
                float f2 = (940.0f + 680.0f * mouth) * (0.94f + v.seed * 0.12f);
                float f3 = 2350.0f;
                float s1 = svfFormant(exc, f1, 3.8f, v.f1Lp, v.f1Bp);
                float s2 = svfFormant(exc, f2, 4.8f, v.f2Lp, v.f2Bp);
                float s3 = svfFormant(exc, f3, 5.5f, v.f3Lp, v.f3Bp);
                out = (s1 * 0.62f + s2 * 0.36f + s3 * 0.14f) * env * 0.38f;
            }
            break;
        }
        case SFX_SHEEP_BAA: {
            // Lifelike pasture sheep / goat bleat ("メェェェー…"):
            // Glottal reed + rapid 15.5Hz laryngeal bleat vibrato + nasal "meh" 3-formant tract!
            float env = (p < 0.09f) ? (p / 0.09f) : ((p > 0.78f) ? (1.0f - p) / 0.22f : 1.0f);
            env = constrain(env, 0.0f, 1.0f);
            float vibRate = 14.5f + v.seed * 3.5f;
            float vib = sinf(t * TWO_PI_F * vibRate);
            float baseF = (185.0f + v.seed * 75.0f); // deeper warm sheep <-> brighter goat!
            float f0 = baseF + 24.0f * sinf(p * 3.14159f) - 22.0f * p + vib * 13.0f;
            f0 *= (1.0f + v.jitLp * 0.045f);
            v.phase1 += TWO_PI_F * f0 * dt;
            float bleatAmp = 0.68f + 0.32f * vib;
            float exc = glottalWave(v.phase1, 0.48f) * bleatAmp + wNoise * 0.12f;
            // Lip opening "m" -> "eh" nasal vowel formants
            float lipOpen = fminf(1.0f, t / 0.075f);
            float f1 = 340.0f + 330.0f * lipOpen - 60.0f * p;
            float f2 = 1350.0f + 460.0f * lipOpen - 120.0f * p;
            float f3 = 2720.0f;
            float s1 = svfFormant(exc, f1, 5.0f, v.f1Lp, v.f1Bp);
            float s2 = svfFormant(exc, f2, 6.2f, v.f2Lp, v.f2Bp);
            float s3 = svfFormant(exc, f3, 7.0f, v.f3Lp, v.f3Bp);
            out = (s1 * 0.56f + s2 * 0.44f + s3 * 0.22f) * env * 0.30f;
            break;
        }
        case SFX_HORSE_NEIGH: {
            // Authentic horse whinny + ending nostril snort ("ヒヒィィーン…ブルルッ")!
            if (t < 0.96f) {
                float sp = t / 0.96f;
                float env = (sp < 0.08f) ? (sp / 0.08f) : ((sp > 0.80f) ? (1.0f - sp) / 0.20f : 1.0f);
                float trem = sinf(t * TWO_PI_F * (17.5f - 4.0f * sp));
                // Classic horse squeal->whinny descent (980Hz -> 270Hz) with vigorous laryngeal shake!
                float f0 = (960.0f * expf(-sp * 1.35f) + 210.0f + trem * (42.0f * (1.0f - 0.4f * sp))) * (0.93f + v.seed * 0.14f);
                f0 *= (1.0f + v.jitLp * 0.06f);
                v.phase1 += TWO_PI_F * f0 * dt;
                float exc = tanhf(glottalWave(v.phase1, 0.44f) * 1.4f) * (0.72f + 0.28f * trem) + wNoise * 0.24f;
                float s1 = svfFormant(exc, 760.0f - 310.0f * sp, 4.5f, v.f1Lp, v.f1Bp);
                float s2 = svfFormant(exc, 2150.0f - 950.0f * sp, 5.5f, v.f2Lp, v.f2Bp);
                float s3 = svfFormant(exc, 3150.0f - 700.0f * sp, 6.0f, v.f3Lp, v.f3Bp);
                out = (s1 * 0.52f + s2 * 0.42f + s3 * 0.20f) * env * 0.29f;
            } else {
                // Soft realistic horse nostril flutter ("ブルルッ")!
                float sp = (t - 0.96f) / 0.40f;
                if (sp < 1.0f) {
                    float env = sinf(sp * 3.14159f);
                    float lipFlap = 0.5f + 0.5f * sinf(t * TWO_PI_F * 25.0f);
                    v.phase2 += TWO_PI_F * (105.0f - 25.0f * sp) * dt;
                    float snort = svfFormant(wNoise * lipFlap + sinf(v.phase2) * 0.35f, 420.0f, 2.2f, v.f1Lp, v.f1Bp);
                    out = snort * env * 0.32f;
                }
            }
            break;
        }
        case SFX_CHICKEN_CLUCK: {
            // 3 authentic barnyard poultry calls: Rooster crow ("コケコッコー！"), Hen cluck, Cute Chick!
            if (v.variant == 0) {
                // Authentic 4-syllable Rooster Crow ("コ・ケ・コッ・コーーー！")
                float env = 0.0f, f0 = 520.0f, f1 = 780.0f, f2 = 1950.0f;
                if (t < 0.11f) {
                    float u = t / 0.11f; env = sinf(u * 3.14159f); f0 = 490.0f + 90.0f * u; f1 = 680.0f;
                } else if (t >= 0.14f && t < 0.28f) {
                    float u = (t - 0.14f) / 0.14f; env = sinf(u * 3.14159f); f0 = 640.0f + 160.0f * sinf(u * 3.14159f); f1 = 840.0f; f2 = 2150.0f;
                } else if (t >= 0.32f && t < 0.44f) {
                    float u = (t - 0.32f) / 0.12f; env = sinf(u * 3.14159f); f0 = 550.0f + 70.0f * u; f1 = 720.0f;
                } else if (t >= 0.48f && t < 1.24f) {
                    float u = (t - 0.48f) / 0.76f;
                    env = (u < 0.08f) ? (u / 0.08f) : ((u > 0.75f) ? (1.0f - u) / 0.25f : 1.0f);
                    f0 = 760.0f + 85.0f * sinf(fminf(1.0f, u * 1.5f) * 3.14159f) - 260.0f * u * u;
                    f1 = 860.0f - 180.0f * u; f2 = 2100.0f - 450.0f * u;
                }
                if (env > 0.001f) {
                    f0 *= (0.94f + v.seed * 0.12f) * (1.0f + v.jitLp * 0.07f);
                    v.phase1 += TWO_PI_F * f0 * dt;
                    float exc = tanhf(glottalWave(v.phase1, 0.42f) * 1.7f) + wNoise * 0.22f;
                    float s1 = svfFormant(exc, f1, 4.6f, v.f1Lp, v.f1Bp);
                    float s2 = svfFormant(exc, f2, 5.8f, v.f2Lp, v.f2Bp);
                    out = (s1 * 0.56f + s2 * 0.44f) * env * 0.26f;
                }
            } else if (v.variant == 1) {
                // Hen clucking ("コッ・コッ・コッコッ")
                static const float CT[4] = { 0.02f, 0.22f, 0.44f, 0.60f };
                for (int k = 0; k < 4; ++k) {
                    float st = t - CT[k];
                    if (st >= 0.0f && st < 0.10f) {
                        float u = st / 0.10f;
                        float env = sinf(u * 3.14159f) * expf(-u * 1.8f);
                        float f0 = (310.0f + 220.0f * expf(-u * 5.0f)) * (0.92f + v.seed * 0.16f);
                        v.phase1 += TWO_PI_F * f0 * dt;
                        float exc = glottalWave(v.phase1, 0.45f) + wNoise * 0.25f;
                        float s1 = svfFormant(exc, 740.0f, 4.5f, v.f1Lp, v.f1Bp);
                        float s2 = svfFormant(exc, 1680.0f, 5.2f, v.f2Lp, v.f2Bp);
                        out = (s1 * 0.65f + s2 * 0.35f) * env * 0.30f;
                    }
                }
            } else {
                // Cute fuzzy chick peeping ("ピヨッ・ピヨッ・ピヨッ！")
                int idx = (int)(t / 0.24f);
                float st = fmodf(t, 0.24f);
                if (idx < 4 && st < 0.11f) {
                    float sp = st / 0.11f;
                    float env = sinf(sp * 3.14159f);
                    float f0 = (3150.0f + 1050.0f * sinf(sp * 3.14159f) - 420.0f * sp) * (0.95f + v.seed * 0.10f);
                    v.phase1 += TWO_PI_F * f0 * dt;
                    float air = svfFormant(wNoise, f0, 5.0f, v.f1Lp, v.f1Bp) * 0.15f;
                    out = (fastSinA(v.phase1) * 0.85f + fastSinA(v.phase1 * 2.0f) * 0.12f + air) * env * 0.18f;
                }
            }
            break;
        }
        case SFX_BEAR_GROWL: {
            // Deep authentic forest bear rumble-growl ("グルルル…グォーッ…")
            // Low vocal folds + 24Hz rough laryngeal flutter + massive chest/oral formants (F1=260Hz, F2=620Hz)!
            float env = (p < 0.14f) ? (p / 0.14f) : ((p > 0.72f) ? (1.0f - p) / 0.28f : 1.0f);
            env = constrain(env, 0.0f, 1.0f);
            float f0 = (86.0f - 24.0f * p + sinf(t * TWO_PI_F * 4.5f) * 5.0f) * (0.92f + v.seed * 0.16f);
            f0 *= (1.0f + v.jitLp * 0.12f);
            v.phase1 += TWO_PI_F * f0 * dt;
            float flutter = 0.62f + 0.38f * sinf(t * TWO_PI_F * (23.0f + v.seed * 5.0f));
            float glot = tanhf(glottalWave(v.phase1, 0.42f) * 2.1f) * flutter;
            float exc = glot + wNoise * 0.42f;
            float s1 = svfFormant(exc, 255.0f + 45.0f * sinf(p * 3.14159f), 3.4f, v.f1Lp, v.f1Bp);
            float s2 = svfFormant(exc, 610.0f - 110.0f * p, 4.2f, v.f2Lp, v.f2Bp);
            float s3 = svfFormant(exc, 1320.0f, 4.5f, v.f3Lp, v.f3Bp);
            out = (s1 * 0.72f + s2 * 0.34f + s3 * 0.12f) * env * 0.46f;
            break;
        }
        case SFX_SQUIRREL_CHIRP: {
            // Authentic Japanese squirrel chatter ("クッ・クッ・チュチュッ！") — sharp tongue click + high squeak!
            int idx = (int)(t / 0.14f);
            float st = fmodf(t, 0.14f);
            if (idx < 4 && st < 0.085f) {
                float sp = st / 0.085f;
                float env = sinf(sp * 3.14159f) * expf(-sp * 1.4f);
                float click = (sp < 0.18f) ? (svfFormant(wNoise, 2400.0f, 2.5f, v.f2Lp, v.f2Bp) * 0.55f) : 0.0f;
                float f0 = (3250.0f + 1350.0f * sinf(sp * 3.14159f)) * (0.92f + v.seed * 0.16f);
                v.phase1 += TWO_PI_F * f0 * dt;
                out = (fastSinA(v.phase1) * 0.65f + click) * env * 0.18f;
            }
            break;
        }
        case SFX_SNOW_PAT: {
            // Soft snowy crunch while rolling/patting snowman ("キュッ・ザクッ")
            float env = sinf(constrain(p, 0.0f, 1.0f) * 3.14159f);
            v.lpState += 0.20f * (wNoise - v.lpState);
            v.bpState += 0.07f * (v.lpState - v.bpState);
            out = (v.lpState - v.bpState) * env * 0.38f;
            break;
        }
        case SFX_CICADA_DAY: {
            // Authentic Japanese Min-min-zemi summer cicada ("ミーン・ミン・ミン・ミン・ミー…")!
            // Real tymbal click train resonating through dual abdominal cavities (4.1kHz + 5.4kHz)!
            float macro = (p < 0.08f) ? (p / 0.08f) : ((p > 0.78f) ? (1.0f - p) / 0.22f : 1.0f);
            // Iconic "Miiin - min - min - min - miii" syllable envelope!
            float syll = 0.0f;
            if (t < 0.62f) {
                float u = t / 0.62f; syll = sinf(u * 3.14159f);
            } else if (t >= 0.70f && t < 2.20f) {
                float u = fmodf(t - 0.70f, 0.30f) / 0.30f;
                syll = (u < 0.76f) ? sinf((u / 0.76f) * 3.14159f) : 0.0f;
            } else if (t >= 2.28f) {
                float u = (t - 2.28f) / 0.80f;
                syll = sinf(constrain(u, 0.0f, 1.0f) * 3.14159f) * (1.0f - 0.35f * u);
            }
            if (syll > 0.005f) {
                // High-speed tymbal buckling (~115Hz) exciting 4.15kHz & 5.35kHz abdominal resonators!
                v.phase2 += TWO_PI_F * (112.0f + 16.0f * syll) * dt;
                float tymbal = (fastSinA(v.phase2) > 0.65f) ? 1.0f : (wNoise * 0.35f);
                float c1 = svfFormant(tymbal, 4150.0f + 180.0f * syll, 7.5f, v.f1Lp, v.f1Bp);
                float c2 = svfFormant(tymbal, 5350.0f, 8.5f, v.f2Lp, v.f2Bp);
                out = (c1 * 0.68f + c2 * 0.36f) * syll * macro * 0.14f;
            }
            break;
        }
        case SFX_RADIO_TAISO: {
            // Cheerful bouncy morning Radio Taiso piano march phrase (8 brisk beats @ ~126 BPM, warm C-major piano!)
            // 3 uplifting variations so each 4-second exercise segment feels fresh & energetic!
            static const float MEL[3][8] = {
                { 523.25f, 659.25f, 783.99f, 659.25f, 880.00f, 783.99f, 659.25f, 783.99f }, // Bright ascending stretch
                { 659.25f, 783.99f, 1046.5f, 880.00f, 783.99f, 659.25f, 587.33f, 659.25f }, // Bouncy knee-bend march
                { 523.25f, 659.25f, 783.99f, 1046.5f, 880.00f, 783.99f, 587.33f, 523.25f }  // Energetic jump & finish
            };
            static const float BASS[8] = { 261.63f, 196.00f, 261.63f, 196.00f, 349.23f, 261.63f, 196.00f, 261.63f };
            float beatDur = 0.475f;
            int step = (int)(t / beatDur);
            if (step < 8) {
                float bt = fmodf(t, beatDur);
                float env = (bt < 0.012f) ? (bt / 0.012f) : expf(-(bt - 0.012f) * 6.8f);
                float fMel = MEL[v.variant % 3][step];
                float fBas = BASS[step];
                v.phase1 += TWO_PI_F * fMel * dt;
                v.phase2 += TWO_PI_F * fBas * dt;
                // Warm acoustic upright-piano timbre (fundamental + soft 2nd/3rd harmonics)
                float melS = sinf(v.phase1) * 0.68f + sinf(v.phase1 * 2.0f) * 0.24f + sinf(v.phase1 * 3.0f) * 0.08f;
                float basS = sinf(v.phase2) * 0.72f + sinf(v.phase2 * 2.0f) * 0.28f;
                out = (melS * 0.62f + basS * 0.34f) * env * 0.24f;
            }
            break;
        }
        case SFX_SANTA_BELLS: {
            // Sparkling Christmas sleigh bells ("シャンシャンシャン♪") — festive metallic bell shimmer!
            float macro = (p < 0.05f) ? (p / 0.05f) : (1.0f - p * 0.85f);
            float beatT = fmodf(t, 0.22f);
            float pulse = expf(-beatT * 14.0f);
            float shimmer = 0.55f + 0.45f * sinf(t * 28.0f);
            v.phase1 += TWO_PI_F * 2637.0f * dt; // E7 sparkle
            v.phase2 += TWO_PI_F * 3520.0f * dt; // A7 sleigh chime
            v.phase3 += TWO_PI_F * 4435.0f * dt; // C#8 metallic harmonic
            float bell = fastSinA(v.phase1) * 0.35f + fastSinA(v.phase2) * 0.40f + fastSinA(v.phase3) * 0.25f;
            float jingleNoise = svfFormant(wNoise, 5200.0f, 5.5f, v.f1Lp, v.f1Bp) * 0.30f;
            out = (bell * 0.65f + jingleNoise) * (pulse * 0.72f + 0.28f * shimmer) * macro * 0.22f;
            break;
        }
        case SFX_UMBRELLA_SHAKE: {
            // Quick crisp wet-umbrella shake swish & tiny water flicks!
            float env = sinf(p * 3.1415926f);
            float swish = svfFormant(wNoise, 1350.0f + 750.0f * sinf(p * 6.283f), 2.4f, v.f1Lp, v.f1Bp);
            out = swish * env * 0.24f;
            break;
        }
        case SFX_CROW_CAW: {
            // Authentic Japanese Crow ("カー、カー、カー！") — raspy nasal vocal-tract caws!
            int idx = (int)(t / 0.48f);
            float st = fmodf(t, 0.48f);
            if (idx < 3 && st < 0.34f) {
                float u = st / 0.34f;
                float env = (u < 0.10f) ? (u / 0.10f) : ((u > 0.72f) ? (1.0f - u) / 0.28f : 1.0f);
                float pitchMul = 0.92f + v.seed * 0.16f - idx * 0.03f;
                float f0 = (445.0f + 65.0f * sinf(u * 3.14159f) - 95.0f * u) * pitchMul;
                f0 *= (1.0f + v.jitLp * 0.18f);
                v.phase1 += TWO_PI_F * f0 * dt;
                // Coarse crow rattle (~38Hz amplitude roughness + glottal rasp)
                float rattle = 0.68f + 0.32f * sinf(st * TWO_PI_F * 38.0f);
                float exc = tanhf(glottalWave(v.phase1, 0.40f) * 2.1f) * rattle + wNoise * 0.30f;
                float s1 = svfFormant(exc, 1180.0f - 180.0f * u, 3.8f, v.f1Lp, v.f1Bp);
                float s2 = svfFormant(exc, 2150.0f - 280.0f * u, 4.6f, v.f2Lp, v.f2Bp);
                out = (s1 * 0.58f + s2 * 0.44f) * env * 0.30f;
            }
            break;
        }
        case SFX_SPARROW_CHIRP: {
            // Cheerful Japanese Tree Sparrow ("チュン・チュン・チュチュン！")
            static const float ST[4] = { 0.02f, 0.24f, 0.48f, 0.64f };
            static const float SD[4] = { 0.13f, 0.13f, 0.10f, 0.16f };
            for (int k = 0; k < 4; ++k) {
                float st = t - ST[k];
                if (st >= 0.0f && st < SD[k]) {
                    float u = st / SD[k];
                    float env = sinf(u * 3.14159f) * (1.0f - 0.18f * u);
                    float pitchMul = 0.93f + v.seed * 0.14f + (k == 3 ? 0.06f : 0.0f);
                    float f0 = (3250.0f + 1450.0f * sinf(powf(u, 0.7f) * 3.14159f) - 600.0f * u) * pitchMul;
                    v.phase1 += TWO_PI_F * f0 * dt;
                    float air = svfFormant(wNoise, f0, 4.5f, v.f1Lp, v.f1Bp) * 0.16f;
                    out = (fastSinA(v.phase1) * 0.80f + fastSinA(v.phase1 * 2.0f) * 0.14f + air) * env * 0.20f;
                }
            }
            break;
        }
        case SFX_UGUISU_CALL: {
            // Iconic Japanese Bush Warbler — ウグイス ("ホーーー……ホ・ケ・キョ！")
            float pitchMul = 0.95f + v.seed * 0.10f;
            float env = 0.0f, f0 = 1800.0f;
            if (t < 0.62f) {
                // Pure hauntingly clear rising "ホーーー…"
                float u = t / 0.62f;
                env = (u < 0.12f) ? (u / 0.12f) : ((u > 0.86f) ? (1.0f - u) / 0.14f : 1.0f);
                f0 = (1620.0f + 340.0f * u * u + sinf(t * 28.0f) * 14.0f) * pitchMul;
            } else if (t >= 0.74f && t < 0.87f) {
                float u = (t - 0.74f) / 0.13f; // "ホ"
                env = sinf(u * 3.14159f);
                f0 = (2320.0f + 780.0f * u) * pitchMul;
            } else if (t >= 0.90f && t < 1.04f) {
                float u = (t - 0.90f) / 0.14f; // "ケ"
                env = sinf(u * 3.14159f);
                f0 = (3580.0f - 1020.0f * u) * pitchMul;
            } else if (t >= 1.07f && t < 1.32f) {
                float u = (t - 1.07f) / 0.25f; // "キョッ！"
                env = sinf(u * 3.14159f) * (1.0f - 0.2f * u);
                f0 = (2680.0f + 1320.0f * sinf(u * 3.14159f) - 480.0f * u) * pitchMul;
            }
            if (env > 0.002f) {
                v.phase1 += TWO_PI_F * f0 * dt;
                float breath = svfFormant(wNoise, f0, 6.0f, v.f1Lp, v.f1Bp) * 0.08f;
                out = (fastSinA(v.phase1) * 0.88f + fastSinA(v.phase1 * 2.0f) * 0.08f + breath) * env * 0.24f;
            }
            break;
        }
        case SFX_SWAN_CALL: {
            // Majestic Whooper Swan resonant trumpet call ("クォー、クォー！")
            int idx = (int)(t / 0.62f);
            float st = fmodf(t, 0.62f);
            if (idx < 2 && st < 0.44f) {
                float u = st / 0.44f;
                float env = (u < 0.12f) ? (u / 0.12f) : ((u > 0.74f) ? (1.0f - u) / 0.26f : 1.0f);
                float pitchMul = 0.94f + v.seed * 0.12f + idx * 0.04f;
                float f0 = (560.0f + 185.0f * sinf(powf(u, 0.65f) * 3.14159f) - 90.0f * u) * pitchMul;
                v.phase1 += TWO_PI_F * f0 * dt;
                float exc = glottalWave(v.phase1, 0.52f) + wNoise * 0.12f;
                float s1 = svfFormant(exc, 880.0f + 180.0f * sinf(u * 3.14159f), 5.2f, v.f1Lp, v.f1Bp);
                float s2 = svfFormant(exc, 1760.0f, 6.2f, v.f2Lp, v.f2Bp);
                out = (s1 * 0.62f + s2 * 0.38f) * env * 0.28f;
            }
            break;
        }
        case SFX_PUDDLE_SPLASH: {
            // Authentic liquid cascading water splash ("チャポポッ・ポチャン！") — 3 staggered rising Minnaert bubbles
            // + ultra-gentle water shimmer (ZERO harsh white-noise slap or RPG attack hit!)
            float atk = fminf(1.0f, t / 0.025f);
            float shEnv = (atk * atk) * expf(-t * 10.5f);
            float shimmer = svfFormant(wNoise, 2400.0f + 580.0f * fastSinA(t * 95.0f), 3.2f, v.f1Lp, v.f1Bp) * shEnv * 0.075f;
            float bsum = 0.0f;
            if (t >= 0.005f) {
                float lt = t - 0.005f;
                float a1 = fminf(1.0f, lt / 0.009f);
                float f1 = (340.0f + v.seed * 55.0f) * (1.0f + 1.05f * (1.0f - expf(-lt * 34.0f)));
                v.phase1 += TWO_PI_F * f1 * dt;
                bsum += fastSinA(v.phase1) * (a1 * a1) * expf(-lt * 24.0f) * 0.46f;
            }
            if (t >= 0.042f) {
                float lt = t - 0.042f;
                float a2 = fminf(1.0f, lt / 0.009f);
                float f2 = (560.0f + v.seed * 85.0f) * (1.0f + 1.05f * (1.0f - expf(-lt * 34.0f)));
                v.phase2 += TWO_PI_F * f2 * dt;
                bsum += fastSinA(v.phase2) * (a2 * a2) * expf(-lt * 28.0f) * 0.34f;
            }
            if (t >= 0.105f) {
                float lt = t - 0.105f;
                float a3 = fminf(1.0f, lt / 0.008f);
                float f3 = (880.0f + v.seed * 120.0f) * (1.0f + 1.02f * (1.0f - expf(-lt * 38.0f)));
                v.phase3 += TWO_PI_F * f3 * dt;
                bsum += fastSinA(v.phase3) * (a3 * a3) * expf(-lt * 32.0f) * 0.22f;
            }
            out = (shimmer + bsum) * 0.88f;
            break;
        }
        case SFX_ANIMAL_STARTLE: {
            // Quick startled wing-flutter / grass rustle when bird takes off or wild animal bolts!
            float env = sinf(p * 3.1415926f);
            float flapMod = 0.45f + 0.55f * fabsf(sinf(t * TWO_PI_F * 14.5f));
            float rustle = svfFormant(wNoise, 1450.0f + 600.0f * flapMod, 2.0f, v.f1Lp, v.f1Bp);
            out = rustle * flapMod * env * 0.26f;
            break;
        }
        case SFX_PIGEON_COO: {
            // Authentic gentle Rock/Turtle Pigeon coo ("ポッポー・ポッポー…") — warm hollow rolled cooing!
            static const float PT[4] = { 0.02f, 0.20f, 0.72f, 0.90f };
            static const float PD[4] = { 0.14f, 0.34f, 0.14f, 0.42f };
            for (int k = 0; k < 4; ++k) {
                float st = t - PT[k];
                if (st >= 0.0f && st < PD[k]) {
                    float u = st / PD[k];
                    float env = sinf(u * 3.1415926f);
                    float pitchMul = 0.94f + v.seed * 0.12f;
                    bool isLong = (k == 1 || k == 3);
                    float baseF = isLong ? (475.0f + 55.0f * sinf(u * 3.14159f) - 45.0f * u)
                                         : (440.0f + 75.0f * u);
                    float roll = isLong ? (1.0f + 0.035f * sinf(st * TWO_PI_F * 22.0f)) : 1.0f;
                    float f0 = baseF * pitchMul * roll;
                    v.phase1 += TWO_PI_F * f0 * dt;
                    float breath = svfFormant(wNoise, f0 * 1.4f, 4.5f, v.f1Lp, v.f1Bp) * 0.12f;
                    float coo = fastSinA(v.phase1) * 0.80f + fastSinA(v.phase1 * 2.0f) * 0.14f + breath;
                    out = coo * env * (isLong ? 0.28f : 0.20f);
                }
            }
            break;
        }
        case SFX_DOOR_KNOCK: {
            // Crisp, warm hollow wooden front-door knock ("コンッ！")
            float tapEnv = expf(-t * 42.0f);
            float bodyEnv = expf(-t * 24.0f);
            float f1 = 215.0f * expf(-t * 10.0f) + 145.0f;
            float f2 = 540.0f * expf(-t * 14.0f) + 340.0f;
            v.phase1 += TWO_PI_F * f1 * dt;
            v.phase2 += TWO_PI_F * f2 * dt;
            float woodClick = svfFormant(wNoise, 980.0f, 3.0f, v.f1Lp, v.f1Bp) * tapEnv * 0.55f;
            float woodBody  = (fastSinA(v.phase1) * 0.62f + fastSinA(v.phase2) * 0.38f) * bodyEnv * 0.52f;
            out = (woodBody + woodClick) * 1.15f;
            break;
        }
        case SFX_FROG_CROAK: {
            // Authentic clearly audible Japanese countryside frog chorus ("クワッ・クワッ・クワッ" / "ケロケロッ")
            // Ribbed vocal-cord pulse train exciting warm inflated vocal-sac formants + resonant body tone!
            int nCalls = (v.variant == 0) ? 4 : 3;
            float slotDur = (v.variant == 0) ? 0.27f : 0.34f;
            float actDur  = (v.variant == 0) ? 0.165f : 0.21f;
            int idx = (int)(t / slotDur);
            if (idx < nCalls) {
                float lt = t - idx * slotDur;
                if (lt < actDur) {
                    float u = lt / actDur;
                    float env = powf(sinf(u * 3.1415926f), 0.72f);
                    float pulseRate = (v.variant == 1) ? 34.0f : ((v.variant == 2) ? 48.0f : 42.0f);
                    v.phase1 += TWO_PI_F * pulseRate * dt;
                    float glot = glottalWave(v.phase1, 0.38f);
                    // Crisp rhythmic vocal-sac rib modulation (gives the unmistakable "grrrk / kwak" frog texture)
                    float pulseMod = 0.22f + 0.78f * powf(0.5f + 0.5f * fastSinA(v.phase1), 2.2f);
                    float fBase = (v.variant == 1) ? (540.0f + v.seed * 80.0f)
                                : ((v.variant == 2) ? (880.0f + v.seed * 120.0f)
                                                    : (720.0f + v.seed * 110.0f));
                    // Natural upward vocal-sac pitch inflection on each croak
                    float fSweep = fBase * (0.86f + 0.28f * sinf(u * 2.5f));
                    v.phase2 += TWO_PI_F * fSweep * dt;
                    v.phase3 += TWO_PI_F * (fSweep * 1.98f) * dt;
                    float form1 = svfFormant(glot, fSweep, 2.5f, v.f1Lp, v.f1Bp);
                    float form2 = svfFormant(glot, fSweep * 2.05f, 3.0f, v.f2Lp, v.f2Bp);
                    float sacTone = (fastSinA(v.phase2) * 0.58f + fastSinA(v.phase3) * 0.28f) * pulseMod;
                    float raw = (form1 * 0.95f + form2 * 0.52f + sacTone * 0.42f) * env * 1.32f;
                    out = (raw > 1.0f) ? 1.0f : ((raw < -1.0f) ? -1.0f : raw);
                }
            }
            break;
        }
        case SFX_WIND_CHIME: {
            // Crystalline Japanese summer Furin glass/brass chime ("チリーン…")
            float f0 = 2480.0f + v.seed * 420.0f;
            v.phase1 += TWO_PI_F * f0 * dt;
            v.phase2 += TWO_PI_F * (f0 * 1.482f) * dt;
            v.phase3 += TWO_PI_F * (f0 * 2.756f) * dt;
            float env1 = expf(-t * 2.1f);
            float env2 = expf(-t * 3.4f);
            float env3 = expf(-t * 6.5f);
            float shimmer = 0.85f + 0.15f * fastSinA(t * 22.0f);
            out = (fastSinA(v.phase1) * env1 * 0.55f + fastSinA(v.phase2) * env2 * 0.30f + fastSinA(v.phase3) * env3 * 0.18f) * shimmer * 0.32f;
            break;
        }
        case SFX_BOBBER_PLOP: {
            // Authentic Minnaert liquid water-droplet / pebble plop ("ポチャンッ！ / コポンッ！")
            // Smooth surface-tension kiss + primary & rebound rising air-cavity bubbles (ZERO harsh punch/attack!)
            float surfEnv = (t < 0.018f) ? sinf((t / 0.018f) * 3.1415926f) : 0.0f;
            float surf = svfFormant(wNoise, 2200.0f, 2.2f, v.f1Lp, v.f1Bp) * surfEnv * 0.085f;
            float fStart = 390.0f + v.seed * 110.0f;
            float bub1 = 0.0f;
            if (t >= 0.008f) {
                float lt = t - 0.008f;
                float atk = fminf(1.0f, lt / 0.010f);
                float f1 = fStart * (1.0f + 1.25f * (1.0f - expf(-lt * 34.0f)));
                v.phase1 += TWO_PI_F * f1 * dt;
                bub1 = fastSinA(v.phase1) * (atk * atk) * expf(-lt * 25.0f) * 0.62f;
            }
            float bub2 = 0.0f;
            if (t >= 0.078f) {
                float lt2 = t - 0.078f;
                float atk2 = fminf(1.0f, lt2 / 0.008f);
                float f2 = (fStart * 1.95f) * (1.0f + 0.75f * (1.0f - expf(-lt2 * 40.0f)));
                v.phase2 += TWO_PI_F * f2 * dt;
                bub2 = fastSinA(v.phase2) * (atk2 * atk2) * expf(-lt2 * 30.0f) * 0.24f;
            }
            out = (surf + bub1 + bub2) * 0.85f;
            break;
        }
        case SFX_CAR_DOOR: {
            // Solid muted metallic car door close thump ("バタン")
            float env = expf(-t * 28.0f);
            v.phase1 += TWO_PI_F * (115.0f * expf(-t * 12.0f) + 65.0f) * dt;
            float latch = svfFormant(wNoise, 680.0f, 2.2f, v.f1Lp, v.f1Bp) * expf(-t * 55.0f) * 0.42f;
            out = (fastSinA(v.phase1) * env * 0.72f + latch) * 0.95f;
            break;
        }
        case SFX_FRISBEE_THROW: {
            // Crisp, brief airy throw whoosh ("シュッ！") — cleanly finishes before stone/frisbee lands!
            float env = sinf(constrain(p, 0.0f, 1.0f) * 3.1415926f);
            float sweep = 580.0f + 520.0f * env;
            float air = svfFormant(wNoise, sweep, 2.3f, v.f1Lp, v.f1Bp);
            out = air * env * env * 0.38f;
            break;
        }
        default:
            break;
    }

    v.t += dt;
    if (v.t >= v.duration) v.active = false;
    return out * v.gain;
}

void SoundEngine::renderChunk(int16_t* out, int nSamples) {
    // Copy ambient state snapshot once per chunk (21ms)
    AmbientAudioState st;
    taskENTER_CRITICAL(&stateMux);
    st = sharedState;
    taskEXIT_CRITICAL(&stateMux);

    // Drain any queued one-shot SFX triggers (keep non-healing animal cries soft & non-jarring at night!)
    while (sfxTail.load(std::memory_order_relaxed) != sfxHead.load(std::memory_order_acquire)) {
        uint8_t tail = sfxTail.load(std::memory_order_relaxed);
        SfxCmd cmd = sfxQueue[tail];
        sfxTail.store((uint8_t)((tail + 1) % SFX_QUEUE_CAP), std::memory_order_release);
        float g = cmd.gain;
        if (st.isNight) {
            bool isFoxOrTanuki = (cmd.id == SFX_FOX_YIP || cmd.id == SFX_TANUKI);
            bool isNonHealingAnimal = (cmd.id == SFX_CAT_MEOW || cmd.id == SFX_DOG_BARK ||
                                       cmd.id == SFX_BEAR_GROWL || cmd.id == SFX_ANIMAL_STARTLE ||
                                       cmd.id == SFX_SHEEP_BAA || cmd.id == SFX_HORSE_NEIGH ||
                                       cmd.id == SFX_CHICKEN_CLUCK || cmd.id == SFX_SQUIRREL_CHIRP);
            if (isFoxOrTanuki)           g *= 0.48f;
            else if (isNonHealingAnimal) g *= 0.56f;
            else if (cmd.id == SFX_WIND_GUST && st.weather != WEATHER_WINDY && st.weather != WEATHER_TYPHOON) g *= 0.20f;
        }
        spawnVoice(cmd.id, g);
    }

    const float dt = 1.0f / (float)SAMPLE_RATE;
    const float chunkDt = (float)nSamples * dt;
    bool en = enabledAtom.load(std::memory_order_relaxed) && (volumeAtom.load(std::memory_order_relaxed) > 0);
    // Keep normal master gain consistent so sudden animal cries are NEVER loud at night;
    // boost ONLY the soothing healing night soundscape channels (brook, breeze/grass, insects, owl, frogs)!
    float targetMaster = en ? 1.12f : 0.0f;

    // Autonomous seasonal / time-of-day natural ambience calls (Owl at night, Higurashi on summer dusk, occasional daytime birds!)
    if (en) {
        bool heavyWeather = (st.weather == WEATHER_THUNDERSTORM || st.weather == WEATHER_TYPHOON);
        bool wetOrRainy   = (st.weather == WEATHER_DRIZZLE || st.weather == WEATHER_RAIN ||
                             st.weather == WEATHER_SNOW || heavyWeather);
        // 1. Organic Living Forest Owls (variable distance, natural pauses & occasional distant answering duet!)
        if (st.isNight && !wetOrRainy) {
            autoCallTimerOwl -= chunkDt;
            if (autoCallTimerOwl <= 0.0f) {
                uint32_t r = esp_random();
                if (owlEchoPending) {
                    // Distant answering owl calling back from deeper in the forest!
                    owlEchoPending = false;
                    float echoGain = 0.40f + (float)(r % 22) * 0.01f;
                    spawnVoice(SFX_OWL_HOOT, echoGain);
                    // Relaxed natural pause after duet (10..26s, non-uniform!)
                    autoCallTimerOwl = 10.0f + (float)((r >> 8) % 90) * 0.1f + (float)((r >> 16) % 80) * 0.1f;
                } else {
                    float distGain = 0.56f + (float)(r % 42) * 0.01f; // Varies naturally from far to clear!
                    spawnVoice(SFX_OWL_HOOT, distGain);
                    if (((r >> 8) % 100) < 38) {
                        // 38% chance a second owl answers 2.3..4.3s later!
                        owlEchoPending = true;
                        autoCallTimerOwl = 2.3f + (float)((r >> 16) % 21) * 0.1f;
                    } else {
                        // Unpredictable natural forest timing (7.5..24.5s — ZERO metronome repeat!)
                        autoCallTimerOwl = 7.5f + (float)((r >> 12) % 85) * 0.1f + (float)((r >> 20) % 90) * 0.1f;
                    }
                }
            }
        }
        // 2. Higurashi evening cicada ("カナカナカナ…") on Summer dusk/dawn, OR Daytime Min-min cicada in Summer midday (NEVER in rain/drizzle!)
        bool isHigurashiTime = (st.season == SEASON_SUMMER) && !wetOrRainy &&
                               ((st.hourFloat >= 16.0f && st.hourFloat <= 19.2f) ||
                                (st.hourFloat >= 4.75f && st.hourFloat <= 6.25f));
        bool isDayCicadaTime = (st.season == SEASON_SUMMER) && !wetOrRainy &&
                               ((st.hourFloat >= 8.5f && st.hourFloat <= 15.5f) || st.hasSummerCicada);
        if (isHigurashiTime) {
            autoCallTimerHigurashi -= chunkDt;
            if (autoCallTimerHigurashi <= 0.0f) {
                autoCallTimerHigurashi = 5.5f + (float)(esp_random() % 6);
                spawnVoice(SFX_HIGURASHI, 0.85f);
            }
        } else if (isDayCicadaTime) {
            autoCallTimerHigurashi -= chunkDt;
            if (autoCallTimerHigurashi <= 0.0f) {
                autoCallTimerHigurashi = 7.5f + (float)(esp_random() % 9);
                spawnVoice(SFX_CICADA_DAY, 0.72f);
            }
        }
        // 3. Natural Japanese daytime birdsong on calm non-rainy days (Morning Crow frequency lowered naturally!)
        if (!st.isNight && !wetOrRainy) {
            autoCallTimerBird -= chunkDt;
            if (autoCallTimerBird <= 0.0f) {
                bool isMorning = (st.hourFloat >= 5.5f && st.hourFloat <= 9.5f);
                autoCallTimerBird = isMorning
                                        ? (12.0f + (float)(esp_random() % 12))
                                        : (18.0f + (float)(esp_random() % 20));
                uint32_t br = esp_random() % 100;
                if ((st.season == SEASON_SPRING || isMorning) && br < 26) {
                    spawnVoice(SFX_UGUISU_CALL, 0.66f);
                } else if (br < 68) {
                    spawnVoice(SFX_SPARROW_CHIRP, 0.62f);
                } else if (br < 91) {
                    spawnVoice(SFX_PIGEON_COO, 0.62f);
                } else {
                    // Crow caws much more sparingly (only ~9% instead of ~24%, especially gentle in the morning!)
                    spawnVoice(SFX_CROW_CAW, isMorning ? 0.44f : 0.54f);
                }
            }
        }
        // 4. Organic Japanese Countryside Rice-Paddy Frogs (random slices, variable distance & breathing lulls!)
        bool frogRain  = (st.weather == WEATHER_DRIZZLE || st.weather == WEATHER_RAIN);
        bool frogNight = st.isNight && !heavyWeather;
        if (frogRain || frogNight) {
            autoCallTimerFrog -= chunkDt;
            if (autoCallTimerFrog <= 0.0f) {
                uint32_t r = esp_random();
                bool isWinter = (st.season == SEASON_WINTER);
                // Distance varies naturally from nearby pond bank to far misty rice paddy!
                float baseFg = frogRain ? 0.52f : (isWinter ? 0.44f : 0.50f);
                float fg = baseFg + (float)(r % 40) * 0.01f;
                spawnVoice(SFX_FROG_CROAK, fg);
                // Organic non-repeating cadence: sometimes two paddies overlap briefly (2.8..5.5s),
                // sometimes a serene quiet lull opens up (7..18s)!
                bool burstOverlap = (((r >> 8) % 100) < (frogRain ? 42 : 30));
                if (burstOverlap) {
                    autoCallTimerFrog = 2.8f + (float)((r >> 14) % 30) * 0.1f;
                } else {
                    float minGap = isWinter ? 7.5f : 5.5f;
                    autoCallTimerFrog = minGap + (float)((r >> 12) % 65) * 0.1f + (float)((r >> 20) % 65) * 0.1f;
                }
            }
        }
        // 5. Summer Furin Wind Chime ("チリーン…") gently swaying in summer breeze!
        if (st.hasFurinChime && st.windSpeed > 0.22f && !heavyWeather) {
            autoCallTimerChime -= chunkDt;
            if (autoCallTimerChime <= 0.0f) {
                autoCallTimerChime = fmaxf(5.5f, 18.0f - st.windSpeed * 5.0f) + (float)(esp_random() % 10);
                spawnVoice(SFX_WIND_CHIME, st.isNight ? 0.42f : 0.48f);
            }
        }
        // 6. Living Breathing Night Insect Chorus (鈴虫 & コオロギ) — organic ebb & flow, near/far individuals, ZERO loop feel!
        bool calmNightInsect = (st.isNight || st.hasNightCrickets) && !wetOrRainy;
        if (calmNightInsect) {
            autoCallTimerInsect -= chunkDt;
            if (autoCallTimerInsect <= 0.0f) {
                uint32_t r = esp_random();
                // Slow ~38s natural night-meadow tide: chorus gently swells & recedes!
                float tide = 0.5f + 0.5f * fastSinA(lfoPhase * 0.165f);
                bool isWinter = (st.season == SEASON_WINTER && !st.hasNightCrickets);
                int suzuPct = (st.season == SEASON_AUTUMN) ? 58 : (isWinter ? 42 : 48);
                SoundEffectId insId = ((int)((r >> 8) % 100) < suzuPct) ? SFX_SUZUMUSHI : SFX_CRICKET;

                // Vary individual distance naturally (far whisper 0.44 .. close crisp 0.98)
                float baseG = (st.season == SEASON_AUTUMN) ? 0.58f : (isWinter ? 0.46f : 0.52f);
                float g = baseG + (float)(r % 40) * 0.01f;
                if (st.hasFireflies || st.hasNightCrickets) g = fminf(1.02f, g + 0.10f);
                spawnVoice(insId, g);

                // Unpredictable natural timing driven by the breathing tide (1.6..8.5s)
                float tideGap = 1.6f + (1.0f - tide) * 2.8f + (isWinter ? 0.8f : 0.0f);
                autoCallTimerInsect = tideGap + (float)((r >> 12) % 240) * 0.01f + (float)((r >> 20) % 200) * 0.01f;
            }
        }
    }

    // Compute target continuous ambience gains from current world state
    // At night, keep calm/breezy air 100% SILENT (ZERO wind noise!) — play wind ONLY when genuinely windy (>= ~28 km/h, Windy, or Typhoon)!
    float tWind = st.isNight
        ? constrain((st.windSpeed - 1.35f) * 0.45f, 0.0f, 0.72f)
        : constrain((st.windSpeed - 0.12f) * 0.42f, 0.05f, 1.0f);
    if (st.weather == WEATHER_WINDY)   tWind = fmaxf(tWind, st.isNight ? 0.34f : 0.78f);
    if (st.weather == WEATHER_TYPHOON) tWind = 1.0f;

    float tDrizzle = (st.weather == WEATHER_DRIZZLE) ? 0.55f : 0.0f;
    float tRain    = (st.weather == WEATHER_RAIN) ? 0.80f
                   : ((st.weather == WEATHER_THUNDERSTORM) ? 0.95f
                   : ((st.weather == WEATHER_TYPHOON) ? 1.0f : 0.0f));
    float tStorm   = (st.weather == WEATHER_THUNDERSTORM || st.weather == WEATHER_TYPHOON) ? 0.85f : 0.0f;
    bool anyRain   = (tDrizzle > 0.01f || tRain > 0.01f);
    float tUmbRain = (anyRain && st.umbrellaActive) ? (tDrizzle > 0.01f ? 0.55f : 0.95f) : 0.0f;

    // Night insects are now played via authentic real field recordings (PCM_SUZUMUSHI / PCM_CRICKET) above!
    float tInsect = 0.0f;

    float tPlane = constrain(st.airplaneIntensity, 0.0f, 1.0f);
    float planePitch = 1.0f + st.airplaneDoppler * 0.14f;
    float tHeli = constrain(st.helicopterIntensity, 0.0f, 1.0f);
    float heliPitch = 1.0f + st.helicopterDoppler * 0.11f;
    float tUfoBeam = constrain(st.ufoBeamIntensity, 0.0f, 1.0f);
    float ufoPitch = constrain(st.ufoBeamPitch, 0.7f, 1.6f);
    // Rich continuous babbling brook / river murmur (always prominently soothing at night!)
    float windStreamMul = 0.88f + 0.28f * constrain(st.windSpeed, 0.0f, 1.5f);
    float baseStream = st.isNight ? ((st.snowLevel > 0.85f) ? 0.72f : 0.98f)
                                  : ((st.snowLevel > 0.85f) ? 0.26f : 0.42f);
    float tStream = baseStream * windStreamMul;
    if (anyRain) tStream *= 0.75f;
    float tCar = constrain(st.carEngineIntensity, 0.0f, 1.0f);

    // Precompute sample-rate smoothing coefficient (~0.15s smooth crossfade)
    const float kSm = 0.00035f;

    for (int i = 0; i < nSamples; ++i) {
        smMaster  += (targetMaster - smMaster)  * 0.002f;
        smWind    += (tWind        - smWind)    * kSm;
        smDrizzle += (tDrizzle     - smDrizzle) * kSm;
        smRain    += (tRain        - smRain)    * kSm;
        smStorm   += (tStorm       - smStorm)   * kSm;
        smUmbRain += (tUmbRain     - smUmbRain) * 0.0012f;
        smInsect  += (tInsect      - smInsect)  * kSm;
        smPlane   += (tPlane       - smPlane)   * 0.0008f;
        smUfoBeam += (tUfoBeam     - smUfoBeam) * 0.0020f;
        smStream  += (tStream      - smStream)  * kSm;
        smCar     += (tCar         - smCar)     * 0.0012f;
        smHeli    += (tHeli        - smHeli)    * 0.0009f;

        if (smMaster < 0.0002f) {
            out[i] = 0;
            continue;
        }

        float wNoise = nextWhiteNoise();
        float pNoise = nextPinkNoise(wNoise);
        lfoPhase += dt;

        float mix = 0.0f;

        // 1. WIND + RUSTLING MEADOW GRASS ("風" + "草が風になびいて揺れている癒やしの音")
        if (smWind > 0.01f) {
            // Slow organic breathing swell (~6-9s lullaby cadence at night, livelier in strong wind!)
            float gustWave = 0.50f + 0.50f * fastSinA(lfoPhase * (st.isNight ? 0.38f : 0.58f))
                                           * fastSinA(lfoPhase * 0.21f + 1.57f);
            float fc1 = 0.062f + 0.11f * smWind * gustWave;
            windLp1 += fc1 * (pNoise - windLp1);
            windBp1 += (fc1 * 0.52f) * (windLp1 - windBp1);
            float breeze = (windLp1 - windBp1) * (0.48f + 0.62f * gustWave);

            float fc2 = 0.14f + 0.16f * smWind;
            windLp2 += fc2 * (pNoise - windLp2);
            windBp2 += (fc2 * 0.6f) * (windLp2 - windBp2);
            // Keep eerie whistling howl ONLY for real strong wind / typhoon (>0.72); calm nights stay silky & soothing!
            float howl = (windLp2 - windBp2) * fmaxf(0.0f, smWind - 0.72f) * 0.52f;

            // Silky swaying grass rustle (scales strictly with real smWind — zero hiss on calm nights!)
            float hp = wNoise - grassPrev + 0.88f * grassHp;
            grassPrev = wNoise;
            grassHp = hp;
            grassBp += 0.24f * (hp - grassBp);
            float grassWave = 0.38f + 0.62f * (0.5f + 0.5f * fastSinA(lfoPhase * (0.75f + smWind * 1.35f)));
            float grassGain = st.isNight ? 0.055f : 0.075f;
            float grassSound = grassBp * grassWave * smWind * grassGain;

            mix += (breeze + howl) * smWind * (st.isNight ? 0.22f : 0.34f) + grassSound;
        }

        // 2. RAIN & DRIZZLE ("雨・小雨・雷雨・台風の音")
        float rainAmt = fmaxf(smDrizzle * 0.55f, smRain);
        if (rainAmt > 0.005f) {
            rainLp += (0.30f + 0.16f * smStorm) * (pNoise - rainLp);
            float hp = wNoise - rainPrev + 0.86f * rainHp;
            rainPrev = wNoise;
            rainHp = hp;
            float rainBed = rainLp * 0.30f + hp * (0.032f + 0.025f * smRain);
            mix += rainBed * rainAmt;

            uint32_t rnd = nextRandU32();
            if (rainDropEnv < 0.005f && (rnd & 1023) < (uint32_t)(10 + rainAmt * 22)) {
                rainDropEnv = 0.15f + 0.20f * ((float)((rnd >> 10) & 255) / 255.0f);
                rainDropFreq = 1050.0f + (float)((rnd >> 18) % 1300);
                rainDropPhase = 0.0f;
            }
            if (rainDropEnv > 0.002f) {
                rainDropPhase += TWO_PI_F * rainDropFreq * dt;
                mix += fastSinA(rainDropPhase) * rainDropEnv * rainAmt * 0.065f;
                rainDropEnv *= 0.955f;
            }
        }

        // 3. RAIN PATTERING ON UMBRELLA ("傘に雨が当たる音" — cozy resonant taut fabric taps!)
        if (smUmbRain > 0.01f) {
            uint32_t rnd = nextRandU32();
            if (umbDropEnv < 0.01f && (rnd & 511) < (uint32_t)(14 + smUmbRain * 28)) {
                umbDropEnv = 0.32f + 0.42f * ((float)((rnd >> 9) & 255) / 255.0f);
                umbDropFreq = 580.0f + (float)((rnd >> 17) % 680);
                umbDropPhase = 0.0f;
            }
            if (umbDropEnv > 0.003f) {
                umbDropPhase += TWO_PI_F * umbDropFreq * dt;
                float tap = (fastSinA(umbDropPhase) * 0.65f + wNoise * 0.25f) * umbDropEnv;
                mix += tap * smUmbRain * 0.18f;
                umbDropEnv *= 0.925f;
            }
        }

        // 4. NIGHT INSECTS — now handled by real field recordings (PCM_SUZUMUSHI / PCM_CRICKET) in section 6!
        (void)smInsect;
        (void)insectEnvPhase;
        (void)insectPhase1;
        (void)insectPhase2;

        // 5. CLEAR REALISTIC OVERHEAD AIRPLANE FLYBY ("飛行機の通過音" — audible jet roar + turbine Doppler sweep!)
        if (smPlane > 0.004f) {
            // Mid-band jet air-rush tailored for Tab5's speaker (380Hz..1050Hz) + warm low rumble + subtle turbine hum!
            float fcP = 0.11f * planePitch;
            planeLp1 += fcP * (pNoise - planeLp1);
            planeLp2 += (fcP * 0.55f) * (planeLp1 - planeLp2);
            float jetRoar = (planeLp1 - planeLp2 * 0.42f);
            float jetAir  = svfFormant(wNoise, 760.0f * planePitch, 1.35f, planeTurbineLp, planeTurbineBp);
            planePhase += TWO_PI_F * (235.0f * planePitch) * dt;
            float turbine = fastSinA(planePhase) * 0.09f + fastSinA(planePhase * 1.50f) * 0.06f + fastSinA(planePhase * 2.0f) * 0.04f;
            float jet = jetRoar * 0.85f + jetAir * 0.46f + turbine;
            // Keep nighttime aircraft distant & hushed so they never disturb sleep while still flying overhead!
            mix += jet * smPlane * (st.isNight ? 0.18f : 0.54f);
        }

        // 5b. CONTINUOUS UFO YELLOW TRACTOR BEAM ("ういーん…")
        if (smUfoBeam > 0.005f) {
            ufoLfo += dt;
            float wob = fastSinA(ufoLfo * TWO_PI_F * 6.2f) * 34.0f;
            float bf = 290.0f * ufoPitch + wob;
            ufoPhase1 += TWO_PI_F * bf * dt;
            ufoPhase2 += TWO_PI_F * (bf * 1.498f) * dt;
            float beamSig = fastSinA(ufoPhase1) * 0.62f + fastSinA(ufoPhase2) * 0.32f + fastSinA(ufoPhase1 * 2.0f) * 0.06f;
            mix += beamSig * smUfoBeam * 0.22f;
        }

        // 5c. AUTHENTIC REAL BABBLING BROOK FIELD RECORDING ("川のせせらぎ音" — subtle non-repeating flow drift!)
        if (smStream > 0.01f) {
            // Very gentle incommensurate LFO drift (speed 0.965..1.035x + flow swell 0.80..1.14x -> ZERO audible loop!)
            float brookRate = 1.0f + 0.035f * fastSinA(lfoPhase * 0.17f);
            float brookSample = brookPrev + (brookCur - brookPrev) * brookFrac;
            brookFrac += brookRate;
            while (brookFrac >= 1.0f) {
                brookFrac -= 1.0f;
                brookPrev = brookCur;
                if (brookPos >= REAL_CLIPS[PCM_BROOK].sampleCount) {
                    brookPos = 0;
                    brookPred = 0;
                    brookIdx = 0;
                }
                brookCur = decodeNextAdpcmSample(REAL_CLIPS[PCM_BROOK].offset, brookPos++, brookPred, brookIdx);
            }
            float flowDrift = 0.96f + 0.12f * fastSinA(lfoPhase * 0.19f) + 0.07f * fastSinA(lfoPhase * 0.31f + 1.4f);
            float streamGain = (st.isNight ? 0.44f : 0.24f) * flowDrift;
            mix += brookSample * smStream * streamGain;
        }

        // 5d. GENTLE PASSING/PARKING CAR ENGINE PURR
        if (smCar > 0.005f) {
            carLp += 0.08f * (pNoise - carLp);
            carPhase += TWO_PI_F * (76.0f + 22.0f * smCar) * dt;
            float eng = (fastSinA(carPhase) * 0.45f + fastSinA(carPhase * 2.0f) * 0.28f + carLp * 0.55f);
            mix += eng * smCar * (st.isNight ? 0.12f : 0.22f);
        }

        // 5e. AUTHENTIC HELICOPTER OVERHEAD ROTOR CHOP ("バタバタバタ…" main-rotor blade slap + turbine hum!)
        if (smHeli > 0.004f) {
            // 2-blade main rotor chop @ ~13.8Hz modulated by Doppler shift
            heliRotorPhase += TWO_PI_F * (13.8f * heliPitch) * dt;
            if (heliRotorPhase >= TWO_PI_F) heliRotorPhase -= TWO_PI_F;
            float bladeRaw = 0.5f + 0.5f * fastSinA(heliRotorPhase);
            float bladePulse = bladeRaw * bladeRaw * bladeRaw; // Sharp aerodynamic "whop-whop-whop" transient!
            float slapNoise = svfFormant(pNoise * 0.85f + wNoise * 0.35f, (260.0f + 340.0f * bladePulse) * heliPitch, 1.25f, heliLp, heliBp);
            heliTurbPhase += TWO_PI_F * (410.0f * heliPitch) * dt;
            if (heliTurbPhase >= TWO_PI_F) heliTurbPhase -= TWO_PI_F;
            float turbWhine = fastSinA(heliTurbPhase) * 0.08f + fastSinA(heliTurbPhase * 1.5f) * 0.04f;
            float lowThump = fastSinA(heliRotorPhase * 2.0f) * bladePulse * 0.16f;
            float heliSig = slapNoise * (0.28f + 1.05f * bladePulse) + lowThump + turbWhine;
            // Soft distant muffled rotor at night so sleeping/healing ambience stays peaceful!
            mix += heliSig * smHeli * (st.isNight ? 0.20f : 0.62f);
        }

        // 6. ACTIVE POLYPHONIC ONE-SHOT FOLEY & NATURE VOICES
        // Real field recordings play back dry & crystal-clear (they already carry natural outdoor acoustics!);
        // only synthetic foley gets light air presence!
        float realVoiceMix = 0.0f;
        float synthVoiceMix = 0.0f;
        for (int v = 0; v < MAX_VOICES; ++v) {
            if (voices[v].active) {
                bool isReal = (voices[v].sampleId >= 0);
                float vs = renderVoiceSample(voices[v], dt, wNoise);
                if (isReal) realVoiceMix += vs;
                else        synthVoiceMix += vs;
            }
        }
        // Very light natural air presence for synth voices only
        float tap1 = (float)revBuf[(revIdx - 641) & (REV_LEN - 1)] * (1.0f / 16384.0f);
        float tap2 = (float)revBuf[(revIdx - 1283) & (REV_LEN - 1)] * (1.0f / 16384.0f);
        float revOut = tap1 * 0.60f + tap2 * 0.40f;
        revLp += 0.30f * (revOut - revLp);
        float revIn = constrain(synthVoiceMix + revLp * 0.08f, -1.8f, 1.8f);
        revBuf[revIdx] = (int16_t)(revIn * 16384.0f);
        revIdx = (revIdx + 1) & (REV_LEN - 1);

        mix += realVoiceMix + synthVoiceMix + revLp * 0.08f;

        // Warm anti-harshness 1-pole filter (~5.2kHz) + DC blocker + clean headroom soft limiter!
        warmLp += 0.62f * (mix - warmLp);
        float y = warmLp - dcX1 + 0.995f * dcY1;
        dcX1 = warmLp;
        dcY1 = y;
        y *= smMaster;
        // Smooth saturation with generous clean headroom so Tab5's built-in speaker stays warm & distortion-free!
        float sat = y / (1.0f + fabsf(y) * 0.72f);
        int32_t s16 = (int32_t)(sat * 19500.0f);
        if (s16 > 28000) s16 = 28000;
        else if (s16 < -28000) s16 = -28000;
        out[i] = (int16_t)s16;
    }
}

void SoundEngine::audioTaskLoop() {
    while (true) {
        bool en = enabledAtom.load(std::memory_order_relaxed) && (volumeAtom.load(std::memory_order_relaxed) > 0);
        if (!en && smMaster < 0.001f) {
            if (M5.Speaker.isPlaying(0)) {
                M5.Speaker.stop(0);
            }
            vTaskDelay(pdMS_TO_TICKS(40));
            continue;
        }

        // Keep BOTH M5Unified channel slots continuously filled (ZERO gap clicks or underruns!)
        while (M5.Speaker.isPlaying(0) < 2) {
            int16_t* buf = pcmBuf[curBufIdx];
            renderChunk(buf, CHUNK_SAMPLES);
            if (!M5.Speaker.playRaw(buf, CHUNK_SAMPLES, SAMPLE_RATE, false, 1, 0, false)) {
                break;
            }
            curBufIdx = (curBufIdx + 1) % NUM_BUFS;
        }
        vTaskDelay(pdMS_TO_TICKS(8));
    }
}
