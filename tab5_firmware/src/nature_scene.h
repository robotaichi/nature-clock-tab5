#pragma once
#include <Arduino.h>
#include <vector>
#include "config.h"
#include "sound_engine.h"

enum AnimalType : uint8_t {
    ANIMAL_CAT = 0,
    ANIMAL_TANUKI = 1,
    ANIMAL_FOX = 2,
    ANIMAL_DOG = 3,
    ANIMAL_SHEEP = 4,
    ANIMAL_GOAT = 5,
    ANIMAL_HORSE = 6,
    ANIMAL_CHICKEN = 7,
    ANIMAL_CHICK = 8,
    ANIMAL_BEAR = 9,
    ANIMAL_SQUIRREL = 10,
    ANIMAL_TYPE_COUNT = 11
};
enum CatColor   : uint8_t { CAT_WHITE = 0, CAT_BLACK = 1, CAT_CALICO = 2 };

enum InsectType : uint8_t {
    INSECT_BUTTERFLY = 0,
    INSECT_LADYBUG,
    INSECT_BEETLE,
    INSECT_STAG,
    INSECT_CICADA,
    INSECT_GRASSHOPPER,
    INSECT_CRICKET,
    INSECT_SUZUMUSHI
};

enum ResidentAction : uint8_t {
    RES_ACT_WALK_L = 0, RES_ACT_WALK_R, RES_ACT_JUMP, RES_ACT_EXERCISE,
    RES_ACT_KISS_LEFT, RES_ACT_KISS_RIGHT,
    RES_ACT_ROPE_TURN_L, RES_ACT_ROPE_TURN_R, RES_ACT_ROPE_JUMP,
    RES_ACT_TAG_PLAY, RES_ACT_BUILD_SNOWMAN, RES_ACT_UFO_WATCH,
    RES_ACT_WATCH_FIREWORKS, RES_ACT_RADIO_TAISO
};
enum ResidentRole : uint8_t { ROLE_NONE = 0, ROLE_LEADER, ROLE_FOLLOWER };
enum ResidentStyle : uint8_t { STYLE_DAD = 0, STYLE_MOM = 1, STYLE_CHILD = 2 };

struct StarEnt {
    float ix, iy, sz, baseA, sp, tm;
    bool isBright;
};

struct CloudPuff {
    float ox, oy;
    float rx, ry;
    float density;
    float warp;
};

struct CloudEnt {
    float x, y, speed, scale, opacity;
    uint8_t puffCount = 0;
    uint8_t cloudStyle = 1; // 0=wispy cirrus, 1=asymmetric cumulus, 2=sprawling stratus, 3=storm
    CloudPuff puffs[12];
    bool isHeart = false;
    bool isDark = false;
    bool alive = true;
};

struct ContrailEnt {
    float x, y, age, maxAge, size;
    bool alive = true;
};

struct AirplaneEnt {
    float x, y, speed, contrailTimer;
    int8_t direction;
    bool hasContrail;
    bool isNightPlane;
    bool alive = true;
};

struct CircleSkywritingEnt {
    float centerX, centerY, radius;
    float px, py, angle;
    float circleT, speed;
    float contrailAccum;
    uint8_t phase;
    bool alive = true;
};

struct BirdEnt {
    float x, y, vy, cruiseY;
    float speed, delay;
    float wingPhase, flapFreq;
    float glideTimer, glideBlend;
    float scale;
    uint8_t species; // 0=swallow, 1=gull/white bird, 2=migratory goose
    bool isNight;
    bool visible = false;
    bool alive = true;
};

struct ShootingStarEnt {
    float x, y, len, speed, angle;
    bool alive = true;
};

struct MeteorShowerEnt {
    float duration, spawnTimer;
    bool alive = true;
};

struct FireflyEnt {
    float x, y, vx, vy, r, life, maxLife, noiseOffset;
    bool alive = true;
};

struct LightningEnt {
    float life, startX;
    struct Pt { float x, y; };
    std::vector<Pt> points;
    bool alive = true;
};

struct FireworkParticle {
    float x, y, vx, vy, life, maxLife;
};

struct FireworkEnt {
    float x, y, targetY, speed;
    uint16_t color565;
    uint8_t cr, cg, cb;
    bool exploding = false;
    std::vector<FireworkParticle> particles;
    bool alive = true;
};

