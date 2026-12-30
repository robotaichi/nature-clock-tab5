#include "nature_scene.h"
#include "gfx_utils.h"
#include <algorithm>
#include <math.h>

using namespace gfx;

// =========================================================================
// VOICE & SEASONAL ANIMAL SELECTION
// =========================================================================
void NatureScene::playAnimalVoice(AnimalType type, float gain) {
    if (!sound) return;
    // At night, keep visiting wild animals softly & gently audible in the distance without ever being loud or spammy!
    bool isNightNow = (currentHourFloat < 5.5f || currentHourFloat >= 19.0f);
    if (isNightNow) {
        static uint32_t s_lastNightCryMs = 0;
        uint32_t nowMs = millis();
        // Gentle 12s spacing & ~58% chance so visiting nocturnal animals softly voice their presence
        if ((nowMs - s_lastNightCryMs) < 12000UL || frand() > 0.58f) return;
        s_lastNightCryMs = nowMs;
        gain *= (type == ANIMAL_FOX || type == ANIMAL_TANUKI) ? 0.78f : 0.82f;
    }
    switch (type) {
        case ANIMAL_CAT:      sound->triggerSfx(SFX_CAT_MEOW,       gain); break;
        case ANIMAL_TANUKI:   sound->triggerSfx(SFX_TANUKI,         gain); break;
        case ANIMAL_FOX:      sound->triggerSfx(SFX_FOX_YIP,        gain); break;
        case ANIMAL_DOG:      sound->triggerSfx(SFX_DOG_BARK,       gain); break;
        case ANIMAL_SHEEP:
        case ANIMAL_GOAT:     sound->triggerSfx(SFX_SHEEP_BAA,      gain); break;
        case ANIMAL_HORSE:    sound->triggerSfx(SFX_HORSE_NEIGH,    gain); break;
        case ANIMAL_CHICKEN:
        case ANIMAL_CHICK:    sound->triggerSfx(SFX_CHICKEN_CLUCK,  gain); break;
        case ANIMAL_BEAR:     sound->triggerSfx(SFX_BEAR_GROWL,     gain); break;
        case ANIMAL_SQUIRREL: sound->triggerSfx(SFX_SQUIRREL_CHIRP, gain); break;
        default: break;
    }
}

AnimalType NatureScene::pickSeasonalAnimal(bool isNight) const {
    float h = currentHourFloat;
    bool nocturnal   = isNight || (h >= 19.0f || h < 5.0f);
    bool morning     = (!nocturnal && h >= 5.0f && h < 10.5f);
    bool dusk        = (!nocturnal && h >= 16.5f && h < 19.0f);
    bool isWinter    = (activeSeason == SEASON_WINTER);

    if (nocturnal) {
        // Strictly nocturnal wildlife (タヌキ・キツネ・夜猫、冬以外は稀にクマ) — ZERO roosters/sheep/horses/squirrels at night!
        static const AnimalType NIGHT_POOL[6] = {
            ANIMAL_TANUKI, ANIMAL_TANUKI, ANIMAL_FOX, ANIMAL_FOX, ANIMAL_CAT, ANIMAL_BEAR
        };
        int n = isWinter ? 5 : 6;
        return NIGHT_POOL[esp_random() % n];
    }
    if (morning) {
        // Morning-focused countryside wildlife (鶏の朝イメージ + リス・うさぎ・犬・猫・羊・ヤギ・馬、早朝のみキツネ!)
        static const AnimalType MORN_POOL[10] = {
            ANIMAL_CHICKEN, ANIMAL_CHICKEN, ANIMAL_SQUIRREL, ANIMAL_RABBIT,
            ANIMAL_CAT, ANIMAL_DOG, ANIMAL_SHEEP, ANIMAL_GOAT, ANIMAL_HORSE, ANIMAL_FOX
        };
        int n = (h < 7.2f) ? 10 : 9; // Fox only at early dawn before 7:12!
        return MORN_POOL[esp_random() % n];
    }
    if (dusk) {
        // Crepuscular / evening wildlife (薄暮に活動し始めるキツネ・タヌキ・うさぎ・猫・犬、冬以外はクマ)
        static const AnimalType DUSK_POOL[7] = {
            ANIMAL_FOX, ANIMAL_TANUKI, ANIMAL_RABBIT, ANIMAL_CAT, ANIMAL_DOG, ANIMAL_RABBIT, ANIMAL_BEAR
        };
        int n = isWinter ? 6 : 7;
        return DUSK_POOL[esp_random() % n];
    }
    // Bright Daytime (10:30 - 16:30): strictly diurnal animals (NO roosters in afternoon, NO nocturnal tanuki/fox!)
    static const AnimalType DAY_POOL[8] = {
        ANIMAL_DOG, ANIMAL_CAT, ANIMAL_SHEEP, ANIMAL_GOAT, ANIMAL_HORSE, ANIMAL_SQUIRREL, ANIMAL_RABBIT, ANIMAL_BEAR
    };
    int n = isWinter ? 7 : 8;
    return DAY_POOL[esp_random() % n];
}

static float baseScaleForAnimal(AnimalType t) {
    // EXACT 1:1 biological scale matched pixel-for-pixel with family Pet Cat (~18.5*S) & Pet Shiba Dog (~28*S)!
    switch (t) {
        case ANIMAL_CAT:      return 0.66f; // Exact match with family Pet Cat (18.5*S tall, 7.6*S torso!)
        case ANIMAL_TANUKI:   return 0.76f; // Slightly stockier than cat (~21*S)
        case ANIMAL_FOX:      return 0.86f; // Slender Japanese red fox (~23*S, between cat & Shiba dog)
        case ANIMAL_DOG:      return 1.04f; // Exact match with family Pet Shiba Dog (~27-29*S, 12.7*S torso!)
        case ANIMAL_SHEEP:    return 1.14f; // Fluffy meadow sheep (~31*S)
        case ANIMAL_GOAT:     return 1.12f; // Countryside goat (~30*S)
        case ANIMAL_HORSE:    return 1.68f; // Majestic horse taller than adult human (~46*S)
        case ANIMAL_CHICKEN:  return 0.56f; // Realistic farm hen smaller than cat (~15*S)
        case ANIMAL_CHICK:    return 0.32f; // Tiny fluffy baby chick (~8.5*S)
        case ANIMAL_BEAR:     return 1.56f; // Impressive wild bear (~42*S)
        case ANIMAL_SQUIRREL: return 0.42f; // Nimble small squirrel (~11*S)
        case ANIMAL_RABBIT:   return 0.54f; // Realistic meadow rabbit (~14.5*S)
        default:              return 0.72f;
    }
}

void NatureScene::spawnGroundAnimal(int typeOverride) {
    if (animals.size() >= 18) return;
    bool isN = (currentHourFloat < 5.0f || currentHourFloat >= 19.0f);
    AnimalType at = (typeOverride >= 0 && typeOverride < ANIMAL_TYPE_COUNT)
                        ? (AnimalType)typeOverride
                        : pickSeasonalAnimal(isN);

    // If spawning a Chicken, automatically give her 2-3 adorable Chicks trailing behind!
    if (at == ANIMAL_CHICKEN && typeOverride < 0 && frand() < 0.65f) {
        spawnAnimalFamily(ANIMAL_CHICKEN);
        return;
    }

    GroundAnimalEnt a;
    a.entityId = nextAnimalId++;
    a.type = at;
    a.variant = (uint8_t)(esp_random() % 6);
    a.isFemale = (frand() < 0.5f);
    a.isBaby = (at == ANIMAL_CHICK);
    a.direction = (frand() < 0.5f) ? 1 : -1;
    a.faceDir = (float)a.direction;
    // 2.5D depth wandering + personality (shy wildlife flees humans; friendly pets enjoy petting!)
    a.baseScale = baseScaleForAnimal(at);
    a.x = (a.direction == 1) ? -55.0f * S : (float)W + 55.0f * S;
    // Left-entering animals cross straight & level over the wooden river bridge (dry lane), NEVER bobbing or spawning underwater!
    a.y = (a.direction == 1) ? frand(house.y + 25.0f * S, house.y + 34.0f * S) : frand(H * 0.682f, H * 0.858f);
    a.targetY = (a.direction == 1) ? a.y : frand(H * 0.682f, H * 0.848f);
    a.depthTimer = frand(1.5f, 4.0f);
    float depthFrac = constrain((a.y - H * 0.68f) / fmaxf(1.0f, H * 0.20f), 0.0f, 1.0f);
    a.scale = a.baseScale * (0.78f + 0.38f * depthFrac) * S;
    a.isShy = (at == ANIMAL_FOX || at == ANIMAL_TANUKI || at == ANIMAL_SQUIRREL || at == ANIMAL_BEAR ||
               at == ANIMAL_CHICKEN || at == ANIMAL_CHICK || at == ANIMAL_RABBIT || (at == ANIMAL_CAT && frand() < 0.35f));
    a.baseSpeed = ((at == ANIMAL_HORSE) ? frand(44.0f, 62.0f)
                 : ((at == ANIMAL_SQUIRREL) ? frand(28.0f, 38.0f)
                 : ((at == ANIMAL_RABBIT) ? frand(22.0f, 30.0f)
                 : ((at == ANIMAL_CHICKEN || at == ANIMAL_CHICK) ? frand(16.0f, 24.0f)
                 : ((at == ANIMAL_BEAR) ? frand(22.0f, 32.0f) : frand(26.0f, 40.0f)))))) * S;
    a.animTime = frand(0, 6.28f);
    a.walkBlend = 1.0f;
    a.tailPhase = frand(0, 6.28f);
    a.actionState = 0;
    a.actionTimer = frand(2.2f, 5.2f);
    float rc = frand();
    a.catColor = (rc < 0.33f) ? CAT_WHITE : (rc < 0.66f ? CAT_BLACK : CAT_CALICO);
    animals.push_back(a);
    playAnimalVoice(at, 0.72f);
}

// Spawn a Parent + Babies family OR a cozy herd/flock!
void NatureScene::spawnAnimalFamily(int typeOverride) {
    if (animals.size() >= 15) return;
    float h = currentHourFloat;
    bool nocturnal = (h < 5.0f || h >= 19.0f);
    bool morning   = (!nocturnal && h >= 5.0f && h < 10.5f);
    bool dusk      = (!nocturnal && h >= 16.5f && h < 19.0f);
    bool isWinter  = (activeSeason == SEASON_WINTER);
    AnimalType at;
    if (typeOverride >= 0 && typeOverride < ANIMAL_TYPE_COUNT) {
        at = (AnimalType)typeOverride;
    } else if (nocturnal) {
        // Strictly nocturnal wildlife families at night (ZERO roosters/sheep/horses/dogs at night!)
        static const AnimalType NIGHT_FAM[4] = { ANIMAL_TANUKI, ANIMAL_FOX, ANIMAL_CAT, ANIMAL_BEAR };
        at = NIGHT_FAM[esp_random() % (isWinter ? 3 : 4)];
    } else if (morning) {
        // Morning families: iconic hen+chicks rooster morning feel + sheep/dog/cat/horse/rabbit
        static const AnimalType MORN_FAM[7] = {
            ANIMAL_CHICKEN, ANIMAL_CHICKEN, ANIMAL_SHEEP, ANIMAL_DOG, ANIMAL_CAT, ANIMAL_HORSE, ANIMAL_RABBIT
        };
        at = MORN_FAM[esp_random() % 7];
    } else if (dusk) {
        static const AnimalType DUSK_FAM[5] = { ANIMAL_FOX, ANIMAL_TANUKI, ANIMAL_CAT, ANIMAL_RABBIT, ANIMAL_BEAR };
        at = DUSK_FAM[esp_random() % (isWinter ? 4 : 5)];
    } else {
        // Midday diurnal families (NO roosters in afternoon!)
        static const AnimalType DAY_FAM[6] = {
            ANIMAL_SHEEP, ANIMAL_DOG, ANIMAL_CAT, ANIMAL_HORSE, ANIMAL_RABBIT, ANIMAL_BEAR
        };
        at = DAY_FAM[esp_random() % (isWinter ? 5 : 6)];
    }
    if (at == ANIMAL_CHICK) at = ANIMAL_CHICKEN;

    int8_t dir = (frand() < 0.5f) ? 1 : -1;
    float startX = (dir == 1) ? -55.0f * S : (float)W + 55.0f * S;
    float baseY = (dir == 1) ? frand(house.y + 25.0f * S, house.y + 33.5f * S) : frand(H * 0.682f, H * 0.845f);
    uint8_t var = (uint8_t)(esp_random() % 6);
    float spd = ((at == ANIMAL_HORSE) ? 46.0f
               : ((at == ANIMAL_CHICKEN || at == ANIMAL_CHICK) ? 20.0f
               : ((at == ANIMAL_RABBIT || at == ANIMAL_SQUIRREL) ? 26.0f
               : ((at == ANIMAL_BEAR) ? 26.0f : 32.0f)))) * S;

    // Leader / Mother
    GroundAnimalEnt parent;
    parent.entityId = nextAnimalId++;
    parent.type = at;
    parent.variant = var;
    parent.catColor = (CatColor)(esp_random() % 3);
    parent.isFemale = true;
    parent.isBaby = false;
    parent.direction = dir;
    parent.faceDir = (float)dir;
    parent.baseScale = baseScaleForAnimal(at);
    parent.scale = parent.baseScale * S;
    parent.x = startX;
    parent.y = baseY;
    parent.targetY = (dir == 1) ? baseY : frand(H * 0.678f, H * 0.858f);
    parent.isShy = (at == ANIMAL_FOX || at == ANIMAL_TANUKI || at == ANIMAL_SQUIRREL || at == ANIMAL_BEAR || at == ANIMAL_CHICKEN);
    parent.baseSpeed = spd;
    parent.animTime = frand(0, 6.28f);
    parent.walkBlend = 1.0f;
    parent.tailPhase = frand(0, 6.28f);
    parent.actionState = 0;
    parent.actionTimer = frand(3.0f, 6.0f);
    animals.push_back(parent);

    // 2..3 Babies (or flock-mates for Sheep!) trailing cheerfully in a line
    int childCount = (at == ANIMAL_CHICKEN || at == ANIMAL_SHEEP) ? 3 : 2;
    uint32_t prevId = parent.entityId;
    uint32_t firstBabyId = 0;
    for (int k = 0; k < childCount && animals.size() < 18; ++k) {
        GroundAnimalEnt b;
        b.entityId = nextAnimalId++;
        b.type = (at == ANIMAL_CHICKEN) ? ANIMAL_CHICK : at;
        b.variant = (at == ANIMAL_CAT || at == ANIMAL_DOG) ? (uint8_t)(esp_random() % 3) : var;
        b.catColor = (CatColor)(esp_random() % 3);
        b.isFemale = (k % 2 == 0);
        b.isBaby = true;
        b.followId = prevId;
        b.followOffset = ((at == ANIMAL_CHICKEN) ? 20.0f : (at == ANIMAL_HORSE || at == ANIMAL_BEAR ? 44.0f : 30.0f)) * S;
        if (k == 0) firstBabyId = b.entityId;
        else if (k == 1) {
            // Link sibling babies so they playfully nuzzle each other when stopping!
            b.mateId = firstBabyId;
        }
        b.direction = dir;
        b.faceDir = (float)dir;
        b.baseScale = (at == ANIMAL_CHICKEN ? baseScaleForAnimal(ANIMAL_CHICK) : baseScaleForAnimal(at) * 0.64f);
        b.scale = b.baseScale * S;
        b.x = startX - dir * b.followOffset * (float)(k + 1);
        b.y = constrain(baseY + frand(-4.0f, 6.0f) * S, H * 0.70f, H * 0.88f);
        b.targetY = b.y;
        b.isShy = parent.isShy;
        b.baseSpeed = spd * 1.08f;
        b.animTime = frand(0, 6.28f);
        b.walkBlend = 1.0f;
        b.tailPhase = frand(0, 6.28f);
        b.actionState = 0;
        b.actionTimer = frand(2.5f, 5.0f);
        prevId = b.entityId;
        animals.push_back(b);
    }
    playAnimalVoice(at, 0.75f);
}

// Spawn an affectionate Male+Female animal pair that walk together, nuzzle cheeks & float hearts!
void NatureScene::spawnAnimalPair(int typeOverride) {
    if (animals.size() >= 16) return;
    float h = currentHourFloat;
    bool nocturnal = (h < 5.0f || h >= 19.0f);
    bool dusk      = (!nocturnal && h >= 16.5f && h < 19.0f);
    AnimalType at;
    if (typeOverride >= 0 && typeOverride < ANIMAL_TYPE_COUNT && typeOverride != ANIMAL_CHICK) {
        at = (AnimalType)typeOverride;
    } else if (nocturnal) {
        // Strictly nocturnal pairs at night!
        static const AnimalType NIGHT_PAIR[3] = { ANIMAL_TANUKI, ANIMAL_FOX, ANIMAL_CAT };
        at = NIGHT_PAIR[esp_random() % 3];
    } else if (dusk) {
        static const AnimalType DUSK_PAIR[4] = { ANIMAL_FOX, ANIMAL_TANUKI, ANIMAL_CAT, ANIMAL_RABBIT };
        at = DUSK_PAIR[esp_random() % 4];
    } else {
        static const AnimalType DAY_PAIR[7] = {
            ANIMAL_CAT, ANIMAL_DOG, ANIMAL_SHEEP, ANIMAL_GOAT, ANIMAL_HORSE, ANIMAL_SQUIRREL, ANIMAL_RABBIT
        };
        at = DAY_PAIR[esp_random() % 7];
    }

    int8_t dir = (frand() < 0.5f) ? 1 : -1;
    float y = (dir == 1) ? frand(house.y + 25.0f * S, house.y + 34.0f * S) : frand(H * 0.74f, H * 0.85f);
    float spd = ((at == ANIMAL_HORSE) ? 44.0f
               : ((at == ANIMAL_RABBIT || at == ANIMAL_SQUIRREL) ? 26.0f : 32.0f)) * S;

    GroundAnimalEnt m;
    m.entityId = nextAnimalId++;
    m.type = at;
    m.variant = (uint8_t)(esp_random() % 6);
    m.catColor = (CatColor)(esp_random() % 3);
    m.isFemale = false;
    m.isBaby = false;
    m.direction = dir;
    m.faceDir = (float)dir;
    m.baseScale = baseScaleForAnimal(at);
    m.scale = m.baseScale * S;
    m.x = (dir == 1) ? -48.0f * S : (float)W + 48.0f * S;
    m.y = y;
    m.targetY = (dir == 1) ? y : frand(H * 0.678f, H * 0.858f);
    m.isShy = (at == ANIMAL_FOX || at == ANIMAL_TANUKI || at == ANIMAL_SQUIRREL || at == ANIMAL_BEAR);
    m.baseSpeed = spd;
    m.animTime = frand(0, 6.28f);
    m.tailPhase = frand(0, 6.28f);
    m.actionState = 0;
    m.actionTimer = frand(2.5f, 4.2f);

    GroundAnimalEnt f = m;
    f.entityId = nextAnimalId++;
    f.variant = (uint8_t)((m.variant + 1) % 6);
    f.catColor = (CatColor)((m.catColor + 1) % 3);
    f.isFemale = true;
    f.baseScale = baseScaleForAnimal(at) * 0.92f;
    f.scale = f.baseScale * S;
    // Female approaches slightly behind or from the opposite side so they meet in the meadow!
    bool fromOpposite = (frand() < 0.55f);
    if (fromOpposite) {
        f.direction = -dir;
        f.faceDir = (float)f.direction;
        f.x = (f.direction == 1) ? -48.0f * S : (float)W + 48.0f * S;
        if (f.direction == 1) {
            f.y = frand(house.y + 25.0f * S, house.y + 34.0f * S);
            f.targetY = f.y;
        }
    } else {
        f.followId = m.entityId;
        f.followOffset = 28.0f * S;
        f.x = m.x - dir * 32.0f * S;
    }
    f.y = y + 2.0f * S;

    m.mateId = f.entityId;
    f.mateId = m.entityId;
    animals.push_back(m);
    animals.push_back(f);
    playAnimalVoice(at, 0.72f);
}

