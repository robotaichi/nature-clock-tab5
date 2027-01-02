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
    ANIMAL_RABBIT = 11,
    ANIMAL_TYPE_COUNT = 12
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
    INSECT_SUZUMUSHI,
    INSECT_DRAGONFLY,      // 夏トンボ (シオカラトンボ / オニヤンマ / ギンヤンマ)
    INSECT_RED_DRAGONFLY   // 赤とんぼ (秋のアキアカネ!)
};

enum ResidentAction : uint8_t {
    RES_ACT_WALK_L = 0, RES_ACT_WALK_R, RES_ACT_JUMP, RES_ACT_EXERCISE,
    RES_ACT_KISS_LEFT, RES_ACT_KISS_RIGHT,
    RES_ACT_ROPE_TURN_L, RES_ACT_ROPE_TURN_R, RES_ACT_ROPE_JUMP,
    RES_ACT_TAG_PLAY, RES_ACT_BUILD_SNOWMAN, RES_ACT_UFO_WATCH,
    RES_ACT_WATCH_FIREWORKS, RES_ACT_RADIO_TAISO,
    RES_ACT_PUDDLE_SPLASH, RES_ACT_VALENTINE, RES_ACT_HANAMI,
    RES_ACT_OTSUKIMI, RES_ACT_FISHING, RES_ACT_STONE_SKIP, RES_ACT_DUCK_PRANK, RES_ACT_POND_WATCH, RES_ACT_DOG_WALK, RES_ACT_FRISBEE, RES_ACT_DOG_TRICKS, RES_ACT_DECOR_TASK, RES_ACT_CAT_DOOR, RES_ACT_FEEDING, RES_ACT_BUG_CATCH
};

enum HouseDecorType : uint8_t {
    DECOR_NONE = 0,
    DECOR_SUMMER_FURIN,
    DECOR_HALLOWEEN,
    DECOR_CHRISTMAS,
    DECOR_NEWYEAR_KADOMATSU
};

enum BirdSpecies : uint8_t {
    BIRD_SPARROW = 0, // スズメ (Main!)
    BIRD_CROW    = 1, // カラス (Main!)
    BIRD_UGUISU  = 2, // ウグイス (ホーホケキョ!)
    BIRD_SWAN    = 3, // 白鳥 (Rare!)
    BIRD_PIGEON  = 4  // ハト (人懐っこい！人が近づいても逃げない)
};

enum SeasonalFestivalType : uint8_t {
    FEST_NONE      = 0,
    FEST_VALENTINE = 1, // 2/14 バレンタインデー
    FEST_HANAMI    = 2, // 3/25-4/15 花見
    FEST_KOINOBORI = 3, // 4/25-5/5 こいのぼり
    FEST_TANABATA  = 4, // 7/1-7/7 七夕
    FEST_HALLOWEEN = 5  // 10/25-10/31 ハロウィン
};
enum ResidentRole : uint8_t { ROLE_NONE = 0, ROLE_LEADER, ROLE_FOLLOWER };
enum ResidentStyle : uint8_t { STYLE_DAD = 0, STYLE_MOM = 1, STYLE_CHILD = 2 };

struct StarEnt {
    float ix, iy, sz, baseA, sp, tm;
    uint16_t color;
    uint8_t r8, g8, b8;
    uint8_t magClass; // 0: faint 4-5mag, 1: 2-3mag, 2: brilliant 1st-mag star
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
    uint8_t species; // BirdSpecies: 0=sparrow, 1=crow, 2=uguisu, 3=swan, 4=pigeon
    uint8_t flightState = 0; // 0:flying across, 1:descending to land, 2:landed/foraging/perched/swimming, 3:taking off!
    uint8_t landMode = 0;    // 0:meadow foraging, 1:perched on center pond rock, 2:drinking at pond shore, 3:swan swimming on pond!
    float landX = 0.0f, landY = 0.0f;
    float drinkPhase = 0.0f;
    bool isNight;
    bool visible = false;
    bool isForaging = false;   // True while landed & walking/hopping on lawn
    bool startled = false;
    float forageTimer = 0.0f;
    float callTimer = 0.0f;
    float startleIconTimer = 0.0f;
    float friendlyHeartTimer = 0.0f;
    // Per-bird independent kinematics & ground personality (ZERO synchronized clone movement!)
    float indivPhase = 0.0f;
    float indivWaveFreq = 0.0052f;
    float indivWaveAmp = 24.0f;
    float glidePeriod = 1.05f;
    float groundActTimer = 1.5f;
    float hopSpeedMul = 1.0f;
    float groundVy = 0.0f;
    uint8_t groundAct = 0; // 0:hopping/strolling, 1:paused looking around, 2:pecking grass seeds!
    bool alive = true;
};

struct PuddleEnt {
    float x, y, rx, ry;
    float rippleT = 0.0f;
    float ripplePhase = 0.0f;
};

struct ShootingStarEnt {
    float x, y, len, speed, angle;
    bool alive = true;
    uint8_t colorIdx = 0; // 0:white, 1:warm gold, 2:cyan-ice, 3:rose-gold
    float thickness = 2.2f;
};

struct MeteorShowerEnt {
    float duration, spawnTimer;
    bool alive = true;
    float radiantAngle = 0.58f; // Shared parallel meteor-shower radiant angle!
};

struct HelicopterEnt {
    float x, y, speed, rotorPhase, blinkPhase;
    int8_t direction;
    uint8_t colorIdx; // 0:rescue red-white, 1:sky blue-white, 2:forest green
    bool isNightHeli;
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
    bool nuzzleTouching = false; // true ONLY once physically cheek-to-cheek with mate (hearts & rubbing wait for real contact!)
    float heartTimer = 0.0f;
    int8_t direction;
    float faceDir = 1.0f;    // Smooth -1..+1 horizontal turn interpolation!
    float baseScale = 1.2f;  // Unscaled species base size (depth scaling applied dynamically!)
    float scale, x, y, baseSpeed, animTime;
    float targetY = 0.0f;    // 2.5D depth wandering target Y!
    float vy = 0.0f;
    float depthTimer = 2.0f;
    float fleeTimer = 0.0f;  // >0: startled by human or predator -> runs away quickly!
    float petTimer = 0.0f;   // >0: being petted ("なでなで") happily by a human!
    float tussleTimer = 0.0f;// >0: brief wildlife scuffle/warning spark!
    float startleIconTimer = 0.0f;
    bool isShy = false;      // Shy wildlife flees from humans; friendly animals enjoy petting!
    float walkBlend = 1.0f;  // Smooth 0=standing .. 1=walking so legs plant naturally!
    float tailPhase = 0.0f;
    float drinkTimer = 0.0f;    // >0: sipping water at pond edge with ripples!
    float drinkCooldown = 0.0f;
    uint8_t actionState;     // 0: walk, 1: stop, 2: turn, 3: nuzzle/play, 4: flee, 5: being petted, 6: chase/tussle, 7: drinking water!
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
    PARTICLE_SNOW_DUST  = 3,
    PARTICLE_WATER_DROP = 4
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
    int8_t originRoom = 0;   // 1:1F L, 2:1F R, 3:2F L, 4:2F R (ensures doorway entry/exit matches exact indoor room side!)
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
    // Porch umbrella-folding routine (close -> shake water -> wrap strap -> enter!)
    uint8_t umbPhase = 0;    // 0:open/normal, 1:closing, 2:shaking water, 3:strapping, 4:closed & strapped
    float umbOpenAmt = 1.0f; // 1.0=open canopy .. 0.0=neatly folded
    float umbTimer = 0.0f;
    float umbShakePhase = 0.0f;
    float umbStrapProg = 0.0f;
    uint8_t umbShakeCount = 0;
    // Human-animal petting, puddle splash, sky gazing & seasonal festival props
    uint32_t petTargetAnimalId = 0;
    float petTimer = 0.0f;
    float splashTimer = 0.0f;
    float gazeUpTimer = 0.0f;
    bool isWitchHat = false;
    bool hasChocoBox = false;
    bool chocoGiven = false;
    bool alive = true;
};

