#include "nature_scene.h"
#include "gfx_utils.h"
#include <math.h>
#include <algorithm>

using namespace gfx;

// =========================================================================
// COUNTRYSIDE LIVING DIORAMA SUBSYSTEMS (nature_life.cpp)
// - Left-meadow Pond/Brook + Ducks, Koi, Basking Turtle, Rain Frogs & Snails
// - Realistic Multi-Stage Pond Fishing (Bait -> Cast -> Plop -> Bite -> Reel -> Unhook -> Bucket!)
// - Seasonal Flora (Spring Dandelions, June Hydrangeas) & Autumn Otsukimi (Moon-Viewing Dango!)
// - Seasonal House Decor (Summer Furin, Halloween Pumpkins, Christmas Lights+Tree, New Year Kadomatsu)
//   with animated Setup / Teardown!
// - Family Pets: Guard/Playful Pet Dog (Doghouse, Patrol, Leash Walks, Frisbee) & Indoor/Outdoor Pet Cat
// - Realistic Multi-Hour Car Events (Visiting Guests Chatting Inside & Family Road Trips!)
// =========================================================================

void NatureScene::initCountrysideLife() {
    // 1. Wide scenic countryside River & Pond on the left meadow (generous shimmering water surface!)
    pond = PondState{};
    pond.cx = W * 0.165f;
    pond.cy = H * 0.822f;
    pond.rx = W * 0.178f;
    pond.ry = H * 0.072f;
    pond.rockX = pond.cx - pond.rx * 0.66f;
    pond.rockY = pond.cy - pond.ry * 0.56f;
    pond.duckCount = 2;
    pond.ducks[0] = { pond.cx - pond.rx * 0.25f, pond.cy - pond.ry * 0.14f, 0, pond.cx + pond.rx * 0.38f, 0.0f, 5.0f, 0.0f, 1, false };
    pond.ducks[1] = { pond.cx + pond.rx * 0.24f, pond.cy + pond.ry * 0.20f, 0, pond.cx - pond.rx * 0.34f, 2.1f, 8.5f, 0.0f, -1, false };
    pond.ducks[2] = { pond.cx - pond.rx * 0.38f, pond.cy - pond.ry * 0.06f, 0, pond.cx + pond.rx * 0.22f, 1.0f, 9.0f, 0.0f, 1, true };
    for (int k = 0; k < 4; ++k) {
        pond.kois[k].x = pond.cx + frand(-pond.rx * 0.60f, pond.rx * 0.60f);
        pond.kois[k].y = pond.cy + frand(-pond.ry * 0.50f, pond.ry * 0.50f);
        pond.kois[k].vx = ((k & 1) ? 1.0f : -1.0f) * frand(10.0f, 18.0f) * S;
        pond.kois[k].vy = frand(-2.5f, 2.5f) * S;
        pond.kois[k].swimPhase = frand(0.0f, 6.283f);
        pond.kois[k].scale = frand(0.95f, 1.28f) * S;
        pond.kois[k].colorIdx = (uint8_t)k;
    }
    pond.turtle = TurtleEnt{};
    pond.turtle.x = pond.rockX + 6.0f * S;
    pond.turtle.y = pond.rockY + 5.0f * S;
    pond.turtle.timer = frand(18.0f, 45.0f);

    // 2. Fishing, Otsukimi & House Decor states
    fishing = FishingState{};
    fishing.bucketX = pond.cx + pond.rx * 1.05f;
    fishing.bucketY = pond.cy + 1.5f * S;

    otsukimi = OtsukimiState{};
    otsukimi.matX = W * 0.49f;
    otsukimi.matY = house.y + 26.0f * S;

    houseDecor = HouseDecorState{};

    // 3. Family Pets: Doghouse nestled cleanly between house and enlarged right tree + Pet Cat indoors!
    petDog = PetDogState{};
    petDog.homeX = W * 0.818f;
    petDog.homeY = house.y + 10.0f * S;
    petDog.x = petDog.homeX - 16.0f * S;
    petDog.y = petDog.homeY + 3.0f * S;
    petDog.targetX = petDog.x;
    petDog.targetY = petDog.y;
    petDog.state = 1;
    petDog.posture = 1; // Sitting neatly on guard ("おすわり")!
    petDog.stateTimer = 10.0f;
    petDog.stateTimer = frand(6.0f, 14.0f);

    petCat = PetCatState{};
    petCat.indoors = true;
    petCat.indoorRoom = 1;
    petCat.x = house.x;
    petCat.y = house.y + 2.0f * S;
    petCat.state = 0;
    petCat.stateTimer = frand(20.0f, 45.0f);

    // 4. Car Event state (Family car parked cleanly left of house along meadow lane!)
    carEvent = CarEventState{};
    carEvent.parkX = W * 0.545f;
    carEvent.carX = carEvent.parkX;
    carEvent.carY = house.y + 18.0f * S;
    carEvent.familyCarParked = true;
    carEvent.eventCooldown = frand(1200.0f, 2400.0f);
}

static HouseDecorType resolveCalendarDecor(int month, int day, SeasonType season) {
    if ((month == 12 && day >= 28) || (month == 1 && day <= 7)) return DECOR_NEWYEAR_KADOMATSU;
    if (month == 12 && day >= 1 && day <= 26)                   return DECOR_CHRISTMAS;
    if (month == 10 && day >= 15 && day <= 31)                  return DECOR_HALLOWEEN;
    if (season == SEASON_SUMMER || (month >= 7 && month <= 8))  return DECOR_SUMMER_FURIN;
    return DECOR_NONE;
}

void NatureScene::triggerDecorDebug(HouseDecorType dec) {
    houseDecor.debugDecor = dec;
    if (dec == DECOR_NONE) {
        if (houseDecor.activeDecor != DECOR_NONE) {
            houseDecor.targetDecor = DECOR_NONE;
            houseDecor.animState = 2; // Tear down cleanly!
            houseDecor.animTimer = 0.0f;
        }
    } else if (houseDecor.activeDecor != dec) {
        houseDecor.targetDecor = dec;
        houseDecor.animState = (houseDecor.activeDecor != DECOR_NONE && houseDecor.progress > 0.1f) ? 2 : 1;
        if (houseDecor.animState == 1) {
            houseDecor.activeDecor = dec;
            houseDecor.progress = 0.0f;
        }
        houseDecor.animTimer = 0.0f;
    }
    // Have Dad/Mom step out to put up or tidy away the decoration!
    if (house.residents.empty() && !isFamilyAwayByCar() && !santa.active) {
        ResidentEnt r;
        r.style = (dec == DECOR_SUMMER_FURIN) ? STYLE_MOM : STYLE_DAD;
        r.isChild = false;
        r.action = RES_ACT_DECOR_TASK;
        r.scale = (r.style == STYLE_DAD ? 1.72f : 1.62f) * S;
        r.doorStepX = house.x;
        r.insideX = house.x + 8.0f * house.scale;
        r.x = r.insideX; r.baseY = house.y; r.y = house.y;
        r.targetX = house.x - 24.0f * house.scale;
        r.state = 0; r.exitDelay = 0.2f; r.facingLeft = true; r.faceDir = -1.0f;
        r.timer = 5.5f;
        house.residents.push_back(r);
    }
}

void NatureScene::triggerPondFishing() {
    if (isFamilyAwayByCar() || santa.active || isSevereWeather()) return;
    house.residents.clear();
    house.doorOpen = 0.0f;
    house.ropeActive = false;
    house.taisoActive = false;
    otsukimi.active = false;

    fishing = FishingState{};
    fishing.active = true;
    fishing.stage = 0;
    fishing.timer = 0.0f;
    fishing.bucketX = pond.cx + pond.rx * 1.05f;
    fishing.bucketY = pond.cy + 1.5f * S;
    fishing.castsLeft = (uint8_t)(2 + (esp_random() % 2));

    ResidentEnt dad;
    dad.style = STYLE_DAD; dad.isChild = false; dad.action = RES_ACT_FISHING;
    dad.scale = 1.72f * S;
    dad.doorStepX = house.x; dad.insideX = house.x + 8.0f * house.scale;
    dad.x = dad.insideX; dad.baseY = pond.cy + 2.0f * S; dad.y = house.y;
    dad.targetX = pond.cx + pond.rx * 1.04f;
    dad.state = 0; dad.exitDelay = 0.0f; dad.facingLeft = true; dad.faceDir = -1.0f;
    dad.timer = 60.0f;
    house.residents.push_back(dad);
}

void NatureScene::triggerOtsukimi() {
    if (isFamilyAwayByCar() || santa.active || isRainyWeather()) return;
    house.residents.clear();
    house.doorOpen = 0.0f;
    house.ropeActive = false;
    house.taisoActive = false;
    fishing.active = false;

    otsukimi.active = true;
    otsukimi.debugForce = true;
    otsukimi.timer = 26.0f;
    otsukimi.dangoCount = 6.0f;
    otsukimi.matX = W * 0.48f;
    otsukimi.matY = house.y + 26.0f * S;

    const ResidentStyle styles[3] = { STYLE_DAD, STYLE_MOM, STYLE_CHILD };
    const float offs[3] = { -16.0f, 16.0f, 0.0f };
    for (int i = 0; i < 3; ++i) {
        ResidentEnt r;
        r.style = styles[i];
        r.isChild = (styles[i] == STYLE_CHILD);
        r.action = RES_ACT_OTSUKIMI;
        r.scale = (r.isChild ? 1.24f : (r.style == STYLE_DAD ? 1.72f : 1.62f)) * S;
        r.doorStepX = house.x; r.insideX = house.x + 8.0f * house.scale;
        r.x = r.insideX; r.baseY = otsukimi.matY; r.y = house.y;
        r.targetX = otsukimi.matX + offs[i] * S;
        r.state = 0; r.exitDelay = i * 0.45f; r.facingLeft = true; r.faceDir = -1.0f;
        r.timer = 22.0f;
        house.residents.push_back(r);
    }
}

void NatureScene::triggerDogWalk() {
    if (isFamilyAwayByCar() || santa.active || isSevereWeather()) return;
    house.residents.clear();
    house.doorOpen = 0.0f;
    fishing.active = false;
    otsukimi.active = false;
    petDog.frisbeeActive = false;
    petDog.state = 5; // On leash walk!
    petDog.stateTimer = 18.0f;

    ResidentEnt walker;
    walker.style = (frand() < 0.55f) ? STYLE_DAD : STYLE_MOM;
    walker.isChild = false; walker.action = RES_ACT_DOG_WALK;
    walker.scale = (walker.style == STYLE_DAD ? 1.72f : 1.62f) * S;
    walker.doorStepX = house.x; walker.insideX = house.x + 8.0f * house.scale;
    walker.x = walker.insideX; walker.baseY = house.y + 28.0f * S; walker.y = house.y;
    walker.targetX = W * 0.34f;
    walker.state = 0; walker.exitDelay = 0.0f; walker.facingLeft = true; walker.faceDir = -1.0f;
    walker.timer = 14.0f;
    house.residents.push_back(walker);
    if (sound) sound->triggerSfx(SFX_DOG_BARK, 0.72f);
}

void NatureScene::triggerDogFrisbee() {
    if (isFamilyAwayByCar() || santa.active || isWetWeather()) return;
    house.residents.clear();
    house.doorOpen = 0.0f;
    fishing.active = false;
    otsukimi.active = false;

    petDog.state = 6; // Frisbee game!
    petDog.frisbeeActive = true;
    petDog.frisPhase = 0;
    petDog.frisThrowsLeft = 3;
    petDog.dogJumpY = 0.0f;
    petDog.stateTimer = 30.0f;

    ResidentEnt player;
    player.style = (frand() < 0.5f) ? STYLE_DAD : STYLE_CHILD;
    player.isChild = (player.style == STYLE_CHILD);
    player.action = RES_ACT_FRISBEE;
    player.scale = (player.isChild ? 1.28f : 1.72f) * S;
    player.doorStepX = house.x; player.insideX = house.x + 8.0f * house.scale;
    player.x = player.insideX; player.baseY = house.y + 28.0f * S; player.y = house.y;
    player.targetX = W * 0.56f;
    player.state = 0; player.exitDelay = 0.0f; player.facingLeft = true; player.faceDir = -1.0f;
    player.timer = 32.0f;
    house.residents.push_back(player);
    if (sound) sound->triggerSfx(SFX_DOG_BARK, 0.78f);
}

void NatureScene::triggerPetCatToggle() {
    if (petCat.indoors) {
        petCat.indoors = false;
        petCat.state = 1; // Exiting house!
        petCat.x = house.x;
        petCat.y = house.y + 2.0f * S;
        petCat.targetX = house.x - frand(45.0f, 110.0f) * S;
        petCat.targetY = house.y + frand(10.0f, 28.0f) * S;
        petCat.stateTimer = frand(18.0f, 34.0f);
        if (sound) sound->triggerSfx(SFX_CAT_MEOW, 0.70f);
    } else {
        petCat.state = 6; // Return inside house!
        petCat.targetX = house.x;
        petCat.targetY = house.y + 2.0f * S;
    }
}

void NatureScene::triggerVisitorCar() {
    if (isFamilyAwayByCar() || santa.active) return;
    if (carEvent.mode == 2) {
        // Already visiting inside -> immediately start friendly departure so user can see leave animation too!
        carEvent.mode = 3;
        carEvent.subPhase = 0;
        carEvent.subTimer = 0.0f;
        return;
    }
    if (carEvent.mode != 0) return;
    carEvent.mode = 1; // Visitor driving in!
    carEvent.subPhase = 0;
    carEvent.carDir = 1;
    carEvent.carX = -95.0f * S;
    carEvent.carY = house.y + 24.0f * S;
    carEvent.parkX = W * 0.525f;
    carEvent.carSpeed = 0.0f;
    carEvent.carColorIdx = (uint8_t)(esp_random() % 4);
    carEvent.visitorCount = (uint8_t)(1 + (esp_random() % 2));
    carEvent.visitorVisible[0] = carEvent.visitorVisible[1] = false;
    carEvent.visitorInside = false;
    // Realistic multi-hour visit duration (1.5 - 3.0 real hours!)
    carEvent.stayHoursTimer = frand(5400.0f, 10800.0f);
    carEvent.subTimer = 0.0f;
}

void NatureScene::triggerFamilyCarTrip() {
    if (santa.active) return;
    if (carEvent.mode == 5) {
        // Already away on trip -> trigger return home now so user can test return animation on demand!
        carEvent.mode = 6;
        carEvent.subPhase = 0;
        carEvent.carDir = 1;
        carEvent.carX = -95.0f * S;
        carEvent.carY = house.y + 18.0f * S;
        carEvent.subTimer = 0.0f;
        return;
    }
    if (carEvent.mode != 0) return;
    house.residents.clear();
    fishing.active = false;
    otsukimi.active = false;
    carEvent.mode = 4; // Family boarding car & heading out!
    carEvent.subPhase = 0;
    carEvent.carX = W * 0.545f;
    carEvent.carY = house.y + 16.0f * S;
    carEvent.carDir = -1;
    carEvent.carSpeed = 0.0f;
    // Realistic multi-hour family road trip (2.0 - 4.5 real hours!)
    carEvent.stayHoursTimer = frand(7200.0f, 16200.0f);
    carEvent.subTimer = 0.0f;
}

void NatureScene::spawnRainCritters(bool forceNow) {
    bool warmSeason = (activeSeason == SEASON_SPRING || activeSeason == SEASON_SUMMER ||
                       (activeSeason == SEASON_AUTUMN && snowLevel < 0.05f));
    if (!forceNow && (!warmSeason || !isRainyWeather())) return;
    int spawned = 0;
    for (int i = 0; i < 5; ++i) {
        if (pond.critters[i].alive) continue;
        auto& c = pond.critters[i];
        c.alive = true;
        c.isSnail = (i >= 3) || (frand() < 0.42f);
        c.dir = (frand() < 0.5f) ? 1 : -1;
        c.x = c.isSnail ? frand(W * 0.52f, W * 0.78f) : frand(W * 0.22f, W * 0.56f);
        c.baseY = c.isSnail ? frand(H * 0.76f, H * 0.85f) : frand(H * 0.76f, H * 0.84f);
        c.y = c.baseY;
        c.vx = (c.isSnail ? frand(2.2f, 3.8f) : frand(14.0f, 22.0f)) * S * c.dir;
        c.hopPhase = 0.0f;
        c.hopTimer = frand(1.2f, 3.4f);
        c.life = 0.0f;
        c.maxLife = frand(35.0f, 70.0f);
        c.colorIdx = (uint8_t)(esp_random() % 3);
        if (++spawned >= (forceNow ? 3 : 1)) break;
    }
    if (sound && spawned > 0) sound->triggerSfx(SFX_FROG_CROAK, 0.72f);
}

void NatureScene::spawnPondTurtle() {
    pond.turtle.visible = true;
    pond.turtle.state = (frand() < 0.65f) ? 1 : 3;
    pond.turtle.x = pond.rockX + 10.0f * S;
    pond.turtle.y = pond.rockY + 5.0f * S;
    pond.turtle.targetX = pond.cx + frand(-pond.rx * 0.45f, pond.rx * 0.45f);
    pond.turtle.timer = frand(22.0f, 45.0f);
    pond.turtle.dir = (pond.turtle.targetX >= pond.turtle.x) ? 1 : -1;
}

