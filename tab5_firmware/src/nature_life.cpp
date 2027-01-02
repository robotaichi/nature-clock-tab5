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
    pond.centerRockX = pond.cx - pond.rx * 0.06f;
    pond.centerRockY = pond.cy - pond.ry * 0.06f;
    pond.duckCount = 2;
    pond.ducks[0] = { pond.cx - pond.rx * 0.34f, pond.cy - pond.ry * 0.42f, 0, pond.cx + pond.rx * 0.38f, 0.0f, 5.0f, 0.0f, 0.0f, pond.cx - pond.rx * 0.28f, pond.cy - pond.ry * 0.42f, 1, false };
    pond.ducks[1] = { pond.cx + pond.rx * 0.28f, pond.cy + pond.ry * 0.38f, 0, pond.cx - pond.rx * 0.36f, 2.1f, 8.5f, 0.0f, 0.0f, pond.cx + pond.rx * 0.26f, pond.cy + pond.ry * 0.38f, -1, false };
    pond.ducks[2] = { pond.cx - pond.rx * 0.42f, pond.cy - pond.ry * 0.36f, 0, pond.cx + pond.rx * 0.22f, 1.0f, 9.0f, 0.0f, 0.0f, pond.cx - pond.rx * 0.32f, pond.cy - pond.ry * 0.36f, 1, true };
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

    // 2. Fishing, Stone Skipping, Otsukimi & House Decor states
    fishing = FishingState{};
    fishing.bucketX = pond.cx + pond.rx * 1.05f;
    fishing.bucketY = pond.cy + 1.5f * S;

    stoneSkip = StoneSkipState{};
    duckPrank = DuckPrankState{};

    otsukimi = OtsukimiState{};
    otsukimi.matX = W * 0.49f;
    otsukimi.matY = house.y + 26.0f * S;

    houseDecor = HouseDecorState{};

    // 3. Family Pets: Spacious Doghouse nestled cleanly between house and right tree + Pet Cat indoors!
    petDog = PetDogState{};
    petDog.homeX = W * 0.822f;
    petDog.homeY = house.y + 12.0f * S;
    petDog.x = petDog.homeX - 24.0f * S;
    petDog.y = petDog.homeY + 6.0f * S;
    petDog.targetX = petDog.x;
    petDog.targetY = petDog.y;
    petDog.state = 1;
    petDog.posture = 1; // Sitting neatly on guard ("おすわり")!
    petDog.stateTimer = frand(6.0f, 14.0f);

    petCat = PetCatState{};
    petCat.indoors = true;
    petCat.indoorRoom = 1;
    petCat.x = house.x;
    petCat.y = house.y + 2.0f * S;
    petCat.state = 0;
    petCat.stateTimer = frand(20.0f, 45.0f);

    // 4. Car Event state (Family car permanently parked in its fixed spot beside the house — NEVER shifts/teleports!)
    carEvent = CarEventState{};
    carEvent.parkX = W * 0.568f;
    carEvent.parkY = house.y + 20.0f * S;
    carEvent.carX = carEvent.parkX;
    carEvent.carY = carEvent.parkY;
    carEvent.carDir = 1;
    carEvent.turnScaleX = 1.0f;
    carEvent.familyCarParked = true;
    carEvent.eventCooldown = frand(1200.0f, 2400.0f);

    // 5. Rare Helicopter Landing Event + Airship + Halloween Witch states
    heliLanding = HeliLandingState{};
    heliLanding.padX = W * 0.445f;
    heliLanding.padY = house.y + 25.0f * S;
    heliLanding.cooldown = frand(3600.0f, 7200.0f);

    airship = AirshipEnt{};
    witch = WitchEnt{};
}

bool NatureScene::isPointOnWoodenBridge(float wx, float wy) const {
    float yTop = house.y + 19.0f * S;
    float yBot = house.y + 39.0f * S;
    if (wy < yTop || wy > yBot) return false;
    float f = (wy - yTop) / fmaxf(1.0f, yBot - yTop);
    float xL = (-6.0f + f * 24.0f) * S;
    float xR = (88.0f + f * 32.0f) * S;
    return (wx >= xL && wx <= xR);
}

bool NatureScene::isPointInPondWater(float wx, float wy) const {
    // Solid wooden bridge deck sits DRY above the stream — NEVER treat bridge crossings as water!
    if (isPointOnWoodenBridge(wx, wy)) return false;
    float nx = (wx - pond.cx) / fmaxf(4.0f, pond.rx * 0.96f);
    float ny = (wy - pond.cy) / fmaxf(3.0f, pond.ry * 0.94f);
    if (nx * nx + ny * ny < 0.95f) return true;
    // Also check continuous upper-left meandering river channel
    if (wx < pond.cx && wy > H * 0.640f && wy < pond.cy + pond.ry * 0.55f) {
        float t = constrain((wx + 44.0f * S) / fmaxf(12.0f, pond.cx + 44.0f * S), 0.0f, 1.0f);
        float ease = t * t * (3.0f - 2.0f * t);
        float ry = (H * 0.658f) + ease * (pond.cy - H * 0.658f) + sinf(t * 4.2f) * 9.5f * S;
        float flare = powf(fmaxf(0.0f, (t - 0.56f) / 0.44f), 1.5f);
        float halfH = (8.5f + t * 11.5f + flare * 22.0f) * S;
        if (fabsf(wy - ry) < halfH) return true;
    }
    return false;
}

void NatureScene::steerAroundGroundObstacles(float x, float& y, float& targetY, float dt, bool dogGoingHome, bool allowShallowEdge) const {
    // Gentle, natural walking-pace avoidance (NEVER rocketing straight upward like an elevator!)
    float pushStep = 15.0f * S * dt;
    auto pushOutBox = [&](float ox, float oy, float halfW, float halfH, float clearPad) {
        if (fabsf(x - ox) < halfW) {
            if (fabsf(targetY - oy) < halfH) {
                targetY = (y >= oy) ? fminf(H * 0.875f, oy + clearPad) : fmaxf(H * 0.678f, oy - clearPad);
            }
            if (fabsf(y - oy) < halfH) {
                float goal = (y >= oy) ? fminf(H * 0.875f, oy + clearPad) : fmaxf(H * 0.678f, oy - clearPad);
                float dy = goal - y;
                y += constrain(dy, -pushStep, pushStep);
            }
        }
    };

    // 1. Parked Family Car & Visitor Car (solid steel chassis!)
    if (carEvent.familyCarParked && carEvent.mode != 4 && carEvent.mode != 5 && carEvent.mode != 6) {
        pushOutBox(W * 0.568f, house.y + 20.0f * S, 52.0f * S, 8.2f * S, 10.2f * S);
    }
    if (carEvent.mode >= 1 && carEvent.mode <= 3) {
        pushOutBox(carEvent.carX, carEvent.carY, 52.0f * S, 8.2f * S, 10.2f * S);
    }
    // 2. Landed Helicopter on meadow
    if (heliLanding.active && heliLanding.y >= H * 0.62f) {
        pushOutBox(heliLanding.padX, heliLanding.padY, 44.0f * S, 9.0f * S, 11.5f * S);
    }
    // 3. Doghouse (solid wooden house — avoided by everyone except the dog entering its own doorway!)
    if (!dogGoingHome) {
        pushOutBox(petDog.homeX, petDog.homeY, 22.0f * S, 7.2f * S, 9.5f * S);
    }
    // 4. Snowman
    if (snowman.active) {
        pushOutBox(snowman.x, snowman.y, 14.0f * S, 6.2f * S, 8.5f * S);
    }
    // 5. House Front Wall (NEVER clip inside the 1F wall behind house.y!)
    if (fabsf(x - house.x) < 50.0f * house.scale) {
        float minFrontY = house.y + 2.8f * S;
        if (targetY < minFrontY) targetY = minFrontY + 2.5f * S;
        if (y < minFrontY) y = fminf(minFrontY, y + pushStep);
    }
    // 6. Pond & River Water (proactive early detour onto dry bank BEFORE touching water — ZERO rapid vertical shove!)
    if (x < 126.0f * S && !allowShallowEdge) {
        // Approaching or crossing the left river bridge: keep targetY smoothly inside the level center lane of the deck!
        float brMinY = house.y + 24.5f * S;
        float brMaxY = house.y + 34.5f * S;
        if (targetY < brMinY) targetY = brMinY;
        else if (targetY > brMaxY) targetY = brMaxY;
        if (isPointInPondWater(x, y)) {
            float laneGoal = constrain(y, brMinY, brMaxY);
            y += constrain(laneGoal - y, -11.0f * S * dt, 11.0f * S * dt);
        }
    } else if (!allowShallowEdge && x < pond.cx + pond.rx + 58.0f * S) {
        // Proactive early steering around the wide pond: curve calmly onto the dry northern bank ahead of time!
        float dryY = fmaxf(H * 0.682f, pond.cy - pond.ry * 1.12f);
        if (targetY > dryY) targetY = dryY;
        // Only apply a very gentle walk-speed bank guide if already wading in water (NEVER fast elevator lift!)
        if (isPointInPondWater(x, y) && y > dryY) {
            y = fmaxf(dryY, y - 10.0f * S * dt);
        }
    }
}

void NatureScene::drawShallowWaterOverlay(uint16_t* fb, float wx, float wy, float halfW) {
    uint16_t waterC = lerp565(rgb565(56, 148, 218), rgb565(22, 54, 102), nightBlend * 0.72f);
    uint16_t ringC  = lerp565(rgb565(196, 238, 255), rgb565(96, 142, 198), nightBlend * 0.68f);
    // Translucent shallow water band covering submerged paws/ankles + gentle concentric water ring!
    fillEllipseRot(fb, W, H, wx, wy - 1.2f * S, halfW * 1.15f, 3.2f * S, 0.0f, waterC, 0.64f);
    float pulse = 0.75f + 0.25f * fastSin(pond.ripplePhase * 2.8f + wx * 0.05f);
    drawLineBlend(fb, W, H, wx - halfW * (1.25f * pulse), wy - 0.6f * S,
                  wx + halfW * (1.25f * pulse), wy - 0.6f * S, ringC, 0.52f, fmaxf(1.0f, 1.2f * S));
}

// =========================================================================
// PHYSICALLY ACCURATE SUN / MOON CAST-SHADOW ENGINE
// - ZERO cast shadows in Cloudy, Partly Cloudy, Drizzle, Rain, Snow, Fog, Storm or New Moon!
// - Real-world shadow direction & length driven by live Sun (day) & Moon (clear moonlit night) elevation & azimuth!
// =========================================================================
void NatureScene::getCastShadowParams(float& outAlpha, float& outDxPerH, float& outDyPerH, float objX) const {
    float cloudOccl = fmaxf(cloudyBlend * 1.15f, fmaxf(rainSkyBlend * 1.45f, fmaxf(snowSkyBlend * 1.35f, stormSkyBlend * 1.6f)));
    float celVis = (weather == WEATHER_PARTLY_CLOUDY || cloudyBlend > 0.42f)
                       ? 0.0f
                       : constrain(1.0f - fmaxf(cloudOccl, fogBlend * 0.90f), 0.0f, 1.0f);
    if (celVis <= 0.08f) {
        outAlpha = 0.0f; outDxPerH = 0.0f; outDyPerH = 0.0f;
        return;
    }

    float sunX = 0, sunY = 0, moonX = 0, moonY = 0;
    bool sunUp = false, moonUp = false;
    getCelestialPosition(currentHourFloat, 0.7f, 0.0f, sunX, sunY, sunUp);
    getCelestialPosition(currentHourFloat, 0.7f, 12.0f, moonX, moonY, moonUp);
    float Ry = fmaxf(1.0f, (float)min(W, H) * 0.70f);
    float refObjX = (objX >= 0.0f) ? objX : (W * 0.5f);

    // Exact terrain-ridge occlusion check: as the Sun/Moon sinks behind the mountain/hill skyline,
    // visible disc fraction drops smoothly 1.0 -> 0.0 so cast shadows naturally soften & vanish when the sun sets!
    auto getSkylineVis = [&](float celX, float celY, float discR) -> float {
        int ix = constrain((int)roundf(celX), 0, W - 1);
        float ridgeY = (float)min((int)hillBackY[ix], min((int)mtn1Y[ix], (int)mtn2Y[ix]));
        float topY = celY - discR;
        return constrain((ridgeY - topY) / fmaxf(1.0f, 2.0f * discR), 0.0f, 1.0f);
    };

    // True visual screen-space ray projection from the visible Sun / Moon (celX, celY) through EACH object (refObjX):
    // - Whenever visible Sun/Moon is LEFT of the object  (celX < refObjX) -> shadow STRICTLY casts RIGHT (+dx)!
    // - Whenever visible Sun/Moon is RIGHT of the object (celX > refObjX) -> shadow STRICTLY casts LEFT  (-dx)!
    // - Compact near noon/midnight, stretching dramatically longer at low sunrise/sunset elevation,
    //   and smoothly fading to 0 as the Sun/Moon sinks behind the mountain ridge!
    if (sunUp) {
        float eclipseDark = 0.0f;
        if (eclipse.active && !eclipse.isLunar) {
            float dTot = fabsf(eclipse.progress - 0.50f);
            eclipseDark = constrain(1.0f - dTot / 0.16f, 0.0f, 1.0f);
        }
        float elev = constrain((H * 0.80f - sunY) / Ry, 0.0f, 1.0f);
        float ridgeVis = getSkylineVis(sunX, sunY, 40.0f * S);
        float elevFade = constrain(elev / 0.14f, 0.0f, 1.0f);
        float visFactor = ridgeVis * elevFade;
        if (visFactor > 0.02f) {
            float relX = refObjX - sunX;
            float relY = fmaxf(H * 0.14f, H * 0.74f - sunY);
            float elevScale = 0.40f + 1.25f * (1.0f - elev) * (1.0f - elev * 0.35f);
            outDxPerH = constrain((relX / relY) * elevScale, -1.85f, 1.85f);
            outDyPerH = 0.08f + 0.17f * (1.0f - elev);
            outAlpha  = 0.37f * celVis * visFactor * (0.28f + 0.72f * sqrtf(elev)) * (1.0f - eclipseDark * 0.92f);
            return;
        }
    }

    float moonIllum = (eclipse.active && eclipse.isLunar) ? 0.12f : (0.5f * (1.0f - cosf(moonPhase * 6.2831853f)));
    if (moonUp && moonIllum > 0.18f) {
        float elev = constrain((H * 0.80f - moonY) / Ry, 0.0f, 1.0f);
        float ridgeVis = getSkylineVis(moonX, moonY, 34.0f * S);
        float elevFade = constrain(elev / 0.14f, 0.0f, 1.0f);
        float visFactor = ridgeVis * elevFade;
        if (visFactor > 0.02f) {
            float relX = refObjX - moonX;
            float relY = fmaxf(H * 0.14f, H * 0.74f - moonY);
            float elevScale = 0.40f + 1.20f * (1.0f - elev) * (1.0f - elev * 0.35f);
            outDxPerH = constrain((relX / relY) * elevScale, -1.75f, 1.75f);
            outDyPerH = 0.08f + 0.15f * (1.0f - elev);
            outAlpha  = 0.23f * celVis * moonIllum * visFactor * (0.30f + 0.70f * sqrtf(elev));
            return;
        }
    }

    outAlpha = 0.0f; outDxPerH = 0.0f; outDyPerH = 0.0f;
}

void NatureScene::drawGroundCastShadow(uint16_t* fb, float baseX, float baseY, float baseRx, float baseRy, float heightPx, float alphaMul) {
    float sa, dxH, dyH;
    getCastShadowParams(sa, dxH, dyH, baseX);
    sa *= alphaMul;
    if (sa <= 0.015f) return;

    float sx = dxH * heightPx * 0.55f;
    float sy = dyH * heightPx * 0.55f;
    uint16_t shCol = lerp565(rgb565(12, 22, 16), rgb565(6, 12, 22), nightBlend * 0.72f);
    float a = constrain(sa * 0.78f, 0.0f, 0.34f);

    // Near Noon / Midnight (compact shadow centered cleanly underfoot!)
    if (fabsf(sx) < baseRx * 0.45f) {
        fillEllipseRot(fb, W, H, baseX + sx * 0.45f, baseY + sy * 0.45f,
                       baseRx + fabsf(sx) * 0.35f, baseRy + sy * 0.45f, 0.0f, shCol, a);
        return;
    }

    // True SINGLE-PASS 10-vertex strictly-convex projected shadow silhouette:
    // Anchored 100% flush around the object's base (baseX, baseY) and tapering smoothly along (sx, sy) with ZERO overlap seam!
    float tipX  = baseX + sx;
    float tipY  = baseY + sy;
    float tipRx = baseRx * 0.76f;
    float tipRy = baseRy * 0.80f;
    float sgn   = (sx >= 0.0f) ? 1.0f : -1.0f;
    // Half-capsule cap offsets: sin/cos of 0, 45, 90, 135, 180 deg -> smooth rounded base & tip!
    static const float CA[5] = {  0.0f, -0.7071f, -1.0f, -0.7071f,  0.0f };
    static const float SA[5] = { -1.0f, -0.7071f,  0.0f,  0.7071f,  1.0f };
    float px[10], py[10];
    // 5 vertices along the grounded base cap (away from shadow direction -> anchored tightly under feet/tires!)
    for (int k = 0; k < 5; ++k) {
        px[k] = baseX + sgn * CA[k] * baseRx;
        py[k] = baseY + SA[k] * baseRy;
    }
    // 5 vertices along the projected tip cap (extending outward toward tipX, tipY!)
    for (int k = 0; k < 5; ++k) {
        int rk = 4 - k;
        px[5 + k] = tipX - sgn * CA[rk] * tipRx;
        py[5 + k] = tipY + SA[rk] * tipRy;
    }
    fillPolygonBlend(fb, W, H, px, py, 10, shCol, a);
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

void NatureScene::spawnPondRipple(float x, float y, float maxR, float maxAge) {
    int slot = -1;
    float oldest = -1.0f;
    for (int i = 0; i < 6; ++i) {
        if (!pond.ripples[i].active) { slot = i; break; }
        float frac = pond.ripples[i].age / fmaxf(0.1f, pond.ripples[i].maxAge);
        if (frac > oldest) { oldest = frac; slot = i; }
    }
    if (slot >= 0) {
        pond.ripples[slot] = { true, x, y, 0.0f, maxAge, maxR };
    }
}

void NatureScene::triggerPondFishing(int withChildMode) {
    if (isFamilyAwayByCar() || santa.active || isSevereWeather()) return;
    house.residents.clear();
    house.doorOpen = 0.0f;
    house.ropeActive = false;
    house.taisoActive = false;
    otsukimi.active = false;
    stoneSkip.active = false;

    bool bringPartner = false;
    ResidentStyle leadSt = STYLE_DAD, partSt = STYLE_CHILD, greetSt = STYLE_MOM;
    float rv = frand();
    if (withChildMode == 0) {
        // Solo fishing: Dad (~55%) OR Mom (~45%)!
        bringPartner = false;
        if (rv < 0.55f) { leadSt = STYLE_DAD; greetSt = STYLE_MOM; }
        else            { leadSt = STYLE_MOM; greetSt = STYLE_DAD; }
    } else if (withChildMode == 1) {
        // Pair fishing: Dad+Child (~45%), Mom+Child (~35%), OR Dad+Mom couple (~20%)!
        bringPartner = true;
        if (rv < 0.45f)      { leadSt = STYLE_DAD; partSt = STYLE_CHILD; greetSt = STYLE_MOM; }
        else if (rv < 0.80f) { leadSt = STYLE_MOM; partSt = STYLE_CHILD; greetSt = STYLE_DAD; }
        else                 { leadSt = STYLE_DAD; partSt = STYLE_MOM;   greetSt = STYLE_CHILD; }
    } else {
        // Natural automatic fishing trip: all 5 lively family combinations!
        if (rv < 0.22f)      { bringPartner = false; leadSt = STYLE_DAD; greetSt = STYLE_MOM; }
        else if (rv < 0.40f) { bringPartner = false; leadSt = STYLE_MOM; greetSt = STYLE_DAD; }
        else if (rv < 0.66f) { bringPartner = true;  leadSt = STYLE_DAD; partSt = STYLE_CHILD; greetSt = STYLE_MOM; }
        else if (rv < 0.86f) { bringPartner = true;  leadSt = STYLE_MOM; partSt = STYLE_CHILD; greetSt = STYLE_DAD; }
        else                 { bringPartner = true;  leadSt = STYLE_DAD; partSt = STYLE_MOM;   greetSt = STYLE_CHILD; }
    }
    auto scaleForFishStyle = [&](ResidentStyle st) -> float {
        return (st == STYLE_DAD ? 1.72f : (st == STYLE_MOM ? 1.62f : 1.24f)) * S;
    };

    bool isUnlucky = (frand() < 0.32f); // ~32% of fishing trips realistically end with 0 fish ("ボウズ")!
    fishing = FishingState{};
    fishing.active = true;
    fishing.withChild = bringPartner;
    fishing.leadStyle = leadSt;
    fishing.partnerStyle = partSt;
    fishing.greeterStyle = greetSt;
    fishing.momCalled = false;
    fishing.unluckyTrip = isUnlucky;
    fishing.stage = 0;
    fishing.timer = 0.0f;
    fishing.rodAng = 0.95f;
    fishing.childRodAng = 0.92f;
    float leadSc = scaleForFishStyle(leadSt);
    fishing.bucketX = house.x + 8.0f * house.scale + 4.4f * leadSc;
    fishing.bucketY = house.y - 1.8f * S;
    fishing.bucketCarryBlend = 1.0f;
    fishing.showcaseX = W * 0.56f;
    fishing.showcaseY = house.y + 24.0f * S;
    fishing.castsLeft = isUnlucky ? 2 : (uint8_t)(2 + (esp_random() % 2));

    ResidentEnt lead;
    lead.style = leadSt; lead.isChild = false; lead.action = RES_ACT_FISHING;
    lead.scale = leadSc;
    lead.doorStepX = house.x; lead.insideX = house.x + 8.0f * house.scale;
    lead.x = lead.insideX; lead.baseY = pond.cy + 2.0f * S; lead.y = house.y;
    lead.targetX = pond.cx + pond.rx * 1.02f;
    lead.state = 0; lead.exitDelay = 0.0f; lead.facingLeft = true; lead.faceDir = -1.0f;
    lead.wantsToWave = false;
    lead.timer = 70.0f;
    house.residents.push_back(lead);

    if (bringPartner) {
        // Companion angler (Child or Spouse) fishing side-by-side at the pond!
        ResidentEnt partner;
        partner.style = partSt; partner.isChild = (partSt == STYLE_CHILD); partner.action = RES_ACT_FISHING;
        partner.scale = scaleForFishStyle(partSt);
        partner.doorStepX = house.x; partner.insideX = house.x + 8.0f * house.scale;
        partner.x = partner.insideX; partner.baseY = pond.cy + 14.0f * S; partner.y = house.y;
        partner.targetX = pond.cx + pond.rx * 0.96f;
        partner.state = 0; partner.exitDelay = 0.55f; partner.facingLeft = true; partner.faceDir = -1.0f;
        partner.wantsToWave = false;
        partner.timer = 70.0f;
        house.residents.push_back(partner);
    }
}

void NatureScene::triggerStoneSkipping() {
    if (isFamilyAwayByCar() || santa.active || isSevereWeather()) return;
    house.residents.clear();
    house.doorOpen = 0.0f;
    house.ropeActive = false;
    house.taisoActive = false;
    otsukimi.active = false;
    fishing.active = false;
    duckPrank.active = false;

    stoneSkip = StoneSkipState{};
    stoneSkip.active = true;
    stoneSkip.stage = 0;
    stoneSkip.timer = 0.0f;
    stoneSkip.throwsLeft = (uint8_t)(2 + (esp_random() % 2)); // 2-3 skipping stones!

    ResidentEnt skipEnt;
    bool useChild = (frand() < 0.62f);
    skipEnt.style = useChild ? STYLE_CHILD : STYLE_DAD;
    skipEnt.isChild = useChild;
    skipEnt.action = RES_ACT_STONE_SKIP;
    skipEnt.scale = (useChild ? 1.26f : 1.72f) * S;
    skipEnt.doorStepX = house.x; skipEnt.insideX = house.x + 8.0f * house.scale;
    skipEnt.x = skipEnt.insideX; skipEnt.baseY = pond.cy + 7.5f * S; skipEnt.y = house.y;
    skipEnt.targetX = pond.cx + pond.rx * 1.00f;
    skipEnt.state = 0; skipEnt.exitDelay = 0.0f; skipEnt.facingLeft = true; skipEnt.faceDir = -1.0f;
    skipEnt.timer = 45.0f;
    house.residents.push_back(skipEnt);
}

void NatureScene::triggerDuckPrank() {
    if (isFamilyAwayByCar() || santa.active || isSevereWeather()) return;
    house.residents.clear();
    house.doorOpen = 0.0f;
    house.ropeActive = false;
    house.taisoActive = false;
    otsukimi.active = false;
    fishing.active = false;
    stoneSkip.active = false;

    duckPrank = DuckPrankState{};
    duckPrank.active = true;
    duckPrank.stage = 0;
    duckPrank.timer = 0.0f;
    duckPrank.throwsLeft = 2;

    ResidentEnt kid;
    kid.style = STYLE_CHILD; kid.isChild = true; kid.action = RES_ACT_DUCK_PRANK;
    kid.scale = 1.28f * S;
    kid.doorStepX = house.x; kid.insideX = house.x + 8.0f * house.scale;
    kid.x = kid.insideX; kid.baseY = pond.cy + 8.0f * S; kid.y = house.y;
    kid.targetX = pond.cx + pond.rx * 1.00f;
    kid.state = 0; kid.exitDelay = 0.0f; kid.facingLeft = true; kid.faceDir = -1.0f;
    kid.timer = 38.0f;
    house.residents.push_back(kid);
}

void NatureScene::triggerPondWatch() {
    if (isFamilyAwayByCar() || santa.active || isSevereWeather()) return;
    house.residents.clear();
    house.doorOpen = 0.0f;
    house.ropeActive = false;
    house.taisoActive = false;
    otsukimi.active = false;
    fishing.active = false;
    stoneSkip.active = false;
    duckPrank.active = false;

    ResidentStyle st = (frand() < 0.45f) ? STYLE_CHILD : ((frand() < 0.5f) ? STYLE_MOM : STYLE_DAD);
    ResidentEnt viewer;
    viewer.style = st; viewer.isChild = (st == STYLE_CHILD); viewer.action = RES_ACT_POND_WATCH;
    viewer.scale = (st == STYLE_CHILD ? 1.28f : (st == STYLE_MOM ? 1.64f : 1.74f)) * S;
    viewer.doorStepX = house.x; viewer.insideX = house.x + 8.0f * house.scale;
    viewer.x = viewer.insideX; viewer.baseY = pond.cy + 10.0f * S; viewer.y = house.y;
    viewer.targetX = pond.cx + pond.rx * 1.02f;
    viewer.state = 0; viewer.exitDelay = 0.0f; viewer.facingLeft = true; viewer.faceDir = -1.0f;
    viewer.timer = 14.0f;
    house.residents.push_back(viewer);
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

void NatureScene::triggerDogTricks() {
    if (isFamilyAwayByCar() || santa.active || isSevereWeather()) return;
    house.residents.clear();
    house.doorOpen = 0.0f;
    house.ropeActive = false;

    ResidentStyle st = (frand() < 0.40f) ? STYLE_CHILD : ((frand() < 0.5f) ? STYLE_MOM : STYLE_DAD);
    ResidentEnt trainer;
    trainer.style = st;
    trainer.isChild = (st == STYLE_CHILD);
    trainer.action = RES_ACT_DOG_TRICKS;
    trainer.scale = (st == STYLE_CHILD ? 1.28f : (st == STYLE_MOM ? 1.66f : 1.78f)) * S;
    trainer.doorStepX = house.x; trainer.insideX = house.x + 8.0f * house.scale;
    trainer.x = trainer.insideX; trainer.baseY = house.y + 30.0f * S; trainer.y = house.y;
    trainer.targetX = W * 0.65f;
    trainer.state = 0; trainer.exitDelay = 0.0f; trainer.facingLeft = true; trainer.faceDir = -1.0f;
    trainer.timer = 26.0f;
    house.residents.push_back(trainer);

    petDog.state = 7; // Owner trick training: "おすわり！" -> "おまわり！" -> "よしよし！"
    petDog.posture = 0;
    petDog.trickStage = 0;
    petDog.trickTimer = 0.0f;
    petDog.spinPhase = 0.0f;
    petDog.frisbeeActive = false;
    petDog.dogJumpY = 0.0f;
    if (sound) sound->triggerSfx(SFX_DOG_BARK, 0.75f);
}

void NatureScene::triggerDogDayActivity() {
    // Wake pet dog from nap/guard and immediately start a lively daytime activity (stroll / pond drink / sniff / zoomies)!
    if (petDog.state == 5 || petDog.state == 6 || petDog.state == 7) return;
    petDog.state = 1;
    petDog.posture = 0;
    petDog.stateTimer = 0.05f;
    petDog.friendCooldown = 0.0f;
    petDog.dayAct = 0;
    if (sound) sound->triggerSfx(SFX_DOG_BARK, 0.60f);
}

void NatureScene::spawnCuteGhost() {
    cuteGhost = CuteGhostState{};
    cuteGhost.active = true;
    cuteGhost.dir = (frand() < 0.5f) ? 1 : -1;
    cuteGhost.x = (cuteGhost.dir == 1) ? (-34.0f * S) : (W + 34.0f * S);
    cuteGhost.baseY = frand(H * 0.30f, H * 0.55f);
    cuteGhost.y = cuteGhost.baseY;
    cuteGhost.vx = cuteGhost.dir * frand(26.0f, 38.0f) * S;
    cuteGhost.bobPhase = frand(0.0f, 6.283f);
    cuteGhost.alpha = 0.0f;
    cuteGhost.life = 0.0f;
    cuteGhost.maxLife = frand(22.0f, 30.0f);
    cuteGhost.shyCovering = false;
    cuteGhost.shyTimer = frand(3.2f, 5.5f);
    cuteGhost.shyBlend = 0.0f;
    cuteGhost.gigglePhase = 0.0f;
}

void NatureScene::triggerFeedEvent(int modeOverride) {
    if (isFamilyAwayByCar() || santa.active || isSevereWeather()) return;

    // Detect whether Pigeons or Chickens/Chicks are currently on the meadow!
    float birdX = W * 0.55f, birdY = H * 0.78f;
    bool hasBirdsOrChickens = false;
    for (const auto& b : birds) {
        if (b.alive && b.species == BIRD_PIGEON && b.flightState == 2 && b.landMode == 0) {
            birdX = b.x; birdY = b.y; hasBirdsOrChickens = true; break;
        }
    }
    if (!hasBirdsOrChickens) {
        for (const auto& a : animals) {
            if (a.alive && (a.type == ANIMAL_CHICKEN || a.type == ANIMAL_CHICK) && a.actionState != 4) {
                birdX = a.x; birdY = a.y; hasBirdsOrChickens = true; break;
            }
        }
    }

    uint8_t chosenMode = 0;
    if (modeOverride == 0) chosenMode = 0;
    else if (modeOverride == 1) chosenMode = 1;
    else chosenMode = (hasBirdsOrChickens && frand() < 0.72f) ? 1 : 0;

    if (chosenMode == 1 && !hasBirdsOrChickens) {
        // Explicit debug preview: ensure friendly Pigeons + Chicken family are right on the meadow to gather & eat!
        spawnBirdSpecies(BIRD_PIGEON, 2);
        spawnAnimalFamily(ANIMAL_CHICKEN);
        birdX = W * 0.52f;
        birdY = H * 0.78f;
    }

    house.residents.clear();
    house.doorOpen = 0.0f;
    house.ropeActive = false;
    house.taisoActive = false;
    otsukimi.active = false;
    fishing.active = false;
    stoneSkip.active = false;
    duckPrank.active = false;
    bugCatch.active = false;

    feedEvent = FeedEventState{};
    feedEvent.active = true;
    feedEvent.mode = chosenMode;
    feedEvent.stage = 0;
    feedEvent.timer = 0.0f;
    feedEvent.throwsLeft = (uint8_t)(3 + (esp_random() % 2));
    feedEvent.throwAnim = 0.0f;

    ResidentEnt feeder;
    float rPick = frand();
    ResidentStyle st = (rPick < 0.48f) ? STYLE_CHILD : ((rPick < 0.78f) ? STYLE_MOM : STYLE_DAD);
    feeder.style = st;
    feeder.isChild = (st == STYLE_CHILD);
    feeder.action = RES_ACT_FEEDING;
    feeder.scale = (st == STYLE_CHILD ? 1.24f : (st == STYLE_MOM ? 1.62f : 1.76f)) * S;
    feeder.doorStepX = house.x;
    feeder.insideX = house.x + 8.0f * house.scale;
    feeder.x = feeder.insideX;
    feeder.y = house.y;
    if (chosenMode == 0) {
        feeder.targetX = pond.cx + pond.rx * 1.03f;
        feeder.baseY   = pond.cy + 4.0f * S;
    } else {
        float fx = constrain(birdX + 34.0f * S, W * 0.44f, W * 0.74f);
        float fy = constrain(birdY - 2.0f * S, H * 0.73f, H * 0.82f);
        if (isPointInPondWater(fx, fy)) fx = W * 0.56f;
        feeder.targetX = fx;
        feeder.baseY   = fy;
    }
    feedEvent.feederX = feeder.targetX;
    feedEvent.feederY = feeder.baseY;
    feeder.state = 0;
    feeder.exitDelay = 0.0f;
    feeder.facingLeft = true;
    feeder.faceDir = -1.0f;
    feeder.timer = 45.0f;
    house.residents.push_back(feeder);
}

void NatureScene::triggerBugCatching(int modeOverride) {
    if (isFamilyAwayByCar() || santa.active || isSevereWeather()) return;

    bool nightTreeMode = (modeOverride == 1) ? true
                       : ((modeOverride == 0) ? false
                       : (activeSeason == SEASON_SUMMER));

    // Find matching live insect (or spawn one if explicitly triggered via debug button!)
    int targetIdx = -1;
    for (size_t i = 0; i < insects.size(); ++i) {
        if (!insects[i].alive) continue;
        if (nightTreeMode && (insects[i].type == INSECT_BEETLE || insects[i].type == INSECT_STAG)) {
            targetIdx = (int)i;
            break;
        }
        if (!nightTreeMode && insects[i].type == INSECT_BUTTERFLY &&
            insects[i].x > W * 0.34f && insects[i].x < W * 0.92f) {
            targetIdx = (int)i;
            break;
        }
    }
    if (targetIdx < 0) {
        if (modeOverride < 0) return; // Natural auto-trigger strictly requires an existing seasonal bug!
        spawnInsect(nightTreeMode ? (frand() < 0.55f ? INSECT_BEETLE : INSECT_STAG) : INSECT_BUTTERFLY);
        if (!insects.empty()) {
            targetIdx = (int)insects.size() - 1;
            if (!nightTreeMode) {
                // Place freshly spawned debug butterfly right over the sunny central meadow!
                insects[targetIdx].x = W * 0.52f;
                insects[targetIdx].y = H * 0.72f;
                insects[targetIdx].baseY = H * 0.72f;
                insects[targetIdx].vx = 24.0f * S;
            } else {
                // Place freshly spawned debug beetle/stag clearly on the lower-mid tree trunk!
                insects[targetIdx].x = (treeTrunkX > 10.0f ? treeTrunkX : W * 0.90f) + frand(-4.0f, 4.0f) * S;
                insects[targetIdx].y = H * 0.61f;
                insects[targetIdx].baseY = H * 0.61f;
            }
        }
    }
    if (targetIdx < 0) return;

    house.residents.clear();
    house.doorOpen = 0.0f;
    house.ropeActive = false;
    house.taisoActive = false;
    otsukimi.active = false;
    fishing.active = false;
    stoneSkip.active = false;
    duckPrank.active = false;
    feedEvent.active = false;

    bugCatch = BugCatchState{};
    bugCatch.active = true;
    bugCatch.isNightTreeMode = nightTreeMode;
    bugCatch.stage = 0;
    bugCatch.timer = 0.0f;
    bugCatch.swingProg = 0.0f;
    bugCatch.targetInsectIdx = targetIdx;
    bugCatch.caughtType = insects[targetIdx].type;
    bugCatch.caughtColorIdx = insects[targetIdx].colorIdx;
    bugCatch.caughtSuccess = false;
    bugCatch.releasedButterfly = false;
    bugCatch.bugX = insects[targetIdx].x;
    bugCatch.bugY = insects[targetIdx].y;

    ResidentEnt catcher;
    catcher.style = STYLE_CHILD;
    catcher.isChild = true;
    catcher.action = RES_ACT_BUG_CATCH;
    catcher.scale = 1.26f * S;
    catcher.doorStepX = house.x;
    catcher.insideX = house.x + 8.0f * house.scale;
    catcher.x = catcher.insideX;
    catcher.y = house.y;
    if (nightTreeMode) {
        float tx = (treeTrunkX > 10.0f ? treeTrunkX : W * 0.90f) - 24.0f * S;
        catcher.targetX = constrain(tx, W * 0.66f, W * 0.90f);
        catcher.baseY   = (treeTrunkBotY > 10.0f ? treeTrunkBotY : H * 0.76f) + 6.0f * S;
    } else {
        catcher.targetX = constrain(insects[targetIdx].x - 22.0f * S, W * 0.39f, W * 0.86f);
        catcher.baseY   = H * 0.77f;
    }
    catcher.state = 0;
    catcher.exitDelay = 0.0f;
    catcher.facingLeft = (catcher.targetX < house.x);
    catcher.faceDir = catcher.facingLeft ? -1.0f : 1.0f;
    catcher.timer = 45.0f;
    house.residents.push_back(catcher);
}

bool NatureScene::summonHumanForCatDoor(bool forExit) {
    if (isFamilyAwayByCar() || santa.active || !house.residents.empty()) return false;
    if (!forExit) {
        // Realistic household distractions: humans DO NOT hear or answer the cat's soft meow
        // while watching TV, eating breakfast/lunch/dinner, hosting visitors, sleeping, or busy outside!
        bool isSleeping = (currentHourFloat >= 22.0f || currentHourFloat < 5.5f) &&
                          !house.christmasMorningActive && !carEvent.visitorInside;
        bool isMealtime = (currentHourFloat >= 7.0f && currentHourFloat < 8.0f) ||
                          (currentHourFloat >= 12.0f && currentHourFloat < 13.0f) ||
                          (currentHourFloat >= 18.5f && currentHourFloat < 19.75f);
        bool tvDistracted = house.tvPowerOn || (house.tvRemoteState != 0);
        if (isSleeping || isMealtime || tvDistracted || carEvent.visitorInside ||
            house.balconyActive || heliLanding.active) {
            return false;
        }
    }

    // Choose a free adult indoors (prefer someone already on 1F who hears the doorstep meow clearly!)
    auto is1F = [](int8_t rm) { return (rm == 1 || rm == 2); };
    int8_t momRm = house.indoor[STYLE_MOM].curRoom;
    int8_t dadRm = house.indoor[STYLE_DAD].curRoom;
    bool momBalc = house.balconyActive && (house.balconyStyle == STYLE_MOM);
    bool dadBalc = house.balconyActive && (house.balconyStyle == STYLE_DAD);

    ResidentStyle chosen = STYLE_MOM;
    bool mom1F = !momBalc && is1F(momRm);
    bool dad1F = !dadBalc && is1F(dadRm);
    if (mom1F && dad1F) {
        chosen = (frand() < 0.65f) ? STYLE_MOM : STYLE_DAD;
    } else if (mom1F) {
        chosen = STYLE_MOM;
    } else if (dad1F) {
        chosen = STYLE_DAD;
    } else if (!momBalc) {
        chosen = STYLE_MOM;
    } else if (!dadBalc) {
        chosen = STYLE_DAD;
    } else {
        return false;
    }

    // Match exitDelay strictly to actual indoor walking distance from current room -> hallway so the door NEVER opens
    // before the person finishes visibly walking out of their room!
    const auto& im = house.indoor[(int)chosen % 3];
    int8_t srcRoom = im.curRoom;
    float delay = 0.55f;
    if (srcRoom == 1 || srcRoom == 2) {
        float edge = (srcRoom == 1) ? 1.05f : -0.05f;
        delay = fmaxf(0.85f, fabsf(edge - im.roomX) / 0.58f + 0.45f);
    } else if (srcRoom == 3 || srcRoom == 4) {
        float edge = (srcRoom == 3) ? 1.05f : -0.05f;
        delay = fmaxf(2.10f, fabsf(edge - im.roomX) / 0.58f + 1.80f);
    }
    bool fromLeftRoom = (srcRoom == 1 || srcRoom == 3);

    ResidentEnt r;
    r.style = chosen;
    r.isChild = false;
    r.action = RES_ACT_CAT_DOOR;
    r.originRoom = srcRoom;
    r.scale = (chosen == STYLE_MOM) ? (1.62f * S) : (1.78f * S);
    // Emerge from the EXACT side of the doorway matching the room they walked from (Left room -> Left side, Right room -> Right side!)
    if (fromLeftRoom) {
        r.insideX   = house.x - 5.2f * house.scale;
        r.doorStepX = house.x - 0.5f * house.scale;
        r.facingLeft = false;
        r.faceDir = 1.0f;
    } else {
        r.insideX   = house.x + 5.8f * house.scale;
        r.doorStepX = house.x - 1.5f * house.scale;
        r.facingLeft = true;
        r.faceDir = -1.0f;
    }
    r.x = r.insideX;
    r.baseY = house.y;
    r.y = house.y;
    r.targetX = house.x - 3.5f * S;
    r.state = 0;
    r.exitDelay = delay;
    r.wantsToWave = false;
    r.timer = 8.5f;
    r.loveTimer = 0.30f;
    house.residents.push_back(r);
    return true;
}

void NatureScene::triggerPetCatToggle() {
    if (petCat.indoors) {
        if (petCat.state == 7) return;
        // Wait inside until a human actually opens the front door!
        petCat.state = 7;
        petCat.x = house.x;
        petCat.y = house.y + 0.5f * S;
        for (int tries = 0; tries < 6; ++tries) {
            float tx = frand(W * 0.34f, W * 0.88f);
            float ty = frand(H * 0.688f, H * 0.840f);
            if (!isPointInPondWater(tx, ty)) { petCat.targetX = tx; petCat.targetY = ty; break; }
        }
        petCat.stateTimer = frand(45.0f, 110.0f);
        summonHumanForCatDoor(true);
        if (sound) sound->triggerSfx(SFX_CAT_MEOW, 0.62f);
    } else if (petCat.state == 8) {
        // Already waiting outside the front door -> meow right away so user can test TV/mealtime notice behavior!
        petCat.meowCount = 0;
        petCat.meowTimer = 0.05f;
        petCat.restTimer = 0.0f;
    } else if (petCat.state != 6 && petCat.state != 9) {
        petCat.state = 6; // Walk back to front doorstep -> sit, meow & wait for a human to notice and open the door!
        petCat.targetX = house.x - 11.5f * S;
        petCat.targetY = house.y + 3.5f * S;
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
    carEvent.carX = -98.0f * S;
    carEvent.carY = house.y + 26.0f * S;
    carEvent.parkX = W * 0.452f;
    carEvent.parkY = house.y + 26.0f * S;
    carEvent.carSpeed = 0.0f;
    carEvent.carColorIdx = (uint8_t)(esp_random() % 4);
    carEvent.visitorCount = (uint8_t)(1 + (esp_random() % 2));
    carEvent.doorOpenAmt = 0.0f;
    carEvent.seatedMask = (carEvent.visitorCount >= 2) ? 0x03 : 0x01;
    carEvent.seatbeltProg = 1.0f;
    carEvent.engineRunning = true;
    carEvent.steerAngle = 0.0f;
    carEvent.carYaw = 0.0f;
    carEvent.turnScaleX = 1.0f;
    carEvent.turnProgress = 0.0f;
    carEvent.braking = false;
    for (int v = 0; v < 3; ++v) { carEvent.visitorVisible[v] = false; carEvent.visitorIsChild[v] = false; }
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
        carEvent.carX = -98.0f * S;
        carEvent.carY = house.y + 20.0f * S;
        carEvent.parkX = W * 0.568f;
        carEvent.parkY = house.y + 20.0f * S;
        carEvent.doorOpenAmt = 0.0f;
        carEvent.seatedMask = 0x07; // Dad (front), Mom (front), Child (rear seat!)
        carEvent.seatbeltProg = 1.0f;
        carEvent.engineRunning = true;
        carEvent.steerAngle = 0.0f;
        carEvent.carYaw = 0.0f;
        carEvent.turnScaleX = 1.0f;
        carEvent.turnProgress = 0.0f;
        carEvent.braking = false;
        carEvent.subTimer = 0.0f;
        return;
    }
    if (carEvent.mode != 0) return;
    house.residents.clear();
    fishing.active = false;
    stoneSkip.active = false;
    duckPrank.active = false;
    otsukimi.active = false;
    carEvent.mode = 4; // 3-Person Family walking out -> opening doors -> Child in rear seat -> seatbelts -> engine -> 3-point turn -> drive away!
    carEvent.subPhase = 0;
    carEvent.parkX = W * 0.568f;
    carEvent.parkY = house.y + 20.0f * S;
    carEvent.carX = carEvent.parkX;
    carEvent.carY = carEvent.parkY;
    carEvent.carDir = 1; // Parked nose-right (facing house/east), so leaving shows a realistic steering 3-point turn!
    carEvent.carSpeed = 0.0f;
    carEvent.doorOpenAmt = 0.0f;
    carEvent.seatedMask = 0;
    carEvent.seatbeltProg = 0.0f;
    carEvent.engineRunning = false;
    carEvent.steerAngle = 0.0f;
    carEvent.carYaw = 0.0f;
    carEvent.turnScaleX = 1.0f;
    carEvent.turnProgress = 0.0f;
    carEvent.braking = false;
    for (int v = 0; v < 3; ++v) carEvent.visitorVisible[v] = false;
    // Realistic multi-hour family road trip (2.0 - 4.5 real hours!)
    carEvent.stayHoursTimer = frand(7200.0f, 16200.0f);
    carEvent.subTimer = 0.0f;
}

void NatureScene::triggerHeliLanding(int rideMode) {
    if (santa.active || heliLanding.active) return;
    if (carEvent.mode == 4 || carEvent.mode == 5 || carEvent.mode == 6) return;
    // Clear active yard activities cleanly so family members never clone!
    house.residents.clear();
    house.balconyActive = false;
    house.ropeActive = false;
    house.taisoActive = false;
    fishing.active = false;
    stoneSkip.active = false;
    duckPrank.active = false;
    otsukimi.active = false;

    heliLanding = HeliLandingState{};
    heliLanding.active = true;
    heliLanding.familyRide = (rideMode == 1) ? true : ((rideMode == 0) ? false : (frand() < 0.50f));
    heliLanding.phase = 0;
    heliLanding.padX = (carEvent.mode >= 1 && carEvent.mode <= 3) ? (W * 0.365f) : (W * 0.445f);
    heliLanding.padY = house.y + 25.0f * S;
    heliLanding.x = -90.0f * S;
    heliLanding.y = H * 0.16f;
    heliLanding.dir = 1;
    heliLanding.pitch = 0.10f;
    heliLanding.rotorRpm = 1.0f;
    heliLanding.rotorPhase = 0.0f;
    heliLanding.blinkPhase = 0.0f;
    heliLanding.doorOpen = 0.0f;
    heliLanding.phaseTimer = 0.0f;
    heliLanding.colorIdx = (uint8_t)(esp_random() % 3);
    heliLanding.seatedMask = 0x01; // Pilot aboard!
    heliLanding.cooldown = 21600.0f; // 6-hour rare cooldown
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
        c.leaving = false;
        c.isSnail = (i >= 3) || (frand() < 0.42f);
        if (c.isSnail) {
            // Snails creep out gently from tall meadow grass cover along the lower/right lawn edge!
            bool fromRight = (frand() < 0.45f);
            c.dir = fromRight ? -1 : 1;
            c.x = fromRight ? frand(W * 0.72f, W * 0.84f) : frand(W * 0.46f, W * 0.68f);
            c.baseY = frand(H * 0.82f, H * 0.87f);
            c.y = c.baseY;
            c.vx = frand(2.4f, 4.0f) * S * c.dir;
            c.fadeAlpha = 0.05f;
        } else {
            // Frogs emerge naturally right from the pond shoreline with a gentle ripple & hop onto the wet bank!
            c.dir = 1;
            c.x = pond.cx + pond.rx * frand(0.66f, 0.84f);
            c.baseY = pond.cy + frand(-pond.ry * 0.15f, pond.ry * 0.55f);
            c.y = c.baseY;
            c.vx = frand(15.0f, 22.0f) * S;
            c.hopPhase = 0.01f; // Immediate lively hop up onto the bank!
            c.fadeAlpha = 0.15f;
            spawnPondRipple(c.x, c.y, 11.0f * S, 1.8f);
        }
        c.hopTimer = frand(1.2f, 3.2f);
        c.life = 0.0f;
        c.maxLife = forceNow ? frand(38.0f, 58.0f) : frand(45.0f, 80.0f);
        c.colorIdx = (uint8_t)(esp_random() % 3);
        if (++spawned >= (forceNow ? 3 : 1)) break;
    }
    if (sound && spawned > 0) sound->triggerSfx(SFX_FROG_CROAK, 0.72f);
}

void NatureScene::spawnPondTurtle() {
    pond.turtle.visible = true;
    pond.turtle.state = (frand() < 0.72f) ? 1 : 3;
    bool useCenter = (frand() < 0.55f);
    pond.turtle.x = (useCenter ? pond.centerRockX : pond.rockX) + 12.0f * S;
    pond.turtle.y = (useCenter ? pond.centerRockY : pond.rockY) + 6.0f * S;
    pond.turtle.targetX = useCenter ? pond.centerRockX : pond.rockX;
    pond.turtle.timer = frand(24.0f, 48.0f);
    pond.turtle.dir = (pond.turtle.targetX >= pond.turtle.x) ? 1 : -1;
}

void NatureScene::spawnBats(int count) {
    if (count < 1) count = 1;
    if (count > 5) count = 5;
    int8_t flockDir = (frand() < 0.5f) ? 1 : -1;
    float baseAlt = frand(H * 0.16f, H * 0.38f);
    for (int i = 0; i < count && bats.size() < 6; ++i) {
        BatEnt b;
        b.alive = true;
        b.dir = flockDir;
        b.x = (flockDir == 1) ? (-24.0f * S - i * frand(24.0f, 42.0f) * S)
                              : ((float)W + 24.0f * S + i * frand(24.0f, 42.0f) * S);
        b.baseY = constrain(baseAlt + frand(-34.0f, 34.0f) * S, H * 0.10f, H * 0.46f);
        b.y = b.baseY;
        b.speed = frand(62.0f, 88.0f) * S;
        b.wingPhase = frand(0.0f, 6.283f);
        b.wingRate = frand(19.5f, 25.5f); // Fast agile bat wingbeats!
        b.dartPhase = frand(0.0f, 6.283f);
        b.scale = frand(0.88f, 1.18f) * S;
        bats.push_back(b);
    }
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

    // 2. POND & AQUATIC LIFE (Wind-linked serene ripples, flowing river, Ducks, Koi, Turtle, Frogs & Snails!)
    // Strictly incremental phases (NEVER multiplied by variable speed -> zero glitches, smooth wind coupling!)
    float windNorm = constrain(currentWindSpeed, 0.0f, 2.5f);
    pond.ripplePhase += dt * (0.35f + 0.48f * windNorm);
    if (pond.ripplePhase > 628.3185f) pond.ripplePhase -= 628.3185f;
    pond.streamFlowPhase += dt * (0.18f + 0.14f * windNorm);
    if (pond.streamFlowPhase >= 1.0f) pond.streamFlowPhase -= 1.0f;

    // 2a. Spawn & update organic expanding water ripples ("波紋") — calmer in still air, livelier in breeze/rain!
    pond.rippleSpawnTimer -= dt;
    if (pond.rippleSpawnTimer <= 0.0f) {
        float windFactor = constrain(1.0f - windNorm * 0.28f, 0.38f, 1.0f);
        pond.rippleSpawnTimer = rainy ? frand(0.32f, 0.78f) : frand(1.1f * windFactor, 2.7f * windFactor);
        for (int i = 0; i < 6; ++i) {
            if (!pond.ripples[i].active) {
                auto& rp = pond.ripples[i];
                rp.active = true;
                // Pick a random point inside the river or pond basin (occasionally near a duck or koi!)
                if (!rainy && frand() < 0.30f && pond.duckCount > 0) {
                    int di = (int)(esp_random() % pond.duckCount);
                    rp.x = pond.ducks[di].x + frand(-4.0f, 4.0f) * S;
                    rp.y = pond.ducks[di].y + frand(-1.5f, 2.0f) * S;
                } else {
                    float ang = frand(0.0f, 6.283f);
                    float rad = sqrtf(frand(0.04f, 0.72f));
                    rp.x = pond.cx + cosf(ang) * pond.rx * rad;
                    rp.y = pond.cy + sinf(ang) * pond.ry * rad;
                }
                rp.age = 0.0f;
                rp.maxAge = rainy ? frand(1.6f, 2.6f) : frand(2.6f, 4.4f) * (0.72f + 0.28f * windFactor);
                rp.maxR = frand(10.0f, 22.0f) * S;
                break;
            }
        }
    }
    for (int i = 0; i < 6; ++i) {
        auto& rp = pond.ripples[i];
        if (!rp.active) continue;
        rp.age += dt;
        // Subtle downwind drift of ripples during breeze
        rp.x -= windNorm * 1.6f * S * dt;
        if (rp.age >= rp.maxAge) rp.active = false;
    }

    // 2b. Spawn & update gentle, randomly-placed slow-breathing water light glints linked to wind!
    pond.glintSpawnTimer -= dt;
    if (pond.glintSpawnTimer <= 0.0f) {
        float gf = constrain(1.0f - windNorm * 0.24f, 0.42f, 1.0f);
        pond.glintSpawnTimer = frand(0.28f * gf, 0.65f * gf);
        for (int i = 0; i < 12; ++i) {
            if (!pond.glints[i].active) {
                auto& gl = pond.glints[i];
                gl.active = true;
                gl.isCelestial = (frand() < 0.55f);
                if (frand() < 0.28f) {
                    // Upper meandering river inlet shimmer
                    float rt = frand(0.15f, 0.92f);
                    gl.x = -4.0f * S + rt * (pond.cx - pond.rx * 0.25f) + frand(-10.0f, 10.0f) * S;
                    gl.y = (H * 0.695f) + rt * (pond.cy - H * 0.695f) + sinf(rt * 4.2f) * 8.0f * S + frand(-3.5f, 3.5f) * S;
                } else {
                    float ang = frand(0.0f, 6.283f);
                    float rad = sqrtf(frand(0.02f, 0.76f));
                    gl.x = pond.cx + cosf(ang) * pond.rx * rad;
                    gl.y = pond.cy + sinf(ang) * pond.ry * rad;
                }
                // Gentle random drift subtly biased by breeze
                gl.vx = frand(-2.8f, 3.2f) * S - windNorm * 2.2f * S;
                gl.vy = frand(-0.7f, 0.7f) * S;
                gl.age = 0.0f;
                gl.maxAge = frand(2.4f, 4.8f) * (0.72f + 0.28f * gf);
                gl.halfW = frand(3.5f, 11.5f) * S;
                break;
            }
        }
    }
    for (int i = 0; i < 12; ++i) {
        auto& gl = pond.glints[i];
        if (!gl.active) continue;
        gl.age += dt;
        gl.x += gl.vx * dt;
        gl.y += gl.vy * dt;
        if (gl.age >= gl.maxAge) gl.active = false;
    }

    // 2c. RAINING WATER-DROPLET SPLASH CROWNS & BOUNCING DROPLETS (pond, river, puddles, roof & meadow!)
    if (rainy) {
        float intensity = (weather == WEATHER_DRIZZLE) ? 0.62f
                        : ((weather == WEATHER_THUNDERSTORM || weather == WEATHER_TYPHOON) ? 1.32f : 1.0f);
        float interval = (weather == WEATHER_DRIZZLE) ? 0.095f
                       : ((weather == WEATHER_THUNDERSTORM || weather == WEATHER_TYPHOON) ? 0.024f : 0.045f);
        pond.rainSplashTimer -= dt;
        int burst = 0;
        while (pond.rainSplashTimer <= 0.0f && burst < 3) {
            pond.rainSplashTimer += interval * frand(0.65f, 1.35f);
            ++burst;
            for (int i = 0; i < 24; ++i) {
                if (pond.rainSplashes[i].active) continue;
                auto& sp = pond.rainSplashes[i];
                sp.active = true;
                sp.age = 0.0f;
                sp.maxAge = frand(0.24f, 0.42f);
                sp.strength = intensity * frand(0.75f, 1.25f);
                float roll = frand();
                if (roll < 0.44f) {
                    // Splash directly on the pond or meandering river surface!
                    sp.onWater = true;
                    if (frand() < 0.28f) {
                        float rt = frand(0.08f, 0.88f);
                        float ease = rt * rt * (3.0f - 2.0f * rt);
                        sp.x = -24.0f * S + rt * (pond.cx + 24.0f * S) + frand(-10.0f, 10.0f) * S;
                        sp.y = (H * 0.658f) + ease * (pond.cy - H * 0.658f) + sinf(rt * 4.2f) * 9.0f * S + frand(-4.0f, 4.0f) * S;
                    } else {
                        float ang = frand(0.0f, 6.283f);
                        float rad = sqrtf(frand(0.02f, 0.86f));
                        sp.x = pond.cx + cosf(ang) * pond.rx * rad;
                        sp.y = pond.cy + sinf(ang) * pond.ry * rad;
                    }
                } else if (roll < 0.62f) {
                    // Splash bouncing cleanly off the house roof slopes!
                    sp.onWater = false;
                    float side = (frand() < 0.5f) ? -1.0f : 1.0f;
                    float u = frand(0.10f, 0.92f);
                    sp.x = house.x + side * u * 54.0f * house.scale;
                    sp.y = (house.y - 114.0f * house.scale) + u * 31.5f * house.scale;
                } else {
                    // Splash bouncing off meadow grass & rain puddles!
                    sp.onWater = false;
                    sp.x = frand(W * 0.05f, W * 0.95f);
                    sp.y = frand(H * 0.70f, H * 0.92f);
                }
                break;
            }
        }
    }
    for (int i = 0; i < 24; ++i) {
        auto& sp = pond.rainSplashes[i];
        if (!sp.active) continue;
        sp.age += dt;
        if (sp.age >= sp.maxAge) sp.active = false;
    }
    // Ducks swimming calmly across the pond — smoothly steering AROUND the central boulder (NEVER climbing onto the rock!)
    auto avoidCenterRock = [&](float& wx, float& wy, float prefY, float dtStep) {
        float rockRx = 25.0f * S, rockRy = 13.5f * S;
        float dx = wx - pond.centerRockX;
        float dy = wy - pond.centerRockY;
        float nx = dx / rockRx, ny = dy / rockRy;
        float d2 = nx * nx + ny * ny;
        // Look ahead slightly along X so duck starts curving smoothly BEFORE touching the rock!
        if (fabsf(dx) < rockRx * 1.45f) {
            float passSide = (prefY <= pond.centerRockY) ? -1.0f : 1.0f;
            float clearY = pond.centerRockY + passSide * (rockRy * 1.12f);
            clearY = constrain(clearY, pond.cy - pond.ry * 0.68f, pond.cy + pond.ry * 0.68f);
            wy += (clearY - wy) * fminf(1.0f, dtStep * 3.8f);
        } else {
            wy += (prefY - wy) * fminf(1.0f, dtStep * 1.4f);
        }
        // Hard elliptical push-out guarantee so a duck can NEVER overlap the central boulder!
        dx = wx - pond.centerRockX;
        dy = wy - pond.centerRockY;
        nx = dx / rockRx; ny = dy / rockRy;
        d2 = nx * nx + ny * ny;
        if (d2 < 1.02f) {
            float sideY = (dy < 0.0f) ? -1.0f : 1.0f;
            float neededY = sqrtf(fmaxf(0.0f, 1.04f - fminf(0.98f, nx * nx))) * rockRy;
            wy = pond.centerRockY + sideY * neededY;
            wy = constrain(wy, pond.cy - pond.ry * 0.72f, pond.cy + pond.ry * 0.72f);
        }
    };

    for (int i = 0; i < pond.duckCount; ++i) {
        auto& dk = pond.ducks[i];
        dk.bobPhase += dt * (dk.scareTimer > 0.0f ? 6.4f : 3.2f);
        if (dk.scareTimer > 0.0f) {
            dk.scareTimer = fmaxf(0.0f, dk.scareTimer - dt);
            dk.dipProgress = 0.0f;
            float diff = dk.targetX - dk.x;
            float spd = (dk.scareTimer > 5.0f ? 32.0f : 12.0f) * S;
            if (fabsf(diff) > 2.5f * S) {
                dk.dir = (diff >= 0.0f) ? 1 : -1;
                dk.x += dk.dir * spd * dt;
            } else if (dk.scareTimer <= 4.0f) {
                dk.targetX = dk.homeX;
            }
            avoidCenterRock(dk.x, dk.y, dk.homeY, dt);
            continue;
        }
        if (dk.dipProgress > 0.0f) {
            dk.dipProgress += dt * 0.75f;
            if (dk.dipProgress >= 1.0f) { dk.dipProgress = 0.0f; dk.dipTimer = frand(6.0f, 14.0f); }
        } else if (feedEvent.active && feedEvent.mode == 0 && feedEvent.stage >= 1) {
            // Pond Feeding active! Ducks eagerly swim straight to tossed floating pellets, eat them, and gather near the human!
            int bestP = -1;
            float bestD = 9999.0f;
            for (int pi = 0; pi < 14; ++pi) {
                const auto& fp = feedEvent.pellets[pi];
                if (!fp.active || !fp.landed || !fp.inWater) continue;
                float d2 = hypotf(fp.x - dk.x, fp.y - dk.y);
                if (d2 < bestD) { bestD = d2; bestP = pi; }
            }
            if (bestP >= 0) {
                auto& fp = feedEvent.pellets[bestP];
                float dx = fp.x - dk.x, dy = fp.y - dk.y;
                float dist = fmaxf(0.5f, hypotf(dx, dy));
                dk.dir = (dx >= 0.0f) ? 1 : -1;
                if (dist > 8.5f * S) {
                    float spd = 25.0f * S;
                    dk.x += (dx / dist) * spd * dt;
                    dk.y += (dy / dist) * spd * 0.72f * dt;
                } else {
                    // Reached pellet -> dip head & eat it happily with a floating heart and water ripple!
                    fp.active = false;
                    dk.dipProgress = 0.35f;
                    spawnPondRipple(fp.x, fp.y, 12.0f * S, 1.5f);
                    if (loveEffects.size() < 20) {
                        LoveEffectEnt lv;
                        lv.x = dk.x; lv.y = dk.y - 14.0f * S;
                        lv.age = 0.0f; lv.maxAge = 1.6f; lv.baseScale = 0.52f; lv.swayPhase = frand(0, 6.283f); lv.alive = true;
                        loveEffects.push_back(lv);
                    }
                }
            } else {
                // No pellets floating right now -> swim fondly closer toward the right shore where the human is standing!
                float bankX = pond.cx + pond.rx * (0.48f + (i & 1) * 0.14f);
                float bankY = pond.cy + ((i == 0) ? -7.0f : 9.0f) * S;
                float dx = bankX - dk.x, dy = bankY - dk.y;
                if (fabsf(dx) > 4.0f * S) {
                    dk.dir = (dx >= 0.0f) ? 1 : -1;
                    dk.x += dk.dir * 16.5f * S * dt;
                } else {
                    dk.dir = 1; // Look warmly right toward the feeder on the shore!
                }
                dk.y += (bankY - dk.y) * fminf(1.0f, dt * 1.6f);
            }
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
        avoidCenterRock(dk.x, dk.y, (feedEvent.active && feedEvent.mode == 0 && feedEvent.stage >= 1) ? dk.y : dk.homeY, dt);
    }

    // Koi fish gliding smoothly beneath translucent pond surface (also dart eagerly toward tossed feed pellets & gather near human!)
    for (int k = 0; k < 4; ++k) {
        auto& koi = pond.kois[k];
        koi.swimPhase += dt * ((feedEvent.active && feedEvent.mode == 0) ? 9.5f : 5.8f);
        if (feedEvent.active && feedEvent.mode == 0 && feedEvent.stage >= 1) {
            int bestP = -1;
            float bestD = 9999.0f;
            for (int pi = 0; pi < 14; ++pi) {
                const auto& fp = feedEvent.pellets[pi];
                if (!fp.active || !fp.landed || !fp.inWater) continue;
                float d2 = hypotf(fp.x - koi.x, fp.y - koi.y);
                if (d2 < bestD) { bestD = d2; bestP = pi; }
            }
            float goalX = pond.cx + pond.rx * (0.42f + (k % 2) * 0.16f);
            float goalY = pond.cy + ((k - 1.5f) * 6.5f) * S;
            if (bestP >= 0) {
                goalX = feedEvent.pellets[bestP].x;
                goalY = feedEvent.pellets[bestP].y;
            }
            float dx = goalX - koi.x, dy = goalY - koi.y;
            float dist = fmaxf(0.5f, hypotf(dx, dy));
            float spd = (bestP >= 0 ? 26.0f : 18.0f) * S;
            koi.vx += ((dx / dist) * spd - koi.vx) * fminf(1.0f, dt * 4.5f);
            koi.vy += ((dy / dist) * spd - koi.vy) * fminf(1.0f, dt * 4.5f);
            if (bestP >= 0 && dist < 8.0f * S) {
                // Koi nibbles & eats floating pellet with a crisp surface ripple!
                feedEvent.pellets[bestP].active = false;
                spawnPondRipple(goalX, goalY, 13.0f * S, 1.5f);
            }
        }
        koi.x += koi.vx * dt;
        koi.y += koi.vy * dt;
        // Gently steer koi around the central pond boulder
        float kdx = koi.x - pond.centerRockX, kdy = koi.y - pond.centerRockY;
        float knx = kdx / (19.0f * S), kny = kdy / (10.0f * S);
        if (knx * knx + kny * kny < 1.0f) {
            float klen = fmaxf(0.5f, sqrtf(kdx * kdx + kdy * kdy));
            koi.vx += (kdx / klen) * 24.0f * S * dt;
            koi.vy += (kdy / klen) * 14.0f * S * dt;
        }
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
        } else if (tu.state == 1) { // Climbing onto either bank rock OR large central pond rock!
            float rxGoal = (fabsf(tu.targetX - pond.centerRockX) < fabsf(tu.targetX - pond.rockX)) ? pond.centerRockX : pond.rockX;
            float ryGoal = (rxGoal == pond.centerRockX) ? (pond.centerRockY - 4.2f * S) : (pond.rockY - 2.0f * S);
            tu.dir = (rxGoal >= tu.x) ? 1 : -1;
            tu.x += (rxGoal - tu.x) * fminf(1.0f, dt * 1.2f);
            tu.y += (ryGoal - tu.y) * fminf(1.0f, dt * 1.2f);
            if (fabsf(tu.x - rxGoal) < 1.8f * S && fabsf(tu.y - ryGoal) < 1.8f * S) {
                tu.x = rxGoal; tu.y = ryGoal;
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
        // NEVER pop-vanish mid-lawn! Transition smoothly into natural departure (frog hops back into pond; snail crawls into tall grass!)
        if (!c.leaving && (c.life >= c.maxLife || (!rainy && c.life > 28.0f))) {
            c.leaving = true;
        }
        if (!c.leaving) {
            c.fadeAlpha = fminf(1.0f, c.fadeAlpha + dt * 1.4f);
        }

        if (c.isSnail) {
            if (c.leaving) {
                // Snail crawls gently down into the deep foreground meadow grass & softly tucks away!
                float spd = fmaxf(3.0f * S, fabsf(c.vx));
                c.x += c.dir * spd * 0.65f * dt;
                c.baseY += spd * 0.85f * dt;
                c.y = c.baseY;
                if (c.baseY >= H * 0.875f || c.x < -12.0f * S || c.x > W + 12.0f * S) {
                    c.fadeAlpha = fmaxf(0.0f, c.fadeAlpha - dt * 0.95f);
                    if (c.fadeAlpha <= 0.02f) { c.alive = false; continue; }
                }
            } else {
                // Slow gentle snail crawl along the damp lawn
                c.x += c.vx * dt;
                if (c.x < W * 0.32f || c.x > W * 0.84f) { c.vx = -c.vx; c.dir = -c.dir; }
            }
        } else {
            // Cute hopping frog!
            if (c.hopPhase > 0.0f) {
                c.hopPhase += dt * 2.8f;
                c.x += c.vx * dt;
                if (c.leaving) {
                    // Aim smoothly back toward the pond waterline!
                    float dyPond = (pond.cy + pond.ry * 0.15f) - c.baseY;
                    c.baseY += constrain(dyPond * 1.4f, -14.0f * S, 14.0f * S) * dt;
                }
                c.y = c.baseY - sinf(fminf(1.0f, c.hopPhase) * 3.1415926f) * 8.5f * S;
                if (c.hopPhase >= 1.0f) {
                    c.hopPhase = 0.0f;
                    c.y = c.baseY;
                    if (c.leaving && isPointInPondWater(c.x, c.y)) {
                        // Plopped cleanly back into the pond with ripple & real water plop!
                        spawnPondRipple(c.x, c.y, 13.0f * S, 2.0f);
                        if (sound) sound->triggerSfx(SFX_BOBBER_PLOP, 0.52f);
                        c.alive = false;
                        continue;
                    }
                    c.hopTimer = c.leaving ? frand(0.35f, 0.70f) : frand(1.4f, 3.8f);
                    if (!c.leaving && frand() < 0.25f && sound) sound->triggerSfx(SFX_FROG_CROAK, 0.45f);
                }
            } else {
                c.hopTimer -= dt;
                if (c.hopTimer <= 0.0f) {
                    if (c.leaving) {
                        float targetX = pond.cx + pond.rx * 0.25f;
                        c.dir = (targetX >= c.x) ? 1 : -1;
                        c.vx = (float)c.dir * frand(18.0f, 24.0f) * S;
                    } else {
                        if (c.x < pond.cx + pond.rx * 0.78f) { c.dir = 1; c.vx = fabsf(c.vx); }
                        if (c.x > W * 0.62f)                 { c.dir = -1; c.vx = -fabsf(c.vx); }
                    }
                    c.hopPhase = 0.01f;
                }
            }
        }
    }

    // 3. REALISTIC MULTI-STAGE POND FISHING (SOLO OR PARENT+CHILD + SITUATIONAL CELEBRATION OR DISAPPOINTED RETURN!)
    if (fishing.active) {
        if (fishing.rippleT > 0.0f) fishing.rippleT = fmaxf(0.0f, fishing.rippleT - dt * 1.15f);
        if (fishing.lookBackTimer > 0.0f) fishing.lookBackTimer = fmaxf(0.0f, fishing.lookBackTimer - dt);
        ResidentEnt* angler = nullptr;
        ResidentEnt* childEnt = nullptr;
        ResidentEnt* momEnt = nullptr;
        for (auto& r : house.residents) {
            if (!r.alive || r.action != RES_ACT_FISHING) continue;
            if (r.style == fishing.leadStyle) angler = &r;
            else if (fishing.withChild && r.style == fishing.partnerStyle) childEnt = &r;
            else if (r.style == fishing.greeterStyle) momEnt = &r;
        }
        // Continuous zero-teleportation fishing bucket physics across EVERY stage (walking to pond, setting down, fishing, picking up, showcase, returning home)!
        if (angler && fishing.stage != 12) {
            float sc = angler->scale;
            float sway = sinf(angler->animCycle) * 1.35f * sc * angler->walkBlend;
            float walkBob = fabsf(sinf(angler->animCycle)) * 0.9f * sc * angler->walkBlend;
            float carryX = angler->x - angler->faceDir * 4.4f * sc + sway;
            float carryY = angler->y - 1.8f * S - walkBob;
            if (fishing.stage == 0) {
                // Walking TO the pond: Dad carries the bucket continuously from the moment he steps out the doorway!
                fishing.bucketX = carryX;
                fishing.bucketY = carryY;
                fishing.bucketCarryBlend = 1.0f;
            } else if (fishing.stage == 9 || fishing.stage == 11) {
                // Smoothly picking up bucket & carrying it to showcase / back into the house!
                fishing.bucketCarryBlend = fminf(1.0f, fishing.bucketCarryBlend + dt * 3.8f);
                float rate = (fishing.bucketCarryBlend > 0.85f) ? 24.0f : 11.0f;
                float k = fminf(1.0f, dt * rate);
                fishing.bucketX += (carryX - fishing.bucketX) * k;
                fishing.bucketY += (carryY - fishing.bucketY) * k;
            } else if (fishing.stage == 10) {
                // Smoothly setting bucket down beside Dad's feet during Family Catch Showcase!
                fishing.bucketCarryBlend = fmaxf(0.0f, fishing.bucketCarryBlend - dt * 3.6f);
                float restX = angler->x - 10.5f * S;
                float restY = angler->baseY + 1.5f * S;
                float k = fminf(1.0f, dt * 8.5f);
                fishing.bucketX += (restX - fishing.bucketX) * k;
                fishing.bucketY += (restY - fishing.bucketY) * k;
            } else {
                // Stages 1..8 & 13 (at pond bank): smoothly lower bucket from Dad's hand onto the grass bank (ZERO pop-in!)
                fishing.bucketCarryBlend = fmaxf(0.0f, fishing.bucketCarryBlend - dt * 3.2f);
                float restX = angler->x + 9.2f * S;
                float restY = angler->baseY + 1.5f * S;
                float k = fminf(1.0f, dt * 7.5f);
                fishing.bucketX += (restX - fishing.bucketX) * k;
                fishing.bucketY += (restY - fishing.bucketY) * k;
            }
        }
        if (fishing.stage == 12) {
            // Stage 12: Celebrating the catch INSIDE the house (visible right through the lit 1F Left window!)
            fishing.timer += dt;
            fishing.fishWiggle += dt * 12.0f;
            fishing.indoorCelebrateTimer -= dt;
            house.isLightsOn = true;
            house.silhouetteTimer = fmaxf(house.silhouetteTimer, 6.0f);
            // Keep Lead Angler, Greeter & (if joined) Partner cozily gathered in 1F Left dining/living room!
            house.indoor[fishing.leadStyle].curRoom = 1;    house.indoor[fishing.leadStyle].isWalking = false;    house.indoor[fishing.leadStyle].travelTimer = 0.0f;
            house.indoor[fishing.greeterStyle].curRoom = 1; house.indoor[fishing.greeterStyle].isWalking = false; house.indoor[fishing.greeterStyle].travelTimer = 0.0f;
            if (fishing.withChild) {
                house.indoor[fishing.partnerStyle].curRoom = 1; house.indoor[fishing.partnerStyle].isWalking = false; house.indoor[fishing.partnerStyle].travelTimer = 0.0f;
            }
            if (fishing.indoorCelebrateTimer <= 0.0f) {
                fishing.active = false;
            }
        } else if (!angler) {
            if (fishing.stage == 9 && fishing.fishInBucket > 0 && fishing.celebrateMode == 1) {
                // Mode 1 (Inside House): Angler(s) just stepped indoors -> celebrate together inside 1F Left window!
                fishing.stage = 12;
                fishing.timer = 0.0f;
                fishing.indoorCelebrateTimer = 6.2f;
                fishing.fishWiggle = 0.0f;
                house.isLightsOn = true;
                house.silhouetteTimer = fmaxf(house.silhouetteTimer, 10.0f);
                house.indoor[fishing.leadStyle].curRoom = 1;    house.indoor[fishing.leadStyle].roomX = 0.34f;    house.indoor[fishing.leadStyle].isWalking = false;    house.indoor[fishing.leadStyle].travelTimer = 0.0f;
                house.indoor[fishing.greeterStyle].curRoom = 1; house.indoor[fishing.greeterStyle].roomX = 0.72f; house.indoor[fishing.greeterStyle].isWalking = false; house.indoor[fishing.greeterStyle].travelTimer = 0.0f;
                if (fishing.withChild) {
                    house.indoor[fishing.partnerStyle].curRoom = 1; house.indoor[fishing.partnerStyle].roomX = 0.52f; house.indoor[fishing.partnerStyle].isWalking = false; house.indoor[fishing.partnerStyle].travelTimer = 0.0f;
                }
                if (sound) sound->triggerSfx(SFX_TAG_POP, 0.78f);
            } else {
                fishing.active = false;
            }
        } else if (fishing.stage == 13) {
            // Stage 13: Caught NOTHING ("ボウズ…") — slumped shoulders & sighing at the empty bucket on the bank! (2.8s)
            fishing.timer += dt;
            angler->facingLeft = true;
            angler->timer = fmaxf(angler->timer, 4.0f);
            if (childEnt && childEnt->state == 4) {
                childEnt->facingLeft = true;
                childEnt->timer = fmaxf(childEnt->timer, 4.0f);
            }
            if (fishing.timer >= 2.8f) {
                // Reluctantly pick up empty bucket & drooping rod and trudge slowly back home!
                fishing.stage = 9;
                fishing.timer = 0.0f;
                angler->wantsToWave = false;
                angler->timer = 0.0f;
                if (childEnt) {
                    childEnt->wantsToWave = false;
                    childEnt->timer = 0.0f;
                }
            }
        } else if (fishing.stage == 9) {
            // Context-aware transition based on catch & celebration venue!
            if (fishing.fishInBucket > 0 && (fishing.celebrateMode == 0 || fishing.celebrateMode == 2)) {
                if (childEnt && childEnt->state == 4) childEnt->timer = fmaxf(childEnt->timer, 3.0f);
                if (angler->state == 4) {
                    angler->timer = fmaxf(angler->timer, 3.0f);
                    angler->facingLeft = false;
                }
                // Mode 0 (Front Doorway / Porch): spawn Greeter (Mom/Dad/Child) at the doorway ONLY once angler approaches the porch!
                if (fishing.celebrateMode == 0 && !fishing.momCalled &&
                    (angler->state == 4 || fabsf(angler->x - angler->targetX) < 20.0f * S)) {
                    fishing.momCalled = true;
                    ResidentEnt greeter;
                    greeter.style = fishing.greeterStyle;
                    greeter.isChild = (fishing.greeterStyle == STYLE_CHILD);
                    greeter.action = RES_ACT_FISHING;
                    greeter.scale = (fishing.greeterStyle == STYLE_DAD ? 1.72f : (fishing.greeterStyle == STYLE_MOM ? 1.62f : 1.24f)) * S;
                    greeter.doorStepX = house.x; greeter.insideX = house.x + 8.0f * house.scale;
                    greeter.x = greeter.insideX; greeter.baseY = house.y + 0.5f * S; greeter.y = house.y;
                    greeter.targetX = house.x + 1.0f * S; // Stands right at the open front doorway (玄関)!
                    greeter.state = 0; greeter.exitDelay = 0.10f; greeter.facingLeft = true; greeter.faceDir = -1.0f;
                    greeter.wantsToWave = false;
                    greeter.timer = 30.0f;
                    house.residents.push_back(greeter);
                }
                if (momEnt && momEnt->state == 4) {
                    momEnt->timer = fmaxf(momEnt->timer, 3.0f);
                    momEnt->facingLeft = true;
                }
                if (angler->state == 4 && momEnt && momEnt->state == 4 && (!childEnt || childEnt->state == 4)) {
                    fishing.stage = 10;
                    fishing.timer = 0.0f;
                    fishing.fishWiggle = 0.0f;
                    if (sound) sound->triggerSfx(SFX_TAG_POP, 0.78f);
                }
            } else {
                // Mode 1 (Indoor celebration) OR Disappointed empty-handed return -> walk straight home!
                angler->timer = 0.0f;
                if (childEnt) childEnt->timer = 0.0f;
            }
        } else if (fishing.stage == 10) {
            // Stage 10: Family Catch Showcase — either right at the Front Doorway (Mode 0) or in the Yard (Mode 2)!
            fishing.timer += dt;
            fishing.fishWiggle += dt * 14.0f;
            angler->facingLeft = false;
            angler->timer = fmaxf(angler->timer, 2.0f);
            if (momEnt) {
                momEnt->facingLeft = true;
                momEnt->timer = fmaxf(momEnt->timer, 2.0f);
            }
            if (childEnt) {
                childEnt->facingLeft = false;
                childEnt->timer = fmaxf(childEnt->timer, 2.0f);
                childEnt->y = childEnt->baseY - fabsf(sinf(fishing.timer * 7.2f)) * 5.8f * S;
            }
            if (fishing.timer >= 4.6f) {
                if (childEnt) childEnt->y = childEnt->baseY;
                fishing.stage = 11; // All walk happily into the house together!
                fishing.timer = 0.0f;
                for (auto& r : house.residents) {
                    if (r.alive && r.action == RES_ACT_FISHING) {
                        r.wantsToWave = false;
                        r.timer = 0.0f;
                    }
                }
            }
        } else if (fishing.stage == 11) {
            for (auto& r : house.residents) {
                if (r.alive && r.action == RES_ACT_FISHING) r.timer = 0.0f;
            }
        } else if (angler->state == 4) {
            angler->facingLeft = true;
            angler->timer = fmaxf(angler->timer, 3.0f);
            if (childEnt && childEnt->state == 4) {
                childEnt->facingLeft = true;
                childEnt->timer = fmaxf(childEnt->timer, 3.0f);
                // Child's exact rod grip & tip geometry helper so physics & rendering match 100% pixel-for-pixel!
                float csc = childEnt->scale;
                float cshX = childEnt->x, cshY = childEnt->y - 15.6f * csc;
                auto getChildRodTip = [&](float rAng, float& outHx, float& outHy, float& outTx, float& outTy) {
                    outHx = cshX - 1.0f * csc + sinf(rAng) * 3.2f * csc;
                    outHy = cshY + 1.4f * csc - cosf(rAng) * 2.2f * csc;
                    float rodLen = (fishing.partnerStyle == STYLE_CHILD) ? (23.0f * S) : (31.0f * S);
                    outTx = outHx + sinf(rAng) * rodLen;
                    outTy = outHy - cosf(rAng) * rodLen;
                };
                auto smooth01 = [](float u) { u = constrain(u, 0.0f, 1.0f); return u * u * (3.0f - 2.0f * u); };

                // Child has their OWN independent real-physics backswing -> ballistic cast -> water inertia -> backward pull reel-in!
                fishing.childTimer += dt;
                if (fishing.childStage == 0) {
                    fishing.childStage = 1;
                    fishing.childTimer = 0.0f;
                    fishing.childHoldDuration = frand(8.8f, 13.5f);
                    fishing.childBiteChecked = false;
                    fishing.childRodAng = 0.92f; // Smoothly brings rod forward from over shoulder!
                    fishing.childLineInWater = false;
                    fishing.childBobberReleased = false;
                    fishing.childBobberX = cshX - 5.2f * csc;
                    fishing.childBobberY = cshY + 1.2f * csc;
                } else if (fishing.childStage == 1) {
                    // Baiting mini-hook (~3.0s so Child casts at a different time from Dad!)
                    fishing.childRodAng += (-0.55f - fishing.childRodAng) * fminf(1.0f, dt * 8.0f);
                    fishing.childBobberX += ((cshX - 5.2f * csc) - fishing.childBobberX) * fminf(1.0f, dt * 12.0f);
                    fishing.childBobberY += ((cshY + 1.2f * csc) - fishing.childBobberY) * fminf(1.0f, dt * 12.0f);
                    if (fishing.childTimer >= 3.0f) {
                        fishing.childStage = 2;
                        fishing.childTimer = 0.0f;
                        fishing.childBobberReleased = false;
                        fishing.childSwishPlayed = false;
                        fishing.childBobberTargetX = pond.cx + frand(pond.rx * 0.24f, pond.rx * 0.56f);
                        fishing.childBobberTargetY = pond.cy + frand(pond.ry * 0.14f, pond.ry * 0.42f);
                    }
                } else if (fishing.childStage == 2) {
                    // Real 3-phase cast: Backswing (0..0.44s) -> Forward Whip (0.44..0.64s) -> Ballistic Flight to exact splashdown!
                    float t = fishing.childTimer;
                    if (t < 0.44f) {
                        float u = smooth01(t / 0.44f);
                        fishing.childRodAng = -0.55f + (+0.88f - (-0.55f)) * u; // Pull rod clearly BACK behind Child's shoulder!
                    } else if (t < 0.64f) {
                        if (!fishing.childSwishPlayed) {
                            fishing.childSwishPlayed = true;
                            if (sound) sound->triggerSfx(SFX_ROPE_SWISH, 0.56f);
                        }
                        float u = smooth01((t - 0.44f) / 0.20f);
                        fishing.childRodAng = +0.88f + (-1.12f - (+0.88f)) * u; // Brisk forward whip toward pond!
                    } else {
                        float u = smooth01((t - 0.64f) / 0.40f);
                        fishing.childRodAng = -1.12f + (-0.96f - (-1.12f)) * u; // Smooth follow-through!
                    }
                    float chx, chy, ctx, cty;
                    getChildRodTip(fishing.childRodAng, chx, chy, ctx, cty);
                    if (!fishing.childBobberReleased) {
                        // Bobber trails smoothly behind moving rod tip with real inertia until release peak (0.55s)!
                        float trailX = ctx + sinf(fishing.childRodAng) * 3.5f * S;
                        float trailY = cty + 9.5f * S;
                        fishing.childBobberX += (trailX - fishing.childBobberX) * fminf(1.0f, dt * 14.0f);
                        fishing.childBobberY += (trailY - fishing.childBobberY) * fminf(1.0f, dt * 14.0f);
                        if (t >= 0.55f) {
                            fishing.childBobberReleased = true;
                            float flightT = 0.58f;
                            float gCast = 310.0f * S;
                            fishing.childBobberVx = (fishing.childBobberTargetX - fishing.childBobberX) / flightT;
                            fishing.childBobberVy = (fishing.childBobberTargetY - fishing.childBobberY - 0.5f * gCast * flightT * flightT) / flightT;
                        }
                    } else {
                        // True parabolic ballistic flight under gravity — ZERO teleport on water contact!
                        float gCast = 310.0f * S;
                        fishing.childBobberX += fishing.childBobberVx * dt;
                        fishing.childBobberY += fishing.childBobberVy * dt;
                        fishing.childBobberVy += gCast * dt;
                        if ((fishing.childBobberVy > 0.0f && fishing.childBobberY >= fishing.childBobberTargetY) || t >= 1.55f) {
                            fishing.childBobberY = fishing.childBobberTargetY;
                            fishing.childBobberVx *= 0.26f; // Natural forward water-entry glide momentum!
                            fishing.childBobberVy = 0.0f;
                            fishing.childBobberSubmerge = 0.52f;
                            fishing.childBobberSubmergeVel = 3.0f;
                            fishing.childLineInWater = true;
                            fishing.childStage = 3;
                            fishing.childTimer = 0.0f;
                            fishing.childHoldDuration = frand(8.5f, 13.2f); // Independent per-cast patience!
                            fishing.childBiteChecked = false;
                            spawnPondRipple(fishing.childBobberX, fishing.childBobberY, 15.0f * S, 2.2f);
                            if (sound) sound->triggerSfx(SFX_BOBBER_PLOP, 0.72f);
                        }
                    }
                } else if (fishing.childStage == 3) {
                    // Bobber glides smoothly to rest under water drag & damped spring buoyancy!
                    // Child NEVER telepathically quits just because Dad finished — Child follows their OWN mind & timing!
                    fishing.childRodAng += (-0.96f - fishing.childRodAng) * fminf(1.0f, dt * 6.0f);
                    fishing.childBobberX = constrain(fishing.childBobberX + fishing.childBobberVx * dt,
                                                     pond.cx - pond.rx * 0.72f, pond.cx + pond.rx * 0.78f);
                    fishing.childBobberVx *= expf(-3.8f * dt);
                    float bAcc = -fishing.childBobberSubmerge * 28.0f - fishing.childBobberSubmergeVel * 5.2f;
                    fishing.childBobberSubmergeVel += bAcc * dt;
                    fishing.childBobberSubmerge += fishing.childBobberSubmergeVel * dt;

                    // During Child's stubborn solo hold (Stage 14 Mode 1), Child can even land a fish of their own!
                    if (fishing.stage == 14 && fishing.childNegotiateMode == 1 && !fishing.childBiteChecked && fishing.childTimer >= 5.0f) {
                        fishing.childBiteChecked = true;
                        float catchChance = (fishing.fishInBucket == 0) ? 0.52f : 0.30f;
                        if (frand() < catchChance) {
                            fishing.childStage = 6; // Child's bobber plunges — real bite!
                            fishing.childTimer = 0.0f;
                            spawnPondRipple(fishing.childBobberX, fishing.childBobberY, 20.0f * S, 2.2f);
                            if (sound) sound->triggerSfx(SFX_BOBBER_PLOP, 0.72f);
                        }
                    }
                    if (fishing.childStage == 3 && fishing.childTimer >= fishing.childHoldDuration) {
                        fishing.childStage = 5; // Child decides on their OWN timing to pull back & reel in!
                        fishing.childTimer = 0.0f;
                        fishing.childReelStartX = fishing.childBobberX;
                        fishing.childReelStartY = fishing.childBobberY;
                        spawnPondRipple(fishing.childBobberX, fishing.childBobberY, 12.0f * S, 1.5f);
                    }
                } else if (fishing.childStage == 5) {
                    // Real backward rod pull (0..0.52s) -> continuous reel-in (0.52..1.35s) -> bobber dangles cleanly at tip!
                    float t = fishing.childTimer;
                    if (t < 0.52f) {
                        float u = smooth01(t / 0.52f);
                        fishing.childRodAng = -0.96f + (+0.70f - (-0.96f)) * u; // Pull mini-rod BACK behind shoulder!
                    } else {
                        float u = smooth01((t - 0.52f) / 0.85f);
                        fishing.childRodAng = +0.70f + (-0.48f - (+0.70f)) * u;
                    }
                    float chx, chy, ctx, cty;
                    getChildRodTip(fishing.childRodAng, chx, chy, ctx, cty);
                    float rp = smooth01(t / 1.25f);
                    float restX = ctx + sinf(t * 6.5f) * (1.0f - rp * 0.6f) * 3.5f * S;
                    float restY = cty + 9.5f * S;
                    fishing.childBobberX = fishing.childReelStartX + (restX - fishing.childReelStartX) * rp;
                    fishing.childBobberY = fishing.childReelStartY + (restY - fishing.childReelStartY) * rp - sinf(rp * 3.1415926f) * 11.0f * S;
                    if (t >= 1.55f) {
                        fishing.childLineInWater = false;
                        if (fishing.stage != 14) {
                            fishing.childStage = 1; // Dad still fishing -> Child casts again on their own!
                        } else if (fishing.childNegotiateMode == 1 && fishing.childExtraCasts > 0) {
                            fishing.childExtraCasts--;
                            fishing.childStage = 1; // Child stubbornly insists on ONE MORE cast solo!
                        } else {
                            fishing.childStage = 4; // Child is genuinely satisfied / done!
                        }
                        fishing.childTimer = 0.0f;
                    }
                } else if (fishing.childStage == 6) {
                    // Child got a REAL BITE! Bobber plunges & bounces vigorously! (1.45s)
                    fishing.childRodAng = -0.84f + sinf(fishing.childTimer * 16.0f) * 0.09f;
                    fishing.childBobberSubmerge = 0.45f + 0.55f * fabsf(sinf(fishing.childTimer * 10.0f));
                    if (fishing.childTimer >= 1.45f) {
                        fishing.childStage = 7;
                        fishing.childTimer = 0.0f;
                        fishing.childLineInWater = false;
                        fishing.childCaughtFish = true;
                        fishing.childReelStartX = fishing.childBobberX;
                        fishing.childReelStartY = fishing.childBobberY;
                        fishing.childFishX = fishing.childBobberX;
                        fishing.childFishY = fishing.childBobberY;
                        fishing.caughtColorIdx = (uint8_t)(esp_random() % 4);
                        spawnPondRipple(fishing.childBobberX, fishing.childBobberY, 22.0f * S, 2.4f);
                        if (sound) sound->triggerSfx(SFX_PUDDLE_SPLASH, 0.76f);
                    }
                } else if (fishing.childStage == 7) {
                    // Child pulls mini-rod decisively BACK & reels their own caught fish continuously out of the pond! (1.70s)
                    float p = constrain(fishing.childTimer / 1.70f, 0.0f, 1.0f);
                    float ep = smooth01(p);
                    fishing.childRodAng = (p < 0.35f) ? (-0.84f + (+0.56f - (-0.84f)) * smooth01(p / 0.35f))
                                                      : (+0.56f + (+0.22f - (+0.56f)) * smooth01((p - 0.35f) / 0.65f));
                    fishing.fishWiggle += dt * 22.0f;
                    float endX = childEnt->x - 8.0f * S, endY = childEnt->y - 18.0f * S;
                    fishing.childFishX = fishing.childReelStartX + (endX - fishing.childReelStartX) * ep;
                    fishing.childFishY = fishing.childReelStartY + (endY - fishing.childReelStartY) * ep - sinf(ep * 3.1415926f) * 24.0f * S;
                    fishing.childBobberX = fishing.childFishX - 3.2f * S;
                    fishing.childBobberY = fishing.childFishY;
                    if (p >= 1.0f) {
                        fishing.childStage = 8;
                        fishing.childTimer = 0.0f;
                        if (sound) sound->triggerSfx(SFX_TAG_POP, 0.88f);
                    }
                } else if (fishing.childStage == 8) {
                    // Child & Dad jump for joy over Child's catch, then Child puts the fish smoothly into the bucket! (2.60s)
                    float t = fishing.childTimer;
                    fishing.fishWiggle += dt * 18.0f;
                    if (t < 1.45f) {
                        fishing.childRodAng += (+0.22f - fishing.childRodAng) * fminf(1.0f, dt * 8.0f);
                        childEnt->y = childEnt->baseY - fabsf(sinf(t * 8.5f)) * 6.5f * S;
                        angler->y = angler->baseY - fabsf(sinf(t * 7.2f + 0.3f)) * 5.2f * S;
                        fishing.childFishX = childEnt->x - 8.0f * S;
                        fishing.childFishY = childEnt->y - 18.0f * S;
                        fishing.childBobberX = fishing.childFishX - 3.2f * S;
                        fishing.childBobberY = fishing.childFishY;
                    } else if (t < 2.35f) {
                        childEnt->y = childEnt->baseY;
                        angler->y = angler->baseY;
                        childEnt->facingLeft = false; // Turn toward bucket to place catch in!
                        fishing.childRodAng += (-0.30f - fishing.childRodAng) * fminf(1.0f, dt * 6.0f);
                        float u = smooth01((t - 1.45f) / 0.90f);
                        float sx = childEnt->x - 6.0f * S, sy = childEnt->y - 16.0f * S;
                        float bx = fishing.bucketX, by = fishing.bucketY - 9.2f * S;
                        fishing.childFishX = sx + (bx - sx) * u;
                        fishing.childFishY = sy + (by - sy) * u - sinf(u * 3.1415926f) * 6.0f * S;
                        float chx, chy, ctx, cty;
                        getChildRodTip(fishing.childRodAng, chx, chy, ctx, cty);
                        fishing.childBobberX += (ctx - fishing.childBobberX) * fminf(1.0f, dt * 10.0f);
                        fishing.childBobberY += ((cty + 9.0f * S) - fishing.childBobberY) * fminf(1.0f, dt * 10.0f);
                    } else {
                        if (fishing.childCaughtFish) {
                            fishing.childCaughtFish = false;
                            fishing.fishInBucket++;
                            fishing.unluckyTrip = false;
                            fishing.disappointed = false;
                            if (sound) sound->triggerSfx(SFX_BOBBER_PLOP, 0.68f);
                        }
                    }
                    if (t >= 2.60f) {
                        childEnt->y = childEnt->baseY;
                        angler->y = angler->baseY;
                        fishing.childExtraCasts = 0;
                        fishing.childStage = 4; // Proudly satisfied & ready to show Mom!
                        fishing.childTimer = 0.0f;
                    }
                }
            }
            fishing.timer += dt;
            auto departPondNow = [&]() {
                fishing.childLineInWater = false;
                fishing.childStage = 4;
                if (childEnt) childEnt->y = childEnt->baseY;
                angler->y = angler->baseY;
                if (fishing.fishInBucket > 0) {
                    // Situational venue selection:
                    // - Rain / Snow / Cold / Night -> ONLY Porch Doorway (0) or Inside House (1), NEVER out in the yard!
                    // - Calm pleasant day -> varied across Porch Doorway (40%), Inside House (35%), Outside Yard (25%)!
                    bool shelteredOnly = isWetWeather() || (weather == WEATHER_SNOW) ||
                                         (getEffectiveTempC() < 10.0f) || isNightAt(currentHourFloat);
                    uint8_t mode = 0;
                    if (shelteredOnly) {
                        mode = (lastFishingCelebrateMode == 0) ? 1 : ((lastFishingCelebrateMode == 1) ? 0 : (uint8_t)(esp_random() % 2));
                    } else {
                        for (int tries = 0; tries < 4; ++tries) {
                            float rv = frand();
                            mode = (rv < 0.42f) ? 0 : ((rv < 0.77f) ? 1 : 2);
                            if (mode != lastFishingCelebrateMode) break;
                        }
                    }
                    fishing.celebrateMode = mode;
                    lastFishingCelebrateMode = mode;
                    fishing.stage = 9;
                    fishing.timer = 0.0f;

                    if (mode == 0) {
                        // Mode 0: Front Doorway / Porch (玄関のところ) — Mom greets right at the open front door!
                        fishing.showcaseX = house.x - 10.0f * S;
                        fishing.showcaseY = house.y + 1.5f * S;
                        angler->state = 3;
                        angler->targetX = house.x - 12.5f * S;
                        angler->baseY = house.y + 1.5f * S;
                        angler->timer = 30.0f;
                        if (childEnt) {
                            childEnt->state = 3;
                            childEnt->targetX = house.x - 23.0f * S;
                            childEnt->baseY = house.y + 2.5f * S;
                            childEnt->timer = 30.0f;
                        }
                    } else if (mode == 1) {
                        // Mode 1: Inside the House (部屋の中で喜ぶ) — walk straight inside, then celebrate in 1F Left room!
                        angler->wantsToWave = false;
                        angler->timer = 0.0f;
                        if (childEnt) {
                            childEnt->wantsToWave = false;
                            childEnt->timer = 0.0f;
                        }
                    } else {
                        // Mode 2: Outside on Yard (外の庭で喜ぶ) — sunny mild days only!
                        fishing.showcaseX = W * 0.56f;
                        fishing.showcaseY = house.y + 24.0f * S;
                        angler->state = 3;
                        angler->targetX = fishing.showcaseX - 11.0f * S;
                        angler->baseY = fishing.showcaseY;
                        angler->timer = 30.0f;
                        if (childEnt) {
                            childEnt->state = 3;
                            childEnt->targetX = fishing.showcaseX - 24.0f * S;
                            childEnt->baseY = fishing.showcaseY + 3.0f * S;
                            childEnt->timer = 30.0f;
                        }
                        if (!fishing.momCalled) {
                            fishing.momCalled = true;
                            ResidentEnt greeter;
                            greeter.style = fishing.greeterStyle;
                            greeter.isChild = (fishing.greeterStyle == STYLE_CHILD);
                            greeter.action = RES_ACT_FISHING;
                            greeter.scale = (fishing.greeterStyle == STYLE_DAD ? 1.72f : (fishing.greeterStyle == STYLE_MOM ? 1.62f : 1.24f)) * S;
                            greeter.doorStepX = house.x; greeter.insideX = house.x + 8.0f * house.scale;
                            greeter.x = greeter.insideX; greeter.baseY = fishing.showcaseY; greeter.y = house.y;
                            greeter.targetX = fishing.showcaseX + 12.0f * S;
                            greeter.state = 0; greeter.exitDelay = 0.35f; greeter.facingLeft = true; greeter.faceDir = -1.0f;
                            greeter.wantsToWave = false;
                            greeter.timer = 30.0f;
                            house.residents.push_back(greeter);
                        }
                    }
                } else {
                    // Caught NOTHING ("ボウズ…") -> slump & sigh disappointedly at the bank, then trudge reluctantly home!
                    fishing.disappointed = true;
                    fishing.lookBackDone = false;
                    fishing.lookBackTimer = 0.0f;
                    fishing.stage = 13;
                    fishing.timer = 0.0f;
                }
            };
            // Human parent-child wrap-up: Child NEVER telepathically reels in when Dad is ready to stop!
            auto finishFishingSession = [&]() {
                if (fishing.withChild && childEnt && childEnt->state == 4) {
                    if (!fishing.childExtraDone) {
                        fishing.childExtraDone = true;
                        float rv = frand();
                        // Mode 1 (~42%): Child insists & keeps fishing solo longer while Dad watches fondly!
                        // Mode 2 (~38%): Child begs "もっと釣りたい！" -> Dad smiles, caves in & continues too!
                        // Mode 0 (~20%): Dad waits patiently until Child finishes reeling in on their own timing!
                        if (rv < 0.42f) {
                            fishing.childNegotiateMode = 1;
                            fishing.childExtraCasts = (fishing.childStage == 3 && fishing.childTimer < 4.5f) ? 0 : 1;
                        } else if (rv < 0.80f) {
                            fishing.childNegotiateMode = 2;
                            fishing.childExtraCasts = 0;
                        } else {
                            fishing.childNegotiateMode = (fishing.childStage == 4) ? 1 : 0;
                            fishing.childExtraCasts = (fishing.childNegotiateMode == 1) ? 1 : 0;
                        }
                        fishing.stage = 14;
                        fishing.timer = 0.0f;
                        return;
                    }
                    if (fishing.childStage != 4) {
                        // Even after an extra round, Dad still waits patiently for Child to finish reeling in naturally!
                        fishing.childNegotiateMode = 0;
                        fishing.childExtraCasts = 0;
                        fishing.stage = 14;
                        fishing.timer = 0.0f;
                        return;
                    }
                }
                departPondNow();
            };
            // Exact Dad rod grip & tip helper (shared kinematics with drawFishingPropsOnly & drawResidents -> 100% locked!)
            float dsc = angler->scale;
            float dshX = angler->x, dshY = angler->y - 15.6f * dsc;
            auto getDadRodTip = [&](float rAng, float& outHx, float& outHy, float& outTx, float& outTy) {
                outHx = dshX - 1.2f * dsc + sinf(rAng) * 3.8f * dsc;
                outHy = dshY + 1.6f * dsc - cosf(rAng) * 2.4f * dsc;
                float rodLen = 33.0f * S;
                outTx = outHx + sinf(rAng) * rodLen;
                outTy = outHy - cosf(rAng) * rodLen;
            };
            auto smooth01 = [](float u) { u = constrain(u, 0.0f, 1.0f); return u * u * (3.0f - 2.0f * u); };

            switch (fishing.stage) {
                case 0: // Arrived at pond bank -> smoothly set down carried bucket & bring rod forward from shoulder to bait hook!
                    fishing.rodAng = 0.95f;
                    fishing.bobberX = dshX - 5.6f * dsc;
                    fishing.bobberY = dshY + 1.2f * dsc;
                    fishing.stage = 1; fishing.timer = 0.0f;
                    break;
                case 1: // Attaching bait to hook (2.0s) — bobber/hook rests smoothly in Dad's left hand!
                    fishing.rodAng += (-0.58f - fishing.rodAng) * fminf(1.0f, dt * 8.0f);
                    fishing.bobberX += ((dshX - 5.6f * dsc) - fishing.bobberX) * fminf(1.0f, dt * 12.0f);
                    fishing.bobberY += ((dshY + 1.2f * dsc) - fishing.bobberY) * fminf(1.0f, dt * 12.0f);
                    if (fishing.timer >= 2.0f) {
                        fishing.stage = 2; fishing.timer = 0.0f;
                        fishing.bobberReleased = false;
                        fishing.castSwishPlayed = false;
                        fishing.bobberTargetX = pond.cx + frand(-pond.rx * 0.16f, pond.rx * 0.44f);
                        fishing.bobberTargetY = pond.cy + frand(-pond.ry * 0.24f, pond.ry * 0.24f);
                    }
                    break;
                case 2: {
                    // Authentic 3-Phase Cast:
                    // (a) 0.00..0.48s Backswing Wind-Up (rod swings clearly BACK behind Dad's right shoulder!)
                    // (b) 0.48..0.68s Brisk Forward Whip Cast (swings over head toward pond, releases bobber at 0.57s!)
                    // (c) 0.57..~1.22s True Parabolic Ballistic Flight under gravity -> hits water at EXACT pixel (ZERO warp!)
                    float t = fishing.timer;
                    if (t < 0.48f) {
                        float u = smooth01(t / 0.48f);
                        fishing.rodAng = -0.58f + (+0.98f - (-0.58f)) * u; // Back behind shoulder (+56 deg)!
                    } else if (t < 0.68f) {
                        if (!fishing.castSwishPlayed) {
                            fishing.castSwishPlayed = true;
                            if (sound) sound->triggerSfx(SFX_ROPE_SWISH, 0.78f);
                        }
                        float u = smooth01((t - 0.48f) / 0.20f);
                        fishing.rodAng = +0.98f + (-1.20f - (+0.98f)) * u; // Energetic forward whip!
                    } else {
                        float u = smooth01((t - 0.68f) / 0.42f);
                        fishing.rodAng = -1.20f + (-1.00f - (-1.20f)) * u; // Smooth follow-through!
                    }
                    float hx, hy, tx, ty;
                    getDadRodTip(fishing.rodAng, hx, hy, tx, ty);
                    if (!fishing.bobberReleased) {
                        // Bobber & line trail behind the swinging rod tip with real inertia!
                        float trailX = tx + sinf(fishing.rodAng) * 5.0f * S;
                        float trailY = ty + 11.5f * S;
                        fishing.bobberX += (trailX - fishing.bobberX) * fminf(1.0f, dt * 14.0f);
                        fishing.bobberY += (trailY - fishing.bobberY) * fminf(1.0f, dt * 14.0f);
                        if (t >= 0.57f) {
                            fishing.bobberReleased = true;
                            float flightT = 0.64f;
                            float gCast = 340.0f * S;
                            fishing.bobberVx = (fishing.bobberTargetX - fishing.bobberX) / flightT;
                            fishing.bobberVy = (fishing.bobberTargetY - fishing.bobberY - 0.5f * gCast * flightT * flightT) / flightT;
                        }
                    } else {
                        // True parabolic ballistic flight under gravity — hits water at EXACT bobberX/Y with ZERO warp!
                        float gCast = 340.0f * S;
                        fishing.bobberX += fishing.bobberVx * dt;
                        fishing.bobberY += fishing.bobberVy * dt;
                        fishing.bobberVy += gCast * dt;
                        if ((fishing.bobberVy > 0.0f && fishing.bobberY >= fishing.bobberTargetY) || t >= 1.65f) {
                            fishing.bobberY = fishing.bobberTargetY;
                            fishing.bobberVx *= 0.28f; // Natural forward splashdown inertia across the water!
                            fishing.bobberVy = 0.0f;
                            fishing.bobberSubmerge = 0.58f;
                            fishing.bobberSubmergeVel = 3.4f;
                            fishing.lineInWater = true;
                            fishing.rippleT = 1.0f;
                            fishing.stage = 3; fishing.timer = 0.0f;
                            spawnPondRipple(fishing.bobberX, fishing.bobberY, 18.0f * S, 2.4f);
                            fishing.willBite = fishing.unluckyTrip ? false : (frand() < 0.78f);
                            if (sound) sound->triggerSfx(SFX_BOBBER_PLOP, 0.85f);
                        }
                    }
                    break;
                }
                case 3: // Waiting patiently — residual cast inertia smoothly damps on the pond surface! (4.8s)
                    fishing.rodAng += (-1.00f - fishing.rodAng) * fminf(1.0f, dt * 6.0f);
                    fishing.bobberX = constrain(fishing.bobberX + fishing.bobberVx * dt,
                                                pond.cx - pond.rx * 0.78f, pond.cx + pond.rx * 0.78f);
                    fishing.bobberVx *= expf(-3.6f * dt);
                    {
                        float bAcc = -fishing.bobberSubmerge * 28.0f - fishing.bobberSubmergeVel * 5.0f;
                        fishing.bobberSubmergeVel += bAcc * dt;
                        fishing.bobberSubmerge += fishing.bobberSubmergeVel * dt;
                    }
                    if (fishing.timer >= 4.8f) {
                        if (fishing.willBite) {
                            fishing.stage = 4; fishing.timer = 0.0f;
                            fishing.rippleT = 1.0f;
                            fishing.caughtColorIdx = (uint8_t)(esp_random() % 4);
                            spawnPondRipple(fishing.bobberX, fishing.bobberY, 22.0f * S, 2.2f);
                            if (sound) sound->triggerSfx(SFX_BOBBER_PLOP, 0.92f); // Plop! Bobber goes under!
                        } else {
                            // No bite this cast -> pull rod BACK behind shoulder & smoothly reel line + bobber out of water!
                            fishing.stage = 8; fishing.timer = 0.0f;
                            fishing.reelStartX = fishing.bobberX;
                            fishing.reelStartY = fishing.bobberY;
                            fishing.lineInWater = true; // Keep line visible continuously through the entire pull-up & check!
                            spawnPondRipple(fishing.bobberX, fishing.bobberY, 14.0f * S, 1.8f);
                            if (sound) sound->triggerSfx(SFX_ROPE_SWISH, 0.48f);
                        }
                    }
                    break;
                case 4: // Bite! Bobber plunges & bobs vigorously ("ポチャン！ポチャン！") (1.6s)
                    fishing.rodAng = -0.88f + sinf(fishing.timer * 15.0f) * 0.08f;
                    fishing.bobberSubmerge = 0.45f + 0.55f * fabsf(sinf(fishing.timer * 9.5f));
                    if (fishing.timer >= 1.6f) {
                        fishing.stage = 5; fishing.timer = 0.0f;
                        fishing.lineInWater = false; // Line stays tautly attached to the hooked fish — NEVER two lines!
                        fishing.fishOnHook = true;
                        fishing.fishX = fishing.bobberX;
                        fishing.fishY = fishing.bobberY;
                        fishing.reelStartX = fishing.bobberX;
                        fishing.reelStartY = fishing.bobberY;
                        fishing.rippleT = 1.0f;
                        spawnPondRipple(fishing.bobberX, fishing.bobberY, 25.0f * S, 2.6f);
                        if (sound) sound->triggerSfx(SFX_PUDDLE_SPLASH, 0.78f);
                    }
                    break;
                case 5: { // Hook-Set & Reeling! Pull rod decisively BACK over shoulder while fish arcs continuously from water! (1.85s)
                    float p = constrain(fishing.timer / 1.85f, 0.0f, 1.0f);
                    float ep = smooth01(p);
                    // Pull rod decisively back behind shoulder (+0.52 rad) then ease slightly as fish arrives!
                    float pullBack = (p < 0.35f) ? (-0.88f + (+0.52f - (-0.88f)) * smooth01(p / 0.35f))
                                                 : (+0.52f + (+0.18f - (+0.52f)) * smooth01((p - 0.35f) / 0.65f));
                    fishing.rodAng = pullBack;
                    fishing.fishWiggle += dt * 22.0f;
                    float endX = angler->x - 10.0f * S;
                    float endY = angler->y - 24.0f * S;
                    fishing.fishX = fishing.reelStartX + (endX - fishing.reelStartX) * ep;
                    fishing.fishY = fishing.reelStartY + (endY - fishing.reelStartY) * ep - sinf(ep * 3.1415926f) * 28.0f * S;
                    // Keep bobber/hook coordinates continuously synced with the reeled-in fish (NEVER left out in the pond!)
                    fishing.bobberX = fishing.fishX - 3.6f * S;
                    fishing.bobberY = fishing.fishY;
                    if (p >= 1.0f) {
                        fishing.lineInWater = false;
                        fishing.stage = 6; fishing.timer = 0.0f;
                        if (sound) sound->triggerSfx(SFX_TAG_POP, 0.85f);
                    }
                    break;
                }
                case 6: // Joyful catch celebration jump! (2.1s — Child hops happily beside Dad too!)
                    fishing.rodAng += (+0.20f - fishing.rodAng) * fminf(1.0f, dt * 8.0f);
                    fishing.fishWiggle += dt * 18.0f;
                    angler->y = angler->baseY - fabsf(sinf(fishing.timer * 7.5f)) * 7.5f * S;
                    if (childEnt && childEnt->state == 4) {
                        childEnt->y = childEnt->baseY - fabsf(sinf(fishing.timer * 8.6f + 0.4f)) * 7.0f * S;
                    }
                    fishing.fishX = angler->x - 10.0f * S;
                    fishing.fishY = angler->y - 24.0f * S;
                    fishing.bobberX = fishing.fishX - 3.6f * S;
                    fishing.bobberY = fishing.fishY;
                    if (fishing.timer >= 2.1f) {
                        angler->y = angler->baseY;
                        if (childEnt && childEnt->state == 4) childEnt->y = childEnt->baseY;
                        fishing.stage = 7; fishing.timer = 0.0f;
                    }
                    break;
                case 7: {
                    // Authentic 3-Phase Hand-to-Bucket Placement (2.35s — ZERO levitating fish & ZERO stray pond line!):
                    // (a) 0.00..0.65s: Grasp & unhook the caught fish in hand while line is still attached to its mouth!
                    // (b) 0.65..1.65s: Turn & lean toward bucket, carry fish IN HAND over bucket rim & release smoothly into water!
                    // (c) 1.65..2.35s: Splash into bucket, empty line dangles calmly by rod tip, straighten up & turn back!
                    float t = fishing.timer;
                    fishing.fishWiggle += dt * 16.0f;
                    float hx, hy, tx, ty;
                    if (t < 0.65f) {
                        fishing.rodAng += (-0.42f - fishing.rodAng) * fminf(1.0f, dt * 7.0f);
                        float u = smooth01(t / 0.65f);
                        fishing.fishX = (angler->x - 10.0f * S) + (4.8f * S) * u;
                        fishing.fishY = (angler->y - 24.0f * S) + (4.2f * S) * u;
                        fishing.bobberX = fishing.fishX - 3.6f * S;
                        fishing.bobberY = fishing.fishY;
                    } else if (t < 1.65f) {
                        angler->facingLeft = false; // Turn smoothly toward the bucket on the right!
                        fishing.rodAng += (-0.22f - fishing.rodAng) * fminf(1.0f, dt * 5.0f);
                        getDadRodTip(fishing.rodAng, hx, hy, tx, ty);
                        float dangleX = tx + sinf(t * 5.0f) * 1.4f * S;
                        float dangleY = ty + 11.5f * S;
                        fishing.bobberX += (dangleX - fishing.bobberX) * fminf(1.0f, dt * 10.0f);
                        fishing.bobberY += (dangleY - fishing.bobberY) * fminf(1.0f, dt * 10.0f);
                        float startX = angler->x - 5.2f * S, startY = angler->y - 19.8f * S;
                        float bRimX = fishing.bucketX, bRimY = fishing.bucketY - 10.6f * S;
                        if (t < 1.50f) {
                            float u = smooth01((t - 0.65f) / 0.85f);
                            fishing.fishX = startX + (bRimX - startX) * u;
                            fishing.fishY = startY + (bRimY - startY) * u - sinf(u * 3.1415926f) * 3.0f * S;
                        } else {
                            float dropU = smooth01((t - 1.50f) / 0.15f);
                            fishing.fishX = bRimX;
                            fishing.fishY = bRimY + 2.0f * S * dropU;
                        }
                    } else {
                        if (fishing.fishOnHook) {
                            fishing.fishOnHook = false;
                            fishing.fishInBucket++;
                            if (sound) sound->triggerSfx(SFX_BOBBER_PLOP, 0.65f);
                        }
                        if (t < 1.85f) angler->facingLeft = false;
                        fishing.rodAng += (-0.48f - fishing.rodAng) * fminf(1.0f, dt * 6.0f);
                        getDadRodTip(fishing.rodAng, hx, hy, tx, ty);
                        float dangleX = tx + sinf(t * 4.5f) * 1.2f * S;
                        float dangleY = ty + 11.5f * S;
                        fishing.bobberX += (dangleX - fishing.bobberX) * fminf(1.0f, dt * 12.0f);
                        fishing.bobberY += (dangleY - fishing.bobberY) * fminf(1.0f, dt * 12.0f);
                    }
                    if (t >= 2.35f) {
                        if (fishing.castsLeft > 1 && fishing.fishInBucket < 2) {
                            fishing.castsLeft--;
                            fishing.stage = 1; fishing.timer = 0.0f; // Bait & cast again (bobber is ALREADY right beside Dad!)
                        } else {
                            finishFishingSession();
                        }
                    }
                    break;
                }
                case 8: {
                    // Authentic No-Bite Pull-Up & Disappointed Check (2.55s — LINE NEVER DISAPPEARS!):
                    // (a) 0.00..0.58s: Pull rod decisively BACK behind Dad's right shoulder (+0.82 rad)!
                    // (b) 0.00..1.35s: Bobber & line continuously lift out of water & reel smoothly back to dangle under rod tip!
                    // (c) 1.35..2.55s: Rod droops gently with empty hook & bobber visibly swaying as Dad sighs disappointedly!
                    float t = fishing.timer;
                    if (t < 0.58f) {
                        float u = smooth01(t / 0.58f);
                        fishing.rodAng = -1.00f + (+0.82f - (-1.00f)) * u; // Clearly pulled BACK behind shoulder!
                    } else if (t < 1.35f) {
                        float u = smooth01((t - 0.58f) / 0.77f);
                        fishing.rodAng = +0.82f + (-0.38f - (+0.82f)) * u; // Bring rod back in front to inspect empty hook!
                    } else {
                        float u = smooth01((t - 1.35f) / 0.55f);
                        fishing.rodAng = -0.38f + (-0.64f - (-0.38f)) * u; // Disappointed droop looking at empty hook!
                    }
                    float hx, hy, tx, ty;
                    getDadRodTip(fishing.rodAng, hx, hy, tx, ty);
                    float rp = smooth01(t / 1.32f);
                    float sway = sinf(t * 6.0f) * (1.0f - constrain((t - 1.32f) / 1.2f, 0.0f, 0.75f)) * 4.2f * S;
                    float restX = tx + sway;
                    float restY = ty + 11.5f * S;
                    fishing.bobberX = fishing.reelStartX + (restX - fishing.reelStartX) * rp;
                    fishing.bobberY = fishing.reelStartY + (restY - fishing.reelStartY) * rp - sinf(rp * 3.1415926f) * 16.0f * S;
                    if (t >= 2.55f) {
                        fishing.lineInWater = false;
                        if (fishing.castsLeft > 1) {
                            fishing.castsLeft--;
                            fishing.stage = 1; fishing.timer = 0.0f;
                        } else {
                            finishFishingSession();
                        }
                    }
                    break;
                }
                case 14: {
                    // Stage 14: Human Parent-Child Pond Bank Interaction!
                    // Mode 0: Dad waits patiently with rod rested until Child naturally reels in on their own timing.
                    // Mode 1: Child insists "まだやる！" & keeps fishing solo (can even catch a fish!) while Dad watches warmly.
                    // Mode 2: Child begs "もっと釣りたい！" -> Dad ponders, smiles, caves in & casts again WITH Child!
                    if (!childEnt) { departPondNow(); break; }
                    float t = fishing.timer;
                    fishing.rodAng += (+0.38f - fishing.rodAng) * fminf(1.0f, dt * 5.0f);
                    fishing.bobberX = dshX - 5.2f * dsc;
                    fishing.bobberY = dshY + 1.2f * dsc;

                    if (fishing.childNegotiateMode == 1) {
                        // Child insists on staying longer ("まだ釣るもん！") -> keeps fishing solo while Dad watches warmly!
                        if (fishing.childStage == 4 && fishing.childExtraCasts > 0) {
                            fishing.childExtraCasts--;
                            fishing.childStage = 1;
                            fishing.childTimer = 0.0f;
                        }
                        if (t < 2.1f && fishing.childStage != 7 && fishing.childStage != 8) {
                            childEnt->y = childEnt->baseY - fabsf(sinf(t * 7.8f)) * 4.0f * S;
                        } else if (fishing.childStage != 8) {
                            childEnt->y = childEnt->baseY;
                        }
                        if (t >= 2.2f && fishing.childStage == 4 && fishing.childExtraCasts == 0) {
                            departPondNow();
                        }
                    } else if (fishing.childNegotiateMode == 2) {
                        // Child eagerly begs "もっとやろうよ！" -> Dad thinks briefly ("…") -> smiles & caves in to keep fishing too!
                        if (t < 2.3f) {
                            if (!fishing.childLineInWater) childEnt->facingLeft = false; // Looks back eagerly at Dad!
                            if (fishing.childStage != 7 && fishing.childStage != 8) {
                                childEnt->y = childEnt->baseY - fabsf(sinf(t * 8.4f)) * 5.2f * S;
                            }
                        } else if (t < 3.5f) {
                            if (fishing.childStage != 8) childEnt->y = childEnt->baseY;
                            if (!fishing.childLineInWater) childEnt->facingLeft = false;
                        } else {
                            if (fishing.childStage != 8) childEnt->y = childEnt->baseY;
                            fishing.castsLeft = 1;
                            if (fishing.unluckyTrip && frand() < 0.48f) fishing.unluckyTrip = false; // Lucky extra cast!
                            fishing.stage = 1;
                            fishing.timer = 0.0f;
                            if (fishing.childStage == 4) {
                                fishing.childStage = 1;
                                fishing.childTimer = 0.0f;
                            }
                            if (sound) sound->triggerSfx(SFX_TAG_POP, 0.72f);
                        }
                    } else {
                        // Mode 0: Dad calmly watches Child's bobber until Child naturally finishes reeling in!
                        if (fishing.childStage == 4) {
                            departPondNow();
                        }
                    }
                    break;
                }
            }
        }
    }

    // 3b. REALISTIC POND STONE SKIPPING ("水切り / 石切り" — multi-bounce physics + final "ポチャン！" splash!)
    if (stoneSkip.active) {
        if (stoneSkip.splashT > 0.0f) stoneSkip.splashT = fmaxf(0.0f, stoneSkip.splashT - dt * 1.45f);
        ResidentEnt* skipper = nullptr;
        for (auto& r : house.residents) {
            if (r.alive && r.action == RES_ACT_STONE_SKIP) { skipper = &r; break; }
        }
        if (!skipper) {
            stoneSkip.active = false;
        } else if (skipper->state == 4) {
            skipper->facingLeft = true;
            skipper->timer = fmaxf(skipper->timer, 3.0f);
            stoneSkip.timer += dt;
            switch (stoneSkip.stage) {
                case 0: // Arrived at pebble bank -> start picking up a smooth flat stone!
                    stoneSkip.stage = 1;
                    stoneSkip.timer = 0.0f;
                    break;
                case 1: // Crouching / picking a nice flat stone (1.2s)
                    if (stoneSkip.timer >= 1.2f) {
                        stoneSkip.stage = 2;
                        stoneSkip.timer = 0.0f;
                    }
                    break;
                case 2: // Side-arm wind-up & release throw -> crisp throw sound cleanly BEFORE first water plop!
                    if (stoneSkip.timer >= 0.65f) {
                        stoneSkip.stage = 3;
                        stoneSkip.timer = 0.0f;
                        stoneSkip.skipsDone = 0;
                        bool isKid = skipper->isChild;
                        float rr = frand();
                        // Realistic throw strength: Child skips 1..3 times nearby; Dad skips 2..4 times farther!
                        stoneSkip.maxSkips = isKid
                            ? ((rr < 0.30f) ? 1 : ((rr < 0.72f) ? 2 : ((rr < 0.94f) ? 3 : 4)))
                            : ((rr < 0.16f) ? 2 : ((rr < 0.58f) ? 3 : ((rr < 0.88f) ? 4 : 5)));
                        stoneSkip.stoneX = skipper->x - (isKid ? 6.5f : 8.5f) * S;
                        stoneSkip.stoneY = pond.cy + frand(-pond.ry * 0.20f, pond.ry * 0.22f);
                        stoneSkip.stoneZ = (isKid ? 11.5f : 14.0f) * S;
                        // ~0.42s initial flight arc cleanly separates the 0.18s throw swish from the first water plop!
                        stoneSkip.stoneVx = isKid ? -frand(46.0f, 60.0f) * S : -frand(68.0f, 88.0f) * S;
                        stoneSkip.stoneVy = frand(-4.5f, 4.5f) * S;
                        stoneSkip.stoneVz = (isKid ? 24.0f : 28.0f) * S;
                        stoneSkip.stoneInFlight = true;
                        if (sound) sound->triggerSfx(SFX_FRISBEE_THROW, 0.82f);
                    }
                    break;
                case 3: // Flat stone flying & skipping across the calm water surface!
                    if (stoneSkip.stoneInFlight) {
                        bool isKid = skipper->isChild;
                        stoneSkip.stoneVz -= 220.0f * S * dt;
                        stoneSkip.stoneX += stoneSkip.stoneVx * dt;
                        stoneSkip.stoneY += stoneSkip.stoneVy * dt;
                        stoneSkip.stoneZ += stoneSkip.stoneVz * dt;
                        bool inPondX = (stoneSkip.stoneX > pond.cx - pond.rx * 0.75f);
                        if (stoneSkip.stoneZ <= 0.0f) {
                            stoneSkip.stoneZ = 0.0f;
                            if (stoneSkip.skipsDone < stoneSkip.maxSkips && inPondX && fabsf(stoneSkip.stoneVx) > 22.0f * S) {
                                // Crisp water skip bounce! Expanding ripple + light spray + crisp plop!
                                stoneSkip.skipsDone++;
                                stoneSkip.stoneVx *= (isKid ? 0.73f : 0.76f);
                                stoneSkip.stoneVz = ((isKid ? 29.0f : 36.0f) - stoneSkip.skipsDone * 4.2f) * S;
                                if (stoneSkip.stoneVz < 14.0f * S) stoneSkip.stoneVz = 14.0f * S;
                                stoneSkip.splashX = stoneSkip.stoneX;
                                stoneSkip.splashY = stoneSkip.stoneY;
                                stoneSkip.splashT = 0.65f;
                                spawnPondRipple(stoneSkip.stoneX, stoneSkip.stoneY, (10.5f + stoneSkip.skipsDone * 1.6f) * S, 2.2f);
                                if (sound) sound->triggerSfx(SFX_STONE_SKIP, 0.72f + 0.05f * stoneSkip.skipsDone);
                            } else {
                                // Final "バシャ・ポチャン！" plunge into the water!
                                stoneSkip.stoneInFlight = false;
                                stoneSkip.splashX = stoneSkip.stoneX;
                                stoneSkip.splashY = stoneSkip.stoneY;
                                stoneSkip.splashT = 1.0f;
                                spawnPondRipple(stoneSkip.stoneX, stoneSkip.stoneY, 24.0f * S, 2.9f);
                                if (sound) sound->triggerSfx(SFX_PUDDLE_SPLASH, 0.85f);
                                stoneSkip.stage = 4;
                                stoneSkip.timer = 0.0f;
                            }
                        }
                    } else {
                        stoneSkip.stage = 4;
                        stoneSkip.timer = 0.0f;
                    }
                    break;
                case 4: // Watching ripples expand (happy hop + separated cheer chime 0.45s after splash if 3+ skips!)
                    if (stoneSkip.skipsDone >= 3) {
                        if (stoneSkip.timer >= 0.45f && (stoneSkip.timer - dt) < 0.45f && sound) {
                            sound->triggerSfx(SFX_TAG_POP, 0.68f);
                        }
                        skipper->y = skipper->baseY - fabsf(sinf(stoneSkip.timer * 8.0f)) * 6.5f * S;
                    }
                    if (stoneSkip.timer >= 2.2f) {
                        skipper->y = skipper->baseY;
                        if (stoneSkip.throwsLeft > 1) {
                            stoneSkip.throwsLeft--;
                            stoneSkip.stage = 1;
                            stoneSkip.timer = 0.0f;
                        } else {
                            stoneSkip.stage = 5;
                            stoneSkip.timer = 0.0f;
                            skipper->timer = 0.0f; // Walk back home!
                        }
                    }
                    break;
                case 5:
                    skipper->timer = 0.0f;
                    break;
            }
        }
    } else if (!isNight && !rainy && !isSevereWeather() && !isFamilyAwayByCar() &&
               house.residents.empty() && !santa.active && !fishing.active && !duckPrank.active &&
               currentHourFloat >= 8.5f && currentHourFloat <= 16.5f) {
        // Spontaneous occasional daytime Pond Fishing, Stone Skipping, Pond Watching, or Child Duck Prank!
        float pRoll = frand();
        if (pRoll < 0.00045f * dt) {
            triggerStoneSkipping();
        } else if (pRoll < 0.00080f * dt) {
            triggerPondFishing(-1);
        } else if (pRoll < 0.00110f * dt) {
            triggerDuckPrank();
        } else if (pRoll < 0.00145f * dt) {
            triggerPondWatch();
        }
    }

    // 3c. CHILD MISCHIEVOUSLY TOSSING A PEBBLE NEAR POND DUCKS -> DUCKS SWIM AWAY, THEN CALM DOWN & RETURN!
    if (duckPrank.active) {
        if (duckPrank.splashT > 0.0f) duckPrank.splashT = fmaxf(0.0f, duckPrank.splashT - dt * 1.4f);
        ResidentEnt* kid = nullptr;
        for (auto& r : house.residents) {
            if (r.alive && r.action == RES_ACT_DUCK_PRANK) { kid = &r; break; }
        }
        if (!kid) {
            duckPrank.active = false;
        } else if (kid->state == 4) {
            kid->facingLeft = true;
            kid->timer = fmaxf(kid->timer, 3.0f);
            duckPrank.timer += dt;
            switch (duckPrank.stage) {
                case 0:
                    duckPrank.stage = 1; duckPrank.timer = 0.0f;
                    break;
                case 1: // Child picks up a tiny pebble with a mischievous grin! (1.1s)
                    if (duckPrank.timer >= 1.1f) {
                        duckPrank.stage = 2; duckPrank.timer = 0.0f;
                    }
                    break;
                case 2: // Tossing pebble in an arc toward the nearest swimming duck! (0.55s)
                    if (duckPrank.timer >= 0.55f) {
                        duckPrank.stage = 3; duckPrank.timer = 0.0f;
                        if (sound) sound->triggerSfx(SFX_FRISBEE_THROW, 0.78f);
                        // Aim realistically within a child's natural tossing reach (near-to-mid pond, NEVER across the whole lake!)
                        float aimX = (pond.duckCount > 0) ? (pond.ducks[0].x + 12.0f * S) : (pond.cx + pond.rx * 0.35f);
                        float aimY = (pond.duckCount > 0) ? pond.ducks[0].y : pond.cy;
                        float minKidReachX = fmaxf(pond.cx + pond.rx * 0.08f, kid->x - 105.0f * S);
                        aimX = constrain(aimX, minKidReachX, pond.cx + pond.rx * 0.68f);
                        duckPrank.pebbleX = kid->x - 6.0f * S;
                        duckPrank.pebbleY = kid->y - 10.0f * S;
                        duckPrank.pebbleZ = 11.0f * S;
                        float flightT = 0.56f;
                        duckPrank.pebbleVx = (aimX - duckPrank.pebbleX) / flightT;
                        duckPrank.pebbleVy = (aimY - duckPrank.pebbleY) / flightT;
                        duckPrank.pebbleVz = (0.5f * 200.0f * S * flightT) - (duckPrank.pebbleZ / flightT);
                        duckPrank.pebbleInFlight = true;
                    }
                    break;
                case 3: // Pebble arcing through air -> "ポチャン！" splash!
                    if (duckPrank.pebbleInFlight) {
                        duckPrank.pebbleVz -= 200.0f * S * dt;
                        duckPrank.pebbleX += duckPrank.pebbleVx * dt;
                        duckPrank.pebbleY += duckPrank.pebbleVy * dt;
                        duckPrank.pebbleZ += duckPrank.pebbleVz * dt;
                        if (duckPrank.pebbleZ <= 0.0f) {
                            duckPrank.pebbleZ = 0.0f;
                            duckPrank.pebbleInFlight = false;
                            duckPrank.splashX = duckPrank.pebbleX;
                            duckPrank.splashY = duckPrank.pebbleY;
                            duckPrank.splashT = 1.0f;
                            spawnPondRipple(duckPrank.splashX, duckPrank.splashY, 24.0f * S, 2.8f);
                            if (sound) sound->triggerSfx(SFX_PUDDLE_SPLASH, 0.80f);
                            // Startle all pond ducks away from the splash spot!
                            for (int di = 0; di < pond.duckCount; ++di) {
                                auto& dk = pond.ducks[di];
                                float awayDir = (dk.x >= duckPrank.splashX) ? 1.0f : -1.0f;
                                if (fabsf(dk.x - duckPrank.splashX) < 16.0f * S) awayDir = -1.0f;
                                dk.scareTimer = 11.5f;
                                dk.targetX = constrain(duckPrank.splashX + awayDir * pond.rx * 0.62f,
                                                       pond.cx - pond.rx * 0.68f, pond.cx + pond.rx * 0.64f);
                                dk.dir = (dk.targetX >= dk.x) ? 1 : -1;
                            }
                            duckPrank.stage = 4; duckPrank.timer = 0.0f;
                        }
                    } else {
                        duckPrank.stage = 4; duckPrank.timer = 0.0f;
                    }
                    break;
                case 4: // Watching ducks scatter giggling, then toss once more or run home!
                    if (duckPrank.timer >= 2.6f) {
                        if (duckPrank.throwsLeft > 1) {
                            duckPrank.throwsLeft--;
                            duckPrank.stage = 1; duckPrank.timer = 0.0f;
                        } else {
                            duckPrank.stage = 5; duckPrank.timer = 0.0f;
                            kid->timer = 0.0f; // Run home -> ducks will calm down & swim back!
                        }
                    }
                    break;
                case 5:
                    kid->timer = 0.0f;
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
               isRealFullMoon()) {
        if (frand() < 0.0025f * dt) {
            triggerOtsukimi();
            otsukimi.debugForce = false;
        }
    }

    // 5. FAMILY PET DOG (ZERO TELEPORTATION: rich daytime repertoire — autonomous meadow walks, sniffing, pond drinking, butterfly/zoomies play, sunbathing, & realistic animal hostility/friendship!)
    {
        auto& d = petDog;
        d.actPhase += dt;
        float tailRate = (d.state == 4 || d.state == 5 || d.state == 6 || d.dayAct == 4 || d.posture == 6) ? 15.5f
                       : ((d.state == 2 || d.posture == 4) ? 9.5f : 5.8f);
        d.tailPhase += dt * tailRate;
        if (d.barkTimer > 0.0f) d.barkTimer -= dt;
        if (d.barkIconTimer > 0.0f) d.barkIconTimer -= dt;
        if (d.heartTimer > 0.0f) d.heartTimer -= dt;
        if (d.friendCooldown > 0.0f) d.friendCooldown = fmaxf(0.0f, d.friendCooldown - dt);
        if (d.rippleTimer > 0.0f) d.rippleTimer = fmaxf(0.0f, d.rippleTimer - dt);
        float prevX = d.x, prevY = d.y;

        auto pickDryYardSpot = [&](float minFrac, float maxFrac, float& ox, float& oy) {
            ox = d.homeX - 24.0f * S;
            oy = d.homeY + 8.0f * S;
            for (int tries = 0; tries < 8; ++tries) {
                float tx = frand(W * minFrac, W * maxFrac);
                float ty = frand(H * 0.695f, H * 0.848f);
                if (!isPointInPondWater(tx, ty)) { ox = tx; oy = ty; return; }
            }
        };

        auto moveDogSmooth = [&](float gx, float gy, float maxSpd, bool goingHome = false) -> bool {
            // Physically avoid parked cars, snowman, house walls & deep pond water while trotting!
            float steerY = gy;
            steerAroundGroundObstacles(d.x, d.y, steerY, dt, goingHome, false);
            float dx = gx - d.x, dy = steerY - d.y;
            float dist = sqrtf(dx * dx + dy * dy);
            if (dist < 1.5f * S) return true;
            if (fabsf(dx) > 1.2f * S) {
                float tgtDir = (dx >= 0.0f) ? 1.0f : -1.0f;
                d.faceDir += (tgtDir - d.faceDir) * fminf(1.0f, dt * 10.0f);
            }
            float step = fminf(dist, maxSpd * dt);
            d.x += (dx / dist) * step;
            d.y += (dy / dist) * step;
            return (dist <= step + 1.5f * S);
        };

        bool dogSleepTime = (currentHourFloat >= 20.5f || currentHourFloat < 6.0f) || rainy || snowy || isSevereWeather();
        if (d.state == 5) {
            // Walking happily on leash beside family member — strictly constant clamped trot speed (NEVER teleports!)
            ResidentEnt* walker = nullptr;
            for (auto& r : house.residents) {
                if (r.alive && r.action == RES_ACT_DOG_WALK) { walker = &r; break; }
            }
            if (!walker) {
                d.state = 1; d.posture = 1; d.targetX = d.homeX - 24.0f * S; d.targetY = d.homeY + 6.0f * S;
            } else if (walker->isVisible) {
                d.posture = 0;
                float leadOff = (walker->facingLeft ? -22.0f : 22.0f) * S;
                float gx = walker->x + leadOff;
                float gy = walker->y + 3.0f * S;
                bool arrived = moveDogSmooth(gx, gy, 56.0f * S);
                if (arrived) {
                    d.faceDir += ((walker->facingLeft ? -1.0f : 1.0f) - d.faceDir) * fminf(1.0f, dt * 8.0f);
                }
            }
        } else if (d.state == 6) {
            // Energetic Frisbee Game with Family Member (smooth trotting into stance — ZERO warp!)
            ResidentEnt* player = nullptr;
            for (auto& r : house.residents) {
                if (r.alive && r.action == RES_ACT_FRISBEE) { player = &r; break; }
            }
            if (!player || !d.frisbeeActive) {
                d.frisbeeActive = false; d.dogJumpY = 0.0f; d.state = 1; d.posture = 1;
                d.targetX = d.homeX - 24.0f * S; d.targetY = d.homeY + 6.0f * S;
            } else if (player->state == 3 && player->isVisible) {
                d.posture = 0;
                moveDogSmooth(player->targetX - 36.0f * S, player->baseY + 2.0f * S, 64.0f * S);
            } else if (player->state == 4) {
                player->facingLeft = true;
                player->timer = fmaxf(player->timer, 3.0f);
                d.frisSpin += dt * 18.0f;
                if (d.frisPhase == 0) {
                    // Dog trots smoothly into ready stance left of player, then player throws frisbee!
                    d.posture = 0;
                    float readyX = player->x - 36.0f * S;
                    float readyY = player->baseY + 2.0f * S;
                    bool ready = moveDogSmooth(readyX, readyY, 68.0f * S);
                    if (ready) {
                        d.faceDir = 1.0f;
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
                    moveDogSmooth(d.frisX, d.frisGroundY, 138.0f * S);
                    if (fabsf(d.frisX - d.x) < 18.0f * S && d.frisY > d.frisGroundY - 26.0f * S) {
                        d.frisPhase = 2;
                        d.stateTimer = 0.55f;
                        if (sound) sound->triggerSfx(SFX_DOG_BARK, 0.72f);
                    } else if (d.frisY >= d.frisGroundY || d.frisX < W * 0.365f) {
                        // Keep frisbee cleanly on dry meadow grass (NEVER landing underwater in the pond!)
                        d.frisX = fmaxf(d.frisX, W * 0.365f);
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
                    bool returned = moveDogSmooth(dropX, player->baseY + 2.0f * S, 72.0f * S);
                    d.frisX = d.x + d.faceDir * 11.0f * S;
                    d.frisY = d.y - 12.0f * S;
                    if (returned) {
                        d.heartTimer = 1.6f;
                        if (d.frisThrowsLeft > 1) {
                            d.frisThrowsLeft--;
                            d.frisPhase = 0;
                        } else {
                            d.frisbeeActive = false;
                            d.state = 1; d.posture = 1;
                            d.targetX = d.homeX - 24.0f * S; d.targetY = d.homeY + 6.0f * S;
                            player->timer = 0.0f; // Game complete -> walk home!
                        }
                    }
                }
            }
        } else if (d.state == 7) {
            // Owner & Pet Dog Trick Training: 「おすわり！」 -> 「おまわり！」 -> 「よしよし！」
            ResidentEnt* trainer = nullptr;
            for (auto& r : house.residents) {
                if (r.alive && r.action == RES_ACT_DOG_TRICKS) { trainer = &r; break; }
            }
            if (!trainer) {
                d.state = 1; d.posture = 1; d.dogJumpY = 0.0f; d.spinPhase = 0.0f;
                d.targetX = d.homeX - 24.0f * S; d.targetY = d.homeY + 6.0f * S;
            } else if (trainer->state == 4) {
                trainer->facingLeft = false; // Trainer faces right toward dog!
                trainer->timer = fmaxf(trainer->timer, 3.0f);
                d.trickTimer += dt;
                float spotX = trainer->x + 30.0f * S;
                float spotY = trainer->baseY + 2.0f * S;

                if (d.trickStage == 0) {
                    // Dog trots smoothly right in front of trainer!
                    d.posture = 0;
                    if (moveDogSmooth(spotX, spotY, 64.0f * S)) {
                        d.x = spotX; d.y = spotY;
                        d.faceDir = -1.0f;
                        d.trickStage = 1;
                        d.trickTimer = 0.0f;
                        d.posture = 1; // "おすわり！" Sit cleanly upright!
                        if (sound) sound->triggerSfx(SFX_DOG_BARK, 0.72f);
                    }
                } else if (d.trickStage == 1) {
                    // Stage 1: 「おすわり！」 (Sitting upright & wagging tail eagerly!)
                    d.faceDir = -1.0f;
                    d.posture = 1;
                    d.dogJumpY = 0.0f;
                    if (d.trickTimer >= 3.2f) {
                        d.trickStage = 2;
                        d.trickTimer = 0.0f;
                        d.spinPhase = 0.0f;
                        d.posture = 0;
                        if (sound) sound->triggerSfx(SFX_DOG_BARK, 0.78f);
                    }
                } else if (d.trickStage == 2) {
                    // Stage 2: 「おまわり！」 (Smooth readable 3D-perspective 360-degree paw-stepping spin — ZERO instant flip!)
                    d.posture = 0;
                    d.spinPhase += dt * 4.2f; // ~1.5s per full 360° turn -> ~2 crisp full turns over 3.0s!
                    d.faceDir = -cosf(d.spinPhase);
                    d.dogJumpY = fabsf(sinf(d.spinPhase * 2.0f)) * 2.8f * S;
                    d.x = spotX + sinf(d.spinPhase) * 7.0f * S;
                    d.y = spotY + (1.0f - cosf(d.spinPhase)) * 2.2f * S;
                    d.animTime += dt * 7.5f;
                    if (d.spinPhase >= 12.56637f) { // Exactly 2 full 360° turns -> lands cleanly facing trainer!
                        d.x = spotX;
                        d.y = spotY;
                        d.faceDir = -1.0f;
                        d.dogJumpY = 0.0f;
                        d.posture = 1; // Sits proudly after spinning!
                        d.trickStage = 3;
                        d.trickTimer = 0.0f;
                        d.heartTimer = 2.6f;
                        // Gentle happy praise yip in daytime (ZERO artificial electronic beep!)
                        if (sound && !isNight) sound->triggerSfx(SFX_DOG_BARK, 0.50f);
                    }
                } else if (d.trickStage == 3) {
                    // Stage 3: 「よしよし！」 (Owner leans down & pats dog -> hearts!)
                    d.faceDir = -1.0f;
                    d.posture = 1;
                    d.dogJumpY = 0.0f;
                    if (d.trickTimer >= 2.8f) {
                        d.state = 1;
                        d.posture = 1;
                        d.targetX = d.homeX - 24.0f * S;
                        d.targetY = d.homeY + 6.0f * S;
                        d.stateTimer = 14.0f;
                        trainer->timer = 0.0f; // Trainer walks happily back home!
                    }
                }
            } else if (trainer->state == 3 && trainer->isVisible) {
                d.posture = 0;
                moveDogSmooth(trainer->targetX + 30.0f * S, trainer->baseY + 2.0f * S, 54.0f * S);
            }
        } else if (dogSleepTime) {
            // Walk smoothly INTO the doghouse doorway, then curl up sleeping cozily inside!
            d.zzzPhase += dt * 1.8f;
            d.posture = 0;
            if (!moveDogSmooth(d.homeX, d.homeY, 34.0f * S, true)) {
                d.state = 2;
            } else {
                d.x = d.homeX;
                d.y = d.homeY;
                d.state = 0;
                d.posture = 3;
                d.dogJumpY = 0.0f;
            }
        } else {
            // Active Daytime Shiba Inu AI:
            // 1. Scan yard & surroundings for wild animals + family petCat, applying realistic hostility vs. friendship!
            int intruderIdx = -1, friendIdx = -1;
            float bestIntrDist = 215.0f * S;
            float bestFrDist   = 210.0f * S;
            for (size_t i = 0; i < animals.size(); ++i) {
                const auto& a = animals[i];
                if (!a.alive || a.actionState == 4) continue;
                if (isPointInPondWater(a.x, a.y)) continue;
                float distDog  = hypotf(a.x - d.x, (a.y - d.y) * 1.4f);
                float distHome = hypotf(a.x - d.homeX, (a.y - d.homeY) * 1.4f);
                float dist = fminf(distDog, distHome);
                bool hostile = (a.type == ANIMAL_BEAR || a.type == ANIMAL_FOX ||
                                a.type == ANIMAL_TANUKI || a.type == ANIMAL_CAT ||
                                a.type == ANIMAL_SQUIRREL);
                bool friendly = (a.type == ANIMAL_DOG || a.type == ANIMAL_RABBIT ||
                                 a.type == ANIMAL_SHEEP || a.type == ANIMAL_GOAT ||
                                 a.type == ANIMAL_HORSE || a.type == ANIMAL_CHICKEN ||
                                 a.type == ANIMAL_CHICK);
                if (hostile && dist < bestIntrDist) {
                    bestIntrDist = dist;
                    intruderIdx = (int)i;
                } else if (friendly && d.friendCooldown <= 0.0f && dist < bestFrDist) {
                    bestFrDist = dist;
                    friendIdx = (int)i;
                }
            }
            // Check if family's OWN pet cat is roaming outside (best friend — opposite of stray wild cats!)
            bool canPlayPetCat = (intruderIdx < 0 && friendIdx < 0 && d.friendCooldown <= 0.0f &&
                                  !petCat.indoors && (petCat.state == 2 || petCat.state == 3) &&
                                  !isPointInPondWater(petCat.x, petCat.y) &&
                                  hypotf(petCat.x - d.x, petCat.y - d.y) < 210.0f * S);

            if (intruderIdx >= 0) {
                // HOSTILE / TERRITORIAL REACTION: Bear (brave cautious bark-lunge), Fox/Tanuki/Stray Cat/Squirrel (energetic chase & bark!)
                auto& intr = animals[intruderIdx];
                d.playingWithPetCat = false;
                d.state = 3;
                d.posture = 0;
                bool isBear = (intr.type == ANIMAL_BEAR);
                bool isSquirrel = (intr.type == ANIMAL_SQUIRREL);
                float standOff = isBear ? (52.0f * S) : (26.0f * S);
                float chaseSpd = isSquirrel ? (84.0f * S) : (isBear ? (64.0f * S) : (78.0f * S));
                float dxI = intr.x - d.x;
                if (fabsf(dxI) > standOff) {
                    float goalX = intr.x + ((dxI > 0.0f) ? -standOff * 0.85f : standOff * 0.85f);
                    moveDogSmooth(goalX, intr.y, chaseSpd);
                    d.dogJumpY = 0.0f;
                } else {
                    d.faceDir = (dxI >= 0.0f) ? 1.0f : -1.0f;
                    d.dogJumpY = fabsf(sinf(d.actPhase * 11.0f)) * (isBear ? 4.8f : 3.2f) * S;
                }
                if (d.barkTimer <= 0.0f) {
                    d.barkTimer = isNight ? 5.0f : (isBear ? 1.25f : 1.55f);
                    d.barkIconTimer = 0.95f;
                    if (sound && (!isNight || frand() < 0.20f)) sound->triggerSfx(SFX_DOG_BARK, isNight ? 0.45f : (isSquirrel ? 0.72f : 0.86f));
                    if (isBear) intr.tussleTimer = 0.9f;
                    intr.actionState = 4;
                    intr.fleeTimer = frand(3.2f, 5.0f);
                    intr.startleIconTimer = 1.35f;
                    intr.direction = (intr.x < d.x) ? -1 : 1;
                }
            } else if ((friendIdx >= 0 || canPlayPetCat) && d.state != 3) {
                // FRIENDLY / PLAYFUL INTERACTION: Play-bow ("あそぼうよ!"), playful hops, affectionate nuzzle & hearts!
                if (d.state != 4) {
                    d.state = 4;
                    d.playTimer = frand(4.8f, 7.6f);
                    d.playingWithPetCat = (friendIdx < 0 && canPlayPetCat);
                }
                d.playTimer -= dt;
                if (d.playingWithPetCat) {
                    if (petCat.indoors || (petCat.state != 2 && petCat.state != 3) || d.playTimer <= 0.0f) {
                        d.playingWithPetCat = false;
                        d.friendCooldown = frand(24.0f, 40.0f);
                        d.state = 1; d.posture = 1; d.dogJumpY = 0.0f;
                        d.stateTimer = 2.0f;
                    } else {
                        float side = (d.x >= petCat.x) ? 1.0f : -1.0f;
                        float gx = petCat.x + side * 16.0f * S;
                        if (!moveDogSmooth(gx, petCat.y, 44.0f * S)) {
                            d.posture = 0;
                            d.dogJumpY = 0.0f;
                        } else {
                            d.faceDir = -side;
                            petCat.faceDir = side;
                            petCat.state = 3;
                            petCat.restTimer = fmaxf(petCat.restTimer, 2.2f);
                            // Alternate adorable play-bow & gentle joyful hops!
                            bool bowNow = (fmodf(d.actPhase, 2.8f) < 1.6f);
                            d.posture = bowNow ? 6 : 0;
                            d.dogJumpY = bowNow ? 0.0f : (fabsf(sinf(d.actPhase * 7.5f)) * 4.2f * S);
                            if (d.heartTimer <= 0.0f) {
                                d.heartTimer = 2.0f;
                                petCat.heartTimer = 2.0f;
                            }
                        }
                    }
                } else if (friendIdx >= 0) {
                    auto& fr = animals[friendIdx];
                    float greetDist = (fr.type == ANIMAL_HORSE) ? (30.0f * S)
                                    : ((fr.type == ANIMAL_RABBIT || fr.type == ANIMAL_CHICKEN || fr.type == ANIMAL_CHICK) ? (22.0f * S) : (21.0f * S));
                    float side = (d.x >= fr.x) ? 1.0f : -1.0f;
                    float gx = fr.x + side * greetDist;
                    if (d.playTimer <= 0.0f) {
                        d.friendCooldown = frand(22.0f, 38.0f);
                        d.state = 1; d.posture = 0; d.dogJumpY = 0.0f;
                        d.stateTimer = 1.5f;
                    } else if (!moveDogSmooth(gx, fr.y, 46.0f * S)) {
                        d.posture = 0;
                        d.dogJumpY = 0.0f;
                    } else {
                        d.faceDir = -side;
                        // Friendly animal notices our Shiba Inu, turns warmly to greet back & gets hearts!
                        fr.direction = (d.x >= fr.x) ? 1 : -1;
                        if (fr.actionState == 0) {
                            fr.actionState = 1;
                            fr.actionTimer = fmaxf(fr.actionTimer, 2.4f);
                        }
                        if (fr.type == ANIMAL_DOG) {
                            // Best buddy neighbor dog: energetic play-bows & joyful bounces together!
                            bool bowNow = (fmodf(d.actPhase, 2.4f) < 1.2f);
                            d.posture = bowNow ? 6 : 0;
                            d.dogJumpY = bowNow ? 0.0f : (fabsf(sinf(d.actPhase * 8.5f)) * 5.2f * S);
                            if (d.heartTimer <= 0.0f) {
                                d.heartTimer = 2.0f;
                                fr.heartTimer = 2.0f;
                                if (sound && !isNight && frand() < 0.35f) sound->triggerSfx(SFX_DOG_BARK, 0.45f);
                            }
                        } else if (fr.type == ANIMAL_RABBIT || fr.type == ANIMAL_CHICKEN || fr.type == ANIMAL_CHICK) {
                            // Gentle curious sniffing & soft play-bow so we don't scare tiny meadow friends!
                            d.posture = (fmodf(d.actPhase, 3.0f) < 1.8f) ? 4 : 6;
                            d.dogJumpY = 0.0f;
                            if (d.heartTimer <= 0.0f) {
                                d.heartTimer = 1.9f;
                                fr.heartTimer = 1.9f;
                            }
                        } else {
                            // Sheep, Goat, Horse: friendly polite sniff & warm wagging greeting!
                            d.posture = (fmodf(d.actPhase, 3.2f) < 1.6f) ? 4 : 1;
                            d.dogJumpY = 0.0f;
                            if (d.heartTimer <= 0.0f) {
                                d.heartTimer = 2.0f;
                                fr.heartTimer = 2.0f;
                            }
                        }
                    }
                }
            } else {
                // AUTONOMOUS DAYTIME REPERTOIRE (actively exploring, sniffing, pond drinking, butterfly/zoomies play, sunbathing, short naps!)
                d.playingWithPetCat = false;
                if (d.state == 0) {
                    // Brief daytime doghouse nap -> wake up refreshed and head out to enjoy the yard!
                    d.zzzPhase += dt * 1.8f;
                    d.stateTimer -= dt;
                    if (d.stateTimer <= 0.0f) {
                        d.state = 2;
                        d.posture = 0;
                        d.dayAct = 1;
                        d.strollLegsLeft = 2;
                        pickDryYardSpot(0.42f, 0.88f, d.targetX, d.targetY);
                        d.stateTimer = frand(6.0f, 10.0f);
                    }
                } else if (d.state == 3 || d.state == 4) {
                    d.state = 1;
                    d.posture = 1;
                    d.dogJumpY = 0.0f;
                    d.dayAct = 0;
                    d.targetX = d.x;
                    d.targetY = d.y;
                    d.stateTimer = frand(2.2f, 4.2f);
                } else if (!(d.state == 2 && d.posture == 3)) {
                    // Active autonomous behavior timer
                    d.stateTimer -= dt;

                    // Special continuous behavior during Butterfly Chase / Sunny Zoomies (dayAct == 4)
                    if (d.dayAct == 4 && d.state == 2) {
                        // Look for any fluttering butterfly over dry meadow to chase playfully!
                        const InsectEnt* bf = nullptr;
                        for (const auto& ins : insects) {
                            if (ins.alive && ins.type == INSECT_BUTTERFLY && ins.x > W * 0.37f && ins.x < W * 0.93f) {
                                bf = &ins;
                                break;
                            }
                        }
                        if (bf) {
                            d.targetX = bf->x;
                            d.targetY = constrain(bf->y + 18.0f * S, H * 0.70f, H * 0.84f);
                            d.dogJumpY = fabsf(sinf(d.actPhase * 9.0f)) * 7.5f * S;
                        } else {
                            d.dogJumpY = fabsf(sinf(d.actPhase * 8.5f)) * 4.5f * S;
                        }
                    } else if (d.dayAct == 3 && d.state == 1 && d.posture == 5) {
                        // Drinking water at the pond edge -> emit gentle lapping water ripples!
                        d.faceDir += (-1.0f - d.faceDir) * fminf(1.0f, dt * 8.0f);
                        d.dogJumpY = 0.0f;
                        if (d.rippleTimer <= 0.0f) {
                            d.rippleTimer = frand(0.65f, 1.05f);
                            spawnPondRipple(d.x - 13.0f * S, d.y - 1.5f * S, 9.0f * S, 1.4f);
                        }
                    } else {
                        d.dogJumpY = 0.0f;
                    }

                    if (d.stateTimer <= 0.0f) {
                        d.dogJumpY = 0.0f;
                        if (d.dayAct == 1 && d.strollLegsLeft > 0) {
                            // Continue multi-waypoint autonomous meadow walk!
                            d.strollLegsLeft--;
                            d.state = 2;
                            d.posture = 0;
                            pickDryYardSpot(0.37f, 0.91f, d.targetX, d.targetY);
                            d.stateTimer = frand(6.5f, 11.5f);
                        } else {
                            // Pick next varied daytime activity (88% active/outdoors, ONLY ~12% short daytime nap!)
                            float rAct = frand();
                            if (rAct < 0.28f) {
                                // 1. Autonomous Meadow Stroll (2-3 scenic waypoints across the whole yard!)
                                d.dayAct = 1;
                                d.strollLegsLeft = (uint8_t)(1 + (esp_random() % 2));
                                d.state = 2;
                                d.posture = 0;
                                pickDryYardSpot(0.37f, 0.91f, d.targetX, d.targetY);
                                d.stateTimer = frand(7.0f, 12.0f);
                            } else if (rAct < 0.46f) {
                                // 2. Curious Tree-Base / Grass Sniffing!
                                d.dayAct = 2;
                                d.state = 2;
                                d.posture = 0;
                                if (frand() < 0.48f && treeTrunkX > 10.0f) {
                                    d.targetX = constrain(treeTrunkX + frand(-26.0f, 26.0f) * S, W * 0.37f, W * 0.91f);
                                    d.targetY = constrain(treeTrunkBotY + frand(4.0f, 14.0f) * S, H * 0.695f, H * 0.84f);
                                } else {
                                    pickDryYardSpot(0.39f, 0.90f, d.targetX, d.targetY);
                                }
                                d.stateTimer = frand(7.5f, 12.0f);
                            } else if (rAct < 0.58f) {
                                // 3. Walk over to the Pond Bank & Drink Water!
                                d.dayAct = 3;
                                d.state = 2;
                                d.posture = 0;
                                d.targetX = pond.cx + pond.rx + 8.5f * S;
                                d.targetY = constrain(pond.cy + frand(-3.0f, 9.0f) * S, H * 0.72f, H * 0.83f);
                                d.stateTimer = frand(9.5f, 14.0f);
                            } else if (rAct < 0.72f) {
                                // 4. Playful Butterfly Chase / Joyful Shiba Zoomies!
                                d.dayAct = 4;
                                d.state = 2;
                                d.posture = 0;
                                pickDryYardSpot(0.40f, 0.88f, d.targetX, d.targetY);
                                d.stateTimer = frand(5.0f, 8.5f);
                            } else if (rAct < 0.88f) {
                                // 5. Alert Sitting Guard ("おすわり") OR Warm Sunny Lawn Sunbathing!
                                d.dayAct = 5;
                                d.state = 2;
                                d.posture = 0;
                                bool niceSun = (weather == WEATHER_CLEAR && getEffectiveTempC() >= 10.0f && currentHourFloat >= 9.0f && currentHourFloat <= 16.0f);
                                if (niceSun && frand() < 0.55f) {
                                    pickDryYardSpot(0.48f, 0.86f, d.targetX, d.targetY);
                                } else {
                                    d.targetX = d.homeX - frand(18.0f, 34.0f) * S;
                                    d.targetY = d.homeY + frand(4.0f, 11.0f) * S;
                                }
                                d.stateTimer = frand(9.0f, 15.0f);
                            } else {
                                // 6. Brief Cozy Afternoon Catnap in Doghouse (~12% chance, short 10-16s!)
                                d.dayAct = 6;
                                d.state = 2;
                                d.posture = 3; // Heading cleanly inside doghouse!
                                d.targetX = d.homeX;
                                d.targetY = d.homeY;
                                d.stateTimer = frand(10.0f, 16.0f);
                            }
                        }
                    }
                }
                if (d.state != 0) {
                    float spd = (d.dayAct == 4) ? (62.0f * S)
                              : ((d.dayAct == 1 || d.dayAct == 2 || d.dayAct == 3) ? (38.0f * S) : (32.0f * S));
                    bool goingIntoHouse = (d.state == 2 && d.posture == 3);
                    if (moveDogSmooth(d.targetX, d.targetY, spd, goingIntoHouse)) {
                        if (goingIntoHouse) {
                            // Arrived cleanly inside the doghouse doorway -> curl up & sleep inside!
                            d.x = d.homeX;
                            d.y = d.homeY;
                            d.state = 0;
                            d.dogJumpY = 0.0f;
                        } else if (d.dayAct == 2 && d.state == 2) {
                            // Reached tree/grass patch -> lower nose & sniff curiously!
                            d.state = 1;
                            d.posture = 4;
                            d.stateTimer = frand(4.2f, 6.8f);
                        } else if (d.dayAct == 3 && d.state == 2) {
                            // Reached pond shore -> face water & lap refreshingly!
                            d.state = 1;
                            d.posture = 5;
                            d.faceDir = -1.0f;
                            d.rippleTimer = 0.25f;
                            d.stateTimer = frand(4.5f, 6.5f);
                        } else if (d.dayAct == 4 && d.state == 2) {
                            // Zoomies waypoint reached -> immediately pick another playful spot while timer remains!
                            pickDryYardSpot(0.40f, 0.88f, d.targetX, d.targetY);
                        } else if (d.dayAct == 5 && d.state == 2) {
                            // Reached guard / sunbathe spot -> sit alertly or stretch out in sunshine!
                            d.state = 1;
                            bool niceSun = (weather == WEATHER_CLEAR && getEffectiveTempC() >= 10.0f && currentHourFloat >= 9.0f && currentHourFloat <= 16.0f);
                            d.posture = (niceSun && fabsf(d.x - d.homeX) > 36.0f * S) ? 2 : 1;
                            d.stateTimer = frand(6.5f, 11.5f);
                        } else if (d.dayAct == 1 && d.state == 2) {
                            // Reached scenic stroll waypoint -> pause briefly looking around before next leg!
                            d.state = 1;
                            d.posture = (frand() < 0.45f) ? 4 : 0;
                            d.stateTimer = frand(2.0f, 3.8f);
                        } else if (d.state == 1 && d.posture == 1) {
                            d.faceDir += (-1.0f - d.faceDir) * fminf(1.0f, dt * 6.0f);
                        }
                    }
                }
            }
        }
        float dogSpd = sqrtf((d.x - prevX) * (d.x - prevX) + (d.y - prevY) * (d.y - prevY)) / fmaxf(0.001f, dt);
        d.walkBlend += ((dogSpd > 3.0f * S ? 1.0f : 0.0f) - d.walkBlend) * fminf(1.0f, dt * 10.0f);
        if (dogSpd > 3.0f * S) d.animTime += dt * (dogSpd / (10.0f * S));
    }

    // 6. FAMILY PET CAT (FREE-ROAMING CAPRICIOUS CAT ACROSS ENTIRE MEADOW, BELL COLLAR, INTERACTS WITH DOG & STRAYS!)
    {
        auto& c = petCat;
        c.tailPhase += dt * (c.state == 3 ? 2.4f : 4.5f);
        if (c.heartTimer > 0.0f) c.heartTimer -= dt;
        if (c.hissTimer > 0.0f) c.hissTimer -= dt;
        if (c.meowFxTimer > 0.0f) c.meowFxTimer = fmaxf(0.0f, c.meowFxTimer - dt);
        if (c.hopPhase > 0.0f) {
            c.hopPhase += dt * 3.4f;
            if (c.hopPhase >= 1.0f) c.hopPhase = 0.0f;
        }
        float prevX = c.x, prevY = c.y;

        if (c.indoors) {
            // Cats NEVER open doors themselves! Only slip outside when a human actually opens the front door!
            if (house.doorOpen >= 0.72f && !rainy && !isSevereWeather() &&
                currentHourFloat >= 6.5f && currentHourFloat <= 20.5f &&
                (c.state == 7 || c.stateTimer <= 0.0f)) {
                c.indoors = false;
                c.state = 1;
                c.x = house.x;
                c.y = house.y + 1.0f * S;
                c.stateTimer = frand(45.0f, 110.0f);
                for (int tries = 0; tries < 6; ++tries) {
                    float tx = frand(W * 0.34f, W * 0.88f);
                    float ty = frand(H * 0.688f, H * 0.840f);
                    if (!isPointInPondWater(tx, ty)) { c.targetX = tx; c.targetY = ty; break; }
                }
            } else if (c.state != 7 && c.stateTimer > 0.0f) {
                c.stateTimer -= dt;
            }
        } else {
            c.stateTimer -= dt;
            if ((rainy || isSevereWeather() || currentHourFloat >= 21.5f || c.stateTimer <= 0.0f) &&
                c.state != 6 && c.state != 8 && c.state != 9) {
                c.state = 6;
                c.targetX = house.x - 11.5f * S;
                c.targetY = house.y + 3.5f * S;
            }
            // Check wild stray cats -> territorial hiss! Or Pet Dog -> friendly purr/nuzzle!
            if (c.state == 2 || c.state == 3) {
                for (auto& a : animals) {
                    if (a.alive && a.type == ANIMAL_CAT && fabsf(a.x - c.x) < 42.0f * S && a.actionState != 4) {
                        c.hissTimer = 1.4f;
                        a.actionState = 4; a.fleeTimer = 2.6f; a.startleIconTimer = 1.1f;
                        a.direction = (a.x < c.x) ? -1 : 1;
                        if (sound && (!isNight || frand() < 0.25f)) sound->triggerSfx(SFX_CAT_MEOW, isNight ? 0.42f : 0.78f);
                        break;
                    }
                }
                if ((petDog.state == 1 || petDog.state == 2) &&
                    fabsf(petDog.x - c.x) < 16.0f * S && fabsf(petDog.y - c.y) < 8.0f * S && c.heartTimer <= 0.0f) {
                    petDog.faceDir = (c.x >= petDog.x) ? 1.0f : -1.0f;
                    c.faceDir = -petDog.faceDir;
                    c.heartTimer = 1.8f;
                    petDog.heartTimer = 1.8f;
                }
            }
            if (c.state == 8) {
                // Sitting politely outside the closed front door facing it — meows to be let in!
                // NEVER opens the door alone! If family inside is free (TV OFF, not mealtime, awake), they notice and kindly open the door!
                c.faceDir = 1.0f;
                bool helperAlive = false;
                bool helperWelcoming = false;
                for (const auto& res : house.residents) {
                    if (res.alive && res.action == RES_ACT_CAT_DOOR) {
                        helperAlive = true;
                        if (res.state == 4) helperWelcoming = true;
                        break;
                    }
                }
                if (c.doorHelperSummoned && !helperAlive) {
                    c.doorHelperSummoned = false;
                }
                if ((helperWelcoming && house.doorOpen >= 0.72f) || (!helperAlive && house.doorOpen >= 0.72f)) {
                    // Human kindly opened the door and beckoned -> trot happily inside with a warm heart!
                    c.state = 9;
                    c.heartTimer = 2.4f;
                    c.meowFxTimer = 0.0f;
                    c.targetX = house.x + 2.0f * S;
                    c.targetY = house.y - 1.2f * S;
                } else if (!c.doorHelperSummoned) {
                    c.restTimer -= dt;
                    c.meowTimer -= dt;
                    if (c.meowTimer <= 0.0f) {
                        if (c.meowCount < 3) {
                            c.meowCount++;
                            c.meowFxTimer = 1.35f;
                            c.meowTimer = frand(4.4f, 6.2f);
                            if (sound) sound->triggerSfx(SFX_CAT_MEOW, isNight ? 0.44f : 0.76f);
                            // Check if a free indoor family member hears the meow (strictly ignores when watching TV, eating meal, sleeping, or hosting visitors!)
                            float hearProb = (c.meowCount == 1) ? 0.78f : 0.96f;
                            if (frand() < hearProb && summonHumanForCatDoor(false)) {
                                c.doorHelperSummoned = true;
                            }
                        } else if (!rainy && !isSevereWeather() && currentHourFloat < 21.0f) {
                            // Nobody noticed (e.g. engrossed in TV or mealtime) in nice weather -> wander back into the yard and try again later!
                            c.state = 2;
                            c.stateTimer = frand(22.0f, 45.0f);
                            c.meowCount = 0;
                        } else {
                            // Rainy or night: stay sheltered near doorstep and try another polite meow later once family finishes TV/dinner!
                            c.meowCount = 0;
                            c.meowTimer = frand(14.0f, 20.0f);
                        }
                    }
                }
            } else if (c.state == 9) {
                // Walking happily inside through the open front door past the welcoming human!
                float dx = c.targetX - c.x, dy = c.targetY - c.y;
                float dist = sqrtf(dx * dx + dy * dy);
                if (dist > 1.8f * S) {
                    float spd = 24.0f * S;
                    c.faceDir = 1.0f;
                    c.x += (dx / dist) * spd * dt;
                    c.y += (dy / dist) * spd * dt;
                } else {
                    c.indoors = true;
                    c.state = 0;
                    c.doorHelperSummoned = false;
                    c.meowCount = 0;
                    c.meowFxTimer = 0.0f;
                    c.indoorRoom = (frand() < 0.6f) ? 1 : 2;
                    c.stateTimer = frand(35.0f, 80.0f);
                }
            } else if (c.state == 3) {
                // Sitting / napping capriciously in a chosen dry spot (cats avoid deep water!), then deciding next adventure!
                c.restTimer -= dt;
                if (c.restTimer <= 0.0f) {
                    c.state = 2;
                    for (int tries = 0; tries < 6; ++tries) {
                        float tx = frand(W * 0.34f, W * 0.92f);
                        float ty = frand(H * 0.682f, H * 0.848f);
                        if (!isPointInPondWater(tx, ty)) { c.targetX = tx; c.targetY = ty; break; }
                    }
                    if (frand() < 0.22f) c.hopPhase = 0.01f;
                }
            } else if (c.state == 1 || c.state == 2 || c.state == 6) {
                // Pet cat physically steers around parked cars, doghouse, snowman & house front wall!
                if (c.state != 6 || fabsf(c.x - house.x) > 20.0f * S) {
                    steerAroundGroundObstacles(c.x, c.y, c.targetY, dt, false, true);
                }
                float dx = c.targetX - c.x, dy = c.targetY - c.y;
                float dist = sqrtf(dx * dx + dy * dy);
                if (dist > 3.2f * S) {
                    float spd = (c.hopPhase > 0.0f ? 38.0f : 26.0f) * S;
                    c.faceDir = (dx >= 0.0f) ? 1.0f : -1.0f;
                    c.x += (dx / dist) * spd * dt;
                    c.y += (dy / dist) * spd * dt;
                } else if (c.state == 6) {
                    // Arrived at closed front doorstep -> sit facing door and meow politely to be let in!
                    c.state = 8;
                    c.faceDir = 1.0f;
                    c.restTimer = 0.0f;
                    c.meowCount = 0;
                    c.meowTimer = 0.28f;
                    c.meowFxTimer = 0.0f;
                    c.doorHelperSummoned = false;
                } else {
                    if (frand() < 0.52f) {
                        c.state = 3;
                        c.restTimer = frand(4.5f, 13.5f);
                    } else {
                        c.state = 2;
                        for (int tries = 0; tries < 6; ++tries) {
                            float tx = frand(W * 0.34f, W * 0.92f);
                            float ty = frand(H * 0.682f, H * 0.848f);
                            if (!isPointInPondWater(tx, ty)) { c.targetX = tx; c.targetY = ty; break; }
                        }
                        if (frand() < 0.18f) c.hopPhase = 0.01f;
                    }
                }
            }
        }
        float catSpd = sqrtf((c.x - prevX) * (c.x - prevX) + (c.y - prevY) * (c.y - prevY)) / fmaxf(0.001f, dt);
        c.walkBlend += ((catSpd > 2.0f * S ? 1.0f : 0.0f) - c.walkBlend) * fminf(1.0f, dt * 10.0f);
        if (catSpd > 2.0f * S) c.animTime += dt * (catSpd / (8.5f * S));
    }

    // 7. ULTRA-REALISTIC CAR EVENTS (Door open/close, Child in Rear Seat, Seatbelts, Engine Start, Exhaust Puffs, 3-Point Turn Handling/Inner-Wheel Arc, Night/Brake Lights & Rain Wipers!)
    {
        auto& ce = carEvent;
        ce.engineAudioLevel = 0.0f;
        ce.subTimer += dt;
        if (ce.engineRunning) {
            ce.engineVibPhase += dt * 42.0f;
            if (rainy) ce.wiperPhase += dt * 5.2f;
            // Emit soft white/gray exhaust smoke puffs from the rear tailpipe!
            float puffInterval = (ce.carSpeed > 8.0f * S) ? 0.14f : 0.42f;
            ce.exhaustAccum += dt;
            if (ce.exhaustAccum >= puffInterval) {
                ce.exhaustAccum = 0.0f;
                for (int i = 0; i < 10; ++i) {
                    if (!ce.exhaust[i].active) {
                        float cs = 1.92f * S;
                        float tailX = ce.carX - ce.carDir * 25.0f * cs * fmaxf(0.45f, fabsf(ce.turnScaleX));
                        float tailY = ce.carY - 3.6f * cs;
                        ce.exhaust[i] = { true, tailX, tailY, -ce.carDir * frand(14.0f, 26.0f) * S,
                                          -frand(6.0f, 13.0f) * S, frand(2.2f, 3.4f) * S, 0.0f, frand(1.1f, 1.8f) };
                        break;
                    }
                }
            }
        }
        for (int i = 0; i < 10; ++i) {
            auto& ex = ce.exhaust[i];
            if (!ex.active) continue;
            ex.age += dt;
            ex.x += ex.vx * dt;
            ex.y += ex.vy * dt;
            ex.r += dt * 4.5f * S;
            if (ex.age >= ex.maxAge) ex.active = false;
        }

        // Helper for realistic TRUE-3D curved U-turn (continuous yaw 0 -> PI: side -> 3/4 front -> full 3D front -> 3/4 -> opposite side!)
        auto updateRealisticUTurn = [&](float baseParkX, float baseParkY, int8_t targetDir) -> bool {
            // 3.2s smooth continuous U-turn arc — ZERO 2D flat-card squishing!
            ce.turnProgress = fminf(1.0f, ce.turnProgress + dt / 3.2f);
            float p = ce.turnProgress;
            // Smooth S-curve easing for heading angle theta: 0 (facing right) -> PI/2 (facing camera) -> PI (facing left)
            float ease = p * p * (3.0f - 2.0f * p);
            float theta = (targetDir < 0) ? (ease * 3.14159265f) : ((1.0f - ease) * 3.14159265f);
            float cosT = cosf(theta); // +1 -> 0 -> -1
            float sinT = sinf(theta); //  0 -> 1 ->  0

            ce.turnScaleX = cosT; // Carries exact signed cos(theta) for true 3D box projection!
            ce.carDir = (cosT >= 0.0f) ? 1 : -1;
            ce.braking = (p < 0.08f || (p > 0.46f && p < 0.54f));
            ce.steerAngle = (p < 0.50f) ? 0.85f : (0.85f * (1.0f - (p - 0.50f) / 0.50f));
            ce.carYaw = 0.08f * sinT;
            // Realistic wide U-turn path: noses slightly forward-out, sweeps smoothly across the foreground arc, exits straight left!
            ce.carX = baseParkX + sinf(p * 3.14159265f) * 14.0f * S + targetDir * (p * p) * 24.0f * S;
            ce.carY = baseParkY + sinT * 12.5f * S;
            ce.engineAudioLevel = 0.30f + 0.16f * sinT;

            if (p >= 1.0f) {
                ce.carDir = targetDir;
                ce.steerAngle = 0.0f;
                ce.carYaw = 0.0f;
                ce.turnScaleX = 1.0f;
                ce.braking = false;
                return true;
            }
            return false;
        };

        if (ce.mode == 0) {
            ce.familyCarParked = true;
            ce.visitorInside = false;
            ce.engineRunning = false;
            ce.doorOpenAmt = fmaxf(0.0f, ce.doorOpenAmt - dt * 3.0f);
            ce.seatedMask = 0;
            ce.braking = false;
            ce.steerAngle = 0.0f;
            ce.carYaw = 0.0f;
            ce.turnScaleX = 1.0f;
            ce.eventCooldown -= dt;
            if (ce.eventCooldown <= 0.0f && !isNight && !isSevereWeather() && !santa.active &&
                house.residents.empty() && currentHourFloat >= 9.0f && currentHourFloat <= 16.5f) {
                ce.eventCooldown = frand(3600.0f, 7200.0f);
                if (frand() < 0.55f) triggerVisitorCar();
                else                 triggerFamilyCarTrip();
            }
        } else if (ce.mode == 1) {
            // Visitor driving smoothly in (brakes glow when slowing!) -> engine off -> doors swing open -> walk to house!
            if (ce.subPhase == 0) {
                float dist = ce.parkX - ce.carX;
                ce.carSpeed = constrain(dist * 1.05f, 18.0f * S, 92.0f * S);
                ce.braking = (dist < 75.0f * S);
                ce.carX += ce.carSpeed * dt;
                ce.engineRunning = true;
                ce.engineAudioLevel = constrain(ce.carSpeed / (90.0f * S), 0.15f, 0.72f);
                if (ce.carX >= ce.parkX) {
                    ce.carX = ce.parkX; ce.carSpeed = 0.0f;
                    ce.braking = false; ce.engineRunning = false; ce.seatbeltProg = 0.0f;
                    ce.subPhase = 1; ce.subTimer = 0.0f;
                    if (sound) sound->triggerSfx(SFX_CAR_DOOR, 0.80f);
                }
            } else if (ce.subPhase == 1) {
                // Car door opens visibly on the near (driver) side -> visitors step straight out of open door(s)!
                ce.doorOpenAmt = fminf(1.0f, ce.doorOpenAmt + dt * 2.8f);
                if (ce.subTimer >= 0.55f) {
                    ce.seatedMask = 0;
                    for (int v = 0; v < ce.visitorCount; ++v) {
                        ce.visitorVisible[v] = true;
                        // v==0 (driver) steps out of exact open near-side front door; v==1 steps out of open near-side rear door!
                        ce.visitorX[v] = ce.carX + ce.carDir * ((v == 0) ? 10.0f : -10.8f) * S;
                        ce.visitorY[v] = ce.carY + 3.2f * S;
                        ce.visitorFacingLeft[v] = false;
                        ce.visitorIsChild[v] = false;
                    }
                    ce.subPhase = 2; ce.subTimer = 0.0f;
                }
            } else if (ce.subPhase == 2) {
                if (ce.subTimer > 0.22f) ce.doorOpenAmt = fmaxf(0.0f, ce.doorOpenAmt - dt * 2.4f);
                for (int v = 0; v < ce.visitorCount; ++v) {
                    float goalX = house.x - (3.5f + v * 13.5f) * S;
                    if (ce.visitorX[v] < goalX) {
                        ce.visitorX[v] += 26.0f * S * dt;
                        ce.visitorWalk[v] += dt * 7.5f;
                    }
                }
                if (ce.visitorX[0] >= house.x - 4.0f * S) {
                    ce.subPhase = 3; ce.subTimer = 0.0f;
                    if (sound) sound->triggerSfx(SFX_DOOR_KNOCK, 0.85f);
                }
            } else if (ce.subPhase == 3) {
                // Knock politely (0..0.60s) -> door opens -> visitors step INSIDE ONE BY ONE through the open doorway!
                int leadV = -1;
                for (int v = 0; v < ce.visitorCount; ++v) {
                    if (ce.visitorVisible[v]) { leadV = v; break; }
                }
                if (leadV < 0) {
                    ce.visitorInside = true;
                    house.isLightsOn = true;
                    house.silhouetteTimer = fmaxf(house.silhouetteTimer, 60.0f);
                    ce.mode = 2; ce.subPhase = 0; ce.subTimer = 0.0f;
                } else {
                    // Trailing guest(s) finish walking up politely to queue behind the doorway!
                    for (int v = leadV + 1; v < ce.visitorCount; ++v) {
                        if (!ce.visitorVisible[v]) continue;
                        float queueX = house.x - (14.5f + (v - leadV - 1) * 13.0f) * S;
                        if (ce.visitorX[v] < queueX) {
                            ce.visitorX[v] += 24.0f * S * dt;
                            ce.visitorWalk[v] += dt * 7.2f;
                        }
                    }
                    // Only once the front door is visibly open does the front-most guest walk straight inside!
                    if (ce.subTimer >= 0.65f && house.doorOpen >= 0.80f) {
                        ce.visitorX[leadV] += 22.0f * S * dt;
                        ce.visitorWalk[leadV] += dt * 7.2f;
                        if (ce.visitorX[leadV] >= house.x + 11.0f * S) {
                            ce.visitorVisible[leadV] = false;
                        }
                    }
                }
            }
        } else if (ce.mode == 2) {
            ce.visitorInside = true;
            ce.engineRunning = false;
            house.isLightsOn = true;
            house.silhouetteTimer = fmaxf(house.silhouetteTimer, 10.0f);
            ce.stayHoursTimer -= dt;
            if (ce.stayHoursTimer <= 0.0f || currentHourFloat >= 21.3f) {
                ce.mode = 3; ce.subPhase = 0; ce.subTimer = 0.0f;
            }
        } else if (ce.mode == 3) {
            // Visitor leaves house ONE BY ONE out of the open doorway -> walks to car -> opens door -> boards -> U-turn -> departs!
            if (ce.subPhase == 0) {
                if (house.doorOpen >= 0.80f) {
                    bool allOut = true;
                    for (int v = 0; v < ce.visitorCount; ++v) {
                        if (!ce.visitorVisible[v]) {
                            // Step out from house.x once the person ahead has cleared the doorway by >= 13*S!
                            bool prevClear = (v == 0) || (ce.visitorVisible[v - 1] && ce.visitorX[v - 1] < house.x - 13.0f * S);
                            if (prevClear) {
                                ce.visitorVisible[v] = true;
                                ce.visitorX[v] = house.x + 4.0f * S;
                                ce.visitorFacingLeft[v] = true;
                                ce.visitorIsChild[v] = false;
                            }
                            allOut = false;
                            break;
                        } else if (ce.visitorX[v] > house.x - 16.0f * S) {
                            ce.visitorX[v] -= 25.0f * S * dt;
                            ce.visitorWalk[v] += dt * 7.5f;
                            if (v == ce.visitorCount - 1) allOut = false;
                        }
                    }
                    if (allOut) { ce.subPhase = 1; ce.subTimer = 0.0f; }
                }
            } else if (ce.subPhase == 1) {
                bool allIn = true;
                bool anyAtDoor = false;
                for (int v = 0; v < ce.visitorCount; ++v) {
                    if (!ce.visitorVisible[v]) continue;
                    // Walk all the way up to the closed door FIRST -> open door by hand -> step inside once open!
                    float goalX = ce.carX + ce.carDir * ((v == 0) ? 10.0f : -10.8f) * S;
                    if (ce.visitorX[v] > goalX + 1.5f * S) {
                        ce.visitorX[v] -= 26.0f * S * dt;
                        ce.visitorWalk[v] += dt * 7.5f;
                        allIn = false;
                    } else {
                        ce.visitorX[v] = goalX;
                        anyAtDoor = true;
                        if (ce.doorOpenAmt >= 0.88f) {
                            ce.visitorVisible[v] = false;
                            ce.seatedMask |= (1u << v);
                            if (sound) sound->triggerSfx(SFX_CAR_DOOR, 0.78f);
                        } else {
                            allIn = false;
                        }
                    }
                }
                if (anyAtDoor) ce.doorOpenAmt = fminf(1.0f, ce.doorOpenAmt + dt * 2.6f);
                if (allIn) { ce.subPhase = 2; ce.subTimer = 0.0f; ce.seatbeltProg = 0.0f; }
            } else if (ce.subPhase == 2) {
                // Close door -> fasten seatbelt -> start engine!
                ce.doorOpenAmt = fmaxf(0.0f, ce.doorOpenAmt - dt * 2.8f);
                if (ce.subTimer > 0.35f) ce.seatbeltProg = fminf(1.0f, (ce.subTimer - 0.35f) / 0.75f);
                if (ce.subTimer > 1.15f) { ce.engineRunning = true; ce.engineAudioLevel = 0.25f; }
                if (ce.subTimer >= 1.95f) { ce.subPhase = 3; ce.subTimer = 0.0f; ce.turnProgress = 0.0f; }
            } else if (ce.subPhase == 3) {
                // Realistic 3-point turn with steering wheel & inner-wheel-difference curve!
                if (updateRealisticUTurn(ce.parkX, ce.parkY, -1)) {
                    ce.subPhase = 4; ce.subTimer = 0.0f; ce.carSpeed = 18.0f * S;
                }
            } else if (ce.subPhase == 4) {
                // Step on accelerator -> exhaust smoke puffs & smooth exit!
                ce.carSpeed = fminf(98.0f * S, ce.carSpeed + 42.0f * S * dt);
                ce.carX -= ce.carSpeed * dt;
                ce.engineAudioLevel = constrain(ce.carSpeed / (90.0f * S), 0.20f, 0.78f);
                if (ce.carX < -115.0f * S) {
                    ce.mode = 0; ce.subPhase = 0; ce.carX = W * 0.568f; ce.carY = house.y + 20.0f * S;
                    ce.carSpeed = 0.0f; ce.engineRunning = false; ce.seatedMask = 0;
                }
            }
        } else if (ce.mode == 4) {
            // 3-PERSON FAMILY ROAD TRIP: Dad, Mom & Child walk out -> open doors -> Child sits in REAR seat -> fasten seatbelts -> engine start -> 3-point turn -> accelerate away with exhaust!
            if (ce.subPhase == 0) {
                ce.visitorCount = 3; // 0:Dad (front), 1:Mom (front), 2:Child (REAR SEAT!)
                if (house.doorOpen >= 0.80f) {
                    bool allOut = true;
                    for (int v = 0; v < 3; ++v) {
                        if (!ce.visitorVisible[v]) {
                            bool prevClear = (v == 0) || (ce.visitorVisible[v - 1] && ce.visitorX[v - 1] < house.x - 13.0f * S);
                            if (prevClear) {
                                ce.visitorVisible[v] = true;
                                ce.visitorX[v] = house.x + 4.0f * S;
                                ce.visitorFacingLeft[v] = true;
                                ce.visitorIsChild[v] = (v == 2);
                            }
                            allOut = false;
                            break;
                        } else if (ce.visitorX[v] > house.x - 16.0f * S) {
                            ce.visitorX[v] -= 26.0f * S * dt;
                            ce.visitorWalk[v] += dt * 7.8f;
                            if (v == 2) allOut = false;
                        }
                    }
                    if (allOut) { ce.subPhase = 1; ce.subTimer = 0.0f; }
                }
            } else if (ce.subPhase == 1) {
                bool allBoarded = true;
                bool anyAtDoor = false;
                for (int v = 0; v < 3; ++v) {
                    if (!ce.visitorVisible[v]) continue;
                    // Walk all the way up to closed door FIRST -> open door by hand -> step inside once open!
                    float goalX = ce.carX + ce.carDir * ((v == 2) ? -10.8f : (v == 0 ? 10.0f : 6.5f)) * S;
                    if (ce.visitorX[v] > goalX + 1.5f * S) {
                        ce.visitorX[v] -= 28.0f * S * dt;
                        ce.visitorWalk[v] += dt * 7.8f;
                        allBoarded = false;
                    } else {
                        ce.visitorX[v] = goalX;
                        anyAtDoor = true;
                        if (ce.doorOpenAmt >= 0.88f) {
                            ce.visitorVisible[v] = false;
                            ce.seatedMask |= (1u << v); // bit2 = Child visibly seated in back seat!
                            if (sound) sound->triggerSfx(SFX_CAR_DOOR, 0.80f);
                        } else {
                            allBoarded = false;
                        }
                    }
                }
                if (anyAtDoor) ce.doorOpenAmt = fminf(1.0f, ce.doorOpenAmt + dt * 2.6f);
                if (allBoarded) {
                    ce.subPhase = 2; ce.subTimer = 0.0f; ce.seatbeltProg = 0.0f;
                }
            } else if (ce.subPhase == 2) {
                // Shut doors -> fasten seatbelts -> start engine (gentle startup rumble + exhaust puff)!
                ce.doorOpenAmt = fmaxf(0.0f, ce.doorOpenAmt - dt * 2.8f);
                if (ce.subTimer > 0.40f) ce.seatbeltProg = fminf(1.0f, (ce.subTimer - 0.40f) / 0.80f);
                if (ce.subTimer > 1.25f) { ce.engineRunning = true; ce.braking = true; ce.engineAudioLevel = 0.28f; }
                if (ce.subTimer >= 2.20f) {
                    ce.familyCarParked = false;
                    ce.subPhase = 3; ce.subTimer = 0.0f; ce.turnProgress = 0.0f;
                }
            } else if (ce.subPhase == 3) {
                // Realistic 3-point steering turn with inner-wheel-difference arc!
                if (updateRealisticUTurn(ce.parkX, ce.parkY, -1)) {
                    ce.subPhase = 4; ce.subTimer = 0.0f; ce.carSpeed = 18.0f * S;
                }
            } else if (ce.subPhase == 4) {
                // Press accelerator -> exhaust smoke & smooth departure!
                ce.carSpeed = fminf(102.0f * S, ce.carSpeed + 40.0f * S * dt);
                ce.carX -= ce.carSpeed * dt;
                ce.engineAudioLevel = constrain(ce.carSpeed / (90.0f * S), 0.22f, 0.80f);
                if (ce.carX < -115.0f * S) {
                    ce.mode = 5; ce.subPhase = 0; ce.subTimer = 0.0f;
                    ce.engineRunning = false;
                    house.isLightsOn = false;
                    for (int m = 0; m < 3; ++m) house.indoor[m].curRoom = 0;
                }
            }
        } else if (ce.mode == 5) {
            // Family away on road trip (2.0 - 4.5 real hours!): house dark & quiet, car gone!
            house.isLightsOn = false;
            ce.familyCarParked = false;
            ce.engineRunning = false;
            ce.stayHoursTimer -= dt;
            if (ce.stayHoursTimer <= 0.0f) {
                triggerFamilyCarTrip();
            }
        } else if (ce.mode == 6) {
            // Family driving back home (headlights/taillights/wipers + brake glow) -> engine off -> doors open -> Dad/Mom/Child walk inside!
            if (ce.subPhase == 0) {
                float dist = ce.parkX - ce.carX;
                ce.carSpeed = constrain(dist * 1.08f, 18.0f * S, 96.0f * S);
                ce.braking = (dist < 78.0f * S);
                ce.carX += ce.carSpeed * dt;
                ce.engineRunning = true;
                ce.engineAudioLevel = constrain(ce.carSpeed / (90.0f * S), 0.15f, 0.75f);
                if (ce.carX >= ce.parkX) {
                    ce.carX = ce.parkX; ce.carSpeed = 0.0f; ce.familyCarParked = true;
                    ce.braking = false; ce.engineRunning = false; ce.seatbeltProg = 0.0f;
                    ce.subPhase = 1; ce.subTimer = 0.0f;
                    if (sound) sound->triggerSfx(SFX_CAR_DOOR, 0.80f);
                }
            } else if (ce.subPhase == 1) {
                ce.doorOpenAmt = fminf(1.0f, ce.doorOpenAmt + dt * 2.8f);
                if (ce.subTimer >= 0.55f) {
                    ce.seatedMask = 0;
                    ce.visitorCount = 3;
                    for (int v = 0; v < 3; ++v) {
                        ce.visitorVisible[v] = true;
                        ce.visitorX[v] = ce.carX + ce.carDir * ((v == 2) ? -10.8f : (v == 0 ? 10.0f : 6.5f)) * S;
                        ce.visitorY[v] = ce.carY + 3.2f * S;
                        ce.visitorFacingLeft[v] = false;
                        ce.visitorIsChild[v] = (v == 2);
                    }
                    ce.subPhase = 2; ce.subTimer = 0.0f;
                }
            } else if (ce.subPhase == 2) {
                if (ce.subTimer > 0.22f) ce.doorOpenAmt = fmaxf(0.0f, ce.doorOpenAmt - dt * 2.4f);
                // Family walks home and enters the open front doorway ONE BY ONE (Dad -> Mom -> Child)!
                int leadV = -1;
                for (int v = 0; v < 3; ++v) {
                    if (ce.visitorVisible[v]) { leadV = v; break; }
                }
                if (leadV < 0) {
                    house.isLightsOn = true;
                    for (int m = 0; m < 3; ++m) house.indoor[m].travelTimer = frand(2.0f, 3.6f);
                    ce.mode = 0; ce.subPhase = 0; ce.subTimer = 0.0f;
                } else {
                    for (int v = leadV + 1; v < 3; ++v) {
                        if (!ce.visitorVisible[v]) continue;
                        float queueX = house.x - (14.0f + (v - leadV - 1) * 12.5f) * S;
                        if (ce.visitorX[v] < queueX) {
                            ce.visitorX[v] += 26.0f * S * dt;
                            ce.visitorWalk[v] += dt * 7.6f;
                        }
                    }
                    // Lead family member walks to doorstep; waits only if door hasn't opened yet, then walks straight inside!
                    if (ce.visitorX[leadV] < house.x - 3.5f * S) {
                        ce.visitorX[leadV] += 28.0f * S * dt;
                        ce.visitorWalk[leadV] += dt * 7.8f;
                    } else if (house.doorOpen >= 0.80f) {
                        ce.visitorX[leadV] += 23.0f * S * dt;
                        ce.visitorWalk[leadV] += dt * 7.5f;
                        if (ce.visitorX[leadV] >= house.x + 11.0f * S) {
                            ce.visitorVisible[leadV] = false;
                        }
                    }
                }
            }
        }
    }

    // =========================================================================
    // 8. HELICOPTERS (Smooth low-altitude flight + ultra-fast realistic rotor blur + beacon!)
    // =========================================================================
    for (auto& h : helicopters) {
        h.x += h.speed * (float)h.direction * dt;
        h.rotorPhase += dt * 115.0f; // Realistic high-speed spinning rotor disc!
        h.blinkPhase += dt * 5.2f;
        h.y += sinf(h.blinkPhase * 0.35f) * 3.8f * S * dt;
        if ((h.direction == 1 && h.x > W + 110.0f * S) || (h.direction == -1 && h.x < -110.0f * S)) {
            h.alive = false;
        }
    }
    helicopters.erase(std::remove_if(helicopters.begin(), helicopters.end(),
                      [](const HelicopterEnt& e) { return !e.alive; }), helicopters.end());

    // =========================================================================
    // 9. RARE EVENT: HELICOPTER LANDING (Pilot Greeting Visit OR Family Scenic Flight!)
    // =========================================================================
    {
        auto& hl = heliLanding;
        if (!hl.active) {
            if (hl.cooldown > 0.0f) hl.cooldown = fmaxf(0.0f, hl.cooldown - dt);
        } else {
            hl.phaseTimer += dt;
            hl.greetAnimT += dt;
            hl.blinkPhase += dt * 5.4f;
            hl.rotorPhase += dt * (7.5f + 110.0f * hl.rotorRpm);
            if (hl.rotorPhase > 6283.0f) hl.rotorPhase -= 6283.0f;

            // Gentle realistic rotor downwash rustling nearby meadow grass while low & spinning fast!
            if (hl.y > H * 0.48f && hl.rotorRpm > 0.45f) {
                float proxG = constrain((hl.y - H * 0.48f) / (H * 0.30f), 0.0f, 1.0f);
                float wash = (0.55f + 0.85f * proxG) * hl.rotorRpm;
                if (targetWindSpeed < wash) targetWindSpeed = wash;
            }

            float doorX = hl.padX + 6.0f * S;
            float greetPilotX = hl.padX + 38.0f * S;
            float greetFamBaseX = hl.padX + 54.0f * S;
            float safeWaveBaseX = hl.padX + 68.0f * S;

            auto moveFamToward = [&](float targetBaseX, float spacing, float speed, bool faceLeftWhenDone) -> bool {
                bool allArrived = true;
                for (int i = 0; i < 3; ++i) {
                    if (!hl.famVisible[i]) continue;
                    float gx = targetBaseX + i * spacing;
                    float dx = gx - hl.famX[i];
                    if (fabsf(dx) > 2.2f * S) {
                        float step = fminf(fabsf(dx), speed * dt);
                        hl.famX[i] += (dx >= 0.0f ? step : -step);
                        hl.famFacingLeft[i] = (dx < 0.0f);
                        hl.famWalk[i] += dt * 7.8f;
                        allArrived = false;
                    } else {
                        hl.famX[i] = gx;
                        hl.famFacingLeft[i] = faceLeftWhenDone;
                    }
                }
                return allArrived;
            };

            if (hl.phase == 0) {
                // Smooth approach from upper-left sky -> decelerate & flare into hover directly above landing pad!
                float dur = 4.2f;
                float u = constrain(hl.phaseTimer / dur, 0.0f, 1.0f);
                float ease = u * u * (3.0f - 2.0f * u);
                hl.dir = 1;
                hl.x = (-90.0f * S) + (hl.padX - (-90.0f * S)) * ease;
                hl.y = (H * 0.16f) + ((hl.padY - 56.0f * S) - (H * 0.16f)) * ease;
                hl.pitch = (u < 0.72f) ? (0.11f * (1.0f - u * 0.6f)) : (-0.08f * sinf(((u - 0.72f) / 0.28f) * 3.14159f));
                hl.rotorRpm = 1.0f;
                if (u >= 1.0f) { hl.phase = 1; hl.phaseTimer = 0.0f; }
            } else if (hl.phase == 1) {
                // Vertical touchdown onto meadow -> rotor spools down smoothly -> side cabin door slides open!
                if (hl.phaseTimer < 2.6f) {
                    float u = hl.phaseTimer / 2.6f;
                    float ease = u * u * (3.0f - 2.0f * u);
                    hl.x = hl.padX + sinf(u * 6.283f) * (1.0f - u) * 2.2f * S;
                    hl.y = (hl.padY - 56.0f * S) + 56.0f * S * ease;
                    hl.pitch = (1.0f - ease) * (-0.03f);
                    hl.rotorRpm = 1.0f;
                } else {
                    hl.x = hl.padX;
                    hl.y = hl.padY;
                    hl.pitch = 0.0f;
                    hl.rotorRpm = fmaxf(0.08f, hl.rotorRpm - dt * 0.44f);
                    if (hl.rotorRpm <= 0.24f) {
                        if (hl.doorOpen < 0.02f && sound) sound->triggerSfx(SFX_CAR_DOOR, 0.76f);
                        hl.doorOpen = fminf(1.0f, hl.doorOpen + dt * 2.4f);
                    }
                    if (hl.doorOpen >= 0.98f && hl.rotorRpm <= 0.09f) {
                        // Pilot steps out right on the near side of the open cabin door + family comes out of house!
                        hl.seatedMask = 0;
                        hl.pilotVisible = true;
                        hl.pilotX = doorX;
                        hl.pilotFacingLeft = false;
                        house.isLightsOn = true;
                        for (int i = 0; i < 3; ++i) {
                            hl.famVisible[i] = true;
                            hl.famX[i] = house.x + i * 7.0f * S;
                            hl.famFacingLeft[i] = true;
                        }
                        hl.famWaving = false;
                        hl.famCelebrating = false;
                        hl.phase = 2;
                        hl.phaseTimer = 0.0f;
                    }
                }
            } else if (hl.phase == 2) {
                // House door opens briefly as family walks out, while pilot walks forward to greet them!
                house.doorOpen = (hl.phaseTimer < 1.1f) ? fminf(1.0f, house.doorOpen + dt * 2.8f)
                                                        : fmaxf(0.0f, house.doorOpen - dt * 2.4f);
                bool pilotArr = true;
                if (hl.pilotX < greetPilotX) {
                    hl.pilotX = fminf(greetPilotX, hl.pilotX + 24.0f * S * dt);
                    hl.pilotWalk += dt * 7.5f;
                    hl.pilotFacingLeft = false;
                    pilotArr = false;
                }
                bool famArr = moveFamToward(greetFamBaseX, 11.5f * S, 28.0f * S, true);
                if (pilotArr && famArr) {
                    hl.famWaving = true;
                    hl.phase = 3;
                    hl.phaseTimer = 0.0f;
                }
            } else if (hl.phase == 3) {
                // Friendly greeting & waving / chatting between Pilot & Family!
                house.doorOpen = fmaxf(0.0f, house.doorOpen - dt * 2.4f);
                hl.pilotFacingLeft = false;
                for (int i = 0; i < 3; ++i) hl.famFacingLeft[i] = true;
                hl.famWaving = true;
                if (hl.phaseTimer >= 4.2f) {
                    hl.famWaving = false;
                    hl.phase = 4;
                    hl.phaseTimer = 0.0f;
                }
            } else if (hl.phase == 4) {
                if (!hl.familyRide) {
                    // Pattern A: Pilot walks back & boards helicopter; family steps safely back & waves!
                    bool pilotIn = !hl.pilotVisible;
                    if (hl.pilotVisible) {
                        if (hl.pilotX > doorX) {
                            hl.pilotX = fmaxf(doorX, hl.pilotX - 24.0f * S * dt);
                            hl.pilotWalk += dt * 7.5f;
                            hl.pilotFacingLeft = true;
                        } else {
                            hl.pilotVisible = false;
                            hl.seatedMask = 0x01;
                            if (sound) sound->triggerSfx(SFX_CAR_DOOR, 0.78f);
                            pilotIn = true;
                        }
                    }
                    bool famSafe = moveFamToward(safeWaveBaseX, 11.0f * S, 26.0f * S, true);
                    if (famSafe) hl.famWaving = true;
                    if (pilotIn && famSafe) {
                        hl.phase = 5;
                        hl.phaseTimer = 0.0f;
                    }
                } else {
                    // Pattern B: Pilot invites Dad, Mom & Child aboard! All 4 walk to open door & board!
                    bool allIn = true;
                    if (hl.pilotVisible) {
                        if (hl.pilotX > doorX) {
                            hl.pilotX = fmaxf(doorX, hl.pilotX - 25.0f * S * dt);
                            hl.pilotWalk += dt * 7.6f;
                            hl.pilotFacingLeft = true;
                            allIn = false;
                        } else {
                            hl.pilotVisible = false;
                            hl.seatedMask |= 0x01;
                            if (sound) sound->triggerSfx(SFX_CAR_DOOR, 0.72f);
                        }
                    }
                    for (int i = 0; i < 3; ++i) {
                        if (!hl.famVisible[i]) continue;
                        if (hl.famX[i] > doorX) {
                            hl.famX[i] = fmaxf(doorX, hl.famX[i] - 26.0f * S * dt);
                            hl.famWalk[i] += dt * 7.8f;
                            hl.famFacingLeft[i] = true;
                            allIn = false;
                        } else {
                            hl.famVisible[i] = false;
                            hl.seatedMask |= (uint8_t)(1u << (i + 1)); // Dad/Mom/Child visibly seated inside!
                            if (sound) sound->triggerSfx(SFX_CAR_DOOR, 0.74f);
                        }
                    }
                    if (allIn) {
                        hl.phase = 5;
                        hl.phaseTimer = 0.0f;
                    }
                }
            } else if (hl.phase == 5) {
                // Close sliding cabin door -> spool rotor up smoothly for liftoff!
                hl.doorOpen = fmaxf(0.0f, hl.doorOpen - dt * 2.5f);
                if (hl.doorOpen <= 0.1f) {
                    hl.rotorRpm = fminf(1.0f, hl.rotorRpm + dt * 0.42f);
                }
                if (hl.rotorRpm >= 0.99f && hl.phaseTimer >= 2.5f) {
                    hl.phase = 6;
                    hl.phaseTimer = 0.0f;
                }
            } else if (hl.phase == 6) {
                // Smooth vertical liftoff -> forward pitch -> climb gracefully away across right sky!
                float t = hl.phaseTimer;
                if (t < 2.2f) {
                    float u = t / 2.2f;
                    float ease = u * u * (3.0f - 2.0f * u);
                    hl.x = hl.padX;
                    hl.y = hl.padY - 58.0f * S * ease;
                    hl.pitch = 0.03f * ease;
                } else {
                    float tf = t - 2.2f;
                    float spdX = fminf(125.0f * S, (22.0f + tf * 38.0f) * S);
                    float spdY = fminf(52.0f * S, (16.0f + tf * 14.0f) * S);
                    hl.x += spdX * dt;
                    hl.y = fmaxf(H * 0.12f, hl.y - spdY * dt);
                    hl.pitch = 0.11f;
                }
                if (!hl.familyRide) {
                    // Family waves while helicopter climbs, then walks back inside once it's high & far!
                    if (hl.x > W * 0.78f) {
                        hl.famWaving = false;
                        bool allBack = true;
                        for (int i = 0; i < 3; ++i) {
                            if (!hl.famVisible[i]) continue;
                            if (hl.famX[i] < house.x - 2.0f * S) {
                                hl.famX[i] += 28.0f * S * dt;
                                hl.famWalk[i] += dt * 7.8f;
                                hl.famFacingLeft[i] = false;
                                allBack = false;
                            } else {
                                hl.famVisible[i] = false;
                            }
                            if (fabsf(hl.famX[i] - house.x) < 28.0f * S) house.doorOpen = fminf(1.0f, house.doorOpen + dt * 2.8f);
                        }
                        if (allBack && hl.x > W + 115.0f * S) {
                            hl.active = false;
                            for (int m = 0; m < 3; ++m) house.indoor[m].travelTimer = frand(2.0f, 3.8f);
                        }
                    }
                } else if (hl.x > W + 115.0f * S) {
                    // Enter scenic distant flyover across the sky!
                    hl.phase = 7;
                    hl.phaseTimer = 0.0f;
                    hl.dir = -1;
                    hl.x = W + 95.0f * S;
                    hl.y = H * 0.14f;
                    hl.pitch = -0.09f;
                }
            } else if (hl.phase == 7) {
                // Scenic Family Helicopter Flight cruising high from right to left across the mountains!
                hl.x -= 82.0f * S * dt;
                hl.y = H * 0.14f + sinf(hl.phaseTimer * 1.4f) * 5.0f * S;
                hl.rotorRpm = 1.0f;
                if (hl.x < -110.0f * S && hl.phaseTimer >= 10.0f) {
                    hl.phase = 8;
                    hl.phaseTimer = 0.0f;
                    hl.dir = 1;
                    hl.x = -90.0f * S;
                    hl.y = H * 0.16f;
                }
            } else if (hl.phase == 8) {
                // Return descent -> gentle touchdown -> spool-down -> open door for happy family disembark!
                if (hl.phaseTimer < 4.0f) {
                    float u = hl.phaseTimer / 4.0f;
                    float ease = u * u * (3.0f - 2.0f * u);
                    hl.x = (-90.0f * S) + (hl.padX - (-90.0f * S)) * ease;
                    hl.y = (H * 0.16f) + ((hl.padY - 56.0f * S) - (H * 0.16f)) * ease;
                    hl.pitch = (u < 0.72f) ? 0.09f : (-0.07f * sinf(((u - 0.72f) / 0.28f) * 3.14159f));
                    hl.rotorRpm = 1.0f;
                } else if (hl.phaseTimer < 6.6f) {
                    float u = (hl.phaseTimer - 4.0f) / 2.6f;
                    float ease = u * u * (3.0f - 2.0f * u);
                    hl.x = hl.padX;
                    hl.y = (hl.padY - 56.0f * S) + 56.0f * S * ease;
                    hl.pitch = (1.0f - ease) * (-0.03f);
                    hl.rotorRpm = 1.0f;
                } else {
                    hl.x = hl.padX;
                    hl.y = hl.padY;
                    hl.pitch = 0.0f;
                    hl.rotorRpm = fmaxf(0.08f, hl.rotorRpm - dt * 0.44f);
                    if (hl.rotorRpm <= 0.24f) {
                        if (hl.doorOpen < 0.02f && sound) sound->triggerSfx(SFX_CAR_DOOR, 0.76f);
                        hl.doorOpen = fminf(1.0f, hl.doorOpen + dt * 2.4f);
                    }
                    if (hl.doorOpen >= 0.98f && hl.rotorRpm <= 0.09f) {
                        hl.seatedMask = 0;
                        hl.pilotVisible = true;
                        hl.pilotX = doorX;
                        hl.pilotFacingLeft = false;
                        for (int i = 0; i < 3; ++i) {
                            hl.famVisible[i] = true;
                            hl.famX[i] = doorX + (i + 1) * 5.0f * S;
                            hl.famFacingLeft[i] = false;
                        }
                        hl.famCelebrating = true;
                        hl.famWaving = false;
                        hl.phase = 9;
                        hl.phaseTimer = 0.0f;
                    }
                }
            } else if (hl.phase == 9) {
                // Family & Pilot step away from cabin -> joyful thank-you waves & excited child hops!
                bool pilotArr = true;
                if (hl.pilotX < greetPilotX) {
                    hl.pilotX = fminf(greetPilotX, hl.pilotX + 24.0f * S * dt);
                    hl.pilotWalk += dt * 7.5f;
                    hl.pilotFacingLeft = false;
                    pilotArr = false;
                }
                bool famArr = moveFamToward(greetFamBaseX, 11.5f * S, 26.0f * S, true);
                if (pilotArr && famArr) {
                    hl.famWaving = true;
                    if (hl.phaseTimer >= 4.4f) {
                        hl.famCelebrating = false;
                        hl.phase = 10;
                        hl.phaseTimer = 0.0f;
                    }
                }
            } else if (hl.phase == 10) {
                // Pilot walks back & reboards cabin -> door shuts; family moves safely back & waves!
                bool pilotIn = !hl.pilotVisible;
                if (hl.pilotVisible) {
                    if (hl.pilotX > doorX) {
                        hl.pilotX = fmaxf(doorX, hl.pilotX - 24.0f * S * dt);
                        hl.pilotWalk += dt * 7.5f;
                        hl.pilotFacingLeft = true;
                    } else {
                        hl.pilotVisible = false;
                        hl.seatedMask = 0x01;
                        if (sound) sound->triggerSfx(SFX_CAR_DOOR, 0.78f);
                        pilotIn = true;
                    }
                }
                bool famSafe = moveFamToward(safeWaveBaseX, 11.0f * S, 26.0f * S, true);
                if (famSafe) hl.famWaving = true;
                if (pilotIn && famSafe) {
                    hl.phase = 11;
                    hl.phaseTimer = 0.0f;
                }
            } else if (hl.phase == 11) {
                hl.doorOpen = fmaxf(0.0f, hl.doorOpen - dt * 2.5f);
                if (hl.doorOpen <= 0.1f) {
                    hl.rotorRpm = fminf(1.0f, hl.rotorRpm + dt * 0.42f);
                }
                if (hl.rotorRpm >= 0.99f && hl.phaseTimer >= 2.4f) {
                    hl.phase = 12;
                    hl.phaseTimer = 0.0f;
                }
            } else if (hl.phase == 12) {
                // Final takeoff & climb away -> family waves goodbye then walks happily home!
                float t = hl.phaseTimer;
                if (t < 2.2f) {
                    float u = t / 2.2f;
                    float ease = u * u * (3.0f - 2.0f * u);
                    hl.x = hl.padX;
                    hl.y = hl.padY - 58.0f * S * ease;
                    hl.pitch = 0.03f * ease;
                } else {
                    float tf = t - 2.2f;
                    hl.x += fminf(125.0f * S, (22.0f + tf * 38.0f) * S) * dt;
                    hl.y = fmaxf(H * 0.12f, hl.y - fminf(52.0f * S, (16.0f + tf * 14.0f) * S) * dt);
                    hl.pitch = 0.11f;
                }
                if (hl.x > W * 0.78f) {
                    hl.famWaving = false;
                    bool allBack = true;
                    for (int i = 0; i < 3; ++i) {
                        if (!hl.famVisible[i]) continue;
                        if (hl.famX[i] < house.x - 2.0f * S) {
                            hl.famX[i] += 28.0f * S * dt;
                            hl.famWalk[i] += dt * 7.8f;
                            hl.famFacingLeft[i] = false;
                            allBack = false;
                        } else {
                            hl.famVisible[i] = false;
                        }
                        if (fabsf(hl.famX[i] - house.x) < 28.0f * S) house.doorOpen = fminf(1.0f, house.doorOpen + dt * 2.8f);
                    }
                    if (allBack && hl.x > W + 115.0f * S) {
                        hl.active = false;
                        house.isLightsOn = true;
                        for (int m = 0; m < 3; ++m) house.indoor[m].travelTimer = frand(2.0f, 3.8f);
                    }
                }
            }
        }
    }

    // =========================================================================
    // 10. SERENE DRIFTING AIRSHIP / BLIMP (飛行船) & RARE HALLOWEEN FLYING WITCH (空飛ぶ魔女!)
    // =========================================================================
    if (airship.alive) {
        airship.bobPhase += dt * 1.15f;
        airship.propPhase += dt * 28.0f;
        airship.x += airship.speed * (float)airship.direction * dt;
        airship.y = airship.baseY + sinf(airship.bobPhase) * 4.2f * S;
        if ((airship.direction == 1 && airship.x > W + 115.0f * S) ||
            (airship.direction == -1 && airship.x < -115.0f * S)) {
            airship.alive = false;
        }
    }

    if (!witch.active) {
        if (witch.cooldown > 0.0f) witch.cooldown = fmaxf(0.0f, witch.cooldown - dt);
    } else {
        witch.wavePhase += dt * 2.35f;
        witch.x += witch.speed * (float)witch.dir * dt;
        witch.y = witch.baseY + sinf(witch.wavePhase) * 14.0f * S;
        witch.sparkleAccum += dt;
        if (witch.sparkleAccum >= 0.055f) {
            witch.sparkleAccum = 0.0f;
            for (int i = 0; i < 20; ++i) {
                if (!witch.sparkles[i].active) {
                    witch.sparkles[i] = {
                        true,
                        witch.x - witch.dir * 22.0f * S + frand(-2.5f, 2.5f) * S,
                        witch.y + 3.0f * S + frand(-2.5f, 2.5f) * S,
                        -witch.dir * frand(12.0f, 24.0f) * S,
                        frand(-8.0f, 12.0f) * S,
                        0.0f, frand(0.55f, 1.05f), (uint8_t)(esp_random() % 3)
                    };
                    break;
                }
            }
        }
        for (int i = 0; i < 20; ++i) {
            auto& sp = witch.sparkles[i];
            if (!sp.active) continue;
            sp.age += dt;
            sp.x += sp.vx * dt;
            sp.y += sp.vy * dt;
            if (sp.age >= sp.maxAge) sp.active = false;
        }
        if ((witch.dir == 1 && witch.x > W + 100.0f * S) ||
            (witch.dir == -1 && witch.x < -100.0f * S)) {
            witch.active = false;
        }
    }

    // 11. NOCTURNAL / CREPUSCULAR BATS (コウモリ — agile fluttering insect-hunting swoops, roosts before daylight!)
    if (!bats.empty()) {
        bool daylightRoost = (currentHourFloat >= 5.25f && currentHourFloat < 17.30f);
        for (auto& b : bats) {
            b.wingPhase += dt * b.wingRate;
            b.dartPhase += dt * 2.75f;
            float dartSurge = 1.0f + 0.24f * sinf(b.dartPhase * 1.7f) + (daylightRoost ? 0.65f : 0.0f);
            b.x += b.speed * dartSurge * (float)b.dir * dt;
            float swoop = sinf(b.dartPhase) * 15.0f * S + sinf(b.dartPhase * 2.35f + 1.1f) * 7.5f * S;
            b.y = constrain(b.baseY + swoop, H * 0.06f, H * 0.54f);
            if ((b.dir == 1 && b.x > W + 45.0f * S) || (b.dir == -1 && b.x < -45.0f * S)) {
                b.alive = false;
            }
        }
        bats.erase(std::remove_if(bats.begin(), bats.end(), [](const BatEnt& e){ return !e.alive; }), bats.end());
    }

    // 12. RARE CUTE SHY NIGHT GHOST (テレサ-style round bashful glowing ghost that covers its eyes when watched!)
    if (!cuteGhost.active) {
        if (isNight && !rainy && !isSevereWeather() && !ufo.active && !santa.active && !witch.active) {
            if (frand() < 0.00055f * dt) {
                spawnCuteGhost();
            }
        }
    } else {
        auto& g = cuteGhost;
        g.life += dt;
        g.bobPhase += dt * 2.6f;
        g.gigglePhase += dt * 5.5f;

        // Check if anyone outside (human or pet dog) is near & facing toward the ghost -> instant shy Boo reaction!
        bool watchedBySomeone = false;
        for (const auto& r : house.residents) {
            if (!r.alive || !r.isVisible) continue;
            float dx = g.x - r.x;
            if (fabsf(dx) < 170.0f * S && ((dx > 0.0f && !r.facingLeft) || (dx < 0.0f && r.facingLeft))) {
                watchedBySomeone = true;
                break;
            }
        }
        if (!watchedBySomeone && petDog.state != 0) {
            float dx = g.x - petDog.x;
            if (fabsf(dx) < 150.0f * S && ((dx > 0.0f && petDog.faceDir > 0.2f) || (dx < 0.0f && petDog.faceDir < -0.2f))) {
                watchedBySomeone = true;
            }
        }

        g.shyTimer -= dt;
        if (watchedBySomeone) {
            g.shyCovering = true;
            g.shyTimer = fmaxf(g.shyTimer, 1.4f);
        } else if (g.shyTimer <= 0.0f) {
            g.shyCovering = !g.shyCovering;
            g.shyTimer = g.shyCovering ? frand(2.2f, 3.6f) : frand(3.6f, 6.2f);
        }
        float tgtShy = g.shyCovering ? 1.0f : 0.0f;
        g.shyBlend += (tgtShy - g.shyBlend) * fminf(1.0f, dt * 6.5f);

        float spdMul = 1.0f - g.shyBlend * 0.88f; // Freezes shyly when covering its eyes!
        g.x += g.vx * spdMul * dt;
        g.y = g.baseY + sinf(g.bobPhase) * 11.0f * S;

        float fadeIn  = constrain(g.life / 1.8f, 0.0f, 1.0f);
        float fadeOut = constrain((g.maxLife - g.life) / 2.2f, 0.0f, 1.0f);
        g.alpha = fminf(fadeIn, fadeOut) * (0.94f - g.shyBlend * 0.32f);
        if (g.life >= g.maxLife || !isNight ||
            (g.dir == 1 && g.x > W + 52.0f * S) || (g.dir == -1 && g.x < -52.0f * S)) {
            g.active = false;
        }
    }

    // 13. FEEDING EVENT (Pond Ducks & Koi + Meadow Pigeons & Chickens!)
    if (feedEvent.active) {
        if (feedEvent.throwAnim > 0.0f) feedEvent.throwAnim = fmaxf(0.0f, feedEvent.throwAnim - dt * 1.8f);
        // Update parabolic feed pellets
        for (int i = 0; i < 14; ++i) {
            auto& fp = feedEvent.pellets[i];
            if (!fp.active) continue;
            fp.age += dt;
            if (!fp.landed) {
                fp.x += fp.vx * dt;
                fp.vy += 125.0f * S * dt;
                fp.y += fp.vy * dt;
                if (fp.y >= fp.targetY) {
                    fp.y = fp.targetY;
                    fp.landed = true;
                    if (fp.inWater) {
                        spawnPondRipple(fp.x, fp.y, 14.0f * S, 1.8f);
                        if (sound && frand() < 0.45f) sound->triggerSfx(SFX_BOBBER_PLOP, 0.34f);
                    }
                }
            } else if (fp.inWater) {
                fp.x += sinf(pond.ripplePhase * 1.5f + i) * 1.4f * S * dt;
            }
            if (fp.age >= 15.0f) fp.active = false;
        }

        ResidentEnt* feeder = nullptr;
        for (auto& r : house.residents) {
            if (r.alive && r.action == RES_ACT_FEEDING) { feeder = &r; break; }
        }
        if (!feeder) {
            bool anyLeft = false;
            for (int i = 0; i < 14; ++i) if (feedEvent.pellets[i].active) { anyLeft = true; break; }
            if (!anyLeft) feedEvent.active = false;
        } else if (feeder->state == 4) {
            feeder->facingLeft = true;
            feeder->timer = fmaxf(feeder->timer, 3.0f);
            feedEvent.feederX = feeder->x;
            feedEvent.feederY = feeder->y;
            feedEvent.timer += dt;

            if (feedEvent.stage == 0) {
                feedEvent.stage = 1;
                feedEvent.timer = 1.8f; // Toss first handful promptly upon arriving!
            } else if (feedEvent.stage == 1) {
                if (feedEvent.timer >= 2.5f) {
                    feedEvent.timer = 0.0f;
                    feedEvent.throwAnim = 1.0f;
                    if (sound) sound->triggerSfx(SFX_FRISBEE_THROW, 0.42f);
                    int nSpawn = 3 + (int)(esp_random() % 2);
                    for (int k = 0; k < nSpawn; ++k) {
                        for (int slot = 0; slot < 14; ++slot) {
                            if (feedEvent.pellets[slot].active) continue;
                            auto& fp = feedEvent.pellets[slot];
                            fp.active = true;
                            fp.landed = false;
                            fp.age = 0.0f;
                            fp.x = feeder->x - 5.0f * feeder->scale;
                            fp.y = feeder->y - 14.0f * feeder->scale;
                            if (feedEvent.mode == 0) {
                                // Toss into the pond where ducks & koi swim!
                                fp.inWater = true;
                                float dstX = pond.cx + frand(-pond.rx * 0.25f, pond.rx * 0.62f);
                                float dstY = pond.cy + frand(-pond.ry * 0.48f, pond.ry * 0.48f);
                                float flightT = frand(0.55f, 0.85f);
                                fp.targetY = dstY;
                                fp.vx = (dstX - fp.x) / flightT;
                                fp.vy = (dstY - fp.y - 0.5f * 125.0f * S * flightT * flightT) / flightT;
                            } else {
                                // Scatter golden seeds onto the dry grass in front of the feeder!
                                fp.inWater = false;
                                float dstX = constrain(feeder->x - frand(22.0f, 74.0f) * S, W * 0.37f, W * 0.88f);
                                float dstY = constrain(feeder->y + frand(-8.0f, 14.0f) * S, H * 0.72f, H * 0.85f);
                                float flightT = frand(0.45f, 0.72f);
                                fp.targetY = dstY;
                                fp.vx = (dstX - fp.x) / flightT;
                                fp.vy = (dstY - fp.y - 0.5f * 125.0f * S * flightT * flightT) / flightT;
                            }
                            break;
                        }
                    }
                    if (feedEvent.throwsLeft > 1) {
                        feedEvent.throwsLeft--;
                    } else {
                        feedEvent.stage = 2;
                        feedEvent.timer = 0.0f;
                    }
                }
            } else if (feedEvent.stage == 2) {
                // Watch fondly as ducks/koi or pigeons/chickens finish eating & gather happily around the feeder!
                if (feedEvent.timer >= 5.2f) {
                    feeder->timer = 0.0f; // Walk happily home!
                }
            }
        }
    }

    // 14. SEASONAL BUG-CATCHING EVENT (Summer Night: Beetles/Stags on tree; Spring Day: Butterfly chase!)
    if (!bugCatch.active) {
        if (house.residents.empty() && !isFamilyAwayByCar() && !rainy && !isSevereWeather() &&
            !santa.active && !carEvent.visitorInside) {
            if (activeSeason == SEASON_SUMMER && currentHourFloat >= 18.5f && currentHourFloat <= 21.3f) {
                bool hasTreeBug = false;
                for (const auto& ins : insects) {
                    if (ins.alive && (ins.type == INSECT_BEETLE || ins.type == INSECT_STAG)) { hasTreeBug = true; break; }
                }
                if (hasTreeBug && frand() < 0.008f * dt) triggerBugCatching(1);
            } else if (activeSeason == SEASON_SPRING && currentHourFloat >= 9.0f && currentHourFloat <= 16.5f) {
                bool hasButterfly = false;
                for (const auto& ins : insects) {
                    if (ins.alive && ins.type == INSECT_BUTTERFLY && ins.x > W * 0.36f && ins.x < W * 0.88f) { hasButterfly = true; break; }
                }
                if (hasButterfly && frand() < 0.006f * dt) triggerBugCatching(0);
            }
        }
    } else {
        ResidentEnt* catcher = nullptr;
        for (auto& r : house.residents) {
            if (r.alive && r.action == RES_ACT_BUG_CATCH) { catcher = &r; break; }
        }
        if (!catcher) {
            bugCatch.active = false;
        } else {
            // Keep target insect alive & tracked while approaching!
            InsectEnt* tgtBug = (bugCatch.targetInsectIdx >= 0 && bugCatch.targetInsectIdx < (int)insects.size() &&
                                 insects[bugCatch.targetInsectIdx].alive)
                                    ? &insects[bugCatch.targetInsectIdx] : nullptr;
            if (tgtBug && !bugCatch.caughtSuccess) {
                tgtBug->life = fminf(tgtBug->life, tgtBug->maxLife * 0.55f); // Don't vanish mid-approach!
                bugCatch.bugX = tgtBug->x;
                bugCatch.bugY = tgtBug->y;
                if (!bugCatch.isNightTreeMode && catcher->state == 3) {
                    // Chase live butterfly dynamically across dry meadow!
                    catcher->targetX = constrain(tgtBug->x - (tgtBug->x >= catcher->x ? 18.0f : -18.0f) * S, W * 0.38f, W * 0.88f);
                }
            }

            if (catcher->state == 4) {
                catcher->timer = fmaxf(catcher->timer, 3.0f);
                bugCatch.timer += dt;
                if (bugCatch.stage == 0) {
                    bugCatch.stage = 1;
                    bugCatch.timer = 0.0f;
                    bugCatch.swingProg = 0.0f;
                } else if (bugCatch.stage == 1) {
                    // Stage 1: Quietly creeping / aiming bug net toward the insect!
                    catcher->facingLeft = (bugCatch.bugX < catcher->x);
                    if (!bugCatch.isNightTreeMode && tgtBug) {
                        // Spring butterfly: keep hopping closer if butterfly drifted slightly!
                        float dx = tgtBug->x - catcher->x;
                        if (fabsf(dx) > 26.0f * S) {
                            catcher->x = constrain(catcher->x + (dx > 0 ? 1.0f : -1.0f) * 42.0f * S * dt, W * 0.38f, W * 0.90f);
                        }
                    }
                    float aimDur = bugCatch.isNightTreeMode ? 1.85f : 1.05f;
                    if (bugCatch.timer >= aimDur) {
                        bugCatch.stage = 2;
                        bugCatch.timer = 0.0f;
                        bugCatch.swingProg = 0.0f;
                        if (sound) sound->triggerSfx(SFX_ROPE_SWISH, 0.72f);
                    }
                } else if (bugCatch.stage == 2) {
                    // Stage 2: Crisp overhead-to-forward bug-net swing "えいっ!" (0.65s)
                    bugCatch.swingProg = constrain(bugCatch.timer / 0.65f, 0.0f, 1.0f);
                    if (!bugCatch.isNightTreeMode) {
                        catcher->y = catcher->baseY - sinf(bugCatch.swingProg * 3.1415926f) * 7.5f * catcher->scale;
                    }
                    if (bugCatch.swingProg >= 0.62f && !bugCatch.caughtSuccess) {
                        bugCatch.caughtSuccess = true;
                        if (tgtBug) {
                            bugCatch.caughtType = tgtBug->type;
                            bugCatch.caughtColorIdx = tgtBug->colorIdx;
                            tgtBug->alive = false;
                        }
                        if (sound) sound->triggerSfx(SFX_TAG_POP, 0.85f);
                        for (int h = 0; h < 2 && loveEffects.size() < 20; ++h) {
                            LoveEffectEnt lv;
                            lv.x = catcher->x + frand(-6.0f, 6.0f) * S;
                            lv.y = catcher->y - 26.0f * catcher->scale;
                            lv.age = 0.0f; lv.maxAge = 2.1f; lv.baseScale = 0.68f; lv.swayPhase = frand(0, 6.283f); lv.alive = true;
                            loveEffects.push_back(lv);
                        }
                    }
                    if (bugCatch.timer >= 0.65f) {
                        catcher->y = catcher->baseY;
                        bugCatch.stage = 3;
                        bugCatch.timer = 0.0f;
                    }
                } else if (bugCatch.stage == 3) {
                    // Stage 3: Joyful celebration jump! Summer beetle goes proudly into bug cage; Spring butterfly is admired & kindly set free!
                    if (bugCatch.timer < 1.8f) {
                        catcher->y = catcher->baseY - fabsf(sinf(bugCatch.timer * 7.8f)) * 7.2f * catcher->scale;
                    } else {
                        catcher->y = catcher->baseY;
                    }
                    if (!bugCatch.isNightTreeMode && !bugCatch.releasedButterfly && bugCatch.timer >= 2.1f) {
                        bugCatch.releasedButterfly = true;
                        // Kindly release the spring butterfly so it flutters happily back up into the sky!
                        InsectEnt freeBf;
                        freeBf.type = INSECT_BUTTERFLY;
                        freeBf.x = catcher->x + (catcher->facingLeft ? -10.0f : 10.0f) * S;
                        freeBf.y = catcher->y - 22.0f * catcher->scale;
                        freeBf.baseY = freeBf.y - 28.0f * S;
                        freeBf.vx = (catcher->facingLeft ? -34.0f : 34.0f) * S;
                        freeBf.vy = -18.0f * S;
                        freeBf.dir = catcher->facingLeft ? -1 : 1;
                        freeBf.colorIdx = bugCatch.caughtColorIdx;
                        freeBf.scale = 1.05f * S;
                        freeBf.maxLife = 16.0f;
                        insects.push_back(freeBf);
                    }
                    if (bugCatch.timer >= 3.2f) {
                        catcher->y = catcher->baseY;
                        catcher->timer = 0.0f; // Walk proudly home!
                    }
                }
            }
        }
    }
}

// =========================================================================
// DRAWING: WIDE SCENIC RIVER & POND + REALISTIC SUN/MOON/SKY/BIRD/PLANE REFLECTIONS!
// =========================================================================
void NatureScene::drawPondAndStream(uint16_t* fb, bool isNight) {
    float cx = pond.cx, cy = pond.cy, rx = pond.rx, ry = pond.ry;
    uint16_t skyRef = skyLut[min(H - 1, (int)(H * 0.36f))];
    uint16_t skyHor = skyLut[min(H - 1, (int)(H * 0.60f))];
    // Full smooth atmospheric night blending so the night pond melts harmoniously into the dark meadow & night sky!
    float nb = constrain(nightBlend, 0.0f, 1.0f);
    float nightMute = 1.0f - nb * 0.58f;
    uint16_t dayDeep   = lerp565(rgb565(24, 82, 144), skyRef, 0.24f);
    uint16_t dayMid    = lerp565(rgb565(54, 148, 222), skyHor, 0.34f);
    uint16_t nightDeep = lerp565(rgb565(6, 13, 25), skyRef, 0.28f);
    uint16_t nightMid  = lerp565(rgb565(11, 22, 40), skyHor, 0.30f);
    uint16_t deepWater = lerp565(dayDeep, nightDeep, nb);
    uint16_t midWater  = lerp565(dayMid,  nightMid,  nb);
    uint16_t sheenCol  = lerp565(rgb565(184, 232, 255), rgb565(36, 54, 82), nb * 0.96f);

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
    // Calm, steady incremental phase (NEVER multiplied by changing wind speed!)
    float wp = pond.ripplePhase;

    // 1. Continuous Winding Countryside River ("左奥まで途切れず続く川＆池へ自然に広がる河口・つなぎめ")!
    auto evalRiverPt = [&](float t, float& ox, float& oy, float& obw, float& obh) {
        // Flows continuously from BEYOND the upper-left edge (x = -44*S, never pinching abruptly thin!)
        // and flares organically into a wide river mouth seamlessly merging into the pond basin!
        float ease = t * t * (3.0f - 2.0f * t);
        float flare = powf(fmaxf(0.0f, (t - 0.56f) / 0.44f), 1.55f);
        ox = -44.0f * S + t * (cx - rx * 0.02f + 44.0f * S) + sinf(t * 5.2f) * 14.0f * S * (1.0f - flare * 0.85f);
        oy = (H * 0.658f) + ease * (cy - H * 0.658f) + sinf(t * 4.2f) * 9.5f * S * (1.0f - flare * 0.80f);
        obw = (22.0f + t * 34.0f + flare * (rx * 0.58f / S)) * S;
        obh = (8.2f  + t * 11.5f + flare * (ry * 0.58f / S)) * S;
    };
    uint16_t shallowTurq = lerp565(rgb565(84, 174, 228), rgb565(12, 24, 42), nb * 0.96f);
    uint16_t foamWhite   = lerp565(rgb565(228, 246, 255), rgb565(42, 62, 92), nb * 0.95f);
    (void)shallowTurq;
    // 1a. Fast seamless river channel flaring organically into the pond basin (16 segments, zero overdraw lag!)
    for (int seg = 0; seg < 16; ++seg) {
        float t = (float)seg / 15.0f;
        float bx, by, bw, bh, nx, ny, nbw, nbh;
        evalRiverPt(t, bx, by, bw, bh);
        evalRiverPt(fminf(1.0f, t + 0.06f), nx, ny, nbw, nbh);
        float tang = atan2f(ny - by, nx - bx);
        uint16_t segCol = lerp565(deepWater, midWater, 0.34f + 0.54f * t);
        // Main continuous river body + subtle deeper centerline thalweg (capped width so pond basin isn't overdrawn 10x!)
        float capBw = fminf(bw, rx * 0.62f);
        float capBh = fminf(bh, ry * 0.68f);
        fillEllipseRot(fb, W, H, bx, by, capBw, capBh, tang * 0.36f, segCol, 0.84f - nb * 0.08f);
        if (t < 0.72f) {
            fillEllipseRot(fb, W, H, bx, by - capBh * 0.06f, capBw * 0.52f, capBh * 0.44f, tang * 0.36f, deepWater, 0.38f);
        }
    }
    // 1b. Smooth river boulders nestled inside the shallow stream bends + white water foam eddies wrapping downstream!
    {
        uint16_t rStDark = lerp565(rgb565(96, 102, 110), rgb565(16, 20, 28), nb * 0.92f);
        uint16_t rStHi   = lerp565(rgb565(166, 172, 180), rgb565(30, 38, 50), nb * 0.92f);
        static const float RB_T[4]   = { 0.20f, 0.38f, 0.54f, 0.68f };
        static const float RB_OFF[4] = { 0.46f, -0.48f, 0.44f, -0.46f };
        static const float RB_SZ[4]  = { 3.6f,  4.2f,  3.9f,  4.6f };
        for (int i = 0; i < 4; ++i) {
            float bx, by, bw, bh;
            evalRiverPt(RB_T[i], bx, by, bw, bh);
            float sx = bx + RB_OFF[i] * bw * 0.68f;
            float sy = by + RB_OFF[i] * bh * 0.52f;
            float rs = RB_SZ[i] * S;
            float eddy = (0.65f + 0.35f * fastSin(wp * 2.2f + i * 1.9f)) * nightMute;
            drawGradLineBlend(fb, W, H, sx + rs * 0.6f, sy + rs * 0.1f, sx + rs * 2.8f, sy + rs * 0.9f, foamWhite, 0.52f * eddy, 0.04f, fmaxf(1.0f, 1.35f * S));
            drawGradLineBlend(fb, W, H, sx + rs * 0.4f, sy - rs * 0.3f, sx + rs * 2.4f, sy + rs * 0.1f, foamWhite, 0.42f * eddy, 0.04f, fmaxf(1.0f, 1.15f * S));
            fillEllipseRot(fb, W, H, sx, sy, rs, rs * 0.55f, 0.0f, rStDark, 0.94f);
            fillEllipseRot(fb, W, H, sx - rs * 0.2f, sy - rs * 0.15f, rs * 0.55f, rs * 0.28f, 0.0f, rStHi, 0.72f);
        }
    }
    // 1c. Lively sparkling downstream-flowing current ribbons gliding seamlessly from upper-left through the river mouth into the pond!
    uint16_t flowCol = (sunRefStr > 0.25f) ? lerp565(foamWhite, rgb565(255, 248, 214), 0.45f) : foamWhite;
    for (int k = 0; k < 14; ++k) {
        float lane = ((k % 3) - 1) * 0.32f;
        float ft = fmodf(pond.streamFlowPhase + (float)k * 0.0714f, 1.0f);
        float ftNext = fminf(1.0f, ft + 0.070f);
        float xA, yA, bwA, bhA, xB, yB, bwB, bhB;
        evalRiverPt(ft, xA, yA, bwA, bhA);
        evalRiverPt(ftNext, xB, yB, bwB, bhB);
        // Gentle entrance from left edge & smooth fade-out as current disperses into the wide pond!
        float env = (ft < 0.08f) ? (ft / 0.08f) : (ft > 0.78f ? (1.0f - (ft - 0.78f) / 0.22f) : 1.0f);
        if (env <= 0.04f) continue;
        float oxA = lane * bwA * 0.46f, oyA = lane * bhA * 0.34f;
        float oxB = lane * bwB * 0.46f, oyB = lane * bhB * 0.34f;
        drawGradLineBlend(fb, W, H, xA + oxA, yA + oyA, xB + oxB, yB + oyB,
                          flowCol, 0.04f, env * 0.48f * nightMute, fmaxf(1.0f, 1.35f * S));
    }

    // 2. Tranquil, Glassy River-Pond Basin (fast 2px horizontal water shader + soft sky/sun/moon reflection!)
    int x0 = max(0, (int)floorf(cx - rx * 1.15f));
    int x1 = min(W - 1, (int)ceilf(cx + rx * 1.15f));
    int y0 = max(0, (int)floorf(cy - ry * 1.18f));
    int y1 = min(H - 1, (int)ceilf(cy + ry * 1.18f));
    float invRx = 1.0f / fmaxf(4.0f, rx), invRy = 1.0f / fmaxf(3.0f, ry);

    // True planar-mirror specular reflection optics:
    // A Sun or Moon reflects on the pond ONLY when its real sky X (refSrcX) actually falls over the pond water [cx-rx .. cx+rx]
    // and above the horizon — NEVER artificially clamped into the pond when the Moon/Sun is over the right side of the sky!
    bool usingSun = (sunRefStr > moonRefStr);
    float refSrcX = usingSun ? sunX : moonX;
    float refSrcY = usingSun ? sunY : moonY;
    float pondRefX = refSrcX;
    float horizDist = fabsf(refSrcX - cx);
    float horizVis  = constrain((rx * 1.14f - horizDist) / fmaxf(1.0f, rx * 0.30f), 0.0f, 1.0f);
    horizVis = horizVis * horizVis * (3.0f - 2.0f * horizVis);
    float altVis    = constrain((H * 0.62f - refSrcY) / fmaxf(1.0f, H * 0.12f), 0.0f, 1.0f);
    float celRefStr = fmaxf(sunRefStr, moonRefStr) * horizVis * altVis;
    bool isBloodMoonRef = (!usingSun && eclipse.active && eclipse.isLunar &&
                           eclipse.progress > 0.25f && eclipse.progress < 0.75f);
    uint16_t celRefCol = usingSun
                             ? lerp565(rgb565(255, 244, 194), rgb565(255, 174, 102), constrain((fabsf(currentHourFloat - 12.0f) - 4.0f) * 0.45f, 0.0f, 1.0f))
                             : (isBloodMoonRef ? rgb565(216, 78, 48) : rgb565(232, 242, 255));

    for (int py = y0; py <= y1; ++py) {
        float ny = ((py + 0.5f) - cy) * invRy;
        float ny2 = ny * ny;
        if (ny2 > 1.38f) continue;
        uint16_t* row = fb + py * W;
        float bankGrad = constrain((ny + 0.9f) * 0.55f, 0.0f, 1.0f);
        uint16_t rowWater = lerp565(deepWater, midWater, bankGrad);
        // Very gentle, slow, multi-directional breathing sheen (zero fast diagonal bands!)
        float breatheA = fastSin(ny * 3.1f + wp * 0.55f);
        float breatheB = fastSin(ny * 4.7f - wp * 0.37f + 1.4f);
        float invRefW = 1.0f / fmaxf(8.0f, rx * (0.20f + 0.14f * (1.0f + ny * 0.45f)));

        for (int px = x0; px <= x1; px += 2) {
            float nx = ((px + 0.5f) - cx) * invRx;
            float warp = 0.10f * fastSin(nx * 3.4f + 0.7f) + 0.05f * fastSin(nx * 6.2f - ny * 2.2f);
            float d2 = nx * nx + ny2 + warp;
            if (d2 >= 1.04f) continue;
            float edge = constrain((1.04f - d2) * 3.8f, 0.0f, 1.0f);
            uint16_t wc = rowWater;
            // Calm organic counter-drifting surface luster
            float luster = 0.5f + 0.25f * fastSin(nx * 4.2f + wp * 0.42f + breatheA)
                                + 0.25f * fastSin(nx * 5.8f - wp * 0.31f + breatheB);
            if (luster > 0.58f) {
                wc = lerp565(wc, sheenCol, (luster - 0.58f) * 0.45f);
            }
            // Soft, diffused Sun / Moon light glow across the calm water surface
            if (celRefStr > 0.08f) {
                float dxRef = ((float)px - pondRefX) * invRefW;
                float colMask = 1.0f - dxRef * dxRef;
                if (colMask > 0.0f) {
                    float softGlow = colMask * colMask * celRefStr * (0.26f + 0.22f * luster);
                    wc = lerp565(wc, celRefCol, constrain(softGlow, 0.0f, 0.52f));
                }
            }
            uint8_t a32 = (uint8_t)constrain((int)(edge * 30.0f), 1, 30);
            row[px] = blend565_32(row[px], wc, a32);
            if (px + 1 <= x1) row[px + 1] = blend565_32(row[px + 1], wc, a32);
        }
    }

    auto inWater = [&](float wx, float wy) -> bool {
        float nx = (wx - cx) * invRx, ny = (wy - cy) * invRy;
        return (nx * nx + ny * ny) < 0.88f;
    };

    // 2b. GENTLE RANDOM EXPANDING CONCENTRIC RIPPLES ("ゆったりした波紋")!
    for (int i = 0; i < 6; ++i) {
        const auto& rp = pond.ripples[i];
        if (!rp.active) continue;
        float t = rp.age / fmaxf(0.1f, rp.maxAge);
        // Smooth ease-out expansion + gentle fade in & dissolve out!
        float ease = 1.0f - (1.0f - t) * (1.0f - t);
        float env = (t < 0.18f) ? (t / 0.18f) : (1.0f - (t - 0.18f) / 0.82f);
        float a = env * env * 0.42f;
        if (a <= 0.02f) continue;
        float rrx = (2.0f + ease * rp.maxR);
        float rry = rrx * 0.30f;
        uint16_t rCol = (celRefStr > 0.25f && fabsf(rp.x - pondRefX) < rx * 0.32f) ? celRefCol : sheenCol;
        uint8_t a32 = (uint8_t)constrain((int)(a * 32.0f), 1, 16);
        const int SEG = 20;
        for (int k = 0; k < SEG; ++k) {
            float ang = k * (6.283185f / (float)SEG);
            float px = rp.x + fastSin(ang + 1.5708f) * rrx;
            float py = rp.y + fastSin(ang) * rry;
            if (inWater(px, py)) putPixelBlend(fb, W, H, (int)px, (int)py, rCol, a32);
        }
    }

    // 2c. PEACEFUL RANDOMLY BREATHING WATER LIGHT GLINTS (organic twinkle, zero repetitive direction!)
    for (int i = 0; i < 12; ++i) {
        const auto& gl = pond.glints[i];
        if (!gl.active) continue;
        float t = gl.age / fmaxf(0.1f, gl.maxAge);
        float env = sinf(t * 3.1415926f);
        env = env * env; // Extra smooth fade in & fade out!
        if (env <= 0.03f) continue;
        float gx = gl.x, gy = gl.y;
        uint16_t gCol = sheenCol;
        float gAlpha = env * 0.26f * nightMute;
        if (gl.isCelestial) {
            if (celRefStr <= 0.08f) continue; // No celestial glints when Sun/Moon isn't over the pond!
            // Align celestial sparkles strictly under the real Sun / Moon reflection column
            gx = pondRefX + (gl.x - cx) * 0.24f;
            if (!inWater(gx, gy)) continue;
            gCol = celRefCol;
            gAlpha = env * celRefStr * 0.56f;
        }
        float hw = gl.halfW * (0.65f + 0.35f * env);
        drawLineBlend(fb, W, H, gx - hw, gy, gx + hw, gy, gCol, gAlpha, fmaxf(1.0f, 1.25f * S));
    }

    // 2c-rain. RAINDROP SPLASH CROWNS & BOUNCING WATER DROPLETS ON THE POND & RIVER SURFACE!
    {
        uint16_t rDropCol = lerp565(rgb565(214, 240, 255), rgb565(96, 128, 168), nb * 0.85f);
        for (int i = 0; i < 24; ++i) {
            const auto& sp = pond.rainSplashes[i];
            if (!sp.active || !sp.onWater) continue;
            float t = sp.age / fmaxf(0.05f, sp.maxAge);
            float fade = 1.0f - t;
            float a = fade * fade * 0.78f;
            if (a <= 0.04f) continue;
            float str = sp.strength;
            // Crisp expanding impact ring on water surface
            float rrx = (1.6f + t * 7.2f * str) * S;
            float rry = rrx * 0.34f;
            drawLineBlend(fb, W, H, sp.x - rrx, sp.y, sp.x + rrx, sp.y, rDropCol, a * 0.50f, 1.0f);
            drawLineBlend(fb, W, H, sp.x - rrx * 0.65f, sp.y - rry, sp.x + rrx * 0.65f, sp.y - rry, rDropCol, a * 0.38f, 1.0f);
            drawLineBlend(fb, W, H, sp.x - rrx * 0.65f, sp.y + rry, sp.x + rrx * 0.65f, sp.y + rry, rDropCol, a * 0.38f, 1.0f);
            // Bouncing upward V-crown droplets jumping out of the water & falling back under gravity!
            float arcY = (t * (1.0f - t) * 4.0f) * (5.2f * str * S);
            float spreadX = (1.4f + t * 4.2f * str) * S;
            fillCircleBlend(fb, W, H, sp.x - spreadX, sp.y - arcY, fmaxf(0.85f, 1.15f * S), rDropCol, a);
            fillCircleBlend(fb, W, H, sp.x + spreadX, sp.y - arcY * 0.92f, fmaxf(0.85f, 1.15f * S), rDropCol, a);
            if (t < 0.65f) {
                float midJet = sinf((t / 0.65f) * 3.14159f) * (6.2f * str * S);
                drawLineBlend(fb, W, H, sp.x, sp.y, sp.x, sp.y - midJet, rDropCol, a * 0.75f, 1.0f);
            }
        }
    }

    // 2d. REALISTIC MIRRORED WATER REFLECTIONS OF OVERHEAD CLOUDS, BIRDS, AIRPLANES & HELICOPTERS!
    // Soft wave-undulated drifting cloud reflections on the calm river/pond surface!
    for (const auto& cl : clouds) {
        float cSpan = 75.0f * cl.scale;
        if (cl.x + cSpan < cx - rx * 1.1f || cl.x - cSpan > cx + rx * 1.1f) continue;
        float altFrac = constrain((H * 0.55f - cl.y) / fmaxf(1.0f, H * 0.55f), 0.0f, 1.0f);
        float ryp = cy - ry * 0.52f + altFrac * ry * 1.04f;
        float rxp = cl.x + fastSin(wp * 0.45f + cl.y * 0.02f) * 3.5f * S;
        uint16_t clRefC = cl.isDark
                              ? lerp565(deepWater, rgb565(92, 102, 118), 0.55f)
                              : lerp565(midWater, lerp565(rgb565(242, 248, 255), rgb565(120, 134, 162), nightBlend * 0.72f), 0.58f);
        float clAlpha = constrain(cl.opacity * (cl.isDark ? 0.24f : 0.28f), 0.06f, 0.26f);
        for (int p = -1; p <= 1; ++p) {
            float px = rxp + p * 26.0f * cl.scale;
            float py = ryp + (p == 0 ? 0.0f : 2.6f * S);
            if (!inWater(px, py)) continue;
            float prx = fminf(rx * 0.42f, (26.0f - fabsf((float)p) * 6.0f) * cl.scale);
            float pry = fminf(ry * 0.22f, (5.5f - fabsf((float)p) * 1.0f) * cl.scale);
            fillEllipseRot(fb, W, H, px, py, prx, pry, 0.0f, clRefC, clAlpha);
        }
    }
    uint16_t refDark = lerp565(deepWater, rgb565(18, 28, 42), 0.55f);
    uint16_t refLite = lerp565(midWater, rgb565(220, 232, 245), 0.42f);
    for (const auto& b : birds) {
        if (!b.visible || b.x < cx - rx * 0.92f || b.x > cx + rx * 0.92f) continue;
        float altFrac = constrain((H * 0.68f - b.y) / fmaxf(1.0f, H * 0.65f), 0.0f, 1.0f);
        float rxp = b.x + fastSin(wp * 0.85f + b.x * 0.06f) * 2.0f * S;
        float ryp = cy - ry * 0.55f + altFrac * ry * 1.15f;
        if (!inWater(rxp, ryp)) continue;
        float rSpan = (5.5f + b.scale * 3.5f) * S;
        float flap = sinf(b.wingPhase) * 2.2f * S;
        uint16_t bc = (b.species == BIRD_SWAN) ? refLite : refDark;
        drawLineBlend(fb, W, H, rxp - rSpan, ryp + flap, rxp, ryp, bc, 0.30f, fmaxf(1.0f, 1.4f * S));
        drawLineBlend(fb, W, H, rxp, ryp, rxp + rSpan, ryp + flap, bc, 0.30f, fmaxf(1.0f, 1.4f * S));
    }
    // Realistic upside-down wave-rippled Airplanes (swept wings, downward vertical tail fin, contrail & night nav-light shimmer!)
    auto drawPlaneReflection = [&](float ax, float ay, int8_t dir, bool hasTrail, bool isNPlane) {
        if (ax < cx - rx * 1.05f || ax > cx + rx * 1.05f) return;
        float altFrac = constrain((H * 0.66f - ay) / fmaxf(1.0f, H * 0.62f), 0.0f, 1.0f);
        float rxp = ax;
        float ryp = cy - ry * 0.48f + altFrac * ry * 0.98f;
        if (!inWater(rxp, ryp)) return;
        float d = (float)dir;
        float w1 = fastSin(wp * 1.35f + ryp * 0.14f) * 2.2f * S;
        float w2 = fastSin(wp * 1.35f + (ryp + 3.5f * S) * 0.14f + 0.9f) * 2.6f * S;
        float w3 = fastSin(wp * 1.35f + (ryp - 3.0f * S) * 0.14f - 0.8f) * 2.0f * S;
        // Soft reflected contrail ribbon behind plane
        if (hasTrail) {
            for (int k = 1; k <= 5; ++k) {
                float tx = rxp - d * (16.0f + k * 14.0f) * S + fastSin(wp * 1.1f + k * 0.9f) * 2.2f * S;
                float ty = ryp + fastSin(wp * 0.8f + k) * 0.8f * S;
                if (inWater(tx, ty)) {
                    fillEllipseRot(fb, W, H, tx, ty, (8.0f + k * 1.4f) * S, (1.6f + k * 0.25f) * S, 0.0f, refLite, 0.16f * (1.0f - k * 0.14f));
                }
            }
        }
        uint16_t fuseC = isNPlane ? lerp565(deepWater, rgb565(132, 148, 174), 0.46f)
                                  : lerp565(midWater, rgb565(238, 246, 255), 0.56f);
        uint16_t wingC = lerp565(deepWater, fuseC, 0.72f);
        // Rippled inverted fuselage (2 slightly wave-sheared horizontal bands for liquid reflection look!)
        fillEllipseRot(fb, W, H, rxp + w1, ryp, 15.5f * S, 2.3f * S, 0.0f, fuseC, 0.34f);
        fillEllipseRot(fb, W, H, rxp + w1 * 0.6f, ryp + 1.4f * S, 11.0f * S, 1.4f * S, 0.0f, refDark, 0.22f);
        // Swept delta wings (far wing above, near wing below in mirror image!)
        float w1x[3] = { rxp + d * 4.5f * S + w3, rxp - d * 6.5f * S + w3, rxp - d * 1.5f * S + w1 };
        float w1y[3] = { ryp - 0.8f * S, ryp - 7.8f * S, ryp - 0.8f * S };
        if (inWater(w1x[1], w1y[1])) fillPolygonBlend(fb, W, H, w1x, w1y, 3, wingC, 0.26f);
        float w2x[3] = { rxp + d * 4.5f * S + w2, rxp - d * 6.5f * S + w2, rxp - d * 1.5f * S + w1 };
        float w2y[3] = { ryp + 1.0f * S, ryp + 7.6f * S, ryp + 1.0f * S };
        if (inWater(w2x[1], w2y[1])) fillPolygonBlend(fb, W, H, w2x, w2y, 3, wingC, 0.26f);
        // Upside-down vertical tail fin pointing DOWNWARD in the reflection!
        float tx[3] = { rxp - d * 10.0f * S + w2, rxp - d * 15.5f * S + w2, rxp - d * 14.2f * S + w1 };
        float ty[3] = { ryp + 1.0f * S, ryp + 6.8f * S, ryp + 1.0f * S };
        if (inWater(tx[1], ty[1])) fillPolygonBlend(fb, W, H, tx, ty, 3, fuseC, 0.30f);
        // Nighttime shimmering navigation lights reflected across water ripples!
        if (isNPlane || isNight || nightBlend > 0.35f) {
            fillGlowAdd(fb, W, H, rxp + d * 12.0f * S + w1, ryp, 5.5f * S, 255, 240, 180, 0.28f);
            fillCircleBlend(fb, W, H, rxp - d * 3.0f * S + w2, ryp + 4.8f * S, 1.5f * S, rgb565(255, 92, 92), 0.42f);
        }
    };
    for (const auto& a : airplanes) {
        if (a.alive) drawPlaneReflection(a.x, a.y, a.direction, a.hasContrail, a.isNightPlane);
    }
    for (const auto& c : skywritings) {
        if (c.alive) drawPlaneReflection(c.px, c.py, 1, true, isNight);
    }

    // Realistic upside-down wave-rippled Helicopters (true livery color tint, inverted tail boom/fin, skids ABOVE & high-RPM rotor blur BELOW, plus red strobe & searchlight shimmer!)
    static const uint16_t HR_BODY[3] = { rgb565(222, 54, 48), rgb565(48, 124, 212), rgb565(56, 134, 72) };
    for (const auto& h : helicopters) {
        if (!h.alive || h.x < cx - rx * 1.05f || h.x > cx + rx * 1.05f) continue;
        float altFrac = constrain((H * 0.66f - h.y) / fmaxf(1.0f, H * 0.62f), 0.0f, 1.0f);
        float rxp = h.x;
        float ryp = cy - ry * 0.46f + altFrac * ry * 0.94f;
        if (!inWater(rxp, ryp)) continue;
        float d = (float)h.direction;
        float s = 0.96f * S;
        float wTop = fastSin(wp * 1.45f + (ryp - 4.0f * s) * 0.16f) * 2.0f * S;
        float wMid = fastSin(wp * 1.45f + ryp * 0.16f + 0.7f) * 2.4f * S;
        float wBot = fastSin(wp * 1.45f + (ryp + 6.5f * s) * 0.16f + 1.5f) * 2.8f * S;
        uint16_t hCol = lerp565(deepWater, HR_BODY[h.colorIdx % 3], isNight ? 0.30f : 0.46f);
        uint16_t rDisc = lerp565(midWater, rgb565(226, 236, 248), 0.45f);
        // 1. Inverted landing skids reflected ABOVE the cabin!
        drawLineBlend(fb, W, H, rxp - 9.0f * s + wTop, ryp - 7.5f * s, rxp + 10.0f * s + wTop, ryp - 7.5f * s, refDark, 0.24f, fmaxf(1.0f, 1.2f * s));
        // 2. Inverted tail boom + downward tail fin + faint tail rotor blur ring!
        float tailX = rxp - d * 26.0f * s + wMid;
        float tailY = ryp + 2.0f * s;
        if (inWater(tailX, tailY)) {
            drawLineBlend(fb, W, H, rxp - d * 8.0f * s + wMid, ryp, tailX, tailY, hCol, 0.30f, fmaxf(1.6f, 2.4f * s));
            float tfx[3] = { tailX + d * 4.0f * s, tailX - d * 2.0f * s, tailX };
            float tfy[3] = { tailY, tailY + 7.2f * s, tailY - 1.5f * s };
            fillPolygonBlend(fb, W, H, tfx, tfy, 3, hCol, 0.28f);
            fillCircleBlend(fb, W, H, tailX - d * 1.0f * s, tailY + 3.0f * s, 3.8f * s, rDisc, 0.18f);
        }
        // 3. Inverted cabin fuselage (sliced softly across 2 horizontal water ripples!)
        fillEllipseRot(fb, W, H, rxp + d * 1.2f * s + wMid, ryp, 12.6f * s, 5.4f * s, -0.06f * d, hCol, 0.34f);
        fillEllipseRot(fb, W, H, rxp + d * 6.8f * s + wMid, ryp + 1.0f * s, 4.8f * s, 2.8f * s, 0.0f, rDisc, 0.26f);
        // 4. Upside-down rotor mast + high-RPM translucent main-rotor motion-blur disc reflected BELOW!
        float hubX = rxp - d * 0.5f * s + wBot;
        float hubY = ryp + 8.6f * s;
        if (inWater(hubX, hubY)) {
            drawLineBlend(fb, W, H, rxp + wMid, ryp + 4.5f * s, hubX, hubY, refDark, 0.24f, fmaxf(1.1f, 1.5f * s));
            fillEllipseRot(fb, W, H, hubX, hubY, 26.5f * s, 2.4f * s, -0.06f * d, rDisc, 0.24f);
            fillEllipseRot(fb, W, H, hubX + wMid * 0.5f, hubY + 1.0f * s, 19.0f * s, 1.5f * s, -0.06f * d, refDark, 0.16f);
        }
        // 5. Shimmering reflected anti-collision red strobe & night nose searchlight!
        if (sinf(h.blinkPhase) > 0.45f && inWater(tailX, tailY + 6.5f * s)) {
            fillGlowAdd(fb, W, H, tailX - d * 1.2f * s, tailY + 6.5f * s, 6.5f * s, 255, 68, 68, 0.42f);
        }
        if ((h.isNightHeli || nightBlend > 0.35f) && inWater(rxp + d * 16.0f * s, ryp - 2.5f * s)) {
            fillGlowAdd(fb, W, H, rxp + d * 16.0f * s + wTop, ryp - 2.5f * s, 14.0f * s, 255, 244, 192, 0.26f);
        }
    }
    // Upside-down wave-rippled Airship reflection when gliding over the pond!
    if (airship.alive && airship.x >= cx - rx * 1.15f && airship.x <= cx + rx * 1.15f) {
        float altFrac = constrain((H * 0.66f - airship.y) / fmaxf(1.0f, H * 0.62f), 0.0f, 1.0f);
        float rxp = airship.x + fastSin(wp * 1.1f + airship.y * 0.05f) * 2.4f * S;
        float ryp = cy - ry * 0.46f + altFrac * ry * 0.94f;
        if (inWater(rxp, ryp)) {
            float s = 0.96f * S;
            fillEllipseRot(fb, W, H, rxp, ryp, 26.0f * s, 8.2f * s, 0.0f, refLite, 0.26f);
            fillEllipseRot(fb, W, H, rxp + airship.direction * 2.0f * s, ryp - 10.5f * s, 7.5f * s, 2.2f * s, 0.0f, refDark, 0.22f);
        }
    }

    // 3. Bank stones & skipping pebbles first, then underwater Koi, then true Y-sorted Ducks <-> Central Pond Boulder!
    uint16_t stoneCol  = lerp565(rgb565(128, 134, 140), rgb565(22, 28, 38), nb * 0.92f);
    uint16_t stoneDark = lerp565(rgb565(88, 94, 102),   rgb565(14, 18, 26), nb * 0.92f);
    uint16_t stoneHi   = lerp565(rgb565(172, 178, 184), rgb565(34, 42, 56), nb * 0.92f);
    uint16_t mossCol   = lerp565(rgb565(74, 126, 62),   rgb565(12, 24, 18), nb * 0.92f);
    fillEllipseRot(fb, W, H, pond.rockX, pond.rockY, 10.5f * S, 4.4f * S, 0.0f, stoneCol, 0.95f);
    fillEllipseRot(fb, W, H, pond.rockX - 1.5f * S, pond.rockY - 1.0f * S, 6.2f * S, 2.2f * S, 0.0f, stoneHi, 0.70f);
    // Cute small shore stones & flat skipping pebbles along the right bank ("石切り用の小石")!
    fillEllipseRot(fb, W, H, cx + rx * 0.78f, cy - ry * 0.45f, 5.2f * S, 2.4f * S, 0.0f, stoneCol, 0.90f);
    fillEllipseRot(fb, W, H, cx - rx * 0.72f, cy + ry * 0.55f, 4.4f * S, 2.0f * S, 0.0f, stoneCol, 0.88f);
    static const float PB_X[6] = { 0.88f, 0.93f, 0.97f, 0.85f, 0.91f, 0.99f };
    static const float PB_Y[6] = { 0.14f, 0.28f, 0.06f, 0.36f, -0.10f, 0.22f };
    static const float PB_R[6] = { 2.5f,  2.1f,  2.8f,  1.9f,  2.3f,  2.0f };
    for (int p = 0; p < 6; ++p) {
        float px = cx + rx * PB_X[p];
        float py = cy + ry * PB_Y[p];
        uint16_t pCol = (p & 1) ? stoneCol : lerp565(stoneCol, rgb565(162, 156, 144), 0.45f);
        fillEllipseRot(fb, W, H, px, py, PB_R[p] * S, PB_R[p] * 0.52f * S, 0.0f, pCol, 0.92f);
        fillEllipseRot(fb, W, H, px - 0.5f * S, py - 0.35f * S, PB_R[p] * 0.55f * S, PB_R[p] * 0.28f * S, 0.0f, stoneHi, 0.55f);
    }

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

    // Helper to draw a single duck (split cleanly behind vs in front of the central pond rock!)
    auto drawSingleDuck = [&](int i) {
        const auto& dk = pond.ducks[i];
        float ds = S * (dk.isDuckling ? 0.65f : 1.0f);
        float bob = sinf(dk.bobPhase) * 0.7f * ds;
        float dy = dk.y + bob;
        uint16_t bodyC = lerp565(rgb565(132, 108, 86), rgb565(20, 20, 26), nb * 0.90f);
        uint16_t headC = (i == 0) ? lerp565(rgb565(28, 104, 68), rgb565(8, 22, 22), nb * 0.90f) : bodyC;
        uint16_t beakC = lerp565(rgb565(242, 178, 38), rgb565(56, 44, 18), nb * 0.90f);
        drawLineBlend(fb, W, H, dk.x - dk.dir * 12.0f * ds, dy + 1.5f * ds, dk.x + dk.dir * 6.0f * ds, dy + 1.5f * ds, sheenCol, 0.48f * nightMute, 1.0f);
        if (dk.dipProgress > 0.15f && dk.dipProgress < 0.85f) {
            fillEllipseRot(fb, W, H, dk.x, dy - 2.0f * ds, 4.4f * ds, 3.6f * ds, dk.dir * 0.6f, bodyC, 0.96f);
        } else {
            fillEllipseRot(fb, W, H, dk.x, dy - 1.8f * ds, 6.2f * ds, 3.0f * ds, 0.0f, bodyC, 0.96f);
            fillCircleBlend(fb, W, H, dk.x + dk.dir * 5.0f * ds, dy - 5.2f * ds, 2.4f * ds, headC, 0.98f);
            drawLineBlend(fb, W, H, dk.x + dk.dir * 6.8f * ds, dy - 5.0f * ds, dk.x + dk.dir * 9.6f * ds, dy - 4.4f * ds, beakC, 0.98f, fmaxf(1.2f, 1.6f * ds));
        }
    };

    // 5a. Ducks swimming BEHIND the central pond boulder!
    for (int i = 0; i < pond.duckCount; ++i) {
        if (pond.ducks[i].y < pond.centerRockY + 2.0f * S) drawSingleDuck(i);
    }

    // 5b. LARGE CENTRAL POND BOULDER ("池の真ん中の大きな岩" for birds & basking turtle!)
    {
        float crx = pond.centerRockX, cry = pond.centerRockY;
        fillEllipseRot(fb, W, H, crx, cry + 2.8f * S, 18.0f * S, 6.2f * S, 0.0f, sheenCol, 0.34f);
        fillEllipseRot(fb, W, H, crx, cry + 1.0f * S, 15.2f * S, 7.2f * S, -0.06f, stoneDark, 0.96f);
        fillEllipseRot(fb, W, H, crx - 1.2f * S, cry - 1.6f * S, 13.4f * S, 6.0f * S, -0.04f, stoneCol, 0.98f);
        fillEllipseRot(fb, W, H, crx - 3.0f * S, cry - 3.6f * S, 7.8f * S, 3.0f * S, -0.08f, stoneHi, 0.75f);
        fillEllipseRot(fb, W, H, crx + 5.2f * S, cry - 2.6f * S, 4.4f * S, 1.8f * S, 0.15f, mossCol, 0.72f);
    }

    // 5c. Pond Turtle (basking on rock or swimming!)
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

    // 6. Ducks swimming IN FRONT OF the central pond boulder!
    for (int i = 0; i < pond.duckCount; ++i) {
        if (pond.ducks[i].y >= pond.centerRockY + 2.0f * S) drawSingleDuck(i);
    }

    // 7. Cozy Wooden Countryside Bridge ("木の橋") spanning COMPLETELY across the upper-left river from left bank to right bank!
    // Aligned dynamically to evalRiverPt() so BOTH abutments sit solidly on dry meadow grass on opposite banks!
    {
        float yTop = house.y + 20.5f * S;
        float yBot = house.y + 37.5f * S;
        auto findRiverAtY = [&](float targetY, float& outX, float& outBw) {
            float lo = 0.0f, hi = 0.90f;
            for (int it = 0; it < 12; ++it) {
                float mid = 0.5f * (lo + hi);
                float ox, oy, obw, obh;
                evalRiverPt(mid, ox, oy, obw, obh);
                if (oy < targetY) lo = mid; else hi = mid;
            }
            float ox, oy, obw, obh;
            evalRiverPt(0.5f * (lo + hi), ox, oy, obw, obh);
            outX = ox;
            outBw = fminf(obw, rx * 0.62f);
        };
        float rCxT, rBwT, rCxB, rBwB;
        findRiverAtY(yTop, rCxT, rBwT);
        findRiverAtY(yBot, rCxB, rBwB);

        // Extend firmly past BOTH left and right water banks onto dry green grass!
        float xTopL = rCxT - rBwT * 0.94f - 10.0f * S;
        float xTopR = rCxT + rBwT * 0.94f + 12.0f * S;
        float xBotL = rCxB - rBwB * 0.94f - 11.0f * S;
        float xBotR = rCxB + rBwB * 0.94f + 13.0f * S;

        uint16_t woodMain  = lerp565(rgb565(150, 106, 64), rgb565(44, 32, 24), nb * 0.85f);
        uint16_t woodDark  = lerp565(rgb565(94, 62, 36),   rgb565(24, 18, 14), nb * 0.85f);
        uint16_t woodLight = lerp565(rgb565(184, 140, 92), rgb565(58, 44, 32), nb * 0.85f);
        uint16_t stoneAbut = lerp565(rgb565(126, 128, 130), rgb565(32, 36, 44), nb * 0.85f);
        uint16_t shadowCol = lerp565(rgb565(14, 32, 52),   rgb565(4, 8, 16), nb * 0.85f);

        auto archLift = [&](float u) -> float {
            return -2.2f * S * sinf(u * 3.1415926f);
        };

        // 7a. Dark bridge shadow cast on river water beneath the deck
        {
            float sx[4] = {
                rCxT - rBwT * 0.86f, rCxT + rBwT * 0.86f,
                rCxB + rBwB * 0.92f, rCxB - rBwB * 0.92f
            };
            float sy[4] = { yTop + 3.5f * S, yTop + 3.5f * S, yBot + 5.2f * S, yBot + 5.2f * S };
            fillPolygonBlend(fb, W, H, sx, sy, 4, shadowCol, 0.48f);
        }
        // 7b. Submerged timber bridge piers (橋脚) anchored into the riverbed + gentle water ripples around them
        for (int p = 0; p < 2; ++p) {
            float u = (p == 0) ? 0.30f : 0.70f;
            float px = xBotL + u * (xBotR - xBotL);
            float pyTop = yBot + archLift(u);
            float pyBot = pyTop + 5.5f * S;
            drawLineBlend(fb, W, H, px, pyTop, px, pyBot, woodDark, 0.95f, fmaxf(2.0f, 2.8f * S));
            drawLineBlend(fb, W, H, px - 3.0f * S, pyBot, px + 4.5f * S, pyBot + 1.2f * S, foamWhite, 0.42f * nightMute, fmaxf(1.0f, 1.2f * S));
        }
        // 7c. Stone/earth bank abutments (橋台) firmly seating BOTH ends into dry meadow grass!
        for (int side = 0; side < 2; ++side) {
            float xt = (side == 0) ? xTopL : xTopR;
            float xb = (side == 0) ? xBotL : xBotR;
            float dir = (side == 0) ? -1.0f : 1.0f;
            float ax[4] = { xt, xt + dir * 4.5f * S, xb + dir * 4.5f * S, xb };
            float ay[4] = { yTop + 1.0f * S, yTop + 2.2f * S, yBot + 2.6f * S, yBot + 1.5f * S };
            fillPolygonBlend(fb, W, H, ax, ay, 4, stoneAbut, 0.92f);
        }
        // 7d. Gently arched solid wooden bridge deck (6 smooth segments spanning bank-to-bank)
        const int DECK_SEGS = 6;
        for (int s = 0; s < DECK_SEGS; ++s) {
            float u0 = (float)s / DECK_SEGS;
            float u1 = (float)(s + 1) / DECK_SEGS;
            float l0 = archLift(u0), l1 = archLift(u1);
            float px[4] = {
                xTopL + u0 * (xTopR - xTopL), xTopL + u1 * (xTopR - xTopL),
                xBotL + u1 * (xBotR - xBotL), xBotL + u0 * (xBotR - xBotL)
            };
            float py[4] = { yTop + l0, yTop + l1, yBot + l1, yBot + l0 };
            fillPolygonBlend(fb, W, H, px, py, 4, woodMain, 0.98f);
            // Front deck thickness rim (wooden side beam / 桁)
            drawLineBlend(fb, W, H, px[3], py[3] + 1.6f * S, px[2], py[2] + 1.6f * S, woodDark, 0.96f, fmaxf(1.6f, 2.2f * S));
        }
        // 7e. Transverse wooden planks (橋板) running parallel to the riverbanks
        for (int p = 0; p <= 10; ++p) {
            float u = (float)p / 10.0f;
            float lift = archLift(u);
            float tx = xTopL + u * (xTopR - xTopL);
            float bx = xBotL + u * (xBotR - xBotL);
            drawLineBlend(fb, W, H, tx, yTop + lift + 0.5f * S, bx, yBot + lift - 0.4f * S, woodDark, 0.76f, fmaxf(1.0f, 1.1f * S));
            if (p < 10) {
                float uH = u + 0.04f;
                float lH = archLift(uH);
                drawLineBlend(fb, W, H, xTopL + uH * (xTopR - xTopL), yTop + lH + 1.0f * S,
                              xBotL + uH * (xBotR - xBotL), yBot + lH - 1.0f * S, woodLight, 0.24f, 1.0f);
            }
        }
        // 7f. Upper (far-side) & lower (near-side) arched wooden guardrails (欄干) + 5 sturdy timber posts each!
        for (int s = 0; s < DECK_SEGS; ++s) {
            float u0 = (float)s / DECK_SEGS, u1 = (float)(s + 1) / DECK_SEGS;
            float l0 = archLift(u0), l1 = archLift(u1);
            float tx0 = xTopL + u0 * (xTopR - xTopL), tx1 = xTopL + u1 * (xTopR - xTopL);
            float bx0 = xBotL + u0 * (xBotR - xBotL), bx1 = xBotL + u1 * (xBotR - xBotL);
            // Far-side handrail (top bar + mid bar)
            drawLineBlend(fb, W, H, tx0, yTop + l0 - 5.2f * S, tx1, yTop + l1 - 5.2f * S, woodLight, 0.96f, fmaxf(1.4f, 1.9f * S));
            drawLineBlend(fb, W, H, tx0, yTop + l0 - 2.4f * S, tx1, yTop + l1 - 2.4f * S, woodDark,  0.88f, fmaxf(1.0f, 1.2f * S));
            // Near-side handrail (top bar + mid bar)
            drawLineBlend(fb, W, H, bx0, yBot + l0 - 4.6f * S, bx1, yBot + l1 - 4.6f * S, woodMain,  0.96f, fmaxf(1.5f, 2.0f * S));
            drawLineBlend(fb, W, H, bx0, yBot + l0 - 1.8f * S, bx1, yBot + l1 - 1.8f * S, woodDark,  0.88f, fmaxf(1.0f, 1.2f * S));
            if (snowLevel > 0.25f) {
                uint16_t snC = lerp565(rgb565(242, 248, 255), rgb565(120, 138, 162), nb * 0.75f);
                drawLineBlend(fb, W, H, tx0, yTop + l0 - 6.0f * S, tx1, yTop + l1 - 6.0f * S, snC, 0.88f, fmaxf(1.2f, 1.6f * S));
                drawLineBlend(fb, W, H, bx0, yBot + l0 - 5.4f * S, bx1, yBot + l1 - 5.4f * S, snC, 0.82f, fmaxf(1.1f, 1.4f * S));
            }
        }
        for (int p = 0; p < 5; ++p) {
            float u = (float)p / 4.0f;
            float lift = archLift(u);
            float tx = xTopL + u * (xTopR - xTopL);
            float bx = xBotL + u * (xBotR - xBotL);
            drawLineBlend(fb, W, H, tx, yTop + lift - 6.4f * S, tx, yTop + lift + 0.5f * S, woodDark, 0.98f, fmaxf(1.6f, 2.1f * S));
            drawLineBlend(fb, W, H, bx, yBot + lift - 5.8f * S, bx, yBot + lift + 2.2f * S, woodDark, 0.98f, fmaxf(1.6f, 2.2f * S));
        }
    }

    // 7b. Gentle pond bank grass/reeds along front edge so pond is grounded naturally!
    uint16_t reedC = lerp565(rgb565(56, 114, 48), rgb565(14, 34, 20), nightBlend * 0.76f);
    for (int t = 0; t < 7; ++t) {
        float ang = 0.25f + t * 0.44f;
        float tx = cx + cosf(ang) * rx * 0.95f;
        float ty = cy + sinf(ang) * ry * 0.92f + 1.0f * S;
        float sway = fastSin(windOffset * 1.4f + t) * 1.4f * S;
        drawLineBlend(fb, W, H, tx, ty, tx + sway, ty - (5.5f + (t & 1) * 3.0f) * S, reedC, 0.85f, fmaxf(1.1f, 1.4f * S));
    }

    // 8. Warm-Season Rain Frogs (カエル) & Snails (カタツムリ) with smooth grass/pond fade (ZERO sudden popping!)
    for (int i = 0; i < 5; ++i) {
        const auto& cr = pond.critters[i];
        if (!cr.alive || cr.fadeAlpha <= 0.02f) continue;
        float cs = S;
        float fa = cr.fadeAlpha;
        if (cr.isSnail) {
            uint16_t bodyC  = lerp565(rgb565(198, 178, 138), rgb565(82, 74, 58), nightBlend * 0.72f);
            uint16_t shellC = lerp565(rgb565(156, 102, 58), rgb565(64, 42, 26), nightBlend * 0.72f);
            drawLineBlend(fb, W, H, cr.x - cr.dir * 3.2f * cs, cr.y, cr.x + cr.dir * 3.6f * cs, cr.y, bodyC, 0.95f * fa, fmaxf(1.2f, 1.8f * cs));
            fillCircleBlend(fb, W, H, cr.x - cr.dir * 0.6f * cs, cr.y - 2.4f * cs, 2.6f * cs, shellC, 0.98f * fa);
            drawLineBlend(fb, W, H, cr.x + cr.dir * 3.2f * cs, cr.y - 0.5f * cs, cr.x + cr.dir * 4.4f * cs, cr.y - 2.6f * cs, bodyC, 0.90f * fa, 1.0f);
        } else {
            uint16_t frogC = lerp565(rgb565(76, 178, 64), rgb565(26, 68, 28), nightBlend * 0.72f);
            uint16_t belC  = lerp565(rgb565(216, 236, 168), rgb565(84, 96, 68), nightBlend * 0.72f);
            fillEllipseRot(fb, W, H, cr.x, cr.y - 2.0f * cs, 3.6f * cs, 2.3f * cs, -0.2f * cr.dir, frogC, 0.98f * fa);
            fillCircleBlend(fb, W, H, cr.x + cr.dir * 2.2f * cs, cr.y - 3.6f * cs, 1.1f * cs, belC, 0.95f * fa);
            fillCircleBlend(fb, W, H, cr.x + cr.dir * 2.4f * cs, cr.y - 3.7f * cs, fmaxf(0.55f, 0.6f * cs), rgb565(20, 20, 20), 0.95f * fa);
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

    // 2. JUNE / EARLY-SUMMER HYDRANGEA BUSHES (紫陽花 — cleanly clear of the doghouse!)
    bool isHydrangeaSeason = (curMonth == 6) || (curMonth == 7 && curDay <= 12) || (activeSeason == SEASON_SUMMER && isRainyWeather());
    if (isHydrangeaSeason) {
        static const float HX[3] = { 0.355f, 0.640f, 0.945f };
        static const float HY[3] = { 0.768f, 0.702f, 0.735f };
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
        // 🎄 1. Sparkling 2F Balcony, Roof-Eave & Side-Wall Illumination
        // Every single bulb is visibly wired bulb-to-bulb along curved/swaying cords (never floating!)
        float railY = y - 61.5f * s;
        float eaveY = y - 82.0f * s;
        float xStart = x - 44.0f * s, xEnd = x + 44.0f * s;
        static const uint16_t LED_C[4] = { rgb565(255, 224, 96), rgb565(255, 96, 112), rgb565(112, 224, 255), rgb565(128, 246, 148) };
        static const uint8_t  LED_R[4] = { 255, 255, 110, 128 };
        static const uint8_t  LED_G[4] = { 215,  90, 215, 245 };
        static const uint8_t  LED_B[4] = {  85, 105, 255, 145 };
        bool lightsLit = (isNight || nightBlend > 0.25f || cloudyBlend > 0.6f);
        float litBoost = 0.35f + 0.48f * nightBlend;
        float windPush = -tanhf(currentWindSpeed * 0.35f) * 2.2f * s;
        // Clearly visible illumination wire both by day (dark cord) & night (soft light-catching silver-ivory cord!)
        uint16_t wireBaseC = lerp565(rgb565(34, 42, 46), rgb565(146, 158, 174), lightsLit ? (0.45f + 0.45f * nightBlend) : 0.15f);
        uint16_t wireEdgeC = lerp565(rgb565(18, 24, 28), rgb565(58, 66, 78), nightBlend * 0.6f);
        float wireThick = fmaxf(1.35f, 0.95f * s);
        auto drawCordSeg = [&](float x0, float y0, float x1, float y1, float a) {
            drawLineBlend(fb, W, H, x0, y0 + 0.6f, x1, y1 + 0.6f, wireEdgeC, 0.55f * a, wireThick + 0.6f);
            drawLineBlend(fb, W, H, x0, y0, x1, y1, wireBaseC, 0.92f * a, wireThick);
        };
        auto drawBulbWithSocket = [&](float bx, float by, float r, uint16_t col, uint8_t gr, uint8_t gg, uint8_t gb, float tw, float a) {
            // Tiny lamp socket cap attaching bulb cleanly to the cord
            fillCircleBlend(fb, W, H, bx, by - r * 0.65f, fmaxf(0.65f, r * 0.52f), wireEdgeC, 0.92f * a);
            if (lightsLit) {
                fillGlowAdd(fb, W, H, bx, by, r * 3.8f, gr, gg, gb, tw * litBoost * a);
            }
            fillCircleBlend(fb, W, H, bx, by, r, lightsLit ? col : rgb565(172, 180, 190), 0.96f * a);
        };

        // 1A. Horizontal scalloped fairy-light cord along 2F balcony handrail (cord curves directly through every bulb!)
        float spanEnd = xStart + (xEnd - xStart) * p;
        drawCordSeg(xStart, railY + 1.0f * s, spanEnd, railY + 1.0f * s, 0.90f); // Main feeder cable along railing
        int nBulbs = (int)(12.0f * p);
        float prevHx = xStart, prevHy = railY + 1.4f * s;
        for (int i = 0; i <= nBulbs; ++i) {
            float t = (float)i / 12.0f;
            float bx = xStart + t * (xEnd - xStart);
            float sag = fabsf(sinf(t * 3.14159f * 4.0f)) * 3.8f * s;
            float by = railY + 1.4f * s + sag;
            if (i > 0) {
                // Smooth 2-step scalloped wire connecting previous bulb directly to this bulb!
                float mt = ((float)i - 0.5f) / 12.0f;
                float mx = xStart + mt * (xEnd - xStart);
                float my = railY + 1.4f * s + fabsf(sinf(mt * 3.14159f * 4.0f)) * 3.8f * s;
                drawCordSeg(prevHx, prevHy, mx, my, 0.95f);
                drawCordSeg(mx, my, bx, by, 0.95f);
            }
            prevHx = bx; prevHy = by;
        }
        for (int i = 0; i <= nBulbs; ++i) {
            float t = (float)i / 12.0f;
            float bx = xStart + t * (xEnd - xStart);
            float by = railY + 1.4f * s + fabsf(sinf(t * 3.14159f * 4.0f)) * 3.8f * s;
            float tw = 0.55f + 0.45f * fastSin(houseDecor.twinklePhase + i * 1.45f);
            drawBulbWithSocket(bx, by, fmaxf(1.0f, 1.35f * s), LED_C[i & 3], LED_R[i & 3], LED_G[i & 3], LED_B[i & 3], tw, 1.0f);
        }

        // 1B. Vertical hanging curtain / icicle strands wired segment-by-segment straight off the balcony feeder cable!
        static const uint8_t BALC_DROPS[9] = { 3, 4, 2, 4, 3, 4, 2, 4, 3 };
        for (int d = 0; d < 9; ++d) {
            float fracX = (float)d / 8.0f;
            if (fracX > p) continue;
            float dropP = constrain((p - fracX * 0.65f) / 0.35f, 0.0f, 1.0f);
            float ax = (x - 40.0f * s) + fracX * (80.0f * s);
            float ay = railY + 1.0f * s;
            int nNodes = BALC_DROPS[d];
            float len = (float)nNodes * 3.8f * s * dropP;
            float sway = (windPush + fastSin(windOffset * 1.85f + d * 0.95f) * (0.45f + currentWindSpeed * 0.65f) * s) * (len / (14.0f * s));
            // First draw exact connected curved cord from rail anchor through every bulb position
            float px = ax, py = ay;
            for (int k = 1; k <= nNodes; ++k) {
                float u = (float)k / (float)nNodes;
                float bx = ax + sway * u * u;
                float by = ay + len * u;
                drawCordSeg(px, py, bx, by, dropP);
                px = bx; py = by;
            }
            // Then draw bulbs directly seated on the cord
            for (int k = 1; k <= nNodes; ++k) {
                float u = (float)k / (float)nNodes;
                float bx = ax + sway * u * u;
                float by = ay + len * u;
                int ci = (d + k) & 3;
                float tw = 0.50f + 0.50f * fastSin(houseDecor.twinklePhase * 1.15f - k * 0.85f + d * 1.2f);
                drawBulbWithSocket(bx, by, fmaxf(0.95f, 1.22f * s), LED_C[ci], LED_R[ci], LED_G[ci], LED_B[ci], tw, 0.92f * dropP);
            }
        }

        // 1C. Roof-eave horizontal feeder cord + vertical icicle drops wired segment-by-segment!
        static const uint8_t EAVE_DROPS[11] = { 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2 };
        float eaveSpanEnd = (x - 50.0f * s) + (100.0f * s) * p;
        drawCordSeg(x - 50.0f * s, eaveY, eaveSpanEnd, eaveY, 0.92f);
        for (int d = 0; d < 11; ++d) {
            float fracX = (float)d / 10.0f;
            if (fracX > p) continue;
            float dropP = constrain((p - fracX * 0.60f) / 0.40f, 0.0f, 1.0f);
            float ax = (x - 49.0f * s) + fracX * (98.0f * s);
            int nNodes = EAVE_DROPS[d];
            float len = (float)nNodes * 3.4f * s * dropP;
            float sway = (windPush * 0.7f + fastSin(windOffset * 2.1f + d * 1.1f) * (0.35f + currentWindSpeed * 0.55f) * s) * (len / (10.0f * s));
            float px = ax, py = eaveY;
            for (int k = 1; k <= nNodes; ++k) {
                float u = (float)k / (float)nNodes;
                float bx = ax + sway * u * u;
                float by = eaveY + len * u;
                drawCordSeg(px, py, bx, by, dropP);
                px = bx; py = by;
            }
            for (int k = 1; k <= nNodes; ++k) {
                float u = (float)k / (float)nNodes;
                float bx = ax + sway * u * u;
                float by = eaveY + len * u;
                bool ice = ((d + k) & 1) != 0;
                uint16_t icCol = ice ? rgb565(198, 236, 255) : rgb565(255, 234, 152);
                uint8_t ir = ice ? 185 : 255, ig = ice ? 232 : 224, ib = ice ? 255 : 132;
                float tw = 0.48f + 0.52f * fastSin(houseDecor.twinklePhase * 1.3f - k * 0.95f + d * 1.35f);
                drawBulbWithSocket(bx, by, fmaxf(0.85f, 1.12f * s), icCol, ir, ig, ib, tw, 0.88f * dropP);
            }
        }

        // 1D. Tall vertical hanging garlands cascading straight down BOTH left & right outer corners of the house (wired bulb-to-bulb!)
        for (int side = -1; side <= 1; side += 2) {
            float sx = x + (float)side * 47.4f * s;
            float topY = eaveY;
            float fullLen = 70.0f * s * p;
            float swayBot = windPush * 0.45f + fastSin(windOffset * 1.5f + side) * (0.35f + currentWindSpeed * 0.45f) * s;
            const int V_BULBS = 7;
            float px = sx, py = topY;
            for (int k = 0; k < V_BULBS; ++k) {
                float u = (float)(k + 1) / (float)V_BULBS;
                float bx = sx + swayBot * 0.5f * sinf(u * 3.14159f);
                float by = topY + fullLen * u;
                drawCordSeg(px, py, bx, by, p);
                px = bx; py = by;
            }
            for (int k = 0; k < V_BULBS; ++k) {
                float u = (float)(k + 1) / (float)V_BULBS;
                float bx = sx + swayBot * 0.5f * sinf(u * 3.14159f);
                float by = topY + fullLen * u;
                int ci = (k + (side > 0 ? 2 : 0)) & 3;
                float tw = 0.52f + 0.48f * fastSin(houseDecor.twinklePhase * 1.1f - k * 0.75f + side * 1.4f);
                drawBulbWithSocket(bx, by, fmaxf(0.95f, 1.25f * s), LED_C[ci], LED_R[ci], LED_G[ci], LED_B[ci], tw, 0.94f * p);
            }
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
        // Golden Star + wrapped garland cord & twinkling ornaments on the porch tree!
        if (p > 0.65f) {
            // Spiral festive cord draped cleanly across the tree boughs linking the ornaments
            uint16_t garC = lerp565(rgb565(228, 198, 112), rgb565(178, 152, 86), nightBlend * 0.45f);
            drawLineBlend(fb, W, H, tx - 5.4f * s, ty - 5.8f * s, tx + 4.4f * s, ty - 8.8f * s, garC, 0.88f, fmaxf(1.0f, 1.0f * s));
            drawLineBlend(fb, W, H, tx + 4.2f * s, ty - 9.2f * s, tx - 3.2f * s, ty - 13.0f * s, garC, 0.88f, fmaxf(1.0f, 1.0f * s));
            drawLineBlend(fb, W, H, tx - 3.0f * s, ty - 13.2f * s, tx + 1.8f * s, ty - 16.5f * s, garC, 0.88f, fmaxf(1.0f, 1.0f * s));
            if (lightsLit) fillGlowAdd(fb, W, H, tx, ty - th, 8.0f * s, 255, 224, 72, 0.55f);
            fillCircleBlend(fb, W, H, tx, ty - th, fmaxf(1.3f, 2.0f * s), rgb565(255, 226, 76), 1.0f);
            fillCircleBlend(fb, W, H, tx - 3.2f * s, ty - 7.0f * s, fmaxf(1.0f, 1.25f * s), rgb565(242, 62, 72), 0.98f);
            fillCircleBlend(fb, W, H, tx + 2.8f * s, ty - 10.6f * s, fmaxf(1.0f, 1.25f * s), rgb565(96, 206, 255), 0.98f);
            fillCircleBlend(fb, W, H, tx - 1.2f * s, ty - 14.4f * s, fmaxf(1.0f, 1.25f * s), rgb565(255, 224, 92), 0.98f);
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
// 1. POND FISHING PROPS (Brown-Handle Rod + Physics Curved/Fluttering Line + Detailed Caught Fish + Child Mini-Rod + Family Catch Showcase!)
void NatureScene::drawFishingPropsOnly(uint16_t* fb) {
    if (!fishing.active) return;
    ResidentEnt* angler = nullptr;
    ResidentEnt* childEnt = nullptr;
    ResidentEnt* momEnt = nullptr;
    for (auto& r : house.residents) {
        if (!r.alive || r.action != RES_ACT_FISHING) continue;
        if (r.style == fishing.leadStyle) angler = &r;
        else if (fishing.withChild && r.style == fishing.partnerStyle) childEnt = &r;
        else if (r.style == fishing.greeterStyle) momEnt = &r;
    }

    uint16_t gripC = lerp565(rgb565(126, 74, 34), rgb565(56, 36, 20), nightBlend * 0.65f); // Rich wood-brown handle grip!
    uint16_t rodC  = lerp565(rgb565(178, 146, 98), rgb565(78, 66, 48), nightBlend * 0.65f);
    uint16_t reelC = lerp565(rgb565(198, 208, 220), rgb565(92, 100, 114), nightBlend * 0.65f);
    uint16_t lineC = lerp565(rgb565(228, 240, 252), rgb565(142, 158, 178), nightBlend * 0.55f);

    // Helper: draw fishing rod with rich brown wooden handle grip + silver reel + slender tapered shaft!
    auto drawBrownHandleRod = [&](float hx, float hy, float tx, float ty, float thickScale) {
        float dx = tx - hx, dy = ty - hy;
        float buttX = hx - dx * 0.14f, buttY = hy - dy * 0.14f;
        float gripEndX = hx + dx * 0.22f, gripEndY = hy + dy * 0.22f;
        drawLineBlend(fb, W, H, gripEndX, gripEndY, tx, ty, rodC, 0.98f, fmaxf(1.2f, 1.7f * thickScale * S));
        drawLineBlend(fb, W, H, buttX, buttY, gripEndX, gripEndY, gripC, 1.0f, fmaxf(2.2f, 3.0f * thickScale * S));
        // Small silver spinning reel right in front of the hand grip!
        fillCircleBlend(fb, W, H, hx + dx * 0.14f, hy + dy * 0.14f + 1.6f * S, fmaxf(1.3f, 1.8f * thickScale * S), reelC, 0.96f);
    };

    // Helper: 8-segment physics-driven curved/fluttering fishing line (catenary gravity sag + wind bow + cast whip!)
    auto drawPhysicsLine = [&](float x0, float y0, float x1, float y1, float sagAmt, float flutterAmt, float phase) {
        const int SEG = 8;
        float windBow = -tanhf(currentWindSpeed * 0.35f) * 6.5f * S;
        float px = x0, py = y0;
        for (int i = 1; i <= SEG; ++i) {
            float t = (float)i / (float)SEG;
            float arch = 4.0f * t * (1.0f - t);
            float wave = sinf(t * 6.28318f - phase) * flutterAmt * arch;
            float nx = x0 + (x1 - x0) * t + windBow * arch + wave * 0.45f;
            float ny = y0 + (y1 - y0) * t + sagAmt * arch + wave;
            drawLineBlend(fb, W, H, px, py, nx, ny, lineC, 0.72f, 1.0f);
            px = nx; py = ny;
        }
    };

    // Helper: realistic pond-fish size that genuinely fits inside the 12*S fishing bucket!
    // Total length ~9.4*S (body 7.2*S + forked tail 2.2*S) vs bucket top opening 12.0*S!
    auto drawCaughtFish = [&](float fx, float fy, float wig, float fScale, bool facingLeft) {
        static const uint16_t F_MAIN[4] = { rgb565(242, 92, 46), rgb565(96, 178, 224), rgb565(244, 192, 52), rgb565(126, 188, 134) };
        static const uint16_t F_BELLY[4]= { rgb565(254, 232, 206), rgb565(232, 246, 255), rgb565(255, 242, 186), rgb565(228, 248, 228) };
        uint16_t fc = lerp565(F_MAIN[fishing.caughtColorIdx & 3], rgb565(72, 84, 102), nightBlend * 0.55f);
        uint16_t bc = lerp565(F_BELLY[fishing.caughtColorIdx & 3], rgb565(118, 128, 144), nightBlend * 0.55f);
        float d = facingLeft ? -1.0f : 1.0f;
        float s = fScale * S;
        // Realistic plump pond fish body + bright belly sheen
        fillEllipseRot(fb, W, H, fx, fy, 3.6f * s, 1.85f * s, wig, fc, 0.99f);
        fillEllipseRot(fb, W, H, fx, fy + 0.65f * s, 2.5f * s, 0.78f * s, wig, bc, 0.92f);
        // Forked tail fin wiggling dynamically!
        float tx0 = fx - d * 3.1f * s, ty0 = fy;
        float tx1 = fx - d * 5.6f * s, ty1 = fy - 1.95f * s + wig * 2.4f * s;
        float tx2 = fx - d * 5.6f * s, ty2 = fy + 1.95f * s + wig * 2.4f * s;
        float tpx[3] = { tx0, tx1, tx2 };
        float tpy[3] = { ty0, ty1, ty2 };
        fillPolygonBlend(fb, W, H, tpx, tpy, 3, fc, 0.98f);
        // Dorsal fin + crisp eye
        float dpx[3] = { fx - d * 1.2f * s, fx + d * 0.25f * s, fx + d * 1.15f * s };
        float dpy[3] = { fy - 1.5f * s, fy - 3.1f * s, fy - 1.5f * s };
        fillPolygonBlend(fb, W, H, dpx, dpy, 3, fc, 0.95f);
        fillCircleBlend(fb, W, H, fx + d * 2.0f * s, fy - 0.4f * s, fmaxf(0.8f, 0.85f * s), rgb565(250, 250, 252), 1.0f);
        fillCircleBlend(fb, W, H, fx + d * 2.15f * s, fy - 0.4f * s, fmaxf(0.55f, 0.50f * s), rgb565(20, 24, 30), 1.0f);
    };

    // Helper: crisp disappointed gloom cloud ("モヤモヤ") + drifting sigh puff cleanly ABOVE the head (ZERO overlap with face/hair!)
    auto drawDisappointedSigh = [&](float rx, float ry, float rScale, float faceSign, float phaseT) {
        float headTopY = ry - 24.0f * rScale; // Always clears hair & seasonal hats for both Dad and Child!
        // 1. Classic manga gloom cloud ("モヤモヤ") hovering cleanly above the head!
        float gx = rx - faceSign * 2.2f * rScale;
        float gy = headTopY - 6.4f * rScale - sinf(phaseT * 2.6f) * 0.8f * S;
        uint16_t gloomDark = lerp565(rgb565(64, 82, 110), rgb565(92, 112, 144), nightBlend * 0.55f);
        uint16_t gloomRim  = lerp565(rgb565(132, 156, 190), rgb565(146, 172, 208), nightBlend * 0.45f);
        float gr = 2.0f * rScale;
        fillCircleBlend(fb, W, H, gx - 1.5f * gr, gy + 0.35f * gr, gr * 0.82f, gloomDark, 0.86f);
        fillCircleBlend(fb, W, H, gx + 1.5f * gr, gy + 0.35f * gr, gr * 0.82f, gloomDark, 0.86f);
        fillCircleBlend(fb, W, H, gx - 0.6f * gr, gy - 0.45f * gr, gr * 0.95f, gloomDark, 0.90f);
        fillCircleBlend(fb, W, H, gx + 0.7f * gr, gy - 0.35f * gr, gr * 0.88f, gloomDark, 0.88f);
        // Subtle gloom squiggle line inside the cloud
        drawLineBlend(fb, W, H, gx - 1.0f * gr, gy + 0.1f * gr, gx - 0.2f * gr, gy - 0.45f * gr, gloomRim, 0.85f, fmaxf(1.0f, 1.1f * S));
        drawLineBlend(fb, W, H, gx - 0.2f * gr, gy - 0.45f * gr, gx + 0.4f * gr, gy + 0.25f * gr, gloomRim, 0.85f, fmaxf(1.0f, 1.1f * S));
        drawLineBlend(fb, W, H, gx + 0.4f * gr, gy + 0.25f * gr, gx + 1.1f * gr, gy - 0.35f * gr, gloomRim, 0.85f, fmaxf(1.0f, 1.1f * S));

        // 2. Soft drifting sigh puff ("はぁ…") floating cleanly out in front of & above the face
        float cyc = fmodf(phaseT, 1.9f) / 1.9f;
        float sx = rx + faceSign * (5.2f * rScale + cyc * 6.0f * S);
        float sy = headTopY - (0.5f * rScale + cyc * 3.8f * S);
        float a = sinf(cyc * 3.1415926f) * 0.72f;
        if (a > 0.05f) {
            uint16_t puffC = lerp565(rgb565(214, 232, 248), rgb565(138, 162, 190), nightBlend * 0.50f);
            fillCircleBlend(fb, W, H, sx, sy, (1.2f + cyc * 1.1f) * S, puffC, a);
            fillCircleBlend(fb, W, H, sx + faceSign * 1.4f * S, sy - 0.6f * S, (0.95f + cyc * 0.9f) * S, puffC, a * 0.85f);
        }
        // 3. Cute blue sweatdrop clearly to the upper-outer side of the head (never on face!)
        float dropY = headTopY - 1.2f * rScale + fmodf(phaseT * 1.3f, 1.0f) * 2.4f * S;
        fillCircleBlend(fb, W, H, rx - faceSign * 4.8f * rScale, dropY, fmaxf(0.95f, 1.15f * S), rgb565(116, 196, 250), 0.90f);
    };

    // Realistic sturdy tapered fishing bucket (top opening 12.0*S, height 9.2*S — comfortably fits the 9.4*S caught fish!)
    if (fishing.stage == 12) return; // Indoor celebration is drawn inside the 1F Left window by drawHouse()!
    bool showBucket = (angler && angler->isVisible) || (fishing.stage >= 1 && fishing.stage <= 8) || fishing.stage == 13;
    float bkx = fishing.bucketX;
    float bky = fishing.bucketY;
    uint16_t bktC     = lerp565(rgb565(58, 140, 210), rgb565(24, 54, 90), nightBlend * 0.7f);
    uint16_t bktShade = lerp565(rgb565(42, 108, 174), rgb565(18, 40, 68), nightBlend * 0.7f);
    uint16_t bktInner = lerp565(rgb565(32, 82, 138),  rgb565(14, 32, 56), nightBlend * 0.7f);
    uint16_t bktRim   = lerp565(rgb565(212, 224, 238), rgb565(96, 108, 126), nightBlend * 0.65f);
    uint16_t bktWater = lerp565(rgb565(120, 198, 246), rgb565(42, 82, 124), nightBlend * 0.65f);
    if (showBucket) {
        float topRx = 6.0f * S, botRx = 4.6f * S, bktH = 9.2f * S;
        // Wire bail handle smoothly raises when held in Dad's hand (bucketCarryBlend -> 1) and lowers cleanly when resting (0)!
        if (fishing.bucketCarryBlend > 0.06f) {
            float handleH = 4.4f * S * fishing.bucketCarryBlend;
            drawLineBlend(fb, W, H, bkx - topRx * 0.82f, bky - bktH, bkx, bky - bktH - handleH, bktRim, 0.92f, fmaxf(1.0f, 1.1f * S));
            drawLineBlend(fb, W, H, bkx + topRx * 0.82f, bky - bktH, bkx, bky - bktH - handleH, bktRim, 0.92f, fmaxf(1.0f, 1.1f * S));
        }
        // Tapered bucket body (wider top rim -> narrower base)
        float bx[4] = { bkx - topRx, bkx + topRx, bkx + botRx, bkx - botRx };
        float by[4] = { bky - bktH,  bky - bktH,  bky,         bky };
        fillPolygonBlend(fb, W, H, bx, by, 4, bktC, 0.98f);
        // Right-side cylindrical shading strip
        float bsx[4] = { bkx + topRx * 0.35f, bkx + topRx, bkx + botRx, bkx + botRx * 0.35f };
        fillPolygonBlend(fb, W, H, bsx, by, 4, bktShade, 0.65f);
        // Rim & interior (empty shaded interior on walk to pond / empty-handed return; sparkling pond water once filled with catch!)
        fillEllipseRot(fb, W, H, bkx, bky - bktH, topRx + 0.4f * S, 1.9f * S, 0.0f, bktRim, 0.95f);
        uint16_t insideCol = (fishing.fishInBucket > 0) ? bktWater : bktInner;
        fillEllipseRot(fb, W, H, bkx, bky - bktH + 0.2f * S, topRx - 0.6f * S, 1.45f * S, 0.0f, insideCol, 0.96f);
        if (fishing.fishInBucket > 0 && fishing.stage != 10) {
            // Fish fits cleanly INSIDE the bucket: just a cute small dorsal/tail curve & water ripple visible inside the rim!
            static const uint16_t F_MAIN[4] = { rgb565(242, 92, 46), rgb565(96, 178, 224), rgb565(244, 192, 52), rgb565(126, 188, 134) };
            uint16_t fc = lerp565(F_MAIN[fishing.caughtColorIdx & 3], rgb565(72, 84, 102), nightBlend * 0.55f);
            float wigS = sinf(windOffset * 5.0f) * 0.6f * S;
            fillEllipseRot(fb, W, H, bkx - 0.4f * S, bky - bktH + 0.3f * S, 2.6f * S, 0.85f * S, 0.12f, fc, 0.95f);
            drawLineBlend(fb, W, H, bkx + 1.4f * S, bky - bktH + 0.2f * S, bkx + 3.0f * S, bky - bktH - 1.3f * S + wigS, fc, 0.95f, fmaxf(1.2f, 1.5f * S));
        }
    }

    // Stage 10: Proud Family Catch Showcase (Front Doorway / Porch OR Outside Yard) with realistic fish size!
    if (fishing.stage == 10 && angler && angler->isVisible) {
        float sc = angler->scale;
        float handX = angler->x + 5.8f * sc;
        float handY = angler->y - 19.2f * sc;
        // Dad's rod resting casually upright behind him
        drawBrownHandleRod(angler->x - 4.0f * sc, angler->y - 11.0f * sc, angler->x - 10.0f * sc, angler->y - 36.0f * S, 0.95f);
        // Short string + realistic-size caught fish held proudly up for Mom & Child!
        drawLineBlend(fb, W, H, handX, handY, handX + 1.0f * S, handY + 3.6f * S, lineC, 0.8f, 1.0f);
        drawCaughtFish(handX + 1.4f * S, handY + 5.4f * S, sinf(fishing.fishWiggle) * 0.24f, 1.0f, false);
        // Joyful floating hearts cleanly ABOVE Mom & Dad's heads!
        if (momEnt && momEnt->isVisible) {
            float hx = (angler->x + momEnt->x) * 0.5f;
            float hy = angler->y - 28.5f * sc - sinf(fishing.timer * 3.5f) * 3.0f * S;
            fillHeartBlend(fb, W, H, hx, hy, 0.68f * S, 0.68f * S, rgb565(255, 108, 152), 0.92f);
        }
        return;
    }

    // Helper: draw fishing line cleanly clipped along rod when carrying/holding (ZERO floating line in midair!)
    auto drawDockedLine = [&](float hx, float hy, float tx, float ty) {
        // Line runs snugly from rod tip down along the rod shaft to the reel/hook keeper!
        drawLineBlend(fb, W, H, tx, ty, hx + (tx - hx) * 0.16f, hy + (ty - hy) * 0.16f + 1.2f * S, lineC, 0.55f, 1.0f);
    };

    // Child's cute miniature brown-handle fishing rod — INDEPENDENT baiting, casting swing & bobber from Dad!
    if (fishing.withChild && childEnt && childEnt->isVisible) {
        float csc = childEnt->scale;
        float cfdir = (childEnt->faceDir >= 0.0f) ? 1.0f : -1.0f;
        float cWalkBob = fabsf(sinf(childEnt->animCycle)) * 1.05f * csc * childEnt->walkBlend;
        float cshX = childEnt->x;
        float cshY = childEnt->y - 15.6f * csc - cWalkBob;

        bool childAtPond = (childEnt->state == 4) && ((fishing.stage >= 1 && fishing.stage <= 8) || fishing.stage == 14);
        float partRodScale = (fishing.partnerStyle == STYLE_CHILD) ? 0.78f : 0.95f;
        float partRodLen   = (fishing.partnerStyle == STYLE_CHILD) ? (23.0f * S) : (31.0f * S);
        if (!childAtPond) {
            // Walking to/from pond: drooping low if disappointed (0 fish!), jaunty over shoulder otherwise!
            bool sadWalk = fishing.disappointed && (fishing.stage == 13 || fishing.stage == 9);
            float chX = cshX + cfdir * (sadWalk ? 2.2f : 2.4f) * csc;
            float chY = cshY + (sadWalk ? 3.8f : 1.4f) * csc;
            float walkLen = (fishing.partnerStyle == STYLE_CHILD) ? (sadWalk ? 17.5f : 18.0f) : (sadWalk ? 21.0f : 23.5f);
            float cTipX = chX - cfdir * walkLen * S;
            float cTipY = sadWalk ? (chY + 4.2f * S) : (chY - ((fishing.partnerStyle == STYLE_CHILD) ? 10.5f : 13.5f) * S);
            drawBrownHandleRod(chX, chY, cTipX, cTipY, partRodScale);
            drawDockedLine(chX, chY, cTipX, cTipY);
            if (sadWalk && (fishing.stage == 13 || fishing.lookBackTimer > 0.0f)) {
                drawDisappointedSigh(childEnt->x, childEnt->y, csc, cfdir, fishing.timer + windOffset * 0.8f);
            }
        } else {
            // Exact unified physics rod & continuous bobber/line rendering for Partner (Child or Spouse — ZERO teleport!)
            float rAng = fishing.childRodAng;
            float chX = cshX - 1.0f * csc + sinf(rAng) * 3.2f * csc;
            float chY = (fishing.stage == 6 || (fishing.childStage == 8 && fishing.childTimer < 1.45f))
                            ? (cshY - 4.6f * csc) : (cshY + 1.4f * csc - cosf(rAng) * 2.2f * csc);
            float rodBend = (fishing.childStage == 6 || fishing.childStage == 7) ? (5.2f * S + sinf(fishing.childTimer * 15.0f) * 1.8f * S) : 0.0f;
            float cTipX = chX + sinf(rAng) * partRodLen;
            float cTipY = chY - cosf(rAng) * partRodLen + rodBend;
            drawBrownHandleRod(chX, chY, cTipX, cTipY, partRodScale);

            if (fishing.childStage == 1) {
                // Baiting mini-hook: line goes cleanly from rod tip down to Child's hook hand!
                drawLineBlend(fb, W, H, cTipX, cTipY, fishing.childBobberX, fishing.childBobberY, lineC, 0.70f, 1.0f);
                fillCircleBlend(fb, W, H, fishing.childBobberX, fishing.childBobberY, fmaxf(1.0f, 1.3f * S), rgb565(248, 146, 152), 0.98f);
            } else if (fishing.childStage == 2 || fishing.childStage == 3 || fishing.childStage == 5 || fishing.childStage == 6) {
                // Continuous physical bobber & line across backswing, airborne parabola, water float, bite plunge, AND backward pull reel-in!
                float subY = (fishing.childStage == 3 || fishing.childStage == 6)
                                 ? (sinf(windOffset * 3.1f + 1.2f) * 0.6f * S + fishing.childBobberSubmerge * 4.2f * S) : 0.0f;
                float bx = fishing.childBobberX;
                float by = fishing.childBobberY + subY;
                bool cTaut = (fishing.childStage == 6);
                float sag = cTaut ? (1.2f * S) : ((fishing.childStage == 3) ? (6.8f * S) : ((fishing.childStage == 2 && fishing.childBobberReleased) ? (-4.5f * S) : (2.2f * S)));
                float flt = cTaut ? (1.8f * S) : ((fishing.childStage == 3) ? (1.1f * S) : (2.2f * S));
                drawPhysicsLine(cTipX, cTipY, bx, by, sag, flt, windOffset * 2.6f + fishing.childTimer * (cTaut ? 20.0f : 12.0f));
                if (!cTaut || fishing.childBobberSubmerge < 0.85f) {
                    fillCircleBlend(fb, W, H, bx, by - 1.1f * S, fmaxf(1.2f, 1.65f * S), rgb565(242, 72, 72), 0.96f);
                    fillCircleBlend(fb, W, H, bx, by + 0.4f * S, fmaxf(1.1f, 1.45f * S), rgb565(250, 250, 250), 0.96f);
                }
                if (fishing.childStage == 6) {
                    // Crisp bite "!" badge cleanly ABOVE Child's head!
                    float popBob = fabsf(sinf(fishing.childTimer * 10.0f)) * 1.6f * S;
                    float ex = childEnt->x, ey = childEnt->y - 29.8f * csc - popBob;
                    fillCircleBlend(fb, W, H, ex, ey, 4.6f * csc, rgb565(22, 28, 40), 0.82f);
                    drawLineBlend(fb, W, H, ex, ey - 2.4f * csc, ex, ey + 0.5f * csc, rgb565(255, 224, 72), 1.0f, fmaxf(1.3f, 1.5f * csc));
                    fillCircleBlend(fb, W, H, ex, ey + 2.1f * csc, fmaxf(0.8f, 0.85f * csc), rgb565(255, 224, 72), 1.0f);
                }
            } else if (fishing.childStage == 7 || fishing.childStage == 8) {
                // Child's own caught fish wiggling on the line (stage 7 & 8a), then dropped neatly into bucket (stage 8b)!
                bool stillHooked = (fishing.childStage == 7) || (fishing.childTimer < 1.45f);
                float lx = stillHooked ? (fishing.childFishX - 3.2f * S) : fishing.childBobberX;
                float ly = stillHooked ? fishing.childFishY : fishing.childBobberY;
                drawLineBlend(fb, W, H, cTipX, cTipY, lx, ly, lineC, 0.75f, 1.0f);
                float bx = cTipX + (lx - cTipX) * 0.68f, by = cTipY + (ly - cTipY) * 0.68f;
                fillCircleBlend(fb, W, H, bx, by - 1.0f * S, fmaxf(1.0f, 1.45f * S), rgb565(242, 72, 72), 0.95f);
                fillCircleBlend(fb, W, H, bx, by + 0.4f * S, fmaxf(0.9f, 1.3f * S), rgb565(250, 250, 250), 0.95f);
                if (fishing.childCaughtFish) {
                    drawCaughtFish(fishing.childFishX, fishing.childFishY, sinf(fishing.fishWiggle) * 0.34f, 0.88f, stillHooked);
                }
                if (fishing.childStage == 8 && fishing.childTimer >= 2.35f) {
                    float sp = constrain((fishing.childTimer - 2.35f) / 0.25f, 0.0f, 1.0f);
                    float arcH = sinf(sp * 3.1415926f) * 4.8f * S;
                    uint16_t spCol = lerp565(rgb565(232, 248, 255), rgb565(126, 150, 174), nightBlend * 0.55f);
                    for (int k = -1; k <= 1; ++k) {
                        fillCircleBlend(fb, W, H, fishing.bucketX + k * (1.6f + sp * 3.2f) * S,
                                        fishing.bucketY - 9.2f * S - arcH, fmaxf(0.8f, 1.2f * S), spCol, (1.0f - sp) * 0.88f);
                    }
                }
            } else {
                drawDockedLine(chX, chY, cTipX, cTipY);
            }

            // Expressive Stage 14 parent-child emotion badges cleanly ABOVE Child's head!
            if (fishing.stage == 14 && fishing.childStage != 6 && fishing.childStage != 7 && fishing.childStage != 8) {
                if (fishing.childNegotiateMode == 1 && fishing.timer < 2.2f) {
                    // Determined "まだやる！" coral-orange "!" badge!
                    float ex = childEnt->x, ey = childEnt->y - 29.8f * csc;
                    fillCircleBlend(fb, W, H, ex, ey, 4.6f * csc, rgb565(26, 30, 44), 0.82f);
                    drawLineBlend(fb, W, H, ex, ey - 2.4f * csc, ex, ey + 0.5f * csc, rgb565(255, 138, 86), 1.0f, fmaxf(1.3f, 1.5f * csc));
                    fillCircleBlend(fb, W, H, ex, ey + 2.1f * csc, fmaxf(0.8f, 0.85f * csc), rgb565(255, 138, 86), 1.0f);
                } else if (fishing.childNegotiateMode == 2 && fishing.timer < 2.3f) {
                    // Eager "もっと釣りたい！" cheerful musical note ("♪") badge!
                    float ex = childEnt->x, ey = childEnt->y - 29.8f * csc;
                    fillCircleBlend(fb, W, H, ex, ey, 4.8f * csc, rgb565(26, 30, 44), 0.82f);
                    uint16_t nc = rgb565(255, 186, 108);
                    fillCircleBlend(fb, W, H, ex - 0.9f * csc, ey + 1.4f * csc, fmaxf(1.1f, 1.25f * csc), nc, 1.0f);
                    drawLineBlend(fb, W, H, ex + 0.1f * csc, ey + 1.2f * csc, ex + 0.1f * csc, ey - 2.1f * csc, nc, 1.0f, fmaxf(1.1f, 1.2f * csc));
                    drawLineBlend(fb, W, H, ex + 0.1f * csc, ey - 2.1f * csc, ex + 2.0f * csc, ey - 1.2f * csc, nc, 1.0f, fmaxf(1.1f, 1.2f * csc));
                }
            }
        }
    }

    if (angler && angler->isVisible) {
        float sc = angler->scale;
        float fdir = (angler->faceDir >= 0.0f) ? 1.0f : -1.0f;
        float walkBob = fabsf(sinf(angler->animCycle)) * 1.05f * sc * angler->walkBlend;
        float shoulderX = angler->x;
        float shoulderY = angler->y - 15.6f * sc - walkBob;
        if (angler->state == 4 && fishing.stage == 7) {
            float t = fishing.timer;
            float leanEnv = (t >= 0.65f && t < 1.50f) ? constrain((t - 0.65f) / 0.60f, 0.0f, 1.0f)
                          : ((t >= 1.50f && t < 1.85f) ? 1.0f
                          : ((t >= 1.85f) ? constrain(1.0f - (t - 1.85f) / 0.45f, 0.0f, 1.0f) : 0.0f));
            float sEnv = leanEnv * leanEnv * (3.0f - 2.0f * leanEnv);
            shoulderX += sEnv * 2.5f * sc;
            shoulderY += sEnv * 3.1f * sc;
        }

        if (angler->state != 4 || fishing.stage == 0 || fishing.stage == 9 || fishing.stage == 11 || fishing.stage == 13) {
            // Walking to/from pond or disappointed slump: rod droops low & heavy when empty-handed ("ボウズ…")!
            bool sadCarry = fishing.disappointed && (fishing.stage == 13 || fishing.stage == 9);
            float handX = shoulderX + fdir * (sadCarry ? 2.2f : 2.6f) * sc;
            float handY = shoulderY + (sadCarry ? 4.0f : 1.4f) * sc;
            float tipX  = handX - fdir * (sadCarry ? 22.0f : 25.0f) * S;
            float tipY  = sadCarry ? (handY + 5.2f * S) : (handY - 14.5f * S);
            drawBrownHandleRod(handX, handY, tipX, tipY, 1.0f);
            drawDockedLine(handX, handY, tipX, tipY);
            if (sadCarry && (fishing.stage == 13 || fishing.lookBackTimer > 0.0f)) {
                drawDisappointedSigh(angler->x, angler->y, sc, fdir, fishing.timer + windOffset);
            }
        } else {
            // Actively fishing at pond bank: EXACT shared rodAng kinematics (backswing behind shoulder, whip cast, backward pull!)
            float rAng = fishing.rodAng;
            float handX = shoulderX - 1.2f * sc + sinf(rAng) * 3.8f * sc;
            float handY = shoulderY + 1.6f * sc - cosf(rAng) * 2.4f * sc;
            if (fishing.stage == 6 || (fishing.stage == 14 && fishing.childStage == 8 && fishing.childTimer < 1.45f)) {
                handX = shoulderX - 3.8f * sc;
                handY = shoulderY - 3.2f * sc;
            }
            float rodBend = (fishing.stage == 4 || fishing.stage == 5) ? (6.8f * S + sinf(fishing.timer * 14.0f) * 2.2f * S) : 0.0f;
            float rodLen = 33.0f * S;
            float tipX = handX + sinf(rAng) * rodLen;
            float tipY = handY - cosf(rAng) * rodLen + rodBend;
            drawBrownHandleRod(handX, handY, tipX, tipY, 1.0f);

            if (fishing.stage == 1) {
                // Baiting hook: taut line directly from rod tip into Dad's left hand!
                float midX = (tipX + fishing.bobberX) * 0.5f;
                float midY = (tipY + fishing.bobberY) * 0.5f + 1.6f * S;
                drawLineBlend(fb, W, H, tipX, tipY, midX, midY, lineC, 0.72f, 1.0f);
                drawLineBlend(fb, W, H, midX, midY, fishing.bobberX, fishing.bobberY, lineC, 0.72f, 1.0f);
                fillCircleBlend(fb, W, H, fishing.bobberX, fishing.bobberY, fmaxf(1.2f, 1.5f * S), rgb565(248, 146, 152), 0.98f);
            } else if (fishing.stage == 2) {
                // Continuous line & bobber through backswing wind-up, whip release, AND ballistic parabola (ZERO warp!)
                float sag = fishing.bobberReleased ? (-6.5f * S * sinf(constrain((fishing.timer - 0.57f) / 0.64f, 0.0f, 1.0f) * 3.14159f)) : (2.8f * S);
                float flt = fishing.bobberReleased ? (3.2f * S) : (1.5f * S);
                drawPhysicsLine(tipX, tipY, fishing.bobberX, fishing.bobberY, sag, flt, fishing.timer * 18.0f);
                fillCircleBlend(fb, W, H, fishing.bobberX, fishing.bobberY - 1.2f * S, fmaxf(1.3f, 1.9f * S), rgb565(242, 52, 52), 0.98f);
                fillCircleBlend(fb, W, H, fishing.bobberX, fishing.bobberY + 0.5f * S, fmaxf(1.1f, 1.6f * S), rgb565(250, 250, 250), 0.98f);
            } else if (fishing.stage == 8) {
                // Continuous backward-pull reel-in & disappointed empty-hook inspection (LINE & BOBBER NEVER VANISH!)
                float rp = constrain(fishing.timer / 1.32f, 0.0f, 1.0f);
                drawPhysicsLine(tipX, tipY, fishing.bobberX, fishing.bobberY, (1.0f - rp) * 3.6f * S, (1.0f - rp * 0.7f) * 1.8f * S, fishing.timer * 15.0f);
                fillCircleBlend(fb, W, H, fishing.bobberX, fishing.bobberY - 1.3f * S, fmaxf(1.3f, 1.9f * S), rgb565(242, 52, 52), 0.98f);
                fillCircleBlend(fb, W, H, fishing.bobberX, fishing.bobberY + 0.5f * S, fmaxf(1.1f, 1.7f * S), rgb565(250, 250, 250), 0.98f);
                // Show cute disappointed gloom cloud & sigh cleanly ABOVE Dad's head once empty hook is inspected (t >= 1.35s)!
                if (fishing.timer >= 1.35f) {
                    drawDisappointedSigh(angler->x, angler->y, sc, -1.0f, fishing.timer - 1.35f);
                }
            } else if ((fishing.stage == 3 || fishing.stage == 4) && fishing.lineInWater && !fishing.fishOnHook) {
                // Bobber floating/gliding smoothly on water with damped cast inertia, or plunging on bite!
                float by = fishing.bobberY + sinf(windOffset * 3.5f) * 0.75f * S + fishing.bobberSubmerge * 4.5f * S;
                bool taut = (fishing.stage == 4);
                float sag = taut ? (1.2f * S) : (10.0f * S);
                float flt = taut ? (1.6f * S) : ((1.4f + currentWindSpeed * 0.85f) * S);
                drawPhysicsLine(tipX, tipY, fishing.bobberX, by, sag, flt, windOffset * 3.2f + (taut ? fishing.timer * 22.0f : 0.0f));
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
                    // Crisp bite exclamation badge ("!") floating cleanly ABOVE Dad's head (ZERO overlap with hair/hat!)
                    float popBob = fabsf(sinf(fishing.timer * 10.0f)) * 1.8f * S;
                    float ex = angler->x;
                    float ey = angler->y - 29.8f * sc - popBob;
                    fillCircleBlend(fb, W, H, ex, ey, 4.6f * sc, rgb565(22, 28, 40), 0.82f);
                    drawLineBlend(fb, W, H, ex, ey - 2.5f * sc, ex, ey + 0.5f * sc, rgb565(255, 224, 72), 1.0f, fmaxf(1.4f, 1.6f * sc));
                    fillCircleBlend(fb, W, H, ex, ey + 2.2f * sc, fmaxf(0.85f, 0.90f * sc), rgb565(255, 224, 72), 1.0f);
                }
            } else if (fishing.stage == 7) {
                // Stage 7: Line stays attached while unhooking (t < 0.65s), then dangles cleanly right beside Dad (NEVER back to pond!)
                float lx = (fishing.timer < 0.65f && fishing.fishOnHook) ? (fishing.fishX - 3.6f * S) : fishing.bobberX;
                float ly = (fishing.timer < 0.65f && fishing.fishOnHook) ? fishing.fishY : fishing.bobberY;
                drawLineBlend(fb, W, H, tipX, tipY, lx, ly, lineC, 0.72f, 1.0f);
                float bx = tipX + (lx - tipX) * 0.68f, by = tipY + (ly - tipY) * 0.68f;
                fillCircleBlend(fb, W, H, bx, by - 1.0f * S, fmaxf(1.1f, 1.5f * S), rgb565(242, 52, 52), 0.95f);
                fillCircleBlend(fb, W, H, bx, by + 0.5f * S, fmaxf(1.0f, 1.3f * S), rgb565(250, 250, 250), 0.95f);
                // Cute small splash droplets popping from the bucket rim right as the fish slips into the water!
                if (fishing.timer >= 1.65f && fishing.timer < 2.08f) {
                    float sp = (fishing.timer - 1.65f) / 0.43f;
                    float a = (1.0f - sp) * 0.90f;
                    uint16_t spCol = lerp565(rgb565(232, 248, 255), rgb565(126, 150, 174), nightBlend * 0.55f);
                    float arcH = sinf(sp * 3.1415926f) * 5.2f * S;
                    for (int k = -1; k <= 1; ++k) {
                        fillCircleBlend(fb, W, H, fishing.bucketX + k * (1.8f + sp * 3.4f) * S,
                                        fishing.bucketY - 9.2f * S - arcH * (k == 0 ? 1.0f : 0.72f),
                                        fmaxf(0.85f, (1.35f - sp * 0.5f) * S), spCol, a);
                    }
                }
            } else if (fishing.stage == 14) {
                // Dad calmly resting rod while watching Child / deciding to cave in & fish again!
                drawDockedLine(handX, handY, tipX, tipY);
                if (fishing.childNegotiateMode == 2 && fishing.timer >= 2.15f && fishing.timer < 3.5f) {
                    // Dad pondering ("…しょうがないな、もう1回やるか！") cleanly ABOVE Dad's head!
                    float ex = angler->x, ey = angler->y - 29.8f * sc;
                    fillEllipseRot(fb, W, H, ex, ey, 6.2f * sc, 3.8f * sc, 0.0f, rgb565(24, 30, 44), 0.80f);
                    int dots = 1 + (int)((fishing.timer - 2.15f) * 2.6f) % 3;
                    for (int k = 0; k < dots; ++k) {
                        fillCircleBlend(fb, W, H, ex + (k - 1) * 2.4f * sc, ey, fmaxf(0.85f, 0.95f * sc), rgb565(232, 240, 252), 0.96f);
                    }
                }
            } else if (!fishing.fishOnHook) {
                drawDockedLine(handX, handY, tipX, tipY);
            }
            // Clearly visible wiggling caught fish hanging tautly from the SINGLE fishing line (stage 5/6) or carried in hand into bucket (stage 7)!
            if (fishing.fishOnHook) {
                float wig = sinf(fishing.fishWiggle) * 0.32f;
                if (fishing.stage == 5 || fishing.stage == 6) {
                    float mouthX = fishing.fishX - 3.6f * S;
                    float mouthY = fishing.fishY;
                    drawLineBlend(fb, W, H, tipX, tipY, mouthX, mouthY, lineC, 0.78f, 1.0f);
                    float bx = tipX + (mouthX - tipX) * 0.68f;
                    float by = tipY + (mouthY - tipY) * 0.68f;
                    fillCircleBlend(fb, W, H, bx, by - 1.1f * S, fmaxf(1.1f, 1.6f * S), rgb565(242, 52, 52), 0.96f);
                    fillCircleBlend(fb, W, H, bx, by + 0.5f * S, fmaxf(1.0f, 1.4f * S), rgb565(250, 250, 250), 0.96f);
                }
                drawCaughtFish(fishing.fishX, fishing.fishY, wig, 1.0f, (fishing.stage != 7 || fishing.timer < 0.65f));
            }
        }
    }
}

void NatureScene::drawStoneSkipPropsOnly(uint16_t* fb) {
    if (!stoneSkip.active) return;
    // 1. Airborne flat skipping pebble + subtle reflection shadow on the water!
    if (stoneSkip.stoneInFlight) {
        uint16_t pebC = lerp565(rgb565(138, 144, 152), rgb565(56, 62, 74), nightBlend * 0.65f);
        uint16_t pebHi = lerp565(rgb565(204, 210, 218), rgb565(92, 98, 112), nightBlend * 0.65f);
        fillEllipseRot(fb, W, H, stoneSkip.stoneX, stoneSkip.stoneY + 1.0f * S, 2.8f * S, 1.0f * S, 0.0f, rgb565(24, 42, 58), 0.35f);
        float sy = stoneSkip.stoneY - stoneSkip.stoneZ;
        fillEllipseRot(fb, W, H, stoneSkip.stoneX, sy, 2.8f * S, 1.4f * S, 0.0f, pebC, 0.98f);
        fillEllipseRot(fb, W, H, stoneSkip.stoneX - 0.5f * S, sy - 0.3f * S, 1.4f * S, 0.6f * S, 0.0f, pebHi, 0.72f);
    }
    // 2. Crisp white water splash crown droplets on skip bounce & final "ポチャン！" plunge!
    if (stoneSkip.splashT > 0.04f) {
        float sp = 1.0f - stoneSkip.splashT;
        float a = stoneSkip.splashT * 0.90f;
        uint16_t spCol = lerp565(rgb565(238, 250, 255), rgb565(132, 154, 178), nightBlend * 0.55f);
        float arcH = sinf(sp * 3.14159f) * (stoneSkip.stoneInFlight ? 8.5f : 14.0f) * S;
        for (int k = -2; k <= 2; ++k) {
            float dx = k * (2.6f + sp * 5.2f) * S;
            float dy = -arcH * (1.0f - fabsf((float)k) * 0.22f);
            fillCircleBlend(fb, W, H, stoneSkip.splashX + dx, stoneSkip.splashY + dy, fmaxf(1.0f, (1.8f - sp * 0.8f) * S), spCol, a);
        }
    }
}

void NatureScene::drawDuckPrankPropsOnly(uint16_t* fb) {
    if (!duckPrank.active) return;
    if (duckPrank.pebbleInFlight) {
        uint16_t pebC = lerp565(rgb565(132, 138, 146), rgb565(56, 62, 74), nightBlend * 0.65f);
        float py = duckPrank.pebbleY - duckPrank.pebbleZ;
        fillCircleBlend(fb, W, H, duckPrank.pebbleX, py, 2.2f * S, pebC, 0.98f);
    }
    if (duckPrank.splashT > 0.04f) {
        float sp = 1.0f - duckPrank.splashT;
        float a = duckPrank.splashT * 0.92f;
        uint16_t spCol = lerp565(rgb565(238, 250, 255), rgb565(132, 154, 178), nightBlend * 0.55f);
        float arcH = sinf(sp * 3.14159f) * 14.5f * S;
        for (int k = -2; k <= 2; ++k) {
            float dx = k * (2.8f + sp * 5.6f) * S;
            float dy = -arcH * (1.0f - fabsf((float)k) * 0.20f);
            fillCircleBlend(fb, W, H, duckPrank.splashX + dx, duckPrank.splashY + dy, fmaxf(1.0f, (1.9f - sp * 0.8f) * S), spCol, a);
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
    // 1. Spacious Wooden Doghouse (~44x52px at 720p — sleeping Shiba inside & sitting Shiba outside read clearly, ZERO dark green blob in front!)
    float hx = petDog.homeX, hy = petDog.homeY, hs = 2.15f * S;
    uint16_t wallC = lerp565(rgb565(208, 160, 104), rgb565(80, 62, 46), nightBlend * 0.72f);
    uint16_t shadeW= lerp565(rgb565(176, 130, 80), rgb565(64, 48, 36), nightBlend * 0.72f);
    uint16_t roofC = lerp565(rgb565(182, 64, 54), rgb565(70, 28, 30), nightBlend * 0.72f);
    uint16_t darkC = rgb565(24, 19, 16);
    int dw = max(18, (int)(20.8f * hs)), dh = max(14, (int)(15.2f * hs));
    // Sun/Moon directional cast shadow ONLY when direct sun/moonlight is visible (ZERO in cloudy/rainy!)
    drawGroundCastShadow(fb, hx, hy, 10.5f * hs, 2.6f * hs, 20.0f * hs, 0.85f);
    fillRectBlend(fb, W, H, (int)(hx - dw * 0.5f), (int)(hy - dh), dw, dh, wallC, 255);
    // Subtle wood plank shadow on side
    fillRectBlend(fb, W, H, (int)(hx + dw * 0.26f), (int)(hy - dh), max(2, dw / 4), dh, shadeW, 180);
    // Wide open arched entrance doorway so sleeping Shiba is unmistakable!
    fillRectBlend(fb, W, H, (int)(hx - 6.0f * hs), (int)(hy - 10.2f * hs), max(8, (int)(12.0f * hs)), max(8, (int)(10.2f * hs)), darkC, 248);
    fillUpperSemiCircle(fb, W, H, hx, hy - 10.2f * hs, 6.0f * hs, darkC, 0.97f);
    // Pitched red roof with overhanging eaves
    float rpx[3] = { hx - 13.8f * hs, hx, hx + 13.8f * hs };
    float rpy[3] = { hy - dh + 1.0f * hs, hy - dh - 9.2f * hs, hy - dh + 1.0f * hs };
    fillPolygonBlend(fb, W, H, rpx, rpy, 3, roofC, 1.0f);
    if (snowLevel > 0.25f) {
        drawLineBlend(fb, W, H, rpx[0], rpy[0], rpx[1], rpy[1], rgb565(244, 248, 255), constrain(snowLevel, 0.0f, 0.95f), 2.4f * hs);
        drawLineBlend(fb, W, H, rpx[1], rpy[1], rpx[2], rpy[2], rgb565(244, 248, 255), constrain(snowLevel, 0.0f, 0.95f), 2.4f * hs);
    }
    if (petDog.state == 0) {
        // Cozy warm cushion + curled Shiba Inu nestled cleanly INSIDE the doghouse doorway!
        float ds = 1.56f * S;
        float breath = sinf(petDog.zzzPhase * 1.4f) * 0.45f * ds;
        uint16_t matC   = lerp565(rgb565(156, 86, 62),  rgb565(52, 30, 26),  nightBlend * 0.78f);
        uint16_t furC   = lerp565(rgb565(228, 162, 74), rgb565(92, 66, 38),  nightBlend * 0.74f);
        uint16_t creamC = lerp565(rgb565(250, 236, 208), rgb565(110, 102, 92), nightBlend * 0.74f);
        uint16_t colrC  = lerp565(rgb565(248, 42, 50),  rgb565(168, 34, 40), nightBlend * 0.50f);
        uint16_t tagC   = lerp565(rgb565(255, 224, 72), rgb565(192, 164, 52), nightBlend * 0.45f);
        // Cozy cushion mat right on the interior floor
        fillEllipseRot(fb, W, H, hx, hy - 1.2f * ds, 5.8f * ds, 1.6f * ds, 0.0f, matC, 0.96f);
        // Curled sleeping body framed cleanly inside the arched entrance
        fillEllipseRot(fb, W, H, hx + 0.8f * ds, hy - 3.4f * ds, 5.2f * ds, 3.2f * ds + breath * 0.5f, 0.0f, furC, 0.99f);
        // Resting head on paws + pointed Shiba ear + closed sleepy eye + clearly visible red collar & golden tag on top!
        fillCircleBlend(fb, W, H, hx - 2.0f * ds, hy - 4.2f * ds, 2.9f * ds, furC, 0.99f);
        float earX[3] = { hx - 3.3f * ds, hx - 2.4f * ds, hx - 0.7f * ds };
        float earY[3] = { hy - 6.0f * ds, hy - 9.0f * ds, hy - 6.2f * ds };
        fillPolygonBlend(fb, W, H, earX, earY, 3, furC, 1.0f);
        fillCircleBlend(fb, W, H, hx - 3.3f * ds, hy - 3.5f * ds, 1.4f * ds, creamC, 0.96f);
        fillCircleBlend(fb, W, H, hx - 4.2f * ds, hy - 3.7f * ds, fmaxf(0.8f, 0.9f * ds), rgb565(24, 20, 20), 0.99f);
        drawLineBlend(fb, W, H, hx - 2.8f * ds, hy - 4.6f * ds, hx - 1.3f * ds, hy - 4.6f * ds, rgb565(28, 22, 20), 0.98f, 1.2f);
        drawLineBlend(fb, W, H, hx - 0.2f * ds, hy - 6.0f * ds, hx + 0.9f * ds, hy - 2.0f * ds, rgb565(92, 16, 20), 0.95f, fmaxf(2.4f, 2.8f * ds));
        drawLineBlend(fb, W, H, hx - 0.2f * ds, hy - 6.0f * ds, hx + 0.9f * ds, hy - 2.0f * ds, colrC, 1.0f, fmaxf(1.8f, 2.2f * ds));
        fillCircleBlend(fb, W, H, hx + 0.8f * ds, hy - 1.9f * ds, fmaxf(1.1f, 1.35f * ds), tagC, 1.0f);
        // Gentle rising sleeping "z" breath indicator above roof!
        float zc = fmodf(petDog.zzzPhase * 0.45f, 1.0f);
        float za = sinf(zc * 3.1415926f) * 0.86f;
        float zx = hx + 5.5f * hs + sinf(zc * 5.0f) * 2.5f * S;
        float zy = hy - dh - 7.5f * hs - zc * 14.0f * S;
        uint16_t zCol = rgb565(216, 232, 255);
        float zs = (2.4f + zc * 1.5f) * S;
        drawLineBlend(fb, W, H, zx - zs, zy - zs, zx + zs, zy - zs, zCol, za, 1.2f);
        drawLineBlend(fb, W, H, zx + zs, zy - zs, zx - zs, zy + zs, zCol, za, 1.2f);
        drawLineBlend(fb, W, H, zx - zs, zy + zs, zx + zs, zy + zs, zCol, za, 1.2f);
    }
}

void NatureScene::drawPetDogOnly(uint16_t* fb) {
    // 2. Family Pet Dog (Smooth 3D-perspective continuous rotation — ZERO instant left/right flip during spins or turns!)
    const auto& d = petDog;
    if (d.state == 0) return;
    // Match EXACT same 2.5D depth scaling as wild dogs so Pet Dog & Wild Dog are 100% identical in size at same Y!
    float depthFrac = constrain((d.y - H * 0.68f) / fmaxf(1.0f, H * 0.20f), 0.0f, 1.0f);
    float ds = 1.48f * (0.78f + 0.38f * depthFrac) * S;
    float dir = constrain(d.faceDir, -1.0f, 1.0f); // Continuous -1..0..+1 perspective rotation!
    float absD = fabsf(dir);
    bool isSpinning = (d.state == 7 && d.trickStage == 2);
    bool facingBack = isSpinning && (sinf(d.spinPhase) < 0.0f);
    uint16_t furC   = lerp565(rgb565(224, 158, 72), rgb565(94, 68, 38), nightBlend * 0.70f);
    uint16_t shadeC = lerp565(rgb565(188, 126, 52), rgb565(72, 50, 28), nightBlend * 0.70f);
    uint16_t creamC = lerp565(rgb565(248, 234, 206), rgb565(112, 104, 94), nightBlend * 0.70f);
    uint16_t colrC  = lerp565(rgb565(248, 42, 50), rgb565(168, 34, 40), nightBlend * 0.48f);
    uint16_t colrRim = lerp565(rgb565(126, 18, 22), rgb565(64, 12, 16), nightBlend * 0.55f);
    uint16_t tagC   = lerp565(rgb565(255, 224, 68), rgb565(198, 168, 52), nightBlend * 0.45f);

    // Draw unmistakable red collar + shining golden tag ALWAYS on top of neck/head seam so it NEVER vanishes in any action!
    auto drawDogCollar = [&](float x0, float y0, float x1, float y1, float tagX, float tagY, bool showTag = true) {
        drawLineBlend(fb, W, H, x0, y0, x1, y1, colrRim, 0.96f, fmaxf(2.9f, 3.4f * ds));
        drawLineBlend(fb, W, H, x0, y0, x1, y1, colrC,   1.00f, fmaxf(2.1f, 2.5f * ds));
        if (showTag) {
            fillCircleBlend(fb, W, H, tagX, tagY, fmaxf(1.55f, 1.85f * ds), colrRim, 0.95f);
            fillCircleBlend(fb, W, H, tagX, tagY, fmaxf(1.15f, 1.40f * ds), tagC,    1.00f);
        }
    };

    float by = d.y - d.dogJumpY;
    bool isSitting  = ((d.state == 1 || d.state == 4 || d.state == 7) && d.posture == 1 && d.walkBlend < 0.2f && !isSpinning);
    bool isLying    = (d.state == 1 && d.posture == 2 && d.walkBlend < 0.2f && !isSpinning);
    bool isSniffing = ((d.state == 1 || d.state == 4) && d.posture == 4 && d.walkBlend < 0.2f && !isSpinning);
    bool isDrinking = (d.state == 1 && d.posture == 5 && d.walkBlend < 0.2f && !isSpinning);
    bool isPlayBow  = (d.state == 4 && d.posture == 6 && d.walkBlend < 0.2f && !isSpinning);
    float wag = sinf(d.tailPhase) * 2.4f * ds;

    // Sun/Moon directional ground cast shadow (vanishes completely when overcast/rainy!)
    drawGroundCastShadow(fb, d.x, d.y, (isSitting ? 6.5f : (5.0f + 3.5f * absD)) * ds, 2.0f * ds, 14.0f * ds, 0.88f);

    float headX = d.x + dir * 8.2f * ds;
    float headY = by - 13.0f * ds;

    auto drawDogHead = [&](float hx, float hy, bool backView) {
        // Pointed Shiba ears: both visible when turning toward front/back!
        float earSpread = (1.0f - absD) * 2.6f * ds;
        float eLx[3] = { hx - dir * 2.2f * ds - earSpread - 1.2f * ds, hx - dir * 1.0f * ds - earSpread - 0.6f * ds, hx + dir * 1.0f * ds - earSpread };
        float eLy[3] = { hy - 3.0f * ds, hy - 7.5f * ds, hy - 3.2f * ds };
        fillPolygonBlend(fb, W, H, eLx, eLy, 3, furC, 1.0f);
        if (absD < 0.78f) {
            float eRx[3] = { hx + earSpread - 0.6f * ds, hx + earSpread + 1.2f * ds, hx + earSpread + 2.4f * ds };
            float eRy[3] = { hy - 3.2f * ds, hy - 7.4f * ds, hy - 3.0f * ds };
            fillPolygonBlend(fb, W, H, eRx, eRy, 3, shadeC, 1.0f);
        }
        fillCircleBlend(fb, W, H, hx, hy, 4.4f * ds, furC, 1.0f);
        if (!backView) {
            // Front/side face: cream muzzle, dark nose & eyes (shows BOTH eyes smoothly when facing front!)
            fillCircleBlend(fb, W, H, hx + dir * 2.3f * ds, hy + 0.8f * ds, (1.8f + 0.4f * absD) * ds, creamC, 0.96f);
            fillCircleBlend(fb, W, H, hx + dir * 3.8f * ds, hy + 0.4f * ds, fmaxf(0.85f, 1.0f * ds), rgb565(24, 20, 20), 1.0f);
            if (absD < 0.55f) {
                // Cute twin front-facing Shiba eyes!
                fillCircleBlend(fb, W, H, hx - 1.5f * ds + dir * 0.8f * ds, hy - 0.8f * ds, fmaxf(0.8f, 0.9f * ds), rgb565(24, 20, 20), 1.0f);
                fillCircleBlend(fb, W, H, hx + 1.5f * ds + dir * 0.8f * ds, hy - 0.8f * ds, fmaxf(0.8f, 0.9f * ds), rgb565(24, 20, 20), 1.0f);
            } else {
                fillCircleBlend(fb, W, H, hx + dir * 1.3f * ds, hy - 0.8f * ds, fmaxf(0.80f, 0.9f * ds), rgb565(24, 20, 20), 1.0f);
            }
        }
    };

    if (isSitting) {
        // Authentic upright "おすわり" sitting posture!
        drawLineBlend(fb, W, H, d.x - dir * 5.2f * ds, by - 2.4f * ds, d.x - dir * 9.2f * ds + wag * 0.7f, by - 6.8f * ds, furC, 1.0f, fmaxf(1.8f, 2.4f * ds));
        fillEllipseRot(fb, W, H, d.x - dir * 2.2f * ds, by - 3.6f * ds, 4.4f * ds, 3.6f * ds, 0.0f, furC, 1.0f);
        fillEllipseRot(fb, W, H, d.x + dir * 0.6f * ds, by - 7.4f * ds, 4.4f * ds, 6.2f * ds, -dir * 0.36f, furC, 1.0f);
        fillEllipseRot(fb, W, H, d.x + dir * 2.8f * ds, by - 7.8f * ds, 2.4f * ds, 4.2f * ds, -dir * 0.25f, creamC, 0.92f);
        drawLineBlend(fb, W, H, d.x + dir * 3.0f * ds, by - 7.2f * ds, d.x + dir * 3.8f * ds, by, furC, 1.0f, fmaxf(1.6f, 2.2f * ds));
        drawLineBlend(fb, W, H, d.x + dir * 1.4f * ds, by - 6.6f * ds, d.x + dir * 2.2f * ds, by, furC, 1.0f, fmaxf(1.5f, 2.0f * ds));
        headX = d.x + dir * 4.0f * ds;
        headY = by - 14.2f * ds;
        drawDogHead(headX, headY, false);
        drawDogCollar(d.x + dir * 0.6f * ds, by - 11.4f * ds, d.x + dir * 5.2f * ds, by - 9.8f * ds, d.x + dir * 5.3f * ds, by - 8.7f * ds);
    } else if (isLying) {
        // Relaxed lying-down / sphinx sunbathing posture
        drawLineBlend(fb, W, H, d.x - dir * 7.5f * ds, by - 3.6f * ds, d.x - dir * 10.8f * ds + wag * 0.5f, by - 7.2f * ds, furC, 1.0f, fmaxf(1.7f, 2.3f * ds));
        fillEllipseRot(fb, W, H, d.x, by - 4.0f * ds, (4.8f + 4.2f * absD) * ds, 4.0f * ds, 0.0f, furC, 1.0f);
        fillEllipseRot(fb, W, H, d.x + dir * 1.2f * ds, by - 2.6f * ds, (3.0f + 2.2f * absD) * ds, 1.8f * ds, 0.0f, creamC, 0.90f);
        drawLineBlend(fb, W, H, d.x + dir * 5.2f * ds, by - 2.2f * ds, d.x + dir * 11.2f * ds, by - 0.6f * ds, furC, 1.0f, fmaxf(1.6f, 2.1f * ds));
        headX = d.x + dir * 8.2f * ds;
        headY = by - 7.6f * ds;
        drawDogHead(headX, headY, false);
        drawDogCollar(d.x + dir * 4.2f * ds, by - 7.0f * ds, d.x + dir * 7.5f * ds, by - 3.5f * ds, d.x + dir * 7.8f * ds, by - 2.5f * ds);
    } else if (isSniffing || isDrinking) {
        // Curious ground/tree sniffing OR pond-edge water drinking posture (head & nose dipped low with rhythmic bob!)
        float bob = sinf(d.actPhase * (isDrinking ? 9.5f : 7.5f)) * 1.15f * ds;
        float legOff = (2.1f + 2.7f * absD) * ds;
        drawLineBlend(fb, W, H, d.x - dir * 6.8f * ds, by - 9.0f * ds, d.x - dir * 10.2f * ds + wag, by - 14.8f * ds, furC, 1.0f, fmaxf(1.7f, 2.4f * ds));
        drawLineBlend(fb, W, H, d.x - legOff, by - 5.8f * ds, d.x - legOff, by, shadeC, 1.0f, fmaxf(1.6f, 2.2f * ds));
        drawLineBlend(fb, W, H, d.x + legOff, by - 5.4f * ds, d.x + legOff + dir * 1.2f * ds, by, furC, 1.0f, fmaxf(1.6f, 2.2f * ds));
        fillEllipseRot(fb, W, H, d.x, by - 8.2f * ds, (4.8f + 3.8f * absD) * ds, 4.4f * ds, dir * 0.22f, furC, 1.0f);
        fillEllipseRot(fb, W, H, d.x + dir * 1.5f * ds, by - 6.6f * ds, (2.6f + 2.2f * absD) * ds, 2.2f * ds, dir * 0.20f, creamC, 0.90f);
        // Sloped neck reaching down toward grass / pond water + head + red collar drawn ON TOP!
        headX = d.x + dir * (isDrinking ? 10.2f : 9.4f) * ds;
        headY = by - (isDrinking ? 4.4f : 5.6f) * ds + bob;
        drawLineBlend(fb, W, H, d.x + dir * 5.2f * ds, by - 8.2f * ds, headX - dir * 2.0f * ds, headY - 0.8f * ds, furC, 1.0f, fmaxf(2.6f, 3.8f * ds));
        drawDogHead(headX, headY, false);
        float cx0 = d.x + dir * 5.2f * ds, cy0 = by - 9.4f * ds + bob * 0.35f;
        float cx1 = d.x + dir * 7.6f * ds, cy1 = by - 5.2f * ds + bob * 0.65f;
        drawDogCollar(cx0, cy0, cx1, cy1, cx1 + dir * 0.4f * ds, cy1 + 1.0f * ds);
    } else if (isPlayBow) {
        // Joyful classic canine Play-Bow ("あそぼうよ!"): front elbows flat on grass, rump & curly wagging tail high up!
        float bowBob = sinf(d.actPhase * 8.5f) * 0.7f * ds;
        // High energetic wagging tail
        drawLineBlend(fb, W, H, d.x - dir * 6.0f * ds, by - 11.2f * ds, d.x - dir * 9.8f * ds + wag * 1.35f, by - 17.5f * ds, furC, 1.0f, fmaxf(1.8f, 2.5f * ds));
        // Tall hind legs & raised rump
        drawLineBlend(fb, W, H, d.x - dir * 5.0f * ds, by - 8.6f * ds, d.x - dir * 5.6f * ds, by, shadeC, 1.0f, fmaxf(1.6f, 2.2f * ds));
        drawLineBlend(fb, W, H, d.x - dir * 3.2f * ds, by - 8.4f * ds, d.x - dir * 3.6f * ds, by, furC,   1.0f, fmaxf(1.6f, 2.2f * ds));
        // Front paws stretched flat forward on grass
        drawLineBlend(fb, W, H, d.x + dir * 2.4f * ds, by - 4.2f * ds, d.x + dir * 9.6f * ds, by - 0.6f * ds, furC, 1.0f, fmaxf(1.6f, 2.2f * ds));
        // Playfully angled torso (rump high, chest dipped low!)
        fillEllipseRot(fb, W, H, d.x - dir * 0.4f * ds, by - 7.6f * ds + bowBob * 0.4f, 8.2f * ds, 4.3f * ds, dir * 0.42f, furC, 1.0f);
        fillEllipseRot(fb, W, H, d.x + dir * 2.2f * ds, by - 5.4f * ds + bowBob * 0.4f, 4.2f * ds, 2.2f * ds, dir * 0.35f, creamC, 0.92f);
        headX = d.x + dir * 8.4f * ds;
        headY = by - 8.4f * ds + bowBob;
        drawDogHead(headX, headY, false);
        drawDogCollar(d.x + dir * 3.4f * ds, by - 8.8f * ds + bowBob * 0.5f,
                      d.x + dir * 6.5f * ds, by - 4.8f * ds + bowBob * 0.5f,
                      d.x + dir * 6.8f * ds, by - 3.7f * ds + bowBob * 0.5f);
    } else {
        // Standing / walking / running / 360-degree spinning Shiba Inu with smooth 3D foreshortening!
        float stride = sinf(d.animTime * 4.5f) * 3.2f * ds * (isSpinning ? 1.0f : d.walkBlend);
        float bodyRx = (4.6f + 3.9f * absD) * ds;
        float legOff = (2.1f + 2.7f * absD) * ds;
        headX = d.x + dir * 7.8f * ds;
        headY = by - 13.0f * ds;
        float tailBaseX = d.x - dir * 6.8f * ds;
        float tailTipX  = d.x - dir * 10.2f * ds + wag;

        if (facingBack) {
            // Back half of 360° spin: head drawn behind shoulders, red collar visible cleanly across back of neck!
            drawDogHead(headX, headY, true);
            drawLineBlend(fb, W, H, d.x - legOff, by - 5.5f * ds, d.x - legOff - stride * absD, by, shadeC, 1.0f, fmaxf(1.6f, 2.2f * ds));
            drawLineBlend(fb, W, H, d.x + legOff, by - 5.5f * ds, d.x + legOff + stride * absD, by, furC,   1.0f, fmaxf(1.6f, 2.2f * ds));
            fillEllipseRot(fb, W, H, d.x, by - 8.5f * ds, bodyRx, 4.6f * ds, 0.0f, furC, 1.0f);
            drawDogCollar(d.x + dir * 4.0f * ds - (1.0f - absD) * 2.8f * ds, by - 11.4f * ds,
                          d.x + dir * 6.8f * ds + (1.0f - absD) * 2.8f * ds, by - 9.0f * ds,
                          d.x + dir * 5.4f * ds, by - 9.6f * ds, false);
            drawLineBlend(fb, W, H, tailBaseX, by - 8.5f * ds, tailTipX, by - 14.5f * ds, furC, 1.0f, fmaxf(1.9f, 2.6f * ds));
            fillCircleBlend(fb, W, H, tailTipX, by - 14.5f * ds, 1.8f * ds, creamC, 0.92f);
        } else {
            // Front / side half: tail behind, torso + cream chest, head, then VIVID RED COLLAR + GOLDEN TAG on top!
            drawLineBlend(fb, W, H, tailBaseX, by - 8.5f * ds, tailTipX, by - 14.5f * ds, furC, 1.0f, fmaxf(1.7f, 2.4f * ds));
            drawLineBlend(fb, W, H, d.x - legOff, by - 5.5f * ds, d.x - legOff - stride * absD, by, shadeC, 1.0f, fmaxf(1.6f, 2.2f * ds));
            drawLineBlend(fb, W, H, d.x + legOff, by - 5.5f * ds, d.x + legOff + stride * absD, by, furC,   1.0f, fmaxf(1.6f, 2.2f * ds));
            fillEllipseRot(fb, W, H, d.x, by - 8.5f * ds, bodyRx, 4.6f * ds, 0.0f, furC, 1.0f);
            fillEllipseRot(fb, W, H, d.x + dir * 1.2f * ds, by - 6.8f * ds, (2.8f + 2.4f * absD) * ds, 2.4f * ds, 0.0f, creamC, 0.92f);
            drawDogHead(headX, headY, false);
            float cx0 = d.x + dir * 4.2f * ds - (1.0f - absD) * 3.0f * ds;
            float cy0 = by - (11.5f - (1.0f - absD) * 1.4f) * ds;
            float cx1 = d.x + dir * 7.2f * ds + (1.0f - absD) * 3.0f * ds;
            float cy1 = by - (8.4f + (1.0f - absD) * 1.7f) * ds;
            float tx  = (absD < 0.45f) ? (d.x + dir * 5.6f * ds) : (cx1 + dir * 0.2f * ds);
            float ty  = (absD < 0.45f) ? (by - 8.4f * ds)        : (cy1 + 0.9f * ds);
            drawDogCollar(cx0, cy0, cx1, cy1, tx, ty);
        }
    }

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
    // 3. Family Pet Cat (100% solid plump Cream-Orange Tabby wearing BLUE COLLAR + GOLDEN BELL — zero see-through gaps!)
    if (!petCat.indoors) {
        const auto& c = petCat;
        // Match EXACT same 2.5D depth scaling as wild cats so Pet Cat & Wild Cat are 100% identical in size at same Y!
        float depthFrac = constrain((c.y - H * 0.68f) / fmaxf(1.0f, H * 0.20f), 0.0f, 1.0f);
        float cs = 1.06f * (0.78f + 0.38f * depthFrac) * S;
        float dir = (c.faceDir >= 0.0f) ? 1.0f : -1.0f;
        uint16_t furC   = lerp565(rgb565(246, 194, 118), rgb565(102, 82, 54), nightBlend * 0.70f);
        uint16_t shadeC = lerp565(rgb565(214, 158, 86),  rgb565(82, 64, 42),  nightBlend * 0.70f);
        uint16_t creamC = lerp565(rgb565(254, 238, 212), rgb565(118, 106, 92), nightBlend * 0.70f);
        uint16_t strpC  = lerp565(rgb565(192, 118, 48),  rgb565(76, 48, 26),  nightBlend * 0.70f);
        uint16_t colrC   = lerp565(rgb565(34, 158, 254), rgb565(30, 114, 198), nightBlend * 0.45f); // Vivid bright blue pet collar!
        uint16_t colrRim = lerp565(rgb565(14, 68, 134),  rgb565(12, 42, 86),   nightBlend * 0.55f);
        uint16_t bellC   = lerp565(rgb565(255, 226, 68), rgb565(202, 174, 54), nightBlend * 0.42f); // Shining golden bell!
        float hopLift = (c.hopPhase > 0.0f) ? (sinf(c.hopPhase * 3.1415926f) * 9.0f * cs) : 0.0f;
        bool inShallowWater = (hopLift < 0.5f && isPointInPondWater(c.x, c.y));
        float sinkY = inShallowWater ? (3.2f * cs) : 0.0f;
        float cy = c.y - hopLift + sinkY;
        bool isSitting = ((c.state == 3 || c.state == 8) && c.walkBlend < 0.2f && hopLift < 0.5f && !inShallowWater);
        float tw = sinf(c.tailPhase) * 2.4f * cs;

        if (!inShallowWater) {
            drawGroundCastShadow(fb, c.x, c.y, (isSitting ? 5.2f : 6.4f) * cs, 1.6f * cs, 11.0f * cs, 0.84f);
        }

        float headX, headY;
        float colX0, colY0, colX1, colY1, bellX, bellY;
        if (isSitting) {
            // Cozy solid sitting cat posture ("おすわり") with wrapped tail!
            drawLineBlend(fb, W, H, c.x - dir * 4.5f * cs, cy - 2.0f * cs, c.x - dir * 8.2f * cs + tw * 0.6f, cy - 7.5f * cs, furC, 1.0f, fmaxf(1.6f, 2.2f * cs));
            fillEllipseRot(fb, W, H, c.x - dir * 1.4f * cs, cy - 3.6f * cs, 4.4f * cs, 3.6f * cs, 0.0f, furC, 1.0f);
            fillEllipseRot(fb, W, H, c.x + dir * 0.8f * cs, cy - 6.8f * cs, 4.0f * cs, 5.2f * cs, -dir * 0.28f, furC, 1.0f);
            fillEllipseRot(fb, W, H, c.x + dir * 2.6f * cs, cy - 6.4f * cs, 2.0f * cs, 3.4f * cs, -dir * 0.20f, creamC, 1.0f);
            drawLineBlend(fb, W, H, c.x + dir * 2.2f * cs, cy - 5.2f * cs, c.x + dir * 2.8f * cs, cy, furC, 1.0f, fmaxf(1.5f, 2.0f * cs));
            headX = c.x + dir * 3.0f * cs;
            headY = cy - 12.6f * cs;
            colX0 = c.x + dir * 0.2f * cs; colY0 = cy - 10.2f * cs;
            colX1 = c.x + dir * 4.8f * cs; colY1 = cy - 8.7f * cs;
            bellX = c.x + dir * 4.9f * cs; bellY = cy - 7.8f * cs;
        } else {
            // Solid walking / roaming cat with 4 legs + filled neck/chest (ZERO gaps!)
            float stride = sinf(c.animTime * 4.8f) * 2.6f * cs * c.walkBlend;
            drawLineBlend(fb, W, H, c.x - dir * 5.8f * cs, cy - 6.8f * cs, c.x - dir * 9.5f * cs + tw, cy - 14.2f * cs, furC, 1.0f, fmaxf(1.5f, 2.1f * cs));
            drawLineBlend(fb, W, H, c.x - 2.6f * cs, cy - 4.8f * cs, c.x - 2.6f * cs + stride, cy, shadeC, 1.0f, fmaxf(1.3f, 1.8f * cs));
            drawLineBlend(fb, W, H, c.x + 2.6f * cs, cy - 4.8f * cs, c.x + 2.6f * cs - stride, cy, shadeC, 1.0f, fmaxf(1.3f, 1.8f * cs));
            drawLineBlend(fb, W, H, c.x - 4.0f * cs, cy - 4.8f * cs, c.x - 4.0f * cs - stride, cy, furC, 1.0f, fmaxf(1.4f, 1.9f * cs));
            drawLineBlend(fb, W, H, c.x + 4.0f * cs, cy - 4.8f * cs, c.x + 4.0f * cs + stride, cy, furC, 1.0f, fmaxf(1.4f, 1.9f * cs));
            fillEllipseRot(fb, W, H, c.x, cy - 6.8f * cs, 7.2f * cs, 4.1f * cs, 0.0f, furC, 1.0f);
            fillCircleBlend(fb, W, H, c.x + dir * 4.6f * cs, cy - 8.4f * cs, 3.6f * cs, furC, 1.0f); // Solid neck/chest!
            fillEllipseRot(fb, W, H, c.x + dir * 0.8f * cs, cy - 5.2f * cs, 4.4f * cs, 1.8f * cs, 0.0f, creamC, 1.0f);
            drawLineBlend(fb, W, H, c.x - 2.0f * cs, cy - 10.4f * cs, c.x - 2.0f * cs, cy - 7.0f * cs, strpC, 1.0f, fmaxf(1.2f, 1.5f * cs));
            drawLineBlend(fb, W, H, c.x + 0.8f * cs, cy - 10.4f * cs, c.x + 0.8f * cs, cy - 7.0f * cs, strpC, 1.0f, fmaxf(1.2f, 1.5f * cs));
            headX = c.x + dir * 6.4f * cs;
            headY = cy - 11.4f * cs;
            colX0 = c.x + dir * 3.1f * cs; colY0 = cy - 10.4f * cs;
            colX1 = c.x + dir * 6.8f * cs; colY1 = cy - 7.0f * cs;
            bellX = c.x + dir * 7.0f * cs; bellY = cy - 6.1f * cs;
        }
        bool isMeowingAtDoor = (c.state == 8 && c.meowFxTimer > 0.0f);
        if (isMeowingAtDoor) {
            // Look slightly upward toward the door/human while calling "ニャー…"
            headY -= 0.75f * cs;
        }
        fillCircleBlend(fb, W, H, headX, headY, 3.9f * cs, furC, 1.0f);
        float ear1x[3] = { headX - dir * 2.2f * cs, headX - dir * 1.4f * cs, headX + dir * 0.4f * cs };
        float ear1y[3] = { headY - 2.6f * cs, headY - 6.6f * cs, headY - 2.8f * cs };
        float ear2x[3] = { headX + dir * 0.2f * cs, headX + dir * 1.8f * cs, headX + dir * 2.8f * cs };
        float ear2y[3] = { headY - 2.8f * cs, headY - 6.4f * cs, headY - 2.4f * cs };
        fillPolygonBlend(fb, W, H, ear1x, ear1y, 3, furC, 1.0f);
        fillPolygonBlend(fb, W, H, ear2x, ear2y, 3, shadeC, 1.0f);
        fillCircleBlend(fb, W, H, headX + dir * 1.6f * cs, headY - 0.5f * cs, fmaxf(0.75f, 0.9f * cs), rgb565(32, 46, 32), 1.0f);
        fillCircleBlend(fb, W, H, headX + dir * 3.4f * cs, headY + 0.4f * cs, fmaxf(0.65f, 0.75f * cs), rgb565(242, 132, 146), 1.0f);
        // Draw vivid BLUE collar + shining GOLDEN BELL strictly ON TOP of head/neck seam so it NEVER disappears in any action!
        drawLineBlend(fb, W, H, colX0, colY0, colX1, colY1, colrRim, 0.96f, fmaxf(2.6f, 3.2f * cs));
        drawLineBlend(fb, W, H, colX0, colY0, colX1, colY1, colrC,   1.00f, fmaxf(1.9f, 2.4f * cs));
        fillCircleBlend(fb, W, H, bellX, bellY, fmaxf(1.55f, 1.85f * cs), colrRim, 0.96f);
        fillCircleBlend(fb, W, H, bellX, bellY, fmaxf(1.20f, 1.45f * cs), bellC,   1.00f);
        if (isMeowingAtDoor) {
            // Cute tiny open pink meow mouth + delicate expanding voice-ripple lines radiating toward the door!
            float mProg = 1.0f - constrain(c.meowFxTimer / 1.35f, 0.0f, 1.0f);
            float mAlpha = sinf(mProg * 3.1415926f) * 0.86f;
            if (mProg < 0.65f) {
                fillCircleBlend(fb, W, H, headX + dir * 3.3f * cs, headY + 1.55f * cs, fmaxf(0.7f, 0.95f * cs), rgb565(236, 108, 128), 0.92f);
            }
            uint16_t waveC = lerp565(rgb565(255, 250, 232), rgb565(220, 232, 248), nightBlend * 0.35f);
            for (int w = 0; w < 2; ++w) {
                float d = (3.8f + w * 2.8f + mProg * 4.5f) * cs;
                float wx0 = headX + dir * (3.6f * cs + d * 0.72f);
                float wy0 = headY - (1.8f * cs + d * 0.42f);
                float wx1 = wx0 + dir * 1.4f * cs;
                float wy1 = wy0 - 1.9f * cs;
                float wx2 = wx0 + dir * 2.0f * cs;
                float wy2 = wy0 + 1.6f * cs;
                drawLineBlend(fb, W, H, wx1, wy1, wx0 + dir * 2.2f * cs, wy0 - 0.15f * cs, waveC, mAlpha * (1.0f - w * 0.28f), fmaxf(1.0f, 1.25f * S));
                drawLineBlend(fb, W, H, wx0 + dir * 2.2f * cs, wy0 - 0.15f * cs, wx2, wy2, waveC, mAlpha * (1.0f - w * 0.28f), fmaxf(1.0f, 1.25f * S));
            }
        }
        if (inShallowWater) {
            // Shallow pond water visibly covers submerged paws with gentle surface ring!
            drawShallowWaterOverlay(fb, c.x, c.y + 1.0f * cs, 7.2f * cs);
        }
        if (c.heartTimer > 0.0f) {
            fillHeartBlend(fb, W, H, headX, headY - 9.0f * cs, 0.55f * S, 0.55f * S, rgb565(255, 118, 168), fminf(1.0f, c.heartTimer));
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
// DRAWING: ULTRA-REALISTIC CARS (Doors, Front+Rear Child Occupants, Seatbelts, Exhaust, 3-Point Turn Handling, Night Lights, Brake Lamps & Rain Wipers!)
// =========================================================================
void NatureScene::drawSingleCar(uint16_t* fb, bool isNight, bool isVisitorCar) {
    const auto& ce = carEvent;
    bool rainy = isRainyWeather();

    auto drawCarBody = [&](float cx, float cy, int8_t dir, uint16_t bodyCol,
                           bool engineOn, bool braking, float doorOpen, uint8_t seatedMask,
                           float beltProg, float turnScaleX, float yaw, float steer, bool drawExhaust) {
        float cs = 1.92f * S;
        float sx = fmaxf(0.42f, fabsf(turnScaleX)); // Smooth perspective foreshortening during 3-point turn!
        float vibY = engineOn ? (sinf(ce.engineVibPhase) * 0.45f * S) : 0.0f;
        float y0 = cy + vibY;
        float yawTilt = yaw * 14.0f * cs; // Subtle front/rear vertical lean during steering arc!
        uint16_t shadeC = lerp565(bodyCol, rgb565(18, 22, 30), 0.28f);
        uint16_t glassC = lerp565(rgb565(168, 212, 236), rgb565(46, 62, 86), nightBlend * 0.65f);
        uint16_t cabInC = lerp565(rgb565(72, 82, 96), rgb565(28, 34, 44), nightBlend * 0.65f);
        uint16_t tireC  = rgb565(26, 28, 34);
        uint16_t hubC   = rgb565(192, 200, 212);

        // 0. Trailing soft exhaust smoke puffs from muffler!
        if (drawExhaust) {
            uint16_t smkC = lerp565(rgb565(232, 236, 242), rgb565(112, 120, 134), nightBlend * 0.62f);
            for (int i = 0; i < 10; ++i) {
                const auto& ex = ce.exhaust[i];
                if (!ex.active) continue;
                float t = ex.age / fmaxf(0.1f, ex.maxAge);
                float a = (1.0f - t) * (1.0f - t) * 0.52f;
                if (a > 0.02f) fillCircleBlend(fb, W, H, ex.x, ex.y, ex.r, smkC, a);
            }
        }

        // TRUE 3D PROJECTED ROTATING CAR VIEW DURING U-TURN (turnScaleX = signed cos(theta) in (-1, 1))
        // Converges PIXEL-FOR-PIXEL to the side-view car as sinT -> 0 (BOTH at theta=0 and theta=PI -> ZERO 3D<->2D pop!)
        if (fabsf(turnScaleX) < 0.998f) {
            float cosT = constrain(turnScaleX, -1.0f, 1.0f);
            float sinT = sqrtf(fmaxf(0.0f, 1.0f - cosT * cosT));
            float absCos = fabsf(cosT);
            // Match side-view car proportions EXACTLY pixel-for-pixel (asymmetric hood/trunk & cabin!)
            float halfL     = 24.0f * cs, halfW = 11.2f * cs;
            float cabRear   = -14.5f * cs, cabFront  = +16.0f * cs, cabW  = 9.6f * cs;
            float roofRear  =  -9.0f * cs, roofFront = +10.5f * cs, roofW = 8.2f * cs;
            auto px3 = [&](float lx, float lz) { return cx + lx * cosT + lz * sinT; };
            // Multiply lz depth term by sinT so as sinT -> 0, EVERY vertex converges to EXACT y0 + ly (0.0px jump!)
            auto py3 = [&](float lx, float lz, float ly) { return y0 + ly + (lx * sinT - lz * cosT * sinT) * 0.15f; };

            float topVis       = constrain(sinT * 2.8f, 0.0f, 1.0f);
            uint16_t hiCol     = lerp565(bodyCol, rgb565(255, 255, 255), 0.13f * topVis);
            uint16_t frontCol  = lerp565(bodyCol, shadeC, 0.16f * topVis);
            uint16_t grilleCol = lerp565(rgb565(34, 38, 46), rgb565(14, 16, 22), nightBlend * 0.6f);
            uint16_t plateCol  = lerp565(rgb565(242, 244, 240), rgb565(98, 104, 112), nightBlend * 0.72f);
            bool occupied      = (seatedMask != 0);
            bool headLightsOn  = engineOn && occupied && (isNight || nightBlend > 0.22f || rainy);
            bool tailLightsOn  = headLightsOn;
            bool brakeOn       = braking && engineOn && occupied;
            uint16_t headOffC  = lerp565(rgb565(178, 190, 204), rgb565(76, 86, 102), nightBlend * 0.85f);
            uint16_t headHiC   = lerp565(rgb565(214, 224, 234), rgb565(104, 116, 134), nightBlend * 0.85f);
            uint16_t tailOffC  = lerp565(rgb565(152, 46, 52),   rgb565(74, 28, 34),  nightBlend * 0.82f);
            uint16_t tailHiC   = lerp565(rgb565(198, 92, 96),   rgb565(108, 52, 58), nightBlend * 0.82f);
            uint16_t headCol   = headLightsOn ? rgb565(255, 248, 186) : headOffC;

            // 1. 3D Shadow seated cleanly at the bottom of the tires (cy + 2.4*cs)!
            float projHalfW = halfL * absCos + halfW * sinT;
            drawGroundCastShadow(fb, cx, cy + 2.4f * cs, projHalfW * 1.02f, 3.8f * cs, 21.0f * cs, 1.0f);

            // Helper to draw one 3D tire matching 2D wheel position (y0 - 2.2*cs, r = 4.8*cs) at sinT -> 0!
            auto drawTire3D = [&](float lx, float lz, bool isFront) {
                float wx = px3(lx, lz);
                float wy = py3(lx, lz, -2.2f * cs);
                float wRx = (2.8f + 2.0f * absCos) * cs;
                fillEllipseRot(fb, W, H, wx, wy, wRx, 4.8f * cs, isFront ? (steer * 0.16f) : 0.0f, tireC, 1.0f);
                if (absCos > 0.18f) {
                    fillEllipseRot(fb, W, H, wx, wy, wRx * 0.48f, 2.3f * cs, 0.0f, hubC, 0.95f * absCos);
                }
            };
            float lzNear   = (cosT >= 0.0f) ? -halfW : +halfW;
            float lzFar    = -lzNear;
            float cabNear  = (cosT >= 0.0f) ? -cabW  : +cabW;
            float roofNear = (cosT >= 0.0f) ? -roofW : +roofW;

            // 2. Far-side tires (visible behind chassis only when angled)
            if (sinT > 0.14f) {
                drawTire3D(-14.5f * cs, lzFar * 0.92f, false);
                drawTire3D(+14.5f * cs, lzFar * 0.92f, true);
            }

            // 3. Camera-facing side wall of lower chassis + cabin + side windows + visible side occupants!
            if (absCos > 0.05f) {
                float qx[4] = { px3(-halfL, lzNear), px3(+halfL, lzNear), px3(+halfL, lzNear), px3(-halfL, lzNear) };
                float qy[4] = { py3(-halfL, lzNear, -12.5f * cs), py3(+halfL, lzNear, -12.5f * cs),
                                py3(+halfL, lzNear, -2.5f * cs),  py3(-halfL, lzNear, -2.5f * cs) };
                fillPolygonBlend(fb, W, H, qx, qy, 4, bodyCol, 1.0f);
                float sx4[4] = { px3(-halfL, lzNear), px3(+halfL, lzNear), px3(+halfL, lzNear), px3(-halfL, lzNear) };
                float sy4[4] = { py3(-halfL, lzNear, -5.0f * cs), py3(+halfL, lzNear, -5.0f * cs),
                                 py3(+halfL, lzNear, -2.2f * cs), py3(-halfL, lzNear, -2.2f * cs) };
                fillPolygonBlend(fb, W, H, sx4, sy4, 4, shadeC, 1.0f);
                // Side cabin frame & glass matching 2D exact trapezoid [-14.5, -9.0, +10.5, +16.0]
                float cx4[4] = { px3(cabRear, cabNear), px3(roofRear, roofNear), px3(roofFront, roofNear), px3(cabFront, cabNear) };
                float cy4[4] = { py3(cabRear, cabNear, -12.2f * cs), py3(roofRear, roofNear, -21.5f * cs),
                                 py3(roofFront, roofNear, -21.5f * cs), py3(cabFront, cabNear, -12.2f * cs) };
                fillPolygonBlend(fb, W, H, cx4, cy4, 4, bodyCol, 1.0f);
                float gx4[4] = { px3(-11.8f * cs, cabNear), px3(-7.6f * cs, roofNear), px3(+8.6f * cs, roofNear), px3(+13.0f * cs, cabNear) };
                float gy4[4] = { py3(-11.8f * cs, cabNear, -12.8f * cs), py3(-7.6f * cs, roofNear, -19.8f * cs),
                                 py3(+8.6f * cs, roofNear, -19.8f * cs), py3(+13.0f * cs, cabNear, -12.8f * cs) };
                fillPolygonBlend(fb, W, H, gx4, gy4, 4, glassC, 0.90f);

                // Side-window occupants fade smoothly as side wall rotates away -> zero pop!
                if (seatedMask != 0 && absCos > 0.25f) {
                    float occA = constrain((absCos - 0.25f) * 1.6f, 0.0f, 1.0f);
                    uint16_t skinC = lerp565(rgb565(248, 210, 180), rgb565(132, 110, 98), nightBlend * 0.55f);
                    if (seatedMask & 0x01) {
                        float fx = px3(+4.4f * cs, cabNear * 0.85f), fy = py3(+4.4f * cs, cabNear * 0.85f, -17.6f * cs);
                        fillCircleBlend(fb, W, H, fx, fy, 2.1f * cs, skinC, 0.96f * occA);
                        fillUpperSemiCircle(fb, W, H, fx, fy - 0.6f * cs, 2.15f * cs, rgb565(48, 36, 30), 0.96f * occA);
                    }
                    if (seatedMask & 0x02) {
                        float lx2 = isVisitorCar ? (-5.2f * cs) : (+2.2f * cs);
                        float px2 = px3(lx2, cabNear * 0.85f), py2 = py3(lx2, cabNear * 0.85f, -17.4f * cs);
                        fillCircleBlend(fb, W, H, px2, py2, 1.95f * cs, skinC, 0.94f * occA);
                        fillUpperSemiCircle(fb, W, H, px2, py2 - 0.6f * cs, 2.0f * cs, rgb565(92, 54, 36), 0.94f * occA);
                    }
                    if (seatedMask & 0x04) {
                        float rx2 = px3(-5.2f * cs, cabNear * 0.85f), ry2 = py3(-5.2f * cs, cabNear * 0.85f, -16.6f * cs);
                        fillCircleBlend(fb, W, H, rx2, ry2, 1.8f * cs, skinC, 0.96f * occA);
                        fillUpperSemiCircle(fb, W, H, rx2, ry2 - 0.5f * cs, 1.85f * cs, rgb565(48, 36, 30), 0.96f * occA);
                    }
                }
                // Center B-pillar matching 2D exact position!
                drawLineBlend(fb, W, H, px3(0.0f, roofNear), py3(0.0f, roofNear, -19.8f * cs),
                              px3(0.0f, cabNear), py3(0.0f, cabNear, -12.5f * cs), shadeC, 0.95f, fmaxf(1.2f, 1.6f * cs));

                // Rear taillight seated flush inside bumper corner (identical circle shape whether ON or OFF!)
                float rlX = px3(-22.1f * cs, lzNear * 0.86f);
                float rlY = py3(-22.1f * cs, lzNear * 0.86f, -8.5f * cs);
                uint16_t rc = brakeOn ? rgb565(255, 36, 36) : (tailLightsOn ? rgb565(238, 44, 44) : tailOffC);
                fillCircleBlend(fb, W, H, rlX, rlY, 1.9f * cs, rc, 0.98f * absCos);
                if (tailLightsOn || brakeOn) {
                    fillGlowAdd(fb, W, H, rlX, rlY, (brakeOn ? 4.2f : 3.2f) * cs, 255, 42, 42, (brakeOn ? 0.55f : 0.36f) * absCos);
                } else {
                    fillCircleBlend(fb, W, H, rlX - cosT * 0.35f * cs, rlY - 0.55f * cs, 0.72f * cs, tailHiC, 0.45f * absCos);
                }
            }

            // 4. 3D Hood Top Surface & Roof Top Surface (fade seamlessly to 0px as sinT -> 0!)
            if (sinT > 0.06f) {
                float hx[4] = { px3(cabFront, -cabW), px3(cabFront, +cabW), px3(+halfL, +halfW), px3(+halfL, -halfW) };
                float hy[4] = { py3(cabFront, -cabW, -12.5f * cs), py3(cabFront, +cabW, -12.5f * cs),
                                py3(+halfL, +halfW, -12.0f * cs), py3(+halfL, -halfW, -12.0f * cs) };
                fillPolygonBlend(fb, W, H, hx, hy, 4, hiCol, topVis);

                float rfx[4] = { px3(roofRear, -roofW), px3(roofRear, +roofW), px3(roofFront, +roofW), px3(roofFront, -roofW) };
                float rfy[4] = { py3(roofRear, -roofW, -21.5f * cs), py3(roofRear, +roofW, -21.5f * cs),
                                 py3(roofFront, +roofW, -21.5f * cs), py3(roofFront, -roofW, -21.5f * cs) };
                fillPolygonBlend(fb, W, H, rfx, rfy, 4, hiCol, topVis);
            }

            // 5. 3D FRONT FACE OF CAR (smoothly rotates into view proportionally to sinT!)
            if (sinT > 0.05f) {
                // Front windshield frame & slanted glass
                float wfx[4] = { px3(cabFront, -cabW), px3(cabFront, +cabW), px3(roofFront, +roofW), px3(roofFront, -roofW) };
                float wfy[4] = { py3(cabFront, -cabW, -12.3f * cs), py3(cabFront, +cabW, -12.3f * cs),
                                 py3(roofFront, +roofW, -21.5f * cs), py3(roofFront, -roofW, -21.5f * cs) };
                fillPolygonBlend(fb, W, H, wfx, wfy, 4, bodyCol, topVis);
                float wgx[4] = { px3(cabFront * 0.99f, -cabW * 0.84f), px3(cabFront * 0.99f, +cabW * 0.84f),
                                 px3(roofFront * 1.01f, +roofW * 0.84f), px3(roofFront * 1.01f, -roofW * 0.84f) };
                float wgy[4] = { py3(cabFront * 0.99f, -cabW * 0.84f, -13.0f * cs), py3(cabFront * 0.99f, +cabW * 0.84f, -13.0f * cs),
                                 py3(roofFront * 1.01f, +roofW * 0.84f, -19.9f * cs), py3(roofFront * 1.01f, -roofW * 0.84f, -19.9f * cs) };
                fillPolygonBlend(fb, W, H, wgx, wgy, 4, glassC, 0.92f * topVis);

                // Windshield occupants fade smoothly in as front glass turns toward camera!
                if (seatedMask != 0 && sinT > 0.25f) {
                    float fOccA = constrain((sinT - 0.25f) * 1.6f, 0.0f, 1.0f);
                    uint16_t skinC = lerp565(rgb565(248, 210, 180), rgb565(132, 110, 98), nightBlend * 0.55f);
                    float ox = px3(roofFront * 1.12f, -3.4f * cs), oy = py3(roofFront * 1.12f, -3.4f * cs, -16.8f * cs);
                    fillCircleBlend(fb, W, H, ox, oy, 1.9f * cs, skinC, 0.94f * fOccA);
                    fillUpperSemiCircle(fb, W, H, ox, oy - 0.5f * cs, 2.0f * cs, rgb565(48, 36, 30), 0.94f * fOccA);
                    if (seatedMask & 0x02) {
                        float ox2 = px3(roofFront * 1.12f, +3.4f * cs), oy2 = py3(roofFront * 1.12f, +3.4f * cs, -16.8f * cs);
                        fillCircleBlend(fb, W, H, ox2, oy2, 1.8f * cs, skinC, 0.92f * fOccA);
                        fillUpperSemiCircle(fb, W, H, ox2, oy2 - 0.5f * cs, 1.9f * cs, rgb565(92, 54, 36), 0.92f * fOccA);
                    }
                }
                // Side mirrors fade smoothly in as car turns toward front
                if (sinT > 0.16f) {
                    float mA = constrain((sinT - 0.16f) * 2.2f, 0.0f, 0.96f);
                    for (int m = -1; m <= 1; m += 2) {
                        float mx0 = px3(cabFront * 0.92f, m * cabW), my0 = py3(cabFront * 0.92f, m * cabW, -13.6f * cs);
                        float mx1 = px3(cabFront * 0.92f, m * (cabW + 2.2f * cs)), my1 = py3(cabFront * 0.92f, m * (cabW + 2.2f * cs), -14.1f * cs);
                        drawLineBlend(fb, W, H, mx0, my0, mx1, my1, shadeC, mA, fmaxf(1.4f, 1.9f * cs));
                    }
                }

                // Front fascia & bumper quad
                float fbx[4] = { px3(+halfL, -halfW), px3(+halfL, +halfW), px3(+halfL, +halfW), px3(+halfL, -halfW) };
                float fby[4] = { py3(+halfL, -halfW, -12.0f * cs), py3(+halfL, +halfW, -12.0f * cs),
                                 py3(+halfL, +halfW, -2.5f * cs),  py3(+halfL, -halfW, -2.5f * cs) };
                fillPolygonBlend(fb, W, H, fbx, fby, 4, frontCol, topVis);
                float flx[4] = { px3(+halfL, -halfW), px3(+halfL, +halfW), px3(+halfL, +halfW), px3(+halfL, -halfW) };
                float fly[4] = { py3(+halfL, -halfW, -5.0f * cs), py3(+halfL, +halfW, -5.0f * cs),
                                 py3(+halfL, +halfW, -2.2f * cs), py3(+halfL, -halfW, -2.2f * cs) };
                fillPolygonBlend(fb, W, H, flx, fly, 4, shadeC, topVis);

                // Dark radiator grille + crisp white license plate (fade smoothly in with sinT!)
                if (sinT > 0.14f) {
                    float dA = constrain((sinT - 0.14f) * 2.2f, 0.0f, 0.96f);
                    float grx[4] = { px3(+halfL, -5.2f * cs), px3(+halfL, +5.2f * cs), px3(+halfL, +5.2f * cs), px3(+halfL, -5.2f * cs) };
                    float gry[4] = { py3(+halfL, -5.2f * cs, -9.8f * cs), py3(+halfL, +5.2f * cs, -9.8f * cs),
                                     py3(+halfL, +5.2f * cs, -6.2f * cs), py3(+halfL, -5.2f * cs, -6.2f * cs) };
                    fillPolygonBlend(fb, W, H, grx, gry, 4, grilleCol, dA);
                    float plx[4] = { px3(+halfL, -2.8f * cs), px3(+halfL, +2.8f * cs), px3(+halfL, +2.8f * cs), px3(+halfL, -2.8f * cs) };
                    float ply[4] = { py3(+halfL, -2.8f * cs, -5.4f * cs), py3(+halfL, +2.8f * cs, -5.4f * cs),
                                     py3(+halfL, +2.8f * cs, -3.3f * cs), py3(+halfL, -2.8f * cs, -3.3f * cs) };
                    fillPolygonBlend(fb, W, H, plx, ply, 4, plateCol, dA);
                }

                // BOTH Left & Right Headlight lenses (seated flush inside front bumper, matching 2D position at sinT -> 0!)
                for (int h = -1; h <= 1; h += 2) {
                    bool isNearHl = ((h < 0 && cosT >= 0.0f) || (h > 0 && cosT < 0.0f));
                    if (!isNearHl && sinT < 0.14f) continue;
                    float hlX = px3(+halfL - 2.1f * cs, h * 8.2f * cs);
                    float hlY = py3(+halfL - 2.1f * cs, h * 8.2f * cs, -8.5f * cs);
                    float hlA = isNearHl ? 0.98f : constrain((sinT - 0.14f) * 2.4f, 0.0f, 0.98f);
                    float hlRx = (2.15f + 0.35f * sinT) * cs;
                    fillEllipseRot(fb, W, H, hlX, hlY, hlRx, 2.15f * cs, 0.0f, headCol, hlA);
                    if (headLightsOn) {
                        float str = (isNight ? 1.0f : (0.45f + 0.55f * nightBlend)) * hlA;
                        fillGlowAdd(fb, W, H, hlX, hlY, 4.6f * cs, 255, 250, 214, 0.52f * str);
                        for (int b = 1; b <= 3; ++b) {
                            float d = (float)b * 12.0f * cs;
                            float bx = hlX + cosT * d;
                            float by = hlY + sinT * d * 0.40f + (float)b * 2.0f * cs;
                            fillGlowAdd(fb, W, H, bx, by, (6.0f + b * 4.2f) * cs, 255, 244, 192, (0.26f - b * 0.055f) * str);
                        }
                    } else {
                        fillEllipseRot(fb, W, H, hlX, hlY - 0.6f * cs, hlRx * 0.55f, 0.75f * cs, 0.0f, headHiC, 0.55f * hlA);
                    }
                }
            }

            // 6. Camera-facing near-side tires (front & rear, exact 2D match at sinT -> 0!)
            drawTire3D(-14.5f * cs, lzNear * 0.94f, false);
            drawTire3D(+14.5f * cs, lzNear * 0.94f, true);
            return;
        }

        // 1. Real Sun/Moon directional cast shadow seated cleanly at the bottom of the rubber tires (cy + 2.4*cs)!
        drawGroundCastShadow(fb, cx, cy + 2.4f * cs, 24.5f * cs * sx, 3.8f * cs, 21.0f * cs, 1.0f);

        // 2. Lower chassis body (shifted gently with steering yaw!)
        int bw = max(12, (int)(48.0f * cs * sx));
        fillRectBlend(fb, W, H, (int)(cx - bw * 0.5f), (int)(y0 - 12.5f * cs), bw, max(6, (int)(10.0f * cs)), bodyCol, 255);
        fillRectBlend(fb, W, H, (int)(cx - bw * 0.5f), (int)(y0 - 5.0f * cs), bw, max(2, (int)(2.8f * cs)), shadeC, 255);

        // 3. Rounded upper cabin roof & crystal-clear cabin windows (mirrored cleanly by dir -> 0px seam with 3D U-turn!)
        float rx[4] = { cx - dir * 14.5f * cs * sx, cx - dir * 9.0f * cs * sx, cx + dir * 10.5f * cs * sx, cx + dir * 16.0f * cs * sx };
        float ry[4] = { y0 - 12.2f * cs - yawTilt * 0.25f, y0 - 21.5f * cs, y0 - 21.5f * cs, y0 - 12.2f * cs + yawTilt * 0.25f };
        fillPolygonBlend(fb, W, H, rx, ry, 4, bodyCol, 1.0f);
        float gx[4] = { cx - dir * 11.8f * cs * sx, cx - dir * 7.6f * cs * sx, cx + dir * 8.6f * cs * sx, cx + dir * 13.0f * cs * sx };
        float gy[4] = { y0 - 12.8f * cs, y0 - 19.8f * cs, y0 - 19.8f * cs, y0 - 12.8f * cs };
        fillPolygonBlend(fb, W, H, gx, gy, 4, glassC, 0.90f);

        // 4. VISIBLE OCCUPANTS INSIDE CABIN WINDOWS (Driver in Front Seat + Child/Guest visibly seated in REAR Seat + Diagonal Seatbelts!)
        if (seatedMask != 0) {
            uint16_t skinC = lerp565(rgb565(248, 210, 180), rgb565(132, 110, 98), nightBlend * 0.55f);
            VisitorStyleDef vs0 = getVisitorStyle(ce.carColorIdx, 0);
            VisitorStyleDef vs1 = getVisitorStyle(ce.carColorIdx, 1);
            uint16_t hairD = isVisitorCar ? rgb565(vs0.hairR, vs0.hairG, vs0.hairB) : rgb565(48, 36, 30);
            uint16_t hairM = isVisitorCar ? rgb565(vs1.hairR, vs1.hairG, vs1.hairB) : rgb565(92, 54, 36);
            uint16_t topD  = isVisitorCar ? rgb565(vs0.coatR, vs0.coatG, vs0.coatB) : rgb565(64, 114, 154);
            uint16_t topM  = isVisitorCar ? rgb565(vs1.coatR, vs1.coatG, vs1.coatB) : rgb565(212, 118, 138);
            uint16_t beltC = rgb565(34, 38, 46);
            // Front seat (driver side = toward car nose dir!)
            float frontX = cx + dir * 4.4f * cs * sx;
            float rearX  = cx - dir * 5.2f * cs * sx;
            if (seatedMask & 0x02) {
                // On visitor car, 2nd guest sits in near-side rear seat (matching open rear door!); on family car, Mom sits in front passenger seat
                float px = isVisitorCar ? rearX : (frontX - dir * 2.2f * cs * sx);
                fillCircleBlend(fb, W, H, px, y0 - 17.4f * cs, 2.0f * cs, skinC, 0.94f);
                fillUpperSemiCircle(fb, W, H, px, y0 - 18.0f * cs, 2.1f * cs, hairM, 0.95f);
                fillRectBlend(fb, W, H, (int)(px - 1.8f * cs), (int)(y0 - 15.6f * cs), max(3, (int)(3.6f * cs)), max(2, (int)(2.8f * cs)), topM, 225);
                if (isVisitorCar && beltProg > 0.08f) {
                    float bx0 = px - dir * 1.5f * cs * sx, by0 = y0 - 15.8f * cs;
                    float bx1 = bx0 + dir * 3.0f * cs * sx * beltProg, by1 = by0 + 2.6f * cs * beltProg;
                    drawLineBlend(fb, W, H, bx0, by0, bx1, by1, beltC, 0.95f, fmaxf(1.0f, 1.15f * cs));
                }
            }
            if (seatedMask & 0x01) {
                // Driver in front seat + steering wheel!
                fillCircleBlend(fb, W, H, frontX, y0 - 17.6f * cs, 2.15f * cs, skinC, 0.96f);
                fillUpperSemiCircle(fb, W, H, frontX, y0 - 18.2f * cs, 2.2f * cs, hairD, 0.96f);
                fillRectBlend(fb, W, H, (int)(frontX - 2.0f * cs), (int)(y0 - 15.6f * cs), max(3, (int)(4.0f * cs)), max(2, (int)(3.0f * cs)), topD, 235);
                // Diagonal front seatbelt fastening across chest!
                if (beltProg > 0.08f) {
                    float bx0 = frontX - dir * 1.8f * cs * sx, by0 = y0 - 16.0f * cs;
                    float bx1 = bx0 + dir * 3.4f * cs * sx * beltProg, by1 = by0 + 3.0f * cs * beltProg;
                    drawLineBlend(fb, W, H, bx0, by0, bx1, by1, beltC, 0.95f, fmaxf(1.0f, 1.25f * cs));
                }
                // Steering wheel right in front of driver!
                drawLineBlend(fb, W, H, frontX + dir * 3.0f * cs * sx, y0 - 15.2f * cs,
                              frontX + dir * 4.4f * cs * sx, y0 - 13.4f * cs, rgb565(36, 40, 48), 0.95f, fmaxf(1.1f, 1.3f * cs));
            }
            if (seatedMask & 0x04) {
                // CHILD VISIBLY SEATED IN THE REAR SEAT (slightly smaller head + cute yellow/green top + rear seatbelt!)
                fillCircleBlend(fb, W, H, rearX, y0 - 16.6f * cs, 1.85f * cs, skinC, 0.96f);
                fillUpperSemiCircle(fb, W, H, rearX, y0 - 17.1f * cs, 1.9f * cs, hairD, 0.96f);
                fillRectBlend(fb, W, H, (int)(rearX - 1.6f * cs), (int)(y0 - 14.9f * cs), max(3, (int)(3.2f * cs)), max(2, (int)(2.2f * cs)), rgb565(242, 186, 62), 235);
                if (beltProg > 0.08f) {
                    float bx0 = rearX - dir * 1.4f * cs * sx, by0 = y0 - 15.2f * cs;
                    float bx1 = bx0 + dir * 2.8f * cs * sx * beltProg, by1 = by0 + 2.4f * cs * beltProg;
                    drawLineBlend(fb, W, H, bx0, by0, bx1, by1, beltC, 0.95f, fmaxf(1.0f, 1.15f * cs));
                }
            }
        }

        // Center B-pillar window divider
        drawLineBlend(fb, W, H, cx, y0 - 19.8f * cs, cx, y0 - 12.5f * cs, shadeC, 0.95f, fmaxf(1.2f, 1.6f * cs));

        // 5. ANIMATED SWINGING CAR DOORS (open visibly when family/visitors board or alight!)
        if (doorOpen > 0.04f) {
            // Dark open cabin interior doorway + angled swinging door panel!
            float fDoorX = cx + dir * 5.2f * cs * sx;
            float rDoorX = cx - dir * 5.6f * cs * sx;
            int dw = max(4, (int)(8.5f * cs * sx));
            int dh = max(5, (int)(8.0f * cs));
            fillRectBlend(fb, W, H, (int)(fDoorX - dw * 0.5f), (int)(y0 - 12.2f * cs), dw, dh, cabInC, (uint8_t)(doorOpen * 235));
            // Hinged front door swinging outward
            float hingeX = fDoorX + dir * 4.2f * cs * sx;
            float swingX = hingeX - dir * (8.5f * (1.0f - doorOpen * 0.62f)) * cs * sx;
            float swingY = y0 - 8.2f * cs + doorOpen * 2.2f * cs;
            drawLineBlend(fb, W, H, hingeX, y0 - 12.0f * cs, swingX, swingY - 3.6f * cs, bodyCol, 0.98f, fmaxf(1.6f, 2.2f * cs));
            drawLineBlend(fb, W, H, hingeX, y0 - 5.2f * cs,  swingX, swingY + 3.2f * cs, shadeC,  0.98f, fmaxf(1.6f, 2.2f * cs));
            // Rear door also opens for Child on family car OR 2nd guest on visitor car!
            if (!isVisitorCar || ce.visitorCount >= 2) {
                fillRectBlend(fb, W, H, (int)(rDoorX - dw * 0.5f), (int)(y0 - 12.2f * cs), dw, dh, cabInC, (uint8_t)(doorOpen * 235));
                float rHingeX = rDoorX + dir * 4.0f * cs * sx;
                float rSwingX = rHingeX - dir * (8.0f * (1.0f - doorOpen * 0.62f)) * cs * sx;
                drawLineBlend(fb, W, H, rHingeX, y0 - 12.0f * cs, rSwingX, swingY - 3.6f * cs, bodyCol, 0.98f, fmaxf(1.6f, 2.2f * cs));
                drawLineBlend(fb, W, H, rHingeX, y0 - 5.2f * cs,  rSwingX, swingY + 3.2f * cs, shadeC,  0.98f, fmaxf(1.6f, 2.2f * cs));
            }
        }

        // 6. ANIMATED WINDSHIELD WIPERS IN RAIN!
        if (rainy && engineOn) {
            float wxBase = cx + dir * 10.6f * cs * sx;
            float wyBase = y0 - 13.0f * cs;
            float wAng = sinf(ce.wiperPhase) * 0.65f;
            float wTipX = wxBase - dir * (3.6f + sinf(wAng) * 1.4f) * cs * sx;
            float wTipY = wyBase - (4.8f + cosf(wAng) * 1.5f) * cs;
            drawLineBlend(fb, W, H, wxBase, wyBase, wTipX, wTipY, rgb565(26, 30, 36), 0.96f, fmaxf(1.2f, 1.5f * cs));
        }

        // 7. HEADLIGHTS & TAILLIGHTS — STRICTLY OFF whenever nobody is inside with engine running!
        bool occupied     = (seatedMask != 0);
        bool headLightsOn = engineOn && occupied && (isNight || nightBlend > 0.22f || rainy);
        bool tailLightsOn = headLightsOn;
        bool brakeOn      = braking && engineOn && occupied;
        float frontX = cx + dir * 21.9f * cs * sx;
        float rearX  = cx - dir * 22.1f * cs * sx;
        // Identical lens shape & flush bumper-seated position whether ON or OFF (convex glass lens, ZERO sunken dent!)
        uint16_t headOffCol = lerp565(rgb565(178, 190, 204), rgb565(76, 86, 102), nightBlend * 0.85f);
        uint16_t headHiCol  = lerp565(rgb565(214, 224, 234), rgb565(104, 116, 134), nightBlend * 0.85f);
        uint16_t tailOffCol = lerp565(rgb565(152, 46, 52),   rgb565(74, 28, 34),  nightBlend * 0.82f);
        uint16_t tailHiCol  = lerp565(rgb565(198, 92, 96),   rgb565(108, 52, 58), nightBlend * 0.82f);
        fillCircleBlend(fb, W, H, frontX, y0 - 8.5f * cs, 2.15f * cs,
                        headLightsOn ? rgb565(255, 248, 186) : headOffCol, 0.98f);
        if (!headLightsOn) {
            fillEllipseRot(fb, W, H, frontX - dir * 0.25f * cs, y0 - 9.15f * cs, 1.15f * cs, 0.72f * cs, 0.0f, headHiCol, 0.55f);
        }
        uint16_t rearCol = brakeOn ? rgb565(255, 36, 36) : (tailLightsOn ? rgb565(238, 44, 44) : tailOffCol);
        fillCircleBlend(fb, W, H, rearX, y0 - 8.5f * cs, 1.9f * cs, rearCol, 0.98f);
        if (!tailLightsOn && !brakeOn) {
            fillCircleBlend(fb, W, H, rearX - dir * 0.25f * cs, y0 - 9.05f * cs, 0.72f * cs, tailHiCol, 0.45f);
        }
        if (headLightsOn) {
            // Single seamless per-pixel volumetric additive low-beam cone radiating directly from the headlight lens!
            // (ZERO disconnected round circles, ZERO detached ground ovals, ZERO hard polygon cut-off!)
            float str = isNight ? 1.0f : (0.45f + 0.55f * nightBlend);
            float lampY = y0 - 8.5f * cs;
            // Tight bulb-housing core glare hugging the lens itself
            fillGlowAdd(fb, W, H, frontX + dir * 0.4f * cs, lampY, 3.8f * cs, 255, 252, 226, 0.52f * str);

            float beamLen = 72.0f * cs;
            int bx0 = max(0, (int)floorf((dir > 0) ? frontX : (frontX - beamLen)));
            int bx1 = min(W - 1, (int)ceilf((dir > 0) ? (frontX + beamLen) : frontX));
            int by0 = max(0, (int)floorf(lampY - 8.5f * cs));
            int by1 = min(H - 1, (int)ceilf(cy + 3.2f * cs));
            int spanW = bx1 - bx0 + 1;
            if (spanW > 0 && by0 <= by1) {
                // Precompute per-column beam geometry once (max ~260 cols) -> ultra-fast cache-friendly row loop!
                const int MAX_COLS = 320;
                int clampedW = min(spanW, MAX_COLS);
                float colMidY[MAX_COLS];
                float colInvHalf[MAX_COLS];
                float colDistF[MAX_COLS];
                float colU[MAX_COLS];
                float invLen = 1.0f / fmaxf(1.0f, beamLen);
                for (int i = 0; i < clampedW; ++i) {
                    float px = (float)(bx0 + i) + 0.5f;
                    float u = constrain((px - frontX) * (float)dir * invLen, 0.0f, 1.0f);
                    // Real low-beam: gentle upper cutoff + angled downward expansion onto the road surface!
                    float topY = lampY - (1.8f + u * 5.2f) * cs;
                    float botY = lampY + (1.8f + u * 16.8f) * cs;
                    float halfH = fmaxf(1.0f, 0.5f * (botY - topY));
                    colMidY[i] = 0.5f * (topY + botY);
                    colInvHalf[i] = 1.0f / halfH;
                    float om = 1.0f - u;
                    colDistF[i] = om * om * (1.0f + 0.35f * u) * str;
                    colU[i] = u;
                }
                float roadCenterY = cy + 0.6f * cs;
                float roadCutY = cy + 2.6f * cs;
                for (int y = by0; y <= by1; ++y) {
                    float py = (float)y + 0.5f;
                    // Smooth ground-plane termination so the beam rests cleanly on the road surface!
                    float groundFade = (py <= roadCenterY) ? 1.0f : constrain(1.0f - (py - roadCenterY) / fmaxf(1.0f, roadCutY - roadCenterY), 0.0f, 1.0f);
                    if (groundFade <= 0.01f) continue;
                    // Subtle grazing road reflection ONLY right where the continuous beam cone meets the ground!
                    float rd = fabsf(py - (cy + 0.2f * cs)) / (2.4f * cs);
                    float roadSheen = (rd < 1.0f) ? ((1.0f - rd * rd) * 0.20f) : 0.0f;
                    uint16_t* row = fb + y * W + bx0;
                    for (int i = 0; i < clampedW; ++i) {
                        float v = (py - colMidY[i]) * colInvHalf[i];
                        if (v <= -1.0f || v >= 1.0f) continue;
                        float e = 1.0f - v * v;
                        float air = e * e * 0.42f;
                        // Blend in road grazing sheen seamlessly where the beam meets the ground ahead of the bumper
                        float gBoost = (roadSheen > 0.0f && colU[i] > 0.08f) ? (roadSheen * e * fminf(1.0f, (colU[i] - 0.08f) * 3.5f)) : 0.0f;
                        float inten = (air + gBoost) * colDistF[i] * groundFade;
                        if (inten <= 0.012f) continue;
                        uint8_t ar = (uint8_t)min(255, (int)(255.0f * inten));
                        uint8_t ag = (uint8_t)min(255, (int)(244.0f * inten));
                        uint8_t ab = (uint8_t)min(255, (int)(196.0f * inten));
                        row[i] = add565(row[i], ar, ag, ab);
                    }
                }
            }
        }
        if (tailLightsOn || brakeOn) {
            float rStr = brakeOn ? 1.0f : (isNight ? 0.65f : 0.42f);
            float lampY = y0 - 8.5f * cs;
            // Crisp bulb core + short continuous rear red glow cone radiating directly backward from the taillight housing!
            fillGlowAdd(fb, W, H, rearX - dir * 0.5f * cs, lampY, (brakeOn ? 4.4f : 3.4f) * cs, 255, 42, 42, 0.58f * rStr);
            float rLen = (brakeOn ? 20.0f : 13.0f) * cs;
            int rx0 = max(0, (int)floorf((dir > 0) ? (rearX - rLen) : rearX));
            int rx1 = min(W - 1, (int)ceilf((dir > 0) ? rearX : (rearX + rLen)));
            int ry0 = max(0, (int)floorf(lampY - 5.5f * cs));
            int ry1 = min(H - 1, (int)ceilf(cy + 2.2f * cs));
            float invRLen = 1.0f / fmaxf(1.0f, rLen);
            for (int y = ry0; y <= ry1; ++y) {
                float py = (float)y + 0.5f;
                float gFade = (py <= cy) ? 1.0f : constrain(1.0f - (py - cy) / (2.4f * cs), 0.0f, 1.0f);
                if (gFade <= 0.01f) continue;
                uint16_t* row = fb + y * W;
                for (int x = rx0; x <= rx1; ++x) {
                    float u = constrain((rearX - ((float)x + 0.5f)) * (float)dir * invRLen, 0.0f, 1.0f);
                    float topY = lampY - (1.8f + u * 3.8f) * cs;
                    float botY = lampY + (1.8f + u * 10.5f) * cs;
                    float halfH = fmaxf(1.0f, 0.5f * (botY - topY));
                    float v = (py - 0.5f * (topY + botY)) / halfH;
                    if (v <= -1.0f || v >= 1.0f) continue;
                    float e = 1.0f - v * v;
                    float om = 1.0f - u;
                    float inten = e * e * om * om * 0.34f * rStr * gFade;
                    if (inten <= 0.015f) continue;
                    row[x] = add565(row[x], (uint8_t)min(255, (int)(255.0f * inten)),
                                    (uint8_t)min(255, (int)(40.0f * inten)),
                                    (uint8_t)min(255, (int)(36.0f * inten)));
                }
            }
        }

        // 8. Two wheels with visible front-wheel steering cut (Ackermann angle during turns!)
        for (int w = -1; w <= 1; w += 2) {
            bool isFrontWheel = (w == dir);
            float wx = cx + w * 14.5f * cs * sx;
            float wy = y0 - 2.2f * cs + (isFrontWheel ? (steer * 1.1f * cs) : 0.0f);
            float wRx = 4.8f * cs * (isFrontWheel ? (1.0f - fabsf(steer) * 0.26f) : 1.0f);
            fillEllipseRot(fb, W, H, wx, wy, wRx, 4.8f * cs, isFrontWheel ? (steer * 0.22f) : 0.0f, tireC, 1.0f);
            fillEllipseRot(fb, W, H, wx, wy, wRx * 0.48f, 2.3f * cs, isFrontWheel ? (steer * 0.22f) : 0.0f, hubC, 0.95f);
        }
    };

    if (!isVisitorCar) {
        uint16_t famCarCol = lerp565(rgb565(92, 166, 178), rgb565(34, 66, 76), nightBlend * 0.68f);
        if (ce.mode == 4 || ce.mode == 6) {
            drawCarBody(ce.carX, ce.carY, ce.carDir, famCarCol,
                        ce.engineRunning, ce.braking, ce.doorOpenAmt, ce.seatedMask,
                        ce.seatbeltProg, ce.turnScaleX, ce.carYaw, ce.steerAngle, true);
        } else if (ce.familyCarParked && ce.mode != 5) {
            // Fixed permanent home parking spot (NEVER shifts or teleports when visitors arrive or depart!)
            drawCarBody(W * 0.568f, house.y + 20.0f * S, 1, famCarCol,
                        false, false, 0.0f, 0, 0.0f, 1.0f, 0.0f, 0.0f, false);
        }
    } else if (ce.mode >= 1 && ce.mode <= 3) {
        static const uint16_t V_COLS[4] = {
            rgb565(214, 78, 72), rgb565(234, 186, 68), rgb565(112, 152, 224), rgb565(236, 234, 228)
        };
        uint16_t vc = lerp565(V_COLS[ce.carColorIdx & 3], rgb565(56, 58, 72), nightBlend * 0.65f);
        drawCarBody(ce.carX, ce.carY, ce.carDir, vc,
                    ce.engineRunning, ce.braking, ce.doorOpenAmt, ce.seatedMask,
                    ce.seatbeltProg, ce.turnScaleX, ce.carYaw, ce.steerAngle, true);
    }
}

static float calcCarOccupantGroundY(const CarEventState& ce, int W, float houseX, float houseY, float S, float vx) {
    // Stay strictly on the camera-facing NEAR side (in front of open door AND cleanly in front of the parked family car!)
    // until clearing BOTH cars' front bumpers, then curve smoothly up to the house front doorstep!
    bool famParked = (ce.familyCarParked && ce.mode >= 1 && ce.mode <= 3);
    float famCarX = (float)W * 0.568f;
    float famCarY = houseY + 20.0f * S;
    float nearY = famParked ? fmaxf(ce.carY + 3.6f * S, famCarY + 9.2f * S) : (ce.carY + 3.8f * S);
    float endY  = houseY + 1.0f * S;
    float noseClearX = ce.carX + 50.0f * S;
    if (famParked) {
        noseClearX = fmaxf(noseClearX, famCarX + 54.0f * S);
    }
    if (noseClearX > houseX - 18.0f * S) noseClearX = houseX - 18.0f * S;
    if (vx <= noseClearX) return nearY;
    float u = constrain((vx - noseClearX) / fmaxf(12.0f * S, houseX - noseClearX), 0.0f, 1.0f);
    float ease = u * u * (3.0f - 2.0f * u);
    return nearY + (endY - nearY) * ease;
}

static float calcHeliPersonGroundY(const HeliLandingState& hl, const CarEventState& ce, int W, float houseX, float houseY, float S, float px) {
    // Route cleanly around the front of the parked family car as well (zero clipping through car body!)
    bool famParked = (ce.familyCarParked && ce.mode != 5 && ce.mode != 4 && ce.mode != 6);
    float famCarX = (float)W * 0.568f;
    float famCarY = houseY + 20.0f * S;
    float nearY = famParked ? fmaxf(hl.padY + 4.8f * S, famCarY + 9.2f * S) : (hl.padY + 4.8f * S);
    float endY  = houseY + 1.0f * S;
    float clearX = hl.padX + 74.0f * S;
    if (famParked) clearX = fmaxf(clearX, famCarX + 54.0f * S);
    if (clearX > houseX - 18.0f * S) clearX = houseX - 18.0f * S;
    if (px <= clearX) return nearY;
    float u = constrain((px - clearX) / fmaxf(14.0f * S, houseX - clearX), 0.0f, 1.0f);
    float ease = u * u * (3.0f - 2.0f * u);
    return nearY + (endY - nearY) * ease;
}

void NatureScene::drawSingleCarVisitor(uint16_t* fb, int v) {
    const auto& ce = carEvent;
    if (v < 0 || v >= 3 || !ce.visitorVisible[v]) return;
    float vx = ce.visitorX[v];
    float vy = calcCarOccupantGroundY(ce, W, house.x, house.y, S, vx);

    // Smooth physical doorway entry/exit: as person steps past house.x into the open doorway (vx: house.x .. house.x+11*S),
    // keep them tucked cleanly INSIDE the open doorway frame and gently shade them into the dim hallway (ZERO ghostly lawn vanish!)
    float inDoorProg = constrain((vx - house.x) / (11.0f * S), 0.0f, 1.0f);
    if (inDoorProg >= 0.99f) return;
    float drawX = (vx > house.x) ? (house.x + (vx - house.x) * 0.18f) : vx;
    float drawY = vy - inDoorProg * 1.8f * S;
    float doorAlpha = 1.0f - inDoorProg * inDoorProg; // Smoothly disappears into interior shadow inside doorway!

    bool isKid = ce.visitorIsChild[v];
    float vs = (isKid ? 1.22f : 1.62f) * S * (1.0f - inDoorProg * 0.10f);
    float dir = ce.visitorFacingLeft[v] ? -1.0f : 1.0f;
    bool knocking = (ce.mode == 1 && ce.subPhase == 3 && v == 0 && ce.subTimer < 0.62f);
    bool walking = !knocking && ((ce.mode == 1 && (ce.subPhase == 2 || (ce.subPhase == 3 && house.doorOpen >= 0.80f))) ||
                                 (ce.mode == 3 && (ce.subPhase == 0 || ce.subPhase == 1)) ||
                                 (ce.mode == 4 && (ce.subPhase == 0 || ce.subPhase == 1)) ||
                                 (ce.mode == 6 && ce.subPhase == 2));
    float walkPhase = ce.visitorWalk[v];
    float st = walking ? (sinf(walkPhase) * 3.0f * vs) : 0.0f;
    float armSwing = walking ? (-sinf(walkPhase) * 3.1f * vs) : 0.0f;
    float bob = walking ? fabsf(sinf(walkPhase)) * 0.7f * vs : 0.0f;

    bool isGuest = (ce.mode >= 1 && ce.mode <= 3);
    VisitorStyleDef vst = getVisitorStyle(ce.carColorIdx, v);
    auto dimVis = [&](uint8_t r, uint8_t g, uint8_t b) -> uint16_t {
        uint16_t dayC = rgb565(r, g, b);
        uint16_t niteC = rgb565((uint8_t)(r * 0.44f), (uint8_t)(g * 0.46f), (uint8_t)(b * 0.54f));
        return lerp565(dayC, niteC, nightBlend * 0.65f);
    };

    uint16_t coatC = isKid
        ? dimVis(242, 186, 62)
        : (isGuest ? dimVis(vst.coatR, vst.coatG, vst.coatB)
                   : ((v == 0) ? dimVis(72, 124, 158) : dimVis(214, 118, 146)));
    uint16_t backArmC = lerp565(coatC, rgb565(14, 18, 26), 0.24f);
    uint16_t skinC = lerp565(rgb565(250, 212, 182), rgb565(128, 108, 98), nightBlend * 0.65f);
    uint16_t pantC = isGuest ? dimVis(vst.pantR, vst.pantG, vst.pantB) : dimVis(46, 52, 66);
    uint16_t shoeC = isGuest ? rgb565(56, 38, 28) : rgb565(34, 30, 32);
    uint16_t hairC = isKid ? rgb565(48, 36, 30)
                           : (isGuest ? dimVis(vst.hairR, vst.hairG, vst.hairB)
                                      : ((v == 1) ? rgb565(92, 54, 36) : rgb565(48, 36, 30)));
    uint16_t accC  = dimVis(vst.accR, vst.accG, vst.accB);
    uint16_t hatC  = dimVis(vst.hatR, vst.hatG, vst.hatB);
    if (inDoorProg > 0.02f) {
        // Gently blend into warm dim hallway interior as they step inside!
        uint16_t hallC = house.isLightsOn ? rgb565(112, 86, 48) : rgb565(20, 22, 28);
        float dMix = inDoorProg * 0.68f;
        coatC = lerp565(coatC, hallC, dMix);
        backArmC = lerp565(backArmC, hallC, dMix);
        skinC = lerp565(skinC, hallC, dMix);
        pantC = lerp565(pantC, hallC, dMix);
        hairC = lerp565(hairC, hallC, dMix);
        accC  = lerp565(accC, hallC, dMix);
        hatC  = lerp565(hatC, hallC, dMix);
    }
    float armW = fmaxf(1.4f, 1.85f * vs);
    float handR = fmaxf(0.95f, 1.15f * vs);
    float shY = drawY - 14.8f * vs - bob;

    if (inDoorProg < 0.35f) {
        drawGroundCastShadow(fb, drawX, drawY, 3.8f * vs, 1.1f * vs, 20.0f * vs, 0.85f * (1.0f - inDoorProg * 2.5f));
    }

    // 1. Back arm & hand (swings smoothly behind torso!)
    float bHandX = drawX + dir * 0.6f * vs + armSwing;
    float bHandY = drawY - 8.6f * vs - bob - fabsf(armSwing) * 0.20f;
    drawLineBlend(fb, W, H, drawX + dir * 0.8f * vs, shY, bHandX, bHandY, backArmC, doorAlpha, armW);
    fillCircleBlend(fb, W, H, bHandX, bHandY, handR, skinC, 0.96f * doorAlpha);

    // 2. Legs & shoes
    float lFootX = drawX - 1.0f * vs - st;
    float rFootX = drawX + 1.0f * vs + st;
    drawLineBlend(fb, W, H, drawX - 1.0f * vs, drawY - 8.0f * vs - bob, lFootX, drawY, pantC, doorAlpha, fmaxf(1.5f, 2.0f * vs));
    drawLineBlend(fb, W, H, drawX + 1.0f * vs, drawY - 8.0f * vs - bob, rFootX, drawY, pantC, doorAlpha, fmaxf(1.5f, 2.0f * vs));
    fillCircleBlend(fb, W, H, lFootX + dir * 0.4f * vs, drawY - 0.3f * vs, fmaxf(0.9f, 1.15f * vs), shoeC, 0.98f * doorAlpha);
    fillCircleBlend(fb, W, H, rFootX + dir * 0.4f * vs, drawY - 0.3f * vs, fmaxf(0.9f, 1.15f * vs), shoeC, 0.98f * doorAlpha);

    // 3. Stylish Visitor Coat/Skirt Torso & Distinct Hair / Hat / Glasses / Scarf!
    if (isGuest && vst.hasSkirt) {
        // Flared A-line visitor coat + pleated skirt hem!
        float tx[4] = { drawX - 2.6f * vs, drawX + 2.6f * vs, drawX + 4.0f * vs, drawX - 4.0f * vs };
        float ty[4] = { drawY - 16.0f * vs - bob, drawY - 16.0f * vs - bob, drawY - 6.6f * vs - bob, drawY - 6.6f * vs - bob };
        fillPolygonBlend(fb, W, H, tx, ty, 4, coatC, doorAlpha);
        float skX[4] = { drawX - 3.6f * vs, drawX + 3.6f * vs, drawX + 4.4f * vs, drawX - 4.4f * vs };
        float skY[4] = { drawY - 7.4f * vs - bob, drawY - 7.4f * vs - bob, drawY - 4.8f * vs - bob, drawY - 4.8f * vs - bob };
        fillPolygonBlend(fb, W, H, skX, skY, 4, pantC, doorAlpha);
    } else if (isGuest) {
        // Tailored visitor long coat with subtle vertical lapel button line!
        float tx[4] = { drawX - 2.9f * vs, drawX + 2.9f * vs, drawX + 3.3f * vs, drawX - 3.3f * vs };
        float ty[4] = { drawY - 16.0f * vs - bob, drawY - 16.0f * vs - bob, drawY - 6.2f * vs - bob, drawY - 6.2f * vs - bob };
        fillPolygonBlend(fb, W, H, tx, ty, 4, coatC, doorAlpha);
        drawLineBlend(fb, W, H, drawX + dir * 0.9f * vs, drawY - 15.6f * vs - bob,
                      drawX + dir * 0.9f * vs, drawY - 6.6f * vs - bob, backArmC, 0.72f * doorAlpha, fmaxf(0.9f, 0.9f * vs));
    } else {
        fillRectBlend(fb, W, H, (int)(drawX - 2.8f * vs), (int)(drawY - 16.0f * vs - bob), max(4, (int)(5.6f * vs)), max(6, (int)(8.5f * vs)), coatC, (uint8_t)(255.0f * doorAlpha));
    }
    // Visitor Scarf around collar!
    if (isGuest && vst.hasScarf) {
        fillEllipseRot(fb, W, H, drawX + dir * 0.2f * vs, drawY - 15.9f * vs - bob, 3.0f * vs, 1.15f * vs, 0.0f, accC, doorAlpha);
        drawLineBlend(fb, W, H, drawX - dir * 1.4f * vs, drawY - 15.6f * vs - bob,
                      drawX - dir * 3.4f * vs, drawY - 12.2f * vs - bob, accC, doorAlpha, fmaxf(1.2f, 1.5f * vs));
    }
    // Long hair / ponytail behind head for guest 1
    float hdY = drawY - 19.5f * vs - bob;
    if (isGuest && vst.longHair) {
        fillEllipseRot(fb, W, H, drawX - dir * 2.4f * vs, hdY + 1.4f * vs, 1.8f * vs, 3.4f * vs, 0.22f * dir, hairC, doorAlpha);
        if ((ce.carColorIdx & 1) == 1) {
            fillCircleBlend(fb, W, H, drawX - dir * 3.4f * vs, hdY - 0.6f * vs, 1.6f * vs, hairC, doorAlpha); // Chic hair bun!
        }
    }
    fillCircleBlend(fb, W, H, drawX, hdY, 3.0f * vs, skinC, doorAlpha);
    fillUpperSemiCircle(fb, W, H, drawX, hdY - 1.0f * vs, 3.2f * vs, hairC, doorAlpha);
    fillCircleBlend(fb, W, H, drawX + dir * 1.4f * vs, hdY + 0.2f * vs, fmaxf(0.55f, 0.52f * vs), rgb565(32, 26, 24), 0.95f * doorAlpha);
    // Stylish glasses!
    if (isGuest && vst.hasGlasses) {
        drawLineBlend(fb, W, H, drawX + dir * 0.7f * vs, hdY + 0.2f * vs, drawX + dir * 2.4f * vs, hdY + 0.2f * vs, rgb565(42, 46, 56), 0.90f * doorAlpha, fmaxf(0.9f, 0.9f * vs));
    }
    // Stylish Hat (Fedora / Beret / Flat Cap)!
    if (isGuest && vst.hatType == 1) {
        fillEllipseRot(fb, W, H, drawX, hdY - 2.3f * vs, 4.4f * vs, 0.95f * vs, 0.0f, hatC, doorAlpha);
        fillUpperSemiCircle(fb, W, H, drawX, hdY - 2.3f * vs, 2.7f * vs, hatC, doorAlpha);
    } else if (isGuest && vst.hatType == 2) {
        fillEllipseRot(fb, W, H, drawX - dir * 0.7f * vs, hdY - 2.6f * vs, 3.3f * vs, 1.45f * vs, -0.20f * dir, hatC, doorAlpha);
    } else if (isGuest && vst.hatType == 3) {
        fillUpperSemiCircle(fb, W, H, drawX - dir * 0.2f * vs, hdY - 1.9f * vs, 3.1f * vs, hatC, doorAlpha);
        drawLineBlend(fb, W, H, drawX + dir * 1.2f * vs, hdY - 1.9f * vs, drawX + dir * 4.3f * vs, hdY - 1.7f * vs, hatC, doorAlpha, fmaxf(1.1f, 1.2f * vs));
    }

    // 4. Front arm & hand (carries a wrapped souvenir gift box "お土産" when arriving, or handbag for Guest 1!)
    float fHandX, fHandY;
    if (knocking) {
        float knock = sinf(ce.subTimer * 18.0f) * 1.1f * vs;
        fHandX = drawX + dir * (4.2f * vs + knock);
        fHandY = drawY - 14.5f * vs - bob;
    } else {
        fHandX = drawX - dir * 0.6f * vs - armSwing;
        fHandY = drawY - 8.5f * vs - bob - fabsf(armSwing) * 0.20f;
    }
    drawLineBlend(fb, W, H, drawX - dir * 0.9f * vs, shY, fHandX, fHandY, coatC, doorAlpha, armW);
    fillCircleBlend(fb, W, H, fHandX, fHandY, handR, skinC, doorAlpha);
    if (isGuest && ce.mode == 1 && v == 0 && !knocking) {
        // Cute wrapped pastry/gift souvenir box ("お土産") carried in hand when arriving to visit!
        int gw = max(3, (int)(4.2f * vs)), gh = max(3, (int)(3.4f * vs));
        int gx = (int)(fHandX - gw * 0.5f), gy = (int)(fHandY + 0.6f * vs);
        fillRectBlend(fb, W, H, gx, gy, gw, gh, dimVis(246, 232, 206), (uint8_t)(245.0f * doorAlpha));
        fillRectBlend(fb, W, H, gx + gw / 2, gy, max(1, (int)(0.9f * vs)), gh, dimVis(218, 64, 72), (uint8_t)(245.0f * doorAlpha));
        drawLineBlend(fb, W, H, fHandX, fHandY, fHandX, (float)gy, dimVis(218, 64, 72), doorAlpha, 1.0f);
    } else if (isGuest && vst.hasHandbag) {
        // Stylish little leather handbag on Guest 1!
        int bw = max(3, (int)(3.2f * vs)), bh = max(2, (int)(2.8f * vs));
        fillRectBlend(fb, W, H, (int)(fHandX - bw * 0.5f), (int)(fHandY + 0.8f * vs), bw, bh, dimVis(116, 72, 46), (uint8_t)(245.0f * doorAlpha));
    }
}

void NatureScene::drawCarAndVisitors(uint16_t* fb, bool isNight) {
    drawSingleCar(fb, isNight, false);
    drawSingleCar(fb, isNight, true);
    drawSingleCarVisitor(fb, 0);
    drawSingleCarVisitor(fb, 1);
    drawSingleCarVisitor(fb, 2);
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
        GK_STONE_SKIP_PROPS,
        GK_DUCK_PRANK_PROPS,
        GK_FRISBEE,
        GK_HELI_LANDING,
        GK_HELI_PERSON
    };
    struct GroundItem {
        float sortY;
        uint8_t kind;
        uint8_t idx;
    };
    GroundItem items[58];
    int cnt = 0;
    auto pushItem = [&](float y, uint8_t k, uint8_t idx = 0) {
        if (cnt < 58) items[cnt++] = { y, k, idx };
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
    for (int v = 0; v < 3; ++v) {
        if (!ce.visitorVisible[v]) continue;
        float vy = calcCarOccupantGroundY(ce, W, house.x, house.y, S, ce.visitorX[v]);
        pushItem(vy, GK_CAR_VISITOR, (uint8_t)v);
    }

    // 3B. Rare Event: Low/Landed Helicopter & Pilot/Family Walkers!
    if (heliLanding.active) {
        if (heliLanding.y >= H * 0.56f) {
            pushItem(heliLanding.padY, GK_HELI_LANDING);
        }
        if (heliLanding.pilotVisible) {
            pushItem(calcHeliPersonGroundY(heliLanding, ce, W, house.x, house.y, S, heliLanding.pilotX), GK_HELI_PERSON, 3);
        }
        for (int i = 0; i < 3; ++i) {
            if (heliLanding.famVisible[i]) {
                pushItem(calcHeliPersonGroundY(heliLanding, ce, W, house.x, house.y, S, heliLanding.famX[i]), GK_HELI_PERSON, (uint8_t)i);
            }
        }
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

    // 6. Otsukimi Dango Stand, Pond Fishing Props & Stone Skipping Props
    if (otsukimi.active) pushItem(otsukimi.matY + 2.5f * S, GK_OTSUKIMI_STAND);
    if (fishing.active) {
        float fishSortY = pond.cy + 3.0f * S;
        for (const auto& r : house.residents) {
            if (r.alive && r.action == RES_ACT_FISHING && r.style == fishing.leadStyle) {
                fishSortY = ((r.state == 3 || r.state == 5) ? r.y : r.baseY) + 1.5f;
                break;
            }
        }
        pushItem(fishSortY, GK_FISHING_PROPS);
    }
    if (stoneSkip.active && (stoneSkip.stoneInFlight || stoneSkip.splashT > 0.04f)) {
        pushItem(pond.cy + 8.0f * S, GK_STONE_SKIP_PROPS);
    }
    if (duckPrank.active && (duckPrank.pebbleInFlight || duckPrank.splashT > 0.04f)) {
        pushItem(pond.cy + 8.5f * S, GK_DUCK_PRANK_PROPS);
    }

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
            case GK_RESIDENT:         drawResidents(fb, (int)it.idx); break;
            case GK_FISHING_PROPS:    drawFishingPropsOnly(fb); break;
            case GK_STONE_SKIP_PROPS: drawStoneSkipPropsOnly(fb); break;
            case GK_DUCK_PRANK_PROPS: drawDuckPrankPropsOnly(fb); break;
            case GK_FRISBEE:          drawFrisbeeOnly(fb); break;
            case GK_HELI_LANDING:     drawLandedHelicopter(fb, isNight); break;
            case GK_HELI_PERSON:      drawHeliLandingPerson(fb, it.idx); break;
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
    // Ultra-fast spinning tail rotor motion-blur disc (invisible individual blades, realistic high-RPM ring!)
    fillCircleBlend(fb, W, H, tailTipX - d * 1.2f * s, tailTipY - 3.5f * s, 4.8f * s, rgb565(212, 222, 236), 0.30f);
    fillCircleBlend(fb, W, H, tailTipX - d * 1.2f * s, tailTipY - 3.5f * s, 2.2f * s, rgb565(180, 190, 206), 0.22f);
    float trShimmer = fastSin(h.rotorPhase * 2.3f);
    drawLineBlend(fb, W, H, tailTipX - d * 1.2f * s - 4.2f * s * trShimmer, tailTipY - 3.5f * s,
                  tailTipX - d * 1.2f * s + 4.2f * s * trShimmer, tailTipY - 3.5f * s, rotorC, 0.24f, 1.0f);

    // 3. Rounded aerodynamic cabin fuselage + livery stripe + cockpit glass
    fillEllipseRot(fb, W, H, cx + d * 1.5f * s, cy, 13.5f * s, 6.8f * s, tilt, bodyC, 1.0f);
    drawLineBlend(fb, W, H, cx - d * 9.5f * s, cy + 1.4f * s, cx + d * 12.2f * s, cy + 2.2f * s, stripeC, 0.96f, fmaxf(1.6f, 2.2f * s));
    fillEllipseRot(fb, W, H, cx + d * 7.8f * s, cy - 1.4f * s, 5.8f * s, 3.8f * s, tilt, glassC, 0.94f);
    // Side cabin window
    fillRectBlend(fb, W, H, (int)(cx - d * 1.5f * s - 2.6f * s), (int)(cy - 3.6f * s),
                  max(3, (int)(5.2f * s)), max(2, (int)(3.4f * s)), glassC, 225);

    // 4. Rotor mast + ULTRA-FAST REALISTIC MOTION-BLUR MAIN ROTOR DISC (spinning too fast to see solid blades!)
    float hubX = cx - d * 0.5f * s;
    float hubY = cy - 10.6f * s;
    drawLineBlend(fb, W, H, cx, cy - 5.8f * s, hubX, hubY, darkC, 1.0f, fmaxf(1.6f, 2.2f * s));
    // Layered shimmering high-RPM translucent rotor blur disc (outer tip shimmer + inner blur + ultra-faint fast flicker!)
    float shimmer = 0.24f + 0.08f * fabsf(fastSin(h.rotorPhase));
    fillEllipseRot(fb, W, H, hubX, hubY, 29.0f * s, 2.5f * s, tilt, rgb565(220, 230, 244), shimmer);
    fillEllipseRot(fb, W, H, hubX, hubY, 22.0f * s, 1.7f * s, tilt, rgb565(146, 156, 172), shimmer * 0.85f);
    float dxFull = 28.5f * s * cosf(tilt), dyFull = 28.5f * s * sinf(tilt);
    drawLineBlend(fb, W, H, hubX - dxFull, hubY - dyFull, hubX + dxFull, hubY + dyFull, rotorC, 0.26f, fmaxf(1.0f, 1.3f * s));
    float fastFlick = (0.35f + 0.65f * fabsf(fastSin(h.rotorPhase * 1.73f))) * 26.5f * s;
    drawLineBlend(fb, W, H, hubX - fastFlick * cosf(tilt), hubY - fastFlick * sinf(tilt),
                  hubX + fastFlick * cosf(tilt), hubY + fastFlick * sinf(tilt), rgb565(242, 248, 255), 0.18f, 1.0f);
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

// =========================================================================
// RARE EVENT RENDERING: LANDED / HOVERING HERO HELICOPTER + PILOT & FAMILY!
// =========================================================================
void NatureScene::drawLandedHelicopter(uint16_t* fb, bool isNight) {
    const auto& hl = heliLanding;
    if (!hl.active) return;

    float altFrac = constrain((hl.padY - hl.y) / fmaxf(1.0f, H * 0.52f), 0.0f, 1.0f);
    float s = (1.88f - 0.84f * altFrac) * S; // Realistic perspective: larger hero scale on meadow -> normal scale high in sky!
    float d = (float)hl.dir;
    float cx = hl.x;
    // Anchor skids cleanly right on padY when landed (skids sit at cy + 10.5*s!)
    float cy = hl.y - 10.5f * s;
    float tilt = hl.pitch;

    // 1. Real ground cast shadow beneath helicopter (grows sharper as helicopter approaches touchdown!)
    if (altFrac < 0.72f) {
        float shProx = 1.0f - altFrac / 0.72f;
        drawGroundCastShadow(fb, hl.x, hl.padY, (22.0f + altFrac * 10.0f) * s, 4.2f * s, 20.0f * s, shProx * 0.95f);
        // Subtle concentric rotor-downwash wind ripples on the grass while hovering low!
        if (altFrac < 0.38f && hl.rotorRpm > 0.42f) {
            float washStr = (1.0f - altFrac / 0.38f) * hl.rotorRpm;
            uint16_t dustC = lerp565(rgb565(220, 232, 214), rgb565(120, 134, 146), nightBlend * 0.65f);
            for (int r = 0; r < 2; ++r) {
                float cyc = fmodf(hl.greetAnimT * 2.1f + r * 0.5f, 1.0f);
                float rRx = (12.0f + cyc * 28.0f) * s;
                float rRy = (2.4f + cyc * 4.5f) * s;
                float a = (1.0f - cyc) * 0.24f * washStr;
                drawLineBlend(fb, W, H, hl.x - rRx, hl.padY + rRy * 0.4f, hl.x - rRx * 0.45f, hl.padY + rRy * 0.7f, dustC, a, fmaxf(1.0f, 1.3f * S));
                drawLineBlend(fb, W, H, hl.x + rRx * 0.45f, hl.padY + rRy * 0.7f, hl.x + rRx, hl.padY + rRy * 0.4f, dustC, a, fmaxf(1.0f, 1.3f * S));
            }
        }
    }

    static const uint16_t H_BODY[3]   = { rgb565(224, 58, 52), rgb565(46, 128, 216), rgb565(52, 142, 82) };
    static const uint16_t H_STRIPE[3] = { rgb565(248, 250, 252), rgb565(244, 248, 254), rgb565(246, 212, 72) };
    float dim = isNight ? 0.52f : (nightBlend * 0.54f);
    uint16_t bodyC   = lerp565(H_BODY[hl.colorIdx % 3], rgb565(34, 42, 58), dim);
    uint16_t shadeC  = lerp565(bodyC, rgb565(16, 20, 28), 0.28f);
    uint16_t stripeC = lerp565(H_STRIPE[hl.colorIdx % 3], rgb565(126, 134, 152), dim);
    uint16_t glassC  = lerp565(rgb565(138, 212, 246), rgb565(54, 92, 132), dim);
    uint16_t cabInC  = rgb565(32, 38, 48);
    uint16_t darkC   = rgb565(36, 42, 52);
    uint16_t rotorC  = lerp565(rgb565(64, 70, 82), rgb565(136, 144, 160), dim);

    // 2. Landing skids & twin shock struts
    drawLineBlend(fb, W, H, cx - 11.5f * s, cy + 10.5f * s, cx + 12.0f * s, cy + 10.5f * s, darkC, 0.98f, fmaxf(1.5f, 1.8f * s));
    drawLineBlend(fb, W, H, cx + d * 12.0f * s, cy + 10.5f * s, cx + d * 14.8f * s, cy + 8.0f * s, darkC, 0.98f, fmaxf(1.3f, 1.6f * s));
    drawLineBlend(fb, W, H, cx - 5.8f * s, cy + 5.2f * s, cx - 7.0f * s, cy + 10.5f * s, darkC, 0.98f, fmaxf(1.2f, 1.5f * s));
    drawLineBlend(fb, W, H, cx + 5.8f * s, cy + 5.2f * s, cx + 7.0f * s, cy + 10.5f * s, darkC, 0.98f, fmaxf(1.2f, 1.5f * s));

    // 3. Tail boom + vertical tail fin + RPM-adaptive tail rotor!
    float tailTipX = cx - d * 30.5f * s;
    float tailTipY = cy - 2.6f * s;
    drawLineBlend(fb, W, H, cx - d * 9.2f * s, cy - 0.4f * s, tailTipX, tailTipY, bodyC, 1.0f, fmaxf(2.2f, 3.4f * s));
    drawLineBlend(fb, W, H, cx - d * 9.2f * s, cy + 0.8f * s, tailTipX, tailTipY + 0.8f * s, stripeC, 0.92f, fmaxf(1.0f, 1.2f * s));
    float fx[3] = { tailTipX + d * 4.8f * s, tailTipX - d * 2.4f * s, tailTipX - d * 0.2f * s };
    float fy[3] = { tailTipY, tailTipY - 8.8f * s, tailTipY + 2.4f * s };
    fillPolygonBlend(fb, W, H, fx, fy, 3, bodyC, 1.0f);
    float trX = tailTipX - d * 1.2f * s, trY = tailTipY - 3.6f * s;
    if (hl.rotorRpm > 0.50f) {
        fillCircleBlend(fb, W, H, trX, trY, 4.9f * s, rgb565(212, 222, 236), 0.30f * hl.rotorRpm);
        float sh = fastSin(hl.rotorPhase * 2.3f);
        drawLineBlend(fb, W, H, trX - 4.4f * s * sh, trY, trX + 4.4f * s * sh, trY, rotorC, 0.28f, 1.0f);
    } else {
        float ca = cosf(hl.rotorPhase * 1.9f) * 4.5f * s, sa = sinf(hl.rotorPhase * 1.9f) * 4.5f * s;
        drawLineBlend(fb, W, H, trX - ca, trY - sa, trX + ca, trY + sa, darkC, 0.90f, fmaxf(1.0f, 1.2f * s));
        drawLineBlend(fb, W, H, trX + sa, trY - ca, trX - sa, trY + ca, darkC, 0.90f, fmaxf(1.0f, 1.2f * s));
    }

    // 4. Rounded aerodynamic cabin fuselage + livery stripe + panoramic cockpit & passenger windows
    fillEllipseRot(fb, W, H, cx + d * 1.5f * s, cy, 14.5f * s, 7.4f * s, tilt, bodyC, 1.0f);
    drawLineBlend(fb, W, H, cx - d * 10.2f * s, cy + 1.8f * s, cx + d * 13.0f * s, cy + 2.5f * s, stripeC, 0.96f, fmaxf(1.6f, 2.2f * s));
    fillEllipseRot(fb, W, H, cx + d * 8.4f * s, cy - 1.5f * s, 6.2f * s, 4.2f * s, tilt, glassC, 0.94f);
    // Wide side passenger cabin window
    int cwX = (int)(cx - d * 2.2f * s - 4.2f * s);
    int cwY = (int)(cy - 4.2f * s);
    int cwW = max(5, (int)(8.4f * s));
    int cwH = max(3, (int)(4.4f * s));
    fillRectBlend(fb, W, H, cwX, cwY, cwW, cwH, glassC, 232);

    // 5. VISIBLE SEATED OCCUPANTS INSIDE COCKPIT & PASSENGER CABIN WINDOWS!
    uint16_t skinC = lerp565(rgb565(250, 212, 182), rgb565(132, 112, 98), dim * 0.8f);
    if (hl.seatedMask & 0x01) {
        // Pilot in front cockpit wearing crisp white aviation helmet + dark tinted visor!
        float px = cx + d * 7.6f * s, py = cy - 1.6f * s;
        fillRectBlend(fb, W, H, (int)(px - 1.6f * s), (int)(py + 0.8f * s), max(2, (int)(3.2f * s)), max(2, (int)(2.4f * s)), rgb565(34, 56, 98), 235);
        fillCircleBlend(fb, W, H, px, py - 0.6f * s, 1.9f * s, rgb565(242, 246, 250), 0.98f);
        fillRectBlend(fb, W, H, (int)(px + (d > 0 ? 0.1f : -1.7f) * s), (int)(py - 1.2f * s), max(2, (int)(1.6f * s)), max(1, (int)(1.1f * s)), rgb565(32, 44, 58), 245);
    }
    if (hl.seatedMask & 0x0E) {
        // Dad (bit1), Mom (bit2), Child (bit3) smiling through the passenger cabin window!
        static const uint16_t FAM_TOP[3]  = { rgb565(78, 134, 168), rgb565(238, 134, 152), rgb565(106, 186, 238) };
        static const uint16_t FAM_HAIR[3] = { rgb565(52, 38, 30),   rgb565(96, 56, 36),    rgb565(52, 38, 30) };
        for (int i = 0; i < 3; ++i) {
            if (!(hl.seatedMask & (1u << (i + 1)))) continue;
            float fxP = cx - d * (0.2f + i * 2.5f) * s;
            float fyP = cy - 1.7f * s + ((i == 2) ? 0.6f * s : 0.0f);
            float hr = ((i == 2) ? 1.25f : 1.55f) * s;
            fillRectBlend(fb, W, H, (int)(fxP - hr * 0.9f), (int)(fyP + hr * 0.6f), max(2, (int)(hr * 1.8f)), max(2, (int)(1.8f * s)), FAM_TOP[i], 235);
            fillCircleBlend(fb, W, H, fxP, fyP, hr, skinC, 0.96f);
            fillUpperSemiCircle(fb, W, H, fxP, fyP - 0.25f * hr, hr * 1.05f, FAM_HAIR[i], 0.96f);
        }
    }

    // 6. ANIMATED SLIDING SIDE CABIN DOOR (slides open cleanly backward on touchdown!)
    if (hl.doorOpen > 0.04f) {
        float doorCX = cx + d * 1.2f * s;
        int dw = max(4, (int)(6.8f * s * hl.doorOpen));
        int dh = max(4, (int)(7.2f * s));
        // Dark open cabin interior doorway
        fillRectBlend(fb, W, H, (int)(doorCX - dw * 0.5f), (int)(cy - 3.6f * s), dw, dh, cabInC, 235);
        // Slid-back door panel resting neatly aft of the doorway
        float slidX = doorCX - d * (3.6f + hl.doorOpen * 5.2f) * s;
        fillRectBlend(fb, W, H, (int)(slidX - 3.2f * s), (int)(cy - 3.6f * s), max(3, (int)(6.4f * s)), dh, shadeC, 240);
        fillRectBlend(fb, W, H, (int)(slidX - 2.2f * s), (int)(cy - 2.8f * s), max(2, (int)(4.4f * s)), max(2, (int)(2.8f * s)), glassC, 210);
    }

    // 7. Rotor Mast + RPM-ADAPTIVE MAIN ROTOR (smooth blur disc at full RPM <-> visibly slowing solid blades on ground!)
    float hubX = cx - d * 0.5f * s;
    float hubY = cy - 11.2f * s;
    drawLineBlend(fb, W, H, cx, cy - 6.2f * s, hubX, hubY, darkC, 1.0f, fmaxf(1.8f, 2.4f * s));
    float bladeR = 30.0f * s;
    if (hl.rotorRpm > 0.45f) {
        float blurMix = constrain((hl.rotorRpm - 0.45f) / 0.55f, 0.0f, 1.0f);
        float shimmer = (0.20f + 0.08f * fabsf(fastSin(hl.rotorPhase))) * blurMix;
        fillEllipseRot(fb, W, H, hubX, hubY, bladeR, 2.7f * s, tilt, rgb565(222, 232, 246), shimmer);
        fillEllipseRot(fb, W, H, hubX, hubY, bladeR * 0.76f, 1.8f * s, tilt, rgb565(146, 158, 174), shimmer * 0.85f);
        float fastFlick = (0.35f + 0.65f * fabsf(fastSin(hl.rotorPhase * 1.73f))) * bladeR * 0.92f;
        drawLineBlend(fb, W, H, hubX - fastFlick * cosf(tilt), hubY - fastFlick * sinf(tilt),
                      hubX + fastFlick * cosf(tilt), hubY + fastFlick * sinf(tilt), rgb565(244, 248, 255), 0.20f * blurMix, 1.0f);
    }
    if (hl.rotorRpm < 0.88f) {
        // Individual blades smoothly become clearly visible as rotor spools down / idles!
        float bladeAlpha = constrain((0.88f - hl.rotorRpm) / 0.55f, 0.25f, 0.96f);
        for (int b = 0; b < 2; ++b) {
            float ang = hl.rotorPhase * 0.55f + b * 1.5708f;
            float span = cosf(ang) * bladeR;
            float bx0 = hubX - span * cosf(tilt), by0 = hubY - span * sinf(tilt);
            float bx1 = hubX + span * cosf(tilt), by1 = hubY + span * sinf(tilt);
            drawLineBlend(fb, W, H, bx0, by0, bx1, by1, darkC, bladeAlpha, fmaxf(1.4f, 1.9f * s));
        }
    }
    fillCircleBlend(fb, W, H, hubX, hubY, 2.2f * s, darkC, 1.0f);

    // 8. Red anti-collision strobe & warm nose landing lamp at dusk/night
    if (sinf(hl.blinkPhase) > 0.42f) {
        fillGlowAdd(fb, W, H, tailTipX - d * 1.5f * s, tailTipY - 8.5f * s, 6.2f * s, 255, 60, 60, 0.85f);
        fillCircleBlend(fb, W, H, tailTipX - d * 1.5f * s, tailTipY - 8.5f * s, 1.6f * s, rgb565(255, 128, 128), 1.0f);
    }
    if (isNight || nightBlend > 0.30f) {
        float lx = cx + d * 14.5f * s, ly = cy + 3.0f * s;
        fillGlowAdd(fb, W, H, lx + d * 8.0f * s, ly + 4.0f * s, 14.0f * s, 255, 246, 200, 0.42f);
        fillCircleBlend(fb, W, H, lx, ly, 1.7f * s, rgb565(255, 250, 212), 1.0f);
    }
}

void NatureScene::drawHeliLandingPerson(uint16_t* fb, int idx) {
    const auto& hl = heliLanding;
    if (!hl.active) return;

    bool isPilot = (idx == 3);
    if (isPilot && !hl.pilotVisible) return;
    if (!isPilot && (idx < 0 || idx >= 3 || !hl.famVisible[idx])) return;

    float px = isPilot ? hl.pilotX : hl.famX[idx];
    float py = calcHeliPersonGroundY(hl, carEvent, W, house.x, house.y, S, px);

    bool isKid = (!isPilot && idx == 2);
    float ps = (isKid ? 1.24f : (isPilot ? 1.68f : (idx == 0 ? 1.70f : 1.58f))) * S;
    float dir = (isPilot ? (hl.pilotFacingLeft ? -1.0f : 1.0f) : (hl.famFacingLeft[idx] ? -1.0f : 1.0f));
    float walkPhase = isPilot ? hl.pilotWalk : hl.famWalk[idx];
    bool waving = isPilot ? (hl.phase == 3 || (hl.phase == 9 && hl.famWaving)) : hl.famWaving;
    bool walking = !waving && (hl.phase == 2 || hl.phase == 4 || hl.phase == 6 || hl.phase == 9 || hl.phase == 10 || hl.phase == 12);
    float st = walking ? (sinf(walkPhase) * 3.0f * ps) : 0.0f;
    float armSw = walking ? (-sinf(walkPhase) * 3.1f * ps) : 0.0f;
    // Child jumps joyfully after returning from the helicopter ride!
    float joyJump = (isKid && hl.famCelebrating && hl.famWaving) ? (fabsf(sinf(hl.greetAnimT * 6.8f)) * 5.2f * ps) : 0.0f;
    float bob = (walking ? fabsf(sinf(walkPhase)) * 0.7f * ps : 0.0f) + joyJump;

    uint16_t coatC = isPilot
        ? lerp565(rgb565(36, 62, 112), rgb565(18, 30, 56), nightBlend * 0.62f)
        : (isKid ? lerp565(rgb565(106, 186, 238), rgb565(46, 82, 112), nightBlend * 0.62f)
                 : ((idx == 0) ? lerp565(rgb565(78, 134, 168), rgb565(34, 58, 76), nightBlend * 0.62f)
                               : lerp565(rgb565(238, 134, 152), rgb565(104, 58, 68), nightBlend * 0.62f)));
    uint16_t backArmC = lerp565(coatC, rgb565(14, 18, 26), 0.24f);
    uint16_t skinC = lerp565(rgb565(250, 212, 182), rgb565(128, 108, 98), nightBlend * 0.62f);
    uint16_t pantC = isPilot
        ? lerp565(rgb565(30, 50, 92), rgb565(16, 26, 48), nightBlend * 0.62f)
        : lerp565(rgb565(46, 52, 66), rgb565(22, 26, 36), nightBlend * 0.55f);
    uint16_t shoeC = rgb565(32, 28, 30);
    uint16_t hairC = (!isPilot && idx == 1) ? rgb565(96, 56, 36) : rgb565(48, 36, 30);
    float armW = fmaxf(1.4f, 1.85f * ps);
    float handR = fmaxf(0.95f, 1.15f * ps);
    float shY = py - 14.8f * ps - bob;

    drawGroundCastShadow(fb, px, py, 3.8f * ps, 1.1f * ps, 20.0f * ps, 0.85f);

    // 1. Back arm & hand
    float bHandX = px + dir * 0.6f * ps + armSw;
    float bHandY = py - 8.6f * ps - bob - fabsf(armSw) * 0.20f;
    drawLineBlend(fb, W, H, px + dir * 0.8f * ps, shY, bHandX, bHandY, backArmC, 1.0f, armW);
    fillCircleBlend(fb, W, H, bHandX, bHandY, handR, skinC, 0.96f);

    // 2. Legs & shoes
    float lFootX = px - 1.0f * ps - st;
    float rFootX = px + 1.0f * ps + st;
    drawLineBlend(fb, W, H, px - 1.0f * ps, py - 8.0f * ps - bob, lFootX, py - joyJump * 0.85f, pantC, 1.0f, fmaxf(1.5f, 2.0f * ps));
    drawLineBlend(fb, W, H, px + 1.0f * ps, py - 8.0f * ps - bob, rFootX, py - joyJump * 0.85f, pantC, 1.0f, fmaxf(1.5f, 2.0f * ps));
    fillCircleBlend(fb, W, H, lFootX + dir * 0.4f * ps, py - 0.3f * ps - joyJump * 0.85f, fmaxf(0.9f, 1.15f * ps), shoeC, 0.98f);
    fillCircleBlend(fb, W, H, rFootX + dir * 0.4f * ps, py - 0.3f * ps - joyJump * 0.85f, fmaxf(0.9f, 1.15f * ps), shoeC, 0.98f);

    // 3. Torso (Pilot has crisp bright orange aviation safety chest stripe!)
    fillRectBlend(fb, W, H, (int)(px - 2.8f * ps), (int)(py - 16.0f * ps - bob), max(4, (int)(5.6f * ps)), max(6, (int)(8.5f * ps)), coatC, 255);
    if (isPilot) {
        fillRectBlend(fb, W, H, (int)(px - 2.7f * ps), (int)(py - 14.0f * ps - bob), max(4, (int)(5.4f * ps)), max(2, (int)(1.8f * ps)), rgb565(246, 134, 38), 245);
    }

    // 4. Head + Hair (or Pilot's white aviation helmet + glossy dark visor!) + Eye
    float hdY = py - 19.5f * ps - bob;
    fillCircleBlend(fb, W, H, px, hdY, 3.0f * ps, skinC, 1.0f);
    if (isPilot) {
        uint16_t helmC = lerp565(rgb565(244, 248, 252), rgb565(138, 146, 162), nightBlend * 0.55f);
        fillUpperSemiCircle(fb, W, H, px, hdY - 0.5f * ps, 3.4f * ps, helmC, 1.0f);
        // Glossy tinted aviation visor + headset mic!
        fillRectBlend(fb, W, H, (int)(px + (dir > 0 ? 0.2f : -2.6f) * ps), (int)(hdY - 1.4f * ps), max(2, (int)(2.5f * ps)), max(2, (int)(1.6f * ps)), rgb565(30, 42, 58), 245);
        drawLineBlend(fb, W, H, px + dir * 1.2f * ps, hdY + 0.8f * ps, px + dir * 3.0f * ps, hdY + 1.1f * ps, rgb565(42, 46, 54), 0.95f, 1.0f);
    } else {
        fillUpperSemiCircle(fb, W, H, px, hdY - 1.0f * ps, 3.2f * ps, hairC, 1.0f);
        if (idx == 1) {
            fillRectBlend(fb, W, H, (int)(px - dir * 2.5f * ps - 1.1f * ps), (int)(hdY - 1.2f * ps), max(2, (int)(2.2f * ps)), max(3, (int)(4.4f * ps)), hairC, 255);
        }
        fillCircleBlend(fb, W, H, px + dir * 1.4f * ps, hdY + 0.2f * ps, fmaxf(0.55f, 0.52f * ps), rgb565(32, 26, 24), 0.95f);
    }

    // 5. Front arm & hand (cheerful waving/saluting during greeting & sendoff, natural swing while walking!)
    float fHandX, fHandY;
    if (waving) {
        float wv = sinf(hl.greetAnimT * 8.5f + idx * 1.1f) * 2.2f * ps;
        fHandX = px + dir * (3.6f * ps) + wv * 0.5f;
        fHandY = shY - 5.2f * ps + fabsf(wv) * 0.45f;
    } else {
        fHandX = px - dir * 0.6f * ps - armSw;
        fHandY = py - 8.5f * ps - bob - fabsf(armSw) * 0.20f;
    }
    drawLineBlend(fb, W, H, px - dir * 0.9f * ps, shY, fHandX, fHandY, coatC, 1.0f, armW);
    fillCircleBlend(fb, W, H, fHandX, fHandY, handR, skinC, 1.0f);

    // 6. Floating cheerful greeting hearts / sparkles during Pilot <-> Family greeting & post-ride celebration!
    if ((hl.phase == 3 || (hl.phase == 9 && hl.famWaving)) && (isPilot || idx == 2)) {
        float cyc = fmodf(hl.greetAnimT * 0.85f + (isPilot ? 0.0f : 0.45f), 1.0f);
        float fx = px + dir * 2.5f * ps + sinf(cyc * 6.283f) * 2.4f * ps;
        float fy = hdY - 6.0f * ps - cyc * 14.0f * ps;
        float a = sinf(cyc * 3.14159f) * 0.92f;
        uint16_t spCol = isPilot ? rgb565(255, 224, 92) : rgb565(255, 118, 164);
        fillCircleBlend(fb, W, H, fx - 1.1f * ps, fy, 1.25f * ps, spCol, a);
        fillCircleBlend(fb, W, H, fx + 1.1f * ps, fy, 1.25f * ps, spCol, a);
        fillCircleBlend(fb, W, H, fx, fy + 1.0f * ps, 1.15f * ps, spCol, a);
    }
}

// =========================================================================
// SERENE DRIFTING AIRSHIP / BLIMP (飛行船) & RARE HALLOWEEN FLYING WITCH!
// =========================================================================
void NatureScene::spawnAirship() {
    if (airship.alive) return;
    bool fromLeft = (frand() < 0.5f);
    airship.alive = true;
    airship.direction = fromLeft ? 1 : -1;
    airship.x = fromLeft ? -95.0f * S : (float)W + 95.0f * S;
    airship.baseY = frand(H * 0.14f, H * 0.27f);
    airship.y = airship.baseY;
    airship.speed = frand(17.0f, 25.0f) * S; // Calm, stately majestic drift across the sky!
    airship.bobPhase = frand(0.0f, 6.283f);
    airship.propPhase = 0.0f;
    airship.colorIdx = (uint8_t)(esp_random() % 3);
}

void NatureScene::drawAirship(uint16_t* fb, bool isNight) {
    if (!airship.alive) return;
    float d = (float)airship.direction;
    float cx = airship.x, cy = airship.y;
    float s = 1.12f * S;

    static const uint16_t BODY_HI[3]  = { rgb565(244, 248, 254), rgb565(250, 242, 224), rgb565(234, 242, 250) };
    static const uint16_t BODY_LO[3]  = { rgb565(178, 198, 220), rgb565(212, 192, 162), rgb565(168, 186, 208) };
    static const uint16_t STRIPE_C[3] = { rgb565(46, 134, 218),  rgb565(216, 62, 58),   rgb565(238, 178, 52) };
    float dim = isNight ? 0.54f : (nightBlend * 0.54f);
    uint16_t topC   = lerp565(BODY_HI[airship.colorIdx % 3], rgb565(52, 62, 84), dim);
    uint16_t botC   = lerp565(BODY_LO[airship.colorIdx % 3], rgb565(30, 38, 56), dim);
    uint16_t strC   = lerp565(STRIPE_C[airship.colorIdx % 3], rgb565(74, 82, 108), dim * 0.85f);
    uint16_t gondC  = lerp565(rgb565(78, 88, 104), rgb565(26, 32, 46), dim);
    uint16_t winC   = (isNight || nightBlend > 0.30f) ? rgb565(255, 228, 124) : rgb565(152, 214, 244);

    // 1. Upper, lower & side tail stabilizer fins at rear of envelope
    float tailX = cx - d * 24.5f * s;
    float ufX[4] = { tailX + d * 7.5f * s, tailX - d * 4.5f * s, tailX - d * 6.5f * s, tailX + d * 2.0f * s };
    float ufY[4] = { cy - 6.5f * s, cy - 15.0f * s, cy - 13.8f * s, cy - 3.5f * s };
    fillPolygonBlend(fb, W, H, ufX, ufY, 4, strC, 0.98f);
    float lfX[4] = { tailX + d * 7.5f * s, tailX - d * 4.5f * s, tailX - d * 6.5f * s, tailX + d * 2.0f * s };
    float lfY[4] = { cy + 6.5f * s, cy + 14.5f * s, cy + 13.4f * s, cy + 3.5f * s };
    fillPolygonBlend(fb, W, H, lfX, lfY, 4, lerp565(strC, rgb565(20, 26, 38), 0.28f), 0.98f);

    // 2. Underside passenger gondola cabin + tiny spinning rear prop + glowing night windows!
    float gx = cx + d * 2.0f * s, gy = cy + 13.8f * s;
    drawLineBlend(fb, W, H, gx - 5.5f * s, cy + 9.2f * s, gx - 4.2f * s, gy - 1.5f * s, gondC, 0.9f, 1.0f);
    drawLineBlend(fb, W, H, gx + 5.5f * s, cy + 9.2f * s, gx + 4.2f * s, gy - 1.5f * s, gondC, 0.9f, 1.0f);
    fillEllipseRot(fb, W, H, gx, gy, 8.8f * s, 3.0f * s, 0.0f, gondC, 0.98f);
    for (int w = -2; w <= 2; ++w) {
        fillRectBlend(fb, W, H, (int)(gx + w * 2.4f * s - 0.8f * s), (int)(gy - 1.2f * s), max(1, (int)(1.5f * s)), max(1, (int)(1.6f * s)), winC, 240);
    }
    // Tiny spinning rear gondola prop
    float pSpin = fabsf(fastSin(airship.propPhase)) * 3.0f * s;
    drawLineBlend(fb, W, H, gx - d * 9.2f * s, gy - pSpin, gx - d * 9.2f * s, gy + pSpin, rgb565(210, 220, 232), 0.75f, 1.0f);

    // 3. Plump 3D-shaded aerodynamic gas envelope + sunlit top highlight + classic racing band!
    fillEllipseRot(fb, W, H, cx, cy, 31.0f * s, 11.8f * s, 0.0f, botC, 1.0f);
    fillEllipseRot(fb, W, H, cx, cy - 2.2f * s, 29.2f * s, 8.6f * s, 0.0f, topC, 0.96f);
    // Sunlit upper specular sheen
    fillEllipseRot(fb, W, H, cx + d * 3.0f * s, cy - 6.6f * s, 18.5f * s, 2.5f * s, 0.0f, rgb565(254, 255, 255), isNight ? 0.14f : 0.36f);
    // Horizontal decorative livery stripe + mid-fin
    drawLineBlend(fb, W, H, cx - 28.5f * s, cy + 0.6f * s, cx + 28.5f * s, cy + 0.6f * s, strC, 0.96f, fmaxf(1.8f, 2.8f * s));
    drawLineBlend(fb, W, H, tailX + d * 4.0f * s, cy + 0.6f * s, tailX - d * 7.0f * s, cy + 0.6f * s, strC, 0.98f, fmaxf(1.5f, 2.2f * s));
    // Nose cone cap
    fillCircleBlend(fb, W, H, cx + d * 30.2f * s, cy, 2.2f * s, strC, 0.98f);

    // Subtle blinking red belly navigation beacon at dusk/night
    if (sinf(airship.bobPhase * 3.4f) > 0.45f) {
        fillGlowAdd(fb, W, H, gx, gy + 3.2f * s, 5.2f * s, 255, 68, 68, isNight ? 0.78f : 0.35f);
        fillCircleBlend(fb, W, H, gx, gy + 3.2f * s, 1.2f * s, rgb565(255, 132, 132), 1.0f);
    }
}

void NatureScene::spawnHalloweenWitch() {
    if (witch.active) return;
    bool fromLeft = (frand() < 0.5f);
    witch = WitchEnt{};
    witch.active = true;
    witch.dir = fromLeft ? 1 : -1;
    witch.x = fromLeft ? -72.0f * S : (float)W + 72.0f * S;
    witch.baseY = frand(H * 0.16f, H * 0.30f);
    witch.y = witch.baseY;
    witch.speed = frand(74.0f, 94.0f) * S;
    witch.wavePhase = frand(0.0f, 6.283f);
    witch.cooldown = 1500.0f; // 25-minute rare Halloween cooldown
    if (sound) sound->triggerSfx(SFX_WIND_CHIME, 0.58f);
}

void NatureScene::drawHalloweenWitch(uint16_t* fb) {
    if (!witch.active) return;
    float d = (float)witch.dir;
    float cx = witch.x, cy = witch.y;
    float s = 1.25f * S;
    float pitch = cosf(witch.wavePhase) * 0.16f * d;

    // 1. Glittering violet / gold / starlight magic dust trail behind the broom!
    static const uint8_t SP_R[3] = { 218, 255, 186 };
    static const uint8_t SP_G[3] = { 112, 224, 152 };
    static const uint8_t SP_B[3] = { 255,  88, 255 };
    static const uint16_t SP_C[3]= { rgb565(228, 132, 255), rgb565(255, 232, 108), rgb565(212, 186, 255) };
    for (int i = 0; i < 20; ++i) {
        const auto& sp = witch.sparkles[i];
        if (!sp.active) continue;
        float life = 1.0f - sp.age / fmaxf(0.1f, sp.maxAge);
        float tw = 0.55f + 0.45f * fastSin(sp.age * 16.0f + i);
        fillGlowAdd(fb, W, H, sp.x, sp.y, (3.2f + 2.0f * life) * S, SP_R[sp.colIdx % 3], SP_G[sp.colIdx % 3], SP_B[sp.colIdx % 3], life * tw * 0.65f);
        fillCircleBlend(fb, W, H, sp.x, sp.y, fmaxf(0.8f, 1.3f * life * S), SP_C[sp.colIdx % 3], life * 0.92f);
    }

    uint16_t cloakC = rgb565(26, 18, 42);
    uint16_t trimC  = rgb565(132, 64, 198);
    uint16_t woodC  = rgb565(128, 76, 36);
    uint16_t strawC = rgb565(204, 158, 72);
    uint16_t goldC  = rgb565(252, 212, 72);
    uint16_t skinC  = rgb565(238, 216, 204);

    // 2. Wooden flying broomstick + swept golden straw bristles!
    float bx0 = cx - d * 22.0f * s, by0 = cy + 4.8f * s - pitch * 14.0f * s;
    float bx1 = cx + d * 18.0f * s, by1 = cy + 2.0f * s + pitch * 14.0f * s;
    drawLineBlend(fb, W, H, bx0, by0, bx1, by1, woodC, 1.0f, fmaxf(1.6f, 2.2f * s));
    float brX[3] = { bx0 + d * 3.5f * s, bx0 - d * 9.5f * s, bx0 - d * 8.0f * s };
    float brY[3] = { by0, by0 - 4.2f * s, by0 + 5.0f * s };
    fillPolygonBlend(fb, W, H, brX, brY, 3, strawC, 0.98f);
    drawLineBlend(fb, W, H, bx0 + d * 2.5f * s, by0 - 1.5f * s, bx0 + d * 2.5f * s, by0 + 1.8f * s, goldC, 0.95f, fmaxf(1.2f, 1.5f * s));

    // 3. Cute tiny Black Cat perched on the rear broomstick with glowing golden eyes!
    float catX = cx - d * 12.2f * s, catY = cy + 1.2f * s - pitch * 7.0f * s;
    fillEllipseRot(fb, W, H, catX, catY, 2.6f * s, 2.0f * s, 0.0f, rgb565(18, 16, 24), 1.0f);
    fillCircleBlend(fb, W, H, catX + d * 1.6f * s, catY - 2.2f * s, 1.9f * s, rgb565(18, 16, 24), 1.0f);
    drawLineBlend(fb, W, H, catX - d * 2.2f * s, catY, catX - d * 5.0f * s, catY - 3.6f * s + sinf(witch.wavePhase * 2.4f) * 1.5f * s, rgb565(18, 16, 24), 1.0f, fmaxf(1.0f, 1.2f * s));
    fillCircleBlend(fb, W, H, catX + d * 2.3f * s, catY - 2.4f * s, fmaxf(0.65f, 0.65f * s), goldC, 1.0f);

    // 4. Witch leaning forward on broom: fluttering dark violet cloak, hands gripping stick, iconic pointed hat!
    float flutter = sinf(witch.wavePhase * 3.8f) * 2.6f * s;
    float clX[4] = { cx + d * 2.5f * s, cx - d * 12.5f * s, cx - d * 15.5f * s, cx + d * 1.0f * s };
    float clY[4] = { cy - 7.5f * s, cy - 3.5f * s + flutter, cy + 4.5f * s + flutter, cy + 4.2f * s };
    fillPolygonBlend(fb, W, H, clX, clY, 4, cloakC, 0.98f);
    drawLineBlend(fb, W, H, cx - d * 12.5f * s, cy - 3.5f * s + flutter, cx - d * 15.5f * s, cy + 4.5f * s + flutter, trimC, 0.85f, fmaxf(1.1f, 1.3f * s));
    // Torso & forward-reaching arm holding broomstick
    fillEllipseRot(fb, W, H, cx + d * 1.5f * s, cy - 3.0f * s, 3.6f * s, 5.2f * s, d * 0.25f, cloakC, 1.0f);
    drawLineBlend(fb, W, H, cx + d * 2.5f * s, cy - 5.2f * s, cx + d * 9.5f * s, cy + 1.8f * s, cloakC, 1.0f, fmaxf(1.5f, 1.9f * s));
    fillCircleBlend(fb, W, H, cx + d * 9.8f * s, cy + 2.0f * s, 1.2f * s, skinC, 1.0f);
    // Head + Pointed Witch Hat with wide brim & golden buckle!
    float hx = cx + d * 4.2f * s, hy = cy - 9.8f * s;
    fillCircleBlend(fb, W, H, hx, hy, 2.8f * s, skinC, 0.98f);
    drawLineBlend(fb, W, H, hx - d * 6.5f * s, hy - 1.8f * s, hx + d * 6.5f * s, hy - 2.6f * s, cloakC, 1.0f, fmaxf(1.8f, 2.2f * s));
    float htX[3] = { hx - d * 3.8f * s, hx - d * 2.2f * s, hx + d * 3.4f * s };
    float htY[3] = { hy - 2.2f * s, hy - 13.0f * s, hy - 2.4f * s };
    fillPolygonBlend(fb, W, H, htX, htY, 3, cloakC, 1.0f);
    drawLineBlend(fb, W, H, hx - d * 3.2f * s, hy - 3.2f * s, hx + d * 3.0f * s, hy - 3.4f * s, trimC, 0.96f, fmaxf(1.2f, 1.5f * s));
    fillRectBlend(fb, W, H, (int)(hx + d * 0.4f * s - 0.8f * s), (int)(hy - 4.1f * s), max(2, (int)(1.8f * s)), max(2, (int)(1.6f * s)), goldC, 250);
}

void NatureScene::drawBats(uint16_t* fb) {
    // Authentic Japanese Pipistrelle Bat silhouettes with articulated scalloped membrane wings & pointed ears!
    uint16_t bodyC = lerp565(rgb565(34, 26, 36), rgb565(26, 22, 34), nightBlend * 0.65f);
    uint16_t wingC = lerp565(rgb565(22, 18, 28), rgb565(18, 15, 26), nightBlend * 0.65f);
    uint16_t rimC  = lerp565(rgb565(64, 54, 76), rgb565(52, 46, 72), nightBlend * 0.65f);

    for (const auto& b : bats) {
        if (!b.alive) continue;
        float cx = b.x, cy = b.y, s = b.scale;
        float flap = sinf(b.wingPhase);
        float flex = cosf(b.wingPhase);
        float bob  = -flap * 1.6f * s;
        float by   = cy + bob;
        float d    = (float)b.dir;

        // Articulated left & right scalloped membrane wings (shoulder -> raised wrist crest -> pointed wingtip + finger lobes!)
        for (int side = -1; side <= 1; side += 2) {
            float sd = (float)side;
            float spanMul = (side == b.dir) ? 0.92f : 1.08f;
            float shX = cx + sd * 1.6f * s;
            float shY = by - 0.3f * s;
            float wrX = cx + sd * (5.8f * spanMul) * s;
            float wrY = by + (flap * 4.4f - 2.2f) * s;
            float tipX = cx + sd * ((11.2f - fabsf(flap) * 1.8f) * spanMul) * s;
            float tipY = by + (flap * 7.8f + flex * 1.4f - 0.8f) * s;
            float midX = cx + sd * (7.2f * spanMul) * s;
            float midY = by + (flap * 3.8f + 2.4f) * s;
            float inX  = cx + sd * (3.2f * spanMul) * s;
            float inY  = by + (flap * 1.4f + 2.2f) * s;

            float w1x[4] = { shX, wrX, midX, inX };
            float w1y[4] = { shY, wrY, midY, inY };
            fillPolygonBlend(fb, W, H, w1x, w1y, 4, wingC, 0.96f);
            float w2x[3] = { wrX, tipX, midX };
            float w2y[3] = { wrY, tipY, midY };
            fillPolygonBlend(fb, W, H, w2x, w2y, 3, wingC, 0.96f);
            drawLineBlend(fb, W, H, shX, shY, wrX, wrY, rimC, 0.65f, fmaxf(0.9f, 1.0f * s));
            drawLineBlend(fb, W, H, wrX, wrY, tipX, tipY, rimC, 0.55f, fmaxf(0.85f, 0.95f * s));
        }

        // Compact furry bat body + head + twin pointed triangular ears!
        fillEllipseRot(fb, W, H, cx, by + 0.5f * s, 2.2f * s, 2.8f * s, d * 0.14f, bodyC, 1.0f);
        fillCircleBlend(fb, W, H, cx + d * 0.6f * s, by - 1.8f * s, 1.7f * s, bodyC, 1.0f);
        float e1x[3] = { cx + d * 0.1f * s - 1.2f * s, cx + d * 0.1f * s - 1.6f * s, cx + d * 0.1f * s - 0.1f * s };
        float e1y[3] = { by - 2.6f * s, by - 4.7f * s, by - 3.0f * s };
        float e2x[3] = { cx + d * 0.9f * s + 0.2f * s, cx + d * 0.9f * s + 1.5f * s, cx + d * 0.9f * s + 1.2f * s };
        float e2y[3] = { by - 3.0f * s, by - 4.7f * s, by - 2.6f * s };
        fillPolygonBlend(fb, W, H, e1x, e1y, 3, bodyC, 1.0f);
        fillPolygonBlend(fb, W, H, e2x, e2y, 3, bodyC, 1.0f);
    }
}

// =========================================================================
// DRAWING: CUTE BOO/TERESA-STYLE SHY NIGHT GHOST ("かわいい夜のおばけ")
// =========================================================================
void NatureScene::drawCuteGhost(uint16_t* fb) {
    if (!cuteGhost.active || cuteGhost.alpha <= 0.02f) return;
    const auto& g = cuteGhost;
    float cx = g.x, cy = g.y;
    float gs = 1.38f * S;
    float d  = (float)g.dir;
    float a  = constrain(g.alpha, 0.0f, 1.0f);
    float sb = constrain(g.shyBlend, 0.0f, 1.0f);

    // 1. Soft ethereal moonlit halo aura around the cute ghost
    fillGlowAdd(fb, W, H, cx, cy, 26.0f * gs, 185, 224, 255, 0.30f * a);
    fillGlowAdd(fb, W, H, cx, cy, 15.0f * gs, 238, 246, 255, 0.28f * a);

    // 2. Tiny trailing spirit wisps / sparkles
    for (int k = 0; k < 3; ++k) {
        float wOff = (14.0f + k * 7.5f) * gs;
        float wx = cx - d * wOff + sinf(g.bobPhase * 1.4f + k * 1.9f) * 2.5f * gs;
        float wy = cy + 2.0f * gs + cosf(g.bobPhase * 1.6f + k * 2.2f) * 3.8f * gs;
        float wr = (2.1f - k * 0.45f) * gs;
        fillCircleBlend(fb, W, H, wx, wy, wr, rgb565(214, 238, 255), a * (0.55f - k * 0.14f));
    }

    // 3. Plump Boo/Teresa-style round pearly-white ghost body + cute tapered floating wisp tail!
    uint16_t bodyC  = rgb565(246, 250, 255);
    uint16_t shadeC = rgb565(202, 218, 240);
    uint16_t cheekC = rgb565(255, 134, 166);
    float tailWag = sinf(g.bobPhase * 2.1f) * 2.2f * gs;
    // Cute curved back wisp tail
    float tx[3] = { cx - d * 5.5f * gs, cx - d * 15.2f * gs, cx - d * 4.0f * gs };
    float ty[3] = { cy - 2.0f * gs, cy + 4.5f * gs + tailWag, cy + 8.5f * gs };
    fillPolygonBlend(fb, W, H, tx, ty, 3, shadeC, a * 0.90f);
    // Soft shaded lower belly rim + plump bright pearly orb
    fillCircleBlend(fb, W, H, cx - d * 0.8f * gs, cy + 1.1f * gs, 11.4f * gs, shadeC, a * 0.92f);
    fillCircleBlend(fb, W, H, cx, cy, 10.9f * gs, bodyC, a * 0.96f);
    // Soft top-left moonlit sheen
    fillEllipseRot(fb, W, H, cx - 3.2f * gs, cy - 5.2f * gs, 3.8f * gs, 2.0f * gs, -0.45f, rgb565(255, 255, 255), a * 0.65f);

    // 4. Expressive Boo face (when peeking: bright oval eyes with sparkles + cute playful grin & pink tongue!)
    float faceX = cx + d * 3.0f * gs;
    float faceY = cy - 0.8f * gs;
    if (sb < 0.82f) {
        float vis = (1.0f - sb) * a;
        // Twin expressive vertical oval dark eyes + white catchlights
        fillEllipseRot(fb, W, H, faceX - 2.4f * gs, faceY - 2.0f * gs, 1.35f * gs, 2.25f * gs, 0.0f, rgb565(24, 28, 42), vis);
        fillEllipseRot(fb, W, H, faceX + 2.4f * gs, faceY - 2.0f * gs, 1.35f * gs, 2.25f * gs, 0.0f, rgb565(24, 28, 42), vis);
        fillCircleBlend(fb, W, H, faceX - 2.7f * gs, faceY - 2.8f * gs, fmaxf(0.65f, 0.68f * gs), rgb565(255, 255, 255), vis);
        fillCircleBlend(fb, W, H, faceX + 2.1f * gs, faceY - 2.8f * gs, fmaxf(0.65f, 0.68f * gs), rgb565(255, 255, 255), vis);
        // Cute playful open smile + tiny rosy sticking-out tongue!
        float gig = sinf(g.gigglePhase) * 0.45f * gs;
        fillEllipseRot(fb, W, H, faceX, faceY + 2.5f * gs, 3.4f * gs, 2.1f * gs + fabsf(gig) * 0.35f, 0.0f, rgb565(136, 46, 74), vis * 0.92f);
        fillEllipseRot(fb, W, H, faceX + d * 0.4f * gs, faceY + 3.8f * gs + gig * 0.3f, 1.85f * gs, 1.35f * gs, 0.0f, rgb565(255, 118, 152), vis);
    }
    // Rosy blushing cheeks (blush EXTRA bright & warm when shyly covering eyes!)
    float blushA = a * (0.48f + sb * 0.42f);
    fillEllipseRot(fb, W, H, faceX - 5.0f * gs, faceY + 0.8f * gs, 2.2f * gs, 1.25f * gs, 0.0f, cheekC, blushA);
    fillEllipseRot(fb, W, H, faceX + 4.8f * gs, faceY + 0.8f * gs, 2.2f * gs, 1.25f * gs, 0.0f, cheekC, blushA);

    // 5. Cute stubby little Boo arms — playfully out to sides when peeking, raised right over eyes when shy!
    float armWag = sinf(g.bobPhase * 1.8f) * 1.1f * gs;
    // Left stubby hand
    float lOpenX = cx - 9.2f * gs, lOpenY = cy + 1.4f * gs + armWag;
    float lShyX  = faceX - 2.3f * gs, lShyY  = faceY - 1.5f * gs;
    float lx = lOpenX + (lShyX - lOpenX) * sb;
    float ly = lOpenY + (lShyY - lOpenY) * sb;
    // Right stubby hand
    float rOpenX = cx + 9.2f * gs, rOpenY = cy + 1.4f * gs - armWag;
    float rShyX  = faceX + 2.3f * gs, rShyY  = faceY - 1.5f * gs;
    float rx = rOpenX + (rShyX - rOpenX) * sb;
    float ry = rOpenY + (rShyY - rOpenY) * sb;

    fillEllipseRot(fb, W, H, lx, ly, 3.2f * gs, 2.3f * gs, -0.35f + sb * 0.6f, bodyC, a * 0.98f);
    fillEllipseRot(fb, W, H, rx, ry, 3.2f * gs, 2.3f * gs,  0.35f - sb * 0.6f, bodyC, a * 0.98f);
    // Subtle soft shading outline under raised shy hands so the "covering eyes" pose reads crystal clear!
    if (sb > 0.35f) {
        drawLineBlend(fb, W, H, lx - 1.5f * gs, ly + 1.6f * gs, lx + 1.5f * gs, ly + 1.2f * gs, shadeC, sb * a * 0.85f, fmaxf(1.0f, 1.2f * S));
        drawLineBlend(fb, W, H, rx - 1.5f * gs, ry + 1.2f * gs, rx + 1.5f * gs, ry + 1.6f * gs, shadeC, sb * a * 0.85f, fmaxf(1.0f, 1.2f * S));
    }
}

// =========================================================================
// DRAWING: FEED PELLETS (Golden Pond Feed & Meadow Bird/Chicken Seeds!)
// =========================================================================
void NatureScene::drawFeedPellets(uint16_t* fb) {
    if (!feedEvent.active) return;
    uint16_t seedC = lerp565(rgb565(246, 204, 88), rgb565(132, 108, 52), nightBlend * 0.65f);
    uint16_t rimC  = lerp565(rgb565(198, 146, 44), rgb565(88, 66, 28), nightBlend * 0.65f);
    uint16_t ringC = lerp565(rgb565(214, 238, 252), rgb565(108, 134, 168), nightBlend * 0.70f);
    for (int i = 0; i < 14; ++i) {
        const auto& fp = feedEvent.pellets[i];
        if (!fp.active) continue;
        if (fp.landed && fp.inWater) {
            // Subtle floating water ring around each floating pond feed pellet!
            float pulse = 2.4f + sinf(pond.ripplePhase * 3.2f + i) * 0.7f;
            float rxR = pulse * S, ryR = pulse * 0.42f * S;
            for (int seg = 0; seg < 8; ++seg) {
                float a0 = (float)seg * 0.785398f, a1 = (float)(seg + 1) * 0.785398f;
                drawLineBlend(fb, W, H, fp.x + cosf(a0) * rxR, fp.y + 0.4f * S + sinf(a0) * ryR,
                              fp.x + cosf(a1) * rxR, fp.y + 0.4f * S + sinf(a1) * ryR, ringC, 0.42f, 1.0f);
            }
        }
        fillCircleBlend(fb, W, H, fp.x, fp.y, fmaxf(1.4f, 1.75f * S), rimC, 0.96f);
        fillCircleBlend(fb, W, H, fp.x - 0.3f * S, fp.y - 0.3f * S, fmaxf(1.0f, 1.25f * S), seedC, 1.0f);
    }
}

// =========================================================================
// DRAWING: SEASONAL BUG-CATCHING PROPS (Bug Net, Bug Cage & Night Flashlight!)
// =========================================================================
void NatureScene::drawBugCatchProps(uint16_t* fb) {
    if (!bugCatch.active) return;
    const ResidentEnt* catcher = nullptr;
    for (const auto& r : house.residents) {
        if (r.alive && r.isVisible && r.action == RES_ACT_BUG_CATCH) { catcher = &r; break; }
    }
    if (!catcher) return;

    float sc = catcher->scale;
    float dir = (catcher->faceDir >= 0.0f) ? 1.0f : -1.0f;
    float shX = catcher->x + dir * 1.2f * sc;
    float shY = catcher->y - 15.2f * sc;

    // 1. Summer Night Flashlight Beam (懐中電灯) illuminating the tree trunk & beetle/stag!
    if (bugCatch.isNightTreeMode && catcher->state >= 3 && catcher->state <= 4) {
        float flX = shX + dir * 4.2f * sc;
        float flY = shY + 2.8f * sc;
        float aimX = bugCatch.bugX;
        float aimY = bugCatch.bugY;
        // Soft layered warm golden flashlight cone!
        for (int k = 1; k <= 5; ++k) {
            float u = (float)k / 5.0f;
            float bx = flX + (aimX - flX) * u;
            float by = flY + (aimY - flY) * u;
            float rad = (3.5f + u * 16.0f) * S;
            fillGlowAdd(fb, W, H, bx, by, rad, 255, 236, 152, 0.20f * (1.15f - u * 0.45f));
        }
        // Small silver flashlight cylinder in hand
        drawLineBlend(fb, W, H, flX - dir * 1.8f * sc, flY + 0.5f * sc, flX + dir * 2.2f * sc, flY - 0.8f * sc, rgb565(198, 206, 218), 0.98f, fmaxf(1.8f, 2.2f * sc));
    }

    // 2. Small Green-Lid Bug Cage (虫かご) carried cleanly at side (with caught beetle visible inside!)
    float cageX = catcher->x - dir * 4.8f * sc;
    float cageY = catcher->y - 9.2f * sc;
    uint16_t lidC   = lerp565(rgb565(54, 178, 92), rgb565(24, 82, 46), nightBlend * 0.65f);
    uint16_t glassC = lerp565(rgb565(212, 240, 248), rgb565(96, 126, 148), nightBlend * 0.65f);
    fillRectBlend(fb, W, H, (int)(cageX - 3.2f * sc), (int)(cageY - 2.4f * sc), max(4, (int)(6.4f * sc)), max(4, (int)(5.2f * sc)), glassC, 195);
    fillRectBlend(fb, W, H, (int)(cageX - 3.5f * sc), (int)(cageY - 4.0f * sc), max(5, (int)(7.0f * sc)), max(2, (int)(2.0f * sc)), lidC, 245);
    drawLineBlend(fb, W, H, cageX - 3.2f * sc, cageY + 2.6f * sc, cageX + 3.2f * sc, cageY + 2.6f * sc, lidC, 0.95f, fmaxf(1.1f, 1.3f * sc));
    if (bugCatch.caughtSuccess && bugCatch.isNightTreeMode) {
        // Tiny proud beetle/stag silhouette safely inside the bug cage!
        fillEllipseRot(fb, W, H, cageX, cageY + 0.6f * sc, 1.8f * sc, 1.2f * sc, 0.0f, rgb565(56, 30, 18), 0.96f);
    }

    // 3. Wooden-Handle Green-Mesh Bug Net (虫取り網) anchored directly to Child's hand!
    float poleAng = -1.05f; // Resting diagonally upright while walking
    if (catcher->state == 4) {
        if (bugCatch.stage == 1) {
            // Aiming / creeping carefully: raised slightly back ready to swing!
            poleAng = -1.45f + sinf(bugCatch.timer * 3.5f) * 0.08f;
        } else if (bugCatch.stage == 2) {
            // Smooth brisk overhead-to-forward swing arc!
            float ease = bugCatch.swingProg * bugCatch.swingProg * (3.0f - 2.0f * bugCatch.swingProg);
            poleAng = -1.55f + ease * 1.65f;
        } else if (bugCatch.stage == 3) {
            // Victory raise!
            poleAng = -1.25f + sinf(bugCatch.timer * 8.0f) * 0.14f;
        }
    }
    float handX = shX + dir * 4.2f * sc;
    float handY = shY + 1.8f * sc;
    float poleLen = 22.0f * sc;
    float tipX = handX + dir * cosf(poleAng) * poleLen;
    float tipY = handY + sinf(poleAng) * poleLen;
    uint16_t woodC = lerp565(rgb565(184, 134, 72), rgb565(82, 62, 36), nightBlend * 0.65f);
    uint16_t netC  = lerp565(rgb565(146, 232, 168), rgb565(68, 124, 92), nightBlend * 0.62f);
    uint16_t hoopC = lerp565(rgb565(66, 178, 96), rgb565(32, 92, 54), nightBlend * 0.65f);
    // Wooden handle extending slightly behind hand
    drawLineBlend(fb, W, H, handX - dir * cosf(poleAng) * 4.0f * sc, handY - sinf(poleAng) * 4.0f * sc,
                  tipX, tipY, woodC, 0.98f, fmaxf(1.5f, 1.85f * sc));
    // Translucent billowing green mesh bag + circular rim hoop!
    float bagDx = -dir * 3.8f * sc;
    float bagDy = 4.6f * sc;
    float nx[3] = { tipX - 3.6f * sc, tipX + 3.6f * sc, tipX + bagDx };
    float ny[3] = { tipY - 1.2f * sc, tipY + 1.2f * sc, tipY + bagDy };
    fillPolygonBlend(fb, W, H, nx, ny, 3, netC, 0.56f);
    for (int seg = 0; seg < 10; ++seg) {
        float a0 = (float)seg * 0.6283185f, a1 = (float)(seg + 1) * 0.6283185f;
        drawLineBlend(fb, W, H, tipX + cosf(a0) * 4.2f * sc, tipY + sinf(a0) * 2.4f * sc,
                      tipX + cosf(a1) * 4.2f * sc, tipY + sinf(a1) * 2.4f * sc, hoopC, 0.96f, fmaxf(1.2f, 1.4f * sc));
    }
}