struct SantaSparkle {
    float x, y, vx, vy, life, maxLife, size;
    uint16_t col;
};

struct SantaEventState {
    bool active = false;
    uint8_t phase = 0; // 0:fly-in, 1:land, 2:to chimney, 3:descend, 4:place gifts, 5:climb up, 6:board, 7:fly away
    float timer = 0.0f;
    float sleighX = 0.0f, sleighY = 0.0f;
    float sleighAngle = 0.0f;
    float santaX = 0.0f, santaY = 0.0f;
    float santaClipY = 9999.0f;
    bool santaVisible = false;
    bool santaInHouse = false;
    bool giftSackFull = true;
    float reindeerPhase = 0.0f;
    float bellTimer = 0.0f;
    float sparkleAccum = 0.0f;
    std::vector<SantaSparkle> sparkles;
};

struct SnowLoadZone {
    float load = 0.0f;      // 0..1 accumulated snow weight
    float capacity = 0.90f; // Gravity overload threshold
    float sag = 0.0f;       // Current elastic vertical droop (px)
    float sagVel = 0.0f;    // Elastic spring velocity
    float offX = 0.0f;
    float offY = 0.0f;
    bool isRoof = false;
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
    int lastMorningTaisoDay = -1;// Tracks daily automatic 6:30am Radio Taiso (strictly 1x/day!)
    int lastSnowmanDay = -1;     // Max 1 snowman build per snowy day
    int lastValentineDay = -1;
    int lastHanamiDay = -1;
    uint8_t upstairsSilType = 0; // 2nd-floor bedroom silhouette type
    float upstairsSilTimer = 0.0f;
    // Specific recognizable everyday indoor silhouette activities!
    uint8_t sil1FActivityL = 0;  // 0:reading book, 1:sipping hot mug, 2:family dinner/chat
    uint8_t sil1FActivityR = 0;  // 0:cooking/stirring pot, 1:reading, 2:cozy stretch
    uint8_t sil2FActivityL = 0;  // 0:desk study/writing, 1:reading book
    uint8_t sil2FActivityR = 0;  // 0:sipping tea, 1:stretching before bed/morning
    // 2nd-floor full-width balcony visitor state!
    bool balconyActive = false;
    uint8_t balconyPhase = 0;    // 0:open door, 1:walk out, 2:enjoy view/stretch/mug/wave, 3:walk back, 4:close door
    ResidentStyle balconyStyle = STYLE_MOM;
    uint8_t balconyActivity = 0; // 0:gazing at sky/stars, 1:morning stretch, 2:warm mug, 3:waving!
    float balconyX = 0.0f;       // horizontal offset from house.x (in house.scale units)
    float balconyTargetX = 0.0f;
    float balconyDoorOpen = 0.0f;
    float balconyTimer = 0.0f;
    float balconyAnimT = 0.0f;
    // 2nd-floor Sunny Futon & Laundry Drying Event (ONLY on sunny dry days; rushes in if rain starts!)
    uint8_t laundryState = 0;    // 0:none, 1:hanging out, 2:drying in sun, 3:bringing inside
    uint8_t laundryType = 0;     // 0:futon, 1:laundry clothes, 2:both futon + laundry!
    float laundryProgress = 0.0f;// 0..1 hang/gather progress
    float laundryDryTimer = 0.0f;// remaining sun-drying time
    int lastLaundryDay = -1;
    // Interactive front-door knock (2 consecutive knocks -> resident comes out!)
    uint8_t doorKnockCount = 0;
    float doorKnockWindow = 0.0f;
    float doorKnockFxTimer = 0.0f;
    // Animated Window Curtains (auto-close at dusk for privacy, open in morning; open=room+people visible, closed=glow+true-shape silhouette only!)
    float curtainCloseAmt = 0.0f;    // 0.0=fully open .. 1.0=fully closed
    float curtainTarget = 0.0f;      // 0.0 or 1.0
    int8_t curtainDebugMode = -1;    // -1:auto by daylight/dusk, 0:force open, 1:force closed
    // Living-Room TV controlled physically by a human aiming a TV remote control!
    bool tvPowerOn = false;          // false = pure matte black screen; true = animated TV broadcast picture
    uint8_t tvRemoteState = 0;       // 0:idle, 1:pointing remote to turn ON, 2:pointing remote to turn OFF, 3:channel change
    float tvRemoteTimer = 0.0f;      // 0..1.25s remote-pointing animation (switches state at 0.58s with IR blink!)
    float tvIdleTimer = 0.0f;        // Pause before picking up remote / watching duration before channel switch or power off
    float tvBroadcastTime = 0.0f;    // Continuous broadcast picture clock
    uint8_t tvChannel = 0;           // 0:Nature landscape, 1:News/Weather, 2:Sports/Soccer, 3:Night Show/Fireworks
    bool tvDebugForceOff = false;    // Keeps TV off briefly after remote power-off before viewer turns it back on
    bool christmasPresentsPlaced = false;
    bool christmasMorningActive = false;
    bool christmasMorningDebug = false;
    float christmasMorningTime = 0.0f;
    int santaVisitedDay = -1;