// =========================================================================
// UPDATE LOOP FOR ALL COUNTRYSIDE LIFE SUBSYSTEMS
// =========================================================================
void NatureScene::updateCountrysideLife(float dt, bool isNight) {
    bool rainy = isRainyWeather();
    bool snowy = (weather == WEATHER_SNOW || snowLevel > 0.45f);

    // 1. SEASONAL HOUSE DECORATIONS + SETUP / TEARDOWN ANIMATION!
    houseDecor.twinklePhase += dt * 3.8f;
    HouseDecorType desiredDecor = (houseDecor.debugDecor != DECOR_NONE)
                                      ? houseDecor.debugDecor
                                      : resolveCalendarDecor(curMonth, curDay, activeSeason);
    if (houseDecor.animState == 0) {
        if (desiredDecor != houseDecor.activeDecor) {
            houseDecor.targetDecor = desiredDecor;
            if (houseDecor.activeDecor != DECOR_NONE && houseDecor.progress > 0.05f) {
                houseDecor.animState = 2; // Tear down old decor first!
            } else if (desiredDecor != DECOR_NONE) {
                houseDecor.activeDecor = desiredDecor;
                houseDecor.progress = 0.0f;
                houseDecor.animState = 1; // Set up new decor!
            }
            houseDecor.animTimer = 0.0f;
            // Trigger resident stepping out to decorate/tidy if awake & at home!
            if (!isFamilyAwayByCar() && !isNight && house.residents.empty() && !santa.active) {
                ResidentEnt r;
                r.style = STYLE_DAD; r.isChild = false; r.action = RES_ACT_DECOR_TASK;
                r.scale = 1.72f * S;
                r.doorStepX = house.x; r.insideX = house.x + 8.0f * house.scale;
                r.x = r.insideX; r.baseY = house.y; r.y = house.y;
                r.targetX = house.x - 24.0f * house.scale;
                r.state = 0; r.exitDelay = 0.1f; r.facingLeft = true; r.faceDir = -1.0f;
                r.timer = 5.5f;
                house.residents.push_back(r);
            }
        }
    } else if (houseDecor.animState == 1) {
        // Setting up seasonal decor progressively (takes ~4.5 seconds!)
        houseDecor.progress = fminf(1.0f, houseDecor.progress + dt * 0.22f);
        if (houseDecor.progress >= 1.0f) {
            houseDecor.progress = 1.0f;
            houseDecor.animState = 0;
        }
    } else if (houseDecor.animState == 2) {
        // Tidying away seasonal decor progressively (takes ~4.0 seconds!)
        houseDecor.progress = fmaxf(0.0f, houseDecor.progress - dt * 0.25f);
        if (houseDecor.progress <= 0.0f) {
            houseDecor.progress = 0.0f;
            houseDecor.activeDecor = houseDecor.targetDecor;
            if (houseDecor.activeDecor != DECOR_NONE) {
                houseDecor.animState = 1; // Now set up the new season's decor!
            } else {
                houseDecor.animState = 0;
            }
        }
    }

    // 2. POND & AQUATIC LIFE (Ducks, Koi, Turtle, Rain Frogs & Snails!)
    pond.ripplePhase += dt * 1.9f;
    // Ducks swimming calmly across the pond (tuck quietly by bank in severe storm/night)
    for (int i = 0; i < pond.duckCount; ++i) {
        auto& dk = pond.ducks[i];
        dk.bobPhase += dt * 3.2f;
        if (dk.dipProgress > 0.0f) {
            dk.dipProgress += dt * 0.75f;
            if (dk.dipProgress >= 1.0f) { dk.dipProgress = 0.0f; dk.dipTimer = frand(6.0f, 14.0f); }
        } else {
            dk.dipTimer -= dt;
            if (dk.dipTimer <= 0.0f && !isNight && !isSevereWeather()) {
                dk.dipProgress = 0.01f;
            }
            float diff = dk.targetX - dk.x;
            float spd = (isNight ? 4.0f : 9.5f) * S;
            if (fabsf(diff) < 3.0f * S) {
                dk.targetX = pond.cx + frand(-pond.rx * 0.56f, pond.rx * 0.56f);
                dk.dir = (dk.targetX >= dk.x) ? 1 : -1;
            } else {
                dk.dir = (diff >= 0.0f) ? 1 : -1;
                dk.x += dk.dir * spd * dt;
            }
        }
    }

    // Koi fish gliding smoothly beneath translucent pond surface
    for (int k = 0; k < 4; ++k) {
        auto& koi = pond.kois[k];
        koi.swimPhase += dt * 5.8f;
        koi.x += koi.vx * dt;
        koi.y += koi.vy * dt;
        float nx = (koi.x - pond.cx) / fmaxf(4.0f, pond.rx * 0.72f);
        float ny = (koi.y - pond.cy) / fmaxf(3.0f, pond.ry * 0.65f);
        if (nx * nx + ny * ny > 0.92f) {
            float toCx = pond.cx - koi.x, toCy = pond.cy - koi.y;
            float len = fmaxf(1.0f, sqrtf(toCx * toCx + toCy * toCy));
            float spd = frand(8.0f, 14.0f) * S;
            koi.vx = (toCx / len) * spd + frand(-2.0f, 2.0f) * S;
            koi.vy = (toCy / len) * spd * 0.45f;
        }
    }

    // Occasional Pond Turtle (climbs onto rock to bask on sunny warm days or swims slowly!)
    {
        auto& tu = pond.turtle;
        tu.animT += dt;
        tu.timer -= dt;
        if (!tu.visible) {
            if (tu.timer <= 0.0f) {
                bool warmDay = (activeSeason != SEASON_WINTER && !snowy && !isSevereWeather());
                if (warmDay && frand() < 0.35f) {
                    spawnPondTurtle();
                } else {
                    tu.timer = frand(25.0f, 55.0f);
                }
            }
        } else if (tu.state == 1) { // Climbing onto basking stone
            tu.x += (pond.rockX - tu.x) * fminf(1.0f, dt * 1.2f);
            tu.y += ((pond.rockY - 2.0f * S) - tu.y) * fminf(1.0f, dt * 1.2f);
            if (fabsf(tu.x - pond.rockX) < 1.5f * S) {
                tu.state = 2;
                tu.timer = frand(24.0f, 52.0f);
            }
        } else if (tu.state == 2) { // Basking peacefully in the sun
            if (tu.timer <= 0.0f || rainy || isNight) {
                tu.state = 3;
                tu.targetX = pond.cx + pond.rx * 0.2f;
                tu.timer = 10.0f;
            }
        } else if (tu.state == 3) { // Swimming slowly across pond before diving back under
            float dx = tu.targetX - tu.x;
            float dy = pond.cy - tu.y;
            tu.dir = (dx >= 0.0f) ? 1 : -1;
            tu.x += tu.dir * 5.2f * S * dt;
            tu.y += constrain(dy, -3.0f * S, 3.0f * S) * dt;
            if (tu.timer <= 0.0f || fabsf(dx) < 3.0f * S) {
                tu.visible = false;
                tu.state = 0;
                tu.timer = frand(45.0f, 110.0f);
            }
        }
    }

    // Warm-season Rain Frogs & Snails!
    bool warmSeason = (activeSeason == SEASON_SPRING || activeSeason == SEASON_SUMMER ||
                       (activeSeason == SEASON_AUTUMN && snowLevel < 0.05f));
    if (rainy && warmSeason) {
        pond.critterSpawnTimer -= dt;
        if (pond.critterSpawnTimer <= 0.0f) {
            pond.critterSpawnTimer = frand(9.0f, 18.0f);
            spawnRainCritters(false);
        }
    }
    for (int i = 0; i < 5; ++i) {
        auto& c = pond.critters[i];
        if (!c.alive) continue;
        c.life += dt;
        if (c.life >= c.maxLife || (!rainy && c.life > 14.0f)) { c.alive = false; continue; }
        if (c.isSnail) {
            // Slow gentle snail crawl
            c.x += c.vx * dt;
            if (c.x < W * 0.25f || c.x > W * 0.85f) { c.vx = -c.vx; c.dir = -c.dir; }
        } else {
            // Cute hopping frog!
            if (c.hopPhase > 0.0f) {
                c.hopPhase += dt * 2.8f;
                c.x += c.vx * dt;
                c.y = c.baseY - sinf(fminf(1.0f, c.hopPhase) * 3.1415926f) * 8.5f * S;
                if (c.hopPhase >= 1.0f) {
                    c.hopPhase = 0.0f;
                    c.y = c.baseY;
                    c.hopTimer = frand(1.4f, 3.8f);
                    if (frand() < 0.25f && sound) sound->triggerSfx(SFX_FROG_CROAK, 0.45f);
                }
            } else {
                c.hopTimer -= dt;
                if (c.hopTimer <= 0.0f) {
                    if (c.x < W * 0.22f) { c.dir = 1; c.vx = fabsf(c.vx); }
                    if (c.x > W * 0.62f) { c.dir = -1; c.vx = -fabsf(c.vx); }
                    c.hopPhase = 0.01f;
                }
            }
        }
    }

    // 3. REALISTIC MULTI-STAGE POND FISHING STATE MACHINE!
    if (fishing.active) {
        if (fishing.rippleT > 0.0f) fishing.rippleT = fmaxf(0.0f, fishing.rippleT - dt * 1.15f);
        ResidentEnt* angler = nullptr;
        for (auto& r : house.residents) {
            if (r.alive && r.action == RES_ACT_FISHING) { angler = &r; break; }
        }
        if (!angler) {
            fishing.active = false;
        } else if (angler->state == 4) {
            angler->facingLeft = true;
            angler->timer = fmaxf(angler->timer, 3.0f);
            fishing.timer += dt;
            switch (fishing.stage) {
                case 0: // Arrived at pond bank -> put down bucket & start baiting hook!
                    fishing.bucketX = angler->x + 12.0f * S;
                    fishing.bucketY = angler->y + 1.0f * S;
                    fishing.stage = 1; fishing.timer = 0.0f;
                    break;
                case 1: // Attaching bait to hook (2.0s)
                    if (fishing.timer >= 2.0f) {
                        fishing.stage = 2; fishing.timer = 0.0f;
                        if (sound) sound->triggerSfx(SFX_ROPE_SWISH, 0.72f);
                    }
                    break;
                case 2: // Casting rod gracefully out over the pond (0.85s) -> bobber plops in!
                    if (fishing.timer >= 0.85f) {
                        fishing.stage = 3; fishing.timer = 0.0f;
                        fishing.lineInWater = true;
                        fishing.bobberX = pond.cx + frand(-pond.rx * 0.15f, pond.rx * 0.42f);
                        fishing.bobberY = pond.cy + frand(-pond.ry * 0.25f, pond.ry * 0.25f);
                        fishing.bobberSubmerge = 0.0f;
                        fishing.rippleT = 1.0f;
                        fishing.willBite = (frand() < 0.65f); // Realistic random: sometimes catches, sometimes doesn't!
                        if (sound) sound->triggerSfx(SFX_BOBBER_PLOP, 0.85f);
                    }
                    break;
                case 3: // Waiting patiently watching bobber float (4.5 - 7.0s)
                    if (fishing.timer >= 5.2f) {
                        if (fishing.willBite) {
                            fishing.stage = 4; fishing.timer = 0.0f;
                            fishing.rippleT = 1.0f;
                            fishing.caughtColorIdx = (uint8_t)(esp_random() % 4);
                            if (sound) sound->triggerSfx(SFX_BOBBER_PLOP, 0.92f); // Plop! Bobber goes under!
                        } else {
                            fishing.stage = 8; fishing.timer = 0.0f; // No bite this cast!
                            fishing.lineInWater = false;
                        }
                    }
                    break;
                case 4: // Bite! Bobber plunges & bobs vigorously ("ポチャン！ポチャン！") (1.6s)
                    fishing.bobberSubmerge = 0.45f + 0.55f * fabsf(sinf(fishing.timer * 9.5f));
                    if (fishing.timer >= 1.6f) {
                        fishing.stage = 5; fishing.timer = 0.0f;
                        fishing.fishOnHook = true;
                        fishing.fishX = fishing.bobberX;
                        fishing.fishY = fishing.bobberY;
                        fishing.rippleT = 1.0f;
                        if (sound) sound->triggerSfx(SFX_PUDDLE_SPLASH, 0.78f);
                    }
                    break;
                case 5: { // Reeling the wiggling fish up through the air toward the angler! (1.8s)
                    float p = constrain(fishing.timer / 1.8f, 0.0f, 1.0f);
                    fishing.fishWiggle += dt * 22.0f;
                    fishing.fishX = fishing.bobberX + (angler->x - 10.0f * S - fishing.bobberX) * p;
                    fishing.fishY = fishing.bobberY + (angler->y - 22.0f * S - fishing.bobberY) * p - sinf(p * 3.14159f) * 26.0f * S;
                    if (p >= 1.0f) {
                        fishing.lineInWater = false;
                        fishing.stage = 6; fishing.timer = 0.0f;
                        if (sound) sound->triggerSfx(SFX_TAG_POP, 0.85f);
                    }
                    break;
                }
                case 6: // Joyful catch celebration jump! (2.0s)
                    fishing.fishWiggle += dt * 18.0f;
                    angler->y = angler->baseY - fabsf(sinf(fishing.timer * 7.5f)) * 7.5f * S;
                    fishing.fishX = angler->x - 9.0f * S;
                    fishing.fishY = angler->y - 22.0f * S;
                    if (fishing.timer >= 2.0f) {
                        angler->y = angler->baseY;
                        fishing.stage = 7; fishing.timer = 0.0f;
                    }
                    break;
                case 7: { // Gently unhooking fish & dropping into wooden bucket! (2.1s)
                    float p = constrain(fishing.timer / 1.8f, 0.0f, 1.0f);
                    if (p < 0.55f) {
                        fishing.fishX = angler->x - 4.0f * S;
                        fishing.fishY = angler->y - 16.0f * S;
                    } else {
                        float dp = (p - 0.55f) / 0.45f;
                        fishing.fishX = (angler->x - 4.0f * S) + (fishing.bucketX - (angler->x - 4.0f * S)) * dp;
                        fishing.fishY = (angler->y - 16.0f * S) + (fishing.bucketY - 5.0f * S - (angler->y - 16.0f * S)) * dp;
                    }
                    if (fishing.timer >= 2.1f) {
                        fishing.fishOnHook = false;
                        fishing.fishInBucket++;
                        if (sound) sound->triggerSfx(SFX_BOBBER_PLOP, 0.65f);
                        if (fishing.castsLeft > 1 && fishing.fishInBucket < 2) {
                            fishing.castsLeft--;
                            fishing.stage = 1; fishing.timer = 0.0f; // Bait & cast again!
                        } else {
                            fishing.stage = 9; fishing.timer = 0.0f;
                            angler->timer = 0.0f; // Walk proudly home with bucket!
                        }
                    }
                    break;
                }
                case 8: // No bite shrug (1.6s), try again or head home!
                    if (fishing.timer >= 1.6f) {
                        if (fishing.castsLeft > 1) {
                            fishing.castsLeft--;
                            fishing.stage = 1; fishing.timer = 0.0f;
                        } else {
                            fishing.stage = 9; fishing.timer = 0.0f;
                            angler->timer = 0.0f;
                        }
                    }
                    break;
                case 9:
                    angler->timer = 0.0f;
                    break;
            }
        }
    }

    // 4. AUTUMN OTSUKIMI (MOON-VIEWING) AUTO-TRIGGER & TIMER
    if (otsukimi.active) {
        otsukimi.timer -= dt;
        bool anyViewing = false;
        for (const auto& r : house.residents) {
            if (r.alive && r.action == RES_ACT_OTSUKIMI) { anyViewing = true; break; }
        }
        if (anyViewing) {
            otsukimi.dangoCount = fmaxf(1.0f, otsukimi.dangoCount - dt * 0.14f);
        } else if (otsukimi.timer <= 0.0f) {
            otsukimi.active = false;
            otsukimi.debugForce = false;
        }
    } else if (activeSeason == SEASON_AUTUMN && isNight && !rainy && !isFamilyAwayByCar() &&
               house.residents.empty() && !santa.active &&
               currentHourFloat >= 19.0f && currentHourFloat <= 21.5f &&
               fabsf(moonPhase - 0.5f) < 0.08f) {
        if (frand() < 0.0025f * dt) {
            triggerOtsukimi();
            otsukimi.debugForce = false;
        }
    }

    // 5. FAMILY PET DOG (DOGHOUSE GUARD + WILDLIFE REACTION + LEASH WALK + FRISBEE!)
    {
        auto& d = petDog;
        d.tailPhase += dt * (d.state == 4 || d.state == 5 || d.state == 6 ? 15.0f : 6.5f);
        if (d.barkTimer > 0.0f) d.barkTimer -= dt;
        if (d.barkIconTimer > 0.0f) d.barkIconTimer -= dt;
        if (d.heartTimer > 0.0f) d.heartTimer -= dt;
        float prevX = d.x;

        bool dogSleepTime = (currentHourFloat >= 22.0f || currentHourFloat < 5.5f) || rainy || isSevereWeather();
        if (d.state == 5) {
            // Walking happily on leash beside family member!
            ResidentEnt* walker = nullptr;
            for (auto& r : house.residents) {
                if (r.alive && r.action == RES_ACT_DOG_WALK) { walker = &r; break; }
            }
            if (!walker) {
                d.state = 1; d.targetX = d.homeX - 10.0f * S; d.targetY = d.homeY + 2.0f * S;
            } else if (walker->isVisible) {
                float leadOff = (walker->facingLeft ? -22.0f : 22.0f) * S;
                float gx = walker->x + leadOff;
                float gy = walker->y + 3.0f * S;
                d.x += (gx - d.x) * fminf(1.0f, dt * 4.2f);
                d.y += (gy - d.y) * fminf(1.0f, dt * 4.2f);
                d.faceDir += ((walker->facingLeft ? -1.0f : 1.0f) - d.faceDir) * fminf(1.0f, dt * 8.0f);
            }
        } else if (d.state == 6) {
            // Energetic Frisbee Game with Family Member!
            ResidentEnt* player = nullptr;
            for (auto& r : house.residents) {
                if (r.alive && r.action == RES_ACT_FRISBEE) { player = &r; break; }
            }
            if (!player || !d.frisbeeActive) {
                d.frisbeeActive = false; d.dogJumpY = 0.0f; d.state = 1;
            } else if (player->state == 4) {
                player->facingLeft = true;
                player->timer = fmaxf(player->timer, 3.0f);
                d.frisSpin += dt * 18.0f;
                if (d.frisPhase == 0) {
                    // Dog trots into ready stance left of player, then player throws frisbee!
                    float readyX = player->x - 36.0f * S;
                    d.x += (readyX - d.x) * fminf(1.0f, dt * 3.5f);
                    d.y += (player->baseY + 2.0f * S - d.y) * fminf(1.0f, dt * 3.5f);
                    d.faceDir = 1.0f;
                    if (fabsf(d.x - readyX) < 10.0f * S) {
                        d.frisPhase = 1;
                        d.frisX = player->x - 8.0f * S;
                        d.frisY = player->y - 20.0f * S;
                        d.frisGroundY = player->baseY + 2.0f * S;
                        d.frisVx = -frand(125.0f, 165.0f) * S;
                        d.frisVy = -32.0f * S;
                        if (sound) sound->triggerSfx(SFX_FRISBEE_THROW, 0.85f);
                    }
                } else if (d.frisPhase == 1) {
                    // Frisbee glides smoothly across meadow; dog sprints fast after it!
                    d.frisX += d.frisVx * dt;
                    d.frisVy += 34.0f * S * dt;
                    d.frisY += d.frisVy * dt;
                    float dx = d.frisX - d.x;
                    d.faceDir = (dx >= 0.0f) ? 1.0f : -1.0f;
                    d.x += d.faceDir * 142.0f * S * dt;
                    if (fabsf(d.frisX - d.x) < 18.0f * S && d.frisY > d.frisGroundY - 26.0f * S) {
                        d.frisPhase = 2;
                        d.stateTimer = 0.55f;
                        if (sound) sound->triggerSfx(SFX_DOG_BARK, 0.72f);
                    } else if (d.frisY >= d.frisGroundY || d.frisX < W * 0.28f) {
                        d.frisY = d.frisGroundY - 2.0f * S;
                        d.frisPhase = 2;
                        d.stateTimer = 0.45f;
                    }
                } else if (d.frisPhase == 2) {
                    // Dog leaps cleanly to catch frisbee midair & lands!
                    d.stateTimer -= dt;
                    float jp = constrain(d.stateTimer / 0.55f, 0.0f, 1.0f);
                    d.dogJumpY = sinf(jp * 3.1415926f) * 18.0f * S;
                    d.frisX = d.x + d.faceDir * 11.0f * S;
                    d.frisY = d.y - d.dogJumpY - 12.0f * S;
                    if (d.stateTimer <= 0.0f) {
                        d.dogJumpY = 0.0f;
                        d.frisPhase = 3;
                    }
                } else if (d.frisPhase == 3) {
                    // Dog trots proudly back to player with frisbee in mouth!
                    float dropX = player->x - 18.0f * S;
                    float dx = dropX - d.x;
                    d.faceDir = (dx >= 0.0f) ? 1.0f : -1.0f;
                    d.x += d.faceDir * 72.0f * S * dt;
                    d.frisX = d.x + d.faceDir * 11.0f * S;
                    d.frisY = d.y - 12.0f * S;
                    if (fabsf(dx) < 6.0f * S) {
                        d.heartTimer = 1.6f;
                        if (d.frisThrowsLeft > 1) {
                            d.frisThrowsLeft--;
                            d.frisPhase = 0;
                        } else {
                            d.frisbeeActive = false;
                            d.state = 1;
                            player->timer = 0.0f; // Game complete -> walk home!
                        }
                    }
                }
            }
        } else if (dogSleepTime) {
            // Walk smoothly INTO the doghouse doorway, then curl up sleeping cozily inside!
            d.zzzPhase += dt * 1.8f;
            float dx = d.homeX - d.x;
            float dy = (d.homeY - 1.0f * S) - d.y;
            if (fabsf(dx) > 3.0f * S || fabsf(dy) > 3.0f * S) {
                d.posture = 0;
                d.faceDir = (dx >= 0.0f) ? 1.0f : -1.0f;
                d.x += constrain(dx, -32.0f * S * dt, 32.0f * S * dt);
                d.y += constrain(dy, -18.0f * S * dt, 18.0f * S * dt);
                d.state = 2;
            } else {
                d.x = d.homeX;
                d.y = d.homeY;
                d.state = 0;
                d.posture = 3; // Curled up sleeping inside doghouse!
                d.dogJumpY = 0.0f;
            }
        } else {
            // Watchful Guard Dog AI: scan nearby wild animals & react based on hostility/friendship!
            int intruderIdx = -1, friendIdx = -1;
            float bestDist = 175.0f * S;
            for (size_t i = 0; i < animals.size(); ++i) {
                const auto& a = animals[i];
                if (!a.alive || a.actionState == 4) continue;
                float dist = fabsf(a.x - d.homeX);
                if (dist < bestDist) {
                    bool hostile = (a.type == ANIMAL_BEAR || a.type == ANIMAL_FOX ||
                                    a.type == ANIMAL_TANUKI || a.type == ANIMAL_CAT);
                    bool friendly = (a.type == ANIMAL_DOG || a.type == ANIMAL_RABBIT || a.type == ANIMAL_SHEEP);
                    if (hostile) { bestDist = dist; intruderIdx = (int)i; }
                    else if (friendly && intruderIdx < 0) { friendIdx = (int)i; }
                }
            }
            if (intruderIdx >= 0) {
                // Chase off wild intruder from the house yard!
                auto& intr = animals[intruderIdx];
                d.state = 3;
                d.posture = 0;
                float dx = intr.x - d.x;
                d.faceDir = (dx >= 0.0f) ? 1.0f : -1.0f;
                if (fabsf(dx) > 28.0f * S) {
                    d.x += d.faceDir * 82.0f * S * dt;
                    d.y += (intr.y - d.y) * fminf(1.0f, dt * 2.5f);
                }
                if (d.barkTimer <= 0.0f) {
                    d.barkTimer = 1.6f;
                    d.barkIconTimer = 0.9f;
                    if (sound) sound->triggerSfx(SFX_DOG_BARK, 0.85f);
                    // Intruder gets startled ("!") and flees away!
                    intr.actionState = 4;
                    intr.fleeTimer = frand(2.8f, 4.5f);
                    intr.startleIconTimer = 1.3f;
                    intr.direction = (intr.x < d.x) ? -1 : 1;
                }
            } else if (friendIdx >= 0 && d.state != 3) {
                // Friendly greeting & tail wag!
                auto& fr = animals[friendIdx];
                d.state = 4;
                d.posture = 0;
                float dx = (fr.x + 22.0f * S) - d.x;
                d.faceDir = (fr.x >= d.x) ? 1.0f : -1.0f;
                if (fabsf(dx) > 6.0f * S) d.x += (dx > 0 ? 1.0f : -1.0f) * 34.0f * S * dt;
                else if (d.heartTimer <= 0.0f) d.heartTimer = 1.5f;
            } else {
                // Natural daily dog rhythm: sit neatly ("おすわり") guarding, lie down napping,
                // walk into doghouse for a cozy nap, or patrol the yard!
                d.stateTimer -= dt;
                if (d.state == 0) {
                    d.zzzPhase += dt * 1.8f;
                    if (d.stateTimer <= 0.0f) {
                        // Wake up and step out to sit neatly by the doghouse!
                        d.state = 1;
                        d.posture = 1;
                        d.targetX = d.homeX - 16.0f * S;
                        d.targetY = d.homeY + 3.0f * S;
                        d.stateTimer = frand(12.0f, 24.0f);
                    }
                } else if (d.state == 3 || d.state == 4) {
                    d.state = 1;
                    d.posture = 1;
                    d.targetX = d.homeX - frand(12.0f, 22.0f) * S;
                    d.targetY = d.homeY + frand(2.0f, 6.0f) * S;
                    d.stateTimer = frand(10.0f, 18.0f);
                } else if (d.stateTimer <= 0.0f) {
                    float rAct = frand();
                    if (d.state == 1 && rAct < 0.34f) {
                        // Walk inside doghouse for a cozy daytime nap!
                        d.state = 2;
                        d.posture = 3; // Flag to enter doghouse on arrival
                        d.targetX = d.homeX;
                        d.targetY = d.homeY;
                        d.stateTimer = frand(18.0f, 34.0f);
                    } else if (d.state == 1 && rAct < 0.72f) {
                        // Casual yard patrol
                        d.state = 2;
                        d.posture = 0;
                        d.targetX = d.homeX + frand(-56.0f, 18.0f) * S;
                        d.targetY = d.homeY + frand(2.0f, 18.0f) * S;
                        d.stateTimer = frand(6.0f, 12.0f);
                    } else {
                        // Sit upright ("おすわり") or lie down comfortably outside doghouse!
                        d.state = 1;
                        d.posture = (frand() < 0.68f) ? 1 : 2;
                        d.targetX = d.homeX - frand(12.0f, 22.0f) * S;
                        d.targetY = d.homeY + frand(2.0f, 7.0f) * S;
                        d.stateTimer = frand(12.0f, 24.0f);
                    }
                }
                if (d.state != 0) {
                    float dx = d.targetX - d.x, dy = d.targetY - d.y;
                    if (fabsf(dx) > 2.8f * S || fabsf(dy) > 2.5f * S) {
                        d.faceDir = (dx >= 0.0f) ? 1.0f : -1.0f;
                        d.x += constrain(dx, -28.0f * S * dt, 28.0f * S * dt);
                        d.y += constrain(dy, -16.0f * S * dt, 16.0f * S * dt);
                    } else {
                        if (d.state == 2 && d.posture == 3) {
                            // Arrived at doorway -> curl up inside doghouse!
                            d.x = d.homeX;
                            d.y = d.homeY;
                            d.state = 0;
                        } else if (d.state == 1) {
                            // Sitting/lying neatly facing left toward the meadow & visitors!
                            d.faceDir += (-1.0f - d.faceDir) * fminf(1.0f, dt * 6.0f);
                        }
                    }
                }
            }
        }
        float dogSpd = fabsf(d.x - prevX) / fmaxf(0.001f, dt);
        d.walkBlend += ((dogSpd > 3.0f * S ? 1.0f : 0.0f) - d.walkBlend) * fminf(1.0f, dt * 10.0f);
        if (dogSpd > 3.0f * S) d.animTime += dt * (dogSpd / (10.0f * S));
    }

    // 6. FAMILY PET CAT (INDOOR WINDOWSILL <-> OUTDOOR YARD, BELL COLLAR, INTERACTS WITH PET DOG & STRAY CATS!)
    {
        auto& c = petCat;
        c.tailPhase += dt * 4.2f;
        if (c.heartTimer > 0.0f) c.heartTimer -= dt;
        if (c.hissTimer > 0.0f) c.hissTimer -= dt;
        float prevX = c.x;

        if (c.indoors) {
            c.stateTimer -= dt;
            if (c.stateTimer <= 0.0f && !rainy && !isSevereWeather() && !isFamilyAwayByCar() &&
                currentHourFloat >= 6.5f && currentHourFloat <= 20.5f) {
                triggerPetCatToggle(); // Stroll out into the sunny yard!
            }
        } else {
            c.stateTimer -= dt;
            if ((rainy || isSevereWeather() || currentHourFloat >= 21.5f || c.stateTimer <= 0.0f) && c.state != 6) {
                c.state = 6;
                c.targetX = house.x;
                c.targetY = house.y + 2.0f * S;
            }
            // Check wild stray cats -> territorial hiss! Or Pet Dog -> friendly purr/nuzzle!
            if (c.state == 2 || c.state == 3) {
                for (auto& a : animals) {
                    if (a.alive && a.type == ANIMAL_CAT && fabsf(a.x - c.x) < 38.0f * S && a.actionState != 4) {
                        c.hissTimer = 1.4f;
                        a.actionState = 4; a.fleeTimer = 2.6f; a.startleIconTimer = 1.1f;
                        a.direction = (a.x < c.x) ? -1 : 1;
                        if (sound) sound->triggerSfx(SFX_CAT_MEOW, 0.78f);
                        break;
                    }
                }
                if (petDog.state == 1 && fabsf(petDog.x - c.x) < 28.0f * S && c.heartTimer <= 0.0f) {
                    c.heartTimer = 1.8f;
                    petDog.heartTimer = 1.8f;
                }
            }
            if (c.state == 1 || c.state == 2 || c.state == 6) {
                float dx = c.targetX - c.x, dy = c.targetY - c.y;
                if (fabsf(dx) > 2.5f * S) {
                    c.faceDir = (dx >= 0.0f) ? 1.0f : -1.0f;
                    c.x += c.faceDir * 22.0f * S * dt;
                    c.y += constrain(dy, -10.0f * S, 10.0f * S) * dt;
                } else if (c.state == 6) {
                    c.indoors = true;
                    c.state = 0;
                    c.indoorRoom = (frand() < 0.6f) ? 1 : 2;
                    c.stateTimer = frand(35.0f, 80.0f);
                } else {
                    c.state = (frand() < 0.5f) ? 3 : 2;
                    if (c.state == 2) {
                        c.targetX = frand(W * 0.42f, W * 0.80f);
                        c.targetY = house.y + frand(6.0f, 26.0f) * S;
                    }
                }
            }
        }
        float catSpd = fabsf(c.x - prevX) / fmaxf(0.001f, dt);
        c.walkBlend += ((catSpd > 2.0f * S ? 1.0f : 0.0f) - c.walkBlend) * fminf(1.0f, dt * 10.0f);
        if (catSpd > 2.0f * S) c.animTime += dt * (catSpd / (8.5f * S));
    }

    // 7. REALISTIC MULTI-HOUR CAR EVENTS (VISITOR CHAT & FAMILY ROAD TRIP!)
    {
        auto& ce = carEvent;
        ce.engineAudioLevel = 0.0f;
        ce.subTimer += dt;

        if (ce.mode == 0) {
            ce.familyCarParked = true;
            ce.visitorInside = false;
            ce.eventCooldown -= dt;
            if (ce.eventCooldown <= 0.0f && !isNight && !isSevereWeather() && !santa.active &&
                house.residents.empty() && currentHourFloat >= 9.0f && currentHourFloat <= 16.5f) {
                ce.eventCooldown = frand(3600.0f, 7200.0f); // Rare realistic cadence (once every few hours!)
                if (frand() < 0.55f) triggerVisitorCar();
                else                 triggerFamilyCarTrip();
            }
        } else if (ce.mode == 1) {
            // Visitor driving smoothly in -> parking -> knocking -> walking into house!
            if (ce.subPhase == 0) {
                float dist = ce.parkX - ce.carX;
                ce.carSpeed = constrain(dist * 1.1f, 24.0f * S, 96.0f * S);
                ce.carX += ce.carSpeed * dt;
                ce.engineAudioLevel = constrain(ce.carSpeed / (90.0f * S), 0.15f, 0.75f);
                if (ce.carX >= ce.parkX) {
                    ce.carX = ce.parkX; ce.carSpeed = 0.0f;
                    ce.subPhase = 1; ce.subTimer = 0.0f;
                    if (sound) sound->triggerSfx(SFX_CAR_DOOR, 0.80f);
                }
            } else if (ce.subPhase == 1) {
                // Visitors step out of car & walk to front door!
                for (int v = 0; v < ce.visitorCount; ++v) {
                    if (!ce.visitorVisible[v]) {
                        ce.visitorVisible[v] = true;
                        ce.visitorX[v] = ce.carX + (v == 0 ? 12.0f : -8.0f) * S;
                        ce.visitorFacingLeft[v] = false;
                    }
                    float goalX = house.x - (v * 10.0f) * S;
                    if (ce.visitorX[v] < goalX) {
                        ce.visitorX[v] += 26.0f * S * dt;
                        ce.visitorWalk[v] += dt * 7.5f;
                    }
                }
                if (ce.visitorX[0] >= house.x - 3.0f * S) {
                    ce.subPhase = 2; ce.subTimer = 0.0f;
                    if (sound) sound->triggerSfx(SFX_DOOR_KNOCK, 0.85f);
                }
            } else if (ce.subPhase == 2) {
                // Door opens & visitors step inside to chat warmly with family!
                house.doorOpen = fminf(1.0f, house.doorOpen + dt * 2.6f);
                if (ce.subTimer >= 1.2f) {
                    ce.visitorVisible[0] = ce.visitorVisible[1] = false;
                    ce.visitorInside = true;
                    house.isLightsOn = true;
                    house.silhouetteTimer = fmaxf(house.silhouetteTimer, 60.0f);
                    ce.mode = 2; ce.subPhase = 0; ce.subTimer = 0.0f;
                }
            }
        } else if (ce.mode == 2) {
            // Visitors enjoying long cozy conversation inside the house (1.5 - 3.0 real hours!)
            ce.visitorInside = true;
            house.isLightsOn = true;
            house.silhouetteTimer = fmaxf(house.silhouetteTimer, 10.0f);
            ce.stayHoursTimer -= dt;
            if (ce.stayHoursTimer <= 0.0f || currentHourFloat >= 21.3f) {
                ce.mode = 3; ce.subPhase = 0; ce.subTimer = 0.0f;
            }
        } else if (ce.mode == 3) {
            // Visitors step out of house -> walk back to car -> drive smoothly away!
            if (ce.subPhase == 0) {
                house.doorOpen = fminf(1.0f, house.doorOpen + dt * 2.6f);
                if (ce.subTimer >= 0.6f) {
                    ce.visitorInside = false;
                    for (int v = 0; v < ce.visitorCount; ++v) {
                        ce.visitorVisible[v] = true;
                        ce.visitorX[v] = house.x - v * 12.0f * S;
                        ce.visitorFacingLeft[v] = true;
                    }
                    ce.subPhase = 1; ce.subTimer = 0.0f;
                }
            } else if (ce.subPhase == 1) {
                bool allIn = true;
                for (int v = 0; v < ce.visitorCount; ++v) {
                    if (!ce.visitorVisible[v]) continue;
                    float goalX = ce.carX + (v == 0 ? 10.0f : -6.0f) * S;
                    if (ce.visitorX[v] > goalX) {
                        ce.visitorX[v] -= 26.0f * S * dt;
                        ce.visitorWalk[v] += dt * 7.5f;
                        allIn = false;
                    } else {
                        ce.visitorVisible[v] = false;
                        if (sound) sound->triggerSfx(SFX_CAR_DOOR, 0.78f);
                    }
                }
                if (allIn) { ce.subPhase = 2; ce.subTimer = 0.0f; ce.carDir = -1; }
            } else if (ce.subPhase == 2) {
                ce.carSpeed = fminf(98.0f * S, ce.carSpeed + 42.0f * S * dt);
                ce.carX -= ce.carSpeed * dt;
                ce.engineAudioLevel = constrain(ce.carSpeed / (90.0f * S), 0.15f, 0.75f);
                if (ce.carX < -110.0f * S) {
                    ce.mode = 0; ce.subPhase = 0; ce.carX = W * 0.545f; ce.carSpeed = 0.0f;
                }
            }
        } else if (ce.mode == 4) {
            // 3-Person Family walking out to family car & driving away for a multi-hour road trip!
            if (ce.subPhase == 0) {
                house.doorOpen = fminf(1.0f, house.doorOpen + dt * 2.6f);
                if (ce.subTimer >= 0.6f) {
                    ce.visitorCount = 2; // Reuse walker visuals for family boarding!
                    for (int v = 0; v < 2; ++v) {
                        ce.visitorVisible[v] = true;
                        ce.visitorX[v] = house.x - v * 14.0f * S;
                        ce.visitorFacingLeft[v] = true;
                    }
                    ce.subPhase = 1; ce.subTimer = 0.0f;
                }
            } else if (ce.subPhase == 1) {
                bool allBoarded = true;
                for (int v = 0; v < 2; ++v) {
                    if (!ce.visitorVisible[v]) continue;
                    if (ce.visitorX[v] > ce.carX + 6.0f * S) {
                        ce.visitorX[v] -= 28.0f * S * dt;
                        ce.visitorWalk[v] += dt * 7.5f;
                        allBoarded = false;
                    } else {
                        ce.visitorVisible[v] = false;
                        if (sound) sound->triggerSfx(SFX_CAR_DOOR, 0.80f);
                    }
                }
                if (allBoarded) {
                    ce.familyCarParked = false;
                    ce.subPhase = 2; ce.subTimer = 0.0f; ce.carDir = -1;
                }
            } else if (ce.subPhase == 2) {
                ce.carSpeed = fminf(102.0f * S, ce.carSpeed + 40.0f * S * dt);
                ce.carX -= ce.carSpeed * dt;
                ce.engineAudioLevel = constrain(ce.carSpeed / (90.0f * S), 0.15f, 0.78f);
                if (ce.carX < -110.0f * S) {
                    ce.mode = 5; ce.subPhase = 0; ce.subTimer = 0.0f;
                    house.isLightsOn = false;
                    for (int m = 0; m < 3; ++m) house.indoor[m].curRoom = 0;
                }
            }
        } else if (ce.mode == 5) {
            // Family away on road trip (2.0 - 4.5 real hours!): house dark & quiet, car gone!
            house.isLightsOn = false;
            ce.familyCarParked = false;
            ce.stayHoursTimer -= dt;
            if (ce.stayHoursTimer <= 0.0f) {
                ce.mode = 6; ce.subPhase = 0; ce.subTimer = 0.0f;
                ce.carDir = 1; ce.carX = -105.0f * S; ce.carSpeed = 75.0f * S;
            }
        } else if (ce.mode == 6) {
            // Family driving smoothly back home, parking, stepping out & walking into the house!
            if (ce.subPhase == 0) {
                float parkGoal = W * 0.545f;
                float dist = parkGoal - ce.carX;
                ce.carSpeed = constrain(dist * 1.15f, 22.0f * S, 96.0f * S);
                ce.carX += ce.carSpeed * dt;
                ce.engineAudioLevel = constrain(ce.carSpeed / (90.0f * S), 0.15f, 0.75f);
                if (ce.carX >= parkGoal) {
                    ce.carX = parkGoal; ce.carSpeed = 0.0f; ce.familyCarParked = true;
                    ce.subPhase = 1; ce.subTimer = 0.0f;
                    if (sound) sound->triggerSfx(SFX_CAR_DOOR, 0.80f);
                    for (int v = 0; v < 2; ++v) {
                        ce.visitorVisible[v] = true;
                        ce.visitorX[v] = ce.carX + (v == 0 ? 12.0f : -6.0f) * S;
                        ce.visitorFacingLeft[v] = false;
                    }
                }
            } else if (ce.subPhase == 1) {
                bool allHome = true;
                for (int v = 0; v < 2; ++v) {
                    if (!ce.visitorVisible[v]) continue;
                    if (ce.visitorX[v] < house.x - 2.0f * S) {
                        ce.visitorX[v] += 28.0f * S * dt;
                        ce.visitorWalk[v] += dt * 7.5f;
                        allHome = false;
                    } else {
                        ce.visitorVisible[v] = false;
                    }
                }
                if (allHome) {
                    house.isLightsOn = true;
                    for (int m = 0; m < 3; ++m) house.indoor[m].travelTimer = frand(2.0f, 3.6f);
                    ce.mode = 0; ce.subPhase = 0; ce.subTimer = 0.0f;
                }
            }
        }
    }

    // =========================================================================
    // 8. HELICOPTERS (Smooth low-altitude flight + spinning rotors + beacon!)
    // =========================================================================
    for (auto& h : helicopters) {
        h.x += h.speed * (float)h.direction * dt;
        h.rotorPhase += dt * 36.0f;
        h.blinkPhase += dt * 5.2f;
        // Subtle organic altitude bobbing in air currents
        h.y += sinf(h.blinkPhase * 0.35f) * 3.8f * S * dt;
        if ((h.direction == 1 && h.x > W + 110.0f * S) || (h.direction == -1 && h.x < -110.0f * S)) {
            h.alive = false;
        }
    }
    helicopters.erase(std::remove_if(helicopters.begin(), helicopters.end(),
                      [](const HelicopterEnt& e) { return !e.alive; }), helicopters.end());
}