struct FireworksDisplayEnt {
    float duration, timer, nextLaunch;
    bool alive = true;
};

struct GroundAnimalEnt {
    AnimalType type;
    CatColor catColor;
    uint8_t variant = 0;     // Coat color variant for dog, horse, chicken, etc.
    bool isFemale = false;   // Male/Female pairing for affectionate nuzzling!
    bool isBaby = false;     // Baby/child animal (smaller, playful with other babies!)
    uint32_t entityId = 0;
    uint32_t followId = 0;   // Parent/leader ID for family/herd trailing
    uint32_t mateId = 0;     // Bonded mate or sibling playmate ID
    float followOffset = 0.0f;
    float nuzzleTimer = 0.0f;    // >0: rubbing cheeks affectionately + floating hearts!
    float nuzzleCooldown = 0.0f;
    float heartTimer = 0.0f;
    int8_t direction;
    float faceDir = 1.0f;    // Smooth -1..+1 horizontal turn interpolation!
    float scale, x, y, baseSpeed, animTime;
    float walkBlend = 1.0f;  // Smooth 0=standing .. 1=walking so legs plant naturally!
    float tailPhase = 0.0f;
    uint8_t actionState;     // 0: walk, 1: stop, 2: turn, 3: nuzzle/play!
    float actionTimer;
    bool alive = true;
};

struct OwlEnt {
    bool active = false;
    bool isFlying = false;
    float x = 0, y = 0, vx = 0, vy = 0;
    float scale = 1.0f;
    float wingPhase = 0.0f;
    float life = 0.0f, maxLife = 22.0f;
    float blinkTimer = 3.0f;
    float headTurn = 0.0f;
    float hootTimer = 1.5f;
};

struct InsectEnt {
    InsectType type = INSECT_BUTTERFLY;
    float x = 0, y = 0, vx = 0, vy = 0, baseY = 0;
    float phase = 0.0f, life = 0.0f, maxLife = 16.0f;
    float hopTimer = 0.0f, chirpTimer = 0.0f, scale = 1.0f;
    int8_t dir = 1;
    uint8_t colorIdx = 0;
    uint8_t state = 0; // 0: moving/flying, 1: perched/resting, 2: hopping
    bool alive = true;
};

struct UfoEventState {
    bool active = false;
    bool isAbductionScare = false; // true = lifts human slightly in yellow beam then safely lets go!
    uint8_t phase = 0; // 0:approach, 1:human exits(?), 2:beam down/lift, 3:play/recover, 4:beam up, 5:zoom away
    float x = 0, y = 0;
    float hoverX = 0, hoverY = 0;
    float tilt = 0.0f;
    float lightPhase = 0.0f;
    float phaseTimer = 0.0f;
    float beamAlpha = 0.0f;
    float beamFlicker = 1.0f;
    float alienX = 0, alienY = 0;
    float alienAlpha = 0.0f;
    float alienJumpY = 0.0f;
    float humanLiftY = 0.0f;
    bool humanQuestionMark = false;
    bool humanExclaimMark = false;
};

struct SnowmanState {
    bool active = false;
    uint8_t stage = 0;          // 0:walking to start, 1:rolling snowballs, 2:lifting head onto base, 3:decorating, 4:complete & melting
    float x = 0, y = 0;         // Final snowman base position
    float scale = 1.0f;
    float botX = 0, botR = 0, botRollAng = 0;
    float headX = 0, headY = 0, headR = 0, headRollAng = 0;
    float stageT = 0.0f;        // 0..1 progress within current stage
    float buildProgress = 0.0f; // 0..1 overall (1.0 when stage==4)
    float meltProgress = 0.0f;  // 0..1 gradual natural melting over time (never vanishes abruptly!)
    uint8_t scarfColorIdx = 0;
};

struct LoveEffectEnt {
    float x, y, age, maxAge;
    float baseScale = 1.0f;
    float swayPhase = 0.0f;
    bool alive = true;
};

struct PrecipEnt {
    WeatherType type;
    float x, y, speedX, speedY, size, osc;
    bool alive = true;
};