    // Smooth per-member indoor walker (ZERO teleportation between door, hallway, stairs, 1F & 2F rooms!)
    struct IndoorMemberPos {
        int8_t curRoom = 0;       // 0=outside/hallway/stairs, 1=1F L, 2=1F R, 3=2F L, 4=2F R
        float roomX = 0.50f;      // 0..1 inside current window (Left wins: hallway=1.04; Right wins: hallway=-0.04)
        float travelTimer = 0.0f; // Realistic hallway (2-3s) or stair (3.8-4.8s) walk time between rooms/door
        float walkAnim = 0.0f;    // Walking bob phase inside room
        float faceDir = 1.0f;     // Facing direction (-1 left / +1 right)
        bool isWalking = false;   // True while walking across the room window
    };
    IndoorMemberPos indoor[3];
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

struct EclipseState {
    bool active = false;
    bool isLunar = false;  // false = Total Solar Eclipse (+ Diamond Ring!), true = Total Lunar Eclipse (Blood Moon!)
    float progress = 0.0f; // 0.0 -> 1.0 (totality ~ 0.41 .. 0.59)
    float duration = 68.0f;
    float twinklePhase = 0.0f;
};

struct GrassBlade {
    float x;
    float baseH;
    float staticLean;
};

// Left-meadow Pond / Brook & Aquatic Life (Ducks, Koi, Turtle, Rain Frogs & Snails!)
struct DuckEnt {
    float x = 0, y = 0, vx = 0, targetX = 0;
    float bobPhase = 0, dipTimer = 0, dipProgress = 0;
    float scareTimer = 0.0f, homeX = 0.0f, homeY = 0.0f;
    int8_t dir = 1;
    bool isDuckling = false;
};

struct KoiEnt {
    float x = 0, y = 0, vx = 0, vy = 0, swimPhase = 0, scale = 1.0f;
    uint8_t colorIdx = 0; // 0:Kohaku red-white, 1:Gold Yamabuki, 2:Sanke tricolor, 3:Orange-black
};

struct TurtleEnt {
    bool visible = false;
    uint8_t state = 0; // 0:hidden underwater, 1:climbing rock, 2:sun-basking on rock, 3:swimming across pond
    float x = 0, y = 0, targetX = 0, timer = 18.0f, animT = 0;
    int8_t dir = 1;
};

struct RainCritterEnt {
    bool alive = false;
    bool isSnail = false; // false=Frog, true=Snail
    bool leaving = false; // true = hopping back into pond (frog) or crawling into tall grass edge (snail) — NEVER pop-vanish!
    float x = 0, y = 0, baseY = 0, vx = 0, hopPhase = 0, hopTimer = 0, life = 0, maxLife = 35.0f;
    float fadeAlpha = 0.0f; // Smooth emergence & hiding transition
    int8_t dir = 1;
    uint8_t colorIdx = 0;
};

// Exact drawn nose/cheek X reach from animal center (a.x) at its live scale -> ensures 100% physical cheek-to-cheek nuzzle contact!
static inline float animalNoseReach(AnimalType t, float scale) {
    switch (t) {
        case ANIMAL_CAT:      return 13.0f * scale;
        case ANIMAL_TANUKI:   return 15.5f * scale;
        case ANIMAL_FOX:      return 16.2f * scale;
        case ANIMAL_DOG:      return 15.5f * scale;
        case ANIMAL_SHEEP:    return 16.2f * scale;
        case ANIMAL_GOAT:     return 16.0f * scale;
        case ANIMAL_HORSE:    return 19.6f * scale;
        case ANIMAL_CHICKEN:  return 12.2f * scale;
        case ANIMAL_CHICK:    return  7.4f * scale;
        case ANIMAL_BEAR:     return 18.2f * scale;
        case ANIMAL_SQUIRREL: return 10.2f * scale;
        case ANIMAL_RABBIT:   return 10.8f * scale;
        default:              return 13.0f * scale;
    }
}

// Shared Stylish Visitor Appearance (completely distinct from the 3-person family, matched outdoors, in-car & indoors!)
struct VisitorStyleDef {
    uint8_t coatR, coatG, coatB;
    uint8_t pantR, pantG, pantB;
    uint8_t hairR, hairG, hairB;
    uint8_t accR,  accG,  accB;   // Scarf / collar accent color
    uint8_t hatR,  hatG,  hatB;
    uint8_t hatType;              // 0=none, 1=fedora/brim hat, 2=beret, 3=flat cap
    bool hasScarf;
    bool hasGlasses;
    bool hasSkirt;
    bool longHair;
    bool hasHandbag;
};

static inline VisitorStyleDef getVisitorStyle(uint8_t carColorIdx, int v) {
    static const VisitorStyleDef V0[4] = {
        // 0: Emerald trench coat + cream scarf + tan chinos + brown fedora
        {  46, 134,  96,  156, 136, 102,   58,  42,  32,  244, 232, 204,  104,  74,  48, 1, true,  false, false, false, false },
        // 1: Warm camel long coat + burgundy scarf + charcoal slacks + glasses
        { 194, 152, 102,   54,  58,  68,   64,  46,  34,  158,  42,  58,    0,   0,   0, 0, true,  true,  false, false, false },
        // 2: Deep burgundy jacket + gray slacks + silver-streaked hair + glasses
        { 152,  52,  68,   88,  94, 104,  176, 180, 188,  238, 226, 198,    0,   0,   0, 0, false, true,  false, false, false },
        // 3: Charcoal tweed jacket + golden-amber scarf + olive trousers + flat cap
        {  74,  82,  96,   86,  98,  64,   48,  38,  32,  234, 168,  46,   64,  72,  84, 3, true,  false, false, false, false }
    };
    static const VisitorStyleDef V1[4] = {
        // 0: Warm mustard sweater coat + dark skirt + auburn hair + crimson beret + handbag
        { 224, 168,  52,   52,  44,  56,  128,  64,  38,  246, 236, 214,  196,  48,  58, 2, false, false, true,  true,  true  },
        // 1: Soft lavender knit cardigan + navy skirt + dark wavy hair + cream scarf + handbag
        { 158, 112, 196,   46,  56,  86,   42,  34,  40,  248, 240, 224,    0,   0,   0, 0, true,  false, true,  true,  true  },
        // 2: Mint-teal dress coat + cream skirt + chestnut ponytail + white collar scarf
        {  64, 166, 168,  218, 208, 190,  112,  66,  40,  248, 246, 240,  232, 204, 142, 2, true,  false, true,  true,  true  },
        // 3: Coral-terracotta coat + charcoal skirt + dark hair + beige scarf + handbag
        { 218, 110,  76,   56,  54,  64,   46,  34,  32,  236, 218, 184,    0,   0,   0, 0, true,  false, true,  true,  true  }
    };
    return (v == 1) ? V1[carColorIdx & 3] : V0[carColorIdx & 3];
}

struct WaterRipple {
    bool active = false;
    float x = 0, y = 0, age = 0, maxAge = 3.2f, maxR = 14.0f;
};

struct WaterGlint {
    bool active = false;
    bool isCelestial = false; // true = aligned near Sun/Moon reflection column
    float x = 0, y = 0, vx = 0, vy = 0, age = 0, maxAge = 3.6f, halfW = 6.0f;
};

struct RainSplash {
    bool active = false;
    bool onWater = false;
    float x = 0, y = 0, age = 0, maxAge = 0.34f, strength = 1.0f;
};

struct PondState {
    float cx = 0, cy = 0, rx = 0, ry = 0;
    float rockX = 0, rockY = 0;
    float centerRockX = 0, centerRockY = 0; // Larger central pond rock for birds & basking turtle!
    float ripplePhase = 0;
    float streamFlowPhase = 0;
    float rippleSpawnTimer = 0.8f;
    float glintSpawnTimer = 0.3f;
    float rainSplashTimer = 0.05f;
    WaterRipple ripples[6];
    WaterGlint glints[12];
    RainSplash rainSplashes[24];
    DuckEnt ducks[3];
    int duckCount = 2;
    KoiEnt kois[4];
    TurtleEnt turtle;
    RainCritterEnt critters[5];
    float critterSpawnTimer = 4.0f;
};

// Realistic multi-stage Pond Fishing Event (Solo or Parent+Child + Situational Family Celebration OR Disappointed Return!)
struct FishingState {
    bool active = false;
    bool withChild = false; // true when a companion (Child or Spouse!) joins the lead angler
    bool momCalled = false;
    ResidentStyle leadStyle    = STYLE_DAD;   // Primary angler (STYLE_DAD or STYLE_MOM!) — carries bucket + main rod
    ResidentStyle partnerStyle = STYLE_CHILD; // Companion angler when withChild==true (STYLE_CHILD or STYLE_MOM!)
    ResidentStyle greeterStyle = STYLE_MOM;   // Family member greeting the catch at home (STYLE_MOM, STYLE_DAD, or STYLE_CHILD!)
    // 0:walking to pond, 1:baiting hook, 2:casting, 3:waiting, 4:bite! bobber plunges,
    // 5:reeling fish, 6:celebrating catch, 7:unhooking into bucket, 8:no-bite shrug,
    // 9:walking to showcase/home, 10:showing caught fish to family (porch doorway OR yard),
    // 11:walking inside after outdoor showcase, 12:celebrating catch INSIDE house (1F window!),
    // 13:disappointed slump & sigh at pond bank when 0 fish caught,
    // 14:parent-child negotiation / Child keeps fishing solo or convinces Dad to continue!
    uint8_t stage = 0;
    // 0:front doorway/porch (玄関), 1:inside house 1F window (部屋の中), 2:outside on yard (外の庭)
    uint8_t celebrateMode = 0;
    float indoorCelebrateTimer = 0.0f;
    float timer = 0.0f;
    // Unified physical rod angle (0=straight up, negative=forward toward pond, positive=pulled BACK behind shoulder!)
    float rodAng = -0.58f;
    float bobberX = 0, bobberY = 0, bobberSubmerge = 0, bobberSubmergeVel = 0;
    float bobberVx = 0, bobberVy = 0;
    float bobberTargetX = 0, bobberTargetY = 0;
    float reelStartX = 0, reelStartY = 0;
    bool bobberReleased = false;
    bool castSwishPlayed = false;
    float rippleT = 0.0f;
    float fishX = 0, fishY = 0, fishWiggle = 0;
    float bucketX = 0, bucketY = 0;
    float bucketCarryBlend = 1.0f; // 1.0: held in Dad's far hand (wire handle raised) .. 0.0: resting smoothly on ground!
    float showcaseX = 0, showcaseY = 0;
    bool lineInWater = false;
    bool willBite = false;
    bool unluckyTrip = false;
    bool disappointed = false;
    bool lookBackDone = false;
    float lookBackTimer = 0.0f;
    bool fishOnHook = false;
    uint8_t fishInBucket = 0;
    uint8_t castsLeft = 2;
    uint8_t caughtColorIdx = 0;
    // Independent Child fishing state & human parent-child dynamics (Child NEVER telepathically quits when Dad does!)
    // 0:not arrived, 1:baiting, 2:casting, 3:waiting, 4:finished, 5:backward pull & reel-in,
    // 6:bite plunge!, 7:reeling fish!, 8:celebrating catch & dropping into bucket!
    uint8_t childStage = 0;
    float childTimer = 0.0f;
    float childHoldDuration = 10.5f;
    float childRodAng = -0.55f;
    float childBobberX = 0, childBobberY = 0, childBobberSubmerge = 0, childBobberSubmergeVel = 0;
    float childBobberVx = 0, childBobberVy = 0;
    float childBobberTargetX = 0, childBobberTargetY = 0;
    float childReelStartX = 0, childReelStartY = 0;
    bool childBobberReleased = false;
    bool childSwishPlayed = false;
    bool childLineInWater = false;
    bool childExtraDone = false;
    uint8_t childNegotiateMode = 0; // 0:Dad waits patiently, 1:Child insists & fishes solo longer, 2:Child begs -> Dad continues too!
    uint8_t childExtraCasts = 0;
    bool childBiteChecked = false;
    bool childCaughtFish = false;
    float childFishX = 0, childFishY = 0;
};

// Realistic Pond Stone Skipping Event ("水切り / 石切り" — multi-bounce physics + final splash!)
struct StoneSkipState {
    bool active = false;
    // 0:walking to pebble shore, 1:picking flat pebble, 2:winding up & throwing,
    // 3:stone skipping across pond surface!, 4:celebrating multi-skip / watching ripples, 5:walking home
    uint8_t stage = 0;
    float timer = 0.0f;
    float stoneX = 0, stoneY = 0, stoneZ = 0; // height above water surface
    float stoneVx = 0, stoneVy = 0, stoneVz = 0;
    uint8_t skipsDone = 0;
    uint8_t maxSkips = 3;
    uint8_t throwsLeft = 3;
    bool stoneInFlight = false;
    float splashX = 0, splashY = 0, splashT = 0.0f;
};

// Child playfully tossing a pebble near Pond Ducks -> startled duck swims away, later calms down & returns!
struct DuckPrankState {
    bool active = false;
    // 0:walking to pond shore, 1:picking pebble, 2:tossing pebble near duck, 3:pebble in air, 4:watching startled duck swim away, 5:walking home
    uint8_t stage = 0;
    float timer = 0.0f;
    float pebbleX = 0, pebbleY = 0, pebbleZ = 0;
    float pebbleVx = 0, pebbleVy = 0, pebbleVz = 0;
    bool pebbleInFlight = false;
    float splashX = 0, splashY = 0, splashT = 0.0f;
    uint8_t throwsLeft = 2;
};

// Rare Cute Shy Night Ghost (テレサ-style round glowing bashful ghost that covers its eyes when watched!)
struct CuteGhostState {
    bool active = false;
    float x = 0, y = 0, vx = 0, baseY = 0;
    float bobPhase = 0.0f;
    float alpha = 0.0f;
    float life = 0.0f, maxLife = 26.0f;
    int8_t dir = 1;
    bool shyCovering = false;
    float shyTimer = 0.0f;
    float shyBlend = 0.0f; // 0: playful smile & peek -> 1: bashfully covering eyes with stubby hands!
    float gigglePhase = 0.0f;
};

// Feeding Event (Pond Ducks & Koi + Meadow Pigeons & Chickens gathering & eating tossed feed pellets!)
struct FeedPellet {
    bool active = false;
    bool landed = false;
    bool inWater = false;
    float x = 0, y = 0, vx = 0, vy = 0, targetY = 0;
    float age = 0.0f;
};

struct FeedEventState {
    bool active = false;
    uint8_t mode = 0;      // 0:pond (ducks & koi), 1:meadow birds/chickens (pigeons, chickens & chicks!)
    uint8_t stage = 0;     // 0:walking to spot, 1:tossing feed pellets, 2:watching happily as animals eat & gather!
    float timer = 0.0f;
    uint8_t throwsLeft = 0;
    float throwAnim = 0.0f;
    float feederX = 0.0f, feederY = 0.0f;
    FeedPellet pellets[14];
};

// Seasonal Bug-Catching Event (Summer Night: Beetles/Stags on tree with flashlight+net+cage; Spring Day: Butterfly chase!)
struct BugCatchState {
    bool active = false;
    bool isNightTreeMode = false; // true: Summer beetle/stag on tree, false: Spring daytime butterfly chase!
    uint8_t stage = 0;            // 0:approaching, 1:creeping/aiming, 2:swinging net, 3:caught celebration & admiring/releasing!
    float timer = 0.0f;
    float swingProg = 0.0f;
    int targetInsectIdx = -1;
    InsectType caughtType = INSECT_BUTTERFLY;
    uint8_t caughtColorIdx = 0;
    bool caughtSuccess = false;
    bool releasedButterfly = false;
    float bugX = 0.0f, bugY = 0.0f;
};

// Seasonal House Decorations (Furin, Halloween Pumpkins, Christmas Lights+Tree, New Year Kadomatsu) + Setup/Teardown Anim!
struct HouseDecorState {
    HouseDecorType activeDecor = DECOR_NONE;
    HouseDecorType targetDecor = DECOR_NONE;
    HouseDecorType debugDecor  = DECOR_NONE; // DECOR_NONE = auto from calendar/season
    float progress = 0.0f;     // 0.0..1.0 animated placement/removal progress!
    uint8_t animState = 0;     // 0:idle, 1:setting up, 2:tearing down
    float animTimer = 0.0f;
    float twinklePhase = 0.0f;
};

// Autumn Full-Moon Viewing (お月見) with Dango & Susuki!
struct OtsukimiState {
    bool active = false;
    bool debugForce = false;
    float timer = 0.0f;
    float dangoCount = 6.0f;
    float matX = 0, matY = 0;
};

// Family Pets: Guard/Playful Pet Dog (with Doghouse, Walks & Frisbee!) & Indoor/Outdoor Pet Cat (with bell collar!)
struct PetDogState {
    float homeX = 0, homeY = 0;
    float x = 0, y = 0, vx = 0, targetX = 0, targetY = 0;
    float faceDir = -1.0f, walkBlend = 0.0f, animTime = 0.0f, tailPhase = 0.0f;
    // 0:resting inside doghouse, 1:sitting/guarding/sniffing/drinking/sunbathing, 2:yard patrol/stroll,
    // 3:barking/chasing wild intruder, 4:playing friendly with pet cat/friendly animal,
    // 5:on leash walk with family, 6:frisbee play, 7:owner trick training!
    uint8_t state = 1;
    uint8_t posture = 1; // 0:standing/walking, 1:sitting ("おすわり"), 2:lying/sunbathing, 3:curled sleeping in doghouse, 4:sniffing, 5:drinking pond water, 6:play-bow!
    float stateTimer = 8.0f;
    uint8_t dayAct = 0; // 0:guard, 1:meadow stroll, 2:sniff grass/tree, 3:drink at pond, 4:butterfly/zoomies play, 5:sunbathe, 6:short nap
    float actPhase = 0.0f;
    float playTimer = 0.0f;
    float friendCooldown = 0.0f;
    float rippleTimer = 0.0f;
    uint8_t strollLegsLeft = 0;
    bool playingWithPetCat = false;
    float zzzPhase = 0.0f;
    float barkTimer = 0.0f;
    float barkIconTimer = 0.0f;
    float heartTimer = 0.0f;
    int targetAnimalIdx = -1;
    // Frisbee game sub-state
    bool frisbeeActive = false;
    uint8_t frisPhase = 0; // 0:ready, 1:in flight, 2:dog leaps/catches, 3:dog returns frisbee to human
    float frisX = 0, frisY = 0, frisVx = 0, frisVy = 0, frisSpin = 0, frisGroundY = 0;
    float dogJumpY = 0.0f;
    uint8_t frisThrowsLeft = 0;
    // Owner trick-training sub-state (state == 7: "おすわり！" -> "おまわり！" -> "よしよし！")
    uint8_t trickStage = 0; // 0:approaching owner, 1:sit ("おすわり"), 2:spin ("おまわり"), 3:praise/pat
    float trickTimer = 0.0f;
    float spinPhase = 0.0f;
};

struct PetCatState {
    bool indoors = true;
    int8_t indoorRoom = 1; // 1:1F L windowsill, 2:1F R windowsill
    float x = 0, y = 0, vx = 0, targetX = 0, targetY = 0;
    float faceDir = 1.0f, walkBlend = 0.0f, animTime = 0.0f, tailPhase = 0.0f;
    // 0:indoors napping on sunny windowsill, 1:exiting house, 2:free meadow roam,
    // 3:sitting/napping in sunny spot, 4:affectionately greeting pet dog, 5:sparring/warning stray wild cat, 6:returning into house
    uint8_t state = 0;
    float stateTimer = 18.0f;
    float restTimer = 0.0f;
    float hopPhase = 0.0f;
    float heartTimer = 0.0f;
    float hissTimer = 0.0f;
    float meowTimer = 0.0f;
    float meowFxTimer = 0.0f;
    uint8_t meowCount = 0;
    bool doorHelperSummoned = false;
};

// Realistic Long-Duration Car Events (Doors, Front+Rear Child Seating, Seatbelts, Engine/Exhaust, 3-Point Turn Handling, Night Lights, Brake Lamps & Rain Wipers!)
struct CarExhaustPuff {
    bool active = false;
    float x = 0, y = 0, vx = 0, vy = 0, r = 2.0f, age = 0.0f, maxAge = 1.6f;
};

struct CarEventState {
    // 0:idle (family car parked neatly near house), 1:visitor driving in & entering,
    // 2:visitor inside chatting with family (1.5-3 real hours!), 3:visitor leaving & driving away,
    // 4:family boarding car & driving away, 5:family away on trip (2-5 real hours!), 6:family driving back & entering
    uint8_t mode = 0;
    uint8_t subPhase = 0;
    float carX = 0, carY = 0, parkX = 0, parkY = 0;
    float carSpeed = 0.0f;
    int8_t carDir = -1;
    uint8_t carColorIdx = 0; // Visitor car color (family car is warm cream-teal)
    bool familyCarParked = true;
    float stayHoursTimer = 0.0f; // Real-time seconds remaining for realistic multi-hour stay/trip!
    float subTimer = 0.0f;
    float eventCooldown = 900.0f;
    // Realistic car animations & physical driving state!
    float doorOpenAmt = 0.0f;      // 0..1 visible door open swing
    uint8_t seatedMask = 0;        // bit0:front driver, bit1:front passenger, bit2:rear-seat Child!
    float seatbeltProg = 0.0f;     // 0..1 diagonal seatbelt visible through cabin glass!
    bool engineRunning = false;
    float engineVibPhase = 0.0f;
    float steerAngle = 0.0f;       // -1..+1 front wheel steering cut!
    float carYaw = 0.0f;           // subtle body yaw tilt during curved turn!
    float turnScaleX = 1.0f;       // smooth horizontal foreshortening during 3-point turn!
    float turnProgress = 0.0f;     // 0..1 progress through curved 3-point turn!
    bool braking = false;          // bright red brake lights!
    float wiperPhase = 0.0f;       // windshield wiper oscillation in rain!
    CarExhaustPuff exhaust[10];
    float exhaustAccum = 0.0f;
    // Animated walkers (up to 3 so Dad, Mom & Child ALL walk to the car and board!)
    bool visitorVisible[3] = { false, false, false };
    float visitorX[3] = { 0, 0, 0 };
    float visitorY[3] = { 0, 0, 0 };
    float visitorWalk[3] = { 0, 0, 0 };
    bool visitorFacingLeft[3] = { false, false, false };
    bool visitorIsChild[3] = { false, false, false };
    uint8_t visitorCount = 1;
    bool visitorInside = false;
    float engineAudioLevel = 0.0f;
};

// Rare Event: Helicopter Landing on the Meadow!
// - Pattern A (familyRide=false): Pilot lands, steps out, greets & chats with the family, boards & takes off!
// - Pattern B (familyRide=true):  Pilot lands, invites Dad/Mom/Child aboard, scenic sky flight, returns & drops them off!
struct HeliLandingState {
    bool active = false;
    bool familyRide = false;
    uint8_t phase = 0; // 0:approach, 1:touchdown+spooldown, 2:exit+walk, 3:greet, 4:board, 5:spoolup, 6:takeoff,
                       // 7:scenic flight away, 8:return landing, 9:disembark+thanks, 10:pilot reboards, 11:spoolup, 12:final liftoff
    float x = 0, y = 0, padX = 0, padY = 0;
    float pitch = 0.0f;
    float rotorPhase = 0.0f;
    float rotorRpm = 1.0f;   // 0.08 (idle slow turn) .. 1.0 (full high-RPM blur)
    float blinkPhase = 0.0f;
    float doorOpen = 0.0f;   // 0..1 sliding side cabin door
    float phaseTimer = 0.0f;
    float cooldown = 4800.0f;
    int8_t dir = 1;
    uint8_t colorIdx = 0;
    uint8_t seatedMask = 0x01; // bit0:Pilot, bit1:Dad, bit2:Mom, bit3:Child
    bool pilotVisible = false;
    float pilotX = 0, pilotWalk = 0;
    bool pilotFacingLeft = false;
    bool famVisible[3] = { false, false, false };
    float famX[3] = { 0, 0, 0 };
    float famWalk[3] = { 0, 0, 0 };
    bool famFacingLeft[3] = { true, true, true };
    bool famWaving = false;
    bool famCelebrating = false;
    float greetAnimT = 0.0f;
};

// Serene Drifting Airship / Blimp (飛行船!)
struct AirshipEnt {
    bool alive = false;
    float x = 0, y = 0, baseY = 0, speed = 0, bobPhase = 0, propPhase = 0;
    int8_t direction = 1;
    uint8_t colorIdx = 0;
};

// Rare Halloween Event: Flying Witch on Broomstick with tiny Black Cat & Magic Sparkles!
struct WitchSparkle {
    bool active = false;
    float x = 0, y = 0, vx = 0, vy = 0, age = 0, maxAge = 0.8f;
    uint8_t colIdx = 0;
};

struct WitchEnt {
    bool active = false;
    float x = 0, y = 0, baseY = 0, speed = 0, wavePhase = 0;
    int8_t dir = 1;
    float sparkleAccum = 0.0f;
    float cooldown = 0.0f;
    WitchSparkle sparkles[20];
};

// Nocturnal / Crepuscular Japanese Pipistrelle Bats (コウモリ — dusk & night only!)
struct BatEnt {
    bool alive = false;
    float x = 0, y = 0, baseY = 0, speed = 0;
    float wingPhase = 0, wingRate = 22.0f, dartPhase = 0, scale = 1.0f;
    int8_t dir = 1;
};

class NatureScene {
public:
    void init(int w, int h);
    void setSoundEngine(SoundEngine* snd) { sound = snd; }
    void fillAudioState(AmbientAudioState& out) const;
    void update(float dt, float hourFloat, int month1Based, int dayOfMonth,
                SeasonType seasonSetting, bool southernHemisphere);
    void draw(uint16_t* fb);
    void drawBackgroundLayer(uint16_t* fb);
    void drawForegroundLayer(uint16_t* fb);
    bool needsLiveBackground() const;
    uint32_t getBackgroundStateHash() const;
    // Lightweight per-stage microsecond breakdown for live performance diagnostics
    uint32_t profSkyUs = 0, profTerUs = 0, profHouseUs = 0, profTreeUs = 0;
    uint32_t profGrassUs = 0, profEntUs = 0, profPrecipUs = 0;