// =========================================================================
// VISUAL OWL (PERCHED ON TREE OR FLYING AT NIGHT)
// =========================================================================
void NatureScene::spawnOwl(int modeOverride) {
    owl.active = true;
    owl.isFlying = (modeOverride == 1) || (modeOverride < 0 && frand() < 0.45f);
    owl.scale = 1.35f * S;
    owl.life = 0.0f;
    owl.wingPhase = 0.0f;
    owl.blinkTimer = frand(2.0f, 4.5f);
    owl.headTurn = 0.0f;
    owl.hootTimer = 1.2f;

    if (owl.isFlying) {
        bool goRight = (frand() < 0.5f);
        owl.x = goRight ? -60.0f * S : (float)W + 60.0f * S;
        owl.y = frand(H * 0.16f, H * 0.38f);
        owl.vx = (goRight ? 1.0f : -1.0f) * frand(62.0f, 88.0f) * S;
        owl.vy = 0.0f;
        owl.maxLife = 24.0f;
    } else {
        // Perched cozily on an outer bough of the enlarged big tree!
        owl.x = W * 0.90f - 34.0f * S;
        owl.y = H * 0.56f - 44.0f * S;
        owl.vx = 0.0f;
        owl.vy = 0.0f;
        owl.maxLife = frand(18.0f, 30.0f);
    }
    if (sound) sound->triggerSfx(SFX_OWL_HOOT, 0.85f);
}

// =========================================================================
// SEASONAL & TIME-OF-DAY INSECTS
// =========================================================================
void NatureScene::spawnInsect(int typeOverride) {
    if (insects.size() >= 18) return;
    bool isN = (currentHourFloat < 6.0f || currentHourFloat >= 18.0f);
    InsectType it;

    if (typeOverride >= 0 && typeOverride <= (int)INSECT_RED_DRAGONFLY) {
        it = (InsectType)typeOverride;
    } else {
        // Strict authentic seasonal & time-of-day matching!
        if (activeSeason == SEASON_WINTER || weather == WEATHER_SNOW || isSevereWeather()) return;
        if (activeSeason == SEASON_SPRING) {
            if (isN) it = INSECT_CRICKET;
            else     it = (frand() < 0.65f) ? INSECT_BUTTERFLY : INSECT_LADYBUG;
        } else if (activeSeason == SEASON_SUMMER) {
            if (isN) {
                float r = frand();
                if (r < 0.35f)      it = INSECT_BEETLE;
                else if (r < 0.65f) it = INSECT_STAG;
                else                it = INSECT_CRICKET;
            } else {
                float r = frand();
                if (r < 0.28f)      it = INSECT_DRAGONFLY; // シオカラトンボ / オニヤンマ / ギンヤンマ!
                else if (r < 0.48f) it = INSECT_BUTTERFLY;
                else if (r < 0.60f) it = INSECT_LADYBUG;
                else if (r < 0.78f) it = INSECT_CICADA;
                else if (r < 0.90f) it = INSECT_GRASSHOPPER;
                else                it = (frand() < 0.5f) ? INSECT_BEETLE : INSECT_STAG;
            }
        } else { // SEASON_AUTUMN
            if (isN) {
                // Early autumn dusk (18:00..18:30) still has a lingering sunset Red Dragonfly; deep night has Suzumushi & Crickets!
                if (currentHourFloat <= 18.4f && frand() < 0.45f) it = INSECT_RED_DRAGONFLY;
                else it = (frand() < 0.55f) ? INSECT_SUZUMUSHI : INSECT_CRICKET;
            } else {
                // Iconic Autumn Red Dragonflies (赤とんぼ), especially abundant in golden autumn afternoon & sunset!
                float r = frand();
                bool sunsetBoost = (currentHourFloat >= 15.0f && currentHourFloat <= 18.2f);
                if (r < (sunsetBoost ? 0.65f : 0.48f)) it = INSECT_RED_DRAGONFLY;
                else if (r < 0.84f)                    it = INSECT_GRASSHOPPER;
                else                                   it = INSECT_BUTTERFLY;
            }
        }
    }

    InsectEnt ins;
    ins.type = it;
    ins.phase = frand(0, 6.283f);
    ins.life = 0.0f;
    ins.maxLife = frand(14.0f, 26.0f);
    ins.colorIdx = (uint8_t)(esp_random() % 4);
    ins.dir = (frand() < 0.5f) ? 1 : -1;
    ins.scale = frand(0.9f, 1.2f) * S;

    switch (it) {
        case INSECT_BUTTERFLY:
            ins.x = (ins.dir == 1) ? -20.0f * S : (float)W + 20.0f * S;
            ins.y = frand(H * 0.52f, H * 0.82f);
            ins.baseY = ins.y;
            ins.vx = ins.dir * frand(18.0f, 30.0f) * S;
            ins.vy = 0.0f;
            ins.state = 0;
            break;
        case INSECT_DRAGONFLY:
        case INSECT_RED_DRAGONFLY:
            // Sleek seasonal dragonfly gliding smoothly over the pond, meadow & susuki with signature midair hovering!
            ins.x = (ins.dir == 1) ? -24.0f * S : (float)W + 24.0f * S;
            ins.y = frand(H * 0.42f, H * 0.72f);
            ins.baseY = ins.y;
            ins.vx = ins.dir * frand(28.0f, 44.0f) * S;
            ins.vy = 0.0f;
            ins.hopTimer = frand(2.2f, 4.8f); // Time until first signature midair hover!
            ins.maxLife = frand(20.0f, 32.0f);
            ins.colorIdx = (uint8_t)(esp_random() % 3); // Summer: 0=シオカラトンボ, 1=オニヤンマ, 2=ギンヤンマ
            if (it == INSECT_DRAGONFLY && ins.colorIdx == 1) ins.scale = frand(1.15f, 1.32f) * S; // Giant Oniyanma!
            else ins.scale = frand(0.98f, 1.18f) * S;
            ins.state = 0; // 0:gliding cruise, 1:midair hovering!
            break;
        case INSECT_LADYBUG:
            ins.x = frand(W * 0.12f, W * 0.86f);
            ins.y = frand(H * 0.82f, H * 0.92f);
            ins.baseY = ins.y;
            ins.vx = ins.dir * frand(4.5f, 8.0f) * S;
            ins.state = 0;
            break;
        case INSECT_BEETLE:
        case INSECT_STAG:
            // Perched clearly on the enlarged right-side tree trunk!
            ins.x = W * 0.90f + frand(-8.5f, 8.5f) * S;
            ins.y = H * 0.56f + frand(-4.0f, 24.0f) * S;
            ins.baseY = ins.y;
            ins.vx = 0.0f;
            ins.vy = frand(-4.5f, 4.5f) * S;
            ins.state = 1; // crawling on tree trunk!
            break;
        case INSECT_CICADA:
            ins.x = W * 0.90f + frand(-8.0f, 8.0f) * S;
            ins.y = H * 0.56f + frand(-10.0f, 16.0f) * S;
            ins.baseY = ins.y;
            ins.state = 1;
            if (sound) {
                bool dusk = (currentHourFloat >= 16.0f && currentHourFloat <= 19.2f);
                sound->triggerSfx(dusk ? SFX_HIGURASHI : SFX_CICADA_DAY, 0.72f);
            }
            break;
        case INSECT_GRASSHOPPER:
            ins.x = frand(W * 0.10f, W * 0.82f);
            ins.baseY = frand(H * 0.83f, H * 0.93f);
            ins.y = ins.baseY;
            ins.hopTimer = frand(0.6f, 2.2f);
            ins.state = 1;
            break;
        case INSECT_CRICKET:
        case INSECT_SUZUMUSHI:
            ins.x = frand(W * 0.08f, W * 0.88f);
            ins.baseY = frand(H * 0.85f, H * 0.94f);
            ins.y = ins.baseY;
            ins.chirpTimer = frand(0.5f, 2.0f);
            ins.state = 1;
            if (sound) {
                sound->triggerSfx((it == INSECT_SUZUMUSHI) ? SFX_SUZUMUSHI : SFX_CRICKET, 0.82f);
            }
            break;
    }
    insects.push_back(ins);
}

// =========================================================================
// ULTRA-RARE UFO + ALIEN PLAY & NEAR-ABDUCTION SCARE EVENTS
// =========================================================================
void NatureScene::spawnUfoEvent(bool abductionScare) {
    ufo = UfoEventState{};
    ufo.active = true;
    ufo.isAbductionScare = abductionScare;
    ufo.phase = 0;
    bool fromLeft = (frand() < 0.55f);
    ufo.x = fromLeft ? -140.0f * S : (float)W + 140.0f * S;
    ufo.y = H * 0.14f;
    ufo.hoverX = frand(W * 0.36f, W * 0.52f);
    ufo.hoverY = H * 0.29f;
    ufo.phaseTimer = 0.0f;
    ufo.alienX = ufo.hoverX;
    ufo.alienY = ufo.hoverY + 18.0f * S;

    // Clear current residents and send BOTH Parent AND Child outside ("なんだ？")!
    house.residents.clear();
    house.ropeActive = false;
    float s = S;
    ResidentStyle pStyle = (frand() < 0.5f) ? STYLE_DAD : STYLE_MOM;

    ResidentEnt first, second;
    if (abductionScare) {
        // Parent stands directly under the UFO beam (almost abducted!) while Child watches & reacts beside them!
        first.style = pStyle;
        first.isChild = false;
        first.scale = (pStyle == STYLE_MOM ? 1.66f : 1.78f) * s;
        first.targetX = ufo.hoverX;
        first.exitDelay = 0.70f;

        second.style = STYLE_CHILD;
        second.isChild = true;
        second.scale = 1.28f * s;
        second.targetX = ufo.hoverX + 38.0f * s;
        second.exitDelay = 1.15f;
    } else {
        // Child rushes out eagerly right beside the Alien, with Parent coming out right behind!
        first.style = STYLE_CHILD;
        first.isChild = true;
        first.scale = 1.28f * s;
        first.targetX = ufo.hoverX + 26.0f * s;
        first.exitDelay = 0.70f;

        second.style = pStyle;
        second.isChild = false;
        second.scale = (pStyle == STYLE_MOM ? 1.66f : 1.78f) * s;
        second.targetX = ufo.hoverX + 52.0f * s;
        second.exitDelay = 1.15f;
    }

    auto initWatcher = [&](ResidentEnt& r) {
        r.action = RES_ACT_UFO_WATCH;
        r.role = ROLE_NONE;
        r.partnerIdx = -1;
        r.doorStepX = house.x;
        r.insideX = house.x + 7.5f * house.scale;
        r.x = r.insideX;
        r.baseY = house.y;
        r.y = r.baseY;
        r.state = 0;
        r.facingLeft = true;
        r.faceDir = -1.0f;
        r.timer = 40.0f;
    };
    initWatcher(first);
    initWatcher(second);
    house.residents.push_back(first);
    house.residents.push_back(second);

    if (sound) sound->triggerSfx(SFX_UFO_ZOOM, 0.75f);
}

// =========================================================================
// PARENT & CHILD SNOWMAN BUILDING + GRADUAL MELTING
// =========================================================================
void NatureScene::spawnFamilySnowman(bool forceDebugSnow) {
    if (forceDebugSnow) {
        // Debug menu preview: blanket the meadow & roofs with genuine accumulated snow first!
        if (snowLevel < 0.75f) {
            snowLevel = 0.80f;
            resetSnowZones(0.55f);
        }
    } else if (snowLevel < 0.68f) {
        // Real-world guard: NEVER build a snowman when snow hasn't genuinely fallen & accumulated on the ground!
        return;
    }

    house.residents.clear();
    house.ropeActive = false;
    house.doorOpen = 0.0f;

    float spotX = frand(W * 0.36f, W * 0.50f);
    snowman = SnowmanState{};
    snowman.active = true;
    snowman.stage = 0; // Nothing visible yet until Parent & Child reach the snow and start rolling!
    snowman.x = spotX;
    snowman.y = house.y;
    snowman.scale = 1.45f * S;
    snowman.botX = spotX + 62.0f * S;
    snowman.botR = 2.4f * snowman.scale;
    snowman.headX = spotX - 54.0f * S;
    snowman.headR = 1.8f * snowman.scale;
    snowman.headY = house.y - snowman.headR;
    snowman.stageT = 0.0f;
    snowman.buildProgress = 0.0f;
    snowman.meltProgress = 0.0f;
    snowman.scarfColorIdx = (uint8_t)(esp_random() % 3);

    ResidentStyle pStyle = (frand() < 0.5f) ? STYLE_MOM : STYLE_DAD;
    // Child walks to left snow-rolling start; Parent walks to right snow-rolling start!
    ResidentEnt child;
    child.style = STYLE_CHILD; child.isChild = true; child.action = RES_ACT_BUILD_SNOWMAN;
    child.scale = 1.28f * S; child.doorStepX = house.x; child.insideX = house.x + 7.5f * house.scale;
    child.x = child.insideX; child.baseY = house.y; child.y = house.y;
    child.targetX = spotX - 66.0f * S;
    child.state = 0; child.exitDelay = 0.0f; child.facingLeft = true; child.faceDir = -1.0f;

    ResidentEnt parent;
    parent.style = pStyle; parent.isChild = false; parent.action = RES_ACT_BUILD_SNOWMAN;
    parent.scale = (pStyle == STYLE_MOM ? 1.66f : 1.78f) * S;
    parent.doorStepX = house.x; parent.insideX = house.x + 7.5f * house.scale;
    parent.x = parent.insideX; parent.baseY = house.y; parent.y = house.y;
    parent.targetX = spotX + 74.0f * S;
    parent.state = 0; parent.exitDelay = 0.55f; parent.facingLeft = true; parent.faceDir = -1.0f;

    house.residents.push_back(child);
    house.residents.push_back(parent);
}