// =========================================================================
// DRAWING: WIDE SCENIC RIVER & POND + REALISTIC SUN/MOON/SKY/BIRD/PLANE REFLECTIONS!
// =========================================================================
void NatureScene::drawPondAndStream(uint16_t* fb, bool isNight) {
    float cx = pond.cx, cy = pond.cy, rx = pond.rx, ry = pond.ry;
    uint16_t skyRef = skyLut[min(H - 1, (int)(H * 0.36f))];
    uint16_t skyHor = skyLut[min(H - 1, (int)(H * 0.60f))];
    uint16_t bankGrass = lerp565(rgb565(46, 86, 36), rgb565(10, 22, 16), nightBlend * 0.78f);
    uint16_t deepWater = lerp565(lerp565(rgb565(24, 82, 144), skyRef, 0.22f), rgb565(10, 28, 60), nightBlend * 0.74f);
    uint16_t midWater  = lerp565(lerp565(rgb565(54, 148, 222), skyHor, 0.32f), rgb565(20, 54, 108), nightBlend * 0.72f);
    uint16_t sheenCol  = lerp565(rgb565(184, 232, 255), rgb565(88, 136, 194), nightBlend * 0.68f);

    // Compute exact Sun / Moon visibility & sky position for physically accurate water reflections!
    float cloudOccl = fmaxf(cloudyBlend * 1.15f, fmaxf(rainSkyBlend * 1.45f, fmaxf(snowSkyBlend * 1.35f, stormSkyBlend * 1.6f)));
    float celVis = (weather == WEATHER_PARTLY_CLOUDY) ? 0.0f : constrain(1.0f - fmaxf(cloudOccl, fogBlend * 0.90f), 0.0f, 1.0f);
    float sunX = 0, sunY = 0, moonX = 0, moonY = 0;
    bool sunUp = false, moonUp = false;
    getCelestialPosition(currentHourFloat, 0.7f, 0.0f, sunX, sunY, sunUp);
    getCelestialPosition(currentHourFloat, 0.7f, 12.0f, moonX, moonY, moonUp);
    float eclipseDark = 0.0f;
    if (eclipse.active && !eclipse.isLunar) {
        float dTot = fabsf(eclipse.progress - 0.50f);
        eclipseDark = constrain(1.0f - dTot / 0.16f, 0.0f, 1.0f);
    }
    float sunRefStr  = (sunUp && celVis > 0.12f) ? (celVis * (1.0f - eclipseDark * 0.92f)) : 0.0f;
    float moonIllum  = (eclipse.active && eclipse.isLunar) ? 1.0f : (0.5f * (1.0f - cosf(moonPhase * 6.2831853f)));
    float moonRefStr = (moonUp && celVis > 0.12f && moonIllum > 0.05f) ? (celVis * moonIllum) : 0.0f;
    float waveSpeed  = 1.2f + currentWindSpeed * 2.2f;

    // 1. Broad, meandering countryside River sweeping down from the left valley into the wide basin!
    for (int seg = 0; seg < 16; ++seg) {
        float t = (float)seg / 15.0f;
        float bx = -12.0f * S + t * (cx - rx * 0.28f + 12.0f * S);
        float by = (H * 0.692f) + t * (cy - H * 0.692f) + sinf(t * 4.2f) * 8.5f * S;
        float bw = (22.0f + t * 54.0f) * S;
        float bh = (7.5f + t * 14.5f) * S;
        uint16_t segCol = lerp565(deepWater, midWater, 0.35f + 0.55f * t);
        fillEllipseRot(fb, W, H, bx, by, bw, bh, 0.14f, segCol, 0.84f);
        // Rippling river current glints!
        float rip = fastSin(pond.ripplePhase * waveSpeed * 1.4f + seg * 1.35f);
        if (rip > 0.20f) {
            float gLen = bw * (0.28f + 0.25f * rip);
            uint16_t gCol = (sunRefStr > 0.25f) ? rgb565(255, 246, 206) : sheenCol;
            drawLineBlend(fb, W, H, bx - gLen * 0.5f, by - bh * 0.15f, bx + gLen * 0.5f, by - bh * 0.15f,
                          gCol, (0.28f + 0.30f * rip), fmaxf(1.0f, 1.3f * S));
        }
    }

    // 2. Wide grounded River-Pond Basin with animated wave shading & Sun/Moon specular glitter!
    int x0 = max(0, (int)floorf(cx - rx * 1.15f));
    int x1 = min(W - 1, (int)ceilf(cx + rx * 1.15f));
    int y0 = max(0, (int)floorf(cy - ry * 1.18f));
    int y1 = min(H - 1, (int)ceilf(cy + ry * 1.18f));
    float invRx = 1.0f / fmaxf(4.0f, rx), invRy = 1.0f / fmaxf(3.0f, ry);

    // Precompute celestial reflection anchor X inside pond & reflection tint!
    float refSrcX = (sunRefStr > moonRefStr) ? sunX : moonX;
    // Project distant sky X softly into the pond's perspective glitter column
    float pondRefX = cx + constrain((refSrcX - cx) * 0.42f, -rx * 0.72f, rx * 0.72f);
    float celRefStr = fmaxf(sunRefStr, moonRefStr);
    bool isBloodMoonRef = (moonRefStr >= sunRefStr && eclipse.active && eclipse.isLunar &&
                           eclipse.progress > 0.25f && eclipse.progress < 0.75f);
    uint16_t celRefCol = (sunRefStr >= moonRefStr)
                             ? lerp565(rgb565(255, 244, 186), rgb565(255, 168, 92), constrain((fabsf(currentHourFloat - 12.0f) - 4.0f) * 0.45f, 0.0f, 1.0f))
                             : (isBloodMoonRef ? rgb565(216, 78, 48) : rgb565(232, 242, 255));
    float wp = pond.ripplePhase * waveSpeed;

    for (int py = y0; py <= y1; ++py) {
        float ny = ((py + 0.5f) - cy) * invRy;
        float ny2 = ny * ny;
        if (ny2 > 1.38f) continue;
        uint16_t* row = fb + py * W;
        float bankGrad = constrain((ny + 0.9f) * 0.55f, 0.0f, 1.0f);
        uint16_t rowWater = lerp565(deepWater, midWater, bankGrad);
        // Animated horizontal wave-ripple phase per scanline!
        float rowWave = fastSin((float)py * 0.42f - wp * 1.7f) * 0.5f + 0.5f;
        float rowGlintWave = fastSin((float)py * 0.68f + wp * 2.4f);

        for (int px = x0; px <= x1; ++px) {
            float nx = ((px + 0.5f) - cx) * invRx;
            float warp = 0.10f * fastSin(nx * 3.4f + 0.7f) + 0.05f * fastSin(nx * 6.2f - ny * 2.2f);
            float d2 = nx * nx + ny2 + warp;
            if (d2 >= 1.24f) continue;
            if (d2 >= 0.96f) {
                float f = (1.24f - d2) * (1.0f / 0.28f);
                uint8_t da = (uint8_t)(f * f * 12.0f);
                if (da > 0) row[px] = blend565_32(row[px], bankGrass, da);
            } else {
                float edge = constrain((0.96f - d2) * 4.2f, 0.0f, 1.0f);
                uint16_t wc = rowWater;
                // Dynamic rippling surface wave light modulation!
                float waveCrest = fastSin(nx * 14.0f + ny * 9.0f - wp * 2.1f) * rowWave;
                if (waveCrest > 0.35f) {
                    wc = lerp565(wc, sheenCol, (waveCrest - 0.35f) * 0.55f);
                }
                // Shimmering broken-ripple Sun / Moon glitter column across the water!
                if (celRefStr > 0.08f) {
                    float dxRef = ((float)px - pondRefX) / (rx * (0.14f + 0.12f * (1.0f + ny * 0.5f)));
                    float colMask = 1.0f - dxRef * dxRef;
                    if (colMask > 0.0f) {
                        float sparkle = 0.5f + 0.5f * fastSin(nx * 24.0f + rowGlintWave * 3.5f - wp * 3.2f);
                        float glint = colMask * colMask * sparkle * sparkle * celRefStr * (0.65f + 0.35f * rowWave);
                        if (glint > 0.06f) {
                            wc = lerp565(wc, celRefCol, constrain(glint * 0.95f, 0.0f, 0.92f));
                        }
                    }
                }
                uint8_t a32 = (uint8_t)constrain((int)((0.50f + 0.44f * edge) * 32.0f), 4, 30);
                row[px] = blend565_32(row[px], wc, a32);
            }
        }
    }

    // 2b. Crisp sparkling wave-crest highlights & reflected celestial disc ripple bars!
    if (celRefStr > 0.12f) {
        for (int b = 0; b < 7; ++b) {
            float bt = ((float)b + 0.5f) / 7.0f;
            float ryPos = cy - ry * 0.65f + bt * ry * 1.30f;
            float wob = fastSin(wp * 2.6f + b * 1.9f) * (5.0f + 4.0f * currentWindSpeed) * S;
            float halfW = (14.0f - fabsf(bt - 0.45f) * 14.0f + fastSin(wp * 3.4f + b * 2.7f) * 4.0f) * S;
            float glintA = celRefStr * (0.32f + 0.45f * fmaxf(0.0f, fastSin(wp * 3.1f + b * 2.3f)));
            if (glintA > 0.08f && halfW > 2.0f) {
                drawLineBlend(fb, W, H, pondRefX + wob - halfW, ryPos, pondRefX + wob + halfW, ryPos,
                              celRefCol, constrain(glintA, 0.0f, 0.82f), fmaxf(1.0f, 1.5f * S));
            }
        }
    }

    // 2c. REALISTIC MIRRORED WATER REFLECTIONS OF OVERHEAD BIRDS, AIRPLANES & HELICOPTERS!
    auto inWater = [&](float wx, float wy) -> bool {
        float nx = (wx - cx) * invRx, ny = (wy - cy) * invRy;
        return (nx * nx + ny * ny) < 0.88f;
    };
    uint16_t refDark = lerp565(deepWater, rgb565(18, 28, 42), 0.55f);
    uint16_t refLite = lerp565(midWater, rgb565(220, 232, 245), 0.42f);
    for (const auto& b : birds) {
        if (!b.visible || b.x < cx - rx * 0.92f || b.x > cx + rx * 0.92f) continue;
        float altFrac = constrain((H * 0.68f - b.y) / fmaxf(1.0f, H * 0.65f), 0.0f, 1.0f);
        float rxp = b.x + fastSin(wp * 3.2f + b.x * 0.1f) * 2.8f * S;
        float ryp = cy - ry * 0.55f + altFrac * ry * 1.15f;
        if (!inWater(rxp, ryp)) continue;
        float rSpan = (5.5f + b.scale * 3.5f) * S;
        float flap = sinf(b.wingPhase) * 2.2f * S;
        uint16_t bc = (b.species == BIRD_SWAN) ? refLite : refDark;
        drawLineBlend(fb, W, H, rxp - rSpan, ryp + flap, rxp, ryp, bc, 0.30f, fmaxf(1.0f, 1.4f * S));
        drawLineBlend(fb, W, H, rxp, ryp, rxp + rSpan, ryp + flap, bc, 0.30f, fmaxf(1.0f, 1.4f * S));
    }
    for (const auto& a : airplanes) {
        if (!a.alive || a.x < cx - rx * 0.95f || a.x > cx + rx * 0.95f) continue;
        float altFrac = constrain((H * 0.65f - a.y) / fmaxf(1.0f, H * 0.62f), 0.0f, 1.0f);
        float rxp = a.x + fastSin(wp * 2.8f) * 3.2f * S;
        float ryp = cy - ry * 0.50f + altFrac * ry * 1.05f;
        if (!inWater(rxp, ryp)) continue;
        drawLineBlend(fb, W, H, rxp - 12.0f * S, ryp, rxp + 12.0f * S, ryp, refLite, 0.34f, fmaxf(1.5f, 2.2f * S));
        drawLineBlend(fb, W, H, rxp - 2.0f * S, ryp - 4.5f * S, rxp + 2.0f * S, ryp + 4.5f * S, refLite, 0.28f, fmaxf(1.2f, 1.8f * S));
    }
    for (const auto& h : helicopters) {
        if (!h.alive || h.x < cx - rx * 0.95f || h.x > cx + rx * 0.95f) continue;
        float altFrac = constrain((H * 0.65f - h.y) / fmaxf(1.0f, H * 0.62f), 0.0f, 1.0f);
        float rxp = h.x + fastSin(wp * 3.4f) * 3.0f * S;
        float ryp = cy - ry * 0.50f + altFrac * ry * 1.05f;
        if (!inWater(rxp, ryp)) continue;
        fillEllipseRot(fb, W, H, rxp, ryp, 11.0f * S, 4.2f * S, 0.0f, refDark, 0.30f);
        drawLineBlend(fb, W, H, rxp - 18.0f * S, ryp + 4.5f * S, rxp + 18.0f * S, ryp + 4.5f * S, refLite, 0.24f, fmaxf(1.0f, 1.4f * S));
    }

    // 3. Smooth basking stone & bank pebbles + pond reeds!
    uint16_t stoneCol = lerp565(rgb565(128, 134, 140), rgb565(46, 52, 62), nightBlend * 0.72f);
    uint16_t stoneHi  = lerp565(rgb565(172, 178, 184), rgb565(68, 76, 88), nightBlend * 0.72f);
    fillEllipseRot(fb, W, H, pond.rockX, pond.rockY, 10.5f * S, 4.4f * S, 0.0f, stoneCol, 0.95f);
    fillEllipseRot(fb, W, H, pond.rockX - 1.5f * S, pond.rockY - 1.0f * S, 6.2f * S, 2.2f * S, 0.0f, stoneHi, 0.70f);
    // Cute small shore stones
    fillEllipseRot(fb, W, H, cx + rx * 0.78f, cy - ry * 0.45f, 5.2f * S, 2.4f * S, 0.0f, stoneCol, 0.90f);
    fillEllipseRot(fb, W, H, cx - rx * 0.72f, cy + ry * 0.55f, 4.4f * S, 2.0f * S, 0.0f, stoneCol, 0.88f);

    // 4. Underwater Koi Fish gliding beneath the surface!
    static const uint16_t KOI_MAIN[4] = { rgb565(242, 74, 38), rgb565(248, 198, 42), rgb565(248, 246, 240), rgb565(232, 118, 32) };
    static const uint16_t KOI_SPOT[4] = { rgb565(252, 248, 244), rgb565(255, 232, 128), rgb565(224, 52, 36), rgb565(34, 34, 42) };
    for (int k = 0; k < 4; ++k) {
        const auto& koi = pond.kois[k];
        float dir = (koi.vx >= 0.0f) ? 1.0f : -1.0f;
        float ks = koi.scale;
        float wag = sinf(koi.swimPhase) * 1.8f * ks;
        uint16_t mc = lerp565(KOI_MAIN[koi.colorIdx & 3], deepWater, isNight ? 0.62f : 0.25f);
        uint16_t sc = lerp565(KOI_SPOT[koi.colorIdx & 3], deepWater, isNight ? 0.62f : 0.25f);
        fillEllipseRot(fb, W, H, koi.x, koi.y, 4.8f * ks, 1.7f * ks, 0.0f, mc, 0.78f);
        fillCircleBlend(fb, W, H, koi.x + dir * 1.4f * ks, koi.y, 1.3f * ks, sc, 0.74f);
        drawLineBlend(fb, W, H, koi.x - dir * 4.2f * ks, koi.y, koi.x - dir * 7.6f * ks, koi.y + wag, mc, 0.70f, fmaxf(1.0f, 1.3f * ks));
    }

    // 5. Pond Turtle (basking on rock or swimming!)
    if (pond.turtle.visible) {
        const auto& tu = pond.turtle;
        float ts = S;
        uint16_t shellC = lerp565(rgb565(64, 96, 54), rgb565(24, 38, 26), nightBlend * 0.72f);
        uint16_t skinC  = lerp565(rgb565(94, 128, 72), rgb565(34, 48, 32), nightBlend * 0.72f);
        fillEllipseRot(fb, W, H, tu.x, tu.y - 1.5f * ts, 5.2f * ts, 3.0f * ts, 0.0f, shellC, 0.96f);
        fillCircleBlend(fb, W, H, tu.x + tu.dir * 5.6f * ts, tu.y - 1.8f * ts, 1.7f * ts, skinC, 0.96f);
        if (tu.state == 3) {
            drawLineBlend(fb, W, H, tu.x - 6.0f * ts, tu.y + 1.0f * ts, tu.x + 6.0f * ts, tu.y + 1.0f * ts, sheenCol, 0.45f, 1.0f);
        }
    }

    // 6. Swimming Ducks (カモ) with gentle V-ripples & head-foraging dips!
    for (int i = 0; i < pond.duckCount; ++i) {
        const auto& dk = pond.ducks[i];
        float ds = S * (dk.isDuckling ? 0.65f : 1.0f);
        float bob = sinf(dk.bobPhase) * 0.7f * ds;
        float dy = dk.y + bob;
        uint16_t bodyC = lerp565(rgb565(132, 108, 86), rgb565(46, 40, 38), nightBlend * 0.72f);
        uint16_t headC = (i == 0) ? lerp565(rgb565(28, 104, 68), rgb565(12, 42, 32), nightBlend * 0.72f) : bodyC;
        uint16_t beakC = lerp565(rgb565(242, 178, 38), rgb565(112, 82, 24), nightBlend * 0.72f);
        // Subtle water wake ripple
        drawLineBlend(fb, W, H, dk.x - dk.dir * 12.0f * ds, dy + 1.5f * ds, dk.x + dk.dir * 6.0f * ds, dy + 1.5f * ds, sheenCol, 0.48f, 1.0f);
        if (dk.dipProgress > 0.15f && dk.dipProgress < 0.85f) {
            // Cute duck tail sticking up while dipping head underwater!
            fillEllipseRot(fb, W, H, dk.x, dy - 2.0f * ds, 4.4f * ds, 3.6f * ds, dk.dir * 0.6f, bodyC, 0.96f);
        } else {
            fillEllipseRot(fb, W, H, dk.x, dy - 1.8f * ds, 6.2f * ds, 3.0f * ds, 0.0f, bodyC, 0.96f);
            fillCircleBlend(fb, W, H, dk.x + dk.dir * 5.0f * ds, dy - 5.2f * ds, 2.4f * ds, headC, 0.98f);
            drawLineBlend(fb, W, H, dk.x + dk.dir * 6.8f * ds, dy - 5.0f * ds, dk.x + dk.dir * 9.6f * ds, dy - 4.4f * ds, beakC, 0.98f, fmaxf(1.2f, 1.6f * ds));
        }
    }

    // 7. Gentle pond bank grass/reeds along front edge so pond is grounded naturally!
    uint16_t reedC = lerp565(rgb565(56, 114, 48), rgb565(14, 34, 20), nightBlend * 0.76f);
    for (int t = 0; t < 7; ++t) {
        float ang = 0.25f + t * 0.44f;
        float tx = cx + cosf(ang) * rx * 0.95f;
        float ty = cy + sinf(ang) * ry * 0.92f + 1.0f * S;
        float sway = fastSin(windOffset * 1.4f + t) * 1.4f * S;
        drawLineBlend(fb, W, H, tx, ty, tx + sway, ty - (5.5f + (t & 1) * 3.0f) * S, reedC, 0.85f, fmaxf(1.1f, 1.4f * S));
    }

    // 8. Warm-Season Rain Frogs (カエル) & Snails (カタツムリ)!
    for (int i = 0; i < 5; ++i) {
        const auto& cr = pond.critters[i];
        if (!cr.alive) continue;
        float cs = S;
        if (cr.isSnail) {
            uint16_t bodyC  = lerp565(rgb565(198, 178, 138), rgb565(82, 74, 58), nightBlend * 0.72f);
            uint16_t shellC = lerp565(rgb565(156, 102, 58), rgb565(64, 42, 26), nightBlend * 0.72f);
            drawLineBlend(fb, W, H, cr.x - cr.dir * 3.2f * cs, cr.y, cr.x + cr.dir * 3.6f * cs, cr.y, bodyC, 0.95f, fmaxf(1.2f, 1.8f * cs));
            fillCircleBlend(fb, W, H, cr.x - cr.dir * 0.6f * cs, cr.y - 2.4f * cs, 2.6f * cs, shellC, 0.98f);
            drawLineBlend(fb, W, H, cr.x + cr.dir * 3.2f * cs, cr.y - 0.5f * cs, cr.x + cr.dir * 4.4f * cs, cr.y - 2.6f * cs, bodyC, 0.9f, 1.0f);
        } else {
            uint16_t frogC = lerp565(rgb565(76, 178, 64), rgb565(26, 68, 28), nightBlend * 0.72f);
            uint16_t belC  = lerp565(rgb565(216, 236, 168), rgb565(84, 96, 68), nightBlend * 0.72f);
            fillEllipseRot(fb, W, H, cr.x, cr.y - 2.0f * cs, 3.6f * cs, 2.3f * cs, -0.2f * cr.dir, frogC, 0.98f);
            fillCircleBlend(fb, W, H, cr.x + cr.dir * 2.2f * cs, cr.y - 3.6f * cs, 1.1f * cs, belC, 0.95f);
            fillCircleBlend(fb, W, H, cr.x + cr.dir * 2.4f * cs, cr.y - 3.7f * cs, fmaxf(0.55f, 0.6f * cs), rgb565(20, 20, 20), 0.95f);
        }
    }
}