    // Weather & Season controls
    void setWeather(WeatherType type, bool fromRealApi = false);
    WeatherType getWeather() const { return weather; }
    void setRealWindSpeedKmh(float kmh);
    void triggerWindGust(float strength = 1.65f);
    void setRealTemperatureC(float tempC) { realTempC = tempC; hasRealTemp = true; }
    float getEffectiveTempC() const;
    void setSnowLevel(float lv) { snowLevel = constrain(lv, 0.0f, 1.0f); resetSnowZones(snowLevel * 0.60f); }
    float getSnowLevel() const { return snowLevel; }
    SeasonType getActiveSeason() const { return activeSeason; }
    bool isWeatherLockedByRealApi() const { return weatherLockedByRealApi; }
    void restoreNormalState(bool hasRealWeather, WeatherType realW, float realWindKmh, float realTempC);

    // Real-world daily Sunrise & Sunset sync (NOAA/Jean Meeus astronomical ephemeris + Open-Meteo daily API!)
    void setObserverLocation(float lat, float lon, float tzOffsetHours);
    void setRealSolarTimes(float sunriseH, float sunsetH, int month1Based, int dayOfMonth);
    float getSunriseHour() const { return sunriseHour; }
    float getSunsetHour() const { return sunsetHour; }
    bool isNightAt(float hF) const { return (hF < sunriseHour || hF >= sunsetHour); }