enum ParticleKind : uint8_t {
    PARTICLE_SAKURA     = 0,
    PARTICLE_LEAF       = 1,
    PARTICLE_SNOW_CLUMP = 2,
    PARTICLE_SNOW_DUST  = 3
};

// Seasonal fluttering petals, rocking falling leaves, and shedding snow clumps from tree & roof!
struct SeasonalParticle {
    float x, y, vx, vy, phase, rotSpeed, size;
    float groundY = 9999.0f; // Exact natural landing ground plane (tree base / house eave ground!)
    float life = 0.0f;
    float maxLife = 12.0f;
    ParticleKind kind = PARTICLE_SAKURA;
    uint8_t colorIdx = 0; // 0..2
    bool alive = true;
};

struct ResidentEnt {
    bool isChild;
    ResidentStyle style = STYLE_DAD;
    ResidentAction action;
    ResidentRole role;
    int partnerIdx = -1;
    float scale;
    float x, y, baseY;
    float doorStepX, insideX, targetX;
    uint8_t state = 0;       // 0:wait/door, 1:exit door, 3:walk out, 4:act/pause, 5:walk home, 10:wave, 6:door open, 7:enter door
    float exitDelay = 0.0f;  // Staggered doorway exit so people never pop out stacked!
    float timer = 0;
    float animCycle = 0;
    float walkBlend = 0.0f;  // Smooth 0=standing .. 1=walking (no snapping legs!)
    float faceDir = -1.0f;   // Smooth -1(left)..+1(right) turn interpolation!
    float waveTimer = 0;
    float kissLean = 0.0f;
    float loveTimer = 0.0f;
    float handHoldingDist = 18.0f;
    bool isVisible = false;
    bool facingLeft = true;
    bool wantsToWave = false;
    bool loveSpawned = false;
    bool umbrellaOpenedSfx = false;
    bool isChaser = false;   // For おにごっこ (Tag): true = 鬼 (chaser), false = 逃げる (runner)
    float tagCooldown = 0.0f;
    float runSpeedMul = 1.0f;
    bool alive = true;
};

struct HouseState {
    float x = SCENE_W * 0.72f;
    float y = SCENE_H * 0.62f;
    float scale = 0.4f;
    float doorOpen = 0.0f;
    bool prevDoorWantOpen = false;
    float silhouetteTimer = 0.0f;
    uint8_t silhouetteType = 0;
    bool isLightsOn = false;
    float bedTime = 22.5f;
    float wakeTime = 5.0f;
    float ropePhase = 0.0f;      // Shared jump-rope revolution angle!
    bool ropeActive = false;     // True while Mom & Dad are turning the rope for Child!
    float tagSparkleTimer = 0.0f;
    float tagSparkleX = 0.0f, tagSparkleY = 0.0f;
    bool taisoActive = false;    // True while whole family performs morning Radio Taiso in sync!
    float taisoTime = 0.0f;      // Elapsed Radio Taiso routine time (0..16.2s)
    float taisoRadioX = 0.0f;    // Ground position of cute portable morning radio
    int taisoLastCue = -1;       // Last 4-sec piano music phrase index triggered
    int lastMorningTaisoDay = -1;// Tracks daily automatic 6:30am Radio Taiso bonus
    std::vector<ResidentEnt> residents;
};

struct ConstellationState {
    bool active = false;
    int zodiacIdx = 0;
    float baseX = 0, baseY = 0, scale = 1.0f;
    uint8_t state = 0;
    float alpha = 0.0f;
    float timer = 0.0f;
};

struct AuroraState {
    bool active = false;
    float time = 0.0f;
    float duration = 50.0f;
};

struct RainbowState {
    bool active = false;
    float timer = 0.0f;
    float duration = 20.0f;
    float alpha = 0.0f;
    float cy = SCENE_H + 25.0f;
};

struct GrassBlade {
    float x;
    float baseH;
    float staticLean;
};

class NatureScene {
public:
    void init(int w, int h);
    void setSoundEngine(SoundEngine* snd) { sound = snd; }
    void fillAudioState(AmbientAudioState& out) const;
    void update(float dt, float hourFloat, int month1Based, int dayOfMonth,
                SeasonType seasonSetting, bool southernHemisphere);
    void draw(uint16_t* fb);

