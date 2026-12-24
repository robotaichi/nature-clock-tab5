#include "nature_scene.h"
#include "gfx_utils.h"
#include <algorithm>
#include <math.h>

using namespace gfx;

struct ZodiacDef {
    const char* name;
    int starCount;
    int8_t stars[8][2];
    int lineCount;
    int8_t lines[6][2];
};

static const ZodiacDef ZODIAC_DATA[12] = {
    { "Aries",       4, {{0,0},{20,-5},{40,5},{50,15}},                             3, {{0,1},{1,2},{2,3}} },
    { "Taurus",      5, {{0,0},{10,10},{20,5},{40,20},{40,-10}},                    4, {{0,1},{1,2},{2,3},{2,4}} },
    { "Gemini",      5, {{0,0},{10,0},{0,40},{10,40},{5,20}},                       4, {{0,2},{1,3},{0,1},{2,3}} },
    { "Cancer",      5, {{0,0},{10,10},{10,-10},{20,0},{30,0}},                     4, {{0,3},{1,3},{2,3},{3,4}} },
    { "Leo",         6, {{0,0},{10,-10},{20,-10},{30,0},{25,15},{50,20}},           5, {{0,1},{1,2},{2,3},{3,4},{3,5}} },
    { "Virgo",       6, {{0,0},{10,10},{20,0},{30,10},{40,0},{30,20}},              5, {{0,1},{1,2},{2,3},{3,4},{2,5}} },
    { "Libra",       4, {{0,0},{20,-10},{40,0},{20,10}},                            4, {{0,1},{1,2},{1,3},{3,0}} },
    { "Scorpio",     6, {{0,0},{10,-5},{20,0},{20,20},{10,30},{30,30}},             5, {{0,1},{1,2},{2,3},{3,4},{4,5}} },
    { "Sagittarius", 6, {{0,0},{10,0},{20,-10},{20,10},{30,0},{40,0}},              5, {{0,1},{1,2},{1,3},{1,4},{4,5}} },
    { "Capricorn",   4, {{0,0},{20,-10},{40,0},{20,10}},                            4, {{0,1},{1,2},{2,3},{3,0}} },
    { "Aquarius",    8, {{0,0},{10,5},{20,0},{30,5},{40,0},{10,15},{20,10},{30,15}},6, {{0,1},{1,2},{2,3},{3,4},{5,6},{6,7}} },
    { "Pisces",      5, {{0,0},{10,10},{20,0},{30,10},{15,5}},                      2, {{0,4},{4,3}} }
};

static int getZodiacIndex(int m, int d) {
    if ((m==3 && d>=21) || (m==4 && d<=19)) return 0;
    if ((m==4 && d>=20) || (m==5 && d<=20)) return 1;
    if ((m==5 && d>=21) || (m==6 && d<=21)) return 2;
    if ((m==6 && d>=22) || (m==7 && d<=22)) return 3;
    if ((m==7 && d>=23) || (m==8 && d<=22)) return 4;
    if ((m==8 && d>=23) || (m==9 && d<=22)) return 5;
    if ((m==9 && d>=23) || (m==10 && d<=23)) return 6;
    if ((m==10 && d>=24) || (m==11 && d<=22)) return 7;
    if ((m==11 && d>=23) || (m==12 && d<=21)) return 8;
    if ((m==12 && d>=22) || (m==1 && d<=19)) return 9;
    if ((m==1 && d>=20) || (m==2 && d<=18)) return 10;
    return 11;
}

SeasonType NatureScene::computeSeasonFromDate(int m, bool southern) {
    SeasonType s;
    if (m >= 3 && m <= 5)       s = SEASON_SPRING;
    else if (m >= 6 && m <= 8)  s = SEASON_SUMMER;
    else if (m >= 9 && m <= 11) s = SEASON_AUTUMN;
    else                        s = SEASON_WINTER;
    if (southern) {
        if (s == SEASON_SPRING) return SEASON_AUTUMN;
        if (s == SEASON_SUMMER) return SEASON_WINTER;
        if (s == SEASON_AUTUMN) return SEASON_SPRING;
        return SEASON_SUMMER;
    }
    return s;
}

float NatureScene::frand(float a, float b) {
    return a + (b - a) * ((float)esp_random() / (float)UINT32_MAX);
}

void NatureScene::init(int w, int h) {
    W = w;
    H = h;
    S = (float)W / 1280.0f;
    for (int i = 0; i < 1024; ++i) {
        sinLut[i] = sinf((float)i * (6.2831853f / 1024.0f));
    }
    precomputeTerrain();
    precomputeTree(W * 0.90f, H * 0.60f, 1.55f * S);

    stars.clear();
    stars.reserve(150);
    for (int i = 0; i < 150; ++i) {
        bool bright = frand() < 0.06f;
        StarEnt s;
        s.ix = frand(0, (float)W);
        s.iy = frand(0, H * 0.75f);
        s.isBright = bright;
        s.sz = (bright ? frand(1.5f, 3.0f) : frand(0.6f, 1.5f)) * fmaxf(0.65f, S);
        s.baseA = bright ? 0.85f : frand(0.3f, 0.8f);
        s.sp = bright ? 0.25f : frand(0.5f, 2.0f);
        s.tm = frand(0, 6.283185f);
        stars.push_back(s);
    }

    moonRadius = 36.0f * S;
    // Real astronomical lunar phase from current UTC epoch (synodic month = 29.53058867 days since 2000-01-06 18:14 UTC)
    time_t nowEp = time(nullptr);
    if (nowEp > 1700000000L) {
        double daysSinceRef = (double)(nowEp - 947182440L) / 86400.0;
        double cyc = fmod(daysSinceRef / 29.53058867, 1.0);
        if (cyc < 0.0) cyc += 1.0;
        moonPhase = (float)cyc;
    } else {
        moonPhase = 0.25f;
    }

    house.x = W * 0.74f;
    house.y = H * 0.65f;
    house.scale = 1.45f * S;
    house.doorOpen = 0.0f;
    house.bedTime = frand(21.0f, 24.0f);
    house.wakeTime = frand(4.0f, 6.0f);
    house.residents.clear();

    grassBlades.clear();
    // Keep blade count ~240-270 across ALL resolutions (scales blade thickness smoothly -> 2.5x faster at HD!)
    int step = max(3, (int)roundf(4.6f * S));
    grassBlades.reserve(W / step + 2);
    for (int i = 0; i < W; i += step) {
        float s = (i / S) * 132.1f;
        GrassBlade gb;
        gb.x = (float)i;
        // Taller, lush meadow grass blades (~1.42x taller!) that sway dramatically in the wind
        gb.baseH = (58.0f + fabsf(sinf(s)) * 74.0f) * S;
        gb.staticLean = sinf(s) * 6.5f * S;
        grassBlades.push_back(gb);
    }

    rainbow.cy = H + 50.0f * S;
    updateSkyLut(12.0f);
}

void NatureScene::precomputeTerrain() {
    auto sampleBezierCurve = [&](float x0, float y0, float x1, float y1,
                                 float x2, float y2, float x3, float y3,
                                 int16_t* outArr, int defaultY) {
        for (int i = 0; i < W; ++i) outArr[i] = defaultY;
        const int STEPS = 2000;
        for (int s = 0; s <= STEPS; ++s) {
            float t = (float)s / (float)STEPS;
            float bx, by;
            evalCubicBezier(x0, y0, x1, y1, x2, y2, x3, y3, t, bx, by);
            int ix = (int)roundf(bx);
            if (ix >= 0 && ix < W) {
                int16_t iy = (int16_t)roundf(by);
                if (iy < outArr[ix]) outArr[ix] = iy;
            }
        }
        for (int i = 1; i < W - 1; ++i) {
            if (outArr[i] == defaultY && outArr[i - 1] != defaultY && outArr[i + 1] != defaultY) {
                outArr[i] = (outArr[i - 1] + outArr[i + 1]) / 2;
            }
        }
    };

    sampleBezierCurve(0, H * 0.6f, W * 0.3f, H * 0.5f, W * 0.7f, H * 0.65f, (float)W, H * 0.55f, hillBackY, H);
    sampleBezierCurve(0, H * 0.75f, W * 0.4f, H * 0.65f, W * 0.6f, H * 0.8f, (float)W, H * 0.7f, hillFrontY, H);
    sampleBezierCurve(W * 0.1f, H * 0.6f, W * 0.3f, H * 0.25f, W * 0.5f, H * 0.25f, W * 0.7f, H * 0.6f, mtn1Y, (int)(H * 0.6f) + 1);
    sampleBezierCurve(W * 0.05f, H * 0.6f, W * 0.2f, H * 0.4f, W * 0.35f, H * 0.4f, W * 0.5f, H * 0.6f, mtn2Y, (int)(H * 0.6f) + 1);

    int mtnBaseY = (int)(H * 0.6f);
    int m1x0 = (int)(W * 0.1f),  m1x1 = (int)(W * 0.7f);
    int m2x0 = (int)(W * 0.05f), m2x1 = (int)(W * 0.5f);
    float m1PeakX = W * 0.40f;
    float m2PeakX = W * 0.275f;

    // Organic jagged alpine snowline + sunlit/shaded ridge topography per column (precomputed once = ZERO runtime cost!)
    // Layers:
    //  0: back hill
    //  1: mtn1 sunlit rock, 2: mtn1 shaded rock, 3: mtn1 frost/dappled snow transition, 4: mtn1 sunlit snow, 5: mtn1 shaded snow
    //  6: mtn2 sunlit rock, 7: mtn2 shaded rock, 8: mtn2 frost/dappled snow transition, 9: mtn2 sunlit snow, 10: mtn2 shaded snow
    // 11: front hill
    static float ridgeNoise1[SCREEN_W], ridgeNoise2[SCREEN_W];
    static int16_t snow1Line[SCREEN_W], snow2Line[SCREEN_W];
    for (int x = 0; x < W; ++x) {
        float fx = (float)x / S;
        // Multi-octave organic gully/ridge waves so snow fingers reach down gullies while rocky ribs poke up!
        float n1 = sinf(fx * 0.028f + 0.4f) * 14.0f + sinf(fx * 0.071f + 1.9f) * 8.5f + cosf(fx * 0.155f) * 4.5f;
        float n2 = sinf(fx * 0.036f + 2.2f) * 11.0f + cosf(fx * 0.088f + 0.7f) * 6.5f + sinf(fx * 0.19f) * 3.5f;
        ridgeNoise1[x] = n1;
        ridgeNoise2[x] = n2;
        // Organic snowline slopes slightly lower on the cooler shaded right side & dips into gullies
        float shadeBias1 = ((float)x > m1PeakX) ? 10.0f : -4.0f;
        float shadeBias2 = ((float)x > m2PeakX) ?  8.0f : -3.0f;
        snow1Line[x] = (int16_t)(H * 0.475f + (n1 + shadeBias1) * S);
        snow2Line[x] = (int16_t)(H * 0.525f + (n2 + shadeBias2) * S);
    }

    firstTerrainY = H;
    firstFullTerrainY = H;
    static uint8_t rowLayer[SCREEN_W];

    for (int y = 0; y < H; ++y) {
        terrainSpans[y].clear();
        bool anyTerrain = false;
        bool allTerrain = true;
        for (int x = 0; x < W; ++x) {
            uint8_t layer = 255;
            if (y >= hillFrontY[x]) {
                layer = 11;
            } else if (y <= mtnBaseY && x >= m2x0 && x <= m2x1 && y >= mtn2Y[x]) {
                int depthFromRidge = y - mtn2Y[x];
                // Ridge shadow undulates organically from peak down the right face
                float ridgeSplit = m2PeakX + ridgeNoise2[x] * 1.4f * S + (float)depthFromRidge * 0.22f;
                bool shaded = ((float)x > ridgeSplit);
                int sLine = snow2Line[x];
                if (y < sLine - (int)(3.0f * S)) {
                    layer = shaded ? 10 : 9;
                } else if (y < sLine + (int)(11.0f * S)) {
                    layer = 8; // feathered frosted snow-rock transition band
                } else {
                    layer = shaded ? 7 : 6;
                }
            } else if (y <= mtnBaseY && x >= m1x0 && x <= m1x1 && y >= mtn1Y[x]) {
                int depthFromRidge = y - mtn1Y[x];
                float ridgeSplit = m1PeakX + ridgeNoise1[x] * 1.8f * S + (float)depthFromRidge * 0.28f;
                bool shaded = ((float)x > ridgeSplit);
                int sLine = snow1Line[x];
                if (y < sLine - (int)(3.0f * S)) {
                    layer = shaded ? 5 : 4;
                } else if (y < sLine + (int)(13.0f * S)) {
                    layer = 3; // feathered frosted snow-rock transition band
                } else {
                    layer = shaded ? 2 : 1;
                }
            } else if (y >= hillBackY[x]) {
                layer = 0;
            }
            rowLayer[x] = layer;
            if (layer != 255) anyTerrain = true;
            else allTerrain = false;
        }
        if (anyTerrain && y < firstTerrainY) firstTerrainY = y;
        if (allTerrain && y < firstFullTerrainY) firstFullTerrainY = y;

        int x = 0;
        while (x < W) {
            uint8_t l = rowLayer[x];
            if (l == 255) { ++x; continue; }
            int x0 = x;
            while (x < W && rowLayer[x] == l) ++x;
            terrainSpans[y].push_back({ (uint16_t)x0, (uint16_t)(x - 1), l });
        }
    }
}

void NatureScene::precomputeTree(float x, float y, float scale) {
    treeSpans.clear();
    const int xMin = max(0, (int)floorf(x - 48 * scale));
    const int xMax = min(W - 1, (int)ceilf(x + 48 * scale));
    const int yMin = max(0, (int)floorf(y - 62 * scale));
    const int yMax = min(H - 1, (int)ceilf(y + 24 * scale));
    treeBaseY = (int)roundf(y + 18 * scale);
    treeTopY  = yMin;
    const int bw = xMax - xMin + 1;
    const int bh = yMax - yMin + 1;
    if (bw <= 0 || bh <= 0) return;

    std::vector<uint8_t> mask((size_t)bw * bh, 0);
    // Also record per-pixel cluster top-edge map so snow catches naturally on EVERY tiered bough, not just the very top!
    std::vector<uint8_t> snowMask((size_t)bw * bh, 0);

    auto markRect = [&](int rx, int ry, int rw, int rh, uint8_t val) {
        for (int yy = max(yMin, ry); yy <= min(yMax, ry + rh - 1); ++yy) {
            for (int xx = max(xMin, rx); xx <= min(xMax, rx + rw - 1); ++xx) {
                mask[(yy - yMin) * bw + (xx - xMin)] = val;
            }
        }
    };
    auto markCluster = [&](float cx, float cy, float r, uint8_t val, bool catchesSnow) {
        float r2 = r * r;
        int cy0 = max(yMin, (int)floorf(cy - r));
        int cy1 = min(yMax, (int)ceilf(cy + r));
        for (int yy = cy0; yy <= cy1; ++yy) {
            float dy = (yy + 0.5f) - cy;
            float rem = r2 - dy * dy;
            if (rem < 0) continue;
            float dx = sqrtf(rem);
            int cx0 = max(xMin, (int)ceilf(cx - dx));
            int cx1 = min(xMax, (int)floorf(cx + dx));
            for (int xx = cx0; xx <= cx1; ++xx) {
                int idx = (yy - yMin) * bw + (xx - xMin);
                mask[idx] = val;
                if (catchesSnow && dy < -r * 0.25f) {
                    // Upper rim of each leafy bough catches a natural curved snow pillow!
                    float topEdgeY = cy - sqrtf(fmaxf(0.0f, r2 - ((xx + 0.5f) - cx) * ((xx + 0.5f) - cx)));
                    float depth = (yy + 0.5f) - topEdgeY;
                    float wave = sinf(xx * 0.35f + cy * 0.15f) * 1.1f * scale;
                    float thick = (2.6f * scale) + wave;
                    if (depth >= 0.0f && depth <= thick) {
                        snowMask[idx] = 2; // sunlit snow pillow perched on bough
                    } else if (depth > thick && depth <= thick + 1.5f * scale) {
                        if (snowMask[idx] < 2) snowMask[idx] = 1; // cool shadow lip directly beneath snow
                    }
                }
            }
        }
    };

    // Trunk & subtle fork branches
    markRect((int)(x - 4.2f * scale), (int)(y - 6 * scale), (int)(8.4f * scale), (int)(26 * scale), 1);

    // Tiered foliage clusters (drawn bottom-to-top so upper boughs naturally overlap lower ones!)
    markCluster(x, y - 20 * scale, 22 * scale, 2, false);
    markCluster(x, y - 25 * scale, 20 * scale, 2, false);
    static const int8_t OFFSETS[15][3] = {
        {15,-15,18}, {8,-10,12}, {5,-12,15}, {18,-20,16}, {20,-18,10},
        {8,-22,15},  {2,-18,15}, {1,-22,10}, {12,-24,14}, {14,-26,13},
        {10,-28,18}, {5,-30,13}, {4,-32,12}, {10,-35,10}, {3,-35,8}
    };
    for (int i = 0; i < 15; ++i) {
        float ox = OFFSETS[i][0] * scale;
        float oy = OFFSETS[i][1] * scale;
        float rad = OFFSETS[i][2] * scale;
        uint8_t shade = (oy < -25 * scale) ? 4 : ((i % 2 == 0) ? 3 : 2);
        bool topCatch = (oy <= -18 * scale) || (i >= 5);
        markCluster(x + ox, y + oy, rad, shade, topCatch);
        markCluster(x - ox, y + oy, rad, shade, topCatch);
    }
    markCluster(x, y - 32 * scale, 16 * scale, 3, true);
    markCluster(x, y - 38 * scale, 14 * scale, 4, true);

    // Also add subtle outer sky-facing snow contour on the very top silhouette of the canopy
    for (int xx = 0; xx < bw; ++xx) {
        for (int yy = 0; yy < bh; ++yy) {
            int idx = yy * bw + xx;
            if (mask[idx] >= 2) {
                float wave = sinf((xMin + xx) * 0.28f) * 1.2f * scale;
                int capH = max(2, (int)roundf(3.6f * scale + wave));
                for (int d = 0; d < capH && (yy + d) < bh; ++d) {
                    int di = (yy + d) * bw + xx;
                    if (mask[di] >= 2) snowMask[di] = 2;
                }
                if (yy + capH < bh && mask[(yy + capH) * bw + xx] >= 2 && snowMask[(yy + capH) * bw + xx] == 0) {
                    snowMask[(yy + capH) * bw + xx] = 1;
                }
                break;
            }
        }
    }

    // Encode (mask, snowMask) into compact zero-overdraw TreeSpan runs!
    for (int yy = 0; yy < bh; ++yy) {
        int xx = 0;
        while (xx < bw) {
            uint8_t v = mask[yy * bw + xx];
            uint8_t sv = snowMask[yy * bw + xx];
            if (v == 0) { ++xx; continue; }
            int sx0 = xx;
            while (xx < bw && mask[yy * bw + xx] == v && snowMask[yy * bw + xx] == sv) ++xx;
            treeSpans.push_back({
                (int16_t)(yMin + yy),
                (int16_t)(xMin + sx0),
                (int16_t)(xMin + xx - 1),
                v == 1,
                (uint8_t)(v >= 2 ? v - 2 : 0),
                (uint8_t)(v == 1 ? 0 : sv)
            });
        }
    }
}

void NatureScene::getCelestialPosition(float hF, float rRatio, float timeOffset, float& ox, float& oy, bool& vis) const {
    float aH = fmodf(hF + timeOffset, 24.0f);
    if (aH < 6.0f || aH > 18.0f) {
        ox = -100.0f; oy = H + 200.0f; vis = false;
        return;
    }
    float a = 3.14159265f * (1.0f - (aH - 6.0f) / 12.0f);
    float R = (float)min(W, H) * rRatio;
    ox = W * 0.5f + R * cosf(a);
    oy = H * 0.8f - R * sinf(a);
    vis = true;
}

// 15 Rich Time-of-Day Keyframes + Weather atmospheric sky overlays!
void NatureScene::updateSkyLut(float hF) {
    struct Keyframe { float h; uint8_t tr, tg, tb; uint8_t br, bg, bb; };
    static const Keyframe KF[] = {
        {  0.0f,   10,  20,  32,   28,  52,  76 }, // Midnight deep indigo
        {  3.5f,   12,  22,  38,   30,  54,  78 }, // Deep night
        {  4.5f,   22,  32,  56,   46,  66,  98 }, // Pre-dawn blue
        {  5.25f,  58,  64, 102,  168, 122, 134 }, // Early rose dawn
        {  6.0f,  245,  95, 112,  255, 196, 112 }, // Sunrise coral-gold
        {  6.75f,  96, 178, 236,  168, 224, 250 }, // Fresh early morning
        {  8.5f,   76, 196, 244,   64, 152, 240 }, // Crisp morning
        { 12.0f,   66, 164, 254,    8, 236, 254 }, // High noon azure
        { 15.5f,   82, 198, 242,   54, 138, 236 }, // Clear afternoon
        { 16.75f, 226, 146,  72,  248, 206,  92 }, // Golden hour
        { 17.6f,  238,  86,  90,  255, 146,  96 }, // Crimson sunset
        { 18.35f,  64,  48,  98,  158,  96, 126 }, // Violet magic hour / twilight
        { 19.2f,   22,  32,  54,   42,  64,  92 }, // Dusk
        { 21.0f,   14,  26,  40,   34,  62,  86 }, // Evening night
        { 24.0f,   10,  20,  32,   28,  52,  76 }  // Midnight wrap
    };
    const int N = sizeof(KF) / sizeof(KF[0]);
    const Keyframe* k1 = &KF[0];
    const Keyframe* k2 = &KF[N - 1];
    for (int i = 0; i < N - 1; ++i) {
        if (hF >= KF[i].h && hF < KF[i + 1].h) {
            k1 = &KF[i];
            k2 = &KF[i + 1];
            break;
        }
    }
    float t = (k2->h > k1->h) ? (hF - k1->h) / (k2->h - k1->h) : 0.0f;
    float tr = k1->tr + (k2->tr - k1->tr) * t;
    float tg = k1->tg + (k2->tg - k1->tg) * t;
    float tb = k1->tb + (k2->tb - k1->tb) * t;
    float br = k1->br + (k2->br - k1->br) * t;
    float bg = k1->bg + (k2->bg - k1->bg) * t;
    float bb = k1->bb + (k2->bb - k1->bb) * t;

    // Subtle seasonal sky warmth/crispness
    if (activeSeason == SEASON_AUTUMN && nightBlend < 0.7f) {
        float w = (1.0f - nightBlend) * 0.12f;
        br += (240.0f - br) * w; bg += (195.0f - bg) * w; bb += (160.0f - bb) * w;
    } else if (activeSeason == SEASON_WINTER && nightBlend < 0.7f) {
        float w = (1.0f - nightBlend) * 0.14f;
        tr += (170.0f - tr) * w; tg += (200.0f - tg) * w; tb += (230.0f - tb) * w;
    }

    // Overcast / Cloudy tint
    if (cloudyBlend > 0.001f) {
        float ovTR = 110.0f * (1.0f - nightBlend * 0.72f), ovTG = 122.0f * (1.0f - nightBlend * 0.72f), ovTB = 138.0f * (1.0f - nightBlend * 0.68f);
        float ovBR = 158.0f * (1.0f - nightBlend * 0.72f), ovBG = 168.0f * (1.0f - nightBlend * 0.72f), ovBB = 180.0f * (1.0f - nightBlend * 0.68f);
        tr += (ovTR - tr) * cloudyBlend; tg += (ovTG - tg) * cloudyBlend; tb += (ovTB - tb) * cloudyBlend;
        br += (ovBR - br) * cloudyBlend; bg += (ovBG - bg) * cloudyBlend; bb += (ovBB - bb) * cloudyBlend;
    }
    // Foggy milky sky tint
    if (fogBlend > 0.001f) {
        float fgTR = 155.0f * (1.0f - nightBlend * 0.65f), fgTG = 166.0f * (1.0f - nightBlend * 0.65f), fgTB = 175.0f * (1.0f - nightBlend * 0.62f);
        float fgBR = 212.0f * (1.0f - nightBlend * 0.62f), fgBG = 220.0f * (1.0f - nightBlend * 0.62f), fgBB = 226.0f * (1.0f - nightBlend * 0.60f);
        tr += (fgTR - tr) * fogBlend; tg += (fgTG - tg) * fogBlend; tb += (fgTB - tb) * fogBlend;
        br += (fgBR - br) * fogBlend; bg += (fgBG - bg) * fogBlend; bb += (fgBB - bb) * fogBlend;
    }
    // Rain / Drizzle sky tint
    if (rainSkyBlend > 0.001f) {
        float rTR = 44.0f * (1.0f - nightBlend * 0.55f), rTG = 62.0f * (1.0f - nightBlend * 0.55f), rTB = 80.0f * (1.0f - nightBlend * 0.50f);
        float rBR = 76.0f * (1.0f - nightBlend * 0.55f), rBG = 155.0f * (1.0f - nightBlend * 0.55f), rBB = 170.0f * (1.0f - nightBlend * 0.50f);
        tr += (rTR - tr) * rainSkyBlend; tg += (rTG - tg) * rainSkyBlend; tb += (rTB - tb) * rainSkyBlend;
        br += (rBR - br) * rainSkyBlend; bg += (rBG - bg) * rainSkyBlend; bb += (rBB - bb) * rainSkyBlend;
    }
    // Thunderstorm dark dramatic sky
    if (stormSkyBlend > 0.001f) {
        tr += (18.0f - tr) * stormSkyBlend; tg += (24.0f - tg) * stormSkyBlend; tb += (36.0f - tb) * stormSkyBlend;
        br += (44.0f - br) * stormSkyBlend; bg += (56.0f - bg) * stormSkyBlend; bb += (74.0f - bb) * stormSkyBlend;
    }

    float invH = 1.0f / (float)(H - 1);
    for (int y = 0; y < H; ++y) {
        float f = y * invH;
        skyLut[y] = rgb565f(tr + (br - tr) * f, tg + (bg - tg) * f, tb + (bb - tb) * f);
    }
}

void NatureScene::setRealWindSpeedKmh(float kmh) {
    // Map realistic 0..65 km/h wind to grass/tree sway intensity 0.15..2.8
    realWindOverride = constrain(0.15f + kmh * 0.042f, 0.15f, 2.8f);
    targetWindSpeed = realWindOverride;
}

void NatureScene::triggerWindGust(float strength) {
    windGustBoost = fmaxf(windGustBoost, strength);
    targetWindSpeed = fmaxf(targetWindSpeed, strength);
    if (sound) sound->triggerSfx(SFX_WIND_GUST, constrain(strength * 0.45f, 0.45f, 1.0f));
    // Immediately shake loose a realistic flurry of leaves/petals & snow clumps from the tree!
    int leafCnt = (activeSeason == SEASON_WINTER && snowLevel > 0.35f) ? 2 : (4 + (int)(esp_random() % 4));
    for (int i = 0; i < leafCnt && seasonalParticles.size() < 52; ++i) {
        SeasonalParticle sp;
        sp.kind = (activeSeason == SEASON_SPRING) ? PARTICLE_SAKURA : PARTICLE_LEAF;
        sp.x = W * 0.90f + frand(-40.0f, 26.0f) * S;
        sp.y = H * 0.56f - frand(8.0f, 44.0f) * S;
        sp.vx = frand(-130.0f, -65.0f) * S * fmaxf(0.8f, strength * 0.65f);
        sp.vy = frand(-12.0f, 26.0f) * S;
        sp.phase = frand(0, 6.283f);
        sp.rotSpeed = frand(4.0f, 8.5f);
        sp.size = frand(2.5f, 4.6f) * S;
        sp.life = 0.0f;
        sp.maxLife = frand(5.0f, 9.0f);
        sp.colorIdx = (uint8_t)(esp_random() % 3);
        seasonalParticles.push_back(sp);
    }
    if (snowLevel > 0.22f) {
        snowShedTimer = 0.0f; // Trigger immediate snow clump shedding from tree/roof!
    }
}

void NatureScene::restoreNormalState(bool hasRealWeather, WeatherType realW, float realWindKmh, float realTempC) {
    clearAllEvents();
    snowLevel = 0.0f;
    if (hasRealWeather) {
        setRealWindSpeedKmh(realWindKmh);
        setRealTemperatureC(realTempC);
        setWeather(realW, true);
    } else {
        realWindOverride = -1.0f;
        targetWindSpeed = 0.35f;
        setWeather(WEATHER_CLEAR, false);
    }
}

void NatureScene::setWeather(WeatherType type, bool fromRealApi) {
    weather = type;
    if (fromRealApi) weatherLockedByRealApi = true;
    else             weatherLockedByRealApi = false;

    precipitations.clear();

    // Populate clouds immediately for cloudy / partly cloudy / storm / typhoon weather
    if (type == WEATHER_PARTLY_CLOUDY) {
        while (clouds.size() < 4) {
            spawnCloud(false, false);
            clouds.back().x = frand(0, (float)W);
        }
    } else if (type == WEATHER_CLOUDY || type == WEATHER_THUNDERSTORM || type == WEATHER_TYPHOON) {
        bool dark = (type == WEATHER_THUNDERSTORM || type == WEATHER_TYPHOON);
        size_t targetClouds = (type == WEATHER_TYPHOON) ? 9 : 7;
        while (clouds.size() < targetClouds) {
            spawnCloud(false, dark);
            clouds.back().x = frand(0, (float)W);
        }
        for (auto& c : clouds) {
            c.isDark = dark;
            if (type == WEATHER_TYPHOON) c.speed = frand(48.0f, 82.0f) * S;
        }
    } else if (type == WEATHER_CLEAR) {
        for (auto& c : clouds) c.isDark = false;
    }

    int count = 0;
    if (type == WEATHER_DRIZZLE)           count = 45;
    else if (type == WEATHER_RAIN)         count = 100;
    else if (type == WEATHER_SNOW)         count = 110;
    else if (type == WEATHER_THUNDERSTORM) count = 140;
    else if (type == WEATHER_TYPHOON)      count = 200;

    if (count > 0) {
        precipitations.reserve(count);
        for (int i = 0; i < count; ++i) {
            PrecipEnt p;
            p.type = type;
            p.x = frand(0, (float)W);
            p.y = frand(0, (float)H);
            if (type == WEATHER_DRIZZLE) {
                // Soft, graceful drizzle speeds + overlapping motion-blur streak lengths (zero choppy strobe!)
                p.speedY = frand(215, 305) * S;
                p.speedX = frand(-28, -14) * S;
                p.size   = frand(18, 28) * S;
            } else if (type == WEATHER_RAIN) {
                p.speedY = frand(480, 640) * S;
                p.speedX = frand(-55, -28) * S;
                p.size   = frand(24, 36) * S;
            } else if (type == WEATHER_THUNDERSTORM) {
                p.speedY = frand(660, 860) * S;
                p.speedX = frand(-150, -90) * S;
                p.size   = frand(30, 44) * S;
            } else if (type == WEATHER_TYPHOON) {
                // Violent slanted driving rain sheets!
                p.speedY = frand(780, 1040) * S;
                p.speedX = frand(-460, -300) * S;
                p.size   = frand(36, 52) * S;
            } else { // SNOW
                p.speedY = frand(48, 82) * S;
                p.speedX = frand(-22, 22) * S;
                p.size   = frand(2.0f, 4.8f) * S;
            }
            p.osc = frand(0, 6.283f);
            precipitations.push_back(p);
        }
    }

    if (type == WEATHER_THUNDERSTORM) {
        targetWindSpeed = 1.55f;
        spawnLightning();
    } else if (type == WEATHER_TYPHOON) {
        targetWindSpeed = 3.2f;
        house.residents.clear();
        spawnLightning();
    } else if (type == WEATHER_WINDY) {
        while (clouds.size() < 4) {
            spawnCloud(false, false);
            clouds.back().x = frand(0, (float)W);
        }
        for (auto& c : clouds) c.speed = frand(26.0f, 48.0f) * S;
        targetWindSpeed = 2.15f;
        triggerWindGust(2.3f);
    }
}

void NatureScene::spawnFireworksDisplay() {
    if (fireworkDisplays.size() > 3) return;
    fireworkDisplays.push_back({ frand(14.0f, 36.0f), 0.0f, 0.1f, true });
    // Whole family comes outside together to watch the fireworks happily!
    if (!ufo.active && house.residents.empty()) {
        spawnFamilyWatchFireworks();
    }
}

void NatureScene::spawnRainbow() {
    rainbow.active = true;
    rainbow.timer = 0.0f;
    rainbow.duration = 20.0f;
    rainbow.alpha = 0.0f;
    rainbow.cy = H + 50.0f * S;
}

void NatureScene::spawnMeteorShower() {
    if (meteorShowers.size() > 3) return;
    meteorShowers.push_back({ frand(5.0f, 10.0f), 0.0f, true });
}