// =========================================================================
// UPDATE ALL WILDLIFE, NUZZLING, OWL, INSECTS, UFO & MELTING SNOWMAN
// =========================================================================
void NatureScene::updateWildlifeAndSpecials(float dt, bool isNight) {
    // 1. Update Owl
    if (owl.active) {
        owl.life += dt;
        owl.blinkTimer -= dt;
        if (owl.blinkTimer < -0.18f) owl.blinkTimer = frand(2.6f, 5.5f);
        owl.hootTimer -= dt;
        if (owl.hootTimer <= 0.0f) {
            owl.hootTimer = frand(6.5f, 12.0f);
            if (sound) sound->triggerSfx(SFX_OWL_HOOT, 0.75f);
        }
        if (owl.isFlying) {
            owl.wingPhase += dt * 7.2f;
            owl.x += owl.vx * dt;
            owl.y += sinf(owl.wingPhase * 0.5f) * 14.0f * S * dt;
            if (owl.x < -120.0f * S || owl.x > W + 120.0f * S) owl.active = false;
        } else {
            owl.headTurn = sinf(owl.life * 0.85f) * 0.8f;
            if (owl.life >= owl.maxLife || (!isNight && owl.life > 4.0f)) owl.active = false;
        }
    }

    // 2. Update Seasonal Insects
    for (auto& ins : insects) {
        ins.life += dt;
        ins.phase += dt * (ins.type == INSECT_BUTTERFLY ? 13.0f : 8.0f);
        if (ins.life >= ins.maxLife) { ins.alive = false; continue; }

        switch (ins.type) {
            case INSECT_BUTTERFLY:
                ins.x += (ins.vx + sinf(ins.phase * 0.25f) * 16.0f * S) * dt;
                ins.y = ins.baseY + sinf(ins.phase * 0.45f) * 24.0f * S + cosf(ins.phase * 0.22f) * 12.0f * S;
                if (ins.x < -50.0f * S || ins.x > W + 50.0f * S) ins.alive = false;
                break;
            case INSECT_DRAGONFLY:
            case INSECT_RED_DRAGONFLY: {
                // Authentic dragonfly flight: smooth darting glides interspersed with dead-steady midair hovering ("ホバリング")!
                ins.hopTimer -= dt;
                if (ins.state == 0) {
                    // Sleek gliding flight with gentle altitude shift
                    ins.x += ins.vx * dt;
                    ins.y += (ins.baseY + sinf(ins.phase * 0.28f) * 9.0f * S - ins.y) * fminf(1.0f, dt * 2.2f);
                    if (ins.hopTimer <= 0.0f && ins.x > W * 0.10f && ins.x < W * 0.90f) {
                        ins.state = 1; // Pause dead-steady in midair hovering!
                        ins.hopTimer = frand(1.3f, 2.7f);
                    }
                } else {
                    // Signature steady midair hover with micro-bobbing, then dart off at a fresh height!
                    ins.y += sinf(ins.phase * 0.9f) * 1.4f * S * dt;
                    if (ins.hopTimer <= 0.0f) {
                        ins.state = 0;
                        ins.hopTimer = frand(2.2f, 4.6f);
                        // Occasionally reverse smoothly to patrol over the pond & meadow!
                        if ((ins.x > W * 0.84f && ins.dir == 1) || (ins.x < W * 0.16f && ins.dir == -1) ||
                            (ins.life < ins.maxLife * 0.65f && frand() < 0.32f)) {
                            ins.dir = -ins.dir;
                        }
                        ins.vx = ins.dir * frand(28.0f, 44.0f) * S;
                        ins.baseY = constrain(ins.baseY + frand(-28.0f, 28.0f) * S, H * 0.38f, H * 0.74f);
                    }
                }
                if (ins.x < -55.0f * S || ins.x > W + 55.0f * S) ins.alive = false;
                break;
            }
            case INSECT_LADYBUG: {
                // Gentle natural ladybug crawl with soft pause-and-go rhythm (NEVER zooming like a racecar!)
                float crawlPulse = 0.35f + 0.65f * fmaxf(0.0f, sinf(ins.phase * 0.32f));
                ins.x += ins.vx * crawlPulse * dt;
                ins.y = ins.baseY + sinf(ins.phase * 0.35f) * 2.2f * S;
                if (ins.x < W * 0.05f || ins.x > W * 0.94f) { ins.dir = -ins.dir; ins.vx = -ins.vx; }
                break;
            }
            case INSECT_BEETLE:
            case INSECT_STAG:
                // Slowly crawl up and down the enlarged tree trunk!
                ins.y += ins.vy * dt;
                if (ins.y < H * 0.48f || ins.y > H * 0.69f) ins.vy = -ins.vy;
                break;
            case INSECT_CICADA:
                // Vibrates on tree trunk; sometimes buzzes away near end of life!
                if (ins.life > ins.maxLife - 2.5f) {
                    ins.state = 0;
                    ins.x -= 58.0f * S * dt;
                    ins.y -= 24.0f * S * dt;
                }
                break;
            case INSECT_GRASSHOPPER:
                if (ins.state == 1) {
                    ins.hopTimer -= dt;
                    if (ins.hopTimer <= 0.0f) {
                        ins.state = 2;
                        if (ins.x < W * 0.14f) ins.dir = 1;
                        else if (ins.x > W * 0.86f) ins.dir = -1;
                        else if (frand() < 0.35f) ins.dir = -ins.dir;
                        ins.vx = ins.dir * frand(30.0f, 48.0f) * S;
                        ins.vy = -frand(52.0f, 76.0f) * S;
                    }
                } else {
                    ins.x += ins.vx * dt;
                    ins.y += ins.vy * dt;
                    ins.vy += 210.0f * S * dt;
                    if (ins.y >= ins.baseY) {
                        ins.y = ins.baseY;
                        ins.state = 1;
                        ins.hopTimer = frand(0.9f, 2.8f);
                    }
                }
                break;
            case INSECT_CRICKET:
            case INSECT_SUZUMUSHI:
                ins.chirpTimer -= dt;
                if (ins.chirpTimer <= -1.4f) ins.chirpTimer = frand(1.2f, 3.0f);
                break;
        }
    }
    insects.erase(std::remove_if(insects.begin(), insects.end(), [](const InsectEnt& e){ return !e.alive; }), insects.end());

    // 3. Update Snowman (physically rolled by Parent & Child -> lifted -> decorated -> persists & slowly melts!)
    if (snowman.active) {
        if (snowman.stage < 4) {
            bool childReady = false, parentReady = false;
            ResidentEnt* childPtr = nullptr;
            ResidentEnt* parentPtr = nullptr;
            for (auto& res : house.residents) {
                if (!res.alive || res.action != RES_ACT_BUILD_SNOWMAN) continue;
                if (res.isChild) { childPtr = &res; if (res.state == 4) childReady = true; }
                else             { parentPtr = &res; if (res.state == 4) parentReady = true; }
            }
            if (!childPtr && !parentPtr) {
                // Builders left early (e.g. storm); keep completed or cancel incomplete
                if (snowman.stage < 3) snowman.active = false;
                else { snowman.stage = 4; snowman.buildProgress = 1.0f; }
            } else if (snowman.stage == 0) {
                if (childReady && parentReady) {
                    snowman.stage = 1;
                    snowman.stageT = 0.0f;
                    if (sound) sound->triggerSfx(SFX_SNOW_PAT, 0.78f);
                }
            } else if (snowman.stage == 1) {
                // Stage 1: Parent rolls big bottom snowball leftwards; Child rolls smaller head snowball rightwards!
                snowman.stageT = fminf(1.0f, snowman.stageT + dt * 0.23f);
                float t = snowman.stageT;
                float s = snowman.scale;
                snowman.botX = (snowman.x + 62.0f * S) + (snowman.x - (snowman.x + 62.0f * S)) * t;
                snowman.botR = (2.4f + 7.2f * t) * s;
                snowman.botRollAng -= dt * 4.2f;

                snowman.headX = (snowman.x - 54.0f * S) + ((snowman.x - 17.0f * S) - (snowman.x - 54.0f * S)) * t;
                snowman.headR = (1.8f + 4.8f * t) * s;
                snowman.headY = snowman.y - snowman.headR * 0.90f;
                snowman.headRollAng += dt * 4.8f;

                if (parentPtr) {
                    parentPtr->x = snowman.botX + snowman.botR + 5.8f * S;
                    parentPtr->facingLeft = true;
                }
                if (childPtr) {
                    childPtr->x = snowman.headX - snowman.headR - 4.8f * S;
                    childPtr->facingLeft = false;
                }
                snowPatSfxTimer -= dt;
                if (snowPatSfxTimer <= 0.0f) {
                    snowPatSfxTimer = frand(0.55f, 0.95f);
                    if (sound) sound->triggerSfx(SFX_SNOW_PAT, 0.72f);
                    // Subtle snow powder kicking up as they roll!
                    if (seasonalParticles.size() < 48) {
                        SeasonalParticle d;
                        d.kind = PARTICLE_SNOW_DUST;
                        d.x = snowman.botX + frand(-4.0f, 6.0f) * S;
                        d.y = snowman.y - frand(2.0f, 6.0f) * S;
                        d.vx = frand(8.0f, 22.0f) * S;
                        d.vy = frand(-18.0f, -6.0f) * S;
                        d.phase = frand(0, 6.28f); d.rotSpeed = 2.0f;
                        d.size = frand(1.3f, 2.2f) * S;
                        d.life = 0.0f; d.maxLife = 0.85f;
                        seasonalParticles.push_back(d);
                    }
                }
                snowman.buildProgress = t * 0.45f;
                if (snowman.stageT >= 1.0f) {
                    snowman.stage = 2;
                    snowman.stageT = 0.0f;
                    if (sound) sound->triggerSfx(SFX_SNOW_PAT, 0.82f);
                }
            } else if (snowman.stage == 2) {
                // Stage 2: Lift the rolled head snowball smoothly in an arc ("よいしょ！") onto top of base snowball!
                snowman.stageT = fminf(1.0f, snowman.stageT + dt * 0.55f);
                float t = snowman.stageT;
                float smoothT = t * t * (3.0f - 2.0f * t);
                float startX = snowman.x - 17.0f * S;
                float startY = snowman.y - snowman.headR * 0.90f;
                float botTopY = snowman.y - snowman.botR * 1.66f;
                float endY = botTopY - snowman.headR * 0.65f;
                float arcLift = sinf(smoothT * 3.14159f) * 14.0f * S;
                snowman.headX = startX + (snowman.x - startX) * smoothT;
                snowman.headY = startY + (endY - startY) * smoothT - arcLift;
                if (childPtr)  { childPtr->x += ((snowman.x - 16.0f * S) - childPtr->x) * fminf(1.0f, dt * 5.0f); childPtr->facingLeft = false; }
                if (parentPtr) { parentPtr->x += ((snowman.x + 14.5f * S) - parentPtr->x) * fminf(1.0f, dt * 5.0f); parentPtr->facingLeft = true; }
                snowman.buildProgress = 0.45f + smoothT * 0.25f;
                if (snowman.stageT >= 1.0f) {
                    snowman.stage = 3;
                    snowman.stageT = 0.0f;
                    if (sound) sound->triggerSfx(SFX_SNOW_PAT, 0.78f);
                }
            } else if (snowman.stage == 3) {
                // Stage 3: Decorate step-by-step (scarf & eyes -> carrot nose & twig arms -> bucket hat!)
                snowman.stageT = fminf(1.0f, snowman.stageT + dt * 0.34f);
                if (childPtr)  childPtr->facingLeft = false;
                if (parentPtr) parentPtr->facingLeft = true;
                snowPatSfxTimer -= dt;
                if (snowPatSfxTimer <= 0.0f) {
                    snowPatSfxTimer = 0.85f;
                    if (sound) sound->triggerSfx(SFX_SNOW_PAT, 0.62f);
                }
                snowman.buildProgress = 0.70f + snowman.stageT * 0.30f;
                if (snowman.stageT >= 1.0f) {
                    snowman.stage = 4;
                    snowman.buildProgress = 1.0f;
                    if (sound) sound->triggerSfx(SFX_TAG_POP, 0.80f);
                    // Let builders celebrate for 2.2 seconds before walking home!
                    if (childPtr)  childPtr->timer = 2.2f;
                    if (parentPtr) parentPtr->timer = 2.2f;
                }
            }
        } else {
            // Stage 4: Realistic physics-driven snowman melting!
            // - Actively snowing: snow refreshes/preserves the snowman (does NOT melt!)
            // - Freezing (<= 0C): stays solid (only microscopic sublimation in direct midday sun)
            // - Sunny & warm: melts noticeably faster proportionally to temperature & direct sunlight!
            // - Cold/cloudy/night: melts very slowly over many real hours!
            float tempC = getEffectiveTempC();
            bool isDaySun = (currentHourFloat >= 7.5f && currentHourFloat <= 16.5f) && (weather == WEATHER_CLEAR);
            bool isRainy  = (weather == WEATHER_RAIN || weather == WEATHER_DRIZZLE || weather == WEATHER_THUNDERSTORM);
            if (weather == WEATHER_SNOW) {
                snowman.meltProgress = fmaxf(0.0f, snowman.meltProgress - dt * 0.0005f);
            } else if (tempC <= 0.0f) {
                if (isDaySun) snowman.meltProgress += dt * 0.000007f; // freezing clear sun: ~40h
            } else {
                // Base thermal rate scaled smoothly by above-freezing temperature
                float meltRate = tempC * 0.0000065f; // at 5C overcast/night -> ~8.5h; at 2C -> ~21h
                if (isDaySun) {
                    // Direct sunshine warms the snow strongly (~2.4x faster on sunny days!)
                    meltRate = (meltRate + 0.000038f) * 2.25f; // 18C sunny -> ~1.1h, 10C sunny -> ~1.6h, 4C sunny -> ~2.6h
                } else if (weather == WEATHER_PARTLY_CLOUDY && currentHourFloat >= 8.0f && currentHourFloat <= 16.0f) {
                    meltRate *= 1.25f;
                }
                if (isRainy && tempC > 1.5f) {
                    meltRate *= 1.90f; // Warm rain washes snow away faster
                }
                if (activeSeason == SEASON_SUMMER) meltRate *= 1.35f;
                meltRate = constrain(meltRate, 0.000008f, 0.00045f);
                snowman.meltProgress += dt * meltRate;
                if (snowman.meltProgress >= 1.0f) snowman.active = false;
            }
        }
    }

    // 4. Update Ultra-Rare UFO Event State Machine
    if (ufo.active) {
        ufo.lightPhase += dt * 6.5f;
        ufo.phaseTimer += dt;
        ResidentEnt* human = (!house.residents.empty() && house.residents[0].action == RES_ACT_UFO_WATCH)
                                 ? &house.residents[0] : nullptr;

        switch (ufo.phase) {
            case 0: { // Smooth approach to hover spot
                float dx = ufo.hoverX - ufo.x;
                float dy = ufo.hoverY - ufo.y;
                ufo.x += dx * fminf(1.0f, dt * 2.1f);
                ufo.y += dy * fminf(1.0f, dt * 2.1f);
                ufo.tilt = constrain(dx * 0.0025f, -0.25f, 0.25f);
                if (fabsf(dx) < 8.0f * S && ufo.phaseTimer > 1.8f) {
                    ufo.phase = 1;
                    ufo.phaseTimer = 0.0f;
                    ufo.humanQuestionMark = true;
                }
                break;
            }
            case 1: { // Hover gently while curious Parent & Child walk out ("なんだ？")
                ufo.y = ufo.hoverY + sinf(ufo.lightPhase * 0.45f) * 5.0f * S;
                ufo.tilt = sinf(ufo.lightPhase * 0.35f) * 0.06f;
                bool allArrived = true;
                for (const auto& res : house.residents) {
                    if (res.alive && res.action == RES_ACT_UFO_WATCH && res.state < 4) {
                        allArrived = false;
                        break;
                    }
                }
                if (allArrived && ufo.phaseTimer > 1.1f) {
                    ufo.phase = 2;
                    ufo.phaseTimer = 0.0f;
                    ufo.humanQuestionMark = false;
                    if (ufo.isAbductionScare) ufo.humanExclaimMark = true;
                    if (sound) sound->triggerSfx(SFX_UFO_BEAM, 0.90f);
                }
                break;
            }
            case 2: { // Yellow tractor beam ("ういーん") -> Alien descends OR Human almost abducted!
                ufo.y = ufo.hoverY + sinf(ufo.lightPhase * 0.5f) * 3.5f * S;
                ufo.tilt = 0.0f;
                if (!ufo.isAbductionScare) {
                    ufo.beamAlpha = fminf(1.0f, ufo.beamAlpha + dt * 1.6f);
                    ufo.beamFlicker = 0.92f + 0.08f * sinf(ufo.lightPhase * 3.0f);
                    float prog = constrain((ufo.phaseTimer - 0.35f) / 2.2f, 0.0f, 1.0f);
                    ufo.alienAlpha = fminf(1.0f, prog * 2.0f);
                    ufo.alienX = ufo.x;
                    ufo.alienY = (ufo.y + 16.0f * S) + (house.y - (ufo.y + 16.0f * S)) * prog;
                    if (prog >= 1.0f) {
                        ufo.phase = 3;
                        ufo.phaseTimer = 0.0f;
                        if (sound) sound->triggerSfx(SFX_ALIEN_CHIRP, 0.85f);
                    }
                } else {
                    // Near-Abduction Scare: lift human up into the yellow beam, then beam sputters & safely drops them!
                    if (ufo.phaseTimer < 2.6f) {
                        ufo.beamAlpha = fminf(1.0f, ufo.beamAlpha + dt * 2.2f);
                        ufo.beamFlicker = 0.90f + 0.10f * sinf(ufo.lightPhase * 4.0f);
                        float liftP = constrain((ufo.phaseTimer - 0.25f) / 2.2f, 0.0f, 1.0f);
                        ufo.humanLiftY = liftP * 68.0f * S + sinf(ufo.phaseTimer * 7.0f) * 3.0f * S;
                    } else if (ufo.phaseTimer < 3.6f) {
                        // Beam flickers/sputters! ("あれっ？落ちるー！")
                        ufo.beamFlicker = (sinf(ufo.phaseTimer * 42.0f) > 0.0f) ? 0.85f : 0.15f;
                        ufo.humanLiftY = fmaxf(0.0f, ufo.humanLiftY - 125.0f * S * dt);
                        if (ufo.humanLiftY <= 0.1f && ufo.beamAlpha > 0.05f) {
                            ufo.beamAlpha = fmaxf(0.0f, ufo.beamAlpha - dt * 4.0f);
                        }
                    } else {
                        ufo.beamAlpha = 0.0f;
                        ufo.humanLiftY = 0.0f;
                        ufo.humanExclaimMark = false;
                        ufo.phase = 3;
                        ufo.phaseTimer = 0.0f;
                        if (sound) sound->triggerSfx(SFX_TAG_POP, 0.8f);
                    }
                }
                break;
            }
            case 3: { // Alien & Human play joyfully together! (Or human catches breath after near-abduction!)
                ufo.beamAlpha = fmaxf(0.0f, ufo.beamAlpha - dt * 2.2f);
                ufo.y = ufo.hoverY + sinf(ufo.lightPhase * 0.45f) * 4.5f * S;
                if (!ufo.isAbductionScare) {
                    // Alien & Human jump, dance & wave happily together!
                    ufo.alienJumpY = fabsf(sinf(ufo.phaseTimer * 5.2f)) * 14.0f * S;
                    ufo.alienX = ufo.hoverX + sinf(ufo.phaseTimer * 1.8f) * 14.0f * S;
                    if (fmodf(ufo.phaseTimer, 2.2f) < dt && sound) {
                        sound->triggerSfx(SFX_ALIEN_CHIRP, 0.78f);
                    }
                    if (ufo.phaseTimer >= 5.6f) {
                        ufo.phase = 4;
                        ufo.phaseTimer = 0.0f;
                        ufo.alienJumpY = 0.0f;
                        if (sound) sound->triggerSfx(SFX_UFO_BEAM, 0.85f);
                    }
                } else {
                    // UFO wobbles sheepishly, then leaves!
                    ufo.tilt = sinf(ufo.phaseTimer * 9.0f) * 0.14f;
                    if (ufo.phaseTimer >= 1.8f) {
                        ufo.phase = 5;
                        ufo.phaseTimer = 0.0f;
                        if (sound) sound->triggerSfx(SFX_UFO_ZOOM, 0.85f);
                    }
                }
                break;
            }
            case 4: { // Yellow beam returns -> Alien floats back up into UFO!
                ufo.beamAlpha = fminf(1.0f, ufo.beamAlpha + dt * 2.0f);
                ufo.beamFlicker = 0.92f + 0.08f * sinf(ufo.lightPhase * 3.0f);
                ufo.alienX += (ufo.x - ufo.alienX) * fminf(1.0f, dt * 6.0f);
                float prog = constrain((ufo.phaseTimer - 0.25f) / 2.1f, 0.0f, 1.0f);
                ufo.alienY = house.y + ((ufo.y + 16.0f * S) - house.y) * prog;
                ufo.alienAlpha = 1.0f - fmaxf(0.0f, (prog - 0.65f) / 0.35f);
                if (prog >= 1.0f) {
                    ufo.alienAlpha = 0.0f;
                    ufo.phase = 5;
                    ufo.phaseTimer = 0.0f;
                    if (sound) sound->triggerSfx(SFX_UFO_ZOOM, 0.90f);
                }
                break;
            }
            case 5: { // Beam off -> UFO zips away into the sky; Parent & Child walk back home!
                ufo.beamAlpha = fmaxf(0.0f, ufo.beamAlpha - dt * 3.5f);
                ufo.tilt = -0.26f;
                ufo.x -= (140.0f + ufo.phaseTimer * 260.0f) * S * dt;
                ufo.y -= (65.0f + ufo.phaseTimer * 120.0f) * S * dt;
                if (ufo.phaseTimer > 0.9f) {
                    for (auto& res : house.residents) {
                        if (res.alive && res.action == RES_ACT_UFO_WATCH && res.state == 4) {
                            res.timer = 0.0f;
                        }
                    }
                }
                if (ufo.x < -180.0f * S || ufo.y < -120.0f * S || ufo.phaseTimer > 3.5f) {
                    ufo.active = false;
                }
                break;
            }
        }
    }
}