// =========================================================================
// DRAWING: SEASONAL MEADOW FLORA (SPRING DANDELIONS & JUNE HYDRANGEAS!)
// =========================================================================
void NatureScene::drawSeasonalMeadowFlora(uint16_t* fb, bool isNight) {
    (void)isNight;
    if (snowLevel > 0.30f) return;

    // 1. SPRING DANDELIONS (たんぽぽ + occasional white fluff puffballs!)
    if (activeSeason == SEASON_SPRING) {
        static const float DX[10] = { 0.30f, 0.36f, 0.41f, 0.47f, 0.53f, 0.58f, 0.64f, 0.76f, 0.87f, 0.94f };
        static const float DY[10] = { 0.84f, 0.77f, 0.86f, 0.76f, 0.83f, 0.78f, 0.85f, 0.75f, 0.78f, 0.82f };
        uint16_t stemC = lerp565(rgb565(64, 134, 48), rgb565(18, 42, 20), nightBlend * 0.75f);
        uint16_t yelC  = lerp565(rgb565(255, 214, 36), rgb565(118, 98, 28), nightBlend * 0.72f);
        uint16_t flufC = lerp565(rgb565(246, 248, 252), rgb565(124, 134, 152), nightBlend * 0.70f);
        float sway = -tanhf(currentWindSpeed * 0.35f) * 2.8f * S + fastSin(windOffset * 1.2f) * 0.8f * S;
        for (int i = 0; i < 10; ++i) {
            float fx = W * DX[i], fy = H * DY[i];
            float sh = (5.5f + (i % 3) * 1.6f) * S;
            drawLineBlend(fb, W, H, fx, fy, fx + sway, fy - sh, stemC, 0.90f, fmaxf(1.0f, 1.15f * S));
            bool isFluff = (i % 4 == 2);
            fillCircleBlend(fb, W, H, fx + sway, fy - sh, (isFluff ? 2.6f : 2.3f) * S, isFluff ? flufC : yelC, isFluff ? 0.82f : 0.96f);
        }
    }

    // 2. JUNE / EARLY-SUMMER HYDRANGEA BUSHES (紫陽花 — blue, lavender & soft pink clusters near house & pond!)
    bool isHydrangeaSeason = (curMonth == 6) || (curMonth == 7 && curDay <= 12) || (activeSeason == SEASON_SUMMER && isRainyWeather());
    if (isHydrangeaSeason) {
        static const float HX[3] = { 0.255f, 0.640f, 0.795f };
        static const float HY[3] = { 0.768f, 0.702f, 0.708f };
        static const uint16_t H_COLS[3] = { rgb565(92, 154, 242), rgb565(166, 128, 236), rgb565(232, 136, 186) };
        uint16_t leafC = lerp565(rgb565(34, 96, 44), rgb565(12, 34, 20), nightBlend * 0.76f);
        for (int b = 0; b < 3; ++b) {
            float bx = W * HX[b], by = H * HY[b];
            fillEllipseRot(fb, W, H, bx, by, 13.5f * S, 7.5f * S, 0.0f, leafC, 0.96f);
            uint16_t bloomC = lerp565(H_COLS[b], rgb565(42, 48, 76), nightBlend * 0.68f);
            uint16_t bloomHi = lerp565(bloomC, rgb565(242, 246, 255), 0.35f);
            static const float OX[4] = { -6.5f, -1.0f, 5.5f, 1.5f };
            static const float OY[4] = { -3.0f, -6.2f, -3.2f, -1.2f };
            for (int k = 0; k < 4; ++k) {
                fillCircleBlend(fb, W, H, bx + OX[k] * S, by + OY[k] * S, 3.6f * S, bloomC, 0.94f);
                fillCircleBlend(fb, W, H, bx + (OX[k] - 0.8f) * S, by + (OY[k] - 0.8f) * S, 1.5f * S, bloomHi, 0.75f);
            }
        }
    }
}