void NatureScene::spawnCloud(bool forceHeart, bool dark) {
    if (clouds.size() > 14) return;
    CloudEnt c;
    c.isHeart = forceHeart || (!dark && frand() < 0.001f);
    c.isDark = dark;

    // Completely random cloud type, scale, thickness, speed, and organic asymmetric puff clusters!
    if (dark) {
        c.cloudStyle = (frand() < 0.55f) ? 3 : 2;
    } else {
        float r = frand();
        if (r < 0.28f)      c.cloudStyle = 0; // Wispy thin high cirrus / feathery veil
        else if (r < 0.72f) c.cloudStyle = 1; // Billowy organic asymmetric cumulus
        else                c.cloudStyle = 2; // Sprawling layered stratocumulus
    }

    c.scale = frand(0.58f, 1.48f) * S;
    c.x = -190.0f * c.scale;
    if (c.cloudStyle == 0) {
        c.y = frand(18.0f * S, H * 0.24f);
        c.speed = frand(4.0f, 10.5f) * S;
        c.opacity = frand(0.24f, 0.46f);
    } else if (c.cloudStyle == 1) {
        c.y = frand(26.0f * S, H * 0.34f);
        c.speed = frand(6.0f, 15.0f) * S;
        c.opacity = frand(0.42f, 0.86f);
    } else if (c.cloudStyle == 2) {
        c.y = frand(28.0f * S, H * 0.36f);
        c.speed = frand(5.0f, 13.0f) * S;
        c.opacity = dark ? frand(0.62f, 0.88f) : frand(0.38f, 0.74f);
    } else {
        c.y = frand(22.0f * S, H * 0.32f);
        c.speed = frand(10.0f, 22.0f) * S;
        c.opacity = frand(0.68f, 0.92f);
    }

    // Generate 7..12 completely unique distorted puffs for this cloud!
    if (c.isHeart) {
        // Fluffy organic heart-shaped cloud cluster!
        static const float HP[9][4] = {
            {-18,-10, 22, 18}, { 18,-10, 22, 18},
            {-24,  2, 18, 15}, { 24,  2, 18, 15},
            {  0, -2, 22, 17}, {-11, 12, 16, 14},
            { 11, 12, 16, 14}, {  0, 21, 13, 12},
            {  0,  8, 18, 15}
        };
        c.puffCount = 9;
        for (int i = 0; i < 9; ++i) {
            c.puffs[i] = {
                HP[i][0] + frand(-2.5f, 2.5f),
                HP[i][1] + frand(-2.0f, 2.0f),
                HP[i][2] * frand(0.92f, 1.12f),
                HP[i][3] * frand(0.92f, 1.12f),
                frand(0.62f, 0.92f),
                frand(0.0f, 10.0f)
            };
        }
    } else if (c.cloudStyle == 0) {
        // Feathery stretched wispy streaks!
        int cnt = 6 + (int)(esp_random() % 4);
        c.puffCount = (uint8_t)cnt;
        float span = frand(80.0f, 145.0f);
        float skew = frand(-0.25f, 0.25f);
        for (int i = 0; i < cnt; ++i) {
            float u = (cnt > 1) ? ((float)i / (float)(cnt - 1) - 0.5f) : 0.0f;
            c.puffs[i] = {
                u * span + frand(-14.0f, 14.0f),
                u * span * skew + frand(-8.0f, 8.0f),
                frand(28.0f, 58.0f) * (1.0f - fabsf(u) * 0.45f),
                frand(6.5f, 13.5f) * (1.0f - fabsf(u) * 0.35f),
                frand(0.35f, 0.75f) * (1.0f - fabsf(u) * 0.4f),
                frand(0.0f, 20.0f)
            };
        }
    } else {
        // Asymmetric billowy cumulus / stratocumulus / storm bank!
        int cnt = 8 + (int)(esp_random() % 5); // 8..12 puffs
        c.puffCount = (uint8_t)cnt;
        float span = (c.cloudStyle == 2 || c.cloudStyle == 3) ? frand(95.0f, 165.0f) : frand(55.0f, 115.0f);
        float peakBias = frand(-0.32f, 0.32f); // Random off-center cumulus peak!
        float tallMul = (c.cloudStyle == 3) ? frand(1.15f, 1.55f) : frand(0.75f, 1.25f);
        for (int i = 0; i < cnt; ++i) {
            float u = (cnt > 1) ? ((float)i / (float)(cnt - 1) - 0.5f) : 0.0f;
            float distFromPeak = fabsf(u - peakBias);
            float dome = fmaxf(0.15f, 1.0f - distFromPeak * 1.45f);
            bool isTailWisp = (i == 0 || i == cnt - 1) && (frand() < 0.65f);
            c.puffs[i] = {
                u * span + frand(-14.0f, 14.0f),
                -dome * frand(12.0f, 26.0f) * tallMul + frand(-5.0f, 10.0f),
                frand(20.0f, 44.0f) * (isTailWisp ? 0.85f : (0.65f + dome * 0.65f)),
                frand(11.0f, 24.0f) * (isTailWisp ? 0.55f : (0.55f + dome * 0.72f)) * tallMul,
                (isTailWisp ? frand(0.28f, 0.52f) : frand(0.55f, 0.98f)),
                frand(0.0f, 25.0f)
            };
        }
    }

    clouds.push_back(c);
}

float NatureScene::getEffectiveTempC() const {
    if (hasRealTemp) return realTempC;
    // Realistic seasonal + diurnal temperature fallback when offline
    float base = 18.0f;
    switch (activeSeason) {
        case SEASON_SPRING: base = 17.5f; break;
        case SEASON_SUMMER: base = 29.0f; break;
        case SEASON_AUTUMN: base = 16.0f; break;
        case SEASON_WINTER: base = 5.0f;  break;
        default:            base = 18.0f; break;
    }
    if (weather == WEATHER_SNOW) base = fminf(base, 1.0f);
    else if (weather == WEATHER_RAIN || weather == WEATHER_THUNDERSTORM) base -= 3.0f;
    // Cooler at night/dawn, warmest around 14:00
    float diurnal = -4.0f * cosf((currentHourFloat - 2.0f) * (6.2831853f / 24.0f));
    return base + diurnal;
}

void NatureScene::spawnBirds(int countOverride, int pattern) {
    if (birds.size() > 36) return;
    bool isN = (currentHourFloat < 6.0f || currentHourFloat >= 18.0f);
    int count = (countOverride > 0) ? countOverride : ((int)(esp_random() % 5) + 1);
    bool isRight = frand() < 0.5f;
    int dir = isRight ? 1 : -1;
    float sX = isRight ? -65.0f * S : (float)W + 65.0f * S;
    float baseSpeed = frand(55.0f, 92.0f) * S;

    bool isV = (pattern == 2) || (pattern == 0 && count == 5);
    uint8_t flockSpecies = isV ? 2 : (uint8_t)(esp_random() % 2); // V-formation = migratory geese, others = swallows/gulls
    if (sound) sound->triggerSfx(SFX_BIRD_CHIRP, isV ? 0.85f : 0.70f);

    if (isV) {
        float ox = 34.0f * S, oy = 18.0f * S;
        float baseY = frand(H * 0.14f, H * 0.34f);
        float sp = baseSpeed * dir;
        auto addB = [&](float x, float y, float phaseOff, float scMul) {
            BirdEnt b;
            b.x = x; b.y = y; b.vy = 0.0f; b.cruiseY = y;
            b.speed = sp;
            b.delay = 0.0f;
            b.wingPhase = phaseOff;
            b.flapFreq = frand(9.5f, 11.5f);
            b.glideTimer = frand(-2.8f, -1.2f); // start flapping
            b.glideBlend = 0.0f;
            b.scale = scMul * S;
            b.species = 2;
            b.isNight = isN;
            b.visible = false;
            b.alive = true;
            birds.push_back(b);
        };
        addB(sX,               baseY,           0.0f, 1.15f);
        addB(sX - ox * dir,    baseY - oy,      0.9f, 1.05f);
        addB(sX - ox * dir,    baseY + oy,      1.6f, 1.05f);
        addB(sX - ox * 2 * dir,baseY - oy * 2,  2.4f, 0.96f);
        addB(sX - ox * 2 * dir,baseY + oy * 2,  3.1f, 0.96f);
    } else {
        float baseY = frand(H * 0.14f, H * 0.38f);
        for (int i = 0; i < count; ++i) {
            float depthScale = frand(0.85f, 1.28f);
            BirdEnt b;
            b.x = sX - dir * frand(0.0f, 55.0f) * S;
            b.y = constrain(baseY + frand(-34.0f, 34.0f) * S, H * 0.09f, H * 0.46f);
            b.cruiseY = b.y;
            b.vy = 0.0f;
            b.speed = baseSpeed * (0.85f + depthScale * 0.2f) * dir;
            b.delay = (i == 0) ? 0.0f : frand(0.08f, 0.65f);
            b.wingPhase = frand(0.0f, 6.283f);
            b.flapFreq = (flockSpecies == 0) ? frand(13.0f, 16.5f) : frand(10.0f, 12.5f);
            b.glideTimer = frand(-2.5f, 0.4f);
            b.glideBlend = (b.glideTimer > 0.0f) ? 1.0f : 0.0f;
            b.scale = depthScale * S;
            b.species = flockSpecies;
            b.isNight = isN;
            b.visible = false;
            b.alive = true;
            birds.push_back(b);
        }
    }
}

void NatureScene::spawnCircleSkywriting() {
    if (skywritings.size() > 2) return;
    CircleSkywritingEnt c;
    c.centerX = W * 0.5f;
    c.centerY = H * 0.2f;
    c.radius = min(W, H) * 0.12f;
    c.px = -100.0f * S;
    c.py = c.centerY + c.radius;
    c.angle = 0.0f;
    c.phase = 0;
    c.circleT = 0.0f;
    c.speed = 150.0f * S;
    c.contrailAccum = 0.0f;
    skywritings.push_back(c);
}

void NatureScene::spawnAirplane() {
    if (airplanes.size() > 8) return;
    AirplaneEnt a;
    a.y = frand(H * 0.05f, H * 0.20f);
    a.direction = (frand() < 0.5f) ? 1 : -1;
    a.speed = frand(120.0f, 150.0f) * S * a.direction;
    a.x = (a.direction == 1) ? -100.0f * S : (float)W + 100.0f * S;
    a.contrailTimer = 0.0f;
    a.hasContrail = frand() < 0.5f;
    a.isNightPlane = false;
    airplanes.push_back(a);
}

void NatureScene::spawnNightAirplane() {
    if (airplanes.size() > 8) return;
    AirplaneEnt a;
    a.y = frand(H * 0.05f, H * 0.20f);
    a.direction = (frand() < 0.5f) ? 1 : -1;
    a.speed = 150.0f * S * a.direction;
    a.x = (a.direction == 1) ? -100.0f * S : (float)W + 100.0f * S;
    a.contrailTimer = 0.0f;
    a.hasContrail = false;
    a.isNightPlane = true;
    airplanes.push_back(a);
}

void NatureScene::spawnShootingStar() {
    if (shootingStars.size() > 24) return;
    shootingStars.push_back({ frand(0, (float)W), frand(0, H / 3.0f), 0.0f, 800.0f * S, 3.14159265f / 6.0f + frand(0.0f, 0.2f), true });
}

void NatureScene::spawnAurora() {
    aurora.active = true;
    aurora.time = 0.0f;
    aurora.duration = frand(40.0f, 60.0f);
}

void NatureScene::spawnFireflies(int count) {
    for (int i = 0; i < count; ++i) {
        if (fireflies.size() >= 32) break;
        FireflyEnt f;
        f.x = frand(0, (float)W);
        f.y = frand(H * 0.78f, (float)H);
        f.vx = frand(-10.0f, 10.0f) * S;
        f.vy = frand(-30.0f, -10.0f) * S;
        f.r = frand(2.0f, 3.5f) * fmaxf(0.6f, S);
        f.life = frand(5.0f, 10.0f);
        f.maxLife = f.life;
        f.noiseOffset = frand(0, 100.0f);
        fireflies.push_back(f);
    }
}

void NatureScene::spawnLightning() {
    if (lightnings.size() > 4) return;
    LightningEnt l;
    l.life = frand(0.15f, 0.35f);
    l.startX = frand(W * 0.08f, W * 0.92f);
    float cx = l.startX, cy = 0.0f;
    while (cy < H * 0.8f) {
        cy += frand(10.0f, 30.0f) * S;
        cx += frand(-40.0f, 40.0f) * S;
        l.points.push_back({ cx, cy });
    }
    lightnings.push_back(std::move(l));
    if (sound) sound->triggerSfx(SFX_THUNDER, 0.88f);
}

void NatureScene::spawnConstellation(int month1Based, int dayOfMonth, int forceIdx) {
    constellation.active = true;
    constellation.zodiacIdx = (forceIdx >= 0 && forceIdx < 12) ? forceIdx : getZodiacIndex(month1Based, dayOfMonth);
    constellation.baseX = frand(W * 0.1f, W * 0.82f);
    constellation.baseY = frand(H * 0.1f, H * 0.45f);
    constellation.scale = frand(1.5f, 2.5f) * S;
    constellation.state = 0;
    constellation.alpha = 0.0f;
    constellation.timer = 0.0f;
}

void NatureScene::triggerWindowSilhouette() {
    house.silhouetteType = (uint8_t)((esp_random() % 3) + 1);
    house.silhouetteTimer = frand(5.0f, 15.0f);
    house.isLightsOn = true;
}

void NatureScene::clearAllEvents() {
    weather = WEATHER_CLEAR;
    weatherLockedByRealApi = false;
    snowLevel = 0.0f;
    clouds.clear();
    contrails.clear();
    airplanes.clear();
    skywritings.clear();
    birds.clear();
    shootingStars.clear();
    meteorShowers.clear();
    fireflies.clear();
    lightnings.clear();
    fireworkDisplays.clear();
    fireworks.clear();
    animals.clear();
    loveEffects.clear();
    precipitations.clear();
    seasonalParticles.clear();
    insects.clear();
    owl.active = false;
    ufo.active = false;
    snowman.active = false;
    house.residents.clear();
    house.doorOpen = 0.0f;
    house.prevDoorWantOpen = false;
    house.ropeActive = false;
    house.tagSparkleTimer = 0.0f;
    house.silhouetteTimer = 0.0f;
    constellation.active = false;
    aurora.active = false;
    rainbow.active = false;
}

static ResidentEnt makeResident(const HouseState& h, ResidentStyle style, ResidentAction act, float exitDelaySec, int screenW) {
    ResidentEnt r;
    float s = screenW / 1280.0f;
    r.style = style;
    r.isChild = (style == STYLE_CHILD);
    r.action = act;
    r.role = ROLE_NONE;
    r.partnerIdx = -1;
    // Larger, clearly readable charming human scale!
    r.scale = (style == STYLE_CHILD ? 1.48f : (style == STYLE_MOM ? 1.96f : 2.12f)) * s;
    r.doorStepX = h.x;
    r.insideX = h.x + 7.5f * h.scale;
    r.x = r.insideX;
    r.baseY = h.y;
    r.y = r.baseY;
    r.state = 0;
    r.exitDelay = exitDelaySec;
    r.isVisible = false;
    r.walkBlend = 0.0f;
    r.facingLeft = true;
    r.faceDir = -1.0f;
    r.handHoldingDist = 18.0f * s;

    float minWalkX = screenW * 0.16f;
    float maxWalkX = screenW * 0.64f;
    float rndWalk = (110.0f + ((float)esp_random() / (float)UINT32_MAX) * 230.0f) * s;
    if (act == RES_ACT_WALK_L)      r.targetX = r.doorStepX - rndWalk;
    else if (act == RES_ACT_WALK_R) r.targetX = r.doorStepX + rndWalk * 0.45f;
    else                            r.targetX = r.doorStepX - 48.0f * s;
    r.targetX = constrain(r.targetX, minWalkX, screenW * 0.84f);
    if (act == RES_ACT_WALK_L) r.targetX = constrain(r.targetX, minWalkX, maxWalkX);
    r.wantsToWave = ((float)esp_random() / (float)UINT32_MAX) < 0.36f;
    return r;
}

void NatureScene::spawnHouseGroup(const char* type) {
    house.residents.clear();
    house.doorOpen = 0.0f;

    auto randAction = []() -> ResidentAction {
        float r = frand();
        if (r < 0.3f) return RES_ACT_JUMP;
        return (frand() < 0.7f) ? RES_ACT_WALK_L : RES_ACT_WALK_R;
    };

    if (strcmp(type, "parent_solo") == 0) {
        ResidentStyle st = (frand() < 0.5f) ? STYLE_DAD : STYLE_MOM;
        house.residents.push_back(makeResident(house, st, randAction(), 0.0f, W));
    } else if (strcmp(type, "child_solo") == 0) {
        house.residents.push_back(makeResident(house, STYLE_CHILD, randAction(), 0.0f, W));
    } else if (strcmp(type, "couple_walk") == 0) {
        // Leader (Mom, left) exits first; Follower (Dad, right) follows 0.55s later -> natural side-by-side hand-holding!
        ResidentEnt pL = makeResident(house, STYLE_MOM, RES_ACT_WALK_L, 0.0f,  W);
        ResidentEnt pR = makeResident(house, STYLE_DAD, RES_ACT_WALK_L, 0.55f, W);
        float pairGap = 4.7f * (pL.scale + pR.scale);
        pL.handHoldingDist = pairGap;
        pR.handHoldingDist = pairGap;
        pL.targetX = frand(W * 0.24f, W * 0.52f);
        pR.targetX = pL.targetX + pairGap;
        pL.role = ROLE_LEADER;   pL.partnerIdx = 1;
        pR.role = ROLE_FOLLOWER; pR.partnerIdx = 0;
        house.residents.push_back(pL);
        house.residents.push_back(pR);
    } else if (strcmp(type, "parent_child_walk") == 0) {
        ResidentStyle pStyle = (frand() < 0.5f) ? STYLE_MOM : STYLE_DAD;
        ResidentEnt c = makeResident(house, STYLE_CHILD, RES_ACT_WALK_L, 0.0f,  W);
        ResidentEnt p = makeResident(house, pStyle,      RES_ACT_WALK_L, 0.50f, W);
        float pairGap = 4.6f * (c.scale + p.scale);
        c.handHoldingDist = pairGap;
        p.handHoldingDist = pairGap;
        c.targetX = frand(W * 0.24f, W * 0.52f);
        p.targetX = c.targetX + pairGap;
        c.role = ROLE_LEADER;   c.partnerIdx = 1;
        p.role = ROLE_FOLLOWER; p.partnerIdx = 0;
        house.residents.push_back(c);
        house.residents.push_back(p);
    } else if (strcmp(type, "family_3") == 0) {
        ResidentEnt c = makeResident(house, STYLE_CHILD, RES_ACT_JUMP,   0.0f,  W);
        ResidentEnt m = makeResident(house, STYLE_MOM,   RES_ACT_WALK_L, 0.55f, W);
        ResidentEnt d = makeResident(house, STYLE_DAD,   RES_ACT_WALK_L, 1.05f, W);
        float pairGap = 4.7f * (m.scale + d.scale);
        m.handHoldingDist = pairGap;
        d.handHoldingDist = pairGap;
        m.targetX = frand(W * 0.30f, W * 0.50f);
        d.targetX = m.targetX + pairGap;
        c.targetX = m.targetX - 30.0f * S;
        m.role = ROLE_LEADER;   m.partnerIdx = 2;
        d.role = ROLE_FOLLOWER; d.partnerIdx = 1;
        house.residents.push_back(c);
        house.residents.push_back(m);
        house.residents.push_back(d);
    }
}

void NatureScene::spawnCoupleKiss() {
    house.residents.clear();
    house.doorOpen = 0.0f;
    house.ropeActive = false;
    // Choose a clearly visible open meadow spot in front of the house!
    float meetingX = frand(W * 0.38f, W * 0.56f);
    // Mom walks on left, Dad walks on right holding hands -> turn close face-to-face & truly kiss!
    ResidentEnt mom = makeResident(house, STYLE_MOM, RES_ACT_KISS_RIGHT, 0.0f,  W);
    ResidentEnt dad = makeResident(house, STYLE_DAD, RES_ACT_KISS_LEFT,  0.52f, W);
    float pairGap = 4.6f * (mom.scale + dad.scale);
    mom.handHoldingDist = pairGap;
    dad.handHoldingDist = pairGap;
    // Stand close enough so when leaning in, lips & faces genuinely touch!
    mom.targetX = meetingX - 5.25f * dad.scale;
    dad.targetX = meetingX + 5.25f * dad.scale;
    mom.role = ROLE_LEADER;   mom.partnerIdx = 1;
    dad.role = ROLE_FOLLOWER; dad.partnerIdx = 0;
    house.residents.push_back(mom);
    house.residents.push_back(dad);
}

void NatureScene::spawnFamilyJumpRope() {
    house.residents.clear();
    house.doorOpen = 0.0f;
    house.ropeActive = false;
    house.ropePhase = 0.0f;

    float centerX = frand(W * 0.34f, W * 0.50f);
    float halfSpan = 38.0f * S;

    ResidentEnt mom   = makeResident(house, STYLE_MOM,   RES_ACT_ROPE_TURN_L, 0.0f,  W);
    ResidentEnt child = makeResident(house, STYLE_CHILD, RES_ACT_ROPE_JUMP,   0.45f, W);
    ResidentEnt dad   = makeResident(house, STYLE_DAD,   RES_ACT_ROPE_TURN_R, 0.90f, W);

    mom.targetX   = centerX - halfSpan;
    child.targetX = centerX;
    dad.targetX   = centerX + halfSpan;

    house.residents.push_back(mom);
    house.residents.push_back(child);
    house.residents.push_back(dad);
}

void NatureScene::spawnFamilyTag() {
    house.residents.clear();
    house.doorOpen = 0.0f;
    house.ropeActive = false;
    house.tagSparkleTimer = 0.0f;

    ResidentStyle parentStyle = (frand() < 0.5f) ? STYLE_DAD : STYLE_MOM;
    ResidentEnt child  = makeResident(house, STYLE_CHILD, RES_ACT_TAG_PLAY, 0.0f,  W);
    ResidentEnt parent = makeResident(house, parentStyle, RES_ACT_TAG_PLAY, 0.45f, W);

    child.targetX  = frand(W * 0.24f, W * 0.36f);
    parent.targetX = child.targetX + 56.0f * S;
    child.partnerIdx  = 1;
    parent.partnerIdx = 0;
    // Start with Parent playfully chasing Child, then swap roles on every tag!
    child.isChaser  = false;
    parent.isChaser = true;
    child.tagCooldown = 0.8f;
    parent.tagCooldown = 0.8f;

    house.residents.push_back(child);
    house.residents.push_back(parent);
}

void NatureScene::spawnFamilyWatchFireworks() {
    house.residents.clear();
    house.doorOpen = 0.0f;
    house.ropeActive = false;

    float viewX = frand(W * 0.34f, W * 0.50f);
    // Mom (left) & Dad (right) hold hands while Child stands happily right beside them looking up at the fireworks!
    ResidentEnt mom   = makeResident(house, STYLE_MOM,   RES_ACT_WATCH_FIREWORKS, 0.0f,  W);
    ResidentEnt dad   = makeResident(house, STYLE_DAD,   RES_ACT_WATCH_FIREWORKS, 0.50f, W);
    ResidentEnt child = makeResident(house, STYLE_CHILD, RES_ACT_WATCH_FIREWORKS, 0.95f, W);

    float pairGap = 4.6f * (mom.scale + dad.scale);
    mom.handHoldingDist = pairGap;
    dad.handHoldingDist = pairGap;
    mom.targetX   = viewX;
    dad.targetX   = viewX + pairGap;
    child.targetX = viewX - 18.0f * S;

    mom.role = ROLE_LEADER;   mom.partnerIdx = 1;
    dad.role = ROLE_FOLLOWER; dad.partnerIdx = 0;

    house.residents.push_back(mom);
    house.residents.push_back(dad);
    house.residents.push_back(child);
}

void NatureScene::spawnFamilyRadioTaiso() {
    house.residents.clear();
    house.doorOpen = 0.0f;
    house.ropeActive = false;
    house.taisoActive = false;
    house.taisoTime = 0.0f;
    house.taisoLastCue = -1;

    float centerX = frand(W * 0.34f, W * 0.45f);
    float spacing = 24.0f * S;
    house.taisoRadioX = centerX - spacing - 20.0f * S;

    // Whole family lines up energetically across the morning meadow: Child (left), Mom (center), Dad (right)!
    ResidentEnt child = makeResident(house, STYLE_CHILD, RES_ACT_RADIO_TAISO, 0.00f, W);
    ResidentEnt mom   = makeResident(house, STYLE_MOM,   RES_ACT_RADIO_TAISO, 0.42f, W);
    ResidentEnt dad   = makeResident(house, STYLE_DAD,   RES_ACT_RADIO_TAISO, 0.84f, W);

    child.targetX = centerX - spacing;
    mom.targetX   = centerX;
    dad.targetX   = centerX + spacing;
    child.wantsToWave = true;

    house.residents.push_back(child);
    house.residents.push_back(mom);
    house.residents.push_back(dad);
}

void NatureScene::spawnRandomResidents() {
    // Cheerful morning Radio Taiso with the whole family (5:45 - 9:00 AM)!
    if (currentHourFloat >= 5.75f && currentHourFloat <= 9.0f && !isSevereWeather() && frand() < 0.35f) {
        spawnFamilyRadioTaiso();
        return;
    }
    if (snowLevel >= 0.30f && !snowman.active && frand() < 0.06f) {
        spawnFamilySnowman();
        return;
    }
    float r = frand();
    if (r < 0.24f)      spawnHouseGroup("parent_solo");
    else if (r < 0.41f) spawnHouseGroup("child_solo");
    else if (r < 0.60f) spawnHouseGroup("parent_child_walk");
    else if (r < 0.76f) spawnHouseGroup("family_3");
    else if (r < 0.785f) spawnCoupleKiss();      // Ultra-rare sweet moment (2.5%)
    else if (r < 0.895f) spawnFamilyJumpRope();
    else                 spawnFamilyTag();
}

void NatureScene::checkRandomEvents() {
    float r = frand();
    float hF = currentHourFloat;
    bool isN = (hF < 6.0f || hF >= 18.0f);

    if (weather == WEATHER_TYPHOON) {
        targetWindSpeed = frand(2.6f, 3.8f);
    } else if (weather == WEATHER_WINDY) {
        targetWindSpeed = frand(1.65f, 2.65f);
    } else if (weather == WEATHER_THUNDERSTORM) {
        targetWindSpeed = frand(1.2f, 1.9f);
    } else if (realWindOverride >= 0.0f) {
        targetWindSpeed = realWindOverride * frand(0.8f, 1.25f);
    } else {
        targetWindSpeed = frand(0.2f, 0.95f);
    }

    // Cloud spawning scaled by weather type
    float cloudProb = (weather == WEATHER_TYPHOON) ? 0.85f
                    : ((weather == WEATHER_CLOUDY || weather == WEATHER_THUNDERSTORM) ? 0.65f
                    : (weather == WEATHER_PARTLY_CLOUDY ? 0.45f : (isN ? 0.1f : 0.28f)));
    if (r < cloudProb) {
        spawnCloud(false, isSevereWeather());
        if (weather == WEATHER_TYPHOON && !clouds.empty()) clouds.back().speed = frand(48.0f, 82.0f) * S;
    }

    if (isN) {
        if (weather != WEATHER_CLOUDY && !isSevereWeather()) {
            // Truly rare celestial probabilities (called every 5s = 720x/hour):
            // Constellation: ~once per 100 min, Shooting Star: ~once per 24 min
            if (frand() < 0.0008f && !constellation.active) spawnConstellation(curMonth, curDay);
            if (frand() < 0.0035f) spawnShootingStar();
            bool isDeepNight = (hF < 4.0f || hF >= 22.0f);
            // Aurora: truly rare deep-night miracle (~once per 27h of deep night, min 12h cooldown)
            if (isDeepNight && auroraCooldown <= 0.0f && frand() < 0.00005f && !aurora.active) {
                spawnAurora();
                auroraCooldown = 43200.0f;
            }
            // Meteor shower: rare spectacle (~once per 17h of clear night, min 8h cooldown)
            if (meteorCooldown <= 0.0f && frand() < 0.00008f && meteorShowers.empty()) {
                spawnMeteorShower();
                meteorCooldown = 28800.0f;
            }
        }
        if (weather != WEATHER_TYPHOON && frand() < 0.010f) spawnNightAirplane();
        // Summer has fireflies & rare special evening fireworks (~once per 5.5h in summer evening, min 4h cooldown)
        float fireflyProb = (activeSeason == SEASON_SUMMER) ? 0.12f : (activeSeason == SEASON_WINTER ? 0.0f : 0.03f);
        if (!isWetWeather() && frand() < fireflyProb) {
            spawnFireflies(1 + (int)(esp_random() % 3));
        }
        if (activeSeason == SEASON_SUMMER && hF >= 19.5f && hF <= 21.5f && !isWetWeather() &&
            fireworkDisplays.empty() && fireworksCooldown <= 0.0f && frand() < 0.00025f) {
            spawnFireworksDisplay();
            fireworksCooldown = 14400.0f;
        }
        if (!isSevereWeather() && frand() < 0.014f) {
            float ar = frand();
            if (ar < 0.08f)      spawnAnimalPair();
            else if (ar < 0.24f) spawnAnimalFamily();
            else                 spawnGroundAnimal();
        }
        // Night Owl (~once per 90 min) & Seasonal Night Insects
        if (!isSevereWeather() && !owl.active && frand() < 0.0009f) {
            spawnOwl();
        }
        if (!isWetWeather() && activeSeason != SEASON_WINTER && frand() < 0.035f) {
            spawnInsect();
        }
        // MYTHIC ULTRA-RARE UFO Event on calm clear/partly-cloudy nights!
        // (~once per ~75 hours of clear night sky + strict 24-hour cooldown!)
        if (!ufo.active && ufoCooldown <= 0.0f && !isWetWeather() && weather <= WEATHER_PARTLY_CLOUDY &&
            house.residents.empty() && frand() < 0.000018f) {
            spawnUfoEvent(frand() < 0.30f);
            ufoCooldown = 86400.0f;
        }
    } else {
        if (!isSevereWeather() && frand() < 0.06f) spawnBirds(0, 0);
        if (!isSevereWeather() && frand() < 0.015f) {
            // Circle skywriting: truly rare daytime surprise (~once per 18+ hours!)
            if (frand() < 0.005f) spawnCircleSkywriting();
            else spawnAirplane();
        }
        if (!isSevereWeather() && frand() < 0.018f) {
            float ar = frand();
            if (ar < 0.14f)      spawnAnimalFamily();
            else if (ar < 0.22f) spawnAnimalPair();
            else                 spawnGroundAnimal();
        }
        // Seasonal Daytime Insects (Butterflies, Ladybugs, Cicadas, Grasshoppers!)
        if (!isWetWeather() && activeSeason != SEASON_WINTER && frand() < 0.05f) {
            spawnInsect();
        }
    }

    // Only auto-clear weather when NOT locked by real-time weather API
    if (!weatherLockedByRealApi && weather != WEATHER_CLEAR && frand() < 0.04f) {
        bool wasWet = isWetWeather();
        setWeather(WEATHER_CLEAR, false);
        if (wasWet && !isN && frand() < 0.45f) spawnRainbow();
    }
}