    // Event triggers (random events & Debug Mode)
    void spawnFireworksDisplay();
    void spawnRainbow();
    void spawnSolarEclipse();
    void spawnLunarEclipse();
    void spawnMeteorShower();
    void spawnCloud(bool forceHeart, bool dark = false);
    void spawnBirds(int countOverride, int pattern);
    void spawnBirdSpecies(uint8_t species, int countOverride = 0);
    void spawnPuddleSplash();
    void triggerSeasonalFestival(SeasonalFestivalType fest);
    SeasonalFestivalType getActiveFestival() const { return activeFestival; }
    void spawnCircleSkywriting();
    void spawnAirplane();
    void spawnNightAirplane();
    void spawnHelicopter();
    void triggerHeliLanding(int rideMode = -1); // -1:random, 0:pilot greeting visit, 1:family scenic helicopter ride!
    void spawnAirship();
    void spawnHalloweenWitch();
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
    void spawnFamilySnowman(bool forceDebugSnow = false);
    void spawnHouseGroup(const char* type);
    void spawnCoupleKiss();
    void spawnFamilyJumpRope();
    void spawnFamilyTag();
    void spawnFamilyWatchFireworks();
    void spawnFamilyRadioTaiso();
    void spawnSantaEvent();
    void triggerChristmasMorning();
    void triggerWindowSilhouette();
    void spawnBalconyVisit();
    void triggerBalconyLaundry();
    void toggleCurtainsDebug();
    void triggerTvRemoteDebug();
    void triggerPondFishing(int withChildMode = -1); // -1:random, 0:solo, 1:with child!
    void triggerStoneSkipping();
    void triggerDuckPrank();
    void triggerPondWatch();
    void triggerOtsukimi();
    void triggerDogWalk();
    void triggerDogFrisbee();
    void triggerDogTricks();
    void triggerDogDayActivity();
    void triggerPetCatToggle();
    void spawnCuteGhost();
    void triggerFeedEvent(int modeOverride = -1);     // -1:auto (birds/chickens if present else pond), 0:pond, 1:birds/chickens
    void triggerBugCatching(int modeOverride = -1);   // -1:auto by season, 0:spring butterfly, 1:summer night beetle/stag
    void triggerVisitorCar();
    void triggerFamilyCarTrip();
    void triggerDecorDebug(HouseDecorType dec);
    void spawnRainCritters(bool forceNow = true);
    void spawnPondTurtle();
    void spawnBats(int count = 3);
    bool isDoorHit1280(int tx, int ty) const;
    bool handleDoorKnockTap();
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