// =========================================================================
// DRAWING: SEASONAL HOUSE DECORATIONS (FURIN, HALLOWEEN, XMAS LIGHTS+TREE, KADOMATSU!)
// =========================================================================
void NatureScene::drawHouseDecorations(uint16_t* fb, bool isNight) {
    if (houseDecor.activeDecor == DECOR_NONE || houseDecor.progress <= 0.02f) return;
    float p = houseDecor.progress;
    float x = house.x, y = house.y, s = house.scale;

    if (houseDecor.activeDecor == DECOR_SUMMER_FURIN) {
        // 🎐 Summer Wind Chime (風鈴) hung cleanly under the 2F balcony!
        float fx = x - 24.0f * s;
        float fy = y - 47.0f * s;
        float sway = -tanhf(currentWindSpeed * 0.45f) * 3.8f * s + fastSin(windOffset * 2.4f) * (1.2f + currentWindSpeed * 1.4f) * s;
        uint16_t glassC = lerp565(rgb565(142, 224, 255), rgb565(64, 118, 164), nightBlend * 0.6f);
        uint16_t stripC = lerp565(rgb565(242, 74, 86), rgb565(120, 38, 48), nightBlend * 0.6f);
        drawLineBlend(fb, W, H, fx, fy, fx + sway * 0.3f, fy + 4.0f * s * p, rgb565(230, 230, 230), p, 1.0f);
        fillUpperSemiCircle(fb, W, H, fx + sway * 0.35f, fy + 6.5f * s * p, 2.6f * s * p, glassC, 0.90f * p);
        // Fluttering paper Tanzaku strip!
        drawLineBlend(fb, W, H, fx + sway * 0.4f, fy + 6.8f * s * p, fx + sway * 1.2f, fy + 15.5f * s * p, stripC, 0.95f * p, fmaxf(1.6f, 2.2f * s));
    } else if (houseDecor.activeDecor == DECOR_HALLOWEEN) {
        // 🎃 Glowing Jack-o'-lantern Pumpkins beside the front door!
        float pxL = x - 18.0f * s, pxR = x + 18.0f * s, py = y - 2.5f * s;
        uint16_t pmpC = lerp565(rgb565(242, 124, 24), rgb565(132, 62, 16), nightBlend * 0.55f);
        uint16_t glowC = rgb565(255, 224, 72);
        for (int k = 0; k < 2; ++k) {
            float px = (k == 0) ? pxL : pxR;
            float r = (k == 0 ? 4.4f : 3.6f) * s * p;
            if (isNight || nightBlend > 0.35f) {
                fillGlowAdd(fb, W, H, px, py, r * 2.8f, 255, 148, 32, 0.38f * p);
            }
            fillEllipseRot(fb, W, H, px, py, r * 1.15f, r * 0.88f, 0.0f, pmpC, 0.98f);
            drawLineBlend(fb, W, H, px, py - r * 0.8f, px + 0.8f * s, py - r * 1.25f, rgb565(56, 108, 42), 0.95f, fmaxf(1.0f, 1.3f * s));
            if (p > 0.5f) {
                fillCircleBlend(fb, W, H, px - r * 0.35f, py - r * 0.15f, fmaxf(0.7f, 0.8f * s), (isNight || nightBlend > 0.35f) ? glowC : rgb565(42, 24, 14), 0.95f);
                fillCircleBlend(fb, W, H, px + r * 0.35f, py - r * 0.15f, fmaxf(0.7f, 0.8f * s), (isNight || nightBlend > 0.35f) ? glowC : rgb565(42, 24, 14), 0.95f);
            }
        }
    } else if (houseDecor.activeDecor == DECOR_CHRISTMAS) {
        // 🎄 1. Sparkling 2F Balcony Fairy-Light Illumination (twinkles warmly at dusk & night!)
        float railY = y - 61.5f * s;
        float xStart = x - 44.0f * s, xEnd = x + 44.0f * s;
        float spanEnd = xStart + (xEnd - xStart) * p;
        // Draping dark wire cord
        drawLineBlend(fb, W, H, xStart, railY + 1.0f * s, spanEnd, railY + 1.0f * s, rgb565(36, 44, 52), 0.72f, 1.0f);
        static const uint16_t LED_C[4] = { rgb565(255, 224, 96), rgb565(255, 96, 112), rgb565(112, 224, 255), rgb565(128, 246, 148) };
        static const uint8_t  LED_R[4] = { 255, 255, 110, 128 };
        static const uint8_t  LED_G[4] = { 215,  90, 215, 245 };
        static const uint8_t  LED_B[4] = {  85, 105, 255, 145 };
        bool lightsLit = (isNight || nightBlend > 0.25f || cloudyBlend > 0.6f);
        int nBulbs = (int)(12.0f * p);
        for (int i = 0; i <= nBulbs; ++i) {
            float t = (float)i / 12.0f;
            float bx = xStart + t * (xEnd - xStart);
            float sag = fabsf(sinf(t * 3.14159f * 4.0f)) * 4.2f * s;
            float by = railY + 1.5f * s + sag;
            float tw = 0.55f + 0.45f * fastSin(houseDecor.twinklePhase + i * 1.45f);
            if (lightsLit) {
                fillGlowAdd(fb, W, H, bx, by, 6.2f * s, LED_R[i & 3], LED_G[i & 3], LED_B[i & 3], tw * (0.35f + 0.45f * nightBlend));
            }
            fillCircleBlend(fb, W, H, bx, by, fmaxf(1.0f, 1.45f * s), lightsLit ? LED_C[i & 3] : rgb565(168, 174, 182), 0.95f);
        }

        // 🎄 2. Decorated Outdoor Christmas Tree right beside the front porch!
        float tx = x - 23.0f * s, ty = y;
        float th = 22.0f * s * p;
        uint16_t pineC = lerp565(rgb565(28, 108, 52), rgb565(12, 42, 26), nightBlend * 0.65f);
        fillRectBlend(fb, W, H, (int)(tx - 1.5f * s), (int)(ty - 3.5f * s), max(2, (int)(3.0f * s)), max(2, (int)(3.5f * s)), rgb565(98, 64, 42), 255);
        for (int tier = 0; tier < 3; ++tier) {
            float baseY = ty - (3.0f + tier * 5.2f) * s * p;
            float halfW = (7.8f - tier * 1.9f) * s * p;
            float topY  = baseY - 8.5f * s * p;
            float px[3] = { tx - halfW, tx, tx + halfW };
            float py[3] = { baseY, topY, baseY };
            fillPolygonBlend(fb, W, H, px, py, 3, pineC, 0.98f);
        }
        // Golden Star + twinkling ornaments on the porch tree!
        if (p > 0.65f) {
            if (lightsLit) fillGlowAdd(fb, W, H, tx, ty - th, 8.0f * s, 255, 224, 72, 0.55f);
            fillCircleBlend(fb, W, H, tx, ty - th, fmaxf(1.3f, 2.0f * s), rgb565(255, 226, 76), 1.0f);
            fillCircleBlend(fb, W, H, tx - 3.2f * s, ty - 7.5f * s, fmaxf(1.0f, 1.25f * s), rgb565(242, 62, 72), 0.98f);
            fillCircleBlend(fb, W, H, tx + 2.8f * s, ty - 11.5f * s, fmaxf(1.0f, 1.25f * s), rgb565(96, 206, 255), 0.98f);
            fillCircleBlend(fb, W, H, tx - 1.0f * s, ty - 15.0f * s, fmaxf(1.0f, 1.25f * s), rgb565(255, 224, 92), 0.98f);
        }
    } else if (houseDecor.activeDecor == DECOR_NEWYEAR_KADOMATSU) {
        // 🎍 Traditional Twin New Year Kadomatsu (門松) flanking the front entrance door!
        uint16_t potC  = lerp565(rgb565(188, 156, 98), rgb565(78, 66, 44), nightBlend * 0.68f);
        uint16_t bamC  = lerp565(rgb565(84, 154, 68), rgb565(32, 62, 30), nightBlend * 0.68f);
        uint16_t pineC = lerp565(rgb565(34, 92, 46), rgb565(14, 38, 22), nightBlend * 0.68f);
        for (int k = 0; k < 2; ++k) {
            float kx = (k == 0) ? (x - 16.5f * s) : (x + 16.5f * s);
            float ky = y;
            // Three tiered diagonal-cut green bamboo stalks
            fillRectBlend(fb, W, H, (int)(kx - 1.1f * s), (int)(ky - 13.5f * s * p), max(2, (int)(2.2f * s)), max(2, (int)(10.0f * s * p)), bamC, 255);
            fillRectBlend(fb, W, H, (int)(kx - 3.2f * s), (int)(ky - 10.5f * s * p), max(2, (int)(2.0f * s)), max(2, (int)(7.5f * s * p)), bamC, 255);
            fillRectBlend(fb, W, H, (int)(kx + 1.2f * s), (int)(ky - 11.2f * s * p), max(2, (int)(2.0f * s)), max(2, (int)(8.0f * s * p)), bamC, 255);
            // Pine sprigs + straw base pot + red-white Mizuhiki ribbon!
            fillEllipseRot(fb, W, H, kx, ky - 5.2f * s * p, 4.6f * s * p, 2.5f * s * p, 0.0f, pineC, 0.96f);
            fillRectBlend(fb, W, H, (int)(kx - 3.6f * s), (int)(ky - 5.2f * s * p), max(4, (int)(7.2f * s)), max(2, (int)(5.2f * s * p)), potC, 255);
            drawLineBlend(fb, W, H, kx - 3.6f * s, ky - 2.6f * s * p, kx + 3.6f * s, ky - 2.6f * s * p, rgb565(224, 52, 56), 0.95f * p, fmaxf(1.0f, 1.3f * s));
        }
    }
}