void NatureScene::updateSeasonalParticles(float dt) {
    bool isTyphoon = (weather == WEATHER_TYPHOON);
    bool isWindy   = (weather == WEATHER_WINDY) || (currentWindSpeed >= 1.35f);
    bool wantSeasonal = isTyphoon || isWindy ||
                        ((activeSeason == SEASON_SPRING || activeSeason == SEASON_AUTUMN || activeSeason == SEASON_SUMMER) &&
                         weather != WEATHER_THUNDERSTORM);
    if (wantSeasonal) {
        seasonalSpawnTimer -= dt;
        size_t maxP = isTyphoon ? 42 : (isWindy ? 36 : (activeSeason == SEASON_SUMMER ? 10 : 30));
        if (seasonalSpawnTimer <= 0.0f && seasonalParticles.size() < maxP) {
            if (isTyphoon)                          seasonalSpawnTimer = frand(0.06f, 0.16f);
            else if (isWindy)                       seasonalSpawnTimer = frand(0.14f, 0.34f);
            else if (activeSeason == SEASON_SUMMER) seasonalSpawnTimer = frand(2.2f, 5.5f);
            else                                    seasonalSpawnTimer = frand(0.28f, 0.75f);

            SeasonalParticle sp;
            sp.life = 0.0f;
            sp.maxLife = frand(6.0f, 12.0f);
            if (isTyphoon) {
                sp.kind = PARTICLE_LEAF;
                sp.x = W + frand(5.0f, 25.0f) * S;
                sp.y = frand(H * 0.12f, H * 0.88f);
                sp.vx = frand(-340.0f, -210.0f) * S;
                sp.vy = frand(-24.0f, 45.0f) * S;
                sp.phase = frand(0, 6.283f);
                sp.rotSpeed = frand(8.0f, 15.0f);
                sp.size = frand(3.0f, 5.2f) * S;
                sp.colorIdx = (uint8_t)(esp_random() % 3);
            } else {
                sp.kind = (activeSeason == SEASON_SPRING) ? PARTICLE_SAKURA : PARTICLE_LEAF;
                if (activeSeason == SEASON_SUMMER || frand() < 0.68f) {
                    sp.x = W * 0.90f + frand(-44.0f, 28.0f) * S;
                    sp.y = H * 0.56f - frand(6.0f, 44.0f) * S;
                } else {
                    sp.x = isWindy ? (W + 8.0f * S) : frand(0, (float)W);
                    sp.y = isWindy ? frand(H * 0.15f, H * 0.65f) : (-10.0f * S);
                }
                sp.vx = isWindy ? frand(-145.0f, -72.0f) * S : frand(-24.0f, -6.0f) * S;
                sp.vy = (sp.kind == PARTICLE_SAKURA ? frand(13.0f, 25.0f) : frand(18.0f, 34.0f)) * S;
                sp.phase = frand(0, 6.283f);
                sp.rotSpeed = isWindy ? frand(4.8f, 9.0f) : ((sp.kind == PARTICLE_SAKURA) ? frand(2.0f, 4.2f) : frand(2.6f, 4.8f));
                sp.size = (sp.kind == PARTICLE_SAKURA ? frand(2.2f, 3.6f) : frand(2.8f, 4.6f)) * S;
                sp.colorIdx = (uint8_t)(esp_random() % 3);
            }
            seasonalParticles.push_back(sp);
        }
    }

    // Realistic occasional snow clumps shedding from snow-laden tree boughs & house roof eaves!
    if (snowLevel > 0.25f) {
        snowShedTimer -= dt * (0.7f + currentWindSpeed * 0.8f);
        if (snowShedTimer <= 0.0f && seasonalParticles.size() < 46) {
            snowShedTimer = frand(2.0f, 5.2f) / fmaxf(0.5f, snowLevel);
            bool fromRoof = (frand() < 0.35f);
            float sx, sy, gndY;
            if (fromRoof) {
                float side = (frand() < 0.5f) ? -1.0f : 1.0f;
                sx = house.x + side * frand(22.0f, 50.0f) * house.scale;
                sy = house.y - frand(42.0f, 58.0f) * house.scale;
                gndY = house.y + frand(-1.5f, 3.5f) * S;
            } else {
                sx = W * 0.90f + frand(-34.0f, 26.0f) * S;
                sy = H * 0.56f - frand(14.0f, 42.0f) * S;
                gndY = (float)treeBaseY + frand(-3.5f, 4.5f) * S;
            }
            // Main falling snow clump (accelerates realistically & lands naturally right under the tree/house!)
            SeasonalParticle clump;
            clump.kind = PARTICLE_SNOW_CLUMP;
            clump.x = sx;
            clump.y = sy;
            clump.groundY = gndY;
            clump.vx = frand(-8.0f, 3.0f) * S - currentWindSpeed * 6.0f * S;
            clump.vy = frand(6.0f, 18.0f) * S;
            clump.phase = frand(0, 6.283f);
            clump.rotSpeed = frand(2.0f, 5.0f);
            clump.size = frand(2.6f, 4.4f) * S;
            clump.life = 0.0f;
            clump.maxLife = 3.5f;
            seasonalParticles.push_back(clump);

            // Trailing powdery snow dust puffs breaking off at detachment!
            int dustCnt = 2 + (int)(esp_random() % 3);
            for (int k = 0; k < dustCnt; ++k) {
                SeasonalParticle d;
                d.kind = PARTICLE_SNOW_DUST;
                d.x = sx + frand(-6.0f, 6.0f) * S;
                d.y = sy + frand(-3.0f, 4.0f) * S;
                d.groundY = gndY + frand(-2.0f, 3.0f) * S;
                d.vx = frand(-14.0f, 6.0f) * S - currentWindSpeed * 10.0f * S;
                d.vy = frand(12.0f, 28.0f) * S;
                d.phase = frand(0, 6.283f);
                d.rotSpeed = frand(1.5f, 3.5f);
                d.size = frand(1.2f, 2.3f) * S;
                d.life = 0.0f;
                d.maxLife = frand(1.3f, 2.4f);
                seasonalParticles.push_back(d);
            }
        }
    }

    for (size_t i = 0; i < seasonalParticles.size(); ++i) {
        auto& sp = seasonalParticles[i];
        sp.life += dt;
        sp.phase += dt * sp.rotSpeed;
        if (sp.kind == PARTICLE_SNOW_CLUMP) {
            // Real gravity drop + mid-fall powder shedding!
            sp.vy += 145.0f * S * dt;
            sp.x += (sp.vx - currentWindSpeed * 8.0f * S) * dt;
            sp.y += sp.vy * dt;
            if (sp.life > 0.16f && sp.life < 0.65f && frand() < 4.5f * dt && seasonalParticles.size() < 52) {
                SeasonalParticle d;
                d.kind = PARTICLE_SNOW_DUST;
                d.x = sp.x + frand(-2.5f, 2.5f) * S;
                d.y = sp.y;
                d.groundY = sp.groundY;
                d.vx = sp.vx * 0.4f + frand(-10.0f, 10.0f) * S;
                d.vy = sp.vy * 0.25f + frand(6.0f, 16.0f) * S;
                d.phase = frand(0, 6.283f);
                d.rotSpeed = 2.0f;
                d.size = frand(1.1f, 2.0f) * S;
                d.life = 0.0f;
                d.maxLife = frand(0.9f, 1.7f);
                seasonalParticles.push_back(d);
            }
            float landY = (sp.groundY > 10.0f) ? sp.groundY : (float)treeBaseY;
            if (sp.y >= landY || sp.life > sp.maxLife) {
                if (sp.y >= landY) {
                    // Soft powdery puff where the snow lands on the ground right under the tree/roof!
                    if (sound) sound->triggerSfx(SFX_SNOW_FALL, 0.72f);
                    if (seasonalParticles.size() < 54) {
                        for (int k = 0; k < 3; ++k) {
                            SeasonalParticle puff;
                            puff.kind = PARTICLE_SNOW_DUST;
                            puff.x = sp.x + frand(-4.0f, 4.0f) * S;
                            puff.y = landY - frand(0.5f, 2.0f) * S;
                            puff.groundY = landY + 2.5f * S;
                            puff.vx = frand(-18.0f, 18.0f) * S;
                            puff.vy = frand(-12.0f, -3.0f) * S;
                            puff.phase = frand(0, 6.283f);
                            puff.rotSpeed = 2.5f;
                            puff.size = frand(1.5f, 2.6f) * S;
                            puff.life = 0.0f;
                            puff.maxLife = frand(0.45f, 0.85f);
                            seasonalParticles.push_back(puff);
                        }
                    }
                }
                sp.alive = false;
            }
        } else if (sp.kind == PARTICLE_SNOW_DUST) {
            sp.vy += 22.0f * S * dt;
            sp.x += (sp.vx + fastSin(sp.phase) * 8.0f * S) * dt;
            sp.y += sp.vy * dt;
            float landY = (sp.groundY > 10.0f) ? sp.groundY : (float)(treeBaseY + 4);
            if (sp.y >= landY || sp.life > sp.maxLife) sp.alive = false;
        } else {
            // Realistic pendulum-rocking leaf / fluttering petal descent!
            float windPush = isTyphoon ? (currentWindSpeed * 45.0f * S) : (currentWindSpeed * 20.0f * S);
            float pendulumX = fastSin(sp.phase) * ((sp.kind == PARTICLE_LEAF) ? 26.0f : 15.0f) * S;
            float liftY = isTyphoon ? (fastSin(sp.phase * 1.3f) * 55.0f * S)
                                    : (-fabsf(fastSin(sp.phase)) * ((sp.kind == PARTICLE_LEAF) ? 10.0f : 5.0f) * S);
            sp.x += (sp.vx - windPush + pendulumX) * dt;
            sp.y += (sp.vy + liftY) * dt;
            if (sp.y > H + 15.0f || sp.y < -30.0f || sp.x < -30.0f || sp.x > W + 40.0f || sp.life > sp.maxLife) {
                sp.alive = false;
            }
        }
    }
    seasonalParticles.erase(std::remove_if(seasonalParticles.begin(), seasonalParticles.end(),
        [](const SeasonalParticle& p){ return !p.alive; }), seasonalParticles.end());
}

void NatureScene::updateHouse(float dt, bool isNight) {
    float hF = currentHourFloat;
    bool autoLights = (hF >= 17.0f && hF < house.bedTime) || (hF >= house.wakeTime && hF < 8.0f);
    house.isLightsOn = autoLights || (house.silhouetteTimer > 0.0f) || isSevereWeather();

    bool hasFireworks = !fireworkDisplays.empty() || !fireworks.empty();
    bool canSpawn = (!isNight || hasFireworks) && !isSevereWeather();
    // Signature 6:30 AM daily morning Radio Taiso (6:25 - 6:45 AM, once per day on calm mornings!)
    if (!isSevereWeather() && !isWetWeather() && house.residents.empty() &&
        hF >= 6.41f && hF <= 6.75f && house.lastMorningTaisoDay != curDay) {
        house.lastMorningTaisoDay = curDay;
        spawnFamilyRadioTaiso();
    } else if (canSpawn && house.residents.empty() && frand() < 0.006f * dt) {
        spawnRandomResidents();
    }
    if (isNight && house.isLightsOn && house.residents.empty() && house.silhouetteTimer <= 0.0f && frand() < 0.012f * dt) {
        house.silhouetteType = (uint8_t)((esp_random() % 3) + 1);
        house.silhouetteTimer = frand(5.0f, 15.0f);
    }
    if (house.silhouetteTimer > 0.0f) {
        house.silhouetteTimer = fmaxf(0.0f, house.silhouetteTimer - dt);
    }

    // Smooth centralized door open/close control
    bool wantDoorOpen = false;
    for (const auto& r : house.residents) {
        if (!r.alive) continue;
        if (r.state == 0 || r.state == 1 || r.state == 6 || r.state == 7) {
            wantDoorOpen = true;
            break;
        }
    }
    if (wantDoorOpen && !house.prevDoorWantOpen) {
        if (sound) sound->triggerSfx(SFX_DOOR_OPEN, 0.85f);
    } else if (!wantDoorOpen && house.prevDoorWantOpen) {
        if (sound) sound->triggerSfx(SFX_DOOR_CLOSE, 0.72f);
    }
    house.prevDoorWantOpen = wantDoorOpen;

    if (wantDoorOpen) house.doorOpen = fminf(1.0f, house.doorOpen + dt * 2.6f);
    else              house.doorOpen = fmaxf(0.0f, house.doorOpen - dt * 2.4f);

    if (house.tagSparkleTimer > 0.0f) {
        house.tagSparkleTimer = fmaxf(0.0f, house.tagSparkleTimer - dt);
    }

    // Check if Jump-Rope trio are all in position (state 4)
    bool allRopeReady = false;
    {
        int ropeReadyCnt = 0, ropeTotalCnt = 0;
        for (const auto& res : house.residents) {
            if (!res.alive) continue;
            if (res.action == RES_ACT_ROPE_TURN_L || res.action == RES_ACT_ROPE_TURN_R || res.action == RES_ACT_ROPE_JUMP) {
                ropeTotalCnt++;
                if (res.state == 4) ropeReadyCnt++;
            }
        }
        allRopeReady = (ropeTotalCnt == 3 && ropeReadyCnt == 3);
    }
    house.ropeActive = allRopeReady;
    if (house.ropeActive) {
        float prevPhase = house.ropePhase;
        house.ropePhase += dt * 5.2f;
        // Trigger subtle rope swish right as rope sweeps near ground (phase crosses PI/2 mod 2*PI)!
        float prevMod = fmodf(prevPhase, 6.2831853f);
        float curMod  = fmodf(house.ropePhase, 6.2831853f);
        if (prevMod < 1.57f && curMod >= 1.57f && sound) {
            sound->triggerSfx(SFX_ROPE_SWISH, 0.65f);
        }
    }

    // Check if whole family is lined up for Morning Radio Taiso (state 4)
    bool allTaisoReady = false;
    {
        int tReady = 0, tTotal = 0;
        for (const auto& res : house.residents) {
            if (!res.alive) continue;
            if (res.action == RES_ACT_RADIO_TAISO) {
                tTotal++;
                if (res.state == 4) tReady++;
            }
        }
        allTaisoReady = (tTotal >= 2 && tReady == tTotal);
    }
    house.taisoActive = allTaisoReady;
    if (house.taisoActive) {
        house.taisoTime += dt;
        int cue = (int)(house.taisoTime / 3.9f);
        if (cue != house.taisoLastCue && cue < 4) {
            house.taisoLastCue = cue;
            if (sound) sound->triggerSfx(SFX_RADIO_TAISO, 0.85f);
        }
    }

    bool wetNow = isWetWeather();

    for (size_t i = 0; i < house.residents.size(); ++i) {
        auto& r = house.residents[i];
        if (!r.alive) continue;

        ResidentEnt* partner = (r.partnerIdx >= 0 && r.partnerIdx < (int)house.residents.size() && house.residents[r.partnerIdx].alive)
                                   ? &house.residents[r.partnerIdx] : nullptr;

        float prevX = r.x;

        switch (r.state) {
            case 0: // Wait for door & staggered doorway exit
                r.isVisible = false;
                if (house.doorOpen >= 0.85f) {
                    if (r.exitDelay > 0.0f) {
                        r.exitDelay -= dt;
                    } else {
                        r.isVisible = true;
                        r.state = 1;
                        if (wetNow && !r.umbrellaOpenedSfx) {
                            r.umbrellaOpenedSfx = true;
                            bool handsBusy = (r.action == RES_ACT_ROPE_TURN_L || r.action == RES_ACT_ROPE_TURN_R ||
                                              r.action == RES_ACT_ROPE_JUMP || r.action == RES_ACT_TAG_PLAY ||
                                              r.action == RES_ACT_BUILD_SNOWMAN || r.action == RES_ACT_RADIO_TAISO);
                            bool shouldPlayUmb = !handsBusy && (r.role != ROLE_LEADER);
                            if (shouldPlayUmb && sound) sound->triggerSfx(SFX_UMBRELLA_OPEN, 0.80f);
                        }
                    }
                }
                break;

            case 1: // Step out through doorway smoothly
                r.isVisible = true;
                r.facingLeft = true;
                r.x -= 28.0f * S * dt;
                if (r.x <= r.doorStepX) {
                    r.x = r.doorStepX;
                    r.state = 3;
                }
                break;

            case 3: // Walk out to meadow destination (pairs walk cleanly side-by-side!)
                if (r.role == ROLE_FOLLOWER && partner) {
                    float desiredX = partner->x + r.handHoldingDist;
                    float diffX = desiredX - r.x;
                    float walkSpd = (r.action == RES_ACT_KISS_LEFT || r.action == RES_ACT_KISS_RIGHT) ? 40.0f : 32.0f;
                    float step = walkSpd * S * dt;
                    if (fabsf(diffX) <= step) r.x = desiredX;
                    else r.x += (diffX > 0.0f ? step : -step);
                    r.facingLeft = partner->facingLeft;
                    if (partner->state >= 4 && fabsf(r.x - desiredX) < 4.0f) {
                        r.state = 4;
                        if (r.action == RES_ACT_KISS_LEFT || r.action == RES_ACT_KISS_RIGHT) {
                            r.timer = 4.8f;
                            r.loveTimer = 0.35f;
                        } else {
                            r.timer = partner->timer;
                        }
                    }
                } else {
                    float diff = r.targetX - r.x;
                    float dir = (diff >= 0.0f) ? 1.0f : -1.0f;
                    float walkSpd = (r.action == RES_ACT_KISS_LEFT || r.action == RES_ACT_KISS_RIGHT) ? 36.0f
                                  : ((r.action == RES_ACT_ROPE_TURN_L || r.action == RES_ACT_ROPE_TURN_R ||
                                      r.action == RES_ACT_ROPE_JUMP || r.action == RES_ACT_TAG_PLAY ||
                                      r.action == RES_ACT_RADIO_TAISO) ? 42.0f : 28.0f);
                    r.x += dir * walkSpd * S * dt;
                    r.facingLeft = (dir < 0.0f);
                    if (fabsf(r.x - r.targetX) < 2.2f) {
                        r.x = r.targetX;
                        r.state = 4;
                        if (r.action == RES_ACT_KISS_LEFT || r.action == RES_ACT_KISS_RIGHT) {
                            r.timer = 4.8f;
                            r.loveTimer = 0.35f;
                        } else if (r.action == RES_ACT_ROPE_TURN_L || r.action == RES_ACT_ROPE_TURN_R || r.action == RES_ACT_ROPE_JUMP) {
                            r.timer = 9.5f;
                        } else if (r.action == RES_ACT_TAG_PLAY) {
                            r.timer = 11.5f;
                        } else if (r.action == RES_ACT_BUILD_SNOWMAN) {
                            r.timer = 24.0f; // driven by SnowmanState stages -> set to 2.2s upon completion!
                        } else if (r.action == RES_ACT_UFO_WATCH) {
                            r.timer = 40.0f;
                        } else if (r.action == RES_ACT_WATCH_FIREWORKS) {
                            r.timer = 6.0f;
                        } else if (r.action == RES_ACT_RADIO_TAISO) {
                            r.timer = 20.0f; // driven cleanly by synchronized house.taisoTime (0..16.2s)!
                        } else {
                            r.timer = hasFireworks ? frand(5.0f, 10.0f) : frand(1.8f, 3.8f);
                        }
                    }
                }
                break;

            case 4: // Pause / jump / kiss / jump-rope / tag!
                if (r.action == RES_ACT_JUMP) {
                    r.y = r.baseY - fabsf(sinf(r.animCycle * 0.85f)) * 12.0f * r.scale;
                } else if (r.action == RES_ACT_EXERCISE) {
                    r.y = r.baseY + fmaxf(0.0f, sinf(r.animCycle * 0.5f)) * 4.0f * r.scale;
                } else if (r.action == RES_ACT_ROPE_TURN_L) {
                    r.facingLeft = false; // Mom faces right toward Child & Dad
                    r.y = r.baseY;
                    bool anyLeaving = false;
                    for (const auto& o : house.residents) if (o.alive && o.state >= 5) anyLeaving = true;
                    if (!house.ropeActive && !anyLeaving) r.timer += dt;
                } else if (r.action == RES_ACT_ROPE_TURN_R) {
                    r.facingLeft = true;  // Dad faces left toward Child & Mom
                    r.y = r.baseY;
                    bool anyLeaving = false;
                    for (const auto& o : house.residents) if (o.alive && o.state >= 5) anyLeaving = true;
                    if (!house.ropeActive && !anyLeaving) r.timer += dt;
                } else if (r.action == RES_ACT_ROPE_JUMP) {
                    r.facingLeft = (sinf(house.ropePhase * 0.25f) > 0.0f);
                    if (house.ropeActive) {
                        // Joyful rhythmic hop timed right as the rope sweeps under Child's feet!
                        float sweep = fmaxf(0.0f, sinf(house.ropePhase));
                        float hop = powf(sweep, 1.35f);
                        r.y = r.baseY - hop * 11.5f * r.scale;
                    } else {
                        r.y = r.baseY;
                        bool anyLeaving = false;
                        for (const auto& o : house.residents) if (o.alive && o.state >= 5) anyLeaving = true;
                        if (!anyLeaving) r.timer += dt;
                    }
                } else if (r.action == RES_ACT_TAG_PLAY) {
                    if (partner && partner->state == 4) {
                        if (r.tagCooldown > 0.0f) r.tagCooldown = fmaxf(0.0f, r.tagCooldown - dt);
                        float minX = W * 0.16f;
                        float maxX = W * 0.65f;
                        float dxP = partner->x - r.x;
                        float dist = fabsf(dxP);
                        if (r.isChaser) {
                            // Energetic chaser ("鬼") sprints toward runner!
                            float chaseDir = (dxP >= 0.0f) ? 1.0f : -1.0f;
                            float spd = (r.tagCooldown > 1.0f) ? 20.0f : 86.0f; // brief pause after swap!
                            r.x += chaseDir * spd * S * dt;
                            r.facingLeft = (chaseDir < 0.0f);
                            r.y = r.baseY - fabsf(sinf(r.animCycle)) * 2.2f * r.scale;
                            // Caught runner -> TAG! Swap roles with playful sparkle & sound!
                            if (dist < 17.5f * S && r.tagCooldown <= 0.0f && partner->tagCooldown <= 0.0f) {
                                r.isChaser = false;
                                partner->isChaser = true;
                                r.tagCooldown = 1.65f;
                                partner->tagCooldown = 1.65f;
                                house.tagSparkleX = (r.x + partner->x) * 0.5f;
                                house.tagSparkleY = r.baseY - 19.0f * r.scale;
                                house.tagSparkleTimer = 0.60f;
                                if (sound) sound->triggerSfx(SFX_TAG_POP, 0.85f);
                            }
                        } else {
                            // Agile runner sprints away from chaser, dodging back across meadow at boundaries!
                            float fleeDir = (dxP >= 0.0f) ? -1.0f : 1.0f;
                            if (r.x <= minX + 18.0f * S && fleeDir < 0.0f) fleeDir = 1.0f;
                            if (r.x >= maxX - 18.0f * S && fleeDir > 0.0f) fleeDir = -1.0f;
                            float spd = (r.tagCooldown > 0.9f) ? 94.0f : 76.0f; // quick burst right after being freed!
                            r.x += fleeDir * spd * S * dt;
                            r.facingLeft = (fleeDir < 0.0f);
                            r.y = r.baseY - fabsf(sinf(r.animCycle)) * 2.4f * r.scale;
                        }
                        r.x = constrain(r.x, minX, maxX);
                    } else if (partner && partner->state < 4) {
                        r.y = r.baseY;
                        r.timer += dt; // ONLY wait while partner is still walking out to meadow!
                    } else {
                        // Partner already finished tag -> finish promptly too so nobody ever gets stuck!
                        r.y = r.baseY;
                        r.timer = fminf(r.timer, 0.05f);
                    }
                } else if (r.action == RES_ACT_BUILD_SNOWMAN) {
                    if (snowman.active && snowman.stage < 4) {
                        // Keep timer alive while actively rolling/lifting/decorating!
                        r.timer = fmaxf(r.timer, 2.5f);
                        r.y = r.baseY;
                    } else {
                        // Finished snowman -> joyful celebratory hops before walking home!
                        r.facingLeft = (r.x > snowman.x);
                        r.y = r.baseY - fabsf(sinf(r.animCycle * 0.9f)) * 8.5f * r.scale;
                    }
                } else if (r.action == RES_ACT_UFO_WATCH) {
                    r.facingLeft = (r.x > ufo.x);
                    if (!ufo.active) {
                        r.timer = 0.0f;
                    } else if (ufo.isAbductionScare && ufo.phase == 2) {
                        if (i == 0) {
                            // Parent directly under yellow beam gets lifted into midair, then safely dropped back down!
                            r.y = r.baseY - ufo.humanLiftY;
                        } else {
                            // Child beside them hops in startled surprise!
                            r.y = r.baseY - fabsf(sinf(ufo.lightPhase * 3.2f)) * 5.0f * r.scale;
                        }
                    } else if (!ufo.isAbductionScare && ufo.phase == 3) {
                        // Child & Parent jump & play joyfully together with the Grey Alien!
                        float hopH = (r.style == STYLE_CHILD) ? 12.5f : 7.0f;
                        float phaseOff = (r.style == STYLE_CHILD) ? 0.5f : 1.4f;
                        r.y = r.baseY - fabsf(sinf(ufo.phaseTimer * 5.2f + phaseOff)) * hopH * r.scale;
                        r.facingLeft = (r.x > ufo.alienX);
                    } else {
                        r.y = r.baseY;
                    }
                } else if (r.action == RES_ACT_WATCH_FIREWORKS) {
                    // Stand close together gazing warmly up at the fireworks until the show ends!
                    r.facingLeft = (r.x > W * 0.44f);
                    if (hasFireworks) {
                        r.timer = fmaxf(r.timer, 2.2f);
                        // Gentle happy excited hops from Child when fireworks burst!
                        if (r.style == STYLE_CHILD && !fireworks.empty()) {
                            r.y = r.baseY - fabsf(sinf(r.animCycle * 0.7f)) * 4.5f * r.scale;
                        } else {
                            r.y = r.baseY;
                        }
                    } else {
                        r.y = r.baseY;
                    }
                } else if (r.action == RES_ACT_RADIO_TAISO) {
                    // Synchronized energetic 4-exercise Morning Radio Taiso + deep breath!
                    if (house.taisoActive) {
                        float tt = house.taisoTime;
                        float childBoost = r.isChild ? 1.25f : 1.0f;
                        if (tt < 4.0f) {
                            // Exercise 1: Big overhead stretch on tiptoes!
                            float st = fmaxf(0.0f, sinf(tt * 3.1415926f * 0.5f));
                            r.y = r.baseY - st * 1.8f * r.scale;
                        } else if (tt < 8.0f) {
                            // Exercise 2: Rhythmic knee bends & arm swings!
                            r.y = r.baseY;
                        } else if (tt < 12.0f) {
                            // Exercise 3: Side torso stretches (left / right)!
                            r.y = r.baseY;
                        } else if (tt < 15.0f) {
                            // Exercise 4: Energetic jumping jacks!
                            float jp = fmaxf(0.0f, sinf((tt - 12.0f) * 3.1415926f * 2.666f));
                            r.y = r.baseY - powf(jp, 1.25f) * 10.5f * r.scale * childBoost;
                        } else {
                            // Finish: Deep refreshing morning breath!
                            r.y = r.baseY;
                        }
                        if (tt >= 16.2f) {
                            r.timer = 0.0f;
                        } else {
                            r.timer = fmaxf(r.timer, 1.0f);
                        }
                    } else {
                        bool anyLeaving = false;
                        for (const auto& o : house.residents) if (o.alive && o.state >= 5) anyLeaving = true;
                        r.y = r.baseY;
                        if (!anyLeaving) r.timer += dt;
                        else r.timer = 0.0f;
                    }
                } else if (r.action == RES_ACT_KISS_LEFT || r.action == RES_ACT_KISS_RIGHT) {
                    r.facingLeft = (r.action == RES_ACT_KISS_LEFT);
                    if (partner) {
                        float center = (r.targetX + partner->targetX) * 0.5f;
                        // Stand genuinely close so faces/lips meet warmly when leaning in!
                        float targetPos = (r.action == RES_ACT_KISS_RIGHT)
                                              ? (center - 5.25f * partner->scale)
                                              : (center + 5.25f * r.scale);
                        r.x += (targetPos - r.x) * fminf(1.0f, dt * 8.0f);
                    }
                    float targetLean = (r.timer < 4.1f && r.timer > 0.65f) ? 1.0f : 0.0f;
                    r.kissLean += (targetLean - r.kissLean) * fminf(1.0f, dt * 5.2f);

                    if (r.action == RES_ACT_KISS_LEFT && r.timer < 3.9f && r.timer > 0.65f) {
                        r.loveTimer -= dt;
                        if (r.loveTimer <= 0.0f) {
                            r.loveTimer = 0.78f;
                            float midX = partner ? (r.x + partner->x) * 0.5f : (r.x - 5.5f * r.scale);
                            LoveEffectEnt lv;
                            lv.x = midX + frand(-4.0f, 4.0f) * S;
                            lv.y = r.y - 23.5f * r.scale;
                            lv.age = 0.0f;
                            lv.maxAge = 2.4f;
                            lv.baseScale = frand(0.78f, 1.12f);
                            lv.swayPhase = frand(0.0f, 6.283f);
                            lv.alive = true;
                            loveEffects.push_back(lv);
                        }
                    }
                }
                r.timer -= dt;
                if (r.timer <= 0.0f) {
                    r.y = r.baseY;
                    r.kissLean = 0.0f;
                    // After Tag, Child lingers playfully wanting to keep playing until Parent calls them home!
                    if (r.action == RES_ACT_TAG_PLAY && r.isChild && partner && partner->alive && partner->state < 6) {
                        r.state = 11;
                        r.timer = 7.5f;
                    } else {
                        r.state = 5;
                    }
                }
                break;

            case 5: // Walk home side-by-side WITHOUT ever crossing through partner!
                r.kissLean = fmaxf(0.0f, r.kissLean - dt * 5.0f);
                r.y = r.baseY;
                // Parent heading home after Tag notices Child lingering -> turns back & calls "Hey, let's go home!"
                if (r.action == RES_ACT_TAG_PLAY && !r.isChild && partner && partner->alive && partner->state == 11) {
                    if ((r.x - partner->x) >= 44.0f * S || r.x >= r.doorStepX - 30.0f * S) {
                        r.state = 12;
                        r.waveTimer = 3.2f;
                        r.facingLeft = (partner->x < r.x);
                        if (sound) sound->triggerSfx(SFX_TAG_POP, 0.55f);
                        break;
                    }
                }
                if (r.role == ROLE_FOLLOWER && partner) {
                    // Follower is ALREADY on the right (closer to house) -> walks directly to doorStepX!
                    float diffR = r.doorStepX - r.x;
                    float dirR = (diffR >= 0.0f) ? 1.0f : -1.0f;
                    r.facingLeft = (dirR < 0.0f);
                    // Wait smoothly if partner hasn't finished turning yet
                    if (fabsf(r.faceDir - dirR) < 0.45f) {
                        r.x += dirR * 28.0f * S * dt;
                    }
                    if (fabsf(r.x - r.doorStepX) < 2.5f) {
                        r.x = r.doorStepX;
                        r.state = 6;
                    }
                } else if (r.role == ROLE_LEADER && partner) {
                    // Leader stays smoothly on the LEFT of Follower, holding hands all the way back!
                    float desiredX = (partner->state >= 6) ? r.doorStepX : (partner->x - r.handHoldingDist);
                    float diffR = desiredX - r.x;
                    float dirR = (diffR >= 0.0f) ? 1.0f : -1.0f;
                    r.facingLeft = (partner->state >= 6) ? (dirR < 0.0f) : partner->facingLeft;
                    float step = 30.0f * S * dt;
                    if (fabsf(r.faceDir - (r.facingLeft ? -1.0f : 1.0f)) < 0.45f) {
                        if (fabsf(diffR) <= step) r.x = desiredX;
                        else r.x += (diffR > 0.0f ? step : -step);
                    }
                    if (partner->state >= 6 && fabsf(r.x - r.doorStepX) < 2.5f) {
                        r.x = r.doorStepX;
                        if (r.wantsToWave) { r.state = 10; r.waveTimer = 2.15f; }
                        else               { r.state = 6; }
                    }
                } else {
                    float diffR = r.doorStepX - r.x;
                    float dirR = (diffR >= 0.0f) ? 1.0f : -1.0f;
                    r.facingLeft = (dirR < 0.0f);
                    if (fabsf(r.faceDir - dirR) < 0.45f) {
                        r.x += dirR * 28.0f * S * dt;
                    }
                    if (fabsf(r.x - r.doorStepX) < 2.5f) {
                        r.x = r.doorStepX;
                        if (r.wantsToWave) { r.state = 10; r.waveTimer = 2.15f; }
                        else               { r.state = 6; }
                    }
                }
                break;

            case 10: // Turn toward the viewer (front-facing!) and wave goodbye warmly before stepping inside!
                r.facingLeft = false;
                r.waveTimer -= dt;
                if (r.waveTimer <= 0.0f) r.state = 6;
                break;

            case 11: // Child lingers playfully after Tag ("I still want to play!") looking away from house
                r.facingLeft = true;
                r.y = r.baseY - fabsf(sinf(r.animCycle * 0.65f)) * 4.2f * r.scale;
                r.timer -= dt;
                if ((partner && partner->state == 12 && partner->waveTimer < 2.65f) ||
                    !partner || !partner->alive || partner->state >= 6 || r.timer <= 0.0f) {
                    r.y = r.baseY;
                    r.state = 13;
                }
                break;

            case 12: // Parent stops, turns toward lingering Child, waves & calls "Hey, time to go home!"
                r.y = r.baseY;
                r.facingLeft = (partner && partner->x < r.x);
                r.waveTimer -= dt;
                if (!partner || !partner->alive ||
                    (partner->state == 13 && fabsf(r.x - partner->x) < 18.0f * S) ||
                    partner->state == 5 || r.waveTimer <= 0.0f) {
                    r.state = 5;
                }
                break;

            case 13: // Child turns & sprints happily to join Parent, then both walk home together!
                {
                    float goalX = (partner && partner->alive && (partner->state == 12 || partner->state == 5))
                                      ? (partner->x - 13.0f * S) : r.doorStepX;
                    float diffC = goalX - r.x;
                    float dirC = (diffC >= 0.0f) ? 1.0f : -1.0f;
                    r.facingLeft = (dirC < 0.0f);
                    if (fabsf(r.faceDir - dirC) < 0.55f) {
                        r.x += dirC * 68.0f * S * dt;
                    }
                    r.y = r.baseY - fabsf(sinf(r.animCycle)) * 2.1f * r.scale;
                    if (fabsf(r.x - goalX) < 5.0f * S || r.x >= r.doorStepX - 4.0f * S) {
                        r.y = r.baseY;
                        r.state = 5;
                    }
                }
                break;

            case 6: // Wait briefly for door to swing open
                r.facingLeft = false;
                if (house.doorOpen >= 0.85f) r.state = 7;
                break;

            case 7: // Step smoothly back inside
                r.facingLeft = false;
                r.x += 24.0f * S * dt;
                if (r.x >= r.insideX) {
                    r.isVisible = false;
                    r.alive = false;
                }
                break;
        }

        // Smooth facing turn interpolation (-1.0 left <-> 0.0 front toward viewer <-> +1.0 right) & smooth walkBlend!
        float targetFace = ((r.state == 4 && r.action == RES_ACT_RADIO_TAISO) || r.state == 10)
                               ? 0.0f : (r.facingLeft ? -1.0f : 1.0f);
        r.faceDir += (targetFace - r.faceDir) * fminf(1.0f, dt * 8.5f);

        float actualSpeed = fabsf(r.x - prevX) / fmaxf(0.001f, dt);
        bool actuallyWalking = (actualSpeed > 2.5f * S) && r.isVisible;
        r.walkBlend += ((actuallyWalking ? 1.0f : 0.0f) - r.walkBlend) * fminf(1.0f, dt * 9.0f);
        if (actuallyWalking || r.state == 4 || r.state == 10 || r.state == 11 || r.state == 12 || r.state == 13) {
            float cycleRate = actuallyWalking ? (7.5f + actualSpeed / (8.5f * S)) : 9.0f;
            r.animCycle += dt * cycleRate;
        }
    }

    bool anyAlive = false;
    for (const auto& r : house.residents) if (r.alive) { anyAlive = true; break; }
    if (!anyAlive) {
        house.residents.clear();
    }
}