    struct TreeSpan { int16_t y, x0, x1; bool isTrunk; uint8_t shade; uint8_t snowZone; uint8_t boughIdx; };
    std::vector<TreeSpan> treeSpans;
    int treeBaseY = 0, treeTopY = 0;
    float treeTrunkX = 0.0f, treeTrunkHalfW = 7.0f, treeTrunkBotY = 0.0f;
    SnowLoadZone snowZones[6]; // 0..3: tree boughs, 4..5: house roof slopes
    float snowShedTimer = 2.0f;
    float windGustBoost = 0.0f;
    void precomputeTree(float x, float y, float scale);
    void resetSnowZones(float baseLoad);
    inline float fastSin(float rad) const {
        int idx = (int)(rad * (1024.0f / 6.2831853f)) & 1023;
        return sinLut[idx];
    }

    // World & weather/season state
    float currentHourFloat = 12.0f;
    int curYear = 2026;
    int curMonth = 12, curDay = 23;
    bool isSouthernHem = false;
    SeasonType activeSeason = SEASON_WINTER;
    bool weatherLockedByRealApi = false;

    float nightBlend = 0.0f;
    float cloudyBlend = 0.0f;
    float rainSkyBlend = 0.0f;
    float snowSkyBlend = 0.0f;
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
    float eclipseCooldown = 7200.0f;   // Ultra-rare eclipse boot grace (2h; 3-day cooldown after firing!)
    float fireworksCooldown = 600.0f;  // Grace period after boot
    float swanCooldown = 600.0f;       // Rare white swan cooldown
    float kissCooldown = 600.0f;       // Couple kiss cooldown
    float puddleSplashCooldown = 0.0f;
    float puddleLevel = 0.0f;          // 0..1 rain puddle accumulation on meadow
    PuddleEnt puddles[3];
    SeasonalFestivalType activeFestival = FEST_NONE;
    SeasonalFestivalType debugFestival = FEST_NONE;
    float festivalTime = 0.0f;
    float seasonalSpawnTimer = 0.0f;
    WeatherType weather = WEATHER_CLEAR;