    // Weather & Season controls
    void setWeather(WeatherType type, bool fromRealApi = false);
    WeatherType getWeather() const { return weather; }
    void setRealWindSpeedKmh(float kmh);
    void triggerWindGust(float strength = 1.65f);
    void setRealTemperatureC(float tempC) { realTempC = tempC; hasRealTemp = true; }
    float getEffectiveTempC() const;
    void setSnowLevel(float lv) { snowLevel = constrain(lv, 0.0f, 1.0f); }
    float getSnowLevel() const { return snowLevel; }
    SeasonType getActiveSeason() const { return activeSeason; }
    void restoreNormalState(bool hasRealWeather, WeatherType realW, float realWindKmh, float realTempC);

    // Event triggers (random events & Debug Mode)
    void spawnFireworksDisplay();
    void spawnRainbow();
    void spawnMeteorShower();
    void spawnCloud(bool forceHeart, bool dark = false);
    void spawnBirds(int countOverride, int pattern);
    void spawnCircleSkywriting();
    void spawnAirplane();
    void spawnNightAirplane();
    void spawnShootingStar();
    void spawnAurora();
    void spawnFireflies(int count);
    void spawnLightning();
    void spawnConstellation(int month1Based, int dayOfMonth, int forceIdx = -1);
    void spawnGroundAnimal(int typeOverride = -1);
    void spawnAnimalFamily(int typeOverride = -1);
    void spawnAnimalPair(int typeOverride = -1);
    void spawnOwl(int modeOverride = -1); // -1:random, 0:perched on tree, 1:flying
    void spawnInsect(int typeOverride = -1);
    void spawnUfoEvent(bool abductionScare = false);
    void spawnFamilySnowman();
    void spawnHouseGroup(const char* type);
    void spawnCoupleKiss();
    void spawnFamilyJumpRope();
    void spawnFamilyTag();
    void spawnFamilyWatchFireworks();
    void spawnFamilyRadioTaiso();
    void triggerWindowSilhouette();
    void clearAllEvents();

    bool hasLivelyAnimations() const;
    int getTotalEntityCount() const;

private:
    int W = SCENE_W;
    int H = SCENE_H;
    float S = 0.5f;

    struct TerrainSpan {
        uint16_t x0;
        uint16_t x1;
        uint8_t layer;
    };
    int16_t hillBackY[SCREEN_W];
    int16_t hillFrontY[SCREEN_W];
    int16_t mtn1Y[SCREEN_W];
    int16_t mtn2Y[SCREEN_W];
    int firstFullTerrainY = SCREEN_H;
    int firstTerrainY = SCREEN_H;
    std::vector<TerrainSpan> terrainSpans[SCREEN_H];
    uint16_t skyLut[SCREEN_H];
    std::vector<GrassBlade> grassBlades;
    float sinLut[1024];

    struct TreeSpan { int16_t y, x0, x1; bool isTrunk; uint8_t shade; uint8_t snowZone; };
    std::vector<TreeSpan> treeSpans;
    int treeBaseY = 0, treeTopY = 0;
    float snowShedTimer = 2.0f;
    float windGustBoost = 0.0f;
    void precomputeTree(float x, float y, float scale);
    inline float fastSin(float rad) const {
        int idx = (int)(rad * (1024.0f / 6.2831853f)) & 1023;
        return sinLut[idx];
    }

    // World & weather/season state
    float currentHourFloat = 12.0f;
    int curMonth = 12, curDay = 23;
    SeasonType activeSeason = SEASON_WINTER;
    bool weatherLockedByRealApi = false;

    float nightBlend = 0.0f;
    float cloudyBlend = 0.0f;
    float rainSkyBlend = 0.0f;
    float stormSkyBlend = 0.0f;
    float fogBlend = 0.0f;
    float fogScroll = 0.0f;

    float windOffset = 0.0f;
    float currentWindSpeed = 0.25f;
    float targetWindSpeed = 0.25f;
    float realWindOverride = -1.0f; // >= 0 when set by real weather API
    float realTempC = 18.0f;
    bool hasRealTemp = false;
    float snowLevel = 0.0f;
    float randomEventTimer = 0.0f;
    float ufoCooldown = 1800.0f;       // Grace period after boot so ultra-rare UFO never pops immediately!
    float auroraCooldown = 1200.0f;    // Grace period after boot
    float meteorCooldown = 900.0f;     // Grace period after boot
    float fireworksCooldown = 600.0f;  // Grace period after boot
    float seasonalSpawnTimer = 0.0f;
    WeatherType weather = WEATHER_CLEAR;