void NatureScene::update(float dt, float hourFloat, int month1Based, int dayOfMonth,
                         SeasonType seasonSetting, bool southernHemisphere) {
    currentHourFloat = hourFloat;
    curMonth = month1Based;
    curDay = dayOfMonth;
    activeSeason = (seasonSetting == SEASON_AUTO)
                       ? computeSeasonFromDate(month1Based, southernHemisphere)
                       : seasonSetting;

    bool isN = (hourFloat < 6.0f || hourFloat >= 18.0f);

    float targetNight = isN ? 1.0f : 0.0f;
    if (hourFloat >= 5.25f && hourFloat <= 6.5f) targetNight = 1.0f - (hourFloat - 5.25f) / 1.25f;
    else if (hourFloat >= 17.5f && hourFloat <= 18.75f) targetNight = (hourFloat - 17.5f) / 1.25f;
    nightBlend += (targetNight - nightBlend) * fminf(1.0f, dt * 4.0f);

    // Smooth atmospheric blends for all 8 weather types
    float tCloudy = (weather == WEATHER_CLOUDY) ? 0.78f : (weather == WEATHER_PARTLY_CLOUDY ? 0.25f : 0.0f);
    float tFog    = (weather == WEATHER_FOG) ? 0.85f : (weather == WEATHER_TYPHOON ? 0.35f : 0.0f);
    float tRain   = (weather == WEATHER_RAIN) ? 0.90f : (weather == WEATHER_DRIZZLE ? 0.55f : 0.0f);
    float tStorm  = (weather == WEATHER_TYPHOON) ? 1.0f : ((weather == WEATHER_THUNDERSTORM) ? 0.92f : 0.0f);

    float k = fminf(1.0f, dt * 1.5f);
    cloudyBlend   += (tCloudy - cloudyBlend) * k;
    fogBlend      += (tFog    - fogBlend) * k;
    rainSkyBlend  += (tRain   - rainSkyBlend) * k;
    stormSkyBlend += (tStorm  - stormSkyBlend) * k;
    fogScroll     += dt * 12.0f * S;

    updateSkyLut(hourFloat);

    windOffset += dt;
    if (windGustBoost > 0.0f) {
        windGustBoost = fmaxf(0.0f, windGustBoost - dt * 0.22f);
    }
    float effTargetWind = fmaxf(targetWindSpeed, windGustBoost);
    currentWindSpeed += (effTargetWind - currentWindSpeed) * fminf(1.0f, dt * 1.4f);

    if (ufoCooldown > 0.0f)       ufoCooldown       = fmaxf(0.0f, ufoCooldown - dt);
    if (auroraCooldown > 0.0f)    auroraCooldown    = fmaxf(0.0f, auroraCooldown - dt);
    if (meteorCooldown > 0.0f)    meteorCooldown    = fmaxf(0.0f, meteorCooldown - dt);
    if (fireworksCooldown > 0.0f) fireworksCooldown = fmaxf(0.0f, fireworksCooldown - dt);

    randomEventTimer += dt;
    if (randomEventTimer >= 5.0f) {
        randomEventTimer -= 5.0f;
        checkRandomEvents();
    }

    // Lightning ONLY during real Thunderstorm or Typhoon (never random lightning in plain calm Rain!)
    if (weather == WEATHER_THUNDERSTORM && frand() < 0.45f * dt) spawnLightning();
    else if (weather == WEATHER_TYPHOON && frand() < 0.25f * dt) spawnLightning();

    // Snow accumulation / winter mountain frost baseline / melting
    float minSnow = (activeSeason == SEASON_WINTER) ? 0.35f : 0.0f;
    if (weather == WEATHER_SNOW) {
        if (snowLevel < 1.0f) snowLevel += dt * 0.025f;
    } else {
        if (snowLevel > minSnow) snowLevel = fmaxf(minSnow, snowLevel - dt * 0.002f);
        else if (snowLevel < minSnow) snowLevel = fminf(minSnow, snowLevel + dt * 0.04f);
    }
    snowLevel = constrain(snowLevel, 0.0f, 1.0f);

    for (auto& s : stars) s.tm += dt * s.sp;

    if (constellation.active) {
        if (constellation.state == 0) {
            constellation.alpha += dt * 0.28f;
            if (constellation.alpha >= 1.0f) { constellation.alpha = 1.0f; constellation.state = 1; constellation.timer = 10.0f; }
        } else if (constellation.state == 1) {
            constellation.timer -= dt;
            if (constellation.timer <= 0.0f) constellation.state = 2;
        } else {
            constellation.alpha -= dt * 0.28f;
            if (constellation.alpha <= 0.0f) constellation.active = false;
        }
    }

    if (aurora.active) {
        aurora.time += dt;
        if (aurora.time > aurora.duration) aurora.active = false;
    }

    if (rainbow.active) {
        rainbow.timer += dt;
        if (rainbow.timer < 2.0f) rainbow.alpha = rainbow.timer * 0.5f;
        else if (rainbow.timer > 18.0f) rainbow.alpha = (20.0f - rainbow.timer) * 0.5f;
        else rainbow.alpha = 1.0f;
        if (rainbow.timer > rainbow.duration) rainbow.active = false;
    }

    updateHouse(dt, isN);
    updateSeasonalParticles(dt);
    updateWildlifeAndSpecials(dt, isN);

    for (auto& c : clouds) {
        c.x += c.speed * dt;
        if (c.x > W + 240.0f * c.scale) c.alive = false;
    }
    clouds.erase(std::remove_if(clouds.begin(), clouds.end(), [](const CloudEnt& e){ return !e.alive; }), clouds.end());

    for (auto& p : contrails) {
        p.age += dt;
        if (p.age > p.maxAge) p.alive = false;
        p.size += dt * 0.3f * S;
        p.y += dt * 1.0f * S;
    }
    contrails.erase(std::remove_if(contrails.begin(), contrails.end(), [](const ContrailEnt& e){ return !e.alive; }), contrails.end());

    for (auto& a : airplanes) {
        a.x += a.speed * dt;
        if (a.hasContrail) {
            a.contrailTimer += dt;
            if (a.contrailTimer > 0.08f) {
                a.contrailTimer = 0.0f;
                if (contrails.size() < 450) {
                    contrails.push_back({ a.x - 28.0f * S * a.direction, a.y + 1.0f * S, 0.0f, frand(12.0f, 16.0f), frand(3.0f, 5.2f) * S, true });
                }
            }
        }
        if ((a.direction == 1 && a.x > W + 120.0f * S) || (a.direction == -1 && a.x < -120.0f * S)) a.alive = false;
    }
    airplanes.erase(std::remove_if(airplanes.begin(), airplanes.end(), [](const AirplaneEnt& e){ return !e.alive; }), airplanes.end());

    for (auto& c : skywritings) {
        c.contrailAccum += dt;
        bool emit = (c.contrailAccum >= 0.03f);
        if (emit) c.contrailAccum = 0.0f;

        if (c.phase == 0) {
            if (c.px < c.centerX) c.px += c.speed * dt;
            else { c.phase = 1; c.circleT = 3.14159265f * 0.5f; }
        } else if (c.phase == 1) {
            c.circleT += dt * (c.speed / c.radius);
            if (c.circleT > 3.14159265f * 2.5f) c.phase = 2;
            else {
                float th = c.circleT - 3.14159265f * 0.5f;
                float nx = c.centerX + c.radius * sinf(th);
                float ny = c.centerY + c.radius * cosf(th);
                c.angle = atan2f(ny - c.py, nx - c.px);
                c.px = nx; c.py = ny;
            }
        } else {
            c.px += c.speed * dt;
            c.angle += (0.0f - c.angle) * fminf(1.0f, dt * 8.0f);
            if (c.px > W + 200.0f * S) c.alive = false;
        }
        if (emit && contrails.size() < 450) {
            float tailX = c.px - cosf(c.angle) * 20.0f * S;
            float tailY = c.py - sinf(c.angle) * 20.0f * S;
            contrails.push_back({ tailX, tailY, 0.0f, frand(12.0f, 16.0f), frand(3.0f, 5.2f) * S, true });
        }
    }
    skywritings.erase(std::remove_if(skywritings.begin(), skywritings.end(), [](const CircleSkywritingEnt& e){ return !e.alive; }), skywritings.end());

    for (auto& b : birds) {
        if (b.delay > 0.0f) { b.delay -= dt; continue; }
        b.visible = true;
        b.x += b.speed * dt;

        // Clean natural flap-and-glide state cycle (no double-trigger!)
        bool wasGliding = (b.glideTimer > 0.0f);
        b.glideTimer -= dt;
        if (wasGliding && b.glideTimer <= 0.0f) {
            b.glideTimer = frand(-2.8f, -1.6f); // switch to flapping
        } else if (!wasGliding && b.glideTimer <= -2.7f && b.species != 2) {
            b.glideTimer = (b.species == 1) ? frand(0.9f, 1.7f) : frand(0.55f, 1.1f); // switch to gliding
        }
        float targetGlide = (b.glideTimer > 0.0f) ? 1.0f : 0.0f;
        b.glideBlend += (targetGlide - b.glideBlend) * fminf(1.0f, dt * 6.0f);

        // Advance wingbeat smoothly (slows to rest during glide)
        b.wingPhase += dt * b.flapFreq * (1.0f - b.glideBlend * 0.85f);

        // Aerodynamic vertical lift + gentle spring back to cruise altitude
        float altRestore = (b.cruiseY - b.y) * 1.2f;
        float liftVy = -cosf(b.wingPhase) * 16.0f * b.scale * (1.0f - b.glideBlend)
                       + (b.glideBlend * 4.0f * b.scale)
                       + sinf(b.x * 0.012f + b.flapFreq) * 4.0f * b.scale
                       + altRestore;
        b.vy += (liftVy - b.vy) * fminf(1.0f, dt * 7.5f);
        b.y += b.vy * dt;
        b.y = constrain(b.y, H * 0.06f, H * 0.52f);

        if (b.x < -160.0f * S || b.x > W + 160.0f * S) b.alive = false;
    }
    birds.erase(std::remove_if(birds.begin(), birds.end(), [](const BirdEnt& e){ return !e.alive; }), birds.end());

    for (auto& m : meteorShowers) {
        m.duration -= dt;
        if (m.duration <= 0.0f) m.alive = false;
        m.spawnTimer -= dt;
        if (m.spawnTimer <= 0.0f) { spawnShootingStar(); m.spawnTimer = frand(0.1f, 0.4f); }
    }
    meteorShowers.erase(std::remove_if(meteorShowers.begin(), meteorShowers.end(), [](const MeteorShowerEnt& e){ return !e.alive; }), meteorShowers.end());

    for (auto& s : shootingStars) {
        s.x += cosf(s.angle) * s.speed * dt;
        s.y += sinf(s.angle) * s.speed * dt;
        s.len = fminf(200.0f * S, s.len + dt * 500.0f * S);
        if (s.x > W + 220.0f * S || s.y > H + 50.0f) s.alive = false;
    }
    shootingStars.erase(std::remove_if(shootingStars.begin(), shootingStars.end(), [](const ShootingStarEnt& e){ return !e.alive; }), shootingStars.end());

    for (auto& f : fireflies) {
        f.life -= dt;
        if (f.life <= 0.0f) f.alive = false;
        f.noiseOffset += dt;
        f.vx += sinf(f.noiseOffset * 1.8f) * 26.0f * S * dt;
        f.vy += cosf(f.noiseOffset * 2.4f) * 16.0f * S * dt;
        // Softly keep fireflies hovering over the meadow & tree zone
        if (f.y < H * 0.46f) f.vy += 28.0f * S * dt;
        if (f.y > H * 0.90f) f.vy -= 28.0f * S * dt;
        f.vx = constrain(f.vx, -38.0f * S, 38.0f * S);
        f.vy = constrain(f.vy, -24.0f * S, 20.0f * S);
        f.x += f.vx * dt;
        f.y += f.vy * dt;
    }
    fireflies.erase(std::remove_if(fireflies.begin(), fireflies.end(), [](const FireflyEnt& e){ return !e.alive; }), fireflies.end());

    for (auto& l : lightnings) { l.life -= dt; if (l.life <= 0.0f) l.alive = false; }
    lightnings.erase(std::remove_if(lightnings.begin(), lightnings.end(), [](const LightningEnt& e){ return !e.alive; }), lightnings.end());

    for (auto& d : fireworkDisplays) {
        d.timer += dt;
        if (d.timer > d.duration) d.alive = false;
        d.nextLaunch -= dt;
        if (d.nextLaunch <= 0.0f) {
            if (fireworks.size() < 16) {
                FireworkEnt fw;
                // Launch naturally from BEHIND the distant hills/mountains high up into the open sky!
                fw.x = frand(W * 0.14f, W * 0.86f);
                fw.y = H * 0.62f;
                fw.targetY = frand(H * 0.08f, H * 0.34f);
                fw.speed = frand(360.0f, 520.0f) * S;
                fw.color565 = hslToRgb565(frand(0.0f, 360.0f), 1.0f, 0.62f);
                unpack565(fw.color565, fw.cr, fw.cg, fw.cb);
                fireworks.push_back(std::move(fw));
                if (sound) sound->triggerSfx(SFX_FIREWORK_LAUNCH, 0.78f);
            }
            d.nextLaunch = frand(0.7f, 2.1f);
        }
    }
    fireworkDisplays.erase(std::remove_if(fireworkDisplays.begin(), fireworkDisplays.end(), [](const FireworksDisplayEnt& e){ return !e.alive; }), fireworkDisplays.end());

    for (auto& fw : fireworks) {
        if (!fw.exploding) {
            fw.y -= fw.speed * dt;
            fw.speed *= powf(0.98f, dt * 60.0f);
            if (fw.y <= fw.targetY || fw.speed < 50.0f * S) {
                fw.exploding = true;
                if (sound) sound->triggerSfx(SFX_FIREWORK_BOOM, 0.88f);
                int count = 52 + (int)(esp_random() % 36);
                fw.particles.reserve(count);
                for (int i = 0; i < count; ++i) {
                    float ang = (i < 24) ? ((float)i * (6.283185f / 24.0f) + frand(-0.08f, 0.08f)) : frand(0, 6.283185f);
                    float sp = (i < 24) ? frand(145.0f, 195.0f) * S : frand(45.0f, 165.0f) * S;
                    float lf = frand(1.2f, 2.3f);
                    fw.particles.push_back({ fw.x, fw.y, cosf(ang) * sp, sinf(ang) * sp, lf, lf });
                }
            }
        } else {
            bool anyAlive = false;
            float drag = powf(0.955f, dt * 60.0f);
            for (auto& p : fw.particles) {
                p.vx *= drag; p.vy *= drag;
                p.x += p.vx * dt; p.y += p.vy * dt; p.vy += 68.0f * S * dt; p.life -= dt;
                if (p.life > 0.0f) anyAlive = true;
            }
            if (!anyAlive) fw.alive = false;
        }
    }
    fireworks.erase(std::remove_if(fireworks.begin(), fireworks.end(), [](const FireworkEnt& e){ return !e.alive; }), fireworks.end());

    // Ground Animals: smooth walkBlend, smooth faceDir turning, family/herd trailing & affectionate cheek-nuzzling + hearts!
    auto findAnimalById = [&](uint32_t id) -> GroundAnimalEnt* {
        if (id == 0) return nullptr;
        for (auto& an : animals) if (an.alive && an.entityId == id) return &an;
        return nullptr;
    };

    // Detect close opposite-sex pairs OR playful babies -> trigger affectionate cheek-rubbing (すりすり＆ハート)!
    for (size_t i = 0; i < animals.size(); ++i) {
        auto& a = animals[i];
        if (!a.alive) continue;
        if (a.nuzzleCooldown > 0.0f) a.nuzzleCooldown = fmaxf(0.0f, a.nuzzleCooldown - dt);
        if (a.actionState == 3 || a.nuzzleCooldown > 0.0f) continue;
        if (a.x < W * 0.08f || a.x > W * 0.92f) continue;

        for (size_t j = i + 1; j < animals.size(); ++j) {
            auto& b = animals[j];
            if (!b.alive || b.actionState == 3 || b.nuzzleCooldown > 0.0f) continue;
            bool sameSpecies = (a.type == b.type);
            bool bondedPair  = (a.mateId == b.entityId && b.mateId == a.entityId);
            bool maleFemale  = sameSpecies && !a.isBaby && !b.isBaby && (a.isFemale != b.isFemale);
            bool bothBabies  = a.isBaby && b.isBaby && sameSpecies;
            if (!bondedPair && !maleFemale && !bothBabies) continue;

            float dx = fabsf(a.x - b.x);
            float dy = fabsf(a.y - b.y);
            if (dx < 46.0f * S && dy < 24.0f * S) {
                float dur = frand(3.4f, 4.8f);
                a.actionState = 3; b.actionState = 3;
                a.nuzzleTimer = dur; b.nuzzleTimer = dur;
                a.heartTimer = 0.25f; b.heartTimer = 99.0f; // a spawns shared hearts!
                a.mateId = b.entityId; b.mateId = a.entityId;
                a.direction = (b.x >= a.x) ? 1 : -1;
                b.direction = -a.direction;
                // Align vertically gently so they really nuzzle cheek-to-cheek!
                float midY = (a.y + b.y) * 0.5f;
                a.y = midY; b.y = midY + 1.0f * S;
                playAnimalVoice(a.type, 0.55f);
                break;
            }
        }
    }

    for (auto& a : animals) {
        if (a.actionState == 3) {
            // Affectionate nuzzling ("すりすり") with dainty floating pink hearts!
            GroundAnimalEnt* mate = findAnimalById(a.mateId);
            a.nuzzleTimer -= dt;
            if (mate && mate->actionState == 3) {
                a.direction = (mate->x >= a.x) ? 1 : -1;
                float midX = (a.x + mate->x) * 0.5f;
                float closeGap = (a.type == ANIMAL_HORSE || a.type == ANIMAL_BEAR) ? (18.5f * S) : (12.5f * S);
                float targetX = midX - (float)a.direction * closeGap;
                a.x += (targetX - a.x) * fminf(1.0f, dt * 5.0f);
                if (a.heartTimer < 50.0f) {
                    a.heartTimer -= dt;
                    if (a.heartTimer <= 0.0f) {
                        a.heartTimer = 0.92f;
                        LoveEffectEnt lv;
                        lv.x = midX + frand(-4.0f, 4.0f) * S;
                        lv.y = a.y - 24.0f * a.scale;
                        lv.age = 0.0f;
                        lv.maxAge = 2.0f;
                        lv.baseScale = frand(0.62f, 0.88f);
                        lv.swayPhase = frand(0.0f, 6.283f);
                        lv.alive = true;
                        loveEffects.push_back(lv);
                    }
                }
            }
            if (a.nuzzleTimer <= 0.0f || !mate) {
                a.actionState = 0;
                a.actionTimer = frand(2.5f, 5.0f);
                a.nuzzleCooldown = frand(9.0f, 15.0f);
            }
        } else if (a.followId != 0) {
            // Smoothly follow parent / herd leader!
            GroundAnimalEnt* leader = findAnimalById(a.followId);
            if (leader) {
                float desiredX = leader->x - (float)leader->direction * a.followOffset;
                float diff = desiredX - a.x;
                if (fabsf(diff) > 3.5f * S) {
                    a.direction = (diff >= 0.0f) ? 1 : -1;
                    a.actionState = 0;
                } else {
                    a.direction = leader->direction;
                    a.actionState = (leader->actionState == 0) ? 0 : 1;
                }
            } else {
                a.followId = 0;
            }
        } else {
            a.actionTimer -= dt;
            if (a.actionTimer <= 0.0f) {
                float r = frand();
                if (a.actionState == 0) {
                    if (r < 0.36f) {
                        a.actionState = 1; a.actionTimer = frand(1.2f, 3.0f);
                        if (frand() < 0.38f) playAnimalVoice(a.type, 0.56f);
                    } else if (r < 0.52f) {
                        a.actionState = 2; a.actionTimer = 0.55f; a.direction = -a.direction;
                    } else {
                        a.actionTimer = frand(2.0f, 5.0f);
                    }
                } else if (a.actionState == 1) {
                    if (frand() < 0.25f) {
                        a.actionState = 2; a.actionTimer = 0.55f; a.direction = -a.direction;
                    } else {
                        a.actionState = 0; a.actionTimer = frand(2.5f, 6.0f);
                    }
                } else {
                    a.actionState = 0; a.actionTimer = frand(2.5f, 6.0f);
                }
            }
        }
        float targetFace = (float)a.direction;
        a.faceDir += (targetFace - a.faceDir) * fminf(1.0f, dt * 7.5f);
        bool walking = (a.actionState == 0) && (fabsf(a.faceDir - targetFace) < 0.35f);
        a.walkBlend += ((walking ? 1.0f : 0.0f) - a.walkBlend) * fminf(1.0f, dt * 8.0f);
        a.tailPhase += dt * (a.actionState == 3 ? 7.5f : (walking ? 5.5f : 2.6f));
        if (a.walkBlend > 0.02f) {
            a.x += a.baseSpeed * a.walkBlend * a.direction * dt;
            a.animTime += dt * 9.0f * a.walkBlend;
        }
        if (a.x > W + 190.0f * S || a.x < -190.0f * S) a.alive = false;
    }
    animals.erase(std::remove_if(animals.begin(), animals.end(), [](const GroundAnimalEnt& e){ return !e.alive; }), animals.end());

    for (auto& lv : loveEffects) {
        lv.age += dt;
        lv.y -= dt * 16.0f * S;
        lv.x += sinf(lv.age * 3.5f + lv.swayPhase) * 8.0f * S * dt;
        if (lv.age > lv.maxAge) lv.alive = false;
    }
    loveEffects.erase(std::remove_if(loveEffects.begin(), loveEffects.end(), [](const LoveEffectEnt& e){ return !e.alive; }), loveEffects.end());

    for (auto& p : precipitations) {
        p.y += p.speedY * dt;
        p.x += p.speedX * dt;
        if (p.type == WEATHER_SNOW) {
            p.osc += dt * 2.0f;
            p.x += fastSin(p.osc) * 30.0f * S * dt;
        }
        if (p.y > H) { p.y = -20.0f * S; p.x = frand(0, (float)W); }
        if (p.x < -30.0f * S) p.x += W + 40.0f * S;
        if (p.x > W + 30.0f * S) p.x -= W + 40.0f * S;
    }
}

// ======================= DRAWING =======================

void NatureScene::drawSky(uint16_t* fb) {
    int maxY = min(H, firstFullTerrainY + 1);
    for (int y = 0; y < maxY; ++y) {
        uint16_t c = skyLut[y];
        uint32_t c32 = ((uint32_t)c << 16) | c;
        uint64_t c64 = ((uint64_t)c32 << 32) | c32;
        uint64_t* row64 = (uint64_t*)(fb + y * W);
        int count = W >> 2;
        for (int i = 0; i < count; ++i) row64[i] = c64;
    }
}

void NatureScene::drawStars(uint16_t* fb, float hF, float starAlpha) {
    // Dim stars smoothly under overcast clouds, fog, rain, or storm
    float clearSkyFactor = 1.0f - fminf(0.92f, cloudyBlend * 0.85f + fogBlend * 0.8f + rainSkyBlend * 0.85f + stormSkyBlend * 0.95f);
    starAlpha *= clearSkyFactor;
    if (starAlpha <= 0.02f) return;

    float shift = (hF / 24.0f) * W;
    uint16_t white = rgb565(255, 255, 255);
    for (const auto& s : stars) {
        float cx = s.ix - shift;
        while (cx < 0.0f) cx += W;
        while (cx >= W) cx -= W;
        float flicker = fastSin(s.tm) * (s.isBright ? 0.2f : 0.4f);
        float a = constrain(s.baseA + flicker, 0.1f, 1.0f) * starAlpha;
        if (s.isBright) fillGlowAdd(fb, W, H, cx, s.iy, s.sz * 3.0f, 255, 255, 255, a * 0.45f);
        fillCircleBlend(fb, W, H, cx, s.iy, s.sz, white, a);
    }
}

void NatureScene::drawConstellation(uint16_t* fb) {
    if (!constellation.active || constellation.alpha <= 0.01f) return;
    // Blend seamlessly into the real night sky: dim with clouds, fog, and daylight!
    float clearSkyFactor = 1.0f - fminf(0.92f, cloudyBlend * 0.85f + fogBlend * 0.80f + rainSkyBlend * 0.85f + stormSkyBlend * 0.95f);
    float vis = constellation.alpha * fmaxf(0.18f, nightBlend) * clearSkyFactor;
    if (vis <= 0.015f) return;

    const ZodiacDef& zd = ZODIAC_DATA[constellation.zodiacIdx];
    float bx = constellation.baseX, by = constellation.baseY, sc = constellation.scale;

    // 1. Ultra-delicate translucent celestial-blue gossamer lines (trimmed away from star centers so they never look pasted on!)
    uint16_t lineCol = rgb565(152, 190, 240);
    float trim = 5.5f * S;
    for (int i = 0; i < zd.lineCount; ++i) {
        int sIdx = zd.lines[i][0], eIdx = zd.lines[i][1];
        float x0 = bx + zd.stars[sIdx][0] * sc, y0 = by + zd.stars[sIdx][1] * sc;
        float x1 = bx + zd.stars[eIdx][0] * sc, y1 = by + zd.stars[eIdx][1] * sc;
        float dx = x1 - x0, dy = y1 - y0;
        float len = sqrtf(dx * dx + dy * dy);
        if (len > trim * 2.4f) {
            float invL = 1.0f / len;
            float ax = x0 + dx * invL * trim, ay = y0 + dy * invL * trim;
            float bx2 = x1 - dx * invL * trim, by2 = y1 - dy * invL * trim;
            float mx = (ax + bx2) * 0.5f, my = (ay + by2) * 0.5f;
            // Subtle center-peaked fade so each connecting filament dissolves softly toward its stars
            drawGradLineBlend(fb, W, H, ax, ay, mx, my, lineCol, vis * 0.05f, vis * 0.18f, 1.0f);
            drawGradLineBlend(fb, W, H, mx, my, bx2, by2, lineCol, vis * 0.18f, vis * 0.05f, 1.0f);
        }
    }

    // 2. Natural varied-magnitude twinkling stars matching the real sky starfield!
    for (int i = 0; i < zd.starCount; ++i) {
        float sx = bx + zd.stars[i][0] * sc, sy = by + zd.stars[i][1] * sc;
        float twinkle = 0.72f + 0.28f * fastSin(windOffset * (1.35f + i * 0.37f) + i * 2.1f);
        float sa = vis * twinkle;
        bool primary = (i == 0 || i == zd.starCount - 1);
        float sr = (primary ? 1.65f : 1.15f) * fmaxf(0.7f, S);
        uint16_t starCol = (i % 3 == 0) ? rgb565(255, 246, 224) : ((i % 3 == 1) ? rgb565(222, 238, 255) : rgb565(246, 248, 255));
        fillGlowAdd(fb, W, H, sx, sy, sr * 3.2f, 185, 215, 255, sa * (primary ? 0.28f : 0.18f));
        fillCircleBlend(fb, W, H, sx, sy, sr, starCol, sa * (primary ? 0.88f : 0.74f));
    }
}

void NatureScene::drawAurora(uint16_t* fb) {
    if (!aurora.active) return;
    float fade = 1.0f;
    if (aurora.time < 3.0f) fade = aurora.time / 3.0f;
    else if (aurora.time > aurora.duration - 4.0f) fade = fmaxf(0.0f, (aurora.duration - aurora.time) / 4.0f);
    if (fade <= 0.01f) return;

    // Ultra-fast SINGLE-PASS 3-layer aurora combiner (10x fewer PSRAM reads/writes -> ZERO stutter!)
    float t = aurora.time * 0.2f;
    static const float BASE_R[3] = {   0.0f,   0.0f, 150.0f };
    static const float BASE_G[3] = { 255.0f, 150.0f,   0.0f };
    static const float BASE_B[3] = { 128.0f, 255.0f, 255.0f };
    static const float ALPHAS[3] = { 0.22f,  0.16f,  0.14f };
    float lr[3], lg[3], lb[3];
    for (int l = 0; l < 3; ++l) {
        lr[l] = BASE_R[l] * ALPHAS[l] * fade;
        lg[l] = BASE_G[l] * ALPHAS[l] * fade;
        lb[l] = BASE_B[l] * ALPHAS[l] * fade;
    }

    int maxY = (int)(H * 0.64f);
    int curtainH = max(16, (int)(250 * S));
    float invCurtainH = 1.0f / (float)curtainH;
    const int stepX = (W >= 960) ? 4 : 2;
    const int stepY = (W >= 960) ? 4 : 2;

    for (int x = 0; x < W; x += stepX) {
        float fx = (float)x / S;
        float arcLift = fastSin(3.14159265f * ((float)x / (float)W)) * 100.0f;
        float n2 = fastSin(fx * 0.01f - t * 1.5f + 1.5708f) * 50.0f;
        int topY[3];
        int yMin = maxY, yMax = 0;
        for (int l = 0; l < 3; ++l) {
            float n1 = fastSin(fx * 0.003f + t + (float)l) * 100.0f;
            topY[l] = max(0, (int)(H * 0.2f + (n1 + n2 - arcLift) * S));
            if (topY[l] < yMin) yMin = topY[l];
            int b = min(maxY, topY[l] + curtainH);
            if (b > yMax) yMax = b;
        }
        int xLim = min(W, x + stepX);
        for (int y = yMin; y < yMax; y += stepY) {
            float sumR = 0.0f, sumG = 0.0f, sumB = 0.0f;
            for (int l = 0; l < 3; ++l) {
                int dy = y - topY[l];
                if (dy < 0 || dy >= curtainH) continue;
                float p = (float)dy * invCurtainH;
                float env = (p < 0.15f) ? (p * (1.0f / 0.15f)) : (1.0f - (p - 0.15f) * (1.0f / 0.85f));
                env *= env;
                sumR += lr[l] * env;
                sumG += lg[l] * env;
                sumB += lb[l] * env;
            }
            uint8_t ar = (uint8_t)min(255, (int)sumR);
            uint8_t ag = (uint8_t)min(255, (int)sumG);
            uint8_t ab = (uint8_t)min(255, (int)sumB);
            if ((ar | ag | ab) == 0) continue;
            // Read sky background ONCE per 4x4 block and fill the whole block cleanly!
            uint16_t litCol = add565(fb[y * W + x], ar, ag, ab);
            int yLim = min(H, y + stepY);
            for (int yy = y; yy < yLim; ++yy) {
                uint16_t* row = fb + yy * W;
                for (int xx = x; xx < xLim; ++xx) row[xx] = litCol;
            }
        }
    }
}

void NatureScene::drawSun(uint16_t* fb, float hF, float visAlpha) {
    if (visAlpha <= 0.04f) return;
    float sx, sy; bool vis;
    getCelestialPosition(hF, 0.7f, 0.0f, sx, sy, vis);
    if (!vis) return;
    float r = 40.0f * S;
    fillGlowAdd(fb, W, H, sx, sy, r * 2.4f, 255, 195, 60, 0.85f * visAlpha);
    fillGlowAdd(fb, W, H, sx, sy, r * 1.4f, 255, 240, 170, 0.65f * visAlpha);
    fillCircleBlend(fb, W, H, sx, sy, r, rgb565(255, 215, 0), visAlpha);
    fillCircleBlend(fb, W, H, sx, sy, r * 0.82f, rgb565(255, 240, 140), 0.5f * visAlpha);
}