    float moonRadius = 18.0f;
    float moonPhase = 0.25f;
    time_t lastMoonEpoch = 0;
    bool loggedMoonPhase = false;
    int lastRealEclipseDay = -1;
    // Daily real-world Sunrise / Sunset astronomy state
    float obsLat = 35.6812f;
    float obsLon = 139.7671f;
    float obsTzOffset = 9.0f;
    float sunriseHour = 6.0f;
    float sunsetHour = 18.0f;
    int lastSolarDayKey = -1;
    bool hasApiSolar = false;
    float apiSunriseHour = 6.0f;
    float apiSunsetHour = 18.0f;
    int apiSolarDayKey = -1;
    static void computeRealSolarTimes(int year, int month1Based, int dayOfMonth,
                                      float latDeg, float lonDeg, float tzOffsetHours,
                                      float& outSunriseH, float& outSunsetH);
    void refreshDailySolarTimes();
    float mapRealHourToSolarSkyHour(float hF) const;
    double computeLocalSiderealDeg(float hF) const;
    bool projectStarToSky(float raHours, float decDeg, double lstDeg,
                          float& outX, float& outY, float& outAltDeg, float& outExtinction) const;
    static float computeRealMoonPhase(time_t utcEp);
    bool isRealFullMoon() const;
    bool isRealNewMoon() const;
    bool isRealJapanLunarEclipseDate() const;
    bool isRealJapanSolarEclipseDate() const;
    SoundEngine* sound = nullptr;