// =========================================================================
// DRAWING: FISHING ROD, BOBBER, BUCKET & AUTUMN OTSUKIMI DANGO STAND!
// =========================================================================
// 1. POND FISHING PROPS (Wooden Bucket, Fishing Rod, Line, Red-White Bobber & Wiggling Caught Fish!)
void NatureScene::drawFishingPropsOnly(uint16_t* fb) {
    if (fishing.active) {
        ResidentEnt* angler = nullptr;
        for (auto& r : house.residents) {
            if (r.alive && r.action == RES_ACT_FISHING) { angler = &r; break; }
        }
        // Wooden / blue fishing bucket on the pond bank (carried home when stage==9!)
        float bkx = (fishing.stage == 9 && angler) ? (angler->x + 6.0f * S) : fishing.bucketX;
        float bky = (fishing.stage == 9 && angler) ? (angler->y - 6.0f * S) : fishing.bucketY;
        uint16_t bktC = lerp565(rgb565(64, 144, 212), rgb565(26, 56, 92), nightBlend * 0.7f);
        fillRectBlend(fb, W, H, (int)(bkx - 4.2f * S), (int)(bky - 7.0f * S), max(4, (int)(8.4f * S)), max(4, (int)(7.0f * S)), bktC, 245);
        fillEllipseRot(fb, W, H, bkx, bky - 7.0f * S, 4.4f * S, 1.4f * S, 0.0f, rgb565(132, 202, 248), 0.90f);
        // Cute fish tail peeking out of bucket once a fish is caught!
        if (fishing.fishInBucket > 0) {
            drawLineBlend(fb, W, H, bkx, bky - 7.5f * S, bkx + 3.2f * S, bky - 11.2f * S, rgb565(242, 108, 48), 0.96f, fmaxf(1.4f, 2.2f * S));
        }

        if (angler && angler->isVisible) {
            float handX = angler->x - 5.5f * angler->scale;
            float handY = angler->y - 16.0f * angler->scale;
            float rodBend = (fishing.stage == 4 || fishing.stage == 5) ? (6.5f * S + sinf(fishing.timer * 14.0f) * 2.2f * S) : 0.0f;
            float castAng = (fishing.stage == 2) ? (1.1f - constrain(fishing.timer / 0.85f, 0.0f, 1.0f) * 1.4f) : -0.35f;
            float tipX = handX - cosf(castAng) * 32.0f * S;
            float tipY = handY - 14.0f * S + sinf(castAng) * 16.0f * S + rodBend;
            uint16_t rodC = lerp565(rgb565(168, 128, 76), rgb565(72, 56, 38), nightBlend * 0.65f);
            drawLineBlend(fb, W, H, handX, handY, tipX, tipY, rodC, 0.98f, fmaxf(1.2f, 1.7f * S));

            // Baiting hook close-up indicator
            if (fishing.stage == 1) {
                drawLineBlend(fb, W, H, tipX, tipY, handX - 8.0f * S, handY - 2.0f * S, rgb565(230, 236, 244), 0.72f, 1.0f);
                fillCircleBlend(fb, W, H, handX - 8.0f * S, handY - 2.0f * S, fmaxf(1.1f, 1.5f * S), rgb565(248, 146, 152), 0.95f);
            }
            // Fishing line + Red-White Bobber ("浮き") in pond water + splash ripples!
            if (fishing.lineInWater) {
                float by = fishing.bobberY + sinf(windOffset * 3.5f) * 0.8f * S + fishing.bobberSubmerge * 4.5f * S;
                drawLineBlend(fb, W, H, tipX, tipY, fishing.bobberX, by, rgb565(224, 236, 248), 0.68f, 1.0f);
                if (fishing.bobberSubmerge < 0.85f) {
                    fillCircleBlend(fb, W, H, fishing.bobberX, by - 1.5f * S, fmaxf(1.3f, 2.0f * S), rgb565(242, 52, 52), 0.98f);
                    fillCircleBlend(fb, W, H, fishing.bobberX, by + 0.5f * S, fmaxf(1.2f, 1.8f * S), rgb565(250, 250, 250), 0.98f);
                }
                if (fishing.rippleT > 0.02f) {
                    float rp = 1.0f - fishing.rippleT;
                    float rrx = (3.5f + rp * 14.0f) * S, rry = (1.2f + rp * 4.2f) * S;
                    uint8_t a32 = (uint8_t)(fishing.rippleT * 26.0f);
                    for (int k = 0; k < 20; ++k) {
                        float a = k * (6.283185f / 20.0f);
                        putPixelBlend(fb, W, H, (int)(fishing.bobberX + fastSin(a + 1.5708f) * rrx), (int)(fishing.bobberY + fastSin(a) * rry), rgb565(232, 248, 255), a32);
                    }
                }
                if (fishing.stage == 4) {
                    // Excited "!" above angler when bobber plunges!
                    float ex = angler->x, ey = angler->y - 38.0f * S;
                    drawLineBlend(fb, W, H, ex, ey - 4.0f * S, ex, ey, rgb565(255, 224, 72), 0.98f, fmaxf(1.4f, 1.8f * S));
                    fillCircleBlend(fb, W, H, ex, ey + 2.5f * S, fmaxf(1.0f, 1.2f * S), rgb565(255, 224, 72), 0.98f);
                }
            }
            // Wiggling caught fish on hook / being dropped into bucket!
            if (fishing.fishOnHook) {
                float wig = sinf(fishing.fishWiggle) * 0.35f;
                uint16_t fc = (fishing.caughtColorIdx == 0) ? rgb565(242, 92, 46) : rgb565(132, 198, 232);
                fillEllipseRot(fb, W, H, fishing.fishX, fishing.fishY, 4.8f * S, 2.2f * S, wig, fc, 0.98f);
                drawLineBlend(fb, W, H, fishing.fishX + 4.2f * S, fishing.fishY, fishing.fishX + 7.2f * S, fishing.fishY + wig * 4.0f * S, fc, 0.95f, fmaxf(1.2f, 1.8f * S));
            }
        }
    }
}

void NatureScene::drawOtsukimiMatOnly(uint16_t* fb) {
    if (!otsukimi.active) return;
    float mx = otsukimi.matX, my = otsukimi.matY;
    uint16_t matC = lerp565(rgb565(168, 54, 54), rgb565(76, 26, 32), nightBlend * 0.55f);
    // Cozy red festival viewing mat lying flat on the meadow beneath the sitting family
    fillEllipseRot(fb, W, H, mx, my + 2.0f * S, 30.0f * S, 7.2f * S, 0.0f, matC, 0.88f);
}

void NatureScene::drawOtsukimiStandOnly(uint16_t* fb) {
    // 2. AUTUMN OTSUKIMI (お月見) WOODEN TRAY + PYRAMID OF WHITE DANGO + SUSUKI VASE!
    if (otsukimi.active) {
        float mx = otsukimi.matX, my = otsukimi.matY;
        uint16_t woodC = lerp565(rgb565(216, 178, 122), rgb565(118, 96, 68), nightBlend * 0.55f);
        uint16_t dangoC = rgb565(252, 248, 240);
        // Wooden Sanbo tray
        fillRectBlend(fb, W, H, (int)(mx - 6.0f * S), (int)(my - 4.0f * S), max(6, (int)(12.0f * S)), max(2, (int)(3.5f * S)), woodC, 250);
        // Stacked pyramid of white Otsukimi Dango dumplings!
        int dn = (int)ceilf(otsukimi.dangoCount);
        static const float DOX[6] = { -3.2f, 0.0f, 3.2f, -1.6f, 1.6f, 0.0f };
        static const float DOY[6] = { -5.4f, -5.4f, -5.4f, -7.8f, -7.8f, -10.2f };
        for (int k = 0; k < min(6, dn); ++k) {
            fillCircleBlend(fb, W, H, mx + DOX[k] * S, my + DOY[k] * S, fmaxf(1.2f, 1.75f * S), dangoC, 0.98f);
        }
        // Vase with graceful golden Susuki stems beside the tray!
        float vx = mx + 11.0f * S;
        fillRectBlend(fb, W, H, (int)(vx - 2.0f * S), (int)(my - 6.0f * S), max(3, (int)(4.0f * S)), max(4, (int)(6.0f * S)), rgb565(78, 92, 118), 245);
        for (int sp = -1; sp <= 1; ++sp) {
            drawLineBlend(fb, W, H, vx, my - 6.0f * S, vx + sp * 4.5f * S, my - 18.0f * S, rgb565(212, 198, 148), 0.92f, 1.1f);
            fillEllipseRot(fb, W, H, vx + sp * 5.2f * S, my - 19.5f * S, 1.8f * S, 4.5f * S, sp * 0.25f, rgb565(246, 238, 212), 0.88f);
        }
    }
}

void NatureScene::drawFishingAndOtsukimiProps(uint16_t* fb, bool isNight) {
    (void)isNight;
    drawOtsukimiMatOnly(fb);
    drawOtsukimiStandOnly(fb);
    drawFishingPropsOnly(fb);
}

// =========================================================================
// DRAWING: DOGHOUSE, FAMILY PET DOG (RED COLLAR + FRISBEE/LEASH) & PET CAT (BELL COLLAR!)
// =========================================================================
void NatureScene::drawDoghouseOnly(uint16_t* fb) {
    // 1. Real-world proportioned Wooden Doghouse (~28x30px at 720p, fits our Shiba Inu comfortably inside!)
    float hx = petDog.homeX, hy = petDog.homeY, hs = 1.38f * S;
    uint16_t wallC = lerp565(rgb565(206, 158, 102), rgb565(78, 60, 44), nightBlend * 0.72f);
    uint16_t shadeW= lerp565(rgb565(174, 128, 78), rgb565(62, 46, 34), nightBlend * 0.72f);
    uint16_t roofC = lerp565(rgb565(178, 62, 52), rgb565(68, 26, 28), nightBlend * 0.72f);
    uint16_t darkC = rgb565(20, 16, 14);
    int dw = max(14, (int)(20.5f * hs)), dh = max(10, (int)(14.8f * hs));
    fillEllipseRot(fb, W, H, hx, hy + 1.2f * hs, 13.5f * hs, 3.2f * hs, 0.0f, rgb565(12, 22, 14), 0.36f);
    fillRectBlend(fb, W, H, (int)(hx - dw * 0.5f), (int)(hy - dh), dw, dh, wallC, 255);
    // Subtle wood plank shadow on side
    fillRectBlend(fb, W, H, (int)(hx + dw * 0.25f), (int)(hy - dh), max(2, dw / 4), dh, shadeW, 180);
    // Generous arched entrance doorway
    fillRectBlend(fb, W, H, (int)(hx - 4.8f * hs), (int)(hy - 9.2f * hs), max(6, (int)(9.6f * hs)), max(6, (int)(9.2f * hs)), darkC, 248);
    fillUpperSemiCircle(fb, W, H, hx, hy - 9.2f * hs, 4.8f * hs, darkC, 0.97f);
    // Pitched red roof with overhanging eaves
    float rpx[3] = { hx - 13.4f * hs, hx, hx + 13.4f * hs };
    float rpy[3] = { hy - dh + 1.0f * hs, hy - dh - 9.4f * hs, hy - dh + 1.0f * hs };
    fillPolygonBlend(fb, W, H, rpx, rpy, 3, roofC, 1.0f);
    if (snowLevel > 0.25f) {
        drawLineBlend(fb, W, H, rpx[0], rpy[0], rpx[1], rpy[1], rgb565(244, 248, 255), constrain(snowLevel, 0.0f, 0.95f), 2.4f * hs);
        drawLineBlend(fb, W, H, rpx[1], rpy[1], rpx[2], rpy[2], rgb565(244, 248, 255), constrain(snowLevel, 0.0f, 0.95f), 2.4f * hs);
    }
    if (petDog.state == 0) {
        // Curled up sleeping peacefully INSIDE the doghouse doorway (breathing body + tucked paws + sleepy Zzz!)
        float ds = 1.25f * S;
        float breath = sinf(petDog.zzzPhase * 1.4f) * 0.45f * ds;
        uint16_t furC   = lerp565(rgb565(224, 158, 72), rgb565(94, 68, 38), nightBlend * 0.70f);
        uint16_t creamC = lerp565(rgb565(248, 234, 206), rgb565(112, 104, 94), nightBlend * 0.70f);
        uint16_t colrC  = lerp565(rgb565(232, 42, 48), rgb565(112, 24, 28), nightBlend * 0.65f);
        // Curled sleeping body nestled on doghouse floor
        fillEllipseRot(fb, W, H, hx + 0.6f * ds, hy - 2.8f * ds, 5.2f * ds, 3.0f * ds + breath * 0.5f, 0.0f, furC, 0.98f);
        // Resting head on paws facing slightly out the entrance
        fillCircleBlend(fb, W, H, hx - 2.0f * ds, hy - 3.6f * ds, 2.7f * ds, furC, 0.98f);
        fillCircleBlend(fb, W, H, hx - 3.2f * ds, hy - 3.0f * ds, 1.3f * ds, creamC, 0.95f);
        fillCircleBlend(fb, W, H, hx - 4.0f * ds, hy - 3.2f * ds, fmaxf(0.75f, 0.85f * ds), rgb565(24, 20, 20), 0.98f);
        // Closed sleepy eye line & tiny red collar peek
        drawLineBlend(fb, W, H, hx - 2.6f * ds, hy - 4.0f * ds, hx - 1.3f * ds, hy - 4.0f * ds, rgb565(28, 22, 20), 0.95f, 1.0f);
        drawLineBlend(fb, W, H, hx - 0.3f * ds, hy - 5.2f * ds, hx + 0.6f * ds, hy - 2.2f * ds, colrC, 0.95f, fmaxf(1.2f, 1.5f * ds));
        // Gentle rising sleeping "z" breath indicator above roof!
        float zc = fmodf(petDog.zzzPhase * 0.45f, 1.0f);
        float za = sinf(zc * 3.1415926f) * 0.82f;
        float zx = hx + 5.5f * hs + sinf(zc * 5.0f) * 2.5f * S;
        float zy = hy - dh - 7.5f * hs - zc * 14.0f * S;
        uint16_t zCol = rgb565(216, 232, 255);
        float zs = (2.2f + zc * 1.4f) * S;
        drawLineBlend(fb, W, H, zx - zs, zy - zs, zx + zs, zy - zs, zCol, za, 1.1f);
        drawLineBlend(fb, W, H, zx + zs, zy - zs, zx - zs, zy + zs, zCol, za, 1.1f);
        drawLineBlend(fb, W, H, zx - zs, zy + zs, zx + zs, zy + zs, zCol, za, 1.1f);
    }
}