void NatureScene::drawMoon(uint16_t* fb, float hF, float visAlpha) {
    if (visAlpha <= 0.04f) return;
    float mx, my; bool vis;
    getCelestialPosition(hF, 0.7f, 12.0f, mx, my, vis);
    if (!vis) return;

    // Refresh real lunar phase cleanly from current calendar date
    time_t nowEp = time(nullptr);
    if (nowEp > 1700000000L) {
        double daysSinceRef = (double)(nowEp - 947182440L) / 86400.0;
        double cyc = fmod(daysSinceRef / 29.53058867, 1.0);
        if (cyc < 0.0) cyc += 1.0;
        moonPhase = (float)cyc;
    }

    // Illumination fraction: 0=new moon, 0.5=full moon, 1=new moon
    float illum = 0.5f * (1.0f - cosf(moonPhase * 6.2831853f));
    if (illum < 0.015f) return; // True New Moon is virtually invisible!

    float r = moonRadius;
    bool waxing = (moonPhase < 0.5f);

    // Draw ONLY the illuminated lunar phase + atmospheric halo radiating ONLY from the lit limb!
    // Unlit side of the Moon is 100% untouched transparent night sky (zero shadow disc, zero round glow behind dark side!)
    uint16_t moonLit   = rgb565(250, 248, 236);
    uint16_t moonMaria = rgb565(224, 220, 206);
    uint16_t moonTerm  = rgb565(198, 198, 190);

    // Terminator cosine: +1 at new moon, 0 at quarter, -1 at full moon
    float cosPhase = cosf(moonPhase * 6.2831853f);
    float glowPad = r * (0.45f + 0.45f * illum);
    float rGlow = r + glowPad;
    int irG = (int)ceilf(rGlow);
    int y0 = max(0, (int)floorf(my - irG));
    int y1 = min(H - 1, (int)ceilf(my + irG));
    int xMinG = max(0, (int)floorf(mx - irG));
    int xMaxG = min(W - 1, (int)ceilf(mx + irG));
    float r2 = r * r;
    float rGlow2 = rGlow * rGlow;
    float invR = 1.0f / fmaxf(1.0f, r);
    float invGlowPad = 1.0f / fmaxf(1.0f, glowPad);

    for (int y = y0; y <= y1; ++y) {
        float dy = (y + 0.5f) - my;
        float dy2 = dy * dy;
        if (dy2 >= rGlow2) continue;

        float remDisc = r2 - dy2;
        bool inDiscRow = (remDisc > 0.0f);
        float discDx = inDiscRow ? sqrtf(remDisc) : 0.0f;
        float litLeftF = 0.0f, litRightF = -1.0f;
        if (inDiscRow) {
            if (waxing) {
                litLeftF  = mx + discDx * cosPhase;
                litRightF = mx + discDx;
            } else {
                litLeftF  = mx - discDx;
                litRightF = mx - discDx * cosPhase;
            }
        }

        float rowDxMax = sqrtf(rGlow2 - dy2);
        int x0 = max(xMinG, (int)floorf(mx - rowDxMax));
        int x1 = min(xMaxG, (int)ceilf(mx + rowDxMax));
        uint16_t* row = fb + y * W;
        float ny = dy * invR;

        for (int x = x0; x <= x1; ++x) {
            float fx = (float)x + 0.5f;
            float dx = fx - mx;
            float d2 = dx * dx + dy2;

            if (d2 <= r2) {
                // Inside lunar sphere: draw ONLY if on the illuminated side; unlit side is 100% pure sky!
                if (!inDiscRow || litRightF <= litLeftF) continue;
                if (fx < litLeftF - 0.5f || fx > litRightF + 0.5f) continue;

                float outerDist = waxing ? (litRightF - fx) : (fx - litLeftF);
                float termDist  = waxing ? (fx - litLeftF) : (litRightF - fx);
                float outerAA   = constrain(outerDist + 0.55f, 0.0f, 1.0f);
                // Smoothly dissolves to 0.0 right at the terminator line so zero dark disc or harsh edge ever shows!
                float termFade  = constrain(termDist / fmaxf(2.0f, discDx * 0.16f), 0.0f, 1.0f);
                float alpha     = outerAA * termFade * visAlpha;
                if (alpha <= 0.01f) continue;

                float nx = dx * invR;
                float maria = 0.5f + 0.5f * sinf(nx * 5.2f + ny * 3.1f + 0.8f) * cosf(nx * 3.4f - ny * 4.8f);
                uint16_t col = (maria > 0.66f) ? moonMaria : moonLit;
                if (termFade < 0.92f) col = lerp565(moonTerm, col, termFade);

                uint8_t a32 = (uint8_t)constrain((int)(alpha * 32.0f + 0.5f), 0, 32);
                if (a32 >= 32) row[x] = col;
                else if (a32 > 0) row[x] = blend565_32(row[x], col, a32);
            } else if (d2 < rGlow2) {
                // Soft outer moonlight glow ONLY radiating off the illuminated limb (NEVER illuminates the dark half!)
                float d = sqrtf(d2);
                float radial = 1.0f - (d - r) * invGlowPad;
                if (radial <= 0.0f) continue;
                float litSideCos = (waxing ? dx : -dx) / d; // +1 on lit limb, -1 on unlit limb
                // Restrict glow strictly to the lit arc (expands smoothly with illumination up to full 360° at full moon)
                float sideMask = constrain((litSideCos - cosPhase * 0.85f) / fmaxf(0.35f, 1.0f - cosPhase * 0.85f), 0.0f, 1.0f);
                float g = radial * radial * sideMask * (0.14f + 0.24f * illum) * visAlpha;
                if (g <= 0.008f) continue;
                row[x] = add565(row[x], (uint8_t)(225.0f * g), (uint8_t)(238.0f * g), (uint8_t)(255.0f * g));
            }
        }
    }
}

void NatureScene::drawRainbow(uint16_t* fb) {
    if (!rainbow.active || rainbow.alpha <= 0.01f) return;
    static const uint16_t BAND_COLS[7] = {
        rgb565(255, 0, 0), rgb565(255, 165, 0), rgb565(255, 255, 0),
        rgb565(0, 180, 0), rgb565(0, 90, 255), rgb565(75, 0, 130), rgb565(180, 80, 238)
    };
    float cx = W * 0.5f, cy = rainbow.cy, rBase = min(W, H) * 0.9f, bandW = 15.0f * S, a = rainbow.alpha * 0.24f;
    for (int i = 0; i < 7; ++i) {
        float rOuter = rBase - i * bandW + bandW * 0.5f;
        fillUpperArcBand(fb, W, H, cx, cy, rOuter - bandW, rOuter, BAND_COLS[i], a);
    }
}

void NatureScene::drawTerrain(uint16_t* fb) {
    // Seasonal palettes for Day & Night!
    uint16_t hbDay, hfDay, m1Day, m2Day;
    uint16_t hbNight, hfNight, m1Night, m2Night;

    switch (activeSeason) {
        case SEASON_SPRING:
            hbDay = rgb565(156, 208, 102); hfDay = rgb565(120, 182, 74);
            m1Day = rgb565( 78,  62,  58); m2Day = rgb565(106,  84, 72);
            hbNight = rgb565(24, 62, 38);  hfNight = rgb565(16, 48, 28);
            m1Night = rgb565( 8, 24, 16);  m2Night = rgb565(14, 40, 28);
            break;
        case SEASON_AUTUMN:
            hbDay = rgb565(184, 148,  62); hfDay = rgb565(146, 108, 42);
            m1Day = rgb565( 96,  52,  36); m2Day = rgb565(132,  76, 44);
            hbNight = rgb565(46, 34, 16);  hfNight = rgb565(34, 24, 12);
            m1Night = rgb565(22, 12, 10);  m2Night = rgb565(34, 20, 12);
            break;
        case SEASON_WINTER:
            hbDay = rgb565(136, 158, 142); hfDay = rgb565(108, 132, 118);
            m1Day = rgb565( 72,  78,  88); m2Day = rgb565( 98, 104, 114);
            hbNight = rgb565(22, 38, 42);  hfNight = rgb565(15, 28, 34);
            m1Night = rgb565(12, 18, 26);  m2Night = rgb565(18, 28, 38);
            break;
        case SEASON_SUMMER:
        default:
            hbDay = rgb565(139, 195,  74); hfDay = rgb565(104, 159, 56);
            m1Day = rgb565( 62,  39,  35); m2Day = rgb565( 93,  64, 55);
            hbNight = rgb565(20, 59, 34);  hfNight = rgb565(13, 46, 26);
            m1Night = rgb565( 5, 24, 10);  m2Night = rgb565(10, 42, 26);
            break;
    }

    uint16_t hillBackCol  = lerp565(hbDay, hbNight, nightBlend);
    uint16_t hillFrontCol = lerp565(hfDay, hfNight, nightBlend);
    uint16_t mtn1Sun      = lerp565(m1Day, m1Night, nightBlend);
    uint16_t mtn1Shade    = lerp565(mtn1Sun, rgb565(18, 22, 34), 0.34f);
    uint16_t mtn2Sun      = lerp565(m2Day, m2Night, nightBlend);
    uint16_t mtn2Shade    = lerp565(mtn2Sun, rgb565(22, 26, 38), 0.30f);

    // Realistic sunlit alpine snow (warm crisp white) vs cool shaded snow (glacier ice-blue!)
    uint16_t snowSun   = lerp565(rgb565(250, 252, 255), rgb565(172, 194, 218), nightBlend * 0.72f);
    uint16_t snowShade = lerp565(rgb565(198, 214, 234), rgb565(104, 126, 158), nightBlend * 0.75f);

    // Warm sunrise/sunset alpine alpenglow on mountain snowcaps!
    float twilight = 0.0f;
    if (currentHourFloat >= 5.0f && currentHourFloat <= 7.5f) {
        twilight = 1.0f - fabsf(currentHourFloat - 6.0f) / 1.5f;
    } else if (currentHourFloat >= 16.5f && currentHourFloat <= 18.8f) {
        twilight = 1.0f - fabsf(currentHourFloat - 17.6f) / 1.2f;
    }
    twilight = constrain(twilight, 0.0f, 1.0f) * (1.0f - cloudyBlend * 0.7f - stormSkyBlend * 0.85f);
    if (twilight > 0.02f) {
        snowSun   = lerp565(snowSun,   rgb565(255, 210, 185), twilight * 0.55f);
        snowShade = lerp565(snowShade, rgb565(156, 138, 178), twilight * 0.45f);
    }

    // Soft snow dusting on hills when snowLevel is high (>0.45)
    if (snowLevel > 0.45f) {
        float hillSnow = (snowLevel - 0.45f) * 1.15f;
        hillBackCol  = lerp565(hillBackCol,  snowSun,   constrain(hillSnow * 0.75f, 0.0f, 0.75f));
        hillFrontCol = lerp565(hillFrontCol, snowSun,   constrain(hillSnow * 0.62f, 0.0f, 0.62f));
    }

    float capF    = constrain(snowLevel * 1.12f, 0.0f, 0.96f);
    float frostF  = constrain((snowLevel - 0.12f) * 0.58f, 0.0f, 0.52f);

    uint16_t palette[12] = {
        hillBackCol,                                         // 0
        mtn1Sun,                                             // 1: mtn1 sunlit rock
        mtn1Shade,                                           // 2: mtn1 shaded rock
        lerp565(mtn1Sun,   snowShade, frostF),               // 3: mtn1 frosted transition band
        lerp565(mtn1Sun,   snowSun,   capF),                 // 4: mtn1 sunlit snowcap
        lerp565(mtn1Shade, snowShade, capF * 0.92f),         // 5: mtn1 cool shaded snowcap
        mtn2Sun,                                             // 6: mtn2 sunlit rock
        mtn2Shade,                                           // 7: mtn2 shaded rock
        lerp565(mtn2Sun,   snowShade, frostF * 0.9f),        // 8: mtn2 frosted transition band
        lerp565(mtn2Sun,   snowSun,   capF * 0.95f),         // 9: mtn2 sunlit snowcap
        lerp565(mtn2Shade, snowShade, capF * 0.88f),         // 10: mtn2 cool shaded snowcap
        hillFrontCol                                         // 11: front meadow
    };

    for (int y = firstTerrainY; y < H; ++y) {
        const auto& spans = terrainSpans[y];
        uint16_t* row = fb + y * W;
        for (const auto& sp : spans) {
            uint16_t c = palette[sp.layer];
            int x = sp.x0, x1 = sp.x1;
            if ((x & 1) && x <= x1) row[x++] = c;
            uint32_t c32 = ((uint32_t)c << 16) | c;
            uint32_t* p32 = (uint32_t*)(row + x);
            int pairs = (x1 - x + 1) >> 1;
            for (int k = 0; k < pairs; ++k) p32[k] = c32;
            x += pairs << 1;
            if (x <= x1) row[x] = c;
        }
    }
}

void NatureScene::drawFogLayers(uint16_t* fb, bool foregroundPass) {
    if (fogBlend <= 0.02f) return;
    uint16_t fogCol = lerp565(rgb565(228, 236, 242), rgb565(75, 92, 110), nightBlend * 0.85f);
    if (!foregroundPass) {
        // Drifting mist over mountains & valley
        int y0 = (int)(H * 0.36f), y1 = (int)(H * 0.68f);
        for (int y = y0; y < y1; y += 2) {
            float p = (float)(y - y0) / (float)(y1 - y0);
            float band = sinf(p * 3.14159f) * (0.28f + 0.08f * fastSin(fogScroll * 0.08f + y * 0.05f));
            uint8_t a32 = (uint8_t)constrain((int)(band * fogBlend * 32.0f), 0, 14);
            if (a32 > 0) {
                fillHLineBlend(fb, W, H, 0, W - 1, y, fogCol, a32);
                if (y + 1 < H) fillHLineBlend(fb, W, H, 0, W - 1, y + 1, fogCol, a32);
            }
        }
    } else {
        // Soft low mist rolling across the lower meadow
        int y0 = (int)(H * 0.65f), y1 = H;
        for (int y = y0; y < y1; y += 2) {
            float p = (float)(y - y0) / (float)(y1 - y0);
            float band = (0.14f + 0.16f * p) * fogBlend;
            uint8_t a32 = (uint8_t)constrain((int)(band * 32.0f), 0, 12);
            if (a32 > 0) {
                fillHLineBlend(fb, W, H, 0, W - 1, y, fogCol, a32);
                if (y + 1 < H) fillHLineBlend(fb, W, H, 0, W - 1, y + 1, fogCol, a32);
            }
        }
    }
}

void NatureScene::drawHouse(uint16_t* fb, bool isNight) {
    float s = house.scale, x = house.x, y = house.y;
    uint16_t wallCol    = lerp565(rgb565(232, 226, 218), rgb565( 54,  38,  32), nightBlend);
    uint16_t roofCol    = lerp565(rgb565(172,  48,  44), rgb565( 34,  20,  16), nightBlend);
    uint16_t chimneyCol = lerp565(rgb565(128,  58,  52), rgb565( 28,  18,  15), nightBlend);
    uint16_t doorCol    = lerp565(rgb565(141, 104,  88), rgb565( 66,  42,  36), nightBlend);
    uint16_t frameCol   = lerp565(rgb565(120,  98,  86), rgb565( 32,  22,  18), nightBlend);

    // Chimney on right roof slope
    fillRectBlend(fb, W, H, (int)(x + 18 * s), (int)(y - 66 * s), (int)(11 * s), (int)(24 * s), chimneyCol, 255);

    // Main wall body
    fillRectBlend(fb, W, H, (int)(x - 42 * s), (int)(y - 42 * s), (int)(84 * s), (int)(42 * s), wallCol, 255);

    // Roof triangle
    float rx[3] = { x - 54 * s, x, x + 54 * s };
    float ry[3] = { y - 41 * s, y - 74 * s, y - 41 * s };
    fillPolygonBlend(fb, W, H, rx, ry, 3, roofCol, 1.0f);

    if (snowLevel > 0.22f) {
        // Organic rounded snowdrift blanket draped over roof eaves & chimney top (NOT thin flat lines!)
        uint16_t roofSnowTop   = lerp565(rgb565(248, 252, 255), rgb565(172, 194, 218), nightBlend * 0.72f);
        uint16_t roofSnowShade = lerp565(rgb565(198, 214, 232), rgb565(106, 128, 156), nightBlend * 0.74f);
        float snowA = constrain((snowLevel - 0.22f) * 1.25f, 0.0f, 0.96f);
        float thick = (2.6f + 3.2f * snowA) * s;
        // Soft underside shadow lip along roof slopes
        drawLineBlend(fb, W, H, x - 54 * s, y - 40 * s, x, y - 72.5f * s, roofSnowShade, snowA * 0.85f, thick * 1.1f);
        drawLineBlend(fb, W, H, x, y - 72.5f * s, x + 54 * s, y - 40 * s, roofSnowShade, snowA * 0.85f, thick * 1.1f);
        // Sculpted fluffy snow cushions draped along the slopes & ridge peak
        for (int i = 0; i <= 7; ++i) {
            float t = (float)i / 7.0f;
            float lx = x - 53 * s + t * 53 * s;
            float ly = y - 41.5f * s - t * 32.5f * s;
            float rx = x + t * 53 * s;
            float ry = y - 74.0f * s + t * 32.5f * s;
            float puffR = thick * (0.72f + 0.22f * sinf(i * 1.9f));
            fillEllipseRot(fb, W, H, lx, ly - puffR * 0.25f, puffR * 1.35f, puffR * 0.82f, -0.54f, roofSnowTop, snowA);
            fillEllipseRot(fb, W, H, rx, ry - puffR * 0.25f, puffR * 1.35f, puffR * 0.82f,  0.54f, roofSnowTop, snowA);
        }
        // Cute snow puff perched on chimney top!
        fillEllipseRot(fb, W, H, x + 23.5f * s, y - 66.8f * s, 6.8f * s, (1.6f + 1.8f * snowA) * s, 0.0f, roofSnowTop, snowA);
    }

    bool glowOn = (isNight || nightBlend > 0.4f || isSevereWeather()) && house.isLightsOn;
    uint16_t winCol = rgb565(135, 206, 235);
    if (isNight || nightBlend > 0.5f || isSevereWeather()) {
        winCol = house.isLightsOn ? rgb565(255, 230, 100) : rgb565(28, 18, 14);
    }

    auto drawWin = [&](float wx, float wy, bool showSil) {
        int ws = (int)(16 * s);
        if (glowOn) fillGlowAdd(fb, W, H, wx + ws * 0.5f, wy + ws * 0.5f, 24.0f * s, 255, 165, 20, 0.55f);
        // Subtle outer frame
        fillRectBlend(fb, W, H, (int)wx - 1, (int)wy - 1, ws + 2, ws + 2, frameCol, 255);
        fillRectBlend(fb, W, H, (int)wx, (int)wy, ws, ws, winCol, glowOn ? 238 : 255);
        if (glowOn && showSil && house.silhouetteTimer > 0.0f) {
            uint16_t silCol = rgb565(44, 30, 24);
            fillCircleBlend(fb, W, H, wx + ws * 0.5f, wy + ws * 0.52f, 3.6f * s, silCol, 0.68f);
            fillUpperSemiCircle(fb, W, H, wx + ws * 0.5f, wy + ws, 5.2f * s, silCol, 0.68f);
        }
        // Subtle cross muntin bars so windows look super crisp & cozy
        drawLineBlend(fb, W, H, wx + ws * 0.5f, wy, wx + ws * 0.5f, wy + ws - 1, frameCol, 0.7f, 1.0f);
        drawLineBlend(fb, W, H, wx, wy + ws * 0.5f, wx + ws - 1, wy + ws * 0.5f, frameCol, 0.7f, 1.0f);
    };
    drawWin(x - 32 * s, y - 31 * s, (house.silhouetteType == 1 || house.silhouetteType == 3));
    drawWin(x + 16 * s, y - 31 * s, (house.silhouetteType == 2 || house.silhouetteType == 3));

    // Door with doorknob
    float doorW = 19 * s, doorH = 29 * s, doorX = x - 9.5f * s, doorY = y - doorH;
    fillRectBlend(fb, W, H, (int)doorX - 1, (int)doorY - 1, (int)doorW + 2, (int)doorH + 1, frameCol, 255);
    fillRectBlend(fb, W, H, (int)doorX, (int)doorY, (int)doorW, (int)doorH, rgb565(17, 17, 17), 255);
    int curDoorW = max(1, (int)(doorW * (1.0f - house.doorOpen * 0.8f)));
    fillRectBlend(fb, W, H, (int)doorX, (int)doorY, curDoorW, (int)doorH, doorCol, 255);
    if (house.doorOpen < 0.3f) {
        fillCircleBlend(fb, W, H, doorX + curDoorW - 3.5f * s, doorY + doorH * 0.55f, fmaxf(0.9f, 1.3f * s), rgb565(240, 210, 120), 1.0f);
    }
}

void NatureScene::drawTree(uint16_t* fb) {
    uint16_t trunkCol = lerp565(rgb565(93, 64, 55), rgb565(18, 18, 18), nightBlend);

    // 3-tone seasonal foliage palette (base, mid, highlight/crown)
    uint16_t leafDay[3], leafNight[3];
    switch (activeSeason) {
        case SEASON_SPRING: // Sakura Cherry Blossom Tree!
            leafDay[0]   = rgb565(240, 152, 180); leafDay[1]   = rgb565(248, 182, 204); leafDay[2]   = rgb565(255, 214, 228);
            leafNight[0] = rgb565( 82,  46,  64); leafNight[1] = rgb565(104,  58,  80); leafNight[2] = rgb565(126,  72,  96);
            break;
        case SEASON_AUTUMN: // Autumn Crimson/Orange/Gold Maple Tree!
            leafDay[0]   = rgb565(184,  52,  24); leafDay[1]   = rgb565(224, 102,  24); leafDay[2]   = rgb565(244, 168,  36);
            leafNight[0] = rgb565( 56,  18,  10); leafNight[1] = rgb565( 72,  28,  12); leafNight[2] = rgb565( 86,  44,  14);
            break;
        case SEASON_WINTER: // Deep Winter Evergreen underneath so realistic snow cushions stand out crisply!
            leafDay[0]   = rgb565( 48,  66,  64); leafDay[1]   = rgb565( 66,  86,  84); leafDay[2]   = rgb565( 92, 114, 114);
            leafNight[0] = rgb565( 14,  22,  28); leafNight[1] = rgb565( 22,  32,  42); leafNight[2] = rgb565( 34,  48,  60);
            break;
        case SEASON_SUMMER:
        default: // Rich Summer Green Tree!
            leafDay[0]   = rgb565( 38, 112,  42); leafDay[1]   = rgb565( 48, 130,  52); leafDay[2]   = rgb565( 66, 152,  66);
            leafNight[0] = rgb565(  8,  30,  16); leafNight[1] = rgb565( 10,  38,  20); leafNight[2] = rgb565( 14,  48,  26);
            break;
    }

    uint16_t leafCol[3] = {
        lerp565(leafDay[0], leafNight[0], nightBlend),
        lerp565(leafDay[1], leafNight[1], nightBlend),
        lerp565(leafDay[2], leafNight[2], nightBlend)
    };

    // Realistic dimensional snow cushions perched ONLY along top-exposed bough contours (sheltered underside stays leafy!)
    float treeSnow = constrain((snowLevel - 0.14f) * 1.15f, 0.0f, 0.96f);
    uint16_t snowTopCol   = lerp565(rgb565(248, 252, 255), rgb565(170, 192, 218), nightBlend * 0.74f);
    uint16_t snowLipCol   = lerp565(rgb565(192, 210, 230), rgb565( 96, 118, 150), nightBlend * 0.76f);

    uint16_t snowBoughCol[3][3]; // [shade][snowZone]
    for (int sh = 0; sh < 3; ++sh) {
        snowBoughCol[sh][0] = leafCol[sh];
        snowBoughCol[sh][1] = (treeSnow > 0.02f) ? lerp565(leafCol[sh], snowLipCol, treeSnow * 0.72f) : leafCol[sh];
        snowBoughCol[sh][2] = (treeSnow > 0.02f) ? lerp565(leafCol[sh], snowTopCol, treeSnow * 0.94f) : leafCol[sh];
    }

    // Dynamic organic tree-canopy wind sway & leaf rustle (trunk stays firmly rooted!)
    float treeH = (float)max(1, treeBaseY - treeTopY);
    float invTreeH = 1.0f / treeH;
    float gustWave = (fastSin(windOffset * 1.15f) + 0.45f * fastSin(windOffset * 2.7f) - 0.35f) * currentWindSpeed * 7.8f * S;
    float rustleAmp = currentWindSpeed * 1.1f * S;

    for (const auto& sp : treeSpans) {
        uint16_t c = sp.isTrunk ? trunkCol : snowBoughCol[sp.shade][sp.snowZone];
        int shiftX = 0;
        if (!sp.isTrunk) {
            float hFrac = constrain((float)(treeBaseY - sp.y) * invTreeH, 0.0f, 1.0f);
            float rustle = fastSin(windOffset * 5.2f + sp.y * 0.25f) * rustleAmp * hFrac;
            shiftX = (int)roundf(gustWave * hFrac * hFrac + rustle);
        }
        int x0 = max(0, (int)sp.x0 + shiftX);
        int x1 = min(W - 1, (int)sp.x1 + shiftX);
        if (x0 > x1) continue;
        uint16_t* row = fb + sp.y * W;
        for (int xx = x0; xx <= x1; ++xx) row[xx] = c;
    }
}

struct ResidentOutfit {
    uint16_t skin, hair, top, topShade, bottom, bottomShade, shoe;
    uint16_t scarf, hat, umbrella, umbrellaHi;
    bool hasSkirt = false;
    bool hasScarf = false;
    uint8_t hatType = 0; // 0=none, 1=winter knit beanie, 2=summer sun/straw hat, 3=rain hood
    bool shortSleeves = false;
    bool isShorts = false;
    bool isCoat = false;
};

static ResidentOutfit resolveResidentOutfit(ResidentStyle style, SeasonType season,
                                            float hourF, float tempC, WeatherType weather, float nightDim) {
    ResidentOutfit o;
    auto tint = [&](uint8_t r, uint8_t g, uint8_t b) -> uint16_t {
        uint16_t day = rgb565(r, g, b);
        uint16_t nite = rgb565((uint8_t)(r * 0.56f), (uint8_t)(g * 0.60f), (uint8_t)(b * 0.72f));
        return lerp565(day, nite, nightDim * 0.75f);
    };

    o.skin = tint(252, 214, 184);
    if (style == STYLE_DAD) {
        o.hair = tint(52, 38, 30);
        o.umbrella = tint(46, 108, 178);
        o.umbrellaHi = tint(98, 158, 224);
    } else if (style == STYLE_MOM) {
        o.hair = tint(96, 56, 36);
        o.umbrella = tint(232, 86, 98);
        o.umbrellaHi = tint(252, 146, 156);
    } else {
        o.hair = tint(66, 44, 30);
        o.umbrella = tint(246, 198, 46);
        o.umbrellaHi = tint(255, 232, 128);
    }

    bool isRain = (weather == WEATHER_DRIZZLE || weather == WEATHER_RAIN || weather == WEATHER_THUNDERSTORM || weather == WEATHER_TYPHOON);
    bool isCold = (tempC < 10.5f || season == SEASON_WINTER || weather == WEATHER_SNOW);
    bool isHot  = (!isCold && !isRain && (tempC >= 24.0f || (season == SEASON_SUMMER && tempC >= 20.0f)));
    bool isSunnyDay = (hourF >= 9.0f && hourF <= 16.5f && (weather == WEATHER_CLEAR || weather == WEATHER_PARTLY_CLOUDY));
    bool isLateEvening = (hourF < 6.0f || hourF >= 21.0f);

    if (isRain) {
        // Raincoats + rain boots!
        o.isCoat = true;
        if (style == STYLE_DAD) {
            o.top = tint(44, 110, 126); o.topShade = tint(30, 82, 96);
            o.bottom = tint(52, 58, 68); o.bottomShade = tint(36, 40, 48);
            o.shoe = tint(42, 48, 56);
        } else if (style == STYLE_MOM) {
            o.top = tint(222, 104, 118); o.topShade = tint(182, 74, 88);
            o.bottom = tint(64, 68, 82); o.bottomShade = tint(44, 48, 60);
            o.shoe = tint(118, 52, 58);
            o.hasSkirt = true;
        } else {
            o.top = tint(246, 196, 48); o.topShade = tint(208, 158, 28);
            o.bottom = tint(64, 96, 144); o.bottomShade = tint(44, 70, 110);
            o.shoe = tint(46, 134, 193);
            o.hatType = 3; o.hat = o.top;
        }
        if (isCold) {
            o.hasScarf = true;
            o.scarf = (style == STYLE_MOM) ? tint(244, 212, 128) : tint(204, 68, 68);
        }
    } else if (isCold) {
        // Cozy winter coats, scarves, knit beanies!
        o.isCoat = true;
        o.hasScarf = true;
        if (style == STYLE_DAD) {
            o.top = tint(46, 70, 108); o.topShade = tint(30, 48, 78);
            o.bottom = tint(56, 56, 66); o.bottomShade = tint(38, 38, 48);
            o.scarf = tint(196, 54, 54);
            o.shoe = tint(62, 42, 32);
            if (tempC < 4.0f || weather == WEATHER_SNOW) { o.hatType = 1; o.hat = tint(68, 78, 92); }
        } else if (style == STYLE_MOM) {
            o.top = tint(174, 58, 82); o.topShade = tint(134, 40, 62);
            o.bottom = tint(68, 54, 52); o.bottomShade = tint(48, 38, 36);
            o.scarf = tint(242, 206, 134);
            o.hatType = 1; o.hat = tint(240, 226, 202);
            o.shoe = tint(92, 56, 40);
            o.hasSkirt = true;
        } else {
            o.top = tint(46, 158, 144); o.topShade = tint(32, 122, 110);
            o.bottom = tint(58, 76, 108); o.bottomShade = tint(40, 54, 80);
            o.scarf = tint(246, 168, 56);
            o.hatType = 1; o.hat = tint(218, 68, 68);
            o.shoe = tint(92, 60, 42);
        }
    } else if (isHot) {
        // Breezy summer outfits & sunhats in sunny daytime!
        o.shortSleeves = true;
        if (style == STYLE_DAD) {
            o.top = tint(88, 170, 232); o.topShade = tint(62, 136, 198);
            o.bottom = tint(198, 178, 140); o.bottomShade = tint(162, 142, 108);
            o.shoe = tint(236, 236, 240);
            o.isShorts = true;
        } else if (style == STYLE_MOM) {
            o.top = tint(246, 134, 128); o.topShade = tint(212, 98, 94);
            o.bottom = o.top; o.bottomShade = o.topShade;
            o.shoe = tint(212, 164, 120);
            o.hasSkirt = true;
            if (isSunnyDay) { o.hatType = 2; o.hat = tint(242, 214, 144); }
        } else {
            o.top = tint(136, 206, 56); o.topShade = tint(104, 168, 38);
            o.bottom = tint(72, 114, 172); o.bottomShade = tint(52, 86, 136);
            o.shoe = tint(238, 92, 76);
            o.isShorts = true;
            if (isSunnyDay) { o.hatType = 2; o.hat = tint(246, 222, 148); }
        }
    } else if (season == SEASON_AUTUMN) {
        // Warm autumn knits & earthy tones
        if (style == STYLE_DAD) {
            o.top = tint(94, 128, 84); o.topShade = tint(68, 96, 60);
            o.bottom = tint(86, 68, 54); o.bottomShade = tint(62, 48, 38);
            o.shoe = tint(68, 44, 32);
        } else if (style == STYLE_MOM) {
            o.top = tint(214, 118, 62); o.topShade = tint(176, 88, 42);
            o.bottom = tint(96, 66, 54); o.bottomShade = tint(68, 46, 38);
            o.shoe = tint(88, 52, 38);
            o.hasSkirt = true;
        } else {
            o.top = tint(228, 162, 58); o.topShade = tint(188, 128, 38);
            o.bottom = tint(68, 92, 132); o.bottomShade = tint(48, 68, 102);
            o.shoe = tint(168, 72, 48);
        }
    } else {
        // Spring / mild weather: fresh pastel cardigans & light jackets
        if (style == STYLE_DAD) {
            o.top = isLateEvening ? tint(92, 116, 152) : tint(78, 134, 162);
            o.topShade = tint(54, 98, 124);
            o.bottom = tint(186, 172, 146); o.bottomShade = tint(150, 136, 112);
            o.shoe = tint(82, 64, 54);
        } else if (style == STYLE_MOM) {
            o.top = isLateEvening ? tint(196, 146, 186) : tint(244, 158, 188);
            o.topShade = tint(204, 118, 148);
            o.bottom = tint(242, 234, 222); o.bottomShade = tint(204, 194, 180);
            o.shoe = tint(156, 98, 92);
            o.hasSkirt = true;
        } else {
            o.top = isLateEvening ? tint(126, 168, 224) : tint(98, 182, 238);
            o.topShade = tint(68, 144, 198);
            o.bottom = tint(66, 82, 112); o.bottomShade = tint(48, 60, 86);
            o.shoe = tint(232, 96, 88);
        }
    }
    return o;
}