// =========================================================================
// DRAWING NEW ANIMALS (DOG, SHEEP, GOAT, HORSE, CHICKEN, CHICK, BEAR, SQUIRREL)
// =========================================================================
void NatureScene::drawNewGroundAnimal(uint16_t* fb, const GroundAnimalEnt& a) {
    float dir = a.faceDir;
    float s = a.scale;
    float wb = a.walkBlend;
    bool isNuzzling = (a.actionState == 3 && a.nuzzleTouching && a.nuzzleTimer > 0.0f);
    // Strictly forward-leaning cheek rub (0 .. +2.4*s, NEVER pulling backward!) with gentle affectionate head nod!
    float nuzzleRub = isNuzzling ? ((0.5f + 0.5f * sinf(a.tailPhase * 1.45f)) * 2.4f * s) : 0.0f;
    float nuzzleBob = isNuzzling ? (cosf(a.tailPhase * 1.45f) * 0.9f * s) : 0.0f;

    float rabHopArc = 0.0f;
    float rabHopU = 1.0f;
    if (a.type == ANIMAL_RABBIT && wb > 0.05f) {
        rabHopU = fmodf(a.animTime * 0.42f, 1.0f);
        if (rabHopU < 0.44f) {
            rabHopArc = sinf((rabHopU / 0.44f) * 3.1415926f);
        }
    }
    float bounce = (a.type == ANIMAL_RABBIT)
        ? (rabHopArc * 6.4f * s * wb)
        : (fabsf(sinf(a.animTime)) * ((a.type == ANIMAL_SQUIRREL || a.type == ANIMAL_CHICK) ? 3.2f : 1.8f) * s * wb);
    bool inWater = isPointInPondWater(a.x, a.y);
    float waterSink = inWater ? (3.2f * s) : 0.0f;
    float drinkDip = (a.actionState == 7) ? (3.6f * s * (0.65f + 0.35f * sinf(a.drinkTimer * 4.5f))) : 0.0f;
    float ox = a.x;
    float groundY = a.y + waterSink;
    float bodyY = groundY - bounce + drinkDip * 0.35f + nuzzleBob;

    auto tx = [&](float lx) { return ox + lx * dir; };
    auto ty = [&](float ly) { return bodyY + ly; };

    // Real Sun/Moon directional cast shadow for wild ground animals (vanishes completely in cloudy/rainy!)
    if (!inWater) {
        float hEst = (a.type == ANIMAL_HORSE || a.type == ANIMAL_BEAR) ? (26.0f * s) : (15.0f * s);
        float wEst = (a.type == ANIMAL_HORSE || a.type == ANIMAL_BEAR) ? (13.0f * s) : (8.5f * s);
        drawGroundCastShadow(fb, a.x, a.y, wEst, 2.2f * s, hEst, 0.82f);
    }

    auto drawLeg = [&](float hipLx, float hipLy, float legLen, float phase, bool isFront, uint16_t col, float thick) {
        float swing = sinf(a.animTime + phase) * 0.48f * wb;
        float lift  = fmaxf(0.0f, cosf(a.animTime + phase)) * 0.28f * wb;
        float upperLen = legLen * 0.52f;
        float lowerLen = legLen * 0.50f;
        float upperAng = swing * 0.85f + (isFront ? 0.08f : -0.10f) * wb;
        float kneeAng  = upperAng + (isFront ? -0.35f : 0.35f) * lift;
        float hx = tx(hipLx), hy = ty(hipLy);
        float kx = hx + sinf(upperAng) * upperLen * dir;
        float ky = hy + cosf(upperAng) * upperLen;
        float px = kx + sinf(kneeAng) * lowerLen * dir;
        float py = ky + cosf(kneeAng) * lowerLen - lift * legLen * 0.25f;
        if (py > groundY) py = groundY;
        drawLineBlend(fb, W, H, hx, hy, kx, ky, col, 1.0f, thick);
        drawLineBlend(fb, W, H, kx, ky, px, py, col, 1.0f, fmaxf(1.1f, thick * 0.86f));
        fillCircleBlend(fb, W, H, px + 0.5f * s * dir, py, thick * 0.48f, col, 1.0f);
    };

    switch (a.type) {
        case ANIMAL_DOG: {
            // 5 friendly countryside dog coats (Shiba tan, White, Golden Retriever, Chocolate Lab, Spotted — NO dark wolf-like coat!)
            static const uint16_t DOG_FUR[5] = {
                rgb565(222, 162, 86), rgb565(246, 242, 234), rgb565(234, 188, 108),
                rgb565(146, 94, 56),  rgb565(244, 238, 228)
            };
            uint8_t dv = a.variant % 5;
            uint16_t fur   = DOG_FUR[dv];
            uint16_t shade = lerp565(fur, rgb565(68, 46, 30), 0.30f);
            uint16_t cream = rgb565(250, 242, 224);
            uint16_t collar= (dv == 3 || dv == 2) ? rgb565(56, 152, 224) : rgb565(225, 58, 58);
            float legLen = 8.4f * s, legT = fmaxf(1.6f, 2.5f * s);
            drawLeg(-6.8f * s, -8.0f * s, legLen, 3.14159f, false, shade, legT);
            drawLeg( 6.4f * s, -8.0f * s, legLen, 0.0f,     true,  shade, legT);
            // Happy wagging tail!
            float wag = sinf(a.tailPhase * 1.8f) * 2.8f * s;
            drawLineBlend(fb, W, H, tx(-11.0f * s), ty(-12.5f * s), tx(-15.5f * s + wag * 0.5f), ty(-20.0f * s), fur, 1.0f, fmaxf(1.8f, 3.2f * s));
            fillCircleBlend(fb, W, H, tx(-13.5f * s + wag), ty(-21.0f * s), 2.8f * s, fur, 1.0f);
            // Body, cream belly, spotted patch for dv==4, collar, friendly round head & soft floppy/rounded ears!
            fillEllipseRot(fb, W, H, tx(0), ty(-11.5f * s), 12.2f * s, 6.4f * s, 0, fur);
            if (dv == 4) {
                fillCircleBlend(fb, W, H, tx(-2.5f * s), ty(-13.5f * s), 4.2f * s, rgb565(132, 84, 52), 1.0f);
                fillCircleBlend(fb, W, H, tx( 3.2f * s), ty(-10.8f * s), 2.8f * s, rgb565(132, 84, 52), 1.0f);
            }
            fillEllipseRot(fb, W, H, tx(1.0f * s), ty(-9.2f * s), 8.0f * s, 3.2f * s, 0, cream);
            drawLineBlend(fb, W, H, tx(6.0f * s), ty(-13.5f * s), tx(10.5f * s), ty(-12.2f * s), collar, 1.0f, fmaxf(1.5f, 2.2f * s));
            fillCircleBlend(fb, W, H, tx(10.5f * s + nuzzleRub), ty(-17.6f * s), 6.2f * s, fur, 1.0f);
            fillEllipseRot(fb, W, H, tx(15.2f * s + nuzzleRub), ty(-16.2f * s), 3.4f * s, 2.5f * s, 0, cream);
            fillCircleBlend(fb, W, H, tx(17.8f * s + nuzzleRub), ty(-16.8f * s), 1.3f * s, rgb565(28, 22, 20), 1.0f);
            fillCircleBlend(fb, W, H, tx(12.6f * s + nuzzleRub), ty(-18.6f * s), fmaxf(0.95f, 1.15f * s), rgb565(28, 22, 20), 1.0f);
            // Soft cute floppy dog ear (Golden/Lab/Spotted) or soft short Shiba ear (NEVER wolf-like!)
            if (dv >= 2) {
                fillEllipseRot(fb, W, H, tx(7.6f * s + nuzzleRub), ty(-16.8f * s), 2.4f * s, 4.4f * s, 0.25f * dir, shade, 1.0f);
            } else {
                float e1x[3] = { tx(7.8f * s + nuzzleRub), tx(7.2f * s + nuzzleRub), tx(11.0f * s + nuzzleRub) };
                float e1y[3] = { ty(-21.6f * s), ty(-25.4f * s), ty(-22.6f * s) };
                fillPolygonBlend(fb, W, H, e1x, e1y, 3, fur);
            }
            drawLeg(-6.0f * s, -8.0f * s, legLen, 0.0f,     false, fur, legT);
            drawLeg( 7.0f * s, -8.0f * s, legLen, 3.14159f, true,  fur, legT);
            break;
        }
        case ANIMAL_SHEEP: {
            // Fluffy white, warm cream, soft beige, and rare cute dark-wool sheep!
            uint8_t sv = a.variant % 4;
            uint16_t wool  = (sv == 3) ? rgb565(68, 62, 60) : (sv == 2 ? rgb565(228, 212, 188) : (sv == 1 ? rgb565(246, 238, 220) : rgb565(248, 246, 240)));
            uint16_t woolS = lerp565(wool, rgb565(42, 38, 36), 0.22f);
            uint16_t face  = (sv == 3) ? rgb565(38, 34, 34) : rgb565(56, 50, 48);
            uint16_t legS  = rgb565(42, 38, 36);
            float legLen = 7.4f * s, legT = fmaxf(1.5f, 2.1f * s);
            drawLeg(-7.2f * s, -7.2f * s, legLen, 3.14159f, false, legS, legT);
            drawLeg( 6.8f * s, -7.2f * s, legLen, 0.0f,     true,  legS, legT);
            fillEllipseRot(fb, W, H, tx(0), ty(-12.5f * s), 12.8f * s, 8.2f * s, 0, woolS);
            static const int8_t PUFFS[7][3] = { {-9,-13,6}, {-4,-16,6}, {3,-16,6}, {8,-13,6}, {-6,-10,5}, {0,-11,6}, {5,-10,5} };
            for (int i = 0; i < 7; ++i) {
                fillCircleBlend(fb, W, H, tx(PUFFS[i][0] * s), ty(PUFFS[i][1] * s), PUFFS[i][2] * s, wool, 1.0f);
            }
            fillCircleBlend(fb, W, H, tx(-13.0f * s), ty(-12.0f * s), 3.2f * s, wool, 1.0f);
            fillEllipseRot(fb, W, H, tx(13.2f * s + nuzzleRub), ty(-15.2f * s), 5.2f * s, 4.2f * s, 0.15f * dir, face);
            fillEllipseRot(fb, W, H, tx(10.0f * s + nuzzleRub), ty(-14.5f * s), 2.6f * s, 1.5f * s, -0.5f * dir, face);
            fillCircleBlend(fb, W, H, tx(11.6f * s + nuzzleRub), ty(-18.6f * s), 3.0f * s, wool, 1.0f);
            fillCircleBlend(fb, W, H, tx(15.2f * s + nuzzleRub), ty(-16.0f * s), fmaxf(0.8f, 1.0f * s), rgb565(255, 255, 255), 1.0f);
            drawLeg(-6.4f * s, -7.2f * s, legLen, 0.0f,     false, face, legT);
            drawLeg( 7.6f * s, -7.2f * s, legLen, 3.14159f, true,  face, legT);
            break;
        }
        case ANIMAL_GOAT: {
            uint8_t gv = a.variant % 4;
            uint16_t coat  = (gv == 0) ? rgb565(246, 244, 238) : (gv == 1 ? rgb565(186, 148, 112) : (gv == 2 ? rgb565(220, 206, 188) : rgb565(132, 102, 78)));
            uint16_t shade = lerp565(coat, rgb565(64, 52, 44), 0.35f);
            uint16_t horn  = rgb565(128, 108, 90);
            float legLen = 8.6f * s, legT = fmaxf(1.4f, 2.0f * s);
            drawLeg(-7.2f * s, -8.2f * s, legLen, 3.14159f, false, shade, legT);
            drawLeg( 6.8f * s, -8.2f * s, legLen, 0.0f,     true,  shade, legT);
            drawLineBlend(fb, W, H, tx(-11.5f * s), ty(-13.5f * s), tx(-14.5f * s), ty(-17.5f * s + sinf(a.tailPhase) * 1.4f * s), coat, 1.0f, fmaxf(1.5f, 2.4f * s));
            fillEllipseRot(fb, W, H, tx(0), ty(-12.2f * s), 11.8f * s, 5.8f * s, 0, coat);
            drawLineBlend(fb, W, H, tx(7.5f * s), ty(-13.5f * s), tx(11.5f * s + nuzzleRub), ty(-19.0f * s), coat, 1.0f, fmaxf(2.5f, 5.0f * s));
            fillEllipseRot(fb, W, H, tx(13.5f * s + nuzzleRub), ty(-19.5f * s), 5.0f * s, 3.2f * s, 0.2f * dir, coat);
            drawLineBlend(fb, W, H, tx(15.2f * s + nuzzleRub), ty(-17.5f * s), tx(15.8f * s + nuzzleRub), ty(-13.8f * s), shade, 1.0f, fmaxf(1.2f, 1.8f * s));
            drawLineBlend(fb, W, H, tx(11.2f * s + nuzzleRub), ty(-22.0f * s), tx(8.2f * s + nuzzleRub), ty(-26.8f * s), horn, 1.0f, fmaxf(1.2f, 1.8f * s));
            drawLineBlend(fb, W, H, tx(12.5f * s + nuzzleRub), ty(-22.2f * s), tx(10.0f * s + nuzzleRub), ty(-26.5f * s), horn, 1.0f, fmaxf(1.1f, 1.6f * s));
            fillCircleBlend(fb, W, H, tx(14.5f * s + nuzzleRub), ty(-20.2f * s), fmaxf(0.8f, 1.0f * s), rgb565(30, 26, 24), 1.0f);
            drawLeg(-6.4f * s, -8.2f * s, legLen, 0.0f,     false, coat, legT);
            drawLeg( 7.6f * s, -8.2f * s, legLen, 3.14159f, true,  coat, legT);
            break;
        }
        case ANIMAL_HORSE: {
            // 6 rich equine coat variations: Bay brown, Chestnut, White, Black, Palomino tan, Pinto brown-white!
            static const uint16_t HORSE_BODY[6] = {
                rgb565(142,  76,  38), // 0: 鹿毛 (Rich bay brown)
                rgb565(184, 104,  48), // 1: 栗毛 (Warm chestnut)
                rgb565(242, 240, 236), // 2: 白馬/芦毛 (White)
                rgb565( 48,  44,  46), // 3: 青毛 (Sleek black)
                rgb565(216, 174, 114), // 4: パロミノ/河原毛 (Golden palomino)
                rgb565(118,  68,  38)  // 5: ぶち馬/ピント (Brown + white patches)
            };
            static const uint16_t HORSE_MANE[6] = {
                rgb565( 38,  22,  14),
                rgb565(118,  56,  24),
                rgb565(198, 194, 188),
                rgb565( 22,  20,  24),
                rgb565(242, 232, 206),
                rgb565( 42,  26,  18)
            };
            uint8_t hv = a.variant % 6;
            uint16_t body  = HORSE_BODY[hv];
            uint16_t shade = lerp565(body, rgb565(22, 14, 10), 0.36f);
            uint16_t mane  = HORSE_MANE[hv];
            float legLen = 12.2f * s, legT = fmaxf(1.5f, 2.2f * s);
            drawLeg(-8.5f * s, -11.5f * s, legLen, 3.14159f, false, shade, legT);
            drawLeg( 8.0f * s, -11.5f * s, legLen, 0.0f,     true,  shade, legT);
            float tSw = sinf(a.tailPhase) * 2.2f * s;
            drawLineBlend(fb, W, H, tx(-13.0f * s), ty(-16.5f * s), tx(-17.8f * s + tSw), ty(-9.5f * s), mane, 1.0f, fmaxf(1.8f, 3.2f * s));
            fillEllipseRot(fb, W, H, tx(0), ty(-15.2f * s), 13.8f * s, 6.2f * s, 0, body);
            if (hv == 5) {
                // Cute white pinto patches on brown horse!
                fillCircleBlend(fb, W, H, tx(-3.2f * s), ty(-16.2f * s), 4.6f * s, rgb565(246, 244, 240), 1.0f);
                fillCircleBlend(fb, W, H, tx( 4.0f * s), ty(-14.2f * s), 3.4f * s, rgb565(246, 244, 240), 1.0f);
            }
            drawLineBlend(fb, W, H, tx(8.5f * s), ty(-16.5f * s), tx(14.0f * s + nuzzleRub), ty(-24.8f * s), body, 1.0f, fmaxf(3.2f, 5.8f * s));
            drawLineBlend(fb, W, H, tx(6.2f * s), ty(-18.2f * s), tx(11.6f * s + nuzzleRub), ty(-26.4f * s), mane, 1.0f, fmaxf(1.8f, 3.0f * s));
            fillEllipseRot(fb, W, H, tx(17.0f * s + nuzzleRub), ty(-24.2f * s), 5.6f * s, 3.0f * s, 0.32f * dir, body);
            float ex[3] = { tx(12.5f * s + nuzzleRub), tx(13.6f * s + nuzzleRub), tx(15.2f * s + nuzzleRub) };
            float ey[3] = { ty(-26.8f * s), ty(-30.5f * s), ty(-26.2f * s) };
            fillPolygonBlend(fb, W, H, ex, ey, 3, body);
            fillCircleBlend(fb, W, H, tx(16.6f * s + nuzzleRub), ty(-25.2f * s), fmaxf(0.8f, 1.0f * s), (hv == 3) ? rgb565(220, 210, 190) : rgb565(24, 20, 18), 1.0f);
            drawLeg(-7.6f * s, -11.5f * s, legLen, 0.0f,     false, body, legT);
            drawLeg( 8.8f * s, -11.5f * s, legLen, 3.14159f, true,  body, legT);
            break;
        }
        case ANIMAL_CHICKEN: {
            uint16_t body = (a.variant == 0) ? rgb565(250, 248, 244) : rgb565(186, 118, 66);
            uint16_t wing = lerp565(body, rgb565(120, 88, 64), 0.25f);
            uint16_t comb = rgb565(228, 46, 46);
            uint16_t beak = rgb565(246, 184, 42);
            float legLen = 5.4f * s, legT = fmaxf(1.1f, 1.5f * s);
            drawLeg(-1.0f * s, -5.0f * s, legLen, 3.14159f, false, beak, legT);
            drawLeg( 1.5f * s, -5.0f * s, legLen, 0.0f,     true,  beak, legT);
            // Plump hen body + fanned tail + bobbing head + red comb & wattle!
            float peck = sinf(a.animTime * 1.4f) * 1.5f * s * wb;
            fillEllipseRot(fb, W, H, tx(-8.5f * s), ty(-12.0f * s), 4.6f * s, 3.2f * s, -0.55f * dir, body);
            fillEllipseRot(fb, W, H, tx(0), ty(-9.2f * s), 8.2f * s, 5.6f * s, 0, body);
            fillEllipseRot(fb, W, H, tx(-0.5f * s), ty(-9.0f * s), 4.8f * s, 3.0f * s, 0.1f * dir, wing);
            fillCircleBlend(fb, W, H, tx(7.5f * s + peck + nuzzleRub), ty(-14.6f * s), 4.2f * s, body, 1.0f);
            fillCircleBlend(fb, W, H, tx(7.2f * s + peck + nuzzleRub), ty(-18.8f * s), 2.1f * s, comb, 1.0f);
            fillCircleBlend(fb, W, H, tx(9.2f * s + peck + nuzzleRub), ty(-18.0f * s), 1.6f * s, comb, 1.0f);
            fillCircleBlend(fb, W, H, tx(10.8f * s + peck + nuzzleRub), ty(-12.2f * s), 1.4f * s, comb, 1.0f);
            float bx[3] = { tx(11.0f * s + peck + nuzzleRub), tx(14.5f * s + peck + nuzzleRub), tx(11.0f * s + peck + nuzzleRub) };
            float by[3] = { ty(-15.5f * s), ty(-14.2f * s), ty(-13.2f * s) };
            fillPolygonBlend(fb, W, H, bx, by, 3, beak);
            fillCircleBlend(fb, W, H, tx(9.2f * s + peck + nuzzleRub), ty(-15.2f * s), fmaxf(0.8f, 0.95f * s), rgb565(24, 20, 20), 1.0f);
            break;
        }
        case ANIMAL_CHICK: {
            uint16_t yel = rgb565(255, 224, 62);
            uint16_t org = rgb565(242, 146, 36);
            drawLineBlend(fb, W, H, tx(-1.2f * s), ty(-4.5f * s), tx(-1.5f * s), groundY, org, 1.0f, fmaxf(1.0f, 1.3f * s));
            drawLineBlend(fb, W, H, tx( 1.4f * s), ty(-4.5f * s), tx( 1.8f * s), groundY, org, 1.0f, fmaxf(1.0f, 1.3f * s));
            fillCircleBlend(fb, W, H, tx(0), ty(-7.8f * s), 5.4f * s, yel, 1.0f);
            fillCircleBlend(fb, W, H, tx(4.2f * s + nuzzleRub), ty(-11.8f * s), 4.0f * s, yel, 1.0f);
            fillCircleBlend(fb, W, H, tx(8.0f * s + nuzzleRub), ty(-11.5f * s), 1.5f * s, org, 1.0f);
            fillCircleBlend(fb, W, H, tx(5.5f * s + nuzzleRub), ty(-12.5f * s), fmaxf(0.8f, 0.9f * s), rgb565(24, 20, 20), 1.0f);
            break;
        }
        case ANIMAL_BEAR: {
            // Warm brown bear, dark chestnut bear, and cozy black bear (ツキノワグマ)!
            uint8_t bv = a.variant % 3;
            uint16_t fur   = (bv == 0) ? rgb565(126, 78, 46) : (bv == 1 ? rgb565(88, 54, 34) : rgb565(42, 40, 44));
            uint16_t shade = lerp565(fur, rgb565(18, 14, 14), 0.36f);
            uint16_t snout = (bv == 2) ? rgb565(132, 118, 108) : rgb565(178, 138, 104);
            float legLen = 8.4f * s, legT = fmaxf(2.4f, 4.0f * s);
            drawLeg(-7.6f * s, -8.0f * s, legLen, 3.14159f, false, shade, legT);
            drawLeg( 7.2f * s, -8.0f * s, legLen, 0.0f,     true,  shade, legT);
            fillCircleBlend(fb, W, H, tx(-14.2f * s), ty(-12.5f * s), 2.8f * s, fur, 1.0f); // stubby tail
            fillEllipseRot(fb, W, H, tx(0), ty(-12.8f * s), 14.5f * s, 9.2f * s, 0, fur);
            if (bv == 2) {
                // Iconic white chest crescent of Japanese Asian Black Bear (ツキノワグマ)!
                fillEllipseRot(fb, W, H, tx(9.0f * s), ty(-12.2f * s), 3.4f * s, 1.8f * s, -0.3f * dir, rgb565(242, 238, 230));
            }
            fillCircleBlend(fb, W, H, tx(12.2f * s + nuzzleRub), ty(-17.0f * s), 7.4f * s, fur, 1.0f);
            fillCircleBlend(fb, W, H, tx(8.4f * s + nuzzleRub),  ty(-23.2f * s), 2.8f * s, fur, 1.0f);
            fillCircleBlend(fb, W, H, tx(14.8f * s + nuzzleRub), ty(-23.0f * s), 2.8f * s, fur, 1.0f);
            fillEllipseRot(fb, W, H, tx(17.6f * s + nuzzleRub), ty(-15.5f * s), 3.6f * s, 2.8f * s, 0, snout);
            fillCircleBlend(fb, W, H, tx(20.0f * s + nuzzleRub), ty(-16.4f * s), 1.4f * s, rgb565(24, 18, 18), 1.0f);
            fillCircleBlend(fb, W, H, tx(14.8f * s + nuzzleRub), ty(-18.2f * s), fmaxf(0.9f, 1.1f * s), (bv == 2) ? rgb565(230, 210, 175) : rgb565(22, 18, 18), 1.0f);
            drawLeg(-6.8f * s, -8.0f * s, legLen, 0.0f,     false, fur, legT);
            drawLeg( 8.0f * s, -8.0f * s, legLen, 3.14159f, true,  fur, legT);
            break;
        }
        case ANIMAL_SQUIRREL: {
            uint16_t fur   = rgb565(178, 92, 42);
            uint16_t belly = rgb565(242, 224, 198);
            uint16_t shade = rgb565(132, 62, 26);
            // Iconic huge curled fluffy squirrel tail!
            float tSw = sinf(a.tailPhase * 1.6f) * 2.2f * s;
            fillEllipseRot(fb, W, H, tx(-9.5f * s + tSw * 0.4f), ty(-13.5f * s), 6.2f * s, 8.8f * s, -0.35f * dir, fur);
            fillCircleBlend(fb, W, H, tx(-6.0f * s + tSw), ty(-21.2f * s), 5.2f * s, fur, 1.0f);
            // Little scurrying legs, curved back, bright eye, cute ears
            float legLen = 5.4f * s, legT = fmaxf(1.2f, 1.8f * s);
            drawLeg(-4.2f * s, -5.2f * s, legLen, 0.0f,     false, shade, legT);
            drawLeg( 4.5f * s, -5.2f * s, legLen, 3.14159f, true,  fur,   legT);
            fillEllipseRot(fb, W, H, tx(0), ty(-8.8f * s), 8.2f * s, 4.8f * s, -0.15f * dir, fur);
            fillEllipseRot(fb, W, H, tx(1.8f * s), ty(-7.2f * s), 4.8f * s, 2.6f * s, 0, belly);
            fillCircleBlend(fb, W, H, tx(7.2f * s + nuzzleRub), ty(-13.5f * s), 4.6f * s, fur, 1.0f);
            fillCircleBlend(fb, W, H, tx(5.5f * s + nuzzleRub), ty(-18.0f * s), 1.9f * s, fur, 1.0f);
            fillCircleBlend(fb, W, H, tx(9.5f * s + nuzzleRub), ty(-14.2f * s), fmaxf(0.9f, 1.05f * s), rgb565(22, 18, 18), 1.0f);
            break;
        }
        case ANIMAL_RABBIT: {
            // Lifelike Japanese meadow Rabbit: crisp discrete parabolic hop -> calm grounded pause on all fours!
            uint8_t rv = a.variant % 3;
            uint16_t fur   = (rv == 0) ? rgb565(250, 248, 244) : ((rv == 1) ? rgb565(238, 218, 186) : rgb565(178, 138, 102));
            uint16_t shade = (rv == 0) ? rgb565(214, 212, 216) : ((rv == 1) ? rgb565(198, 174, 142) : rgb565(136, 102, 72));
            uint16_t earIn = rgb565(246, 174, 184);
            uint16_t eyeC  = (rv == 0) ? rgb565(188, 48, 56) : rgb565(28, 22, 22);
            bool inAir = (rabHopArc > 0.06f);
            // Natural takeoff/landing body pitch: noses gently up on launch, levels out & stretches midair, settles softly on landing!
            float leapPitch = inAir ? ((rabHopU < 0.22f ? -0.26f : 0.14f) * rabHopArc * dir) : (-0.12f * dir);
            float hindReach = inAir ? (5.2f * s * rabHopArc) : 0.0f;
            float frontReach = inAir ? (3.8f * s * rabHopArc) : 0.0f;
            // Fluffy cotton puff tail!
            fillCircleBlend(fb, W, H, tx(-8.8f * s), ty(-8.6f * s), 3.3f * s, rgb565(252, 252, 252), 1.0f);
            // Strong springy hind leg (tucked when seated, extended smoothly back during leap!) + dainty front paw
            float footY = inAir ? (ty(-0.8f * s) + 2.2f * s * rabHopArc) : groundY;
            drawLineBlend(fb, W, H, tx(-4.2f * s), ty(-5.8f * s), tx(-6.6f * s - hindReach), footY, shade, 1.0f, fmaxf(1.5f, 2.3f * s));
            drawLineBlend(fb, W, H, tx( 4.6f * s), ty(-5.5f * s), tx( 5.8f * s + frontReach), footY, fur, 1.0f, fmaxf(1.3f, 1.8f * s));
            // Plump rounded rabbit body (stretches subtly along leap trajectory)
            fillEllipseRot(fb, W, H, tx(0), ty(-8.4f * s), (8.2f + rabHopArc * 1.4f) * s, (5.6f - rabHopArc * 0.5f) * s, leapPitch, fur, 1.0f);
            // Long expressive rabbit ears (sweep slightly back during hop, gently upright & alert when paused!)
            float earTilt = (-0.22f - 0.34f * rabHopArc) * dir;
            fillEllipseRot(fb, W, H, tx(4.2f * s + nuzzleRub), ty(-20.4f * s), 2.0f * s, 6.4f * s, earTilt, shade, 1.0f);
            fillEllipseRot(fb, W, H, tx(6.8f * s + nuzzleRub), ty(-21.0f * s), 2.1f * s, 6.8f * s, earTilt * 0.72f, fur, 1.0f);
            fillEllipseRot(fb, W, H, tx(6.9f * s + nuzzleRub), ty(-20.8f * s), 1.0f * s, 4.6f * s, earTilt * 0.72f, earIn, 0.85f);
            // Round cute head + twitching pink nose + bright eye
            fillCircleBlend(fb, W, H, tx(7.5f * s + nuzzleRub), ty(-13.4f * s), 4.8f * s, fur, 1.0f);
            fillCircleBlend(fb, W, H, tx(11.6f * s + nuzzleRub), ty(-12.8f * s), fmaxf(0.8f, 1.1f * s), rgb565(246, 152, 166), 0.98f);
            fillCircleBlend(fb, W, H, tx(9.5f * s + nuzzleRub), ty(-14.2f * s), fmaxf(0.8f, 1.0f * s), eyeC, 1.0f);
            break;
        }
        default: break;
    }

    // Brief playful/territorial scuffle dust puff & sparks when two wild animals spar!
    if (a.tussleTimer > 0.0f) {
        float px = a.x + dir * 10.0f * s;
        float py = a.y - 10.0f * s;
        float pulse = 0.6f + 0.4f * sinf(a.tussleTimer * 24.0f);
        fillCircleBlend(fb, W, H, px, py, 6.5f * s * pulse, rgb565(238, 230, 212), 0.55f);
        drawLineBlend(fb, W, H, px - 5.0f * s, py - 4.0f * s, px + 5.0f * s, py + 4.0f * s, rgb565(255, 224, 92), 0.85f, 1.3f);
        drawLineBlend(fb, W, H, px + 5.0f * s, py - 4.0f * s, px - 5.0f * s, py + 4.0f * s, rgb565(255, 224, 92), 0.85f, 1.3f);
    }
    if (inWater) {
        drawShallowWaterOverlay(fb, a.x, a.y + 1.2f * s, 9.5f * s);
    }
}