void NatureScene::drawPetDogOnly(uint16_t* fb) {
    // 2. Family Pet Dog (Real-world sized Golden Shiba Inu with BRIGHT RED COLLAR + Sit / Lie / Walk postures!)
    const auto& d = petDog;
    if (d.state == 0) return;
    float ds = 1.32f * S;
    float dir = (d.faceDir >= 0.0f) ? 1.0f : -1.0f;
    uint16_t furC   = lerp565(rgb565(224, 158, 72), rgb565(94, 68, 38), nightBlend * 0.70f);
    uint16_t creamC = lerp565(rgb565(248, 234, 206), rgb565(112, 104, 94), nightBlend * 0.70f);
    uint16_t colrC  = lerp565(rgb565(232, 42, 48), rgb565(112, 24, 28), nightBlend * 0.65f);

    float by = d.y - d.dogJumpY;
    bool isSitting = (d.state == 1 && d.posture == 1 && d.walkBlend < 0.2f);
    bool isLying   = (d.state == 1 && d.posture == 2 && d.walkBlend < 0.2f);
    float wag = sinf(d.tailPhase) * 2.4f * ds;

    // Ground shadow
    fillEllipseRot(fb, W, H, d.x, d.y + 1.0f * ds, (isSitting ? 7.2f : 9.2f) * ds, 2.2f * ds, 0.0f, rgb565(12, 22, 14), 0.34f);

    float headX = d.x + dir * 8.2f * ds;
    float headY = by - 13.0f * ds;

    if (isSitting) {
        // Authentic upright "おすわり" sitting posture!
        drawLineBlend(fb, W, H, d.x - dir * 5.2f * ds, by - 2.4f * ds, d.x - dir * 9.2f * ds + wag * 0.7f, by - 6.8f * ds, furC, 1.0f, fmaxf(1.8f, 2.4f * ds));
        fillEllipseRot(fb, W, H, d.x - dir * 2.2f * ds, by - 3.6f * ds, 4.4f * ds, 3.6f * ds, 0.0f, furC, 1.0f);
        fillEllipseRot(fb, W, H, d.x + dir * 0.6f * ds, by - 7.4f * ds, 4.4f * ds, 6.2f * ds, -dir * 0.36f, furC, 1.0f);
        fillEllipseRot(fb, W, H, d.x + dir * 2.8f * ds, by - 7.8f * ds, 2.4f * ds, 4.2f * ds, -dir * 0.25f, creamC, 0.92f);
        drawLineBlend(fb, W, H, d.x + dir * 3.0f * ds, by - 7.2f * ds, d.x + dir * 3.8f * ds, by, furC, 1.0f, fmaxf(1.6f, 2.2f * ds));
        drawLineBlend(fb, W, H, d.x + dir * 1.4f * ds, by - 6.6f * ds, d.x + dir * 2.2f * ds, by, furC, 1.0f, fmaxf(1.5f, 2.0f * ds));
        drawLineBlend(fb, W, H, d.x + dir * 1.2f * ds, by - 11.4f * ds, d.x + dir * 5.2f * ds, by - 10.0f * ds, colrC, 1.0f, fmaxf(1.7f, 2.3f * ds));
        headX = d.x + dir * 4.0f * ds;
        headY = by - 14.2f * ds;
    } else if (isLying) {
        // Relaxed lying-down / sphinx nap posture on the sunny lawn!
        drawLineBlend(fb, W, H, d.x - dir * 7.5f * ds, by - 3.6f * ds, d.x - dir * 10.8f * ds + wag * 0.5f, by - 7.2f * ds, furC, 1.0f, fmaxf(1.7f, 2.3f * ds));
        fillEllipseRot(fb, W, H, d.x, by - 4.0f * ds, 9.0f * ds, 4.0f * ds, 0.0f, furC, 1.0f);
        fillEllipseRot(fb, W, H, d.x + dir * 1.2f * ds, by - 2.6f * ds, 5.2f * ds, 1.8f * ds, 0.0f, creamC, 0.90f);
        drawLineBlend(fb, W, H, d.x + dir * 5.2f * ds, by - 2.2f * ds, d.x + dir * 11.2f * ds, by - 0.6f * ds, furC, 1.0f, fmaxf(1.6f, 2.1f * ds));
        drawLineBlend(fb, W, H, d.x + dir * 4.6f * ds, by - 6.8f * ds, d.x + dir * 7.4f * ds, by - 3.8f * ds, colrC, 1.0f, fmaxf(1.7f, 2.2f * ds));
        headX = d.x + dir * 8.2f * ds;
        headY = by - 7.6f * ds;
    } else {
        // Normal standing / walking / running Shiba Inu!
        float stride = sinf(d.animTime * 4.5f) * 3.2f * ds * d.walkBlend;
        drawLineBlend(fb, W, H, d.x - dir * 7.0f * ds, by - 8.5f * ds, d.x - dir * 10.5f * ds + wag, by - 14.5f * ds, furC, 1.0f, fmaxf(1.7f, 2.4f * ds));
        drawLineBlend(fb, W, H, d.x - 4.8f * ds, by - 5.5f * ds, d.x - 4.8f * ds - stride, by, furC, 1.0f, fmaxf(1.6f, 2.2f * ds));
        drawLineBlend(fb, W, H, d.x + 4.8f * ds, by - 5.5f * ds, d.x + 4.8f * ds + stride, by, furC, 1.0f, fmaxf(1.6f, 2.2f * ds));
        fillEllipseRot(fb, W, H, d.x, by - 8.5f * ds, 8.5f * ds, 4.6f * ds, 0.0f, furC, 1.0f);
        fillEllipseRot(fb, W, H, d.x + dir * 1.2f * ds, by - 6.8f * ds, 5.2f * ds, 2.4f * ds, 0.0f, creamC, 0.92f);
        drawLineBlend(fb, W, H, d.x + dir * 4.8f * ds, by - 12.2f * ds, d.x + dir * 7.8f * ds, by - 8.6f * ds, colrC, 1.0f, fmaxf(1.7f, 2.2f * ds));
    }

    // Head + pointed Shiba ears + cute muzzle, nose & eye
    fillCircleBlend(fb, W, H, headX, headY, 4.4f * ds, furC, 1.0f);
    fillCircleBlend(fb, W, H, headX + dir * 2.3f * ds, headY + 0.8f * ds, 2.2f * ds, creamC, 0.95f);
    fillCircleBlend(fb, W, H, headX + dir * 4.0f * ds, headY + 0.4f * ds, fmaxf(0.85f, 1.0f * ds), rgb565(24, 20, 20), 1.0f);
    fillCircleBlend(fb, W, H, headX + dir * 1.3f * ds, headY - 0.8f * ds, fmaxf(0.80f, 0.9f * ds), rgb565(24, 20, 20), 1.0f);
    float ex[3] = { headX - dir * 2.2f * ds, headX - dir * 1.0f * ds, headX + dir * 1.2f * ds };
    float ey[3] = { headY - 3.0f * ds, headY - 7.5f * ds, headY - 3.2f * ds };
    fillPolygonBlend(fb, W, H, ex, ey, 3, furC, 1.0f);

    // Leash line connecting walker's hand to dog's red collar during dog walks!
    if (d.state == 5) {
        for (const auto& r : house.residents) {
            if (r.alive && r.isVisible && r.action == RES_ACT_DOG_WALK) {
                drawLineBlend(fb, W, H, r.x + (r.facingLeft ? -4.0f : 4.0f) * S, r.y - 14.0f * S,
                              headX - dir * 1.8f * ds, headY + 2.5f * ds, rgb565(232, 62, 68), 0.92f, fmaxf(1.1f, 1.4f * S));
                break;
            }
        }
    }
    // Bark wave indicator when guarding yard against wild intruders!
    if (d.barkIconTimer > 0.0f) {
        float bx = headX + dir * 6.8f * ds, byi = headY - 2.0f * ds;
        drawLineBlend(fb, W, H, bx, byi - 2.5f * ds, bx + dir * 4.0f * ds, byi - 4.5f * ds, rgb565(255, 224, 92), 0.92f, 1.3f);
        drawLineBlend(fb, W, H, bx, byi + 1.0f * ds, bx + dir * 4.5f * ds, byi + 1.0f * ds, rgb565(255, 224, 92), 0.92f, 1.3f);
    }
    if (d.heartTimer > 0.0f) {
        fillHeartBlend(fb, W, H, headX, headY - 10.0f * ds, 0.65f * S, 0.65f * S, rgb565(255, 102, 148), fminf(1.0f, d.heartTimer));
    }
}

void NatureScene::drawFrisbeeOnly(uint16_t* fb) {
    const auto& d = petDog;
    if (d.frisbeeActive && d.frisPhase >= 1) {
        fillEllipseRot(fb, W, H, d.frisX, d.frisY, 5.2f * S, 1.8f * S, sinf(d.frisSpin) * 0.25f, rgb565(255, 76, 98), 0.98f);
        fillEllipseRot(fb, W, H, d.frisX, d.frisY - 0.5f * S, 2.8f * S, 0.9f * S, 0.0f, rgb565(255, 232, 112), 0.92f);
    }
}

void NatureScene::drawPetCatOnly(uint16_t* fb) {
    // 3. Family Pet Cat (Real-world sized Cream-Orange Tabby wearing BLUE COLLAR + GOLDEN BELL!)
    if (!petCat.indoors) {
        const auto& c = petCat;
        float cs = 1.02f * S;
        float dir = (c.faceDir >= 0.0f) ? 1.0f : -1.0f;
        uint16_t furC  = lerp565(rgb565(246, 194, 118), rgb565(102, 82, 54), nightBlend * 0.70f);
        uint16_t strpC = lerp565(rgb565(204, 128, 56), rgb565(82, 52, 28), nightBlend * 0.70f);
        uint16_t colrC = rgb565(46, 152, 242); // Bright blue pet collar!
        uint16_t bellC = rgb565(255, 224, 68); // Tiny golden bell!
        float stride = sinf(c.animTime * 4.8f) * 2.5f * cs * c.walkBlend;

        fillEllipseRot(fb, W, H, c.x, c.y + 0.8f * cs, 6.5f * cs, 1.6f * cs, 0.0f, rgb565(12, 22, 14), 0.28f);
        // Graceful swaying tail
        float tw = sinf(c.tailPhase) * 2.2f * cs;
        drawLineBlend(fb, W, H, c.x - dir * 6.0f * cs, c.y - 6.8f * cs, c.x - dir * 9.5f * cs + tw, c.y - 14.5f * cs, furC, 1.0f, fmaxf(1.4f, 2.0f * cs));
        // Legs + body + tabby stripes
        drawLineBlend(fb, W, H, c.x - 3.6f * cs, c.y - 4.8f * cs, c.x - 3.6f * cs - stride, c.y, furC, 1.0f, fmaxf(1.2f, 1.8f * cs));
        drawLineBlend(fb, W, H, c.x + 3.6f * cs, c.y - 4.8f * cs, c.x + 3.6f * cs + stride, c.y, furC, 1.0f, fmaxf(1.2f, 1.8f * cs));
        fillEllipseRot(fb, W, H, c.x, c.y - 7.0f * cs, 7.0f * cs, 3.8f * cs, 0.0f, furC, 1.0f);
        drawLineBlend(fb, W, H, c.x - 1.5f * cs, c.y - 10.2f * cs, c.x - 1.5f * cs, c.y - 7.2f * cs, strpC, 0.85f, 1.3f);
        drawLineBlend(fb, W, H, c.x + 1.2f * cs, c.y - 10.2f * cs, c.x + 1.2f * cs, c.y - 7.2f * cs, strpC, 0.85f, 1.3f);
        // Blue pet collar + shiny golden bell!
        drawLineBlend(fb, W, H, c.x + dir * 4.0f * cs, c.y - 9.8f * cs, c.x + dir * 6.4f * cs, c.y - 6.8f * cs, colrC, 1.0f, fmaxf(1.4f, 1.9f * cs));
        fillCircleBlend(fb, W, H, c.x + dir * 6.5f * cs, c.y - 6.4f * cs, fmaxf(1.0f, 1.3f * cs), bellC, 1.0f);
        // Head + pointed ears + eye
        fillCircleBlend(fb, W, H, c.x + dir * 6.6f * cs, c.y - 11.4f * cs, 3.8f * cs, furC, 1.0f);
        float cex[3] = { c.x + dir * 4.5f * cs, c.x + dir * 5.8f * cs, c.x + dir * 7.8f * cs };
        float cey[3] = { c.y - 14.2f * cs, c.y - 17.8f * cs, c.y - 14.4f * cs };
        fillPolygonBlend(fb, W, H, cex, cey, 3, furC, 1.0f);
        fillCircleBlend(fb, W, H, c.x + dir * 8.2f * cs, c.y - 11.8f * cs, fmaxf(0.7f, 0.85f * cs), rgb565(32, 42, 32), 1.0f);
        if (c.heartTimer > 0.0f) {
            fillHeartBlend(fb, W, H, c.x, c.y - 20.0f * cs, 0.55f * S, 0.55f * S, rgb565(255, 118, 168), fminf(1.0f, c.heartTimer));
        }
    }
}

void NatureScene::drawDoghouseAndPets(uint16_t* fb, bool isNight) {
    (void)isNight;
    drawDoghouseOnly(fb);
    drawPetDogOnly(fb);
    drawFrisbeeOnly(fb);
    drawPetCatOnly(fb);
}

// =========================================================================
// DRAWING: CARS (FAMILY CAR & VISITOR CAR) + WALKING VISITORS!
// =========================================================================
void NatureScene::drawSingleCar(uint16_t* fb, bool isNight, bool isVisitorCar) {
    const auto& ce = carEvent;
    auto drawCarBody = [&](float cx, float cy, int8_t dir, uint16_t bodyCol, bool lightsOn) {
        // Real-world compact car scale relative to 40px adult human (~76px wide x 34px tall -> roof right around shoulder/chin!)
        float cs = 1.58f * S;
        uint16_t shadeC = lerp565(bodyCol, rgb565(18, 22, 30), 0.28f);
        uint16_t glassC = lerp565(rgb565(168, 212, 236), rgb565(46, 62, 86), nightBlend * 0.65f);
        uint16_t tireC  = rgb565(26, 28, 34);
        uint16_t hubC   = rgb565(192, 200, 212);

        // Soft ground shadow
        fillEllipseRot(fb, W, H, cx, cy + 1.2f * cs, 27.0f * cs, 4.2f * cs, 0.0f, rgb565(12, 20, 14), 0.42f);
        // Lower chassis body
        fillRectBlend(fb, W, H, (int)(cx - 24.0f * cs), (int)(cy - 12.5f * cs), max(12, (int)(48.0f * cs)), max(6, (int)(10.0f * cs)), bodyCol, 255);
        fillRectBlend(fb, W, H, (int)(cx - 24.0f * cs), (int)(cy - 5.0f * cs), max(12, (int)(48.0f * cs)), max(2, (int)(2.8f * cs)), shadeC, 255);
        // Rounded upper cabin roof & windows
        float rx[4] = { cx - 14.5f * cs, cx - 9.0f * cs, cx + 10.5f * cs, cx + 16.0f * cs };
        float ry[4] = { cy - 12.2f * cs, cy - 21.5f * cs, cy - 21.5f * cs, cy - 12.2f * cs };
        fillPolygonBlend(fb, W, H, rx, ry, 4, bodyCol, 1.0f);
        float gx[4] = { cx - 11.5f * cs, cx - 7.5f * cs, cx + 8.5f * cs, cx + 12.8f * cs };
        float gy[4] = { cy - 13.0f * cs, cy - 19.6f * cs, cy - 19.6f * cs, cy - 13.0f * cs };
        fillPolygonBlend(fb, W, H, gx, gy, 4, glassC, 0.94f);
        drawLineBlend(fb, W, H, cx, cy - 19.8f * cs, cx, cy - 12.5f * cs, shadeC, 0.95f, fmaxf(1.2f, 1.6f * cs));
        // Headlight & warm headlight beam at dusk/night when moving!
        float frontX = cx + dir * 23.5f * cs;
        float rearX  = cx - dir * 23.5f * cs;
        fillCircleBlend(fb, W, H, frontX, cy - 8.5f * cs, 2.2f * cs, lightsOn ? rgb565(255, 246, 178) : rgb565(224, 232, 240), 0.98f);
        fillCircleBlend(fb, W, H, rearX,  cy - 8.5f * cs, 1.8f * cs, lightsOn ? rgb565(242, 48, 48) : rgb565(142, 36, 36), 0.95f);
        if (lightsOn && (isNight || nightBlend > 0.3f)) {
            fillGlowAdd(fb, W, H, frontX + dir * 16.0f * cs, cy - 6.5f * cs, 22.0f * cs, 255, 236, 154, 0.34f);
        }
        // Two wheels with bright hubcaps
        for (int w = -1; w <= 1; w += 2) {
            float wx = cx + w * 14.5f * cs, wy = cy - 2.2f * cs;
            fillCircleBlend(fb, W, H, wx, wy, 4.8f * cs, tireC, 1.0f);
            fillCircleBlend(fb, W, H, wx, wy, 2.3f * cs, hubC, 0.95f);
        }
    };

    if (!isVisitorCar) {
        // 1. Family Car (Warm Cream-Teal Compact, parked neatly beside the house unless away on a road trip!)
        uint16_t famCarCol = lerp565(rgb565(92, 166, 178), rgb565(34, 66, 76), nightBlend * 0.68f);
        if (ce.mode == 4 || ce.mode == 6) {
            drawCarBody(ce.carX, ce.carY, ce.carDir, famCarCol, ce.carSpeed > 2.0f);
        } else if (ce.familyCarParked && ce.mode != 5) {
            float parkedX = (ce.mode >= 1 && ce.mode <= 3) ? (W * 0.578f) : (W * 0.535f);
            drawCarBody(parkedX, house.y + 20.0f * S, -1, famCarCol, false);
        }
    } else if (ce.mode >= 1 && ce.mode <= 3) {
        // 2. Visitor Car (arriving, parked during multi-hour visit, or departing!)
        static const uint16_t V_COLS[4] = {
            rgb565(214, 78, 72), rgb565(234, 186, 68), rgb565(112, 152, 224), rgb565(236, 234, 228)
        };
        uint16_t vc = lerp565(V_COLS[ce.carColorIdx & 3], rgb565(56, 58, 72), nightBlend * 0.65f);
        drawCarBody(ce.carX, ce.carY, ce.carDir, vc, ce.carSpeed > 2.0f);
    }
}