void NatureScene::drawResidents(uint16_t* fb) {
    float effTemp = getEffectiveTempC();
    bool wet = isWetWeather();
    uint16_t stickCol = rgb565(58, 52, 48);
    uint16_t eyeCol   = rgb565(32, 26, 24);
    uint16_t blushCol = rgb565(248, 132, 148);

    // Precompute exact shoulder positions so hand-holding pairs & jump-rope turners connect cleanly!
    struct ResPose {
        float walkBob, leanX, leanY, shoulderX, shoulderY, hipX, hipY, headX, headY;
        float ropeHandX = 0, ropeHandY = 0;
        bool valid = false;
    };
    ResPose poses[6];
    size_t nRes = min(house.residents.size(), (size_t)6);
    int ropeLeftIdx = -1, ropeRightIdx = -1;
    for (size_t i = 0; i < nRes; ++i) {
        const auto& r = house.residents[i];
        if (!r.alive || !r.isVisible) continue;
        float sc = r.scale;
        float fdir = r.faceDir; // smooth -1..+1 turn!
        bool isActing = (r.state == 4);
        bool isKissing = isActing && (r.action == RES_ACT_KISS_LEFT || r.action == RES_ACT_KISS_RIGHT);
        bool isTagRunning = ((isActing && r.action == RES_ACT_TAG_PLAY) || r.state == 13) && (r.walkBlend > 0.35f);
        float wb = r.walkBlend;

        ResPose& p = poses[i];
        p.valid = true;
        p.walkBob = fabsf(sinf(r.animCycle)) * (isTagRunning ? 1.45f : 1.05f) * sc * wb;
        if (isKissing) {
            // Genuine lip-to-lip lean! Mom rises gently on tiptoe, Dad tilts softly down to meet her at exact same height!
            p.leanX = fdir * 2.75f * sc * r.kissLean;
            p.leanY = (r.style == STYLE_MOM) ? (-0.75f * sc * r.kissLean) : (0.85f * sc * r.kissLean);
        } else if (isTagRunning) {
            // Energetic athletic forward sprint lean!
            p.leanX = fdir * 2.1f * sc * wb;
            p.leanY = 0.6f * sc * wb;
        } else if (isActing && r.action == RES_ACT_BUILD_SNOWMAN && snowman.active && snowman.stage == 1) {
            // Leaning forward naturally while pushing & rolling the heavy snowball!
            p.leanX = fdir * 2.4f * sc;
            p.leanY = 1.6f * sc;
        } else if (isActing && r.action == RES_ACT_RADIO_TAISO && house.taisoActive) {
            float tt = house.taisoTime;
            if (tt >= 8.0f && tt < 12.0f) {
                // Exercise 3: Big energetic side torso bends (left-left, right-right)!
                float u = tt - 8.0f;
                float side = (u < 2.0f) ? -1.0f : 1.0f;
                float segU = fmodf(u, 2.0f);
                float bend = sinf(segU * 3.1415926f) * (0.72f + 0.28f * fabsf(sinf(segU * 3.1415926f * 2.0f)));
                p.leanX = side * bend * 5.2f * sc;
                p.leanY = bend * 1.9f * sc;
            } else {
                p.leanX = 0.0f;
                p.leanY = 0.0f;
            }
        } else {
            p.leanX = 0.0f;
            p.leanY = 0.0f;
        }
        float tiptoeLift = (isKissing && r.style == STYLE_MOM) ? (0.85f * sc * r.kissLean) : 0.0f;
        p.hipX = r.x + p.leanX * 0.25f;
        p.hipY = r.y - 8.2f * sc - p.walkBob - tiptoeLift;
        p.shoulderX = r.x + p.leanX * 0.72f;
        p.shoulderY = r.y - 15.6f * sc - p.walkBob + p.leanY * 0.45f - tiptoeLift;
        p.headX = r.x + p.leanX;
        p.headY = r.y - 19.6f * sc - p.walkBob + p.leanY - tiptoeLift * 0.35f;
        if (isActing && r.action == RES_ACT_EXERCISE) {
            float s = fmaxf(0.0f, sinf(r.animCycle * 0.5f));
            p.hipY += s * 2.2f * sc;
            p.shoulderY += s * 2.6f * sc;
            p.headY += s * 2.6f * sc;
        } else if (isActing && r.action == RES_ACT_RADIO_TAISO && house.taisoActive) {
            float tt = house.taisoTime;
            if (tt < 4.0f) {
                // Exercise 1: Tall upward stretch!
                float st = fmaxf(0.0f, sinf(tt * 3.1415926f * 0.5f));
                p.shoulderY -= st * 1.2f * sc;
                p.headY -= st * 1.4f * sc;
            } else if (tt < 8.0f) {
                // Exercise 2: Crisp rhythmic knee bends!
                float bend = powf(fabsf(sinf((tt - 4.0f) * 3.1415926f * 1.05f)), 1.4f);
                p.hipY += bend * 3.0f * sc;
                p.shoulderY += bend * 3.3f * sc;
                p.headY += bend * 3.3f * sc;
            } else if (tt >= 15.0f) {
                // Deep breath lift
                float br = sinf(constrain((tt - 15.0f) / 1.2f, 0.0f, 1.0f) * 3.1415926f);
                p.shoulderY -= br * 0.9f * sc;
                p.headY -= br * 1.0f * sc;
            }
        }
        if (house.ropeActive && isActing && r.action == RES_ACT_ROPE_TURN_L) {
            ropeLeftIdx = (int)i;
            p.ropeHandX = p.shoulderX + (5.2f + cosf(house.ropePhase) * 2.4f) * sc;
            p.ropeHandY = p.shoulderY + (3.2f + sinf(house.ropePhase) * 3.0f) * sc;
        } else if (house.ropeActive && isActing && r.action == RES_ACT_ROPE_TURN_R) {
            ropeRightIdx = (int)i;
            p.ropeHandX = p.shoulderX - (5.2f + cosf(house.ropePhase) * 2.4f) * sc;
            p.ropeHandY = p.shoulderY + (3.2f + sinf(house.ropePhase) * 3.0f) * sc;
        }
    }

    // Helper to draw the animated parabolic jump rope (depthPass: 0 = behind child overhead, 1 = in front of child underfoot)
    auto drawJumpRope = [&](bool frontPass) {
        if (!house.ropeActive || ropeLeftIdx < 0 || ropeRightIdx < 0) return;
        float sinP = sinf(house.ropePhase); // -1 = overhead arc behind child, +1 = sweeping down in front of child!
        bool ropeIsFront = (sinP >= 0.0f);
        if (ropeIsFront != frontPass) return;

        float x0 = poses[ropeLeftIdx].ropeHandX,  y0 = poses[ropeLeftIdx].ropeHandY;
        float x1 = poses[ropeRightIdx].ropeHandX, y1 = poses[ropeRightIdx].ropeHandY;
        float midY = (y0 + y1) * 0.5f;
        // Swing smoothly from high above child's head down to right at ground level!
        float groundY = house.y + 0.5f * S;
        float highY   = house.y - 54.0f * S;
        float peakY   = (sinP >= 0.0f) ? (midY + (groundY - midY) * sinP)
                                       : (midY + (midY - highY) * sinP);

        uint16_t ropeCol = lerp565(rgb565(245, 224, 152), rgb565(135, 128, 112), nightBlend * 0.72f);
        float thick = fmaxf(1.3f, 2.0f * S);
        float px = x0, py = y0;
        const int SEG = 14;
        for (int sIdx = 1; sIdx <= SEG; ++sIdx) {
            float t = (float)sIdx / (float)SEG;
            float arch = 4.0f * t * (1.0f - t);
            float cx = x0 + (x1 - x0) * t;
            float cy = (y0 + (y1 - y0) * t) * (1.0f - arch) + peakY * arch;
            drawLineBlend(fb, W, H, px, py, cx, cy, ropeCol, frontPass ? 0.94f : 0.72f, thick);
            px = cx; py = cy;
        }
        // Subtle moving rope shadow on meadow when sweeping low!
        if (sinP > 0.25f) {
            drawLineBlend(fb, W, H, x0 + 6 * S, groundY + 1.5f * S, x1 - 6 * S, groundY + 1.5f * S,
                          rgb565(16, 28, 18), (sinP - 0.25f) * 0.35f, fmaxf(1.0f, 1.5f * S));
        }
    };

    // Draw rope BEHIND child when swinging overhead!
    drawJumpRope(false);

    for (size_t i = 0; i < nRes; ++i) {
        const auto& r = house.residents[i];
        if (!poses[i].valid) continue;
        const ResPose& po = poses[i];

        float sc = r.scale;
        float dir = r.faceDir; // Smooth -1..+1 turn direction!
        float dirSign = (dir >= 0.0f) ? 1.0f : -1.0f;
        float wb = r.walkBlend;
        bool isActing = (r.state == 4);
        bool isWaving = (r.state == 10 || r.state == 12);
        bool isKissing = isActing && (r.action == RES_ACT_KISS_LEFT || r.action == RES_ACT_KISS_RIGHT);

        ResidentOutfit o = resolveResidentOutfit(r.style, activeSeason, currentHourFloat, effTemp, weather, nightBlend);
        // Active play (Jump Rope, Tag, Snowman, Radio Taiso) NEVER holds umbrellas in rain — everyone wears hooded raincoats (かっぱ)!
        bool isHandsBusyActivity = (r.action == RES_ACT_ROPE_TURN_L || r.action == RES_ACT_ROPE_TURN_R ||
                                    r.action == RES_ACT_ROPE_JUMP || r.action == RES_ACT_TAG_PLAY ||
                                    r.action == RES_ACT_BUILD_SNOWMAN || r.action == RES_ACT_RADIO_TAISO);
        if (wet && isHandsBusyActivity) {
            o.isCoat = true;
            o.hatType = 3; // Raincoat hood ("かっぱ") for Dad, Mom & Child!
            o.hat = o.top;
        }

        float groundY = r.y;
        float hipX = po.hipX, hipY = po.hipY;
        float shoulderX = po.shoulderX, shoulderY = po.shoulderY;
        float headX = po.headX, headY = po.headY;

        // Smooth leg stride kinematics damped by walkBlend (zero snapping when stopping/turning!)
        float stride = sinf(r.animCycle) * ((isActing && r.action == RES_ACT_TAG_PLAY) ? 4.8f : 3.5f) * sc * wb;
        float liftA  = fmaxf(0.0f,  cosf(r.animCycle)) * ((isActing && r.action == RES_ACT_TAG_PLAY) ? 2.4f : 1.5f) * sc * wb;
        float liftB  = fmaxf(0.0f, -cosf(r.animCycle)) * ((isActing && r.action == RES_ACT_TAG_PLAY) ? 2.4f : 1.5f) * sc * wb;
        float standSep = 1.05f * sc * (1.0f - wb);
        if (isActing && r.action == RES_ACT_RADIO_TAISO && house.taisoActive) {
            float tt = house.taisoTime;
            if (tt >= 4.0f && tt < 12.0f) {
                standSep = 2.6f * sc; // Sturdy wide athletic stance for bends & side stretches!
            } else if (tt >= 12.0f && tt < 15.0f) {
                float jp = fmaxf(0.0f, sinf((tt - 12.0f) * 3.1415926f * 2.666f));
                standSep = (1.2f + jp * 3.4f) * sc; // Energetic jumping-jack leg spread!
            }
        }
        float jumpLift = (isActing && (r.action == RES_ACT_JUMP || r.action == RES_ACT_ROPE_JUMP ||
                          (r.action == RES_ACT_RADIO_TAISO && house.taisoActive && house.taisoTime >= 12.0f && house.taisoTime < 15.0f)))
                         ? fmaxf(0.0f, (r.baseY - r.y) * 0.22f) : 0.0f;
        float footFarX  = hipX - stride - standSep;
        float footFarY  = groundY - liftA - jumpLift;
        float footNearX = hipX + stride + standSep;
        float footNearY = groundY - liftB - jumpLift;

        float legThick = fmaxf(1.6f, 2.3f * sc);
        float armThick = fmaxf(1.3f, 1.85f * sc);

        // 1. Soft ground shadow
        fillEllipseRot(fb, W, H, r.x, groundY + 0.6f * sc, 4.4f * sc, 1.3f * sc, 0.0f, rgb565(12, 22, 16), 0.35f);

        // 2. Far Leg (shaded behind body)
        auto drawHumanLeg = [&](float fx, float fy, uint16_t pantCol, bool isFar) {
            float midX = (hipX + fx) * 0.5f + 0.7f * sc * dir * wb;
            float midY = (hipY + fy) * 0.5f;
            if (o.isShorts || o.hasSkirt) {
                uint16_t legSkin = isFar ? lerp565(o.skin, rgb565(120, 90, 75), 0.25f) : o.skin;
                drawLineBlend(fb, W, H, hipX, hipY, midX, midY, pantCol, 1.0f, legThick);
                drawLineBlend(fb, W, H, midX, midY, fx, fy - 0.8f * sc, legSkin, 1.0f, legThick * 0.82f);
            } else {
                drawLineBlend(fb, W, H, hipX, hipY, midX, midY, pantCol, 1.0f, legThick);
                drawLineBlend(fb, W, H, midX, midY, fx, fy - 0.8f * sc, pantCol, 1.0f, legThick * 0.92f);
            }
            // Shoe smoothly rotates with dir!
            fillEllipseRot(fb, W, H, fx + 0.8f * sc * dir, fy - 0.5f * sc, 1.85f * sc, 1.0f * sc, 0.0f, o.shoe, 1.0f);
        };
        drawHumanLeg(footFarX, footFarY, o.bottomShade, true);

        // Partner & Hand-holding state (active during walk out, pause, AND walk home — unbroken until entering door!)
        const ResidentEnt* partner = (r.partnerIdx >= 0 && r.partnerIdx < (int)nRes && poses[r.partnerIdx].valid)
                                         ? &house.residents[r.partnerIdx] : nullptr;
        const ResPose* pPose = partner ? &poses[r.partnerIdx] : nullptr;
        bool isHoldingHands = (partner != nullptr) && !isKissing &&
                              (r.state >= 3 && r.state <= 5) &&
                              (partner->state >= 3 && partner->state <= 5) &&
                              (fabsf(partner->x - r.x) < r.handHoldingDist * 1.45f);

        // Shared umbrella in rain: NEVER hold umbrella during active play, and NEVER overlap two umbrellas!
        const ResidentEnt* partnerAlive = (r.partnerIdx >= 0 && r.partnerIdx < (int)nRes && house.residents[r.partnerIdx].alive)
                                              ? &house.residents[r.partnerIdx] : nullptr;
        bool isUmbrellaCarrier = false;
        if (wet && !isHandsBusyActivity) {
            if (partnerAlive != nullptr) {
                // Paired couple/parent-child: STRICTLY only ROLE_FOLLOWER carries the 1 shared umbrella
                // across ALL states (walk out, kiss, walk home, doorway entry) — Mom's red umbrella NEVER pops out!
                isUmbrellaCarrier = (r.role == ROLE_FOLLOWER);
            } else {
                // Solo resident (or leader whose partner already went inside): skip if another nearby carrier's umbrella overlaps!
                bool nearOtherCarrier = false;
                for (size_t j = 0; j < nRes; ++j) {
                    if (j == i || !poses[j].valid) continue;
                    const auto& other = house.residents[j];
                    bool otherBusy = (other.action == RES_ACT_ROPE_TURN_L || other.action == RES_ACT_ROPE_TURN_R ||
                                      other.action == RES_ACT_ROPE_JUMP || other.action == RES_ACT_TAG_PLAY ||
                                      other.action == RES_ACT_BUILD_SNOWMAN || other.action == RES_ACT_RADIO_TAISO);
                    if (otherBusy) continue;
                    bool otherHasPartner = (other.partnerIdx >= 0 && other.partnerIdx < (int)nRes && house.residents[other.partnerIdx].alive);
                    bool otherCarries = otherHasPartner ? (other.role == ROLE_FOLLOWER) : (j < i);
                    if (otherCarries && fabsf(other.x - r.x) < 26.0f * S) {
                        nearOtherCarrier = true;
                        break;
                    }
                }
                isUmbrellaCarrier = !nearOtherCarrier && (r.role != ROLE_LEADER);
            }
        }

        auto drawArm = [&](float sx, float sy, float hx, float hy, uint16_t sleeveCol, bool isFar, float elbowBias = 0.0f) {
            float ex = (sx + hx) * 0.5f + elbowBias;
            float ey = (sy + hy) * 0.5f + 0.7f * sc;
            uint16_t handCol = isFar ? lerp565(o.skin, rgb565(120, 90, 75), 0.22f) : o.skin;
            if (o.shortSleeves) {
                drawLineBlend(fb, W, H, sx, sy, ex, ey, sleeveCol, 1.0f, armThick);
                drawLineBlend(fb, W, H, ex, ey, hx, hy, handCol, 1.0f, armThick * 0.82f);
            } else {
                drawLineBlend(fb, W, H, sx, sy, ex, ey, sleeveCol, 1.0f, armThick);
                drawLineBlend(fb, W, H, ex, ey, hx, hy, sleeveCol, 1.0f, armThick * 0.90f);
            }
            fillCircleBlend(fb, W, H, hx, hy, fmaxf(0.95f, 1.08f * sc), handCol, 1.0f);
        };

        // 3. Far Arm (behind torso; skipped for front-facing Radio Taiso & front-facing goodbye wave which draw both arms cleanly in step 7!)
        float armSwing = cosf(r.animCycle) * 2.9f * sc * wb;
        bool isDoingTaiso = isActing && (r.action == RES_ACT_RADIO_TAISO) && house.taisoActive;
        bool isFrontGoodbyeWave = (r.state == 10);
        if (isDoingTaiso || isFrontGoodbyeWave) {
            // Both arms drawn cleanly in step 7 (front-facing)!
        } else if (isKissing) {
            drawArm(shoulderX, shoulderY, shoulderX + dir * 4.8f * sc, shoulderY + 3.2f * sc, o.topShade, true);
        } else if (isHoldingHands) {
            // Outer arm swings freely on the side AWAY from partner (or holds umbrella if carrier)
            float outerSide = (partner->x > r.x) ? -1.0f : 1.0f;
            if (!isUmbrellaCarrier) {
                drawArm(shoulderX + outerSide * 1.0f * sc, shoulderY,
                        shoulderX + outerSide * 2.4f * sc - armSwing * 0.7f, shoulderY + 6.0f * sc,
                        o.topShade, true, outerSide * 0.5f * sc);
            }
        } else {
            drawArm(shoulderX, shoulderY, shoulderX - armSwing, shoulderY + 6.2f * sc, o.topShade, true);
        }

        // 4. Near Leg
        drawHumanLeg(footNearX, footNearY, o.bottom, false);

        // 5. Torso / Jacket / Dress / Skirt (real clothed body!)
        float chestW = (r.style == STYLE_DAD ? 3.2f : (r.style == STYLE_MOM ? 2.7f : 2.5f)) * sc;
        float waistW = (o.isCoat ? chestW * 1.18f : (o.hasSkirt ? chestW * 1.55f : chestW * 1.02f));
        float hemY   = o.hasSkirt ? (hipY + 3.6f * sc) : (o.isCoat ? (hipY + 1.8f * sc) : (hipY + 0.5f * sc));
        float tx[4] = { shoulderX - chestW, shoulderX + chestW, hipX + waistW, hipX - waistW };
        float ty[4] = { shoulderY - 0.4f * sc, shoulderY - 0.4f * sc, hemY, hemY };
        fillPolygonBlend(fb, W, H, tx, ty, 4, o.top, 1.0f);
        if (o.hasSkirt && !o.isCoat && o.bottom != o.top) {
            float sx[4] = { hipX - chestW * 0.95f, hipX + chestW * 0.95f, hipX + waistW * 1.08f, hipX - waistW * 1.08f };
            float sy[4] = { hipY - 0.5f * sc, hipY - 0.5f * sc, hemY + 0.4f * sc, hemY + 0.4f * sc };
            fillPolygonBlend(fb, W, H, sx, sy, 4, o.bottom, 1.0f);
        } else if (o.isCoat) {
            drawLineBlend(fb, W, H, shoulderX + dir * 0.6f * sc, shoulderY, hipX + dir * 0.6f * sc, hemY, o.topShade, 0.7f, fmaxf(0.8f, 0.8f * sc));
        }

        // 6. Neck + Head + Hair + Face (Eye & Rosy Cheek smoothly track dir!)
        drawLineBlend(fb, W, H, shoulderX, shoulderY, headX, headY + 2.2f * sc, o.skin, 1.0f, fmaxf(1.2f, 1.8f * sc));
        float headR = (r.style == STYLE_CHILD ? 3.5f : 3.25f) * sc;
        fillCircleBlend(fb, W, H, headX, headY, headR, o.skin, 1.0f);

        if (r.style == STYLE_MOM) {
            fillUpperSemiCircle(fb, W, H, headX, headY - 0.3f * sc, headR * 1.12f, o.hair, 1.0f);
            fillEllipseRot(fb, W, H, headX - dir * 2.3f * sc, headY + 1.4f * sc, 2.0f * sc, 3.8f * sc, 0.12f * dir, o.hair, 1.0f);
            fillCircleBlend(fb, W, H, headX - dir * 1.2f * sc, headY - 1.8f * sc, 1.7f * sc, o.hair, 1.0f);
        } else if (r.style == STYLE_DAD) {
            fillUpperSemiCircle(fb, W, H, headX - dir * 0.2f * sc, headY - 0.6f * sc, headR * 1.08f, o.hair, 1.0f);
            fillCircleBlend(fb, W, H, headX - dir * 2.1f * sc, headY - 0.4f * sc, 1.5f * sc, o.hair, 1.0f);
        } else {
            fillUpperSemiCircle(fb, W, H, headX, headY - 0.4f * sc, headR * 1.10f, o.hair, 1.0f);
            fillCircleBlend(fb, W, H, headX - dir * 2.2f * sc, headY + 0.3f * sc, 1.4f * sc, o.hair, 1.0f);
        }

        // Cute eyes & blush smoothly follow head turn (softly closed happy eyes when genuinely kissing!)
        if (isKissing && r.kissLean > 0.62f) {
            float ex = headX + dir * 1.65f * sc;
            float ey = headY - 0.05f * sc;
            drawLineBlend(fb, W, H, ex - 0.85f * sc, ey - 0.15f * sc, ex + 0.85f * sc, ey + 0.15f * sc, eyeCol, 0.95f, fmaxf(0.9f, 0.85f * sc));
        } else if (fabsf(dir) > 0.22f) {
            fillCircleBlend(fb, W, H, headX + dir * 1.6f * sc, headY - 0.1f * sc, fmaxf(0.65f, 0.65f * sc), eyeCol, 0.95f);
        } else {
            fillCircleBlend(fb, W, H, headX - 1.1f * sc, headY - 0.1f * sc, fmaxf(0.6f, 0.6f * sc), eyeCol, 0.9f);
            fillCircleBlend(fb, W, H, headX + 1.1f * sc, headY - 0.1f * sc, fmaxf(0.6f, 0.6f * sc), eyeCol, 0.9f);
        }
        float blushA = isKissing ? (0.48f + 0.46f * r.kissLean) : (effTemp < 10.0f ? 0.38f : 0.16f);
        fillCircleBlend(fb, W, H, headX + dir * 1.8f * sc, headY + 1.1f * sc, fmaxf(0.75f, 0.85f * sc), blushCol, blushA);

        // Seasonal Hat
        if (o.hatType == 1) {
            fillUpperSemiCircle(fb, W, H, headX, headY - 1.2f * sc, headR * 1.14f, o.hat, 1.0f);
            fillCircleBlend(fb, W, H, headX - dir * 0.4f * sc, headY - headR * 1.35f, 1.25f * sc, o.hat, 1.0f);
        } else if (o.hatType == 2) {
            fillUpperSemiCircle(fb, W, H, headX, headY - 1.6f * sc, headR * 0.98f, o.hat, 1.0f);
            fillEllipseRot(fb, W, H, headX, headY - 1.5f * sc, headR * 1.75f, 1.1f * sc, 0.0f, o.hat, 1.0f);
        } else if (o.hatType == 3) {
            fillUpperSemiCircle(fb, W, H, headX - dir * 0.2f * sc, headY - 0.8f * sc, headR * 1.20f, o.hat, 0.95f);
        }

        // Cozy winter scarf + fluttering tail
        if (o.hasScarf) {
            float sway = sinf(windOffset * 3.2f + (float)i) * 1.4f * sc;
            fillEllipseRot(fb, W, H, shoulderX + dir * 0.2f * sc, shoulderY - 0.6f * sc, 3.0f * sc, 1.25f * sc, 0.0f, o.scarf, 1.0f);
            drawLineBlend(fb, W, H, shoulderX - dir * 1.6f * sc, shoulderY - 0.4f * sc,
                          shoulderX - dir * 4.4f * sc + sway * 0.5f, shoulderY + 3.2f * sc + sway * 0.4f,
                          o.scarf, 1.0f, fmaxf(1.2f, 1.6f * sc));
        }

        // 7. Foreground Arm(s): Hand-Holding Clasp + Properly Hand-Held Umbrella!
        if (isHoldingHands && partner && pPose) {
            // Exact shared hand-clasp point directly between both people!
            float avgSc = (sc + partner->scale) * 0.5f;
            float pairBob = sinf((r.role == ROLE_LEADER ? r.animCycle : partner->animCycle)) * 1.0f * avgSc * fmaxf(wb, partner->walkBlend);
            float claspX = (shoulderX + pPose->shoulderX) * 0.5f;
            float claspY = (shoulderY + pPose->shoulderY) * 0.5f + 4.4f * avgSc + pairBob;
            float innerSide = (partner->x > r.x) ? 1.0f : -1.0f;
            drawArm(shoulderX + innerSide * 1.2f * sc, shoulderY, claspX, claspY, o.top, false, -innerSide * 0.4f * sc);

            // If raining and this partner is the umbrella carrier: hold 1 big cozy shared umbrella with outer hand!
            if (isUmbrellaCarrier) {
                float outerSide = -innerSide;
                float handX = shoulderX + outerSide * 4.6f * sc;
                float handY = shoulderY + 1.0f * sc;
                drawArm(shoulderX + outerSide * 1.2f * sc, shoulderY, handX, handY, o.top, false, outerSide * 0.5f * sc);

                float canopyX = (r.x + partner->x) * 0.5f;
                float canopyY = fminf(headY, pPose->headY) - 10.5f * sc;
                float canopyR = fmaxf(15.5f * sc, fabsf(partner->x - r.x) * 0.72f + 7.0f * sc);
                // Shaft rises cleanly from outer hand beside carrier's head up to canopy!
                drawLineBlend(fb, W, H, handX, handY + 2.0f * sc, handX - outerSide * 0.6f * sc, canopyY - 1.2f * sc, stickCol, 1.0f, fmaxf(1.1f, 1.2f * sc));
                fillUpperSemiCircle(fb, W, H, canopyX, canopyY, canopyR, o.umbrella, 1.0f);
                fillUpperSemiCircle(fb, W, H, canopyX + dirSign * 1.2f * sc, canopyY - 0.5f * sc, canopyR * 0.55f, o.umbrellaHi, 0.45f);
                drawLineBlend(fb, W, H, canopyX, canopyY - canopyR, canopyX, canopyY - canopyR - 1.8f * sc, stickCol, 1.0f, fmaxf(1.0f, 1.1f * sc));
            }
        } else if (isUmbrellaCarrier) {
            if (isKissing) {
                drawArm(shoulderX, shoulderY, shoulderX + dir * 5.6f * sc, shoulderY + 2.2f * sc, o.top, false);
                float handX = shoulderX - dirSign * 4.8f * sc;
                float handY = shoulderY + 1.0f * sc;
                drawArm(shoulderX, shoulderY, handX, handY, o.topShade, true);

                float canopyX = partner ? (r.x + partner->x) * 0.5f : (r.x + dirSign * 4.5f * sc);
                float canopyY = headY - 10.5f * sc;
                float canopyR = 16.5f * sc;
                drawLineBlend(fb, W, H, handX, handY + 2.0f * sc, handX - dirSign * 0.5f * sc, canopyY - 1.2f * sc, stickCol, 1.0f, fmaxf(1.1f, 1.2f * sc));
                fillUpperSemiCircle(fb, W, H, canopyX, canopyY, canopyR, o.umbrella, 1.0f);
                fillUpperSemiCircle(fb, W, H, canopyX + dirSign * 1.2f * sc, canopyY - 0.5f * sc, canopyR * 0.55f, o.umbrellaHi, 0.45f);
                drawLineBlend(fb, W, H, canopyX, canopyY - canopyR, canopyX, canopyY - canopyR - 1.8f * sc, stickCol, 1.0f, fmaxf(1.0f, 1.1f * sc));
            } else {
                float handX = shoulderX + (isFrontGoodbyeWave ? -4.4f : (dirSign * 5.0f)) * sc;
                float handY = shoulderY + 1.4f * sc;
                drawArm(shoulderX + (isFrontGoodbyeWave ? -1.6f * sc : 0.0f), shoulderY, handX, handY, o.top, false);

                float canopyX = handX - (isFrontGoodbyeWave ? -0.4f : (dirSign * 0.5f)) * sc;
                float canopyY = headY - 9.2f * sc;
                float canopyR = 11.8f * sc;

                drawLineBlend(fb, W, H, handX, handY + 2.2f * sc, handX - dirSign * 1.1f * sc, handY + 2.6f * sc, stickCol, 1.0f, fmaxf(1.0f, 1.1f * sc));
                drawLineBlend(fb, W, H, handX, handY + 2.2f * sc, canopyX, canopyY - 1.6f * sc, stickCol, 1.0f, fmaxf(1.1f, 1.2f * sc));
                fillUpperSemiCircle(fb, W, H, canopyX, canopyY, canopyR, o.umbrella, 1.0f);
                fillUpperSemiCircle(fb, W, H, canopyX + dirSign * 1.2f * sc, canopyY - 0.5f * sc, canopyR * 0.55f, o.umbrellaHi, 0.45f);
                drawLineBlend(fb, W, H, canopyX, canopyY - canopyR, canopyX, canopyY - canopyR - 1.8f * sc, stickCol, 1.0f, fmaxf(1.0f, 1.1f * sc));
                // Even while holding an umbrella in rain, wave goodbye with the free hand toward the viewer!
                if (isFrontGoodbyeWave) {
                    float waveOff = sinf(r.animCycle * 2.5f) * 2.8f * sc;
                    drawArm(shoulderX + 2.2f * sc, shoulderY, shoulderX + 5.2f * sc + waveOff, shoulderY - 5.6f * sc, o.top, false, 0.8f * sc);
                }
            }
        } else if (isWaving) {
            if (r.state == 10) {
                // Warm front-facing goodbye wave right toward the viewer ("またね〜！")
                float waveOff = sinf(r.animCycle * 2.5f) * 3.1f * sc;
                // Relaxed left arm by side
                drawArm(shoulderX - 2.3f * sc, shoulderY, shoulderX - 3.6f * sc, shoulderY + 6.0f * sc, o.topShade, true, -0.4f * sc);
                // Cheerfully raised right arm waving side-to-side!
                drawArm(shoulderX + 2.3f * sc, shoulderY, shoulderX + 5.4f * sc + waveOff, shoulderY - 6.6f * sc, o.top, false, 1.1f * sc);
            } else {
                // Parent turning back to call Child ("おい、帰るぞ！")
                float waveOff = sinf(r.animCycle * 2.4f) * 3.4f * sc;
                drawArm(shoulderX, shoulderY, shoulderX + dir * 4.8f * sc + waveOff, shoulderY - 7.0f * sc, o.top, false);
                if (r.state == 12) {
                    float callPulse = 0.55f + 0.45f * sinf(r.animCycle * 2.0f);
                    uint16_t callCol = lerp565(rgb565(255, 245, 200), rgb565(220, 235, 255), nightBlend * 0.4f);
                    float cx = headX + dir * 5.2f * sc;
                    float cy = headY - 1.5f * sc;
                    drawLineBlend(fb, W, H, cx, cy - 1.4f * sc, cx + dir * 2.4f * sc, cy - 2.6f * sc, callCol, 0.85f * callPulse, fmaxf(1.0f, 1.1f * sc));
                    drawLineBlend(fb, W, H, cx + dir * 0.4f * sc, cy + 0.5f * sc, cx + dir * 3.0f * sc, cy + 0.5f * sc, callCol, 0.85f * callPulse, fmaxf(1.0f, 1.1f * sc));
                }
            }
        } else if (house.ropeActive && isActing && (r.action == RES_ACT_ROPE_TURN_L || r.action == RES_ACT_ROPE_TURN_R)) {
            // Circular turning arm visibly gripping the wooden jump-rope handle!
            drawArm(shoulderX, shoulderY, po.ropeHandX, po.ropeHandY, o.top, false, dir * 0.9f * sc);
            drawLineBlend(fb, W, H, po.ropeHandX - dir * 1.1f * sc, po.ropeHandY - 1.1f * sc,
                          po.ropeHandX + dir * 1.4f * sc, po.ropeHandY + 1.1f * sc, rgb565(152, 94, 52), 1.0f, fmaxf(1.6f, 2.0f * sc));
        } else if (house.ropeActive && isActing && r.action == RES_ACT_ROPE_JUMP) {
            // Cheerful bent jumping arms swinging up with each hop!
            float hopLift = fmaxf(0.0f, sinf(house.ropePhase)) * 3.2f * sc;
            drawArm(shoulderX, shoulderY, shoulderX + dir * 3.6f * sc, shoulderY + 3.5f * sc - hopLift, o.top, false);
        } else if (isActing && r.action == RES_ACT_TAG_PLAY) {
            // Energetic pumping sprint arms (chaser reaches forward playfully!)
            float reach = r.isChaser ? 2.2f * sc : 0.0f;
            drawArm(shoulderX, shoulderY, shoulderX + armSwing * 1.35f + dir * reach, shoulderY + 4.0f * sc - fabsf(armSwing) * 0.45f, o.top, false);
        } else if (isActing && r.action == RES_ACT_BUILD_SNOWMAN) {
            if (snowman.active && snowman.stage == 1) {
                // Both hands pressed directly against the rolling snowball pushing it forward!
                float targetBallX = r.isChild ? (snowman.headX - snowman.headR * 0.55f) : (snowman.botX + snowman.botR * 0.55f);
                float targetBallY = r.isChild ? (snowman.headY - snowman.headR * 0.15f) : (snowman.y - snowman.botR * 1.15f);
                drawArm(shoulderX, shoulderY, targetBallX, targetBallY, o.top, false);
            } else if (snowman.active && snowman.stage == 2) {
                // Lifting the head snowball UP ("よいしょ！") onto the base!
                drawArm(shoulderX, shoulderY, snowman.headX - dir * 1.5f * sc, snowman.headY + 1.2f * sc, o.top, false);
            } else if (snowman.active && snowman.stage == 3) {
                // Reaching up to decorate scarf, nose, arms & bucket hat!
                float reachY = shoulderY - 1.5f * sc + sinf(r.animCycle * 1.4f) * 2.2f * sc;
                drawArm(shoulderX, shoulderY, shoulderX + dir * 6.0f * sc, reachY, o.top, false);
            } else {
                // Finished -> happy cheer!
                float cheer = sinf(r.animCycle * 2.0f) * 2.5f * sc;
                drawArm(shoulderX, shoulderY, shoulderX + dir * 4.2f * sc, shoulderY - 5.5f * sc + cheer, o.top, false);
            }
        } else if (isActing && r.action == RES_ACT_UFO_WATCH) {
            if (ufo.active && ufo.isAbductionScare && i == 0 && ufo.humanLiftY > 4.0f * S) {
                // Comically flailing arms while floating up in the yellow UFO beam!
                float flail = sinf(ufo.lightPhase * 4.5f) * 4.2f * sc;
                drawArm(shoulderX, shoulderY, shoulderX + dir * 5.2f * sc, shoulderY - 5.2f * sc + flail, o.top, false);
            } else if (ufo.active && ufo.isAbductionScare && i > 0 && ufo.humanLiftY > 4.0f * S) {
                // Child reaches up toward floating parent in surprised panic!
                drawArm(shoulderX, shoulderY, shoulderX + dir * 4.6f * sc, shoulderY - 6.8f * sc, o.top, false);
            } else if (ufo.active && !ufo.isAbductionScare && ufo.phase == 3) {
                // Waving & dancing joyfully with the Grey Alien!
                float dance = sinf(ufo.phaseTimer * 7.0f + (float)i) * 3.8f * sc;
                drawArm(shoulderX, shoulderY, shoulderX + dir * 5.2f * sc, shoulderY - 4.8f * sc + dance, o.top, false);
            } else {
                drawArm(shoulderX, shoulderY, shoulderX + dir * 3.5f * sc, shoulderY + 4.5f * sc, o.top, false);
            }
            // Cute "?" (curious) or "!" (surprised!) indicator floating above head!
            if (ufo.active && (ufo.humanQuestionMark || ufo.humanExclaimMark)) {
                float mx = headX;
                float my = headY - 9.5f * sc;
                uint16_t mkCol = ufo.humanExclaimMark ? rgb565(255, 92, 92) : rgb565(255, 236, 110);
                fillCircleBlend(fb, W, H, mx, my, 4.4f * sc, rgb565(22, 28, 40), 0.78f);
                if (ufo.humanExclaimMark) {
                    drawLineBlend(fb, W, H, mx, my - 2.4f * sc, mx, my + 0.5f * sc, mkCol, 1.0f, fmaxf(1.3f, 1.5f * sc));
                    fillCircleBlend(fb, W, H, mx, my + 2.2f * sc, fmaxf(0.8f, 0.85f * sc), mkCol, 1.0f);
                } else {
                    drawLineBlend(fb, W, H, mx - 1.2f * sc, my - 2.0f * sc, mx + 1.2f * sc, my - 1.6f * sc, mkCol, 1.0f, fmaxf(1.2f, 1.3f * sc));
                    drawLineBlend(fb, W, H, mx + 1.2f * sc, my - 1.6f * sc, mx, my + 0.4f * sc, mkCol, 1.0f, fmaxf(1.2f, 1.3f * sc));
                    fillCircleBlend(fb, W, H, mx, my + 2.2f * sc, fmaxf(0.8f, 0.85f * sc), mkCol, 1.0f);
                }
            }
        } else if (isActing && r.action == RES_ACT_WATCH_FIREWORKS) {
            // Gaze happily up at the sky — Child points excitedly up at the fireworks!
            if (r.style == STYLE_CHILD && !fireworks.empty()) {
                float pointBob = sinf(r.animCycle * 1.4f) * 1.6f * sc;
                drawArm(shoulderX, shoulderY, shoulderX + dir * 4.4f * sc, shoulderY - 6.2f * sc + pointBob, o.top, false);
            } else {
                drawArm(shoulderX, shoulderY, shoulderX + armSwing * 0.4f, shoulderY + 6.0f * sc, o.top, false);
            }
        } else if (isDoingTaiso) {
            // Expressive 2-arm Morning Radio Taiso choreography (4 classic exercises + deep breath!)
            float tt = house.taisoTime;
            float shL = shoulderX - 2.4f * sc;
            float shR = shoulderX + 2.4f * sc;
            float armLen = 7.4f * sc;
            float angL = 1.35f, angR = 1.35f; // radians from horizontal outward (+down, -up!)
            float lx, ly, rx, ry;
            if (tt < 4.0f) {
                // Exercise 1: Big overhead sunrise stretch ("背伸びの運動") — sweep arms wide & high!
                float st = fmaxf(0.0f, sinf(tt * 3.1415926f * 0.5f));
                float a = 1.35f - st * 2.75f; // +1.35 (down) -> -1.40 (high overhead V!)
                lx = shL - cosf(a) * armLen; ly = shoulderY + sinf(a) * armLen;
                rx = shR + cosf(a) * armLen; ry = shoulderY + sinf(a) * armLen;
            } else if (tt < 8.0f) {
                // Exercise 2: Arm cross-and-open with rhythmic knee bends ("腕を振って脚を曲げ伸ばす")!
                float sw = sinf((tt - 4.0f) * 3.1415926f * 1.05f);
                if (sw >= 0.0f) {
                    // Open wide diagonally upward!
                    float a = 0.85f - sw * 1.55f;
                    lx = shL - cosf(a) * armLen; ly = shoulderY + sinf(a) * armLen;
                    rx = shR + cosf(a) * armLen; ry = shoulderY + sinf(a) * armLen;
                } else {
                    // Swing arms gracefully inward crossing in front!
                    float cr = -sw;
                    lx = shL + cr * 4.2f * sc; ly = shoulderY + (4.2f + cr * 1.5f) * sc;
                    rx = shR - cr * 4.2f * sc; ry = shoulderY + (4.2f + cr * 1.5f) * sc;
                }
            } else if (tt < 12.0f) {
                // Exercise 3: Energetic side bends ("体を横に曲げる運動") — top arm arches high over head!
                float u = tt - 8.0f;
                bool bendLeft = (u < 2.0f);
                float segU = fmodf(u, 2.0f);
                float b = sinf(segU * 3.1415926f);
                if (bendLeft) {
                    lx = shL - (1.8f + b * 1.2f) * sc; ly = shoulderY + (5.8f - b * 0.8f) * sc;
                    rx = shR + cosf(-0.4f - b * 1.85f) * armLen; ry = shoulderY + sinf(-0.4f - b * 1.85f) * armLen;
                } else {
                    rx = shR + (1.8f + b * 1.2f) * sc; ry = shoulderY + (5.8f - b * 0.8f) * sc;
                    lx = shL - cosf(-0.4f - b * 1.85f) * armLen; ly = shoulderY + sinf(-0.4f - b * 1.85f) * armLen;
                }
            } else if (tt < 15.0f) {
                // Exercise 4: Energetic jumping jacks ("ジャンプ＆バンザイ")!
                float jp = fmaxf(0.0f, sinf((tt - 12.0f) * 3.1415926f * 2.666f));
                float a = 1.25f - jp * 2.60f;
                lx = shL - cosf(a) * armLen; ly = shoulderY + sinf(a) * armLen;
                rx = shR + cosf(a) * armLen; ry = shoulderY + sinf(a) * armLen;
            } else {
                // Finish: Slow refreshing morning deep breath ("深呼吸")!
                float br = sinf(constrain((tt - 15.0f) / 1.2f, 0.0f, 1.0f) * 3.1415926f);
                float a = 1.35f - br * 1.75f;
                lx = shL - cosf(a) * armLen; ly = shoulderY + sinf(a) * armLen;
                rx = shR + cosf(a) * armLen; ry = shoulderY + sinf(a) * armLen;
            }
            (void)angL; (void)angR;
            drawArm(shL, shoulderY, lx, ly, o.top, false, -0.5f * sc);
            drawArm(shR, shoulderY, rx, ry, o.top, false,  0.5f * sc);
        } else if (isKissing) {
            // Warm affectionate embrace: Dad holds Mom's waist/back, Mom rests hand gently on Dad's shoulder!
            float embraceY = (r.style == STYLE_MOM) ? (shoulderY + 0.6f * sc) : (shoulderY + 3.2f * sc);
            drawArm(shoulderX, shoulderY, shoulderX + dir * 6.4f * sc, embraceY, o.top, false);
        } else {
            drawArm(shoulderX, shoulderY, shoulderX + armSwing, shoulderY + 6.2f * sc, o.top, false);
        }
    }

    // Draw rope IN FRONT of child when sweeping underfoot!
    drawJumpRope(true);

    // Cute retro portable morning radio + floating musical notes during Family Radio Taiso!
    if (house.taisoActive) {
        float rx = house.taisoRadioX;
        float ry = house.y + 1.5f * S;
        float rs = S;
        // Soft ground shadow
        fillEllipseRot(fb, W, H, rx, ry + 0.8f * rs, 7.5f * rs, 1.8f * rs, 0.0f, rgb565(12, 22, 16), 0.38f);
        // Slanted silver telescopic antenna
        uint16_t antCol = lerp565(rgb565(216, 224, 234), rgb565(120, 130, 145), nightBlend * 0.6f);
        drawLineBlend(fb, W, H, rx + 3.5f * rs, ry - 7.5f * rs, rx + 8.5f * rs, ry - 16.5f * rs, antCol, 0.95f, fmaxf(1.0f, 1.1f * rs));
        fillCircleBlend(fb, W, H, rx + 8.5f * rs, ry - 16.5f * rs, fmaxf(0.9f, 1.1f * rs), antCol, 1.0f);
        // Carry handle
        uint16_t hndCol = lerp565(rgb565(75, 82, 92), rgb565(36, 40, 48), nightBlend * 0.6f);
        drawLineBlend(fb, W, H, rx - 3.5f * rs, ry - 8.2f * rs, rx + 3.5f * rs, ry - 8.2f * rs, hndCol, 1.0f, fmaxf(1.1f, 1.3f * rs));
        // Cheerful retro red radio body
        uint16_t bodyCol = lerp565(rgb565(228, 68, 62), rgb565(120, 36, 36), nightBlend * 0.65f);
        uint16_t trimCol = lerp565(rgb565(244, 238, 222), rgb565(138, 136, 128), nightBlend * 0.65f);
        fillRectBlend(fb, W, H, (int)(rx - 6.0f * rs), (int)(ry - 7.5f * rs), max(4, (int)(12.0f * rs)), max(4, (int)(7.5f * rs)), bodyCol, 255);
        // Round speaker grille (left) + warm tuning dial (right)
        fillCircleBlend(fb, W, H, rx - 2.4f * rs, ry - 3.6f * rs, 2.3f * rs, rgb565(46, 42, 42), 0.92f);
        fillRectBlend(fb, W, H, (int)(rx + 0.8f * rs), (int)(ry - 5.6f * rs), max(2, (int)(4.0f * rs)), max(2, (int)(2.2f * rs)), trimCol, 240);
        // Floating rhythmic musical notes ("♪") rising cheerfully from the radio!
        static const uint16_t NOTE_COLS[3] = {
            rgb565(255, 224, 92), rgb565(125, 228, 255), rgb565(255, 148, 194)
        };
        for (int n = 0; n < 3; ++n) {
            float cyc = fmodf(house.taisoTime * 0.85f + n * 0.333f, 1.0f);
            float nAlpha = sinf(cyc * 3.1415926f);
            float nx = rx + sinf(cyc * 6.283f + n * 1.7f) * 5.5f * rs + (n - 1) * 3.5f * rs;
            float ny = ry - 11.0f * rs - cyc * 24.0f * rs;
            uint16_t nc = NOTE_COLS[n];
            fillCircleBlend(fb, W, H, nx, ny, fmaxf(1.2f, 1.65f * rs), nc, nAlpha * 0.95f);
            drawLineBlend(fb, W, H, nx + 1.2f * rs, ny, nx + 1.2f * rs, ny - 5.2f * rs, nc, nAlpha * 0.95f, fmaxf(1.0f, 1.15f * rs));
            drawLineBlend(fb, W, H, nx + 1.2f * rs, ny - 5.2f * rs, nx + 3.6f * rs, ny - 4.0f * rs, nc, nAlpha * 0.95f, fmaxf(1.0f, 1.15f * rs));
        }
    }

    // Cute playful golden sparkle burst when tagged in おにごっこ!
    if (house.tagSparkleTimer > 0.0f) {
        float tNorm = house.tagSparkleTimer / 0.60f;
        float rad = (1.0f - tNorm) * 16.0f * S + 4.0f * S;
        uint16_t spCol = rgb565(255, 232, 96);
        for (int k = 0; k < 6; ++k) {
            float ang = k * (6.2831853f / 6.0f) + (1.0f - tNorm) * 0.8f;
            float sx0 = house.tagSparkleX + cosf(ang) * (rad * 0.45f);
            float sy0 = house.tagSparkleY + sinf(ang) * (rad * 0.45f);
            float sx1 = house.tagSparkleX + cosf(ang) * rad;
            float sy1 = house.tagSparkleY + sinf(ang) * rad;
            drawLineBlend(fb, W, H, sx0, sy0, sx1, sy1, spCol, tNorm * 0.9f, fmaxf(1.2f, 1.8f * S));
        }
    }
}