// =========================================================================
// REALISTIC WILDLIFE HOSTILITY & FRIENDSHIP AI (Predator/Prey, Rivals, Friends!)
// =========================================================================
void NatureScene::updateWildlifeInteractions(float dt) {
    for (auto& a : animals) {
        if (a.tussleTimer > 0.0f) a.tussleTimer = fmaxf(0.0f, a.tussleTimer - dt);
    }
    size_t n = animals.size();
    if (n < 2) return;

    for (size_t i = 0; i < n; ++i) {
        auto& a = animals[i];
        if (!a.alive || a.actionState == 4 || a.actionState == 5) continue;
        for (size_t j = i + 1; j < n; ++j) {
            auto& b = animals[j];
            if (!b.alive || b.actionState == 4 || b.actionState == 5) continue;
            float dx = b.x - a.x;
            float dy = b.y - a.y;
            if (fabsf(dx) > 48.0f * S || fabsf(dy) > 22.0f * S) continue;

            // 1. Predator / Prey Fear (Bear scares smaller wildlife; Fox chases Rabbit/Chicken/Squirrel!)
            auto scaresOther = [](AnimalType pred, AnimalType prey) -> bool {
                if (pred == ANIMAL_BEAR && prey != ANIMAL_BEAR && prey != ANIMAL_HORSE) return true;
                if (pred == ANIMAL_FOX && (prey == ANIMAL_RABBIT || prey == ANIMAL_CHICKEN || prey == ANIMAL_CHICK || prey == ANIMAL_SQUIRREL)) return true;
                if (pred == ANIMAL_DOG && (prey == ANIMAL_RABBIT || prey == ANIMAL_SQUIRREL || prey == ANIMAL_CHICKEN || prey == ANIMAL_FOX || prey == ANIMAL_TANUKI)) return true;
                return false;
            };
            if (scaresOther(a.type, b.type)) {
                b.actionState = 4; b.fleeTimer = frand(2.6f, 4.2f);
                b.startleIconTimer = 1.25f;
                b.direction = (b.x >= a.x) ? 1 : -1;
                if (a.type == ANIMAL_BEAR || a.type == ANIMAL_DOG) playAnimalVoice(a.type, 0.72f);
                else if (sound) sound->triggerSfx(SFX_ANIMAL_STARTLE, 0.55f);
                continue;
            }
            if (scaresOther(b.type, a.type)) {
                a.actionState = 4; a.fleeTimer = frand(2.6f, 4.2f);
                a.startleIconTimer = 1.25f;
                a.direction = (a.x >= b.x) ? 1 : -1;
                if (b.type == ANIMAL_BEAR || b.type == ANIMAL_DOG) playAnimalVoice(b.type, 0.72f);
                else if (sound) sound->triggerSfx(SFX_ANIMAL_STARTLE, 0.55f);
                continue;
            }

            // 2. Territorial Scuffle / Quarrel (Dog vs Cat, or rival wild Cats who aren't mates!)
            bool rivals = ((a.type == ANIMAL_DOG && b.type == ANIMAL_CAT) ||
                           (a.type == ANIMAL_CAT && b.type == ANIMAL_DOG) ||
                           (a.type == ANIMAL_CAT && b.type == ANIMAL_CAT && a.mateId != b.entityId && a.followId != b.entityId && b.followId != a.entityId));
            if (rivals && fabsf(dx) < 30.0f * S && a.tussleTimer <= 0.0f && b.tussleTimer <= 0.0f && a.nuzzleCooldown <= 0.0f) {
                a.tussleTimer = 1.15f; b.tussleTimer = 1.15f;
                a.nuzzleCooldown = 14.0f; b.nuzzleCooldown = 14.0f;
                playAnimalVoice(a.type, 0.70f);
                auto& loser = (a.type == ANIMAL_DOG) ? b : a;
                loser.actionState = 4; loser.fleeTimer = 2.4f;
                loser.startleIconTimer = 1.1f;
                loser.direction = (loser.x >= ((&loser == &a) ? b.x : a.x)) ? 1 : -1;
                continue;
            }

            // 3. Friendly Herbivore / Same-Species Greeting (Rabbits, Sheep + Goat, Horse + Sheep!)
            bool friendly = ((a.type == ANIMAL_SHEEP && b.type == ANIMAL_GOAT) ||
                             (a.type == ANIMAL_GOAT && b.type == ANIMAL_SHEEP) ||
                             (a.type == ANIMAL_RABBIT && b.type == ANIMAL_RABBIT) ||
                             (a.type == ANIMAL_HORSE && (b.type == ANIMAL_SHEEP || b.type == ANIMAL_GOAT)) ||
                             (b.type == ANIMAL_HORSE && (a.type == ANIMAL_SHEEP || a.type == ANIMAL_GOAT)));
            float cDist = (animalNoseReach(a.type, a.scale) + animalNoseReach(b.type, b.scale)) * 0.84f;
            if (friendly && fabsf(dx) >= cDist * 0.78f && fabsf(dx) < 36.0f * S && a.nuzzleCooldown <= 0.0f && b.nuzzleCooldown <= 0.0f) {
                a.actionState = 3; b.actionState = 3;
                a.nuzzleTimer = 2.8f; b.nuzzleTimer = 2.8f;
                a.nuzzleTouching = false; b.nuzzleTouching = false;
                a.mateId = b.entityId; b.mateId = a.entityId;
                a.heartTimer = 0.30f; b.heartTimer = 99.0f;
                a.nuzzleCooldown = 18.0f; b.nuzzleCooldown = 18.0f;
                a.direction = (b.x >= a.x) ? 1 : -1;
                b.direction = -a.direction;
            }
        }
    }
}

// =========================================================================
// DRAW OWL, SEASONAL INSECTS, MELTING SNOWMAN & UFO + ALIEN
// =========================================================================
void NatureScene::drawOwl(uint16_t* fb) {
    if (!owl.active) return;
    float s = owl.scale;
    uint16_t brown = lerp565(rgb565(132, 98, 72), rgb565(64, 52, 46), nightBlend * 0.55f);
    uint16_t belly = lerp565(rgb565(224, 208, 184), rgb565(126, 116, 108), nightBlend * 0.50f);
    uint16_t dark  = rgb565(42, 32, 28);
    uint16_t eyeY  = rgb565(255, 212, 48);

    if (owl.isFlying) {
        float dir = (owl.vx >= 0.0f) ? 1.0f : -1.0f;
        float flap = sinf(owl.wingPhase) * 9.5f * s;
        // Broad rounded silent owl wings!
        drawLineBlend(fb, W, H, owl.x, owl.y, owl.x - dir * 13.0f * s, owl.y - flap, brown, 0.95f, 4.8f * s);
        drawLineBlend(fb, W, H, owl.x, owl.y, owl.x + dir * 11.0f * s, owl.y - flap * 0.85f, dark, 0.90f, 4.2f * s);
        fillEllipseRot(fb, W, H, owl.x, owl.y, 8.2f * s, 4.6f * s, 0, brown);
        fillCircleBlend(fb, W, H, owl.x + dir * 7.2f * s, owl.y - 1.0f * s, 4.4f * s, brown, 1.0f);
        fillCircleBlend(fb, W, H, owl.x + dir * 9.2f * s, owl.y - 1.5f * s, 1.3f * s, eyeY, 1.0f);
    } else {
        // Perched cozily on the tree branch!
        fillEllipseRot(fb, W, H, owl.x, owl.y, 6.8f * s, 9.2f * s, 0, brown);
        fillEllipseRot(fb, W, H, owl.x, owl.y + 1.4f * s, 4.4f * s, 6.4f * s, 0, belly);
        float hx = owl.x + owl.headTurn * 1.4f * s, hy = owl.y - 9.2f * s;
        fillCircleBlend(fb, W, H, hx, hy, 5.6f * s, brown, 1.0f);
        // Cute ear tufts
        float e1x[3] = { hx - 5.2f * s, hx - 6.6f * s, hx - 2.2f * s };
        float e1y[3] = { hy - 3.6f * s, hy - 8.2f * s, hy - 5.0f * s };
        fillPolygonBlend(fb, W, H, e1x, e1y, 3, brown);
        float e2x[3] = { hx + 5.2f * s, hx + 6.6f * s, hx + 2.2f * s };
        float e2y[3] = { hy - 3.6f * s, hy - 8.2f * s, hy - 5.0f * s };
        fillPolygonBlend(fb, W, H, e2x, e2y, 3, brown);
        // Facial disc + glowing blinking golden owl eyes + tiny beak!
        fillCircleBlend(fb, W, H, hx - 2.1f * s, hy - 0.4f * s, 2.2f * s, belly, 0.9f);
        fillCircleBlend(fb, W, H, hx + 2.1f * s, hy - 0.4f * s, 2.2f * s, belly, 0.9f);
        if (owl.blinkTimer > 0.0f) {
            fillGlowAdd(fb, W, H, hx - 2.1f * s, hy - 0.4f * s, 3.8f * s, 255, 210, 60, 0.40f);
            fillGlowAdd(fb, W, H, hx + 2.1f * s, hy - 0.4f * s, 3.8f * s, 255, 210, 60, 0.40f);
            fillCircleBlend(fb, W, H, hx - 2.1f * s, hy - 0.4f * s, 1.45f * s, eyeY, 1.0f);
            fillCircleBlend(fb, W, H, hx + 2.1f * s, hy - 0.4f * s, 1.45f * s, eyeY, 1.0f);
            fillCircleBlend(fb, W, H, hx - 2.1f * s, hy - 0.4f * s, 0.7f * s, dark, 1.0f);
            fillCircleBlend(fb, W, H, hx + 2.1f * s, hy - 0.4f * s, 0.7f * s, dark, 1.0f);
        } else {
            drawLineBlend(fb, W, H, hx - 3.2f * s, hy - 0.4f * s, hx - 1.0f * s, hy - 0.4f * s, dark, 1.0f, 1.2f);
            drawLineBlend(fb, W, H, hx + 1.0f * s, hy - 0.4f * s, hx + 3.2f * s, hy - 0.4f * s, dark, 1.0f, 1.2f);
        }
        float bkx[3] = { hx - 1.1f * s, hx + 1.1f * s, hx };
        float bky[3] = { hy + 0.8f * s, hy + 0.8f * s, hy + 3.0f * s };
        fillPolygonBlend(fb, W, H, bkx, bky, 3, rgb565(228, 178, 72));
    }
}