    // Entities
    std::vector<StarEnt> stars;
    HouseState house;
    ConstellationState constellation;
    AuroraState aurora;
    RainbowState rainbow;
    EclipseState eclipse;

    std::vector<CloudEnt> clouds;
    std::vector<ContrailEnt> contrails;
    std::vector<AirplaneEnt> airplanes;
    std::vector<HelicopterEnt> helicopters;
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
    SantaEventState santa;
    PondState pond;
    FishingState fishing;
    uint8_t lastFishingCelebrateMode = 2; // Avoid repeating exact same catch celebration venue back-to-back!
    StoneSkipState stoneSkip;
    DuckPrankState duckPrank;
    CuteGhostState cuteGhost;
    FeedEventState feedEvent;
    BugCatchState bugCatch;
    HouseDecorState houseDecor;
    OtsukimiState otsukimi;
    PetDogState petDog;
    PetCatState petCat;
    CarEventState carEvent;
    HeliLandingState heliLanding;
    AirshipEnt airship;
    WitchEnt witch;
    std::vector<BatEnt> bats;
    uint32_t nextAnimalId = 1;
    float snowPatSfxTimer = 0.0f;

    static float frand(float a = 0.0f, float b = 1.0f);
    static SeasonType computeSeasonFromDate(int month1Based, bool southern);
    bool isRainyWeather() const {
        return weather == WEATHER_DRIZZLE || weather == WEATHER_RAIN ||
               weather == WEATHER_THUNDERSTORM || weather == WEATHER_TYPHOON;
    }
    bool isWetWeather() const {
        return isRainyWeather() || weather == WEATHER_SNOW;
    }
    bool isSevereWeather() const {
        return weather == WEATHER_THUNDERSTORM || weather == WEATHER_TYPHOON;
    }
    bool canFormRealRainbow(bool justClearedRain) const;
    void spawnShowerMeteor(float radiantAngle);

    void precomputeTerrain();
    void checkRandomEvents();
    void getCelestialPosition(float hF, float rRatio, float timeOffset, float& ox, float& oy, bool& vis) const;
    void updateSkyLut(float hF);
    void updateHouse(float dt, bool isNight);
    void updateSantaEvent(float dt);
    void updateSeasonalParticles(float dt);
    void updateWildlifeAndSpecials(float dt, bool isNight);
    void initCountrysideLife();
    void updateCountrysideLife(float dt, bool isNight);
    void updateWildlifeInteractions(float dt);
    bool isFamilyAwayByCar() const { return carEvent.mode == 5 || (heliLanding.active && heliLanding.phase >= 2); }
    void spawnRandomResidents();
    void playAnimalVoice(AnimalType type, float gain = 0.72f);
    AnimalType pickSeasonalAnimal(bool isNight) const;

    // Draw layers
    void drawSky(uint16_t* fb);
    void drawOvercastCanopy(uint16_t* fb);
    void drawStars(uint16_t* fb, float hF, float starAlpha);
    void drawConstellation(uint16_t* fb);
    void drawAurora(uint16_t* fb);
    void drawSun(uint16_t* fb, float hF, float visAlpha);
    void drawMoon(uint16_t* fb, float hF, float visAlpha);
    void drawRainbow(uint16_t* fb);
    void drawFireworks(uint16_t* fb);
    void drawTerrain(uint16_t* fb);
    void drawPuddles(uint16_t* fb);
    void drawPondAndStream(uint16_t* fb, bool isNight);
    void drawSeasonalMeadowFlora(uint16_t* fb, bool isNight);
    void drawDoghouseAndPets(uint16_t* fb, bool isNight);
    void drawDoghouseOnly(uint16_t* fb);
    void drawPetDogOnly(uint16_t* fb);
    void drawPetCatOnly(uint16_t* fb);
    bool summonHumanForCatDoor(bool forExit);
    void drawFrisbeeOnly(uint16_t* fb);
    void drawHouseDecorations(uint16_t* fb, bool isNight);
    void drawFishingAndOtsukimiProps(uint16_t* fb, bool isNight);
    void drawOtsukimiMatOnly(uint16_t* fb);
    void drawOtsukimiStandOnly(uint16_t* fb);
    void drawFishingPropsOnly(uint16_t* fb);
    void drawStoneSkipPropsOnly(uint16_t* fb);
    void drawDuckPrankPropsOnly(uint16_t* fb);
    void drawFeedPellets(uint16_t* fb);
    void drawBugCatchProps(uint16_t* fb);
    void drawCuteGhost(uint16_t* fb);
    bool isPointOnWoodenBridge(float wx, float wy) const;
    bool isPointInPondWater(float wx, float wy) const;
    void steerAroundGroundObstacles(float x, float& y, float& targetY, float dt, bool dogGoingHome = false, bool allowShallowEdge = false) const;
    void drawShallowWaterOverlay(uint16_t* fb, float wx, float wy, float halfW);
    void getCastShadowParams(float& outAlpha, float& outDxPerH, float& outDyPerH, float objX = -1.0f) const;
    void drawGroundCastShadow(uint16_t* fb, float baseX, float baseY, float baseRx, float baseRy, float heightPx, float alphaMul = 1.0f);
    void spawnPondRipple(float x, float y, float maxR = 16.0f, float maxAge = 2.4f);
    void drawCarAndVisitors(uint16_t* fb, bool isNight);
    void drawSingleCar(uint16_t* fb, bool isNight, bool isVisitorCar);
    void drawSingleCarVisitor(uint16_t* fb, int idx);
    void drawLandedHelicopter(uint16_t* fb, bool isNight);
    void drawHeliLandingPerson(uint16_t* fb, int idx); // 0:Dad, 1:Mom, 2:Child, 3:Pilot
    void drawGroundStageSorted(uint16_t* fb, bool isNight);
    void drawSeasonalFestivalDecor(uint16_t* fb, bool isNight);
    void drawFogLayers(uint16_t* fb, bool foregroundPass);
    void drawHouse(uint16_t* fb, bool isNight);
    void drawTree(uint16_t* fb);
    void drawSnowman(uint16_t* fb);
    void drawResidents(uint16_t* fb, int onlyIdx = -1);
    void drawSantaEvent(uint16_t* fb);
    void drawForegroundGrass(uint16_t* fb);
    void drawPlaneSprite(uint16_t* fb, float x, float y, float angle, bool flipX, bool isNightPlane);
    void drawHelicopter(uint16_t* fb, const HelicopterEnt& h);
    void drawAirship(uint16_t* fb, bool isNight);
    void drawHalloweenWitch(uint16_t* fb);
    void drawBats(uint16_t* fb);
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