void NatureScene::drawForegroundGrass(uint16_t* fb) {
    uint16_t gDay, gNight;
    switch (activeSeason) {
        case SEASON_SPRING: gDay = rgb565( 46, 128,  48); gNight = rgb565(10, 34, 16); break;
        case SEASON_AUTUMN: gDay = rgb565(126,  92,  30); gNight = rgb565(28, 20,  8); break;
        case SEASON_WINTER: gDay = rgb565( 84, 108,  98); gNight = rgb565(12, 22, 26); break;
        case SEASON_SUMMER:
        default:            gDay = rgb565( 27,  94,  32); gNight = rgb565( 5, 24, 10); break;
    }
    uint16_t grassCol = lerp565(gDay, gNight, nightBlend);
    if (snowLevel > 0.6f) {
        uint16_t snow = lerp565(rgb565(225, 236, 245), rgb565(120, 140, 160), nightBlend);
        grassCol = lerp565(grassCol, snow, (snowLevel - 0.6f) * 1.1f);
    }

    float wO = windOffset, wS = currentWindSpeed;
    const int N = (int)grassBlades.size();
    static float bLean[640];
    static float bInvH[640];
    static int16_t bH[640];
    int maxBL = 0;

    int count = min(N, 640);
    int baseBladeW = max(1, (int)roundf(3.2f * S));
    int tipBladeW  = max(1, (int)roundf(1.6f * S));
    // Physically grounded arc-length-preserving elastic grass bending:
    // - Calm breeze: gentle two-way sway
    // - Strong wind / typhoon: lays downwind (left) with travelling meadow ripples + tip flutter,
    //   NEVER stretches longer than the blade or snaps violently back upwind!
    float strongW = constrain((wS - 0.55f) / 1.35f, 0.0f, 1.0f);
    float steadyTheta = -tanhf(wS * 0.44f) * 1.12f; // smooth saturation up to ~-64 deg in typhoon
    float rippleSpd   = 1.15f + fminf(wS, 3.2f) * 0.72f;
    float flutterSpd  = 3.4f  + fminf(wS, 3.2f) * 1.35f;

    for (int idx = 0; idx < count; ++idx) {
        const auto& gb = grassBlades[idx];
        float iOrig = gb.x / S;
        // Per-blade flexibility variation (stiffer short blades vs supple tall blades)
        float flex = 0.82f + 0.36f * sinf((float)idx * 1.618f);
        // 1) Calm two-way breeze sway (fades gracefully as strong directional wind takes over)
        float calmSway = (fastSin(wO * 0.95f + iOrig * 0.007f) * 0.22f
                        + fastSin(wO * 1.75f + iOrig * 0.019f) * 0.10f) * fminf(wS, 1.0f) * (1.0f - strongW * 0.65f);
        // 2) Travelling wind-gust wave sweeping right->left across the meadow (always pushes downwind!)
        float gustRipple = 0.5f + 0.5f * fastSin(wO * rippleSpd + iOrig * 0.012f);
        float gustRipple2 = 0.5f + 0.5f * fastSin(wO * (rippleSpd * 1.65f) + iOrig * 0.026f + 1.3f);
        float gustPush = -(gustRipple * 0.26f + gustRipple2 * 0.14f) * strongW * flex;
        // 3) Subtle high-frequency tip flutter in strong wind (never exceeds elastic angle)
        float flutter = fastSin(wO * flutterSpd + (float)idx * 2.31f + iOrig * 0.04f) * (0.04f + 0.10f * strongW) * flex;

        float baseAng = gb.staticLean / fmaxf(10.0f * S, gb.baseH);
        float theta = constrain(baseAng + steadyTheta * flex + calmSway + gustPush + flutter, -1.36f, 0.42f);

        // True arc-length-preserving elastic bend: blade lowers cleanly as it leans!
        float l  = gb.baseH * sinf(theta) * 0.94f;
        float bL = fmaxf(4.5f * S, gb.baseH * cosf(theta * 0.90f));
        int iBL = (int)bL;
        bLean[idx] = l;
        bH[idx] = (int16_t)iBL;
        bInvH[idx] = (iBL > 0) ? (1.0f / bL) : 0.0f;
        if (iBL > maxBL) maxBL = iBL;
    }

    int yStart = max(0, H - maxBL);
    const int yStep = (W >= 1200) ? 2 : 1;
    // Supple quadratic-cubic bend curve: rooted upright at base, gracefully streaming at tips in high wind!
    float rootStiff = 0.34f - 0.16f * strongW;
    float tipCurve  = 1.0f - rootStiff;
    for (int y = yStart; y < H; y += yStep) {
        int dy = H - 1 - y;
        uint16_t* row = fb + y * W;
        uint16_t* row2 = (yStep == 2 && y + 1 < H) ? (fb + (y + 1) * W) : nullptr;
        for (int idx = 0; idx < count; ++idx) {
            if (dy >= bH[idx]) continue;
            float t = (float)dy * bInvH[idx];
            float tCurve = t * (rootStiff + tipCurve * t);
            int x0 = (int)(grassBlades[idx].x + bLean[idx] * tCurve);
            int wBlade = (t < 0.55f) ? baseBladeW : tipBladeW;
            int x1 = x0 + wBlade;
            if (x0 < 0) x0 = 0;
            if (x1 >= W) x1 = W - 1;
            for (int x = x0; x <= x1; ++x) {
                row[x] = grassCol;
                if (row2) row2[x] = grassCol;
            }
        }
    }
}

void NatureScene::drawPlaneSprite(uint16_t* fb, float x, float y, float angle, bool flipX, bool isNightPlane) {
    float ca = cosf(angle), sa = sinf(angle), fx = flipX ? -1.0f : 1.0f;
    float ps = 2.15f * S; // High-detail crisp commercial jetliner!
    auto xform = [&](float lx, float ly, float& ox, float& oy) {
        lx *= fx;
        ox = x + lx * ca - ly * sa;
        oy = y + lx * sa + ly * ca;
    };
    auto drawPoly = [&](const float* lx, const float* ly, int cnt, uint16_t col, float a = 1.0f) {
        float ox[16], oy[16];
        for (int i = 0; i < cnt; ++i) xform(lx[i] * ps, ly[i] * ps, ox[i], oy[i]);
        fillPolygonBlend(fb, W, H, ox, oy, cnt, col, a);
    };

    // Rich sunlit / twilight / night metallic jetliner palette
    float dim = isNightPlane ? 0.0f : (1.0f - nightBlend * 0.45f);
    uint16_t bodyTop   = isNightPlane ? rgb565(34, 42, 58)   : lerp565(rgb565(180, 194, 212), rgb565(250, 252, 255), dim);
    uint16_t bodyMid   = isNightPlane ? rgb565(24, 30, 44)   : lerp565(rgb565(150, 164, 184), rgb565(234, 240, 248), dim);
    uint16_t bodyBelly = isNightPlane ? rgb565(14, 18, 28)   : lerp565(rgb565(108, 120, 138), rgb565(178, 190, 206), dim);
    uint16_t wingFar   = isNightPlane ? rgb565(16, 20, 32)   : lerp565(rgb565(112, 124, 144), rgb565(182, 194, 212), dim);
    uint16_t wingNear  = isNightPlane ? rgb565(26, 32, 46)   : lerp565(rgb565(136, 148, 168), rgb565(212, 222, 236), dim);
    uint16_t wingEdge  = isNightPlane ? rgb565(42, 50, 68)   : rgb565(246, 250, 255);
    uint16_t tailRed   = isNightPlane ? rgb565(56, 26, 34)   : lerp565(rgb565(140, 44, 48),   rgb565(216, 52, 58), dim);
    uint16_t stripeCol = isNightPlane ? rgb565(44, 62, 92)   : lerp565(rgb565(52, 108, 172),  rgb565(38, 118, 206), dim);
    uint16_t engBody   = isNightPlane ? rgb565(30, 36, 50)   : lerp565(rgb565(126, 136, 152), rgb565(204, 214, 226), dim);
    uint16_t engIntake = isNightPlane ? rgb565(10, 12, 18)   : rgb565(56, 66, 80);
    uint16_t cockpitCol= isNightPlane ? rgb565(255, 230, 145): rgb565(42, 68, 102);

    // 1. Far-side upper swept wing + far horizontal stabilizer (behind fuselage for true 3D depth!)
    static const float FAR_WING_X[4] = { 5.5f, -3.5f, -7.2f, 0.5f };
    static const float FAR_WING_Y[4] = { -1.8f, -7.4f, -7.0f, -1.8f };
    drawPoly(FAR_WING_X, FAR_WING_Y, 4, wingFar);

    static const float FAR_STAB_X[4] = { -12.5f, -17.5f, -19.2f, -15.2f };
    static const float FAR_STAB_Y[4] = { -1.2f, -4.4f, -4.0f, -0.8f };
    drawPoly(FAR_STAB_X, FAR_STAB_Y, 4, wingFar);

    // 2. Sculpted Vertical Tail Fin (two-tone livery with crisp accent stripe!)
    static const float TAIL_X[5] = { -10.0f, -16.8f, -20.2f, -18.8f, -14.2f };
    static const float TAIL_Y[5] = { -2.2f, -11.4f, -11.0f, -2.6f, -1.8f };
    drawPoly(TAIL_X, TAIL_Y, 5, tailRed);
    static const float TAIL_W_X[4] = { -11.6f, -15.6f, -17.2f, -13.4f };
    static const float TAIL_W_Y[4] = { -2.3f, -7.8f, -7.6f, -2.1f };
    drawPoly(TAIL_W_X, TAIL_W_Y, 4, bodyTop, 0.92f);

    // 3. Smooth 12-vertex Aerodynamic Fuselage + Shadowed Metallic Belly + Top Specular Highlight!
    static const float FUS_X[12] = { 23.0f, 20.6f, 16.5f, 10.5f, -11.0f, -17.8f, -19.4f, -16.8f, -11.0f, 14.5f, 19.6f, 22.4f };
    static const float FUS_Y[12] = {  0.5f, -1.6f, -3.1f, -3.5f,  -3.2f,  -1.8f,  -0.6f,   0.9f,   2.8f,  2.9f,  2.3f,  1.4f };
    drawPoly(FUS_X, FUS_Y, 12, bodyMid);

    // Lower curved belly shading (gives round cylindrical 3D body!)
    static const float BEL_X[8] = { 21.6f, 17.5f, -11.0f, -18.2f, -16.8f, -11.0f, 14.5f, 19.6f };
    static const float BEL_Y[8] = {  1.1f,  0.9f,   0.8f,  -0.2f,   0.9f,   2.8f,  2.9f,  2.3f };
    drawPoly(BEL_X, BEL_Y, 8, bodyBelly, 0.88f);

    // Crisp upper sunlight highlight along fuselage crown
    float hx0, hy0, hx1, hy1;
    xform(16.0f * ps, -2.6f * ps, hx0, hy0);
    xform(-11.5f * ps, -2.4f * ps, hx1, hy1);
    drawLineBlend(fb, W, H, hx0, hy0, hx1, hy1, bodyTop, 0.92f, fmaxf(1.2f, 1.3f * ps));

    // Sleek airline cheatline stripe running nose-to-tail!
    float sx0, sy0, sx1, sy1;
    xform(18.5f * ps, 0.55f * ps, sx0, sy0);
    xform(-16.5f * ps, 0.15f * ps, sx1, sy1);
    drawLineBlend(fb, W, H, sx0, sy0, sx1, sy1, stripeCol, 0.95f, fmaxf(1.1f, 0.95f * ps));

    // 4. Angled Wrap-Around Cockpit Windshield + Specular Glint
    static const float COCK_X[4] = { 20.1f, 17.2f, 16.2f, 19.2f };
    static const float COCK_Y[4] = { -0.9f, -2.35f, -1.25f, -0.25f };
    drawPoly(COCK_X, COCK_Y, 4, cockpitCol);

    // 5. Crisp Row of 9 Cabin Passenger Windows!
    for (int i = 0; i < 9; ++i) {
        float lx = (12.8f - i * 2.85f) * ps;
        float ly = -0.85f * ps;
        float cx, cy;
        xform(lx, ly, cx, cy);
        if (isNightPlane) {
            fillGlowAdd(fb, W, H, cx, cy, 2.6f * ps, 255, 232, 120, 0.55f);
            fillCircleBlend(fb, W, H, cx, cy, fmaxf(0.8f, 0.78f * ps), rgb565(255, 246, 185), 0.98f);
        } else {
            fillCircleBlend(fb, W, H, cx, cy, fmaxf(0.75f, 0.72f * ps), rgb565(56, 86, 124), 0.92f);
        }
    }

    // 6. Near Horizontal Stabilizer
    static const float NEAR_STAB_X[4] = { -13.0f, -17.8f, -19.6f, -15.6f };
    static const float NEAR_STAB_Y[4] = { 0.4f, 3.8f, 3.4f, 0.2f };
    drawPoly(NEAR_STAB_X, NEAR_STAB_Y, 4, wingNear);

    // 7. Underslung Turbofan Jet Engine Nacelle (intake + metallic cowling + exhaust!)
    static const float ENG_X[6] = { 4.8f, 4.4f, -1.8f, -2.8f, -1.8f, 4.4f };
    static const float ENG_Y[6] = { 4.4f, 3.0f, 3.1f, 4.2f, 5.4f, 5.5f };
    drawPoly(ENG_X, ENG_Y, 6, engBody);
    float ex, ey;
    xform(4.6f * ps, 4.25f * ps, ex, ey);
    fillEllipseRot(fb, W, H, ex, ey, 0.65f * ps, 1.15f * ps, angle, engIntake, 0.95f);

    // 8. Near Swept Main Wing + Leading-Edge Highlight + Red Winglet!
    static const float WING_X[5] = { 7.2f, -3.8f, -8.8f, -7.4f, 0.6f };
    static const float WING_Y[5] = { 1.1f, 10.6f, 10.1f, 8.6f, 1.3f };
    drawPoly(WING_X, WING_Y, 5, wingNear);
    float wx0, wy0, wx1, wy1;
    xform(7.0f * ps, 1.2f * ps, wx0, wy0);
    xform(-4.2f * ps, 10.3f * ps, wx1, wy1);
    drawLineBlend(fb, W, H, wx0, wy0, wx1, wy1, wingEdge, 0.78f, fmaxf(1.0f, 0.85f * ps));

    // Cute upturned red winglet at wingtip
    static const float WLET_X[4] = { -4.4f, -6.2f, -9.2f, -8.4f };
    static const float WLET_Y[4] = { 10.2f, 11.4f, 11.0f, 9.9f };
    drawPoly(WLET_X, WLET_Y, 4, tailRed);

    // 9. Realistic Aviation Navigation & Strobe Lights (Red port / White tail strobe!)
    if (isNightPlane || nightBlend > 0.45f) {
        int strobePhase = (int)(windOffset * 3.2f) % 4;
        float nx, ny;
        xform(-6.6f * ps, 10.6f * ps, nx, ny);
        fillGlowAdd(fb, W, H, nx, ny, 4.8f * ps, 255, 48, 48, (strobePhase == 0) ? 0.95f : 0.45f);
        fillCircleBlend(fb, W, H, nx, ny, fmaxf(1.0f, 1.15f * ps), rgb565(255, 92, 92), 1.0f);

        if (strobePhase == 2) {
            float tx, ty;
            xform(-19.5f * ps, -10.8f * ps, tx, ty);
            fillGlowAdd(fb, W, H, tx, ty, 5.2f * ps, 230, 245, 255, 0.92f);
            fillCircleBlend(fb, W, H, tx, ty, fmaxf(1.0f, 1.1f * ps), rgb565(255, 255, 255), 1.0f);
        }
    }
}