void NatureScene::drawInsects(uint16_t* fb) {
    if (insects.empty()) return;
    static const uint16_t BF_COLS[4] = {
        rgb565(255, 232, 108), rgb565(250, 250, 246), rgb565(126, 206, 255), rgb565(255, 162, 74)
    };
    for (const auto& ins : insects) {
        float s = ins.scale;
        float fade = fminf(1.0f, fminf(ins.life * 2.0f, (ins.maxLife - ins.life) * 1.5f));
        if (fade <= 0.02f) continue;

        switch (ins.type) {
            case INSECT_BUTTERFLY: {
                float flap = 0.25f + 0.75f * fabsf(sinf(ins.phase));
                uint16_t col = lerp565(BF_COLS[ins.colorIdx & 3], rgb565(90, 96, 116), nightBlend * 0.65f);
                fillEllipseRot(fb, W, H, ins.x - 3.6f * s * flap, ins.y - 2.0f * s, 4.4f * s * flap, 3.2f * s, -0.35f, col, 0.92f * fade);
                fillEllipseRot(fb, W, H, ins.x + 3.6f * s * flap, ins.y - 2.0f * s, 4.4f * s * flap, 3.2f * s,  0.35f, col, 0.92f * fade);
                fillEllipseRot(fb, W, H, ins.x - 2.6f * s * flap, ins.y + 1.8f * s, 3.0f * s * flap, 2.2f * s,  0.25f, col, 0.85f * fade);
                fillEllipseRot(fb, W, H, ins.x + 2.6f * s * flap, ins.y + 1.8f * s, 3.0f * s * flap, 2.2f * s, -0.25f, col, 0.85f * fade);
                drawLineBlend(fb, W, H, ins.x, ins.y - 2.8f * s, ins.x, ins.y + 3.2f * s, rgb565(34, 28, 24), fade, fmaxf(1.0f, 1.2f * s));
                break;
            }
            case INSECT_LADYBUG: {
                uint16_t red = rgb565(228, 42, 42), blk = rgb565(24, 22, 24);
                fillCircleBlend(fb, W, H, ins.x, ins.y, 3.6f * s, red, fade);
                fillCircleBlend(fb, W, H, ins.x + ins.dir * 3.0f * s, ins.y, 1.8f * s, blk, fade);
                fillCircleBlend(fb, W, H, ins.x - 1.1f * s, ins.y - 1.0f * s, 0.85f * s, blk, fade);
                fillCircleBlend(fb, W, H, ins.x + 0.6f * s, ins.y + 1.1f * s, 0.85f * s, blk, fade);
                fillCircleBlend(fb, W, H, ins.x - 1.4f * s, ins.y + 1.2f * s, 0.75f * s, blk, fade);
                break;
            }
            case INSECT_BEETLE: { // カブトムシ (enlarged glossy dark mahogany + legs + iconic curved Y-horn!)
                float bs = s * 1.58f;
                uint16_t shell = rgb565(82, 38, 22), darkS = rgb565(48, 22, 14), hi = rgb565(156, 90, 58);
                // Six tiny articulated legs gripping the bark
                for (int lg = -1; lg <= 1; ++lg) {
                    float ly = ins.y + lg * 2.4f * bs;
                    drawLineBlend(fb, W, H, ins.x - 3.2f * bs, ly, ins.x - 6.0f * bs, ly + lg * 0.8f * bs, darkS, fade, fmaxf(1.0f, 1.1f * bs));
                    drawLineBlend(fb, W, H, ins.x + 3.2f * bs, ly, ins.x + 6.0f * bs, ly + lg * 0.8f * bs, darkS, fade, fmaxf(1.0f, 1.1f * bs));
                }
                // Wing cases (elytra) + pronotum + glossy sheen
                fillEllipseRot(fb, W, H, ins.x, ins.y + 1.2f * bs, 4.1f * bs, 5.2f * bs, 0, shell, fade);
                fillEllipseRot(fb, W, H, ins.x, ins.y - 3.2f * bs, 3.2f * bs, 2.4f * bs, 0, darkS, fade);
                fillCircleBlend(fb, W, H, ins.x - 1.2f * bs, ins.y - 0.2f * bs, 1.5f * bs, hi, 0.65f * fade);
                drawLineBlend(fb, W, H, ins.x, ins.y - 1.2f * bs, ins.x, ins.y + 6.0f * bs, darkS, 0.7f * fade, fmaxf(1.0f, 0.9f * bs));
                // Prominent iconic Y-shaped rhinoceros beetle horn!
                drawLineBlend(fb, W, H, ins.x, ins.y - 4.4f * bs, ins.x, ins.y - 10.6f * bs, darkS, fade, fmaxf(1.6f, 2.0f * bs));
                drawLineBlend(fb, W, H, ins.x, ins.y - 9.8f * bs, ins.x - 2.6f * bs, ins.y - 12.2f * bs, darkS, fade, fmaxf(1.3f, 1.5f * bs));
                drawLineBlend(fb, W, H, ins.x, ins.y - 9.8f * bs, ins.x + 2.6f * bs, ins.y - 12.2f * bs, darkS, fade, fmaxf(1.3f, 1.5f * bs));
                break;
            }
            case INSECT_STAG: { // クワガタ (enlarged glossy obsidian black + legs + bold twin curved pincers!)
                float bs = s * 1.58f;
                uint16_t blk = rgb565(24, 22, 28), edge = rgb565(46, 44, 54), hi = rgb565(112, 118, 136);
                // Six gripping legs
                for (int lg = -1; lg <= 1; ++lg) {
                    float ly = ins.y + lg * 2.3f * bs;
                    drawLineBlend(fb, W, H, ins.x - 3.0f * bs, ly, ins.x - 5.8f * bs, ly + lg * 0.8f * bs, blk, fade, fmaxf(1.0f, 1.0f * bs));
                    drawLineBlend(fb, W, H, ins.x + 3.0f * bs, ly, ins.x + 5.8f * bs, ly + lg * 0.8f * bs, blk, fade, fmaxf(1.0f, 1.0f * bs));
                }
                // Sleek flat body + head + metallic sheen
                fillEllipseRot(fb, W, H, ins.x, ins.y + 1.0f * bs, 3.8f * bs, 5.2f * bs, 0, blk, fade);
                fillEllipseRot(fb, W, H, ins.x, ins.y - 3.4f * bs, 3.3f * bs, 2.2f * bs, 0, edge, fade);
                fillCircleBlend(fb, W, H, ins.x - 1.1f * bs, ins.y - 0.2f * bs, 1.4f * bs, hi, 0.58f * fade);
                // Bold twin curved stag mandibles/pincers with inner teeth!
                drawLineBlend(fb, W, H, ins.x - 1.5f * bs, ins.y - 4.8f * bs, ins.x - 3.9f * bs, ins.y - 9.0f * bs, blk, fade, fmaxf(1.5f, 1.7f * bs));
                drawLineBlend(fb, W, H, ins.x - 3.9f * bs, ins.y - 9.0f * bs, ins.x - 1.3f * bs, ins.y - 11.8f * bs, blk, fade, fmaxf(1.3f, 1.4f * bs));
                drawLineBlend(fb, W, H, ins.x - 2.8f * bs, ins.y - 8.2f * bs, ins.x - 1.6f * bs, ins.y - 8.0f * bs, blk, fade, fmaxf(1.0f, 1.1f * bs));
                drawLineBlend(fb, W, H, ins.x + 1.5f * bs, ins.y - 4.8f * bs, ins.x + 3.9f * bs, ins.y - 9.0f * bs, blk, fade, fmaxf(1.5f, 1.7f * bs));
                drawLineBlend(fb, W, H, ins.x + 3.9f * bs, ins.y - 9.0f * bs, ins.x + 1.3f * bs, ins.y - 11.8f * bs, blk, fade, fmaxf(1.3f, 1.4f * bs));
                drawLineBlend(fb, W, H, ins.x + 2.8f * bs, ins.y - 8.2f * bs, ins.x + 1.6f * bs, ins.y - 8.0f * bs, blk, fade, fmaxf(1.0f, 1.1f * bs));
                break;
            }
            case INSECT_CICADA: { // セミ (perched on trunk with translucent vibrating wings!)
                float vib = sinf(ins.phase * 5.0f) * 0.9f * s;
                fillEllipseRot(fb, W, H, ins.x, ins.y, 2.8f * s, 5.0f * s, 0, rgb565(74, 52, 34), fade);
                fillEllipseRot(fb, W, H, ins.x - 2.6f * s - vib, ins.y + 1.5f * s, 2.2f * s, 5.8f * s,  0.22f, rgb565(188, 174, 146), 0.65f * fade);
                fillEllipseRot(fb, W, H, ins.x + 2.6f * s + vib, ins.y + 1.5f * s, 2.2f * s, 5.8f * s, -0.22f, rgb565(188, 174, 146), 0.65f * fade);
                break;
            }
            case INSECT_GRASSHOPPER: { // バッタ (bright green body + angled jumping hind legs!)
                uint16_t grn = lerp565(rgb565(112, 208, 62), rgb565(42, 92, 34), nightBlend * 0.65f);
                fillEllipseRot(fb, W, H, ins.x, ins.y - 2.5f * s, 5.6f * s, 2.1f * s, -0.1f * ins.dir, grn, fade);
                // Bent hind jumping leg
                drawLineBlend(fb, W, H, ins.x - ins.dir * 2.0f * s, ins.y - 2.0f * s, ins.x - ins.dir * 5.0f * s, ins.y - 6.8f * s, grn, fade, fmaxf(1.2f, 1.5f * s));
                drawLineBlend(fb, W, H, ins.x - ins.dir * 5.0f * s, ins.y - 6.8f * s, ins.x - ins.dir * 7.2f * s, ins.y, grn, fade, fmaxf(1.0f, 1.3f * s));
                drawLineBlend(fb, W, H, ins.x + ins.dir * 4.5f * s, ins.y - 3.5f * s, ins.x + ins.dir * 8.0f * s, ins.y - 6.2f * s, grn, fade, 1.0f);
                break;
            }
            case INSECT_CRICKET:
            case INSECT_SUZUMUSHI: { // コオロギ / 鈴虫 (singing with gentle shimmering acoustic aura!)
                uint16_t col = (ins.type == INSECT_SUZUMUSHI) ? rgb565(46, 38, 36) : rgb565(82, 54, 34);
                bool singing = (ins.chirpTimer < 0.0f);
                fillEllipseRot(fb, W, H, ins.x, ins.y - 2.2f * s, 4.4f * s, 2.2f * s, 0, col, fade);
                drawLineBlend(fb, W, H, ins.x + ins.dir * 3.5f * s, ins.y - 3.0f * s, ins.x + ins.dir * 9.0f * s, ins.y - 7.0f * s, col, 0.8f * fade, 1.0f);
                if (singing) {
                    float ring = fmodf(ins.phase * 0.5f, 1.0f);
                    fillGlowAdd(fb, W, H, ins.x, ins.y - 3.0f * s, (4.0f + ring * 10.0f) * s, 160, 235, 255, (1.0f - ring) * 0.28f * fade);
                }
                break;
            }
            case INSECT_DRAGONFLY:
            case INSECT_RED_DRAGONFLY: {
                // Authentic Japanese Dragonfly (夏: シオカラトンボ / オニヤンマ / ギンヤンマ, 秋: 赤とんぼ/アキアカネ)!
                float d = (float)ins.dir;
                float ds = s * 1.12f;
                bool isRed = (ins.type == INSECT_RED_DRAGONFLY);
                bool isOni = (!isRed && ins.colorIdx == 1);
                bool isGin = (!isRed && ins.colorIdx == 2);

                uint16_t tailCol, thoraxCol, eyeCol, stripeCol;
                if (isRed) {
                    // 赤とんぼ (Akiakane): vivid vermilion-crimson slender tail + warm amber-red thorax!
                    tailCol   = lerp565(rgb565(232, 46, 36),  rgb565(104, 28, 28), nightBlend * 0.65f);
                    thoraxCol = lerp565(rgb565(204, 62, 34),  rgb565(88, 32, 24),  nightBlend * 0.65f);
                    eyeCol    = lerp565(rgb565(142, 28, 22),  rgb565(56, 16, 16),  nightBlend * 0.65f);
                    stripeCol = lerp565(rgb565(92, 24, 20),   rgb565(38, 14, 14),  nightBlend * 0.65f);
                } else if (isOni) {
                    // オニヤンマ: iconic bold black & bright yellow banded body + vivid emerald eyes!
                    tailCol   = lerp565(rgb565(32, 30, 28),   rgb565(18, 18, 22),  nightBlend * 0.65f);
                    thoraxCol = lerp565(rgb565(36, 34, 30),   rgb565(20, 20, 24),  nightBlend * 0.65f);
                    eyeCol    = lerp565(rgb565(64, 212, 86),  rgb565(28, 92, 42),  nightBlend * 0.65f);
                    stripeCol = lerp565(rgb565(248, 212, 44), rgb565(112, 96, 26), nightBlend * 0.65f);
                } else if (isGin) {
                    // ギンヤンマ: vibrant emerald thorax + electric blue waist + sleek dark abdomen!
                    tailCol   = lerp565(rgb565(56, 74, 86),   rgb565(26, 36, 48),  nightBlend * 0.65f);
                    thoraxCol = lerp565(rgb565(74, 186, 68),  rgb565(32, 82, 36),  nightBlend * 0.65f);
                    eyeCol    = lerp565(rgb565(88, 216, 112), rgb565(38, 96, 56),  nightBlend * 0.65f);
                    stripeCol = lerp565(rgb565(74, 178, 248), rgb565(34, 82, 124), nightBlend * 0.65f);
                } else {
                    // シオカラトンボ: classic Japanese powdery sky-blue tail + dark tail tip!
                    tailCol   = lerp565(rgb565(136, 198, 232), rgb565(62, 92, 118), nightBlend * 0.65f);
                    thoraxCol = lerp565(rgb565(94, 148, 176),  rgb565(42, 68, 86),  nightBlend * 0.65f);
                    eyeCol    = lerp565(rgb565(58, 152, 134),  rgb565(26, 68, 66),  nightBlend * 0.65f);
                    stripeCol = lerp565(rgb565(38, 44, 52),    rgb565(20, 24, 30),  nightBlend * 0.65f);
                }
                uint16_t wingCol = lerp565(isRed ? rgb565(252, 232, 214) : rgb565(228, 244, 255), rgb565(118, 134, 154), nightBlend * 0.62f);

                // High-frequency shimmering 4-wing translucent dragonfly blur (forewings + hindwings!)
                float shimmer = sinf(ins.phase * 5.2f);
                float wSpread1 = (3.4f + shimmer * 1.4f) * ds;
                float wSpread2 = (3.2f - shimmer * 1.4f) * ds;
                float tx = ins.x + d * 1.8f * ds, ty = ins.y;
                // Back pair of wings
                fillEllipseRot(fb, W, H, tx - d * 1.6f * ds, ty - wSpread1, 5.4f * ds, 1.45f * ds, -d * (0.42f + shimmer * 0.16f), wingCol, 0.56f * fade);
                fillEllipseRot(fb, W, H, tx - d * 3.0f * ds, ty - wSpread2 * 0.82f, 4.8f * ds, 1.35f * ds, -d * (0.62f - shimmer * 0.16f), wingCol, 0.48f * fade);
                // Slender elongated segmented abdomen (tail!)
                float tailEndX = ins.x - d * 10.6f * ds;
                float tailEndY = ins.y + (ins.state == 1 ? 1.4f : 0.4f) * ds;
                drawLineBlend(fb, W, H, tx, ty, tailEndX, tailEndY, tailCol, fade, fmaxf(1.4f, 1.85f * ds));
                if (isOni) {
                    // Iconic yellow bands along Oniyanma's black abdomen!
                    for (int seg = 1; seg <= 3; ++seg) {
                        float u = seg * 0.25f;
                        fillCircleBlend(fb, W, H, tx + (tailEndX - tx) * u, ty + (tailEndY - ty) * u, fmaxf(0.8f, 1.0f * ds), stripeCol, fade);
                    }
                } else if (isGin) {
                    // Electric-blue waist band on Ginyanma!
                    fillCircleBlend(fb, W, H, tx - d * 2.2f * ds, ty + 0.2f * ds, fmaxf(1.0f, 1.25f * ds), stripeCol, fade);
                } else {
                    // Dark subtle tail tip (Shiokara & Red Dragonfly!)
                    drawLineBlend(fb, W, H, tx + (tailEndX - tx) * 0.78f, ty + (tailEndY - ty) * 0.78f, tailEndX, tailEndY, stripeCol, fade, fmaxf(1.3f, 1.65f * ds));
                }
                // Plump thorax + rounded compound-eye head!
                fillEllipseRot(fb, W, H, tx, ty, 2.5f * ds, 1.85f * ds, 0.0f, thoraxCol, fade);
                fillCircleBlend(fb, W, H, tx + d * 2.5f * ds, ty - 0.35f * ds, fmaxf(1.35f, 1.65f * ds), eyeCol, fade);
                // Front shimmering translucent wing pair (slightly brighter highlight!)
                fillEllipseRot(fb, W, H, tx - d * 0.6f * ds, ty - wSpread2 * 0.92f, 5.6f * ds, 1.45f * ds, -d * (0.28f - shimmer * 0.16f), wingCol, 0.62f * fade);
                break;
            }
        }
    }
}