void NatureScene::drawSingleCarVisitor(uint16_t* fb, int v) {
    const auto& ce = carEvent;
    if (v < 0 || v >= 2 || !ce.visitorVisible[v]) return;
    float vx = ce.visitorX[v];
    // Smoothly interpolate depth Y between house-side car door (behind car!) and front porch door!
    float tDoor = constrain((vx - ce.carX) / fmaxf(10.0f * S, house.x - ce.carX), 0.0f, 1.0f);
    float startY = ce.carY - 3.5f * S;
    float endY   = house.y + 1.0f * S;
    float vy = startY + (endY - startY) * tDoor;

    float vs = 1.60f * S;
    float st = sinf(ce.visitorWalk[v]) * 3.0f * vs;
    uint16_t coatC = (v == 0) ? lerp565(rgb565(92, 128, 86), rgb565(36, 52, 38), nightBlend * 0.65f)
                              : lerp565(rgb565(188, 118, 156), rgb565(74, 48, 66), nightBlend * 0.65f);
    uint16_t skinC = lerp565(rgb565(250, 212, 182), rgb565(128, 108, 98), nightBlend * 0.65f);
    uint16_t pantC = rgb565(46, 52, 66);
    fillEllipseRot(fb, W, H, vx, vy + 0.8f * vs, 4.2f * vs, 1.2f * vs, 0.0f, rgb565(12, 22, 14), 0.30f);
    drawLineBlend(fb, W, H, vx - 1.0f * vs, vy - 8.0f * vs, vx - 1.0f * vs - st, vy, pantC, 1.0f, fmaxf(1.5f, 2.0f * vs));
    drawLineBlend(fb, W, H, vx + 1.0f * vs, vy - 8.0f * vs, vx + 1.0f * vs + st, vy, pantC, 1.0f, fmaxf(1.5f, 2.0f * vs));
    fillRectBlend(fb, W, H, (int)(vx - 2.8f * vs), (int)(vy - 16.0f * vs), max(4, (int)(5.6f * vs)), max(6, (int)(8.5f * vs)), coatC, 255);
    fillCircleBlend(fb, W, H, vx, vy - 19.5f * vs, 3.0f * vs, skinC, 1.0f);
    fillUpperSemiCircle(fb, W, H, vx, vy - 20.5f * vs, 3.2f * vs, rgb565(48, 36, 30), 1.0f);
}

void NatureScene::drawCarAndVisitors(uint16_t* fb, bool isNight) {
    drawSingleCar(fb, isNight, false);
    drawSingleCar(fb, isNight, true);
    drawSingleCarVisitor(fb, 0);
    drawSingleCarVisitor(fb, 1);
}

// =========================================================================
// UNIFIED 2.5D PAINTER'S ALGORITHM GROUND STAGE (TRUE Y-DEPTH OCCLUSION!)
// Animals, residents, visitors, pets, doghouse, snowman & cars all sort by foot Y!
// -> Entities with smaller Y pass BEHIND the car; larger Y pass IN FRONT OF the car!
// =========================================================================
void NatureScene::drawGroundStageSorted(uint16_t* fb, bool isNight) {
    enum GroundKind : uint8_t {
        GK_DOGHOUSE = 0,
        GK_SNOWMAN,
        GK_OTSUKIMI_STAND,
        GK_FAMILY_CAR,
        GK_VISITOR_CAR,
        GK_CAR_VISITOR,
        GK_PET_DOG,
        GK_PET_CAT,
        GK_ANIMAL,
        GK_RESIDENT,
        GK_FISHING_PROPS,
        GK_FRISBEE
    };
    struct GroundItem {
        float sortY;
        uint8_t kind;
        uint8_t idx;
    };
    GroundItem items[52];
    int cnt = 0;
    auto pushItem = [&](float y, uint8_t k, uint8_t idx = 0) {
        if (cnt < 52) items[cnt++] = { y, k, idx };
    };

    // 1. Doghouse & Family Pets
    pushItem(petDog.homeY, GK_DOGHOUSE);
    if (petDog.state != 0) pushItem(petDog.y, GK_PET_DOG);
    if (!petCat.indoors)   pushItem(petCat.y, GK_PET_CAT);
    if (petDog.frisbeeActive && petDog.frisPhase >= 1) pushItem(petDog.frisGroundY + 1.0f, GK_FRISBEE);

    // 2. Snowman
    if (snowman.active) pushItem(snowman.y, GK_SNOWMAN);

    // 3. Cars & Walking Visitors / Boarding Family
    const auto& ce = carEvent;
    if (ce.mode == 4 || ce.mode == 6) {
        pushItem(ce.carY, GK_FAMILY_CAR);
    } else if (ce.familyCarParked && ce.mode != 5) {
        pushItem(house.y + 20.0f * S, GK_FAMILY_CAR);
    }
    if (ce.mode >= 1 && ce.mode <= 3) {
        pushItem(ce.carY, GK_VISITOR_CAR);
    }
    for (int v = 0; v < 2; ++v) {
        if (!ce.visitorVisible[v]) continue;
        float tDoor = constrain((ce.visitorX[v] - ce.carX) / fmaxf(10.0f * S, house.x - ce.carX), 0.0f, 1.0f);
        float vy = (ce.carY - 3.5f * S) + ((house.y + 1.0f * S) - (ce.carY - 3.5f * S)) * tDoor;
        pushItem(vy, GK_CAR_VISITOR, (uint8_t)v);
    }

    // 4. Residents (use true ground-plane Y even when jumping!)
    size_t nRes = min(house.residents.size(), (size_t)6);
    for (size_t i = 0; i < nRes; ++i) {
        const auto& r = house.residents[i];
        if (!r.alive || !r.isVisible) continue;
        float gy = (r.state == 3 || r.state == 5) ? r.y : r.baseY;
        pushItem(gy, GK_RESIDENT, (uint8_t)i);
    }

    // 5. Wild Ground Animals
    size_t nAn = min(animals.size(), (size_t)24);
    for (size_t i = 0; i < nAn; ++i) {
        const auto& a = animals[i];
        if (a.x < -42.0f * S || a.x > W + 42.0f * S) continue;
        pushItem(a.y, GK_ANIMAL, (uint8_t)i);
    }

    // 6. Otsukimi Dango Stand & Pond Fishing Props
    if (otsukimi.active) pushItem(otsukimi.matY + 2.5f * S, GK_OTSUKIMI_STAND);
    if (fishing.active)  pushItem(pond.cy + 3.0f * S, GK_FISHING_PROPS);

    // Fast insertion sort ascending by sortY (back-to-front Painter's Algorithm!)
    for (int i = 1; i < cnt; ++i) {
        GroundItem key = items[i];
        int j = i;
        while (j > 0 && (items[j - 1].sortY > key.sortY ||
                         (fabsf(items[j - 1].sortY - key.sortY) < 0.01f && items[j - 1].kind > key.kind))) {
            items[j] = items[j - 1];
            --j;
        }
        items[j] = key;
    }

    // Draw every ground object in exact back-to-front order!
    for (int i = 0; i < cnt; ++i) {
        const auto& it = items[i];
        switch (it.kind) {
            case GK_DOGHOUSE:       drawDoghouseOnly(fb); break;
            case GK_SNOWMAN:        drawSnowman(fb); break;
            case GK_OTSUKIMI_STAND: drawOtsukimiStandOnly(fb); break;
            case GK_FAMILY_CAR:     drawSingleCar(fb, isNight, false); break;
            case GK_VISITOR_CAR:    drawSingleCar(fb, isNight, true); break;
            case GK_CAR_VISITOR:    drawSingleCarVisitor(fb, it.idx); break;
            case GK_PET_DOG:        drawPetDogOnly(fb); break;
            case GK_PET_CAT:        drawPetCatOnly(fb); break;
            case GK_RESIDENT:       drawResidents(fb, (int)it.idx); break;
            case GK_FISHING_PROPS:  drawFishingPropsOnly(fb); break;
            case GK_FRISBEE:        drawFrisbeeOnly(fb); break;
            case GK_ANIMAL: {
                const auto& a = animals[it.idx];
                drawGroundAnimal(fb, a);
                if (a.startleIconTimer > 0.0f) {
                    float mx = a.x, my = a.y - 29.0f * a.scale;
                    fillCircleBlend(fb, W, H, mx, my, 4.4f * S, rgb565(24, 28, 40), 0.78f);
                    drawLineBlend(fb, W, H, mx, my - 2.6f * S, mx, my + 0.4f * S, rgb565(255, 96, 96), 1.0f, fmaxf(1.3f, 1.6f * S));
                    fillCircleBlend(fb, W, H, mx, my + 2.2f * S, fmaxf(0.8f, 1.0f * S), rgb565(255, 96, 96), 1.0f);
                }
                break;
            }
        }
    }

    // Shared post overlays (Radio Taiso boombox & Tag sparkle burst)
    if (house.taisoActive || house.tagSparkleTimer > 0.0f) {
        drawResidents(fb, -2);
    }
}

// =========================================================================
// HELICOPTER SPAWN & DETAILED DRAWING (Main Rotor Blur, Tail Rotor, Skids!)
// =========================================================================
void NatureScene::spawnHelicopter() {
    if (helicopters.size() >= 2) return;
    HelicopterEnt h;
    bool fromLeft = (frand() < 0.5f);
    h.direction = fromLeft ? 1 : -1;
    h.x = fromLeft ? -72.0f * S : (float)W + 72.0f * S;
    // Lower & slower than jetliners so the spinning blades & fuselage read clearly!
    h.y = frand(H * 0.16f, H * 0.36f);
    h.speed = frand(56.0f, 82.0f) * S;
    h.rotorPhase = frand(0.0f, 6.283f);
    h.blinkPhase = frand(0.0f, 6.283f);
    h.colorIdx = (uint8_t)(esp_random() % 3);
    h.isNightHeli = (currentHourFloat < 6.0f || currentHourFloat >= 18.0f);
    h.alive = true;
    helicopters.push_back(h);
}

void NatureScene::drawHelicopter(uint16_t* fb, const HelicopterEnt& h) {
    float s = 1.05f * S;
    float d = (float)h.direction; // +1 flying right, -1 flying left
    float cx = h.x, cy = h.y;

    // 3 classic liveries: Rescue Red-White, Sky-Police Blue-White, Forestry Green-Yellow
    static const uint16_t H_BODY[3]   = { rgb565(222, 54, 48), rgb565(48, 124, 212), rgb565(56, 134, 72) };
    static const uint16_t H_STRIPE[3] = { rgb565(246, 248, 250), rgb565(242, 246, 252), rgb565(242, 206, 64) };
    float dim = h.isNightHeli ? 0.55f : (nightBlend * 0.58f);
    uint16_t bodyC   = lerp565(H_BODY[h.colorIdx % 3], rgb565(34, 40, 56), dim);
    uint16_t stripeC = lerp565(H_STRIPE[h.colorIdx % 3], rgb565(120, 128, 146), dim);
    uint16_t glassC  = lerp565(rgb565(132, 206, 242), rgb565(48, 86, 122), dim);
    uint16_t darkC   = rgb565(36, 40, 48);
    uint16_t rotorC  = lerp565(rgb565(72, 78, 88), rgb565(140, 148, 162), dim);

    // Slight realistic nose-down forward flight pitch!
    float tilt = 0.08f * d;

    // 1. Landing skids + twin struts
    drawLineBlend(fb, W, H, cx - 10.0f * s, cy + 10.5f * s, cx + 11.0f * s, cy + 10.5f * s, darkC, 0.95f, fmaxf(1.2f, 1.5f * s));
    drawLineBlend(fb, W, H, cx + d * 11.0f * s, cy + 10.5f * s, cx + d * 13.5f * s, cy + 8.5f * s, darkC, 0.95f, fmaxf(1.1f, 1.4f * s));
    drawLineBlend(fb, W, H, cx - 5.5f * s, cy + 5.0f * s, cx - 6.5f * s, cy + 10.5f * s, darkC, 0.95f, fmaxf(1.0f, 1.3f * s));
    drawLineBlend(fb, W, H, cx + 5.5f * s, cy + 5.0f * s, cx + 6.5f * s, cy + 10.5f * s, darkC, 0.95f, fmaxf(1.0f, 1.3f * s));

    // 2. Tail boom + vertical tail fin + spinning tail rotor!
    float tailTipX = cx - d * 29.0f * s;
    float tailTipY = cy - 2.6f * s;
    drawLineBlend(fb, W, H, cx - d * 9.0f * s, cy - 0.5f * s, tailTipX, tailTipY, bodyC, 1.0f, fmaxf(2.0f, 3.2f * s));
    float fx[3] = { tailTipX + d * 4.5f * s, tailTipX - d * 2.2f * s, tailTipX - d * 0.2f * s };
    float fy[3] = { tailTipY, tailTipY - 8.5f * s, tailTipY + 2.2f * s };
    fillPolygonBlend(fb, W, H, fx, fy, 3, bodyC, 1.0f);
    // Spinning tail rotor blur + blades
    fillCircleBlend(fb, W, H, tailTipX - d * 1.2f * s, tailTipY - 3.5f * s, 4.6f * s, rgb565(200, 210, 224), 0.24f);
    float trAng = h.rotorPhase * 1.8f;
    float trx = cosf(trAng) * 4.4f * s, try_ = sinf(trAng) * 4.4f * s;
    drawLineBlend(fb, W, H, tailTipX - d * 1.2f * s - trx, tailTipY - 3.5f * s - try_,
                  tailTipX - d * 1.2f * s + trx, tailTipY - 3.5f * s + try_, darkC, 0.85f, fmaxf(1.0f, 1.1f * s));

    // 3. Rounded aerodynamic cabin fuselage + livery stripe + cockpit glass
    fillEllipseRot(fb, W, H, cx + d * 1.5f * s, cy, 13.5f * s, 6.8f * s, tilt, bodyC, 1.0f);
    drawLineBlend(fb, W, H, cx - d * 9.5f * s, cy + 1.4f * s, cx + d * 12.2f * s, cy + 2.2f * s, stripeC, 0.96f, fmaxf(1.6f, 2.2f * s));
    fillEllipseRot(fb, W, H, cx + d * 7.8f * s, cy - 1.4f * s, 5.8f * s, 3.8f * s, tilt, glassC, 0.94f);
    // Side cabin window
    fillRectBlend(fb, W, H, (int)(cx - d * 1.5f * s - 2.6f * s), (int)(cy - 3.6f * s),
                  max(3, (int)(5.2f * s)), max(2, (int)(3.4f * s)), glassC, 225);

    // 4. Rotor mast + high-speed spinning main rotor disc & strobing blade sweep!
    float hubX = cx - d * 0.5f * s;
    float hubY = cy - 10.6f * s;
    drawLineBlend(fb, W, H, cx, cy - 5.8f * s, hubX, hubY, darkC, 1.0f, fmaxf(1.6f, 2.2f * s));
    // Translucent spinning rotor motion-blur disc
    fillEllipseRot(fb, W, H, hubX, hubY, 27.5f * s, 2.2f * s, tilt, rgb565(215, 224, 236), 0.28f);
    // Crisp spinning blades foreshortened by cosine of rotor phase!
    float bladeHalf = (7.0f + 21.5f * fabsf(cosf(h.rotorPhase))) * s;
    float dxB = bladeHalf * cosf(tilt), dyB = bladeHalf * sinf(tilt);
    drawLineBlend(fb, W, H, hubX - dxB, hubY - dyB, hubX + dxB, hubY + dyB, rotorC, 0.92f, fmaxf(1.4f, 1.9f * s));
    fillCircleBlend(fb, W, H, hubX, hubY, 2.0f * s, darkC, 1.0f);

    // 5. Anti-collision strobe & nighttime nose searchlight
    bool strobeOn = (sinf(h.blinkPhase) > 0.45f);
    if (strobeOn) {
        fillGlowAdd(fb, W, H, tailTipX - d * 1.5f * s, tailTipY - 8.2f * s, 6.5f * s, 255, 60, 60, 0.85f);
        fillCircleBlend(fb, W, H, tailTipX - d * 1.5f * s, tailTipY - 8.2f * s, 1.7f * s, rgb565(255, 120, 120), 1.0f);
    }
    if (h.isNightHeli || nightBlend > 0.35f) {
        float lx = cx + d * 13.8f * s, ly = cy + 2.8f * s;
        fillGlowAdd(fb, W, H, lx + d * 10.0f * s, ly + 4.0f * s, 16.0f * s, 255, 246, 200, 0.38f);
        fillCircleBlend(fb, W, H, lx, ly, 1.8f * s, rgb565(255, 250, 210), 1.0f);
    }
}