    float moonRadius = 18.0f;
    float moonPhase = 0.25f;
    SoundEngine* sound = nullptr;

    // Entities
    std::vector<StarEnt> stars;
    HouseState house;
    ConstellationState constellation;
    AuroraState aurora;
    RainbowState rainbow;

    std::vector<CloudEnt> clouds;
    std::vector<ContrailEnt> contrails;
    std::vector<AirplaneEnt> airplanes;
    std::vector<CircleSkywritingEnt> skywritings;
    std::vector<BirdEnt> birds;
    std::vector<ShootingStarEnt> shootingStars;
    std::vector<MeteorShowerEnt> meteorShowers;
    std::vector<FireflyEnt> fireflies;
    std::vector<LightningEnt> lightnings;
    std::vector<FireworksDisplayEnt> fireworkDisplays;
    std::vector<FireworkEnt> fireworks;
    std::vector<GroundAnimalEnt> animals;
    std::vector<LoveEffectEnt> loveEffects;
    std::vector<PrecipEnt> precipitations;
    std::vector<SeasonalParticle> seasonalParticles;
    std::vector<InsectEnt> insects;
    OwlEnt owl;
    UfoEventState ufo;
    SnowmanState snowman;
    uint32_t nextAnimalId = 1;
    float snowPatSfxTimer = 0.0f;

    static float frand(float a = 0.0f, float b = 1.0f);
    static SeasonType computeSeasonFromDate(int month1Based, bool southern);
    bool isWetWeather() const {
        return weather == WEATHER_DRIZZLE || weather == WEATHER_RAIN ||
               weather == WEATHER_SNOW || weather == WEATHER_THUNDERSTORM ||
               weather == WEATHER_TYPHOON;
    }
    bool isSevereWeather() const {
        return weather == WEATHER_THUNDERSTORM || weather == WEATHER_TYPHOON;
    }

    void precomputeTerrain();
    void checkRandomEvents();
    void getCelestialPosition(float hF, float rRatio, float timeOffset, float& ox, float& oy, bool& vis) const;
    void updateSkyLut(float hF);
    void updateHouse(float dt, bool isNight);
    void updateSeasonalParticles(float dt);
    void updateWildlifeAndSpecials(float dt, bool isNight);
    void spawnRandomResidents();
    void playAnimalVoice(AnimalType type, float gain = 0.72f);
    AnimalType pickSeasonalAnimal(bool isNight) const;

    // Draw layers
    void drawSky(uint16_t* fb);
    void drawStars(uint16_t* fb, float hF, float starAlpha);
    void drawConstellation(uint16_t* fb);
    void drawAurora(uint16_t* fb);
    void drawSun(uint16_t* fb, float hF, float visAlpha);
    void drawMoon(uint16_t* fb, float hF, float visAlpha);
    void drawRainbow(uint16_t* fb);
    void drawFireworks(uint16_t* fb);
    void drawTerrain(uint16_t* fb);
    void drawFogLayers(uint16_t* fb, bool foregroundPass);
    void drawHouse(uint16_t* fb, bool isNight);
    void drawTree(uint16_t* fb);
    void drawSnowman(uint16_t* fb);
    void drawResidents(uint16_t* fb);
    void drawForegroundGrass(uint16_t* fb);
    void drawPlaneSprite(uint16_t* fb, float x, float y, float angle, bool flipX, bool isNightPlane);
    void drawCloud(uint16_t* fb, const CloudEnt& c);
    void drawBird(uint16_t* fb, const BirdEnt& b);
    void drawOwl(uint16_t* fb);
    void drawInsects(uint16_t* fb);
    void drawUfoAndAlien(uint16_t* fb);
    void drawEntities(uint16_t* fb);
    void drawGroundAnimal(uint16_t* fb, const GroundAnimalEnt& a);
    void drawNewGroundAnimal(uint16_t* fb, const GroundAnimalEnt& a);
    void drawSeasonalParticles(uint16_t* fb, bool snowLayerOnly = false);
    void drawPrecipitations(uint16_t* fb);
};