void NatureScene::drawSnowman(uint16_t* fb) {
    if (!snowman.active || snowman.stage == 0) return; // Nothing drawn until Parent & Child actually start rolling snow!
    float mp = constrain(snowman.meltProgress, 0.0f, 1.0f);
    float rem = 1.0f - mp;
    if (rem <= 0.02f) return;

    float s = snowman.scale;
    float x = snowman.x, y = snowman.y;
    uint16_t snowCol  = lerp565(rgb565(250, 252, 255), rgb565(174, 196, 222), nightBlend * 0.72f);
    uint16_t shadeCol = lerp565(rgb565(204, 220, 238), rgb565(112, 134, 166), nightBlend * 0.74f);
    uint16_t puddleC  = lerp565(rgb565(132, 186, 228), rgb565(46, 72, 108), nightBlend * 0.72f);
    static const uint16_t SCARF_COLS[3] = { rgb565(222, 54, 58), rgb565(52, 132, 214), rgb565(56, 174, 106) };
    uint16_t scarfCol = lerp565(SCARF_COLS[snowman.scarfColorIdx % 3], rgb565(42, 36, 48), nightBlend * 0.55f);

    // Real Sun/Moon directional cast shadow for Snowman (scales down as snowman melts, vanishes in cloudy/snow!)
    if (snowman.stage >= 3) {
        drawGroundCastShadow(fb, x, y, 13.0f * s * rem, 3.2f * s * rem, 30.0f * s * rem, 0.86f);
    }

    // STAGE 1 & 2: Physically rolling two separate snowballs, then lifting head snowball onto base!
    if (snowman.stage == 1 || snowman.stage == 2) {
        // Bottom snowball rolled by Parent (with subtle rotating snow-texture dimple so you SEE it rolling!)
        float bx = snowman.botX;
        float br = snowman.botR;
        float by = y - br * 0.90f;
        fillEllipseRot(fb, W, H, bx, y + 0.6f * s, br * 0.95f, br * 0.24f, 0, rgb565(18, 30, 38), 0.25f);
        fillCircleBlend(fb, W, H, bx + 0.7f * s, by + 0.7f * s, br, shadeCol, 0.96f);
        fillCircleBlend(fb, W, H, bx, by, br * 0.96f, snowCol, 1.0f);
        if (snowman.stage == 1) {
            float dx = cosf(snowman.botRollAng) * br * 0.45f;
            float dy = sinf(snowman.botRollAng) * br * 0.45f;
            fillCircleBlend(fb, W, H, bx + dx, by + dy, fmaxf(1.2f, br * 0.16f), shadeCol, 0.55f);
        }

        // Smaller head snowball rolled by Child (and lifted in an arc during Stage 2!)
        float hx = snowman.headX;
        float hy = snowman.headY;
        float hr = snowman.headR;
        if (snowman.stage == 1) {
            fillEllipseRot(fb, W, H, hx, y + 0.6f * s, hr * 0.95f, hr * 0.24f, 0, rgb565(18, 30, 38), 0.25f);
        }
        fillCircleBlend(fb, W, H, hx + 0.5f * s, hy + 0.5f * s, hr, shadeCol, 0.96f);
        fillCircleBlend(fb, W, H, hx, hy, hr * 0.96f, snowCol, 1.0f);
        if (snowman.stage == 1) {
            float dx = cosf(snowman.headRollAng) * hr * 0.45f;
            float dy = sinf(snowman.headRollAng) * hr * 0.45f;
            fillCircleBlend(fb, W, H, hx + dx, hy + dy, fmaxf(1.0f, hr * 0.16f), shadeCol, 0.55f);
        }
        return;
    }

    // STAGE 3 & 4: Stacked snowman being decorated step-by-step, then persisting & slowly melting!
    // 1. Expanding meltwater puddle beneath snowman as meltProgress increases!
    if (mp > 0.05f) {
        float pudRx = (6.0f + mp * 18.0f) * s;
        float pudRy = (1.6f + mp * 3.8f) * s;
        float pudA  = constrain((mp - 0.05f) * 1.4f, 0.0f, 0.65f) * fminf(1.0f, rem * 3.0f);
        fillEllipseRot(fb, W, H, x, y + 0.8f * s, pudRx, pudRy, 0, puddleC, pudA);
    }

    // 2. Plump bottom snowball (flattens & slumps smoothly as it melts!)
    float botRx = 9.6f * (0.35f + 0.65f * rem) * (1.0f + mp * 0.28f) * s;
    float botRy = 8.8f * (0.20f + 0.80f * rem) * s;
    float botY = y - botRy * 0.88f;
    fillEllipseRot(fb, W, H, x + 0.8f * s, botY + 0.8f * s, botRx, botRy, 0, shadeCol, 0.95f);
    fillEllipseRot(fb, W, H, x, botY, botRx * 0.96f, botRy * 0.96f, 0, snowCol, 1.0f);

    // 3. Head snowball + progressive decorations in Stage 3 (100% present in Stage 4, fading smoothly with melt)
    if (rem > 0.16f) {
        float headRem = constrain((rem - 0.16f) / 0.84f, 0.0f, 1.0f);
        float headRx = 6.6f * (0.28f + 0.72f * headRem) * s;
        float headRy = 6.2f * (0.22f + 0.78f * headRem) * s;
        float tiltX = mp * 2.8f * s;
        float headX = x + tiltX;
        float headY = botY - botRy * 0.78f - headRy * 0.65f;

        fillEllipseRot(fb, W, H, headX + 0.6f * s, headY + 0.6f * s, headRx, headRy, 0, shadeCol, 0.95f);
        fillEllipseRot(fb, W, H, headX, headY, headRx * 0.95f, headRy * 0.95f, 0, snowCol, 1.0f);

        float decStep = (snowman.stage == 4) ? 1.0f : snowman.stageT;
        uint16_t coal = rgb565(34, 30, 32);
        uint16_t twig = rgb565(102, 68, 44);

        // Step A (0.05..0.38): Scarf + coal eyes & buttons
        if (decStep > 0.05f) {
            float a1 = constrain((decStep - 0.05f) / 0.25f, 0.0f, 1.0f) * headRem;
            float neckY = headY + headRy * 0.85f;
            fillEllipseRot(fb, W, H, headX, neckY, headRx * 0.92f, 1.8f * s * headRem, 0, scarfCol, a1);
            drawLineBlend(fb, W, H, headX + headRx * 0.45f, neckY, headX + headRx * 0.72f, neckY + 5.2f * s * headRem, scarfCol, a1, fmaxf(1.6f, 2.2f * s));
            fillCircleBlend(fb, W, H, headX - 2.0f * s * headRem, headY - 1.2f * s * headRem, fmaxf(0.9f, 1.05f * s), coal, a1);
            fillCircleBlend(fb, W, H, headX + 2.0f * s * headRem, headY - 1.2f * s * headRem, fmaxf(0.9f, 1.05f * s), coal, a1);
            fillCircleBlend(fb, W, H, x, botY - 2.0f * s * headRem, fmaxf(0.8f, 1.0f * s), coal, a1);
            fillCircleBlend(fb, W, H, x, botY + 1.5f * s * headRem, fmaxf(0.8f, 1.0f * s), coal, a1);
        }
        // Step B (0.38..0.72): Carrot nose + twig arms
        if (decStep > 0.38f) {
            float a2 = constrain((decStep - 0.38f) / 0.25f, 0.0f, 1.0f) * headRem;
            float droop = mp * 5.0f * s;
            drawLineBlend(fb, W, H, x - botRx * 0.85f, botY - botRy * 0.25f, x - botRx * 1.55f, botY - botRy * 0.75f + droop, twig, a2, fmaxf(1.2f, 1.4f * s));
            drawLineBlend(fb, W, H, x + botRx * 0.85f, botY - botRy * 0.25f, x + botRx * 1.55f, botY - botRy * 0.75f + droop, twig, a2, fmaxf(1.2f, 1.4f * s));
            drawLineBlend(fb, W, H, headX, headY + 0.4f * s * headRem, headX + 3.6f * s * headRem, headY + 1.0f * s * headRem, rgb565(246, 134, 36), a2, fmaxf(1.4f, 1.8f * s));
        }
        // Step C (0.72..1.00): Red bucket hat on top!
        if (decStep > 0.72f) {
            float a3 = constrain((decStep - 0.72f) / 0.22f, 0.0f, 1.0f) * headRem;
            float hatAng = 0.14f + mp * 0.65f;
            float hx = headX + sinf(hatAng) * 2.5f * s;
            float hy = headY - headRy * 0.92f;
            fillEllipseRot(fb, W, H, hx, hy, headRx * 0.72f, 3.6f * s * headRem, hatAng, rgb565(212, 62, 68), a3);
        }
    }
}

void NatureScene::drawUfoAndAlien(uint16_t* fb) {
    if (!ufo.active) return;
    float s = S;

    // 1. Glowing Translucent Yellow Tractor Beam ("ういーん")
    if (ufo.beamAlpha > 0.02f) {
        float ba = ufo.beamAlpha * ufo.beamFlicker;
        float topY = ufo.y + 12.0f * s;
        float botY = house.y + 6.0f * s;
        float topHalfW = 14.0f * s;
        float botHalfW = 54.0f * s;
        float bx[4] = { ufo.x - topHalfW, ufo.x + topHalfW, ufo.x + botHalfW, ufo.x - botHalfW };
        float by[4] = { topY, topY, botY, botY };
        fillPolygonBlend(fb, W, H, bx, by, 4, rgb565(255, 242, 118), ba * 0.34f);
        // Inner brighter core beam
        float ix[4] = { ufo.x - topHalfW * 0.55f, ufo.x + topHalfW * 0.55f, ufo.x + botHalfW * 0.52f, ufo.x - botHalfW * 0.52f };
        fillPolygonBlend(fb, W, H, ix, by, 4, rgb565(255, 252, 185), ba * 0.24f);
        // Animated floating light rings moving along the beam!
        for (int k = 0; k < 4; ++k) {
            float dirSign = (ufo.phase == 4 || ufo.isAbductionScare) ? -1.0f : 1.0f;
            float prog = fmodf(ufo.lightPhase * 0.22f * dirSign + k * 0.25f + 4.0f, 1.0f);
            float ry = topY + (botY - topY) * prog;
            float rw = topHalfW + (botHalfW - topHalfW) * prog;
            drawLineBlend(fb, W, H, ufo.x - rw * 0.85f, ry, ufo.x + rw * 0.85f, ry, rgb565(255, 255, 200), ba * 0.45f, fmaxf(1.4f, 2.0f * s));
        }
        // Bright yellow spotlight pool on the meadow ground!
        fillEllipseRot(fb, W, H, ufo.x, house.y + 2.0f * s, botHalfW * 0.92f, 9.0f * s, 0, rgb565(255, 244, 132), ba * 0.42f);
    }

    // 2. Classic Iconic "Grey Alien" Visitor (slender pale silver-grey body, big teardrop head, large slanted glossy black almond eyes!)
    if (ufo.alienAlpha > 0.02f) {
        float ax = ufo.alienX;
        float ay = ufo.alienY - ufo.alienJumpY;
        float aa = ufo.alienAlpha;
        float as = 1.72f * s;
        uint16_t greySkin  = rgb565(196, 206, 212);
        uint16_t greyShade = rgb565(142, 154, 164);
        uint16_t greyHi    = rgb565(228, 236, 242);
        uint16_t eyeBlk    = rgb565(10, 12, 16);

        // Real Sun/Moon directional cast shadow when on meadow
        if (ufo.phase == 3) {
            drawGroundCastShadow(fb, ax, house.y, 5.2f * as, 1.5f * as, 20.0f * as, aa);
        }

        // Slender, graceful long alien legs!
        float legStep = (ufo.phase == 3) ? sinf(ufo.phaseTimer * 5.2f) * 1.4f * as : 0.0f;
        drawLineBlend(fb, W, H, ax - 1.5f * as, ay - 7.8f * as, ax - 2.4f * as - legStep, ay, greyShade, aa, fmaxf(1.3f, 1.6f * as));
        drawLineBlend(fb, W, H, ax + 1.5f * as, ay - 7.8f * as, ax + 2.4f * as + legStep, ay, greySkin,  aa, fmaxf(1.3f, 1.6f * as));

        // Long slender arms waving playfully with 3-fingered hands!
        float wave = sinf(ufo.lightPhase * 2.1f) * 3.4f * as;
        float lHandX = ax - 7.6f * as, lHandY = ay - 11.2f * as + wave;
        float rHandX = ax + 7.6f * as, rHandY = ay - 14.8f * as - wave;
        drawLineBlend(fb, W, H, ax - 2.6f * as, ay - 13.0f * as, ax - 5.2f * as, ay - 11.0f * as + wave * 0.4f, greyShade, aa, fmaxf(1.2f, 1.4f * as));
        drawLineBlend(fb, W, H, ax - 5.2f * as, ay - 11.0f * as + wave * 0.4f, lHandX, lHandY, greySkin, aa, fmaxf(1.1f, 1.3f * as));
        drawLineBlend(fb, W, H, ax + 2.6f * as, ay - 13.0f * as, ax + 5.4f * as, ay - 13.2f * as - wave * 0.4f, greySkin, aa, fmaxf(1.2f, 1.4f * as));
        drawLineBlend(fb, W, H, ax + 5.4f * as, ay - 13.2f * as - wave * 0.4f, rHandX, rHandY, greySkin, aa, fmaxf(1.1f, 1.3f * as));
        fillCircleBlend(fb, W, H, lHandX, lHandY, 1.0f * as, greySkin, aa);
        fillCircleBlend(fb, W, H, rHandX, rHandY, 1.0f * as, greySkin, aa);

        // Slender tapered alien torso + thin neck!
        float txA[4] = { ax - 2.8f * as, ax + 2.8f * as, ax + 1.7f * as, ax - 1.7f * as };
        float tyA[4] = { ay - 13.8f * as, ay - 13.8f * as, ay - 7.2f * as, ay - 7.2f * as };
        fillPolygonBlend(fb, W, H, txA, tyA, 4, greyShade, aa);
        fillEllipseRot(fb, W, H, ax, ay - 10.6f * as, 2.3f * as, 3.2f * as, 0, greySkin, aa * 0.85f);
        drawLineBlend(fb, W, H, ax, ay - 13.8f * as, ax, ay - 16.4f * as, greyShade, aa, fmaxf(1.2f, 1.5f * as));

        // Iconic oversized inverted-teardrop "Grey Alien" head (broad smooth dome + narrow tapered chin!)
        float headY = ay - 20.6f * as;
        fillEllipseRot(fb, W, H, ax, headY - 1.1f * as, 5.2f * as, 4.4f * as, 0, greySkin, aa); // broad domed cranium
        float chinX[3] = { ax - 4.7f * as, ax + 4.7f * as, ax };
        float chinY[3] = { headY - 0.2f * as, headY - 0.2f * as, headY + 4.8f * as };
        fillPolygonBlend(fb, W, H, chinX, chinY, 3, greySkin, aa); // classic pointed tapered chin!
        fillCircleBlend(fb, W, H, ax, headY + 4.0f * as, 1.4f * as, greySkin, aa); // soft rounded chin tip
        // Soft metallic forehead sheen
        fillEllipseRot(fb, W, H, ax - 1.4f * as, headY - 3.2f * as, 2.2f * as, 1.1f * as, -0.2f, greyHi, aa * 0.65f);

        // Signature large slanted glossy pitch-black almond eyes + crisp specular highlights!
        fillEllipseRot(fb, W, H, ax - 2.15f * as, headY + 0.35f * as, 1.95f * as, 1.25f * as,  0.46f, eyeBlk, aa);
        fillEllipseRot(fb, W, H, ax + 2.15f * as, headY + 0.35f * as, 1.95f * as, 1.25f * as, -0.46f, eyeBlk, aa);
        fillCircleBlend(fb, W, H, ax - 2.7f * as, headY - 0.15f * as, 0.55f * as, rgb565(255, 255, 255), aa * 0.92f);
        fillCircleBlend(fb, W, H, ax + 1.6f * as, headY - 0.15f * as, 0.55f * as, rgb565(255, 255, 255), aa * 0.92f);
        // Subtle tiny slit mouth
        drawLineBlend(fb, W, H, ax - 0.9f * as, headY + 3.0f * as, ax + 0.9f * as, headY + 3.0f * as, rgb565(88, 98, 108), aa * 0.8f, fmaxf(0.8f, 0.9f * as));
    }

    // 3. Classic Metallic Saucer UFO with Glowing Cyan Dome & Spinning Colorful Rim Lights!
    float ux = ufo.x, uy = ufo.y;
    fillGlowAdd(fb, W, H, ux, uy + 4.0f * s, 54.0f * s, 120, 235, 255, 0.28f);
    // Cyan glass dome
    fillUpperSemiCircle(fb, W, H, ux, uy - 2.0f * s, 22.0f * s, rgb565(132, 232, 255), 0.88f);
    fillCircleBlend(fb, W, H, ux - 7.0f * s, uy - 12.0f * s, 5.0f * s, rgb565(235, 252, 255), 0.72f);
    // Metallic saucer body (two-tone silver + underside shadow)
    fillEllipseRot(fb, W, H, ux, uy + 4.0f * s, 44.0f * s, 11.5f * s, ufo.tilt, rgb565(108, 122, 142), 1.0f);
    fillEllipseRot(fb, W, H, ux, uy + 1.5f * s, 42.0f * s, 9.0f * s,  ufo.tilt, rgb565(198, 210, 226), 1.0f);
    // Underside emitter lens
    fillEllipseRot(fb, W, H, ux, uy + 11.5f * s, 14.0f * s, 4.0f * s, ufo.tilt,
                   ufo.beamAlpha > 0.05f ? rgb565(255, 248, 150) : rgb565(140, 220, 240), 0.95f);
    // Rotating colorful rim lights!
    static const uint16_t RIM_COLS[4] = {
        rgb565(255, 92, 118), rgb565(255, 232, 82), rgb565(82, 246, 178), rgb565(96, 198, 255)
    };
    for (int i = 0; i < 6; ++i) {
        float ang = fmodf(ufo.lightPhase * 0.55f + i * (3.14159f / 3.0f), 6.2831853f);
        if (sinf(ang) < -0.15f) continue; // front side of saucer
        float lx = ux + cosf(ang) * 34.0f * s;
        float ly = uy + 2.5f * s + sinf(ang) * 4.5f * s + cosf(ang) * sinf(ufo.tilt) * 34.0f * s;
        fillCircleBlend(fb, W, H, lx, ly, 3.0f * s, RIM_COLS[i & 3], 0.98f);
    }
}

// =========================================================================
// 🎄 CHRISTMAS EVE MIDNIGHT RARE EVENT (12/25 0:00)
// Santa Claus rides his Reindeer Sleigh, lands on the roof, climbs DOWN
// the chimney, places Christmas presents inside, climbs BACK UP, boards
// the sleigh, and flies away across the starry winter night sky!
// =========================================================================
void NatureScene::spawnSantaEvent() {
    ufo.active = false;
    house.residents.clear();
    house.christmasMorningDebug = false;
    house.christmasMorningActive = false;

    santa.active = true;
    santa.phase = 0;
    santa.timer = 0.0f;
    santa.sleighX = -140.0f * S;
    santa.sleighY = H * 0.16f;
    santa.sleighAngle = 0.05f;
    santa.santaVisible = false;
    santa.santaInHouse = false;
    santa.giftSackFull = true;
    santa.reindeerPhase = 0.0f;
    santa.bellTimer = 0.2f;
    santa.sparkleAccum = 0.0f;
    santa.sparkles.clear();
    if (sound) sound->triggerSfx(SFX_SANTA_BELLS, 0.90f);
}

void NatureScene::triggerChristmasMorning() {
    santa.active = false;
    house.residents.clear();
    house.christmasPresentsPlaced = true;
    house.christmasMorningActive = true;
    house.christmasMorningDebug = true;
    house.christmasMorningTime = 0.0f;
    house.isLightsOn = true;
    if (snowLevel < 0.55f) snowLevel = 0.65f;
    if (sound) sound->triggerSfx(SFX_SANTA_BELLS, 0.72f);
}