// =========================================================================
// ANATOMICALLY FIXED 4-LEGGED ARTICULATED GROUND ANIMALS (ねこ・たぬき・きつね)
// =========================================================================
// - Shoulder & hip joints are anchored solidly inside the lower torso!
// - 2-segment articulated legs (upper thigh/shoulder -> knee -> paw) pivot
//   cleanly around fixed joints with natural stride lift & grounded stance!
// - Far-side legs drawn behind torso in shaded tone; near-side legs in front!
// =========================================================================
void NatureScene::drawGroundAnimal(uint16_t* fb, const GroundAnimalEnt& a) {
    if (a.type >= ANIMAL_DOG) {
        drawNewGroundAnimal(fb, a);
        return;
    }
    float dir = a.faceDir; // Smooth -1..+1 turn interpolation!
    float bodyWidthMul = fmaxf(0.42f, fabsf(dir));
    float s = a.scale;
    float wb = a.walkBlend; // 0 = standing planted, 1 = full stride
    float nuzzleShift = (a.actionState == 3 && a.nuzzleTimer > 0.0f) ? sinf(a.tailPhase * 2.2f) * 1.4f * s : 0.0f;

    // Gentle body bob synced to stride (damped smoothly to 0 when stopped)
    float bounce = fabsf(sinf(a.animTime)) * 1.8f * s * wb;
    float ox = a.x + nuzzleShift * 0.5f;
    float groundY = a.y;
    float bodyY = groundY - bounce;

    auto tx = [&](float lx) { return ox + lx * dir; };
    auto ty = [&](float ly) { return bodyY + ly; };
    (void)bodyWidthMul;

    // Articulated 2-segment leg anchored at fixed (hipX, hipY) on the body down to ground!
    auto drawLeg = [&](float hipLx, float hipLy, float legLen, float phase, bool isFront, uint16_t col, float thick) {
        float swing = sinf(a.animTime + phase) * 0.48f * wb;        // forward/back angular swing
        float lift  = fmaxf(0.0f, cosf(a.animTime + phase)) * 0.28f * wb; // natural paw lift on forward swing

        // Knee joint bends slightly naturally (front knee bends slightly back, hind knee slightly forward)
        float upperLen = legLen * 0.52f;
        float lowerLen = legLen * 0.50f;
        float upperAng = swing * 0.85f + (isFront ? 0.08f : -0.10f) * wb;
        float kneeAng  = upperAng + (isFront ? -0.35f : 0.35f) * lift;

        float hx = tx(hipLx), hy = ty(hipLy);
        float kx = hx + sinf(upperAng) * upperLen * dir;
        float ky = hy + cosf(upperAng) * upperLen;
        float px = kx + sinf(kneeAng) * lowerLen * dir;
        float py = ky + cosf(kneeAng) * lowerLen - lift * legLen * 0.25f;
        // Clamp paw so it never sinks below ground level
        if (py > groundY) py = groundY;

        drawLineBlend(fb, W, H, hx, hy, kx, ky, col, 1.0f, thick);
        drawLineBlend(fb, W, H, kx, ky, px, py, col, 1.0f, fmaxf(1.2f, thick * 0.88f));
        // Cute rounded paw at tip
        fillCircleBlend(fb, W, H, px + 0.6f * s * dir, py, thick * 0.52f, col, 1.0f);
    };

    if (a.type == ANIMAL_CAT) {
        uint16_t mainCol  = (a.catColor == CAT_BLACK) ? rgb565(46, 46, 52) : rgb565(250, 248, 245);
        uint16_t shadeCol = (a.catColor == CAT_BLACK) ? rgb565(28, 28, 34) : rgb565(205, 202, 198);
        uint16_t earInCol = (a.catColor == CAT_BLACK) ? rgb565(85, 65, 72) : rgb565(245, 175, 185);
        uint16_t eyeCol   = (a.catColor == CAT_BLACK) ? rgb565(255, 215, 60) : rgb565(40, 45, 50);

        float legLen = 8.2f * s;
        float legThick = fmaxf(1.6f, 2.5f * s);

        // 1. Far-side legs (behind body, phase-shifted by PI)
        drawLeg(-6.5f * s, -7.8f * s, legLen, 3.14159f, false, shadeCol, legThick);
        drawLeg( 6.0f * s, -7.8f * s, legLen, 0.0f,     true,  shadeCol, legThick);

        // 2. Graceful swaying tail attached solidly to rump (-10*s, -11.5*s)
        float tailWag = sinf(a.tailPhase) * 2.5f * s;
        float qx0 = -10.0f * s, qy0 = -11.5f * s;
        float qx1 = -16.5f * s, qy1 = -18.0f * s + tailWag * 0.5f;
        float qx2 = -13.0f * s + tailWag, qy2 = -25.0f * s;
        float prevX = tx(qx0), prevY = ty(qy0);
        for (int i = 1; i <= 8; ++i) {
            float t = i / 8.0f, u = 1.0f - t;
            float cx = tx(u*u*qx0 + 2*u*t*qx1 + t*t*qx2);
            float cy = ty(u*u*qy0 + 2*u*t*qy1 + t*t*qy2);
            drawLineBlend(fb, W, H, prevX, prevY, cx, cy, mainCol, 1.0f, fmaxf(1.6f, 2.8f * s));
            prevX = cx; prevY = cy;
        }

        // 3. Torso + neck + head
        fillEllipseRot(fb, W, H, tx(0), ty(-11.0f * s), 11.5f * s, 6.2f * s, 0, mainCol);
        // Smooth neck connecting torso to head
        fillCircleBlend(fb, W, H, tx(7.5f * s), ty(-14.5f * s), 4.5f * s, mainCol, 1.0f);
        // Head
        fillCircleBlend(fb, W, H, tx(9.5f * s), ty(-18.5f * s), 6.2f * s, mainCol, 1.0f);

        // Ears (cleanly seated on top of head)
        float e1x[3] = { tx(5.5f * s), tx(4.2f * s), tx(9.2f * s) };
        float e1y[3] = { ty(-22.5f * s), ty(-28.0f * s), ty(-23.8f * s) };
        fillPolygonBlend(fb, W, H, e1x, e1y, 3, mainCol);
        float e2x[3] = { tx(10.0f * s), tx(13.2f * s), tx(13.8f * s) };
        float e2y[3] = { ty(-23.8f * s), ty(-28.0f * s), ty(-21.8f * s) };
        fillPolygonBlend(fb, W, H, e2x, e2y, 3, mainCol);
        // Subtle inner ear
        fillCircleBlend(fb, W, H, tx(11.8f * s), ty(-24.6f * s), 1.3f * s, earInCol, 0.9f);

        // Calico patches
        if (a.catColor == CAT_CALICO) {
            fillCircleBlend(fb, W, H, tx(-1.5f * s), ty(-13.0f * s), 4.2f * s, rgb565(216, 112, 34), 1.0f);
            fillCircleBlend(fb, W, H, tx( 5.5f * s), ty(-19.8f * s), 2.5f * s, rgb565(45, 45, 50), 1.0f);
        }
        // Cute eye
        fillCircleBlend(fb, W, H, tx(12.2f * s), ty(-19.0f * s), fmaxf(0.9f, 1.1f * s), eyeCol, 1.0f);

        // 4. Near-side legs (in front of body, properly anchored at hip & shoulder!)
        drawLeg(-6.0f * s, -7.8f * s, legLen, 0.0f,     false, mainCol, legThick);
        drawLeg( 6.5f * s, -7.8f * s, legLen, 3.14159f, true,  mainCol, legThick);

    } else if (a.type == ANIMAL_TANUKI) {
        uint16_t brown     = rgb565(146, 114, 100);
        uint16_t darkBrown = rgb565( 82,  56,  46);
        uint16_t shadeLeg  = rgb565( 58,  38,  32);
        uint16_t belly     = rgb565(238, 232, 224);

        float legLen = 6.8f * s;
        float legThick = fmaxf(1.8f, 2.8f * s);

        // 1. Far-side legs (behind plump body)
        drawLeg(-6.8f * s, -6.5f * s, legLen, 3.14159f, false, shadeLeg, legThick);
        drawLeg( 6.2f * s, -6.5f * s, legLen, 0.0f,     true,  shadeLeg, legThick);

        // 2. Bushy striped tail attached cleanly at rump
        float tailBob = sinf(a.tailPhase) * 0.12f;
        fillEllipseRot(fb, W, H, tx(-14.5f * s), ty(-11.0f * s), 8.2f * s, 4.0f * s, (-0.35f + tailBob) * dir, brown);
        fillEllipseRot(fb, W, H, tx(-19.0f * s), ty(-12.5f * s), 3.2f * s, 3.2f * s, 0, darkBrown);

        // 3. Plump body + cream belly + head + dark eye mask + round ears
        fillEllipseRot(fb, W, H, tx(0), ty(-11.2f * s), 13.5f * s, 8.8f * s, 0, brown);
        fillEllipseRot(fb, W, H, tx(0.5f * s), ty(-9.2f * s), 7.5f * s, 5.2f * s, 0, belly);
        fillCircleBlend(fb, W, H, tx(10.5f * s), ty(-15.5f * s), 7.2f * s, brown, 1.0f);
        // Round ears
        fillCircleBlend(fb, W, H, tx(6.5f * s),  ty(-21.2f * s), 2.8f * s, darkBrown, 1.0f);
        fillCircleBlend(fb, W, H, tx(13.5f * s), ty(-21.2f * s), 2.8f * s, darkBrown, 1.0f);
        // Iconic dark eye mask + snout + bright eye
        fillEllipseRot(fb, W, H, tx(13.0f * s), ty(-16.0f * s), 3.4f * s, 2.2f * s, 0, darkBrown);
        fillCircleBlend(fb, W, H, tx(16.8f * s), ty(-14.5f * s), 1.8f * s, belly, 1.0f);
        fillCircleBlend(fb, W, H, tx(18.0f * s), ty(-14.8f * s), 1.0f * s, rgb565(30, 25, 25), 1.0f);
        fillCircleBlend(fb, W, H, tx(13.5f * s), ty(-16.2f * s), fmaxf(0.8f, 1.0f * s), rgb565(255, 255, 255), 1.0f);

        // 4. Near-side legs (anchored cleanly inside lower body)
        drawLeg(-6.0f * s, -6.5f * s, legLen, 0.0f,     false, darkBrown, legThick);
        drawLeg( 6.8f * s, -6.5f * s, legLen, 3.14159f, true,  darkBrown, legThick);

    } else { // FOX
        uint16_t foxCol    = rgb565(218, 108,  34);
        uint16_t whiteTip  = rgb565(252, 248, 242);
        uint16_t legCol    = rgb565( 58,  36,  30);
        uint16_t legShade  = rgb565( 38,  24,  20);

        float legLen = 8.6f * s;
        float legThick = fmaxf(1.5f, 2.3f * s);

        // 1. Far-side slender legs
        drawLeg(-7.0f * s, -8.2f * s, legLen, 3.14159f, false, legShade, legThick);
        drawLeg( 6.5f * s, -8.2f * s, legLen, 0.0f,     true,  legShade, legThick);

        // 2. Large fluffy tail + white tip attached solidly to rump
        float tailBob = sinf(a.tailPhase) * 0.14f;
        fillEllipseRot(fb, W, H, tx(-14.5f * s), ty(-11.8f * s), 10.5f * s, 4.6f * s, (-0.22f + tailBob) * dir, foxCol);
        fillCircleBlend(fb, W, H, tx(-22.5f * s), ty(-10.2f * s), 3.4f * s, whiteTip, 1.0f);

        // 3. Slender torso + white chest + head + pointed muzzle + tall pointed ears
        fillEllipseRot(fb, W, H, tx(0), ty(-11.2f * s), 12.2f * s, 5.8f * s, 0, foxCol);
        fillCircleBlend(fb, W, H, tx(8.5f * s), ty(-12.2f * s), 3.8f * s, whiteTip, 1.0f); // fluffy white chest
        fillCircleBlend(fb, W, H, tx(9.5f * s), ty(-16.2f * s), 5.4f * s, foxCol, 1.0f);

        // Pointed muzzle + white cheek + black nose tip
        float sx[3] = { tx(10.0f * s), tx(19.5f * s), tx(10.0f * s) };
        float sy[3] = { ty(-13.2f * s), ty(-15.0f * s), ty(-18.5f * s) };
        fillPolygonBlend(fb, W, H, sx, sy, 3, foxCol);
        fillEllipseRot(fb, W, H, tx(13.0f * s), ty(-14.2f * s), 3.5f * s, 1.6f * s, 0, whiteTip);
        fillCircleBlend(fb, W, H, tx(19.2f * s), ty(-15.0f * s), 1.2f * s, rgb565(25, 22, 22), 1.0f);
        fillCircleBlend(fb, W, H, tx(12.2f * s), ty(-16.8f * s), fmaxf(0.8f, 1.0f * s), rgb565(25, 22, 22), 1.0f);

        // Tall pointed ears with dark tips
        float e1x[3] = { tx(5.5f * s), tx(3.8f * s), tx(8.8f * s) };
        float e1y[3] = { ty(-19.5f * s), ty(-27.2f * s), ty(-20.8f * s) };
        fillPolygonBlend(fb, W, H, e1x, e1y, 3, foxCol);
        float e2x[3] = { tx(9.5f * s), tx(13.8f * s), tx(13.0f * s) };
        float e2y[3] = { ty(-20.8f * s), ty(-27.2f * s), ty(-19.0f * s) };
        fillPolygonBlend(fb, W, H, e2x, e2y, 3, foxCol);
        fillCircleBlend(fb, W, H, tx(4.2f * s), ty(-26.2f * s), 1.2f * s, legCol, 1.0f);
        fillCircleBlend(fb, W, H, tx(13.4f * s), ty(-26.2f * s), 1.2f * s, legCol, 1.0f);

        // 4. Near-side slender legs (anchored cleanly at hip & shoulder!)
        drawLeg(-6.2f * s, -8.2f * s, legLen, 0.0f,     false, legCol, legThick);
        drawLeg( 7.0f * s, -8.2f * s, legLen, 3.14159f, true,  legCol, legThick);
    }
}

void NatureScene::drawSeasonalParticles(uint16_t* fb, bool snowLayerOnly) {
    if (seasonalParticles.empty()) return;
    static const uint16_t SAKURA_COLS[3] = {
        rgb565(255, 205, 222), rgb565(255, 175, 200), rgb565(255, 232, 240)
    };
    static const uint16_t AUTUMN_COLS[3] = {
        rgb565(225,  68,  28), rgb565(242, 132,  26), rgb565(248, 192,  42)
    };
    static const uint16_t SUMMER_LEAF_COLS[3] = {
        rgb565( 68, 152,  62), rgb565( 96, 174,  72), rgb565(158, 186,  64)
    };
    static const uint16_t STORM_LEAF_COLS[3] = {
        rgb565( 52, 118,  58), rgb565( 88, 128,  48), rgb565(126,  92,  42)
    };
    uint16_t snowClumpCol = lerp565(rgb565(248, 252, 255), rgb565(178, 198, 224), nightBlend * 0.72f);
    uint16_t snowShadeCol = lerp565(rgb565(204, 220, 238), rgb565(116, 138, 168), nightBlend * 0.75f);

    for (const auto& sp : seasonalParticles) {
        bool isSnow = (sp.kind == PARTICLE_SNOW_CLUMP || sp.kind == PARTICLE_SNOW_DUST);
        if (snowLayerOnly != isSnow) continue;
        if (sp.kind == PARTICLE_SNOW_CLUMP) {
            float fade = fminf(1.0f, (sp.maxLife - sp.life) * 2.0f);
            fillEllipseRot(fb, W, H, sp.x, sp.y + 0.6f * S, sp.size * 1.05f, sp.size * 0.75f, sp.phase * 0.4f, snowShadeCol, 0.75f * fade);
            fillEllipseRot(fb, W, H, sp.x, sp.y, sp.size * 0.95f, sp.size * 0.70f, sp.phase * 0.4f, snowClumpCol, 0.95f * fade);
        } else if (sp.kind == PARTICLE_SNOW_DUST) {
            float fade = constrain(1.0f - sp.life / sp.maxLife, 0.0f, 1.0f);
            fillCircleBlend(fb, W, H, sp.x, sp.y, sp.size, snowClumpCol, 0.68f * fade);
        } else {
            const uint16_t* pal = (weather == WEATHER_TYPHOON) ? STORM_LEAF_COLS
                                : (sp.kind == PARTICLE_SAKURA ? SAKURA_COLS
                                : (activeSeason == SEASON_SUMMER ? SUMMER_LEAF_COLS : AUTUMN_COLS));
            uint16_t col = lerp565(pal[sp.colorIdx], rgb565(70, 62, 68), nightBlend * 0.65f);
            float rx = sp.size;
            float ry = fmaxf(0.85f, sp.size * (0.42f + 0.42f * fabsf(fastSin(sp.phase))));
            float tilt = fastSin(sp.phase) * 0.65f;
            fillEllipseRot(fb, W, H, sp.x, sp.y, rx, ry, tilt, col, 0.90f);
        }
    }
}

void NatureScene::drawCloud(uint16_t* fb, const CloudEnt& c) {
    // Rich sunlit top + cool shadowed underside responsive to sunrise/sunset/day/night/storm!
    float twilight = 0.0f;
    if (currentHourFloat >= 5.0f && currentHourFloat <= 7.5f) {
        twilight = 1.0f - fabsf(currentHourFloat - 6.0f) / 1.5f;
    } else if (currentHourFloat >= 16.5f && currentHourFloat <= 18.8f) {
        twilight = 1.0f - fabsf(currentHourFloat - 17.6f) / 1.2f;
    }
    twilight = constrain(twilight, 0.0f, 1.0f) * (1.0f - stormSkyBlend * 0.85f);

    uint16_t topCol, botCol;
    if (c.isDark) {
        topCol = lerp565(rgb565(108, 118, 134), rgb565(36, 44, 58), nightBlend);
        botCol = lerp565(rgb565( 54,  62,  76), rgb565(18, 22, 32), nightBlend);
    } else {
        topCol = lerp565(rgb565(255, 255, 255), rgb565(142, 160, 186), nightBlend * 0.78f);
        botCol = lerp565(rgb565(196, 210, 228), rgb565( 52,  64,  84), nightBlend * 0.82f);
        if (twilight > 0.02f) {
            topCol = lerp565(topCol, rgb565(255, 206, 168), twilight * 0.78f);
            botCol = lerp565(botCol, rgb565(152, 116, 148), twilight * 0.72f);
        }
        if (rainSkyBlend > 0.1f) {
            topCol = lerp565(topCol, rgb565(168, 178, 192), rainSkyBlend * 0.55f);
            botCol = lerp565(botCol, rgb565(104, 114, 128), rainSkyBlend * 0.65f);
        }
    }

    float sc = c.scale;
    for (int i = 0; i < c.puffCount; ++i) {
        const auto& pf = c.puffs[i];
        float px = c.x + pf.ox * sc;
        float py = c.y + pf.oy * sc;
        float rx = pf.rx * sc;
        float ry = pf.ry * sc;
        if (px + rx * 1.2f < 0.0f || px - rx * 1.2f > (float)W) continue;
        float a = constrain(c.opacity * pf.density, 0.04f, 0.94f);
        fillSoftCloudPuff(fb, W, H, px, py, rx, ry, topCol, botCol, a, pf.warp);
    }
}

// =========================================================================
// LIFELIKE ARTICULATED FLAPPING & GLIDING BIRDS
// =========================================================================
void NatureScene::drawBird(uint16_t* fb, const BirdEnt& b) {
    float dir = (b.speed >= 0.0f) ? 1.0f : -1.0f;
    float s = b.scale * 1.45f; // Crisp, clearly visible flying birds!
    float pitch = constrain(b.vy / (fabsf(b.speed) + 30.0f), -0.32f, 0.32f) * dir;
    float cp = cosf(pitch), sp = sinf(pitch);

    auto xf = [&](float lx, float ly, float& ox, float& oy) {
        lx *= dir;
        ox = b.x + lx * cp - ly * sp;
        oy = b.y + lx * sp + ly * cp;
    };

    // Species plumage palettes (gently dimmed at night)
    uint16_t bodyCol, bellyCol, wingNearCol, wingFarCol, beakCol;
    if (b.species == 1) { // White gull / egret
        bodyCol     = lerp565(rgb565(242, 246, 250), rgb565(120, 132, 150), nightBlend * 0.72f);
        bellyCol    = lerp565(rgb565(255, 255, 255), rgb565(138, 150, 168), nightBlend * 0.72f);
        wingNearCol = lerp565(rgb565(220, 228, 238), rgb565( 96, 108, 126), nightBlend * 0.72f);
        wingFarCol  = lerp565(rgb565(168, 178, 192), rgb565( 66,  76,  92), nightBlend * 0.72f);
        beakCol     = lerp565(rgb565(242, 178,  48), rgb565(120,  92,  40), nightBlend * 0.7f);
    } else if (b.species == 2) { // Migratory goose / crane (V-formation)
        bodyCol     = lerp565(rgb565( 96,  84,  74), rgb565( 28,  30,  38), nightBlend * 0.78f);
        bellyCol    = lerp565(rgb565(176, 166, 152), rgb565( 58,  62,  72), nightBlend * 0.78f);
        wingNearCol = lerp565(rgb565( 78,  68,  60), rgb565( 22,  24,  32), nightBlend * 0.78f);
        wingFarCol  = lerp565(rgb565( 48,  42,  38), rgb565( 14,  16,  22), nightBlend * 0.78f);
        beakCol     = lerp565(rgb565(216, 146,  52), rgb565( 90,  68,  34), nightBlend * 0.75f);
    } else { // Swallow / songbird
        bodyCol     = lerp565(rgb565( 44,  56,  78), rgb565( 16,  20,  30), nightBlend * 0.78f);
        bellyCol    = lerp565(rgb565(232, 224, 210), rgb565( 82,  86,  98), nightBlend * 0.78f);
        wingNearCol = lerp565(rgb565( 34,  44,  66), rgb565( 12,  16,  24), nightBlend * 0.78f);
        wingFarCol  = lerp565(rgb565( 22,  28,  44), rgb565(  8,  10,  16), nightBlend * 0.78f);
        beakCol     = lerp565(rgb565(228, 168,  58), rgb565(100,  78,  36), nightBlend * 0.75f);
    }

    // 2-segment articulated wingbeat with natural phase-lagged wrist flex!
    float g = b.glideBlend;
    float shoulderFlap = sinf(b.wingPhase) * (1.0f - g) + (-0.18f) * g;
    float wristFlap    = sinf(b.wingPhase - 0.78f) * (1.0f - g) + (0.04f) * g;

    float spanMul = (b.species == 1 || b.species == 2) ? 1.22f : 1.0f;

    auto drawArticulatedWing = [&](float offX, float offY, float scaleW, uint16_t col) {
        // Inner wing (shoulder -> wrist/elbow)
        float shFx = (offX + 2.4f) * s, shFy = (offY - 0.6f) * s;
        float shBx = (offX - 2.6f) * s, shBy = (offY + 0.7f) * s;

        float elbowX = (offX - 1.2f * spanMul) * s * scaleW;
        float elbowY = (offY - shoulderFlap * 6.8f * spanMul - 1.2f) * s * scaleW;

        // Outer primaries (wrist -> swept tapered wingtip!)
        float tipX = (offX - 7.8f * spanMul - fabsf(wristFlap) * 1.6f) * s * scaleW;
        float tipY = (offY - (shoulderFlap * 5.2f + wristFlap * 7.6f) * spanMul - 1.5f) * s * scaleW;

        float px[4], py[4];
        xf(shFx, shFy, px[0], py[0]);
        xf(elbowX + 1.1f * s, elbowY, px[1], py[1]);
        xf(tipX, tipY, px[2], py[2]);
        xf(shBx, shBy, px[3], py[3]);
        fillPolygonBlend(fb, W, H, px, py, 4, col, 1.0f);
        // Crisp primary edge stroke so wingtips stay sharp at any angle
        drawLineBlend(fb, W, H, px[1], py[1], px[2], py[2], col, 1.0f, fmaxf(1.0f, 1.2f * s));
    };

    // 1. Far wing (slightly behind & higher in perspective, shaded darker!)
    drawArticulatedWing(1.2f, -1.0f, 0.86f, wingFarCol);

    // 2. Tail feathers (forked for swallows, sleek fan for gulls/geese)
    float tx[4], ty[4];
    if (b.species == 0) {
        xf(-5.0f * s,  0.0f,      tx[0], ty[0]);
        xf(-11.0f * s, -2.2f * s, tx[1], ty[1]);
        xf(-8.5f * s,  0.2f * s,  tx[2], ty[2]);
        xf(-11.0f * s,  2.2f * s, tx[3], ty[3]);
    } else {
        xf(-5.2f * s, -0.8f * s,  tx[0], ty[0]);
        xf(-10.5f * s, -2.0f * s, tx[1], ty[1]);
        xf(-10.5f * s,  1.8f * s, tx[2], ty[2]);
        xf(-5.2f * s,  1.0f * s,  tx[3], ty[3]);
    }
    fillPolygonBlend(fb, W, H, tx, ty, 4, bodyCol, 1.0f);

    // 3. Streamlined Body + Lighter Belly + Extended Neck/Head + Pointed Beak
    float bx, by, hx, hy;
    xf(0.0f, 0.0f, bx, by);
    fillEllipseRot(fb, W, H, bx, by, 5.8f * s, 2.3f * s, pitch, bodyCol, 1.0f);
    float belX, belY;
    xf(0.5f * s, 0.8f * s, belX, belY);
    fillEllipseRot(fb, W, H, belX, belY, 4.2f * s, 1.2f * s, pitch, bellyCol, 0.9f);

    float neckLen = (b.species == 2) ? 7.8f : 5.8f;
    xf(neckLen * s, -0.7f * s, hx, hy);
    if (b.species == 2) {
        float nx0, ny0;
        xf(4.0f * s, -0.3f * s, nx0, ny0);
        drawLineBlend(fb, W, H, nx0, ny0, hx, hy, bodyCol, 1.0f, fmaxf(1.4f, 1.8f * s));
    }
    fillCircleBlend(fb, W, H, hx, hy, fmaxf(1.2f, 1.85f * s), bodyCol, 1.0f);

    // Pointed beak
    float bkX0, bkY0, bkX1, bkY1, bkX2, bkY2;
    xf((neckLen + 1.2f) * s, -1.2f * s, bkX0, bkY0);
    xf((neckLen + 4.2f) * s, -0.4f * s, bkX1, bkY1);
    xf((neckLen + 1.2f) * s,  0.4f * s, bkX2, bkY2);
    float bkx[3] = { bkX0, bkX1, bkX2 };
    float bky[3] = { bkY0, bkY1, bkY2 };
    fillPolygonBlend(fb, W, H, bkx, bky, 3, beakCol, 1.0f);

    // 4. Near wing (full foreground plumage!)
    drawArticulatedWing(0.2f, 0.2f, 1.04f, wingNearCol);
}

void NatureScene::drawFireworks(uint16_t* fb) {
    if (fireworks.empty()) return;
    uint16_t gold = rgb565(255, 232, 156);
    for (const auto& fw : fireworks) {
        if (!fw.exploding) {
            // Glowing ascending rocket + graceful golden spark tail behind the distant mountains!
            float tailLen = fmaxf(14.0f, fw.speed * 0.085f);
            drawGradLineBlend(fb, W, H, fw.x, fw.y + tailLen, fw.x, fw.y, gold, 0.05f, 0.92f, fmaxf(1.5f, 2.0f * S));
            fillGlowAdd(fb, W, H, fw.x, fw.y, 7.5f * S, 255, 225, 130, 0.72f);
            fillCircleBlend(fb, W, H, fw.x, fw.y, fmaxf(1.5f, 2.1f * S), rgb565(255, 255, 240), 1.0f);
        } else {
            for (const auto& p : fw.particles) {
                if (p.life <= 0.0f) continue;
                float a = constrain(p.life / p.maxLife, 0.0f, 1.0f);
                // Crisp twinkling chrysanthemum sparks with trailing motion streak!
                float tailX = p.x - p.vx * 0.035f;
                float tailY = p.y - p.vy * 0.035f;
                drawGradLineBlend(fb, W, H, tailX, tailY, p.x, p.y, fw.color565, 0.0f, a * 0.75f, fmaxf(1.1f, 1.4f * S));
                fillGlowAdd(fb, W, H, p.x, p.y, 5.2f * S, fw.cr, fw.cg, fw.cb, a * 0.48f);
                fillCircleBlend(fb, W, H, p.x, p.y, fmaxf(1.3f, 1.8f * S), fw.color565, a);
            }
        }
    }
}

void NatureScene::drawEntities(uint16_t* fb) {
    uint16_t white = rgb565(255, 255, 255);

    // Volumetric organic painted clouds (unique per-cloud shape, size, density & lighting!)
    for (const auto& c : clouds) {
        drawCloud(fb, c);
    }

    for (const auto& p : contrails) {
        float a = fmaxf(0.0f, 1.0f - p.age / p.maxAge) * 0.6f;
        fillCircleBlend(fb, W, H, p.x, p.y, p.size, white, a);
    }

    for (const auto& a : airplanes) {
        drawPlaneSprite(fb, a.x, a.y, 0.0f, a.direction == -1, a.isNightPlane);
    }

    bool isN = (currentHourFloat < 6.0f || currentHourFloat >= 18.0f);
    for (const auto& c : skywritings) {
        drawPlaneSprite(fb, c.px, c.py, c.angle, false, isN);
    }

    for (const auto& b : birds) {
        if (!b.visible) continue;
        drawBird(fb, b);
    }

    for (const auto& s : shootingStars) {
        float tx = s.x - cosf(s.angle) * s.len;
        float ty = s.y - sinf(s.angle) * s.len;
        drawGradLineBlend(fb, W, H, s.x, s.y, tx, ty, white, 1.0f, 0.0f, 2.2f);
        fillGlowAdd(fb, W, H, s.x, s.y, 5.0f, 255, 255, 255, 0.7f);
    }

    for (const auto& f : fireflies) {
        float lifeEnv = fminf(1.0f, fminf(f.life / f.maxLife * 2.5f, (f.maxLife - f.life) * 2.0f));
        float twinkle = 0.28f + 0.72f * powf(0.5f + 0.5f * sinf(f.noiseOffset * 3.4f), 2.0f);
        float a = lifeEnv * twinkle;
        if (a <= 0.02f) continue;
        fillGlowAdd(fb, W, H, f.x, f.y, f.r * 4.5f, 180, 255, 0, a * 0.78f);
        fillCircleBlend(fb, W, H, f.x, f.y, f.r, rgb565(200, 255, 50), a);
        fillCircleBlend(fb, W, H, f.x, f.y, f.r * 0.6f, rgb565(255, 255, 200), a);
    }

    for (const auto& a : animals) drawGroundAnimal(fb, a);

    for (const auto& lv : loveEffects) {
        float fadeIn = fminf(1.0f, lv.age * 4.0f);
        float fadeOut = fmaxf(0.0f, 1.0f - lv.age / lv.maxAge);
        float a = fadeIn * fadeOut;
        float pulse = 1.0f + sinf(lv.age * 6.0f) * 0.12f;
        // Delicate, natural-sized floating hearts (~11-15px at 1280p, proportional to the couple!)
        float hScale = 1.05f * lv.baseScale * pulse * S;
        fillGlowAdd(fb, W, H, lv.x, lv.y, hScale * 9.5f, 255, 110, 165, a * 0.30f);
        fillHeartBlend(fb, W, H, lv.x, lv.y, hScale, hScale, rgb565(255, 88, 142), a);
    }

    for (const auto& l : lightnings) {
        float a = fminf(1.0f, l.life * 5.0f);
        fillRectBlend(fb, W, H, 0, 0, W, H, white, (uint8_t)(a * 0.30f * 255.0f));
        uint16_t boltCol = rgb565(255, 255, 220);
        float px = l.startX, py = 0.0f;
        for (const auto& pt : l.points) {
            drawLineBlend(fb, W, H, px, py, pt.x, pt.y, boltCol, a * 0.45f, 4.0f);
            drawLineBlend(fb, W, H, px, py, pt.x, pt.y, white,   a,         1.6f);
            px = pt.x; py = pt.y;
        }
    }
}

void NatureScene::drawPrecipitations(uint16_t* fb) {
    uint16_t rainCol = rgb565(205, 226, 255);
    uint16_t snowCol = rgb565(255, 255, 255);
    for (const auto& p : precipitations) {
        if (p.type == WEATHER_SNOW) {
            fillCircleBlend(fb, W, H, p.x, p.y, p.size, snowCol, 0.82f);
        } else if (p.type == WEATHER_DRIZZLE) {
            // Silky tapered drizzle streaks (transparent tail -> soft glowing droplet tip) — buttery smooth!
            float dx = p.speedX * 0.085f;
            drawGradLineBlend(fb, W, H, p.x, p.y, p.x + dx, p.y + p.size, rainCol, 0.04f, 0.42f, 1.0f);
        } else if (p.type == WEATHER_TYPHOON) {
            // Driving steep-slanted typhoon rain sheets!
            float dx = p.speedX * 0.055f;
            float dy = p.size * 0.82f;
            drawGradLineBlend(fb, W, H, p.x, p.y, p.x + dx, p.y + dy, rainCol, 0.12f, 0.72f, 1.35f);
        } else {
            float tipAlpha = (p.type == WEATHER_THUNDERSTORM) ? 0.68f : 0.54f;
            drawGradLineBlend(fb, W, H, p.x, p.y, p.x + p.speedX * 0.085f, p.y + p.size, rainCol, 0.06f, tipAlpha, 1.05f);
        }
    }
    // Dynamic horizontal wind-gust ribbons during Typhoon or Strong Wind!
    if (weather == WEATHER_TYPHOON || weather == WEATHER_WINDY || windGustBoost > 0.6f) {
        uint16_t gustCol = rgb565(220, 236, 250);
        int nRib = (weather == WEATHER_TYPHOON) ? 6 : 4;
        float ribAlpha = (weather == WEATHER_TYPHOON) ? 0.32f : 0.22f;
        float ribSpd = (weather == WEATHER_TYPHOON) ? 280.0f : 210.0f;
        for (int i = 0; i < nRib; ++i) {
            float gy = H * (0.16f + i * 0.16f) + fastSin(windOffset * 2.2f + i * 1.7f) * 14.0f * S;
            float gx = (float)W - fmodf(windOffset * (ribSpd + i * 38.0f) * S + i * 165.0f, (float)W + 180.0f * S) + 90.0f * S;
            float glen = (75.0f + (i % 3) * 38.0f) * S;
            drawGradLineBlend(fb, W, H, gx, gy, gx - glen, gy + 4.0f * S, gustCol, ribAlpha, 0.0f, fmaxf(1.4f, 2.2f * S));
        }
    }
}

void NatureScene::draw(uint16_t* fb) {
    bool isN = (currentHourFloat < 6.0f || currentHourFloat >= 18.0f);
    float celestialVis = 1.0f - fminf(0.88f, cloudyBlend * 0.72f + fogBlend * 0.68f + rainSkyBlend * 0.75f + stormSkyBlend * 0.90f);

    drawSky(fb);
    drawStars(fb, currentHourFloat, nightBlend);
    drawConstellation(fb);
    drawAurora(fb);
    drawSun(fb, currentHourFloat, celestialVis);
    drawMoon(fb, currentHourFloat, celestialVis);
    drawRainbow(fb);
    if (!fireworks.empty()) drawFireworks(fb);
    drawTerrain(fb);
    drawFogLayers(fb, false);
    drawHouse(fb, isN);
    drawTree(fb);
    drawSeasonalParticles(fb, true); // Falling snow clumps & ground puffs stay cleanly at tree/house depth behind foreground grass!
    if (owl.active) drawOwl(fb);
    if (snowman.active) drawSnowman(fb);
    if (!house.residents.empty()) drawResidents(fb);
    if (ufo.active) drawUfoAndAlien(fb);
    drawForegroundGrass(fb);
    drawEntities(fb);
    if (!insects.empty()) drawInsects(fb);
    drawSeasonalParticles(fb, false); // Drifting autumn leaves & sakura petals in foreground!
    drawFogLayers(fb, true);
    if (!precipitations.empty() || weather == WEATHER_WINDY || windGustBoost > 0.6f) {
        drawPrecipitations(fb);
    }
}

bool NatureScene::hasLivelyAnimations() const {
    return weather != WEATHER_CLEAR || windGustBoost > 0.2f ||
           !fireworks.empty() || !fireworkDisplays.empty() ||
           !shootingStars.empty() || !meteorShowers.empty() ||
           !lightnings.empty() || !airplanes.empty() || !skywritings.empty() ||
           !birds.empty() || !animals.empty() || !house.residents.empty() ||
           !fireflies.empty() || !loveEffects.empty() || !seasonalParticles.empty() ||
           !insects.empty() || owl.active || ufo.active || aurora.active;
}

int NatureScene::getTotalEntityCount() const {
    return (int)(clouds.size() + contrails.size() + airplanes.size() + skywritings.size() +
                 birds.size() + shootingStars.size() + meteorShowers.size() + fireflies.size() +
                 lightnings.size() + fireworkDisplays.size() + fireworks.size() + animals.size() +
                 loveEffects.size() + precipitations.size() + seasonalParticles.size() +
                 insects.size() + house.residents.size() + (owl.active ? 1 : 0) + (ufo.active ? 1 : 0));
}

void NatureScene::fillAudioState(AmbientAudioState& out) const {
    out.hourFloat = currentHourFloat;
    out.season = activeSeason;
    out.weather = weather;
    out.windSpeed = currentWindSpeed;
    out.snowLevel = snowLevel;
    out.isNight = (currentHourFloat < 6.0f || currentHourFloat >= 18.0f);
    out.hasFireflies = !fireflies.empty();
    out.hasSummerCicada = false;
    out.hasNightCrickets = false;
    for (const auto& ins : insects) {
        if (!ins.alive) continue;
        if (ins.type == INSECT_CICADA) out.hasSummerCicada = true;
        if (ins.type == INSECT_CRICKET || ins.type == INSECT_SUZUMUSHI) out.hasNightCrickets = true;
    }
    out.ufoBeamIntensity = ufo.active ? (ufo.beamAlpha * ufo.beamFlicker) : 0.0f;
    out.ufoBeamPitch = (ufo.active && ufo.isAbductionScare && ufo.humanLiftY > 2.0f) ? 1.24f : 1.0f;

    // Check if any visible resident is outside holding an umbrella (exclude raincoat-only active play!)
    bool umb = false;
    if (isWetWeather()) {
        for (const auto& r : house.residents) {
            bool handsBusy = (r.action == RES_ACT_ROPE_TURN_L || r.action == RES_ACT_ROPE_TURN_R ||
                              r.action == RES_ACT_ROPE_JUMP || r.action == RES_ACT_TAG_PLAY ||
                              r.action == RES_ACT_BUILD_SNOWMAN || r.action == RES_ACT_RADIO_TAISO);
            if (r.alive && r.isVisible && !handsBusy && r.state >= 1 && r.state <= 6) {
                umb = true;
                break;
            }
        }
    }
    out.umbrellaActive = umb;

    // Distant airplane proximity & subtle Doppler shift!
    float bestPlane = 0.0f;
    float bestDoppler = 0.0f;
    float halfW = (float)W * 0.5f;
    for (const auto& a : airplanes) {
        if (!a.alive) continue;
        float dist = fabsf(a.x - halfW) / fmaxf(1.0f, halfW * 1.15f);
        float prox = constrain(1.0f - dist, 0.0f, 1.0f);
        prox = prox * prox;
        if (prox > bestPlane) {
            bestPlane = prox;
            float rel = (halfW - a.x) * (float)a.direction / fmaxf(1.0f, halfW);
            bestDoppler = constrain(rel, -1.0f, 1.0f);
        }
    }
    for (const auto& c : skywritings) {
        if (!c.alive) continue;
        float dist = fabsf(c.px - halfW) / fmaxf(1.0f, halfW * 1.15f);
        float prox = constrain(1.0f - dist, 0.0f, 1.0f);
        if (prox > bestPlane) {
            bestPlane = prox;
            bestDoppler = constrain((halfW - c.px) / fmaxf(1.0f, halfW), -1.0f, 1.0f);
        }
    }
    out.airplaneIntensity = bestPlane;
    out.airplaneDoppler = bestDoppler;
}