void NatureScene::updateSantaEvent(float dt) {
    if (!santa.active) return;

    santa.timer += dt;
    santa.reindeerPhase += dt * ((santa.phase == 0 || santa.phase == 7) ? 10.5f : 2.2f);

    float hs = house.scale;
    float roofLandX = house.x - 16.0f * hs;
    float roofLandY = house.y - 115.0f * hs;
    float chimX = house.x + 24.0f * hs;
    float chimTopY = house.y - 107.0f * hs;

    auto emitSparkle = [&](float sx, float sy, int cnt) {
        static const uint16_t COLS[3] = {
            rgb565(255, 232, 110), rgb565(255, 250, 215), rgb565(255, 172, 196)
        };
        for (int k = 0; k < cnt && santa.sparkles.size() < 48; ++k) {
            SantaSparkle sp;
            sp.x = sx + frand(-10.0f, 10.0f) * S;
            sp.y = sy + frand(-6.0f, 6.0f) * S;
            sp.vx = frand(-28.0f, 10.0f) * S;
            sp.vy = frand(-14.0f, 22.0f) * S;
            sp.life = 0.0f;
            sp.maxLife = frand(0.65f, 1.35f);
            sp.size = frand(1.4f, 2.8f) * S;
            sp.col = COLS[esp_random() % 3];
            santa.sparkles.push_back(sp);
        }
    };

    switch (santa.phase) {
        case 0: { // Swoop gracefully from upper-left sky down toward the roof! (5.4s)
            float u = constrain(santa.timer / 5.4f, 0.0f, 1.0f);
            float ease = u * u * (3.0f - 2.0f * u);
            float startX = -140.0f * S, startY = H * 0.15f;
            santa.sleighX = startX + (roofLandX - startX) * ease;
            // Graceful soaring arc dipping down onto the snowy roof
            float arcLift = sinf(u * 3.1415926f) * 32.0f * S;
            santa.sleighY = startY + (roofLandY - startY) * ease - arcLift;
            santa.sleighAngle = (u < 0.78f) ? (0.14f * (1.0f - u * 0.5f)) : (0.08f * (1.0f - (u - 0.78f) / 0.22f));
            santa.santaVisible = false;
            santa.santaInHouse = false;

            santa.sparkleAccum += dt;
            if (santa.sparkleAccum >= 0.055f) {
                santa.sparkleAccum = 0.0f;
                emitSparkle(santa.sleighX - 18.0f * S, santa.sleighY + 6.0f * S, 2);
            }
            santa.bellTimer -= dt;
            if (santa.bellTimer <= 0.0f) {
                santa.bellTimer = 2.1f;
                if (sound) sound->triggerSfx(SFX_SANTA_BELLS, 0.85f);
            }
            if (u >= 1.0f) {
                santa.phase = 1;
                santa.timer = 0.0f;
                emitSparkle(roofLandX, roofLandY + 4.0f * S, 6);
            }
            break;
        }
        case 1: { // Settle calmly on the roof (1.4s)
            santa.sleighX = roofLandX;
            santa.sleighY = roofLandY;
            santa.sleighAngle = 0.0f;
            if (santa.timer >= 1.4f) {
                santa.phase = 2;
                santa.timer = 0.0f;
                santa.santaVisible = true;
                santa.santaX = roofLandX + 6.0f * S;
                santa.santaY = roofLandY + 2.0f * S;
                santa.santaClipY = 9999.0f;
            }
            break;
        }
        case 2: { // Santa hops out of the sleigh & walks across the roof to the chimney! (2.1s)
            float u = constrain(santa.timer / 2.1f, 0.0f, 1.0f);
            float sx0 = roofLandX + 6.0f * S, sy0 = roofLandY + 2.0f * S;
            santa.santaX = sx0 + (chimX - sx0) * u;
            float hop = fabsf(sinf(u * 3.1415926f * 5.0f)) * 3.0f * S;
            santa.santaY = sy0 + (chimTopY - sy0) * u - hop;
            santa.santaClipY = 9999.0f;
            if (u >= 1.0f) {
                santa.phase = 3;
                santa.timer = 0.0f;
                emitSparkle(chimX, chimTopY, 5);
            }
            break;
        }
        case 3: { // Santa shimmies DOWN into the chimney with his big gift sack! (2.3s)
            float u = constrain(santa.timer / 2.3f, 0.0f, 1.0f);
            float shimmy = sinf(u * 18.0f) * 1.4f * S * (1.0f - u);
            santa.santaX = chimX + shimmy;
            santa.santaY = chimTopY + u * 29.0f * S;
            santa.santaClipY = chimTopY + 1.0f * S;
            if (u >= 1.0f) {
                santa.phase = 4;
                santa.timer = 0.0f;
                santa.santaVisible = false;
                santa.santaInHouse = true;
                house.isLightsOn = true;
            }
            break;
        }
        case 4: { // Inside the house placing Christmas presents! (3.8s — visible through lit window!)
            santa.santaVisible = false;
            santa.santaInHouse = true;
            if (santa.timer >= 1.7f && !house.christmasPresentsPlaced) {
                house.christmasPresentsPlaced = true;
                if (sound) sound->triggerSfx(SFX_TAG_POP, 0.65f);
            }
            if (santa.timer >= 3.8f) {
                santa.phase = 5;
                santa.timer = 0.0f;
                santa.santaInHouse = false;
                santa.santaVisible = true;
                santa.giftSackFull = false; // Gifts delivered!
                santa.santaX = chimX;
                santa.santaY = chimTopY + 29.0f * S;
                santa.santaClipY = chimTopY + 1.0f * S;
                emitSparkle(chimX, chimTopY, 6);
            }
            break;
        }
        case 5: { // Santa climbs BACK UP out of the chimney! (2.3s)
            float u = constrain(santa.timer / 2.3f, 0.0f, 1.0f);
            float shimmy = sinf(u * 16.0f) * 1.2f * S * (1.0f - u);
            santa.santaX = chimX + shimmy;
            santa.santaY = chimTopY + (1.0f - u) * 29.0f * S;
            santa.santaClipY = chimTopY + 1.0f * S;
            if (u >= 1.0f) {
                santa.phase = 6;
                santa.timer = 0.0f;
                santa.santaClipY = 9999.0f;
            }
            break;
        }
        case 6: { // Santa walks back from chimney & hops into his sleigh! (2.0s)
            float u = constrain(santa.timer / 2.0f, 0.0f, 1.0f);
            float tx = roofLandX + 6.0f * S, ty = roofLandY + 2.0f * S;
            santa.santaX = chimX + (tx - chimX) * u;
            float hop = fabsf(sinf(u * 3.1415926f * 5.0f)) * 3.0f * S;
            santa.santaY = chimTopY + (ty - chimTopY) * u - hop;
            if (u >= 1.0f) {
                santa.phase = 7;
                santa.timer = 0.0f;
                santa.santaVisible = false;
                if (sound) sound->triggerSfx(SFX_SANTA_BELLS, 0.95f);
                emitSparkle(roofLandX, roofLandY, 10);
            }
            break;
        }
        case 7: { // Reindeer & Sleigh soar diagonally UP & AWAY into the starry night sky! (5.6s)
            float u = constrain(santa.timer / 5.6f, 0.0f, 1.0f);
            float ease = u * u * (2.2f - 1.2f * u);
            float endX = (float)W + 220.0f * S;
            float endY = -55.0f * S;
            santa.sleighX = roofLandX + (endX - roofLandX) * ease;
            santa.sleighY = roofLandY + (endY - roofLandY) * ease - sinf(u * 3.1415926f) * 22.0f * S;
            santa.sleighAngle = -0.24f * constrain(u * 2.2f, 0.0f, 1.0f);

            santa.sparkleAccum += dt;
            if (santa.sparkleAccum >= 0.045f) {
                santa.sparkleAccum = 0.0f;
                emitSparkle(santa.sleighX - 20.0f * S, santa.sleighY + 6.0f * S, 2);
            }
            santa.bellTimer -= dt;
            if (santa.bellTimer <= 0.0f && u < 0.72f) {
                santa.bellTimer = 2.0f;
                if (sound) sound->triggerSfx(SFX_SANTA_BELLS, 0.80f * (1.0f - u * 0.5f));
            }
            if (u >= 1.0f) {
                santa.active = false;
            }
            break;
        }
    }

    for (auto& sp : santa.sparkles) {
        sp.life += dt;
        sp.x += sp.vx * dt;
        sp.y += sp.vy * dt;
        sp.vy += 12.0f * S * dt;
    }
    santa.sparkles.erase(std::remove_if(santa.sparkles.begin(), santa.sparkles.end(),
        [](const SantaSparkle& p){ return p.life >= p.maxLife; }), santa.sparkles.end());
}

void NatureScene::drawSantaEvent(uint16_t* fb) {
    if (!santa.active) return;

    // 1. Magical golden stardust sparkles
    for (const auto& sp : santa.sparkles) {
        float a = constrain(1.0f - sp.life / sp.maxLife, 0.0f, 1.0f);
        fillGlowAdd(fb, W, H, sp.x, sp.y, sp.size * 3.2f, 255, 224, 110, a * 0.45f);
        fillCircleBlend(fb, W, H, sp.x, sp.y, sp.size, sp.col, a * 0.95f);
    }

    float s = S * 1.18f;
    float sx = santa.sleighX, sy = santa.sleighY;
    float ang = santa.sleighAngle;
    float ca = cosf(ang), sa = sinf(ang);
    auto xf = [&](float lx, float ly, float& ox, float& oy) {
        ox = sx + lx * ca - ly * sa;
        oy = sy + lx * sa + ly * ca;
    };

    // Palette
    uint16_t redCoat   = rgb565(222, 34, 42);
    uint16_t redDark   = rgb565(168, 22, 30);
    uint16_t goldCol   = rgb565(246, 206, 78);
    uint16_t whiteFur  = rgb565(250, 250, 255);
    uint16_t skinCol   = rgb565(252, 212, 182);
    uint16_t deerBrown = rgb565(142, 92, 54);
    uint16_t deerDark  = rgb565( 96, 58, 32);
    uint16_t deerBelly = rgb565(212, 182, 144);
    uint16_t sackCol   = rgb565(238, 232, 218);

    bool inAir = (santa.phase == 0 || santa.phase == 7);

    // 2. Reindeer Team (2 reindeer pulling ahead to the right; lead Rudolph has a glowing red nose!)
    float reinAttachX, reinAttachY;
    xf(16.0f * s, -4.0f * s, reinAttachX, reinAttachY);
    for (int ri = 0; ri < 2; ++ri) {
        bool isRudolph = (ri == 1);
        float rxOff = (ri == 0 ? 44.0f : 76.0f) * s;
        float bob = inAir ? (sinf(santa.reindeerPhase + ri * 1.4f) * 3.8f * s) : (sinf(santa.reindeerPhase + ri) * 0.6f * s);
        float ryOff = (inAir ? -5.0f * ri : 0.0f) * s + bob;
        float dx, dy;
        xf(rxOff, ryOff, dx, dy);

        // Glowing golden harness rein connecting sleigh to reindeer!
        drawLineBlend(fb, W, H, reinAttachX, reinAttachY, dx + 2.0f * s, dy - 6.0f * s, goldCol, 0.80f, fmaxf(1.0f, 1.1f * s));

        // Galloping legs
        float legSwing = inAir ? sinf(santa.reindeerPhase + ri * 1.5f) * 5.2f * s : 0.0f;
        drawLineBlend(fb, W, H, dx - 6.0f * s, dy - 1.0f * s, dx - 9.0f * s - legSwing, dy + 7.5f * s, deerDark, 1.0f, fmaxf(1.3f, 1.6f * s));
        drawLineBlend(fb, W, H, dx + 6.0f * s, dy - 1.0f * s, dx + 9.0f * s + legSwing, dy + 7.5f * s, deerDark, 1.0f, fmaxf(1.3f, 1.6f * s));
        drawLineBlend(fb, W, H, dx - 4.0f * s, dy - 1.0f * s, dx - 6.0f * s + legSwing * 0.8f, dy + 7.8f * s, deerBrown, 1.0f, fmaxf(1.3f, 1.6f * s));
        drawLineBlend(fb, W, H, dx + 5.0f * s, dy - 1.0f * s, dx + 8.0f * s - legSwing * 0.8f, dy + 7.8f * s, deerBrown, 1.0f, fmaxf(1.3f, 1.6f * s));

        // Body + cream belly + cute white tail
        fillEllipseRot(fb, W, H, dx, dy - 3.5f * s, 9.2f * s, 4.4f * s, ang * 0.6f, deerBrown, 1.0f);
        fillEllipseRot(fb, W, H, dx, dy - 1.8f * s, 5.8f * s, 2.0f * s, ang * 0.6f, deerBelly, 0.9f);
        fillCircleBlend(fb, W, H, dx - 9.2f * s, dy - 5.2f * s, 1.7f * s, whiteFur, 0.95f);

        // Neck + festive red collar + head + branching antlers
        drawLineBlend(fb, W, H, dx + 6.5f * s, dy - 5.2f * s, dx + 10.5f * s, dy - 11.2f * s, deerBrown, 1.0f, fmaxf(2.2f, 3.2f * s));
        drawLineBlend(fb, W, H, dx + 6.0f * s, dy - 6.5f * s, dx + 9.5f * s, dy - 6.0f * s, redCoat, 1.0f, fmaxf(1.4f, 1.8f * s));
        fillEllipseRot(fb, W, H, dx + 12.2f * s, dy - 11.8f * s, 4.2f * s, 2.7f * s, 0.1f, deerBrown, 1.0f);
        // Antlers
        drawLineBlend(fb, W, H, dx + 10.2f * s, dy - 13.8f * s, dx + 8.5f * s, dy - 19.5f * s, deerDark, 1.0f, fmaxf(1.0f, 1.2f * s));
        drawLineBlend(fb, W, H, dx + 9.3f * s, dy - 16.5f * s, dx + 12.0f * s, dy - 18.6f * s, deerDark, 1.0f, fmaxf(1.0f, 1.1f * s));
        // Eye
        fillCircleBlend(fb, W, H, dx + 12.8f * s, dy - 12.4f * s, fmaxf(0.8f, 0.9f * s), rgb565(20, 18, 18), 1.0f);
        // Rudolph's iconic glowing red nose!
        if (isRudolph) {
            float nx = dx + 16.2f * s, ny = dy - 11.6f * s;
            fillGlowAdd(fb, W, H, nx, ny, 7.5f * s, 255, 50, 50, 0.85f);
            fillCircleBlend(fb, W, H, nx, ny, fmaxf(1.4f, 1.75f * s), rgb565(255, 48, 52), 1.0f);
        }
    }

    // 3. Classic Red & Gold Sleigh + Gift Boxes Pile!
    float r0x, r0y, r1x, r1y, r2x, r2y;
    xf(-22.0f * s, 6.0f * s, r0x, r0y);
    xf( 18.0f * s, 6.0f * s, r1x, r1y);
    xf( 24.0f * s, 0.5f * s, r2x, r2y);
    // Golden sleigh runners + struts
    drawLineBlend(fb, W, H, r0x, r0y, r1x, r1y, goldCol, 1.0f, fmaxf(1.6f, 2.2f * s));
    drawLineBlend(fb, W, H, r1x, r1y, r2x, r2y, goldCol, 1.0f, fmaxf(1.6f, 2.2f * s));
    float st1x, st1y, st2x, st2y;
    xf(-12.0f * s, 1.0f * s, st1x, st1y);
    xf(  8.0f * s, 1.0f * s, st2x, st2y);
    drawLineBlend(fb, W, H, st1x, st1y, st1x, r0y, goldCol, 1.0f, fmaxf(1.2f, 1.5f * s));
    drawLineBlend(fb, W, H, st2x, st2y, st2x, r1y, goldCol, 1.0f, fmaxf(1.2f, 1.5f * s));

    // Gift sack & colorful wrapped boxes in the back of the sleigh (still visible until delivered!)
    if (santa.giftSackFull && !santa.santaVisible) {
        float gx, gy;
        xf(-11.0f * s, -8.5f * s, gx, gy);
        fillEllipseRot(fb, W, H, gx, gy, 7.5f * s, 6.8f * s, ang, sackCol, 1.0f);
        fillRectBlend(fb, W, H, (int)(gx - 7.0f * s), (int)(gy - 5.0f * s), max(3, (int)(5.5f * s)), max(3, (int)(5.5f * s)), rgb565(46, 174, 88), 255);
        fillRectBlend(fb, W, H, (int)(gx - 1.0f * s), (int)(gy - 6.5f * s), max(3, (int)(5.0f * s)), max(3, (int)(5.0f * s)), rgb565(64, 156, 242), 255);
    }

    // Sleigh red curved body with gold trim
    static const float SL_X[6] = { -22.0f, -18.0f, 14.0f, 19.0f, 14.0f, -17.0f };
    static const float SL_Y[6] = { -11.0f,  -4.0f, -4.0f, -10.0f, 2.5f,  2.5f };
    float sox[6], soy[6];
    for (int i = 0; i < 6; ++i) xf(SL_X[i] * s, SL_Y[i] * s, sox[i], soy[i]);
    fillPolygonBlend(fb, W, H, sox, soy, 6, redCoat, 1.0f);
    drawLineBlend(fb, W, H, sox[0], soy[0], sox[1], soy[1], goldCol, 1.0f, fmaxf(1.2f, 1.6f * s));
    drawLineBlend(fb, W, H, sox[1], soy[1], sox[2], soy[2], goldCol, 1.0f, fmaxf(1.2f, 1.6f * s));
    drawLineBlend(fb, W, H, sox[2], soy[2], sox[3], soy[3], goldCol, 1.0f, fmaxf(1.2f, 1.6f * s));

    // Helper to draw Jolly Santa Claus (clipped neatly at clipY when descending/climbing the chimney!)
    auto drawSantaFigure = [&](float px, float py, float sc, float clipY, bool carrySack, bool waving) {
        auto okY = [&](float yy) { return yy <= clipY; };
        // Boots & legs
        if (okY(py - 2.0f * sc)) {
            fillCircleBlend(fb, W, H, px - 2.4f * sc, py - 1.5f * sc, 2.0f * sc, rgb565(28, 24, 24), 1.0f);
            fillCircleBlend(fb, W, H, px + 2.4f * sc, py - 1.5f * sc, 2.0f * sc, rgb565(28, 24, 24), 1.0f);
        }
        // Plump red coat + white fur hem + black belt & gold buckle
        if (okY(py - 7.5f * sc)) {
            fillEllipseRot(fb, W, H, px, py - 8.2f * sc, 5.4f * sc, 5.8f * sc, 0.0f, redCoat, 1.0f);
            drawLineBlend(fb, W, H, px - 5.0f * sc, py - 3.6f * sc, px + 5.0f * sc, py - 3.6f * sc, whiteFur, 1.0f, fmaxf(1.5f, 2.0f * sc));
            drawLineBlend(fb, W, H, px - 5.0f * sc, py - 7.8f * sc, px + 5.0f * sc, py - 7.8f * sc, rgb565(28, 24, 24), 1.0f, fmaxf(1.4f, 1.8f * sc));
            fillRectBlend(fb, W, H, (int)(px - 1.4f * sc), (int)(py - 9.0f * sc), max(2, (int)(2.8f * sc)), max(2, (int)(2.4f * sc)), goldCol, 255);
        }
        // Big white gift sack over shoulder!
        if (carrySack && okY(py - 10.5f * sc)) {
            float sackR = santa.giftSackFull ? (5.4f * sc) : (3.0f * sc);
            fillEllipseRot(fb, W, H, px - 6.0f * sc, py - 11.5f * sc, sackR, sackR * 1.12f, -0.25f, sackCol, 1.0f);
        }
        // Head + fluffy white beard + rosy cheeks + iconic red Santa hat with pom-pom!
        float hy = py - 15.6f * sc;
        if (okY(hy + 2.5f * sc)) {
            fillCircleBlend(fb, W, H, px, hy, 3.6f * sc, skinCol, 1.0f);
            fillCircleBlend(fb, W, H, px + 0.5f * sc, hy + 2.0f * sc, 3.2f * sc, whiteFur, 1.0f); // fluffy beard!
            fillCircleBlend(fb, W, H, px + 1.4f * sc, hy - 0.6f * sc, fmaxf(0.7f, 0.8f * sc), rgb565(26, 22, 22), 1.0f);
        }
        if (okY(hy - 1.5f * sc)) {
            // White hat brim
            drawLineBlend(fb, W, H, px - 3.8f * sc, hy - 2.2f * sc, px + 3.8f * sc, hy - 2.2f * sc, whiteFur, 1.0f, fmaxf(1.6f, 2.2f * sc));
            // Pointed red Santa hat drooping playfully backward + white pom-pom!
            float hx[3] = { px - 3.5f * sc, px + 3.5f * sc, px - 4.8f * sc };
            float hpy[3] = { hy - 2.6f * sc, hy - 2.6f * sc, hy - 8.2f * sc };
            fillPolygonBlend(fb, W, H, hx, hpy, 3, redCoat, 1.0f);
            fillCircleBlend(fb, W, H, px - 5.2f * sc, hy - 8.2f * sc, fmaxf(1.3f, 1.6f * sc), whiteFur, 1.0f);
        }
        // Waving cheerful arm when riding or departing!
        if (waving && okY(py - 11.0f * sc)) {
            float wv = sinf(santa.timer * 10.0f) * 2.2f * sc;
            drawLineBlend(fb, W, H, px + 4.0f * sc, py - 11.0f * sc, px + 8.5f * sc + wv, py - 16.5f * sc, redDark, 1.0f, fmaxf(1.6f, 2.2f * sc));
            fillCircleBlend(fb, W, H, px + 8.5f * sc + wv, py - 16.5f * sc, fmaxf(1.1f, 1.3f * sc), whiteFur, 1.0f);
        }
    };

    // 4. Draw Santa either seated inside his sleigh OR walking/climbing on the roof & chimney!
    if (!santa.santaVisible && !santa.santaInHouse) {
        float seatX, seatY;
        xf(4.0f * s, -2.0f * s, seatX, seatY);
        drawSantaFigure(seatX, seatY, s * 0.92f, 9999.0f, false, (santa.phase == 7));
    } else if (santa.santaVisible) {
        drawSantaFigure(santa.santaX, santa.santaY, s * 0.96f, santa.santaClipY, true, (santa.phase == 5 && santa.timer > 1.8f));
    }
}
