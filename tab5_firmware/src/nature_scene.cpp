#include "nature_scene.h"
#include "gfx_utils.h"
#include <algorithm>
#include <math.h>

using namespace gfx;

// =========================================================================
// REAL-WORLD J2000 ASTRONOMICAL CONSTELLATION CATALOG (14 Iconic Constellations)
// Exact J2000 Right Ascension (hours), Declination (deg), visual magnitude & spectral class!
// Spectral class: 0=O/B icy blue-white, 1=A/F pure white, 2=G golden, 3=K warm orange, 4=M fiery red-orange
// =========================================================================
struct RealStarDef {
    float raH;
    float decDeg;
    float mag;
    uint8_t spec;
};

struct RealConstellationDef {
    const char* name;
    uint8_t starCount;
    RealStarDef stars[8];
    uint8_t lineCount;
    uint8_t lines[8][2];
};

static constexpr int REAL_CONST_COUNT = 14;
static const RealConstellationDef REAL_CONSTELLATIONS[REAL_CONST_COUNT] = {
    // 0: Orion (オリオン座 — Winter iconic hourglass + 3-star belt!)
    { "Orion", 7, {
        { 5.9195f,  7.407f, 0.50f, 4 }, // 0: Betelgeuse (red-orange supergiant!)
        { 5.4189f,  6.350f, 1.64f, 0 }, // 1: Bellatrix
        { 5.2423f, -8.202f, 0.13f, 0 }, // 2: Rigel (blazing blue-white!)
        { 5.7959f, -9.670f, 2.09f, 0 }, // 3: Saiph
        { 5.6793f, -1.943f, 1.77f, 0 }, // 4: Alnitak (belt L)
        { 5.6036f, -1.202f, 1.69f, 0 }, // 5: Alnilam (belt C)
        { 5.5334f, -0.299f, 2.23f, 0 }  // 6: Mintaka (belt R)
    }, 8, {{0,1},{0,4},{1,6},{4,5},{5,6},{4,3},{6,2},{2,3}} },

    // 1: Canis Major (おおいぬ座 — Sirius, brightest star in Earth's sky!)
    { "Canis Major", 6, {
        { 6.7525f, -16.716f, -1.46f, 0 }, // 0: Sirius (icy blue-white beacon!)
        { 6.3783f, -17.956f,  1.98f, 0 }, // 1: Mirzam
        { 7.1399f, -26.393f,  1.83f, 1 }, // 2: Wezen
        { 6.9771f, -28.972f,  1.50f, 0 }, // 3: Adhara
        { 7.4016f, -29.303f,  2.45f, 0 }, // 4: Aludra
        { 7.0626f, -15.633f,  4.11f, 0 }  // 5: Muliphein
    }, 5, {{1,0},{0,5},{0,2},{2,3},{2,4}} },

    // 2: Taurus (おうし座 — fiery Aldebaran + Hyades V + Pleiades Subaru!)
    { "Taurus", 7, {
        { 4.5987f, 16.509f, 0.85f, 3 }, // 0: Aldebaran (orange giant!)
        { 5.4382f, 28.607f, 1.65f, 0 }, // 1: Elnath (horn tip N)
        { 5.6274f, 21.143f, 3.00f, 0 }, // 2: Zeta Tau (horn tip S)
        { 4.4769f, 19.180f, 3.53f, 3 }, // 3: Ain
        { 4.3299f, 15.628f, 3.65f, 3 }, // 4: Hyadum I (V apex)
        { 4.4777f, 15.871f, 3.40f, 1 }, // 5: Theta2 Tau
        { 3.7914f, 24.105f, 2.87f, 0 }  // 6: Alcyone / Pleiades (すばる!)
    }, 6, {{1,3},{3,4},{4,5},{5,0},{0,2},{3,6}} },

    // 3: Gemini (ふたご座 — Castor & warm golden Pollux!)
    { "Gemini", 6, {
        { 7.5767f, 31.888f, 1.58f, 1 }, // 0: Castor
        { 7.7553f, 28.026f, 1.14f, 3 }, // 1: Pollux (golden orange!)
        { 6.6285f, 16.399f, 1.93f, 1 }, // 2: Alhena
        { 7.3355f, 21.982f, 3.53f, 1 }, // 3: Wasat
        { 6.3827f, 22.514f, 2.88f, 4 }, // 4: Tejat
        { 6.7322f, 25.131f, 2.98f, 2 }  // 5: Mebsuta
    }, 5, {{0,1},{0,5},{5,4},{1,3},{3,2}} },

    // 4: Auriga (ぎょしゃ座 — golden Capella pentagon!)
    { "Auriga", 5, {
        { 5.2782f, 45.998f, 0.08f, 2 }, // 0: Capella (warm gold!)
        { 5.9921f, 44.947f, 1.90f, 1 }, // 1: Menkalinan
        { 5.9953f, 37.213f, 2.62f, 1 }, // 2: Mahasim
        { 4.9499f, 33.166f, 2.69f, 3 }, // 3: Hassaleh
        { 5.4382f, 28.607f, 1.65f, 0 }  // 4: Elnath (shared horn)
    }, 5, {{0,1},{1,2},{2,4},{4,3},{3,0}} },

    // 5: Leo (しし座 — Spring Sickle "?" + Regulus & Denebola!)
    { "Leo", 7, {
        { 10.1395f, 11.967f, 1.35f, 0 }, // 0: Regulus
        { 10.3329f, 19.841f, 2.08f, 3 }, // 1: Algieba
        { 10.2782f, 23.417f, 3.44f, 1 }, // 2: Adhafera
        {  9.8794f, 26.007f, 3.88f, 3 }, // 3: Rasalas
        { 11.8177f, 14.572f, 2.14f, 1 }, // 4: Denebola
        { 11.2351f, 20.524f, 2.56f, 1 }, // 5: Zosma
        { 11.2373f, 15.430f, 3.33f, 1 }  // 6: Chertan
    }, 7, {{0,1},{1,2},{2,3},{1,5},{5,4},{4,6},{6,0}} },

    // 6: Ursa Major / Big Dipper (おおぐま座・北斗七星 — iconic ladle!)
    { "Ursa Major", 7, {
        { 11.0621f, 61.751f, 1.79f, 3 }, // 0: Dubhe
        { 11.0307f, 56.382f, 2.37f, 1 }, // 1: Merak
        { 11.8972f, 53.695f, 2.44f, 1 }, // 2: Phecda
        { 12.2570f, 57.033f, 3.31f, 1 }, // 3: Megrez
        { 12.9005f, 55.960f, 1.77f, 1 }, // 4: Alioth
        { 13.3988f, 54.925f, 2.27f, 1 }, // 5: Mizar
        { 13.7923f, 49.313f, 1.86f, 0 }  // 6: Alkaid
    }, 7, {{0,1},{1,2},{2,3},{3,0},{3,4},{4,5},{5,6}} },

    // 7: Bootes (うしかい座 — bright orange Arcturus kite!)
    { "Bootes", 6, {
        { 14.2610f, 19.182f, -0.05f, 3 }, // 0: Arcturus (brilliant orange!)
        { 14.7498f, 27.074f,  2.37f, 3 }, // 1: Izar
        { 14.5345f, 38.308f,  3.03f, 1 }, // 2: Seginus
        { 15.0323f, 40.391f,  3.50f, 2 }, // 3: Nekkar
        { 13.9114f, 18.398f,  2.68f, 2 }, // 4: Muphrid
        { 14.5309f, 30.371f,  3.58f, 3 }  // 5: Rho Boo
    }, 6, {{4,0},{0,1},{1,3},{3,2},{2,5},{5,0}} },

    // 8: Virgo (おとめ座 — icy blue-white Spica!)
    { "Virgo", 6, {
        { 13.4199f, -11.161f, 0.97f, 0 }, // 0: Spica
        { 12.6943f,  -1.449f, 2.74f, 1 }, // 1: Porrima
        { 13.0363f,  10.959f, 2.83f, 2 }, // 2: Vindemiatrix
        { 12.9267f,   3.397f, 3.38f, 4 }, // 3: Auva
        { 13.5782f,  -0.596f, 3.37f, 1 }, // 4: Heze
        { 11.8448f,   1.765f, 3.61f, 1 }  // 5: Zavijava
    }, 5, {{5,1},{1,3},{3,2},{3,4},{4,0}} },

    // 9: Scorpius (さそり座 — Summer fiery red Antares + iconic S-hook!)
    { "Scorpius", 7, {
        { 16.4901f, -26.432f, 0.96f, 4 }, // 0: Antares (fiery red heart!)
        { 16.0906f, -19.805f, 2.62f, 0 }, // 1: Acrab
        { 16.0056f, -22.622f, 2.32f, 0 }, // 2: Dschubba
        { 16.8364f, -34.293f, 2.29f, 3 }, // 3: Wei (Epsilon Sco)
        { 17.6220f, -42.998f, 1.87f, 1 }, // 4: Sargas
        { 17.5601f, -37.104f, 1.63f, 0 }, // 5: Shaula (stinger!)
        { 17.5127f, -37.296f, 2.69f, 0 }  // 6: Lesath
    }, 6, {{1,2},{2,0},{0,3},{3,4},{4,5},{5,6}} },

    // 10: Cygnus + Summer Triangle (はくちょう座・こと座ベガ・わし座アルタイル!)
    { "Cygnus & Summer Triangle", 7, {
        { 20.6905f, 45.280f, 1.25f, 1 }, // 0: Deneb
        { 20.3705f, 40.257f, 2.20f, 2 }, // 1: Sadr (cross center)
        { 20.7702f, 33.970f, 2.46f, 3 }, // 2: Gienah
        { 19.7496f, 45.131f, 2.87f, 0 }, // 3: Fawaris
        { 19.5120f, 27.960f, 3.08f, 2 }, // 4: Albireo
        { 18.6156f, 38.784f, 0.03f, 0 }, // 5: Vega (Lyra!)
        { 19.8464f,  8.868f, 0.76f, 1 }  // 6: Altair (Aquila!)
    }, 5, {{0,1},{1,4},{3,1},{1,2},{5,0}} },

    // 11: Pegasus (ペガスス座・秋の四辺形 — Great Square of Autumn!)
    { "Pegasus", 6, {
        { 23.0793f, 15.205f, 2.49f, 0 }, // 0: Markab
        { 23.0629f, 28.083f, 2.42f, 4 }, // 1: Scheat (warm red!)
        {  0.2206f, 15.184f, 2.83f, 0 }, // 2: Algenib
        {  0.1398f, 29.091f, 2.06f, 0 }, // 3: Alpheratz
        { 21.7364f,  9.875f, 2.39f, 3 }, // 4: Enif
        { 22.6912f, 10.831f, 3.40f, 0 }  // 5: Homam
    }, 6, {{0,1},{1,3},{3,2},{2,0},{0,5},{5,4}} },

    // 12: Cassiopeia (カシオペヤ座 — classic W / M!)
    { "Cassiopeia", 5, {
        { 0.1529f, 59.150f, 2.27f, 1 }, // 0: Caph
        { 0.6751f, 56.537f, 2.23f, 3 }, // 1: Schedar
        { 0.9451f, 60.717f, 2.47f, 0 }, // 2: Gamma Cas
        { 1.4303f, 60.235f, 2.68f, 1 }, // 3: Ruchbah
        { 1.9066f, 63.670f, 3.38f, 0 }  // 4: Segin
    }, 4, {{0,1},{1,2},{2,3},{3,4}} },

    // 13: Crux / Southern Cross (みなみじゅうじ座 — Southern Hemisphere jewel!)
    { "Crux", 4, {
        { 12.4433f, -63.099f, 0.77f, 0 }, // 0: Acrux
        { 12.7953f, -59.689f, 1.25f, 0 }, // 1: Mimosa
        { 12.5194f, -57.113f, 1.63f, 4 }, // 2: Gacrux (warm red!)
        { 12.2524f, -58.749f, 2.80f, 0 }  // 3: Imai
    }, 2, {{0,2},{1,3}} }
};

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
    precomputeTree(W * 0.90f, H * 0.56f, 2.08f * S);

    stars.clear();
    stars.reserve(165);
    // Authentic O/B/A/F/G/K/M spectral star colors (Blue-white Sirius/Rigel, Crisp White, Gold Capella, Amber, Ruby Betelgeuse!)
    static const uint8_t STAR_PAL[5][3] = {
        { 176, 212, 255 }, // 0: Blue-white O/B giant (Rigel, Spica, Sirius)
        { 246, 250, 255 }, // 1: Crisp white A/F star (Vega, Altair, Deneb)
        { 255, 236, 182 }, // 2: Warm yellow-gold F/G star (Capella, Procyon)
        { 255, 198, 134 }, // 3: Amber-orange K star (Arcturus, Aldebaran)
        { 255, 146, 104 }  // 4: Red-orange M supergiant (Betelgeuse, Antares)
    };
    for (int i = 0; i < 165; ++i) {
        float mr = frand();
        uint8_t magC = (mr < 0.075f) ? 2 : ((mr < 0.28f) ? 1 : 0);
        float cr = frand();
        int cIdx = (cr < 0.24f) ? 0 : ((cr < 0.56f) ? 1 : ((cr < 0.80f) ? 2 : ((cr < 0.92f) ? 3 : 4)));
        StarEnt s;
        s.ix = frand(0, (float)W);
        s.iy = frand(4.0f * S, H * 0.72f);
        s.magClass = magC;
        s.isBright = (magC >= 2);
        s.r8 = STAR_PAL[cIdx][0];
        s.g8 = STAR_PAL[cIdx][1];
        s.b8 = STAR_PAL[cIdx][2];
        s.color = rgb565(s.r8, s.g8, s.b8);
        if (magC == 2) {
            s.sz = frand(1.85f, 2.55f) * fmaxf(0.68f, S);
            s.baseA = frand(0.88f, 1.00f);
            s.sp = frand(0.65f, 1.35f);
        } else if (magC == 1) {
            s.sz = frand(1.15f, 1.65f) * fmaxf(0.68f, S);
            s.baseA = frand(0.58f, 0.84f);
            s.sp = frand(0.85f, 1.85f);
        } else {
            s.sz = frand(0.62f, 1.08f) * fmaxf(0.65f, S);
            s.baseA = frand(0.24f, 0.56f);
            s.sp = frand(0.55f, 1.65f);
        }
        s.tm = frand(0, 6.283185f);
        stars.push_back(s);
    }

    moonRadius = 36.0f * S;
    // High-accuracy real-world lunar phase ephemeris (Jean Meeus Ch. 47) from live UTC epoch
    lastMoonEpoch = 0;
    loggedMoonPhase = false;
    time_t nowEp = time(nullptr);
    if (nowEp > 1700000000L) {
        moonPhase = computeRealMoonPhase(nowEp);
    } else {
        moonPhase = 0.25f;
    }

    house.x = W * 0.72f;
    house.y = H * 0.675f;
    house.scale = 1.65f * S;
    house.doorOpen = 0.0f;
    house.bedTime = frand(21.0f, 24.0f);
    house.wakeTime = frand(4.0f, 6.0f);
    house.residents.clear();
    // Initialize natural starting rooms for the 3-person family (Dad=1F R, Mom=1F L, Child=1F L)
    house.indoor[STYLE_DAD]   = { 2, 0.54f, 0.0f, 0.0f, -1.0f, false };
    house.indoor[STYLE_MOM]   = { 1, 0.36f, 0.0f, 0.0f,  1.0f, false };
    house.indoor[STYLE_CHILD] = { 1, 0.70f, 0.0f, 0.0f, -1.0f, false };
    resetSnowZones(0.0f);

    // Initialize 3 natural lawn puddles seated cleanly on the flat foreground meadow (clear of wide left river!)
    puddles[0] = { W * 0.45f, H * 0.785f, 30.0f * S, 6.0f * S, 0.0f, 0.0f };
    puddles[1] = { W * 0.56f, H * 0.822f, 21.0f * S, 4.4f * S, 0.0f, 2.1f };
    puddles[2] = { W * 0.65f, H * 0.795f, 19.0f * S, 4.0f * S, 0.0f, 4.2f };
    puddleLevel = 0.0f;
    initCountrysideLife();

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
    // Single majestic snow-capped mountain (removed the smaller left mountain for a grander horizon!)
    sampleBezierCurve(W * 0.06f, H * 0.6f, W * 0.26f, H * 0.23f, W * 0.46f, H * 0.23f, W * 0.66f, H * 0.6f, mtn1Y, (int)(H * 0.6f) + 1);
    for (int i = 0; i < W; ++i) mtn2Y[i] = H + 10;

    int mtnBaseY = (int)(H * 0.6f);
    int m1x0 = (int)(W * 0.06f), m1x1 = (int)(W * 0.66f);
    float m1PeakX = W * 0.36f;

    // Natural organic alpine snowdrifts & subtle gully/ridge shading (ZERO unnatural half-split down the peak!)
    // Layers:
    //  0: back hill
    //  1: mtn1 sunlit rock, 2: mtn1 soft-shaded rock rib, 3: mtn1 feathered frost-rock blend,
    //  4: mtn1 bright alpine snow, 5: mtn1 soft gully/contour snow shade
    //  11: front hill
    static float ridgeNoise1[SCREEN_W];
    static float gullyWave1[SCREEN_W];
    static int16_t snow1Line[SCREEN_W];
    for (int x = 0; x < W; ++x) {
        float fx = (float)x / S;
        // Multi-octave organic alpine snow fingers reaching naturally down gullies across the whole face!
        float n1 = sinf(fx * 0.022f + 0.5f) * 15.0f + sinf(fx * 0.058f + 1.8f) * 9.5f
                 + cosf(fx * 0.128f + 0.4f) * 5.0f + sinf(fx * 0.24f) * 2.5f;
        ridgeNoise1[x] = n1;
        gullyWave1[x] = sinf(fx * 0.042f + 0.9f) + 0.55f * cosf(fx * 0.095f + 2.3f);
        float dx1 = ((float)x - m1PeakX) / fmaxf(1.0f, (float)(m1x1 - m1x0));
        snow1Line[x] = (int16_t)(H * 0.468f + (n1 + dx1 * 10.0f) * S);
    }

    firstTerrainY = H;
    firstFullTerrainY = H;
    static uint8_t rowLayer[SCREEN_W];

    for (int y = 0; y < H; ++y) {
        terrainSpans[y].clear();
        bool anyTerrain = false;
        bool allTerrain = true;
        float fy = (float)y / S;
        for (int x = 0; x < W; ++x) {
            uint8_t layer = 255;
            if (y >= hillFrontY[x]) {
                layer = 11;
            } else if (y <= mtnBaseY && x >= m1x0 && x <= m1x1 && y >= mtn1Y[x]) {
                float slopeH = (float)(y - mtn1Y[x]) / fmaxf(1.0f, (float)(mtnBaseY - mtn1Y[x]));
                float relief = gullyWave1[x] + 0.45f * cosf(fy * 0.08f + (float)x * 0.015f);
                float shadeScore = relief * 0.55f + (((float)x - m1PeakX) / fmaxf(1.0f, (float)(m1x1 - m1x0))) * 0.85f;
                bool shaded = (shadeScore > 0.38f);
                int sLine = snow1Line[x] + (int)(cosf(fy * 0.12f + (float)x * 0.035f) * 4.0f * S);
                if (y < sLine - (int)(5.0f * S)) {
                    layer = (shaded && slopeH > 0.18f) ? 5 : 4;
                } else if (y < sLine + (int)(14.0f * S)) {
                    layer = 3; // soft feathered frost-snow transition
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

    // Trunk & subtle fork branches (record EXACT drawn trunk bottom & width so shadow welds 100% pixel-exact!)
    int trX0 = (int)(x - 4.2f * scale);
    int trY0 = (int)(y - 6 * scale);
    int trW  = (int)(8.4f * scale);
    int trH  = (int)(26 * scale);
    markRect(trX0, trY0, trW, trH, 1);
    treeTrunkX     = (float)trX0 + (float)trW * 0.5f;
    treeTrunkHalfW = (float)trW * 0.5f;
    treeTrunkBotY  = (float)(trY0 + trH - 1);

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

    // Encode (mask, snowMask, boughIdx) into compact zero-overdraw TreeSpan runs!
    // boughIdx: 0=crown(top), 1=left bough, 2=right bough, 3=lower bough (for real per-bough snow weight & gravity rebound!)
    for (int yy = 0; yy < bh; ++yy) {
        int absY = yMin + yy;
        int xx = 0;
        while (xx < bw) {
            uint8_t v = mask[yy * bw + xx];
            uint8_t sv = snowMask[yy * bw + xx];
            if (v == 0) { ++xx; continue; }
            auto calcBough = [&](int ax) -> uint8_t {
                if (v == 1) return 0;
                if (absY < (int)(y - 31.0f * scale)) return 0; // crown
                if (absY > (int)(y - 17.0f * scale)) return 3; // lower boughs
                return (ax < (int)x) ? 1 : 2;                  // left vs right upper bough
            };
            uint8_t bIdx = calcBough(xMin + xx);
            int sx0 = xx;
            while (xx < bw && mask[yy * bw + xx] == v && snowMask[yy * bw + xx] == sv && calcBough(xMin + xx) == bIdx) ++xx;
            treeSpans.push_back({
                (int16_t)absY,
                (int16_t)(xMin + sx0),
                (int16_t)(xMin + xx - 1),
                v == 1,
                (uint8_t)(v >= 2 ? v - 2 : 0),
                (uint8_t)(v == 1 ? 0 : sv),
                bIdx
            });
        }
    }
}

void NatureScene::resetSnowZones(float baseLoad) {
    // 4 tree boughs + 2 second-story roof slopes with realistic individual snow capacities
    static const float CAPS[6]  = { 0.88f, 0.84f, 0.94f, 0.90f, 0.92f, 0.96f };
    static const float OFFX[6]  = {   0.0f, -24.0f,  20.0f, -14.0f, -30.0f,  30.0f };
    static const float OFFY[6]  = { -38.0f, -24.0f, -24.0f, -14.0f, -92.0f, -92.0f };
    float clamped = constrain(baseLoad, 0.0f, 0.62f); // Start safely below critical gravity overload!
    for (int i = 0; i < 6; ++i) {
        snowZones[i].load     = clamped * (0.85f + 0.05f * (float)(i % 3));
        snowZones[i].capacity = CAPS[i];
        snowZones[i].sag      = 0.0f;
        snowZones[i].sagVel   = 0.0f;
        snowZones[i].offX     = OFFX[i];
        snowZones[i].offY     = OFFY[i];
        snowZones[i].isRoof   = (i >= 4);
    }
}

void NatureScene::setObserverLocation(float lat, float lon, float tzOffsetHours) {
    if (fabsf(lat - obsLat) > 0.01f || fabsf(lon - obsLon) > 0.01f || fabsf(tzOffsetHours - obsTzOffset) > 0.05f) {
        obsLat = constrain(lat, -66.0f, 66.0f);
        obsLon = constrain(lon, -180.0f, 180.0f);
        obsTzOffset = constrain(tzOffsetHours, -12.0f, 14.0f);
        lastSolarDayKey = -1; // Force immediate recalculation for new coordinates/timezone!
        refreshDailySolarTimes();
    }
}

void NatureScene::setRealSolarTimes(float sunriseH, float sunsetH, int month1Based, int dayOfMonth) {
    if (sunriseH >= 2.5f && sunriseH <= 10.5f && sunsetH >= 13.5f && sunsetH <= 22.5f && sunsetH > sunriseH + 2.0f) {
        hasApiSolar = true;
        apiSunriseHour = sunriseH;
        apiSunsetHour = sunsetH;
        apiSolarDayKey = month1Based * 100 + dayOfMonth;
        if (apiSolarDayKey == curMonth * 100 + curDay) {
            sunriseHour = sunriseH;
            sunsetHour = sunsetH;
            lastSolarDayKey = curYear * 10000 + apiSolarDayKey;
        }
    }
}

void NatureScene::computeRealSolarTimes(int year, int month1Based, int dayOfMonth,
                                        float latDeg, float lonDeg, float tzOffsetHours,
                                        float& outSunriseH, float& outSunsetH) {
    // High-accuracy NOAA / Jean Meeus solar ephemeris (~±1 min accuracy worldwide, every day of the year!)
    int y = (year >= 2000 && year <= 2100) ? year : 2026;
    int m = constrain(month1Based, 1, 12);
    int d = constrain(dayOfMonth, 1, 31);
    bool leap = ((y % 4 == 0) && (y % 100 != 0)) || (y % 400 == 0);
    static const int MDAYS[12] = { 0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334 };
    int doy = MDAYS[m - 1] + d + ((leap && m > 2) ? 1 : 0);
    double daysInYear = leap ? 366.0 : 365.0;
    const double TWO_PI_D = 6.28318530717958647692;
    const double DEG2RAD  = 0.01745329251994329577;
    const double RAD2DEG  = 57.2957795130823208768;

    double gamma = (TWO_PI_D / daysInYear) * ((double)doy - 1.0);
    // Equation of Time (minutes) & Solar Declination (radians)
    double eqtime = 229.18 * (0.000075
                    + 0.001868 * cos(gamma) - 0.032077 * sin(gamma)
                    - 0.014615 * cos(2.0 * gamma) - 0.040849 * sin(2.0 * gamma));
    double decl = 0.006918
                  - 0.399912 * cos(gamma) + 0.070257 * sin(gamma)
                  - 0.006758 * cos(2.0 * gamma) + 0.000907 * sin(2.0 * gamma)
                  - 0.002697 * cos(3.0 * gamma) + 0.001480 * sin(3.0 * gamma);

    // Official Sunrise/Sunset zenith = 90.833 deg (includes solar disc radius + atmospheric refraction!)
    double latRad = (double)constrain(latDeg, -66.0f, 66.0f) * DEG2RAD;
    double cosHA = (cos(90.833 * DEG2RAD) / (cos(latRad) * cos(decl))) - tan(latRad) * tan(decl);
    if (cosHA > 0.996) cosHA = 0.996;
    if (cosHA < -0.996) cosHA = -0.996;
    double haDeg = acos(cosHA) * RAD2DEG;

    double noonMinLocal = 720.0 - 4.0 * (double)lonDeg - eqtime + (double)tzOffsetHours * 60.0;
    double riseH = (noonMinLocal - 4.0 * haDeg) / 60.0;
    double setH  = (noonMinLocal + 4.0 * haDeg) / 60.0;

    // Wrap cleanly into [0, 24) and clamp to physically valid bounds
    while (riseH < 0.0) riseH += 24.0;
    while (riseH >= 24.0) riseH -= 24.0;
    while (setH < 0.0) setH += 24.0;
    while (setH >= 24.0) setH -= 24.0;
    outSunriseH = constrain((float)riseH, 3.0f, 9.5f);
    outSunsetH  = constrain((float)setH, 14.0f, 22.0f);
    if (outSunsetH < outSunriseH + 3.0f) {
        outSunriseH = 6.0f;
        outSunsetH = 18.0f;
    }
}

void NatureScene::refreshDailySolarTimes() {
    int mdKey = curMonth * 100 + curDay;
    int fullKey = curYear * 10000 + mdKey;
    if (fullKey == lastSolarDayKey) return;
    lastSolarDayKey = fullKey;

    if (hasApiSolar && apiSolarDayKey == mdKey) {
        sunriseHour = apiSunriseHour;
        sunsetHour = apiSunsetHour;
    } else {
        computeRealSolarTimes(curYear, curMonth, curDay, obsLat, obsLon, obsTzOffset, sunriseHour, sunsetHour);
    }

    int srh = (int)sunriseHour;
    int srm = (int)roundf((sunriseHour - srh) * 60.0f);
    if (srm >= 60) { srh++; srm -= 60; }
    int ssh = (int)sunsetHour;
    int ssm = (int)roundf((sunsetHour - ssh) * 60.0f);
    if (ssm >= 60) { ssh++; ssm -= 60; }
    Serial.printf("[Solar] Daily Ephemeris %04d-%02d-%02d (lat=%.2f lon=%.2f tz=%+.1f): Sunrise=%02d:%02d Sunset=%02d:%02d\n",
                  curYear, curMonth, curDay, obsLat, obsLon, obsTzOffset, srh, srm, ssh, ssm);
}

float NatureScene::mapRealHourToSolarSkyHour(float hF) const {
    float sr = constrain(sunriseHour, 3.0f, 9.5f);
    float ss = constrain(sunsetHour, 14.0f, 22.0f);
    float h = fmodf(hF, 24.0f);
    if (h < 0.0f) h += 24.0f;

    // 1. Daytime [sunrise .. sunset] -> maps smoothly across canonical Sunrise (6.05) .. Noon (11.95) .. Crimson Sunset (17.85)!
    if (h >= sr && h <= ss) {
        float frac = (h - sr) / fmaxf(2.0f, ss - sr);
        return 6.05f + frac * (17.85f - 6.05f);
    }
    // 2. Post-sunset twilight & evening nightfall (real 1:1 twilight duration after actual sunset!)
    if (h > ss) {
        float dtAfter = h - ss;
        if (dtAfter <= 2.15f) {
            return 17.85f + dtAfter; // 17.85 Sunset -> 18.45 Magic Hour -> 19.10 Blue Hour -> 20.00 Nightfall
        }
        float nightRem = fmaxf(0.5f, 24.0f - (ss + 2.15f));
        float u = constrain((dtAfter - 2.15f) / nightRem, 0.0f, 1.0f);
        return 20.00f + u * 4.00f;
    }
    // 3. Pre-sunrise midnight & dawn (real 1:1 dawn duration leading right into actual sunrise!)
    float dtBefore = sr - h;
    if (dtBefore <= 2.30f) {
        return 6.05f - dtBefore; // 3.75 Pre-dawn -> 4.65 Astro Dawn -> 5.35 Rose-Gold Dawn -> 6.05 Sunrise
    }
    float preSpan = fmaxf(0.5f, sr - 2.30f);
    float u = constrain(h / preSpan, 0.0f, 1.0f);
    return u * 3.75f;
}

double NatureScene::computeLocalSiderealDeg(float hF) const {
    // Exact Local Sidereal Time (Jean Meeus, Astronomical Algorithms Ch. 7 & Ch. 12)
    // Shifts ~0.9856 deg (~4 min) westward every day & rotates smoothly 360.9856 deg per 24h!
    int y = (curYear >= 2000 && curYear <= 2100) ? curYear : 2026;
    int m = constrain(curMonth, 1, 12);
    int d = constrain(curDay, 1, 31);
    if (m <= 2) { y -= 1; m += 12; }
    int A = y / 100;
    int B = 2 - A + (A / 4);
    double jd0 = floor(365.25 * (double)(y + 4716)) + floor(30.6001 * (double)(m + 1)) + (double)d + (double)B - 1524.5;
    double utcH = (double)hF - (double)obsTzOffset;
    double jd = jd0 + utcH / 24.0;
    double D = jd - 2451545.0;
    double gmst = fmod(280.46061837 + 360.98564736629 * D, 360.0);
    if (gmst < 0.0) gmst += 360.0;
    double lst = fmod(gmst + (double)obsLon, 360.0);
    if (lst < 0.0) lst += 360.0;
    return lst;
}

bool NatureScene::projectStarToSky(float raHours, float decDeg, double lstDeg,
                                   float& outX, float& outY, float& outAltDeg, float& outExtinction) const {
    const double DEG2RAD = 0.01745329251994329577;
    const double RAD2DEG = 57.2957795130823208768;
    double latRad = (double)constrain(obsLat, -66.0f, 66.0f) * DEG2RAD;
    double decRad = (double)decDeg * DEG2RAD;
    double haRad  = (lstDeg - (double)raHours * 15.0) * DEG2RAD;

    double sinLat = sin(latRad), cosLat = cos(latRad);
    double sinDec = sin(decRad), cosDec = cos(decRad);
    double sinAlt = sinLat * sinDec + cosLat * cosDec * cos(haRad);
    if (sinAlt > 1.0) sinAlt = 1.0;
    if (sinAlt < -1.0) sinAlt = -1.0;
    double altRad = asin(sinAlt);
    float altDeg = (float)(altRad * RAD2DEG);
    outAltDeg = altDeg;
    if (altDeg <= 2.0f) return false;

    double cosAlt = cos(altRad);
    if (cosAlt < 1e-5) cosAlt = 1e-5;
    double sinAz = -cosDec * sin(haRad) / cosAlt;
    double cosAz = (sinDec - sinLat * sinAlt) / fmax(1e-5, cosLat * cosAlt);
    double azDeg = atan2(sinAz, cosAz) * RAD2DEG;
    if (azDeg < 0.0) azDeg += 360.0;

    // Panoramic landscape sky projection matching our Sun/Moon Left=East -> Center=Meridian -> Right=West arc!
    double dAz = 0.0;
    if (!isSouthernHem) {
        // Northern Hemisphere: facing South (az=180 at center, East=90 on left, West=270 on right!)
        dAz = azDeg - 180.0;
    } else {
        // Southern Hemisphere: facing North (az=0 at center, East=90 on left, West=270 on right!)
        dAz = -azDeg;
    }
    while (dAz >  180.0) dAz -= 360.0;
    while (dAz < -180.0) dAz += 360.0;

    // Smoothly widen azimuthal span near zenith so high-overhead constellations (Auriga/Cassiopeia/Big Dipper) stay distortion-free!
    float highFrac = constrain((altDeg - 42.0f) / 48.0f, 0.0f, 1.0f);
    float halfFov = 112.0f + highFrac * 62.0f;
    if (fabs(dAz) > (double)(halfFov + 10.0f)) return false;

    outX = (float)W * (0.50f + ((float)dAz / halfFov) * 0.50f);
    outY = (float)H * (0.63f - (altDeg / 90.0f) * 0.57f);
    if (outX < -16.0f || outX > (float)W + 16.0f || outY < 4.0f || outY > (float)H * 0.66f) return false;

    // Realistic atmospheric extinction near the misty horizon + crisp clarity high in the sky!
    float horizFade = constrain((altDeg - 2.0f) / 14.0f, 0.0f, 1.0f);
    float edgeFade  = constrain((halfFov + 8.0f - (float)fabs(dAz)) / 18.0f, 0.0f, 1.0f);
    outExtinction = horizFade * edgeFade;
    return outExtinction > 0.02f;
}

void NatureScene::getCelestialPosition(float hF, float rRatio, float timeOffset, float& ox, float& oy, bool& vis) const {
    float h = fmodf(hF, 24.0f);
    if (h < 0.0f) h += 24.0f;
    float sr = constrain(sunriseHour, 3.0f, 9.5f);
    float ss = constrain(sunsetHour, 14.0f, 22.0f);
    float frac = -1.0f;

    if (fabsf(timeOffset) < 0.01f) {
        // Sun: rises at exact real-world Sunrise, reaches zenith at real Solar Noon, sets at exact real-world Sunset!
        if (h < sr || h > ss) {
            ox = -100.0f; oy = H + 200.0f; vis = false;
            return;
        }
        frac = (h - sr) / fmaxf(2.0f, ss - sr);
    } else {
        // Moon: arcs cleanly across the real night span from Sunset -> Midnight -> next Sunrise!
        if (h >= sr && h < ss) {
            ox = -100.0f; oy = H + 200.0f; vis = false;
            return;
        }
        float nightLen = fmaxf(2.0f, 24.0f - (ss - sr));
        float sinceSet = (h >= ss) ? (h - ss) : (h + 24.0f - ss);
        frac = constrain(sinceSet / nightLen, 0.0f, 1.0f);
    }

    float a = 3.14159265f * (1.0f - frac);
    // Widescreen-aware elliptical sky arc so Sun/Moon traverse the full landscape from far-left sunrise to far-right sunset (past the right-side tree!)
    float Rx = (float)W * (rRatio * 0.695f);
    float Ry = (float)min(W, H) * rRatio;
    ox = W * 0.5f + Rx * cosf(a);
    oy = H * 0.8f - Ry * sinf(a);
    vis = true;
}

// Realistic 4-Band Atmospheric Scattering Sky (Zenith -> Upper -> Mid Twilight Band -> Horizon Glow!)
// Captures authentic Sunrise, Noon, Golden Hour, Crimson Sunset (夕焼け), Magic Hour (黄昏), Blue Hour & Deep Night!
void NatureScene::updateSkyLut(float hF) {
    hF = mapRealHourToSolarSkyHour(hF);
    struct SkyBand { float h; uint8_t c[4][3]; }; // [0]=zenith(0%), [1]=upper(34%), [2]=mid(68%), [3]=horizon(100%)
    static const SkyBand KF[] = {
        {  0.00f, {{  8, 15, 28}, { 12, 22, 42}, { 18, 34, 60}, { 28, 48, 76}} }, // Midnight deep indigo
        {  3.75f, {{ 10, 18, 34}, { 15, 26, 48}, { 22, 38, 66}, { 34, 54, 82}} }, // Pre-dawn quiet night
        {  4.65f, {{ 18, 28, 56}, { 34, 42, 82}, { 72, 58, 96}, {122, 84,108}} }, // Astronomical dawn (indigo->rose)
        {  5.35f, {{ 32, 50, 98}, { 88, 76,128}, {204,116,126}, {252,174,118}} }, // Early rose-gold dawn
        {  6.05f, {{ 56,112,188}, {132,148,204}, {246,162,126}, {255,214,136}} }, // Sunrise peach & gold
        {  6.90f, {{ 58,144,224}, { 98,178,240}, {154,212,248}, {214,236,248}} }, // Crisp early morning
        {  9.00f, {{ 46,136,232}, { 74,168,244}, {118,204,252}, {178,228,254}} }, // Bright clear morning
        { 12.20f, {{ 38,124,228}, { 64,162,246}, {112,202,254}, {172,226,254}} }, // High noon azure
        { 15.20f, {{ 52,134,224}, { 88,166,236}, {146,198,240}, {210,224,230}} }, // Afternoon softening
        { 16.40f, {{ 54,112,196}, {114,138,194}, {214,166,122}, {254,212,126}} }, // Golden hour warmth
        { 17.25f, {{ 42, 66,132}, {116, 78,136}, {232,108, 92}, {255,176, 86}} }, // Deepening sunset (夕焼け)
        { 17.85f, {{ 28, 42, 96}, { 94, 56,114}, {212, 84, 96}, {254,142, 82}} }, // Crimson sunset climax!
        { 18.45f, {{ 18, 28, 68}, { 56, 42, 92}, {136, 72,110}, {214,112, 98}} }, // Magic hour / Belt of Venus (黄昏)
        { 19.10f, {{ 14, 22, 48}, { 28, 36, 72}, { 58, 56, 94}, { 96, 76,104}} }, // Blue hour dusk (夕暮れ)
        { 20.00f, {{ 10, 18, 34}, { 16, 28, 50}, { 26, 42, 68}, { 38, 58, 86}} }, // Evening nightfall
        { 24.00f, {{  8, 15, 28}, { 12, 22, 42}, { 18, 34, 60}, { 28, 48, 76}} }  // Midnight wrap
    };
    const int N = sizeof(KF) / sizeof(KF[0]);
    const SkyBand* k1 = &KF[0];
    const SkyBand* k2 = &KF[N - 1];
    for (int i = 0; i < N - 1; ++i) {
        if (hF >= KF[i].h && hF < KF[i + 1].h) {
            k1 = &KF[i];
            k2 = &KF[i + 1];
            break;
        }
    }
    float t = (k2->h > k1->h) ? (hF - k1->h) / (k2->h - k1->h) : 0.0f;
    // Smooth cosine easing between twilight keyframes so transitions feel seamless & silky!
    t = t * t * (3.0f - 2.0f * t);

    float band[4][3];
    for (int b = 0; b < 4; ++b) {
        for (int ch = 0; ch < 3; ++ch) {
            band[b][ch] = k1->c[b][ch] + (k2->c[b][ch] - k1->c[b][ch]) * t;
        }
    }

    // Subtle seasonal air tint
    if (activeSeason == SEASON_AUTUMN && nightBlend < 0.7f) {
        float w = (1.0f - nightBlend) * 0.14f;
        band[2][0] += (242.0f - band[2][0]) * w; band[2][1] += (196.0f - band[2][1]) * w; band[2][2] += (158.0f - band[2][2]) * w;
        band[3][0] += (248.0f - band[3][0]) * w; band[3][1] += (204.0f - band[3][1]) * w; band[3][2] += (162.0f - band[3][2]) * w;
    } else if (activeSeason == SEASON_WINTER && nightBlend < 0.7f) {
        float w = (1.0f - nightBlend) * 0.14f;
        for (int b = 0; b < 4; ++b) {
            band[b][0] += (174.0f - band[b][0]) * w;
            band[b][1] += (204.0f - band[b][1]) * w;
            band[b][2] += (234.0f - band[b][2]) * w;
        }
    }

    // Apply atmospheric weather overlays consistently across all 4 altitude bands!
    auto blendAllBands = [&](float topR, float topG, float topB, float botR, float botG, float botB, float amt) {
        if (amt <= 0.001f) return;
        static const float POS[4] = { 0.0f, 0.34f, 0.68f, 1.0f };
        for (int b = 0; b < 4; ++b) {
            float p = POS[b];
            float tr = topR + (botR - topR) * p;
            float tg = topG + (botG - topG) * p;
            float tb = topB + (botB - topB) * p;
            band[b][0] += (tr - band[b][0]) * amt;
            band[b][1] += (tg - band[b][1]) * amt;
            band[b][2] += (tb - band[b][2]) * amt;
        }
    };

    float dayF = 1.0f - nightBlend * 0.76f;
    // Partly Cloudy (薄曇): luminous bright milky-white thin overcast veil (NO vivid blue sky!) vs heavier Cloudy!
    bool isThinOvercast = (weather == WEATHER_PARTLY_CLOUDY);
    float clTopR = (isThinOvercast ? 154.0f : 114.0f) * dayF;
    float clTopG = (isThinOvercast ? 162.0f : 122.0f) * dayF;
    float clTopB = (isThinOvercast ? 172.0f : 134.0f) * (1.0f - nightBlend * 0.72f);
    float clBotR = (isThinOvercast ? 200.0f : 162.0f) * dayF;
    float clBotG = (isThinOvercast ? 206.0f : 168.0f) * dayF;
    float clBotB = (isThinOvercast ? 214.0f : 178.0f) * (1.0f - nightBlend * 0.70f);
    blendAllBands(clTopR, clTopG, clTopB, clBotR, clBotG, clBotB, cloudyBlend);
    blendAllBands(134.0f * dayF, 144.0f * dayF, 158.0f * (1.0f - nightBlend * 0.70f),
                  186.0f * dayF, 194.0f * dayF, 204.0f * (1.0f - nightBlend * 0.68f), snowSkyBlend);
    blendAllBands(155.0f * (1.0f - nightBlend * 0.65f), 166.0f * (1.0f - nightBlend * 0.65f), 175.0f * (1.0f - nightBlend * 0.62f),
                  212.0f * (1.0f - nightBlend * 0.62f), 220.0f * (1.0f - nightBlend * 0.62f), 226.0f * (1.0f - nightBlend * 0.60f), fogBlend);
    blendAllBands( 64.0f * (1.0f - nightBlend * 0.65f),  74.0f * (1.0f - nightBlend * 0.65f),  88.0f * (1.0f - nightBlend * 0.60f),
                  112.0f * (1.0f - nightBlend * 0.65f), 122.0f * (1.0f - nightBlend * 0.65f), 136.0f * (1.0f - nightBlend * 0.60f), rainSkyBlend);
    blendAllBands( 18.0f,  24.0f,  36.0f,  44.0f,  56.0f,  74.0f, stormSkyBlend);

    // Dramatic Total Solar Eclipse 360-degree twilight sky darkening (deep indigo zenith + amber-violet horizon ring!)
    if (eclipse.active && !eclipse.isLunar) {
        float dTot = fabsf(eclipse.progress - 0.50f);
        float totAmt = constrain(1.0f - dTot / 0.19f, 0.0f, 1.0f);
        totAmt = totAmt * totAmt * (3.0f - 2.0f * totAmt);
        if (totAmt > 0.01f) {
            static const float EC[4][3] = {
                { 10, 16, 40 }, { 18, 26, 58 }, { 48, 42, 74 }, { 118, 82, 72 }
            };
            for (int b = 0; b < 4; ++b) {
                band[b][0] += (EC[b][0] - band[b][0]) * totAmt * 0.90f;
                band[b][1] += (EC[b][1] - band[b][1]) * totAmt * 0.90f;
                band[b][2] += (EC[b][2] - band[b][2]) * totAmt * 0.90f;
            }
        }
    }

    // Bake overcast / rain-cloud canopy darkening DIRECTLY into skyLut[y] (ZERO extra PSRAM overdraw!)
    float cover = fmaxf(cloudyBlend, fmaxf(rainSkyBlend, fmaxf(snowSkyBlend, stormSkyBlend)));
    float canopyAmt = constrain((cover - 0.35f) / 0.55f, 0.0f, 1.0f);
    bool darkCanopy = (rainSkyBlend > 0.30f || stormSkyBlend > 0.30f);
    float cTopR, cTopG, cTopB, cBotR, cBotG, cBotB;
    if (stormSkyBlend > 0.45f) {
        cTopR = 56.0f + (16.0f - 56.0f) * nightBlend; cTopG = 64.0f + (20.0f - 64.0f) * nightBlend; cTopB = 78.0f + (30.0f - 78.0f) * nightBlend;
        cBotR = 82.0f + (26.0f - 82.0f) * nightBlend; cBotG = 92.0f + (32.0f - 92.0f) * nightBlend; cBotB = 108.0f + (46.0f - 108.0f) * nightBlend;
    } else if (darkCanopy) {
        cTopR = 92.0f + (26.0f - 92.0f) * nightBlend; cTopG = 102.0f + (32.0f - 102.0f) * nightBlend; cTopB = 116.0f + (44.0f - 116.0f) * nightBlend;
        cBotR = 128.0f + (38.0f - 128.0f) * nightBlend; cBotG = 138.0f + (46.0f - 138.0f) * nightBlend; cBotB = 152.0f + (62.0f - 152.0f) * nightBlend;
    } else {
        cTopR = 164.0f + (42.0f - 164.0f) * nightBlend; cTopG = 174.0f + (50.0f - 174.0f) * nightBlend; cTopB = 188.0f + (66.0f - 188.0f) * nightBlend;
        cBotR = 202.0f + (56.0f - 202.0f) * nightBlend; cBotG = 210.0f + (66.0f - 210.0f) * nightBlend; cBotB = 222.0f + (84.0f - 222.0f) * nightBlend;
    }
    int canopyMaxY = (int)(H * (0.24f + 0.08f * canopyAmt));

    // Horizon sits naturally at H * 0.64 (where mountains meet sky), so map 4 bands smoothly across 0..H*0.68!
    float horizonY = (float)H * 0.68f;
    for (int y = 0; y < H; ++y) {
        float u = constrain((float)y / horizonY, 0.0f, 1.0f);
        float r, g, b;
        if (u < 0.34f) {
            float f = u / 0.34f;
            r = band[0][0] + (band[1][0] - band[0][0]) * f;
            g = band[0][1] + (band[1][1] - band[0][1]) * f;
            b = band[0][2] + (band[1][2] - band[0][2]) * f;
        } else if (u < 0.68f) {
            float f = (u - 0.34f) / 0.34f;
            r = band[1][0] + (band[2][0] - band[1][0]) * f;
            g = band[1][1] + (band[2][1] - band[1][1]) * f;
            b = band[1][2] + (band[2][2] - band[1][2]) * f;
        } else {
            float f = (u - 0.68f) / 0.32f;
            r = band[2][0] + (band[3][0] - band[2][0]) * f;
            g = band[2][1] + (band[3][1] - band[2][1]) * f;
            b = band[2][2] + (band[3][2] - band[2][2]) * f;
        }
        if (canopyAmt > 0.01f && y < canopyMaxY) {
            float cp = (float)y / (float)max(1, canopyMaxY);
            float fade = (1.0f - cp * cp) * canopyAmt * (darkCanopy ? 0.62f : 0.48f);
            float cr = cTopR + (cBotR - cTopR) * cp;
            float cg = cTopG + (cBotG - cTopG) * cp;
            float cb = cTopB + (cBotB - cTopB) * cp;
            r += (cr - r) * fade;
            g += (cg - g) * fade;
            b += (cb - b) * fade;
        }
        skyLut[y] = rgb565f(r, g, b);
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
    // Immediately shake loose a realistic flurry of leaves/petals & push heavily loaded snow boughs!
    int leafCnt = (activeSeason == SEASON_WINTER && snowLevel > 0.35f) ? 2 : (4 + (int)(esp_random() % 4));
    for (int i = 0; i < leafCnt && seasonalParticles.size() < 48; ++i) {
        SeasonalParticle sp;
        sp.kind = (activeSeason == SEASON_SPRING) ? PARTICLE_SAKURA : PARTICLE_LEAF;
        sp.x = W * 0.90f + frand(-56.0f, 36.0f) * S;
        sp.y = H * 0.52f - frand(10.0f, 62.0f) * S;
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
    // A strong gust can tip heavily-laden snow boughs past their gravity limit!
    if (snowLevel > 0.25f) {
        for (int i = 0; i < 6; ++i) {
            if (snowZones[i].load > 0.55f) snowZones[i].load += strength * 0.14f;
        }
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
    bool wasRainy = isRainyWeather();
    weather = type;
    if (fromRealApi) weatherLockedByRealApi = true;
    else             weatherLockedByRealApi = false;

    // Real-world rainbow physics: ONLY when real rain clears into morning/afternoon sunshine, with high rarity (~16%)!
    if (wasRainy && !rainbow.active && canFormRealRainbow(true) && frand() < 0.16f) {
        spawnRainbow();
    }

    precipitations.clear();

    // Populate realistic clouds immediately for partly cloudy / cloudy / drizzle / rain / snow / storm / typhoon!
    if (type == WEATHER_PARTLY_CLOUDY) {
        // Abundant soft clouds across the sky so blue sky peeks gently only in small gaps & sun stays veiled!
        while (clouds.size() < 9) {
            spawnCloud(false, false);
        }
        for (size_t ci = 0; ci < clouds.size(); ++ci) {
            auto& c = clouds[ci];
            c.isDark = false;
            c.isHeart = false;
            c.cloudStyle = 2; // Wide sprawling bright cloud banks
            c.scale = frand(1.08f, 1.62f) * S;
            c.x = ((float)ci / (float)clouds.size()) * (float)W + frand(-40.0f, 40.0f) * S;
            c.y = frand(8.0f * S, H * 0.36f);
            c.opacity = frand(0.72f, 0.90f);
        }
    } else if (type == WEATHER_CLOUDY || type == WEATHER_DRIZZLE || type == WEATHER_RAIN ||
               type == WEATHER_SNOW || type == WEATHER_THUNDERSTORM || type == WEATHER_TYPHOON) {
        bool dark = (type == WEATHER_DRIZZLE || type == WEATHER_RAIN ||
                     type == WEATHER_THUNDERSTORM || type == WEATHER_TYPHOON);
        size_t targetClouds = 5;
        if (clouds.size() > targetClouds) clouds.resize(targetClouds);
        while (clouds.size() < targetClouds) {
            spawnCloud(false, dark);
            clouds.back().x = frand(-40.0f * S, (float)W + 40.0f * S);
            clouds.back().y = frand(12.0f * S, H * 0.25f);
        }
        // Spread clouds evenly across the sky so rain/overcast has proper rain-cloud coverage!
        for (size_t ci = 0; ci < clouds.size(); ++ci) {
            auto& c = clouds[ci];
            c.isDark = dark;
            c.isHeart = false;
            if (c.cloudStyle == 0) c.cloudStyle = 2;
            c.opacity = dark ? frand(0.66f, 0.90f) : frand(0.55f, 0.80f);
            if (type == WEATHER_TYPHOON) c.speed = frand(48.0f, 82.0f) * S;
        }
    } else if (type == WEATHER_CLEAR) {
        for (auto& c : clouds) c.isDark = false;
    }

    // Natural animal & wildlife response when rain starts: animals seek shelter (hurry off-screen) & insects vanish!
    if (type == WEATHER_DRIZZLE || type == WEATHER_RAIN ||
        type == WEATHER_THUNDERSTORM || type == WEATHER_TYPHOON) {
        insects.clear();
        fireflies.clear();
        for (auto& a : animals) {
            a.actionState = 0;
            a.nuzzleTimer = 0.0f;
            a.actionTimer = 99.0f;
            a.direction = (a.x < W * 0.5f) ? -1 : 1;
            a.baseSpeed = fmaxf(a.baseSpeed, 64.0f * S);
        }
        // Cozy indoor lights turn on automatically in rain!
        house.isLightsOn = true;
        if (house.silhouetteTimer <= 0.0f && house.residents.empty()) {
            house.silhouetteType = (uint8_t)((esp_random() % 3) + 1);
            house.silhouetteTimer = frand(12.0f, 24.0f);
        }
    }

    int count = 0;
    if (type == WEATHER_DRIZZLE)           count = 34;
    else if (type == WEATHER_RAIN)         count = 62;
    else if (type == WEATHER_SNOW)         count = 72;
    else if (type == WEATHER_THUNDERSTORM) count = 84;
    else if (type == WEATHER_TYPHOON)      count = 110;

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

bool NatureScene::canFormRealRainbow(bool justClearedRain) const {
    // Real-world optics:
    // 1. Sun must be above real horizon AND below ~42 degrees elevation (morning after sunrise OR afternoon before sunset; never noon/night!)
    float hF = currentHourFloat;
    float dayLen = fmaxf(4.0f, sunsetHour - sunriseHour);
    bool sunAngleOk = ((hF >= sunriseHour && hF <= sunriseHour + dayLen * 0.36f) ||
                       (hF >= sunsetHour - dayLen * 0.34f && hF <= sunsetHour - 0.15f));
    if (!sunAngleOk) return false;
    // 2. Direct sunlight must be breaking through (clear or partly cloudy, never overcast/fog/snow/storm)
    bool sunBreak = (weather == WEATHER_CLEAR || weather == WEATHER_PARTLY_CLOUDY);
    if (!sunBreak) return false;
    // 3. Airborne/post-rain moisture must exist (just transitioned from rain OR wet ground right after rain)
    return justClearedRain || (puddleLevel > 0.25f);
}

void NatureScene::spawnRainbow() {
    rainbow.active = true;
    rainbow.timer = 0.0f;
    rainbow.duration = 28.0f;
    rainbow.alpha = 0.0f;
    rainbow.cy = H + 50.0f * S;
}

void NatureScene::spawnSolarEclipse() {
    eclipse = EclipseState{};
    eclipse.active = true;
    eclipse.isLunar = false;
    eclipse.progress = 0.0f;
    eclipse.duration = 68.0f;
    eclipse.twinklePhase = 0.0f;
}

void NatureScene::spawnLunarEclipse() {
    eclipse = EclipseState{};
    eclipse.active = true;
    eclipse.isLunar = true;
    eclipse.progress = 0.0f;
    eclipse.duration = 72.0f;
    eclipse.twinklePhase = 0.0f;
}

void NatureScene::spawnMeteorShower() {
    if (meteorShowers.size() > 2) return;
    // Pick a realistic celestial radiant angle so all streaks in the shower fly in dramatic parallel!
    float radAng = (frand() < 0.5f) ? frand(0.42f, 0.72f) : frand(2.42f, 2.72f);
    meteorShowers.push_back({ frand(14.0f, 22.0f), 0.0f, true, radAng });
    // Kick off immediately with an unmistakable initial pair of bright meteors!
    spawnShowerMeteor(radAng);
    spawnShowerMeteor(radAng);
}

void NatureScene::spawnCloud(bool forceHeart, bool dark) {
    size_t maxClouds = (weather == WEATHER_PARTLY_CLOUDY) ? 9 : 5;
    if (clouds.size() >= maxClouds) return;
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
        // Asymmetric billowy cumulus / stratocumulus / storm bank (5 wide cohesive puffs -> silky 30+ FPS!)
        int cnt = 5;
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

void NatureScene::spawnBirdSpecies(uint8_t species, int countOverride) {
    if (birds.size() > 28) return;
    bool isN = isNightAt(currentHourFloat);
    bool isRight = frand() < 0.5f;
    int dir = isRight ? 1 : -1;
    float sX = isRight ? -65.0f * S : (float)W + 65.0f * S;

    if (species == BIRD_SWAN) {
        // Rare majestic white Swans flying in a graceful pair or V-formation — and sometimes gliding down to SWIM on the pond!
        int cnt = (countOverride > 0) ? countOverride : (3 + (int)(esp_random() % 3));
        float baseY = frand(H * 0.14f, H * 0.28f);
        float sp = frand(52.0f, 68.0f) * S * dir;
        float ox = 38.0f * S, oy = 18.0f * S;
        bool wantPondSwim = (!isN && !isSevereWeather() && frand() < 0.62f);
        if (sound) sound->triggerSfx(SFX_SWAN_CALL, 0.85f);
        for (int i = 0; i < cnt; ++i) {
            int rank = (i + 1) / 2;
            float side = (i == 0) ? 0.0f : ((i & 1) ? -1.0f : 1.0f);
            BirdEnt b;
            b.x = sX - ox * rank * dir;
            b.y = baseY + oy * rank * side;
            b.cruiseY = b.y;
            b.vy = 0.0f;
            b.speed = sp;
            b.delay = 0.0f;
            b.wingPhase = i * 0.85f;
            b.flapFreq = frand(6.8f, 7.8f); // Slow, powerful majestic swan wingbeats!
            b.glideTimer = -99.0f;
            b.glideBlend = 0.0f;
            b.scale = (1.28f - rank * 0.06f) * S;
            b.species = BIRD_SWAN;
            if (wantPondSwim && i < 2) {
                b.flightState = 1; // Glide smoothly down to splash-land ON the pond water!
                b.landMode = 3;    // Swan pond-swimming mode (clears central pond boulder!)
                b.landX = pond.cx + (i == 0 ? -pond.rx * 0.34f : pond.rx * 0.32f);
                b.landY = pond.cy + (i == 0 ? pond.ry * 0.42f : -pond.ry * 0.44f);
                b.forageTimer = frand(18.0f, 30.0f);
            }
            b.isNight = isN;
            b.callTimer = frand(3.5f, 7.0f);
            b.visible = false;
            b.alive = true;
            birds.push_back(b);
        }
        return;
    }

    if (species == BIRD_UGUISU) {
        // Agile olive-green Japanese Bush Warbler ("ホーホケキョ！") flitting gracefully near canopy & sky!
        int cnt = (countOverride > 0) ? countOverride : (1 + (int)(esp_random() % 2));
        float baseY = frand(H * 0.28f, H * 0.46f);
        if (sound) sound->triggerSfx(SFX_UGUISU_CALL, 0.85f);
        for (int i = 0; i < cnt; ++i) {
            BirdEnt b;
            b.x = sX - dir * i * 26.0f * S;
            b.y = baseY + frand(-14.0f, 14.0f) * S;
            b.cruiseY = b.y;
            b.vy = 0.0f;
            b.speed = frand(60.0f, 86.0f) * S * dir;
            b.delay = i * frand(0.18f, 0.55f);
            b.wingPhase = frand(0.0f, 6.283f);
            b.flapFreq = frand(15.0f, 18.8f); // Quick lively warbler wingbeats!
            b.glideTimer = -frand(0.2f, 1.8f);
            b.glidePeriod = frand(0.75f, 1.45f);
            b.glideBlend = 0.0f;
            b.indivPhase = frand(0.0f, 6.283f);
            b.indivWaveFreq = frand(0.0036f, 0.0072f);
            b.indivWaveAmp = frand(18.0f, 34.0f);
            b.drinkPhase = frand(0.0f, 6.283f);
            b.hopSpeedMul = frand(0.72f, 1.32f);
            b.groundAct = (uint8_t)(esp_random() % 3);
            b.groundActTimer = frand(0.8f, 2.4f);
            b.scale = frand(0.82f, 0.96f) * S;
            b.species = BIRD_UGUISU;
            b.isNight = isN;
            b.callTimer = (i == 0) ? frand(3.2f, 5.5f) : 99.0f;
            b.visible = false;
            b.alive = true;
            birds.push_back(b);
        }
        return;
    }

    // Main daytime birds: Sparrow (スズメ), Crow (カラス), or Friendly Pigeon (ハト!)
    bool isCrow   = (species == BIRD_CROW);
    bool isPigeon = (species == BIRD_PIGEON);
    int cnt = (countOverride > 0) ? countOverride
            : (isCrow ? (1 + (int)(esp_random() % 3))
            : (isPigeon ? (2 + (int)(esp_random() % 3)) : (2 + (int)(esp_random() % 4))));
    float baseY = isCrow ? frand(H * 0.14f, H * 0.34f)
                : (isPigeon ? frand(H * 0.18f, H * 0.38f) : frand(H * 0.22f, H * 0.44f));
    float baseSpeed = (isCrow ? frand(56.0f, 76.0f) : (isPigeon ? frand(58.0f, 78.0f) : frand(66.0f, 90.0f))) * S;

    // Natural bird behavior: instead of flying across endlessly, many birds descend gracefully from the sky
    // to land & forage on the meadow, then later take off and fly away!
    float landProb = isPigeon ? 0.72f : (isCrow ? 0.42f : 0.55f);
    bool wantDescendAndLand = (!isN && !isRainyWeather() && frand() < landProb);
    float clusterLandX = frand(W * 0.20f, W * 0.60f);
    float clusterLandY = frand(H * 0.72f, H * 0.83f);

    if (sound) {
        SoundEffectId sid = isPigeon ? SFX_PIGEON_COO : (isCrow ? SFX_CROW_CAW : SFX_SPARROW_CHIRP);
        sound->triggerSfx(sid, isCrow ? 0.78f : 0.74f);
    }

    for (int i = 0; i < cnt; ++i) {
        float depthScale = isCrow ? frand(1.06f, 1.26f) : (isPigeon ? frand(0.98f, 1.14f) : frand(0.74f, 0.98f));
        BirdEnt b;
        b.x = sX - dir * frand(0.0f, 92.0f) * S;
        b.y = constrain(baseY + frand(-34.0f, 34.0f) * S, H * 0.08f, H * 0.48f);
        b.cruiseY = b.y;
        b.speed = baseSpeed * frand(0.78f, 1.24f) * dir;
        b.delay = (i == 0) ? 0.0f : frand(0.15f, 1.15f);
        b.visible = false;
        b.isForaging = false;

        // Individual birds decide independently whether to descend or cruise through!
        bool birdLands = wantDescendAndLand && (i == 0 || frand() < (isPigeon ? 0.85f : 0.72f));
        if (birdLands) {
            b.flightState = 1; // Fly in from sky -> land on meadow, center pond rock, OR pond shore to drink water!
            if (i == 0 && frand() < 0.36f) {
                b.landMode = 1; // Perch cleanly atop the large central pond boulder!
                b.landX = pond.centerRockX + frand(-4.5f, 4.5f) * S;
                b.landY = pond.centerRockY - 5.2f * S;
                b.forageTimer = frand(11.0f, 20.0f);
            } else if (i <= 1 && frand() < 0.42f) {
                b.landMode = 2; // Land at the pond edge & dip beak to drink water!
                b.landX = pond.cx + pond.rx * frand(0.86f, 0.96f);
                b.landY = pond.cy + frand(-pond.ry * 0.30f, pond.ry * 0.35f);
                b.forageTimer = frand(9.0f, 16.0f);
            } else {
                b.landMode = 0; // Meadow foraging — well spread out so each bird explores its own patch!
                b.landX = constrain(clusterLandX + (i - cnt * 0.5f) * 26.0f * S + frand(-18.0f, 18.0f) * S, W * 0.34f, W * 0.72f);
                b.landY = constrain(clusterLandY + frand(-16.0f, 18.0f) * S, H * 0.73f, H * 0.86f);
                // Nudge away from parked family car & visitor car footprint so birds never land inside car bodies!
                float famX = W * 0.568f, famY = house.y + 20.0f * S;
                if (fabsf(b.landX - famX) < 54.0f * S && fabsf(b.landY - famY) < 12.0f * S) b.landY = famY + 14.0f * S;
                if (carEvent.mode >= 1 && carEvent.mode <= 3 && fabsf(b.landX - carEvent.carX) < 54.0f * S && fabsf(b.landY - carEvent.carY) < 12.0f * S) b.landY = carEvent.carY + 13.0f * S;
                b.forageTimer = isPigeon ? frand(12.0f, 24.0f) : frand(7.5f, 19.0f);
            }
        } else {
            b.flightState = 0; // Cruise across sky independently
            b.landMode = 0;
        }

        b.vy = 0.0f;
        b.wingPhase = frand(0.0f, 6.283f);
        b.flapFreq = isCrow ? frand(8.8f, 11.6f) : (isPigeon ? frand(11.2f, 14.6f) : frand(15.2f, 21.5f));
        b.glidePeriod = frand(0.72f, 1.48f);
        b.glideTimer = -frand(0.15f, b.glidePeriod * 1.4f); // Unique bounding phase per bird!
        b.glideBlend = 0.0f;
        b.indivPhase = frand(0.0f, 6.283f);
        b.indivWaveFreq = frand(0.0034f, 0.0074f);
        b.indivWaveAmp = frand(16.0f, 34.0f);
        b.drinkPhase = frand(0.0f, 6.283f);
        b.hopSpeedMul = frand(0.68f, 1.38f);
        b.groundAct = (uint8_t)(esp_random() % 3);
        b.groundActTimer = frand(0.7f, 2.4f);
        b.groundVy = frand(-3.5f, 3.5f) * S;
        b.scale = depthScale * S;
        b.species = isPigeon ? BIRD_PIGEON : (isCrow ? BIRD_CROW : BIRD_SPARROW);
        b.isNight = isN;
        b.callTimer = (i == 0) ? frand(3.0f, 6.5f) : frand(7.5f, 15.0f);
        b.alive = true;
        birds.push_back(b);
    }
}

void NatureScene::spawnBirds(int countOverride, int pattern) {
    if (pattern == 2) {
        // Rare V-formation -> White Swans!
        spawnBirdSpecies(BIRD_SWAN, countOverride > 0 ? countOverride : 5);
        return;
    }
    float r = frand();
    // Rare White Swans (~4% chance with cooldown!)
    if (swanCooldown <= 0.0f && r < 0.04f) {
        swanCooldown = 1200.0f;
        spawnBirdSpecies(BIRD_SWAN, 0);
    } else if ((activeSeason == SEASON_SPRING || currentHourFloat < 9.5f) && r < 0.20f) {
        spawnBirdSpecies(BIRD_UGUISU, countOverride);
    } else if (r < 0.50f) {
        spawnBirdSpecies(BIRD_SPARROW, countOverride);
    } else if (r < 0.76f) {
        spawnBirdSpecies(BIRD_CROW, countOverride);
    } else {
        spawnBirdSpecies(BIRD_PIGEON, countOverride);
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
    if (shootingStars.size() > 28) return;
    uint8_t col = (frand() < 0.65f) ? 0 : (uint8_t)(1 + (esp_random() % 3));
    shootingStars.push_back({ frand(0, (float)W), frand(0, H * 0.34f), 0.0f, frand(740.0f, 940.0f) * S,
                              3.14159265f / 6.0f + frand(0.0f, 0.22f), true, col, frand(1.9f, 2.8f) });
}

void NatureScene::spawnShowerMeteor(float radiantAngle) {
    if (shootingStars.size() > 32) return;
    bool goRight = (cosf(radiantAngle) >= 0.0f);
    float sx = goRight ? frand(-W * 0.12f, W * 0.85f) : frand(W * 0.15f, W * 1.12f);
    float sy = frand(0.0f, H * 0.36f);
    bool fireball = (frand() < 0.18f);
    uint8_t col = fireball ? (uint8_t)(1 + (esp_random() % 2))
                           : ((frand() < 0.55f) ? 0 : (uint8_t)(1 + (esp_random() % 3)));
    float ang = radiantAngle + frand(-0.045f, 0.045f);
    float spd = (fireball ? frand(860.0f, 1080.0f) : frand(680.0f, 920.0f)) * S;
    float thk = fireball ? frand(3.0f, 3.8f) : frand(1.8f, 2.6f);
    shootingStars.push_back({ sx, sy, 0.0f, spd, ang, true, col, thk });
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
    (void)month1Based; (void)dayOfMonth;
    // Highlight the actual real-world constellation(s) currently best placed in tonight's live sky!
    double lstDeg = computeLocalSiderealDeg(currentHourFloat);
    int bestIdx = -1;
    float bestScore = -1.0f;
    for (int ci = 0; ci < REAL_CONST_COUNT; ++ci) {
        const auto& rc = REAL_CONSTELLATIONS[ci];
        int visCnt = 0;
        float sumAlt = 0.0f, sumCenter = 0.0f;
        for (int s = 0; s < rc.starCount; ++s) {
            float sx, sy, alt, ext;
            if (projectStarToSky(rc.stars[s].raH, rc.stars[s].decDeg, lstDeg, sx, sy, alt, ext)) {
                visCnt++;
                sumAlt += alt;
                sumCenter += 1.0f - fabsf(sx / (float)W - 0.5f) * 2.0f;
            }
        }
        if (visCnt >= (int)rc.starCount - 1) {
            float score = (sumAlt / (float)visCnt) + (sumCenter / (float)visCnt) * 35.0f;
            if (score > bestScore) { bestScore = score; bestIdx = ci; }
        }
    }
    constellation.active = true;
    constellation.zodiacIdx = (forceIdx >= 0 && forceIdx < REAL_CONST_COUNT) ? forceIdx : ((bestIdx >= 0) ? bestIdx : 0);
    constellation.state = 0;
    constellation.alpha = 0.0f;
    constellation.timer = 0.0f;
    Serial.printf("[Constellation] Highlighting live real sky: %s (LST=%.2fh)\n",
                  REAL_CONSTELLATIONS[constellation.zodiacIdx].name, (float)(lstDeg / 15.0));
}

void NatureScene::triggerWindowSilhouette() {
    house.silhouetteType = 3;
    house.silhouetteTimer = frand(12.0f, 22.0f);
    house.upstairsSilType = 3;
    house.upstairsSilTimer = frand(12.0f, 22.0f);
    house.sil1FActivityL = (uint8_t)(esp_random() % 3);
    house.sil1FActivityR = (uint8_t)(esp_random() % 3);
    house.sil2FActivityL = (uint8_t)(esp_random() % 2);
    house.sil2FActivityR = (uint8_t)(esp_random() % 2);
    house.isLightsOn = true;
}

void NatureScene::spawnBalconyVisit() {
    // Only pick a family member who is actually indoors (NEVER clone someone already outside!)
    bool outBusy[3] = { false, false, false };
    for (const auto& r : house.residents) {
        if (r.alive) outBusy[(int)r.style % 3] = true;
    }
    ResidentStyle avail[3];
    int nAvail = 0;
    for (int m = 0; m < 3; ++m) {
        if (!outBusy[m]) avail[nAvail++] = (ResidentStyle)m;
    }
    if (nAvail == 0) return;

    house.balconyActive = true;
    house.balconyPhase = 0;
    house.balconyDoorOpen = 0.0f;
    house.balconyX = 0.0f;
    house.balconyTargetX = (frand() < 0.5f) ? frand(-34.0f, -14.0f) : frand(14.0f, 34.0f);
    house.balconyStyle = avail[esp_random() % nAvail];
    if (currentHourFloat >= 5.5f && currentHourFloat <= 9.5f) {
        house.balconyActivity = (frand() < 0.6f) ? 1 : 2; // Morning stretch or warm coffee!
    } else if (currentHourFloat >= 18.0f || currentHourFloat < 5.5f) {
        house.balconyActivity = (frand() < 0.65f) ? 0 : 2; // Stargazing or warm night tea!
    } else {
        house.balconyActivity = (uint8_t)(esp_random() % 4);
    }
    house.balconyTimer = frand(8.0f, 15.0f);
    house.balconyAnimT = 0.0f;
    house.isLightsOn = true;
}

void NatureScene::triggerBalconyLaundry() {
    if (isRainyWeather() || weather == WEATHER_SNOW || isSevereWeather()) return;
    // Prefer Mom, fall back to Dad if Mom is outdoors; skip if both adults are currently outside!
    bool momOut = false, dadOut = false;
    for (const auto& r : house.residents) {
        if (!r.alive) continue;
        if (r.style == STYLE_MOM) momOut = true;
        if (r.style == STYLE_DAD) dadOut = true;
    }
    if (momOut && dadOut) return;
    house.laundryState = 1; // Adult steps out to hang futon & laundry in the sun!
    house.laundryType = (uint8_t)(esp_random() % 3); // 0:futon, 1:clothes, 2:both!
    house.laundryProgress = 0.0f;
    house.laundryDryTimer = frand(45.0f, 80.0f);
    house.balconyActive = true;
    house.balconyPhase = 0;
    house.balconyDoorOpen = 0.0f;
    house.balconyX = 0.0f;
    house.balconyTargetX = -24.0f;
    house.balconyStyle = momOut ? STYLE_DAD : STYLE_MOM;
    house.balconyActivity = 4; // Hanging out futon / laundry!
    house.balconyTimer = 5.5f;
    house.balconyAnimT = 0.0f;
}

void NatureScene::toggleCurtainsDebug() {
    bool currentlyClosed = (house.curtainTarget > 0.5f);
    house.curtainDebugMode = currentlyClosed ? 0 : 1;
    house.curtainTarget = currentlyClosed ? 0.0f : 1.0f;
    house.isLightsOn = true;
    house.silhouetteType = 3;
    house.silhouetteTimer = fmaxf(house.silhouetteTimer, 18.0f);
    house.upstairsSilType = 3;
    house.upstairsSilTimer = fmaxf(house.upstairsSilTimer, 18.0f);
}

void NatureScene::triggerTvRemoteDebug() {
    // Open curtains & illuminate 1F right living room so the human aiming the remote & TV picture are clearly visible!
    house.curtainDebugMode = 0;
    house.curtainTarget = 0.0f;
    house.isLightsOn = true;
    house.silhouetteType = 3;
    house.silhouetteTimer = fmaxf(house.silhouetteTimer, 24.0f);
    // Ensure a family member is seated on the 1F Right sofa (prefer Dad if not outdoors, else Mom/Child)
    int viewer = -1;
    for (int m = 0; m < 3; ++m) {
        if (house.indoor[m].curRoom == 2 && !house.indoor[m].isWalking) { viewer = m; break; }
    }
    if (viewer < 0) {
        for (int m = 0; m < 3; ++m) {
            bool busyOut = (house.balconyActive && ((int)house.balconyStyle % 3) == m);
            for (const auto& res : house.residents) if (res.alive && ((int)res.style % 3) == m) busyOut = true;
            if (!busyOut) { viewer = m; break; }
        }
    }
    if (viewer >= 0) {
        house.indoor[viewer].curRoom = 2;
        house.indoor[viewer].roomX = 0.24f;
        house.indoor[viewer].isWalking = false;
        house.indoor[viewer].faceDir = 1.0f;
        house.indoor[viewer].travelTimer = 0.0f;
    }
    if (house.tvPowerOn) {
        house.tvRemoteState = 2; // Human aims remote to turn TV OFF -> pure matte black!
        house.tvDebugForceOff = true;
        house.tvIdleTimer = 18.0f;
    } else {
        house.tvRemoteState = 1; // Human aims remote to turn TV ON -> live broadcast picture!
        house.tvDebugForceOff = false;
        house.tvIdleTimer = 18.0f;
    }
    house.tvRemoteTimer = 0.0f;
}

static ResidentEnt makeResident(const HouseState& h, ResidentStyle style, ResidentAction act, float exitDelaySec, int screenW);

bool NatureScene::isDoorHit1280(int tx, int ty) const {
    float invS = (S > 0.01f) ? (1.0f / S) : 1.0f;
    float dx = house.x * invS;
    float dy = house.y * invS;
    float ds = house.scale * invS;
    float doorW = 21.5f * ds;
    float doorH = 38.0f * ds;
    float doorX = dx - doorW * 0.5f;
    float doorY = dy - doorH;
    // Strictly front door area only (small 6px finger comfort margin around the door frame)
    return (tx >= (int)(doorX - 6.0f) && tx <= (int)(doorX + doorW + 6.0f) &&
            ty >= (int)(doorY - 6.0f) && ty <= (int)(doorY + doorH + 6.0f));
}

bool NatureScene::handleDoorKnockTap() {
    if (sound) sound->triggerSfx(SFX_DOOR_KNOCK, 0.95f);
    house.doorKnockFxTimer = 0.42f;
    if (house.doorKnockWindow > 0.0f) {
        house.doorKnockCount++;
    } else {
        house.doorKnockCount = 1;
    }
    house.doorKnockWindow = 1.45f; // 2 consecutive knocks within 1.45 seconds!

    if (house.doorKnockCount >= 2) {
        house.doorKnockCount = 0;
        house.doorKnockWindow = 0.0f;
        house.isLightsOn = true;
        if (house.residents.empty() && !santa.active) {
            // Pick strictly an indoor family member (NEVER clone whoever is currently out on the 2F balcony!)
            ResidentStyle avail[3];
            int nAvail = 0;
            for (int m = 0; m < 3; ++m) {
                if (house.balconyActive && (int)house.balconyStyle == m) continue;
                avail[nAvail++] = (ResidentStyle)m;
            }
            ResidentStyle st = (nAvail > 0) ? avail[esp_random() % nAvail] : STYLE_DAD;
            // Realistic walk-to-door delay if they are currently in a room window (watch them walk out of window first!)
            int8_t curRm = house.indoor[(int)st % 3].curRoom;
            float walkDelay = (curRm >= 3) ? 3.0f : ((curRm >= 1) ? 1.6f : 0.15f);
            ResidentEnt greeter = makeResident(house, st, RES_ACT_WALK_L, walkDelay, W);
            greeter.targetX = house.x - 42.0f * house.scale;
            greeter.wantsToWave = true;
            house.residents.push_back(greeter);
        }
        return true;
    }
    return false;
}

void NatureScene::clearAllEvents() {
    weather = WEATHER_CLEAR;
    weatherLockedByRealApi = false;
    snowLevel = 0.0f;
    clouds.clear();
    contrails.clear();
    airplanes.clear();
    helicopters.clear();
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
    santa.active = false;
    santa.sparkles.clear();
    house.residents.clear();
    house.doorOpen = 0.0f;
    house.prevDoorWantOpen = false;
    house.ropeActive = false;
    house.tagSparkleTimer = 0.0f;
    house.silhouetteTimer = 0.0f;
    house.upstairsSilTimer = 0.0f;
    house.balconyActive = false;
    house.balconyDoorOpen = 0.0f;
    house.laundryState = 0;
    house.laundryProgress = 0.0f;
    house.curtainDebugMode = -1;
    house.christmasMorningDebug = false;
    house.christmasMorningActive = false;
    house.christmasPresentsPlaced = false;
    debugFestival = FEST_NONE;
    activeFestival = FEST_NONE;
    puddleLevel = 0.0f;
    constellation.active = false;
    aurora.active = false;
    rainbow.active = false;
    eclipse.active = false;
    heliLanding.active = false;
    cuteGhost.active = false;
    feedEvent.active = false;
    bugCatch.active = false;
    airship.alive = false;
    witch.active = false;
    bats.clear();
    fishing.active = false;
    stoneSkip.active = false;
    duckPrank.active = false;
    otsukimi.active = false;
    carEvent.mode = 0;
    carEvent.subPhase = 0;
    carEvent.familyCarParked = true;
    for (int v = 0; v < 3; ++v) carEvent.visitorVisible[v] = false;
    houseDecor.debugDecor = DECOR_NONE;
    resetSnowZones(0.0f);
}

static ResidentEnt makeResident(const HouseState& h, ResidentStyle style, ResidentAction act, float exitDelaySec, int screenW) {
    ResidentEnt r;
    float s = screenW / 1280.0f;
    r.style = style;
    r.isChild = (style == STYLE_CHILD);
    r.action = act;
    r.role = ROLE_NONE;
    r.partnerIdx = -1;
    // Natural human height proportioned accurately to the tall 2-story front door (Dad ~64% of door height!)
    r.scale = (style == STYLE_CHILD ? 1.28f : (style == STYLE_MOM ? 1.66f : 1.78f)) * s;
    r.originRoom = h.indoor[(int)style % 3].curRoom;
    bool fromLeftRoom = (r.originRoom == 1 || r.originRoom == 3);
    if (fromLeftRoom) {
        r.insideX   = h.x - 5.2f * h.scale;
        r.doorStepX = h.x - 0.5f * h.scale;
        r.facingLeft = false;
        r.faceDir = 1.0f;
    } else {
        r.insideX   = h.x + 5.8f * h.scale;
        r.doorStepX = h.x - 2.0f * h.scale;
        r.facingLeft = true;
        r.faceDir = -1.0f;
    }
    r.x = r.insideX;
    r.baseY = h.y;
    r.y = r.baseY;
    r.state = 0;
    r.exitDelay = exitDelaySec;
    r.isVisible = false;
    r.walkBlend = 0.0f;
    r.handHoldingDist = 19.0f * s;
    r.umbPhase = 0;
    r.umbOpenAmt = 0.0f; // Smoothly pops open right after stepping out the door in wet weather!
    r.umbTimer = 0.0f;
    r.umbShakePhase = 0.0f;
    r.umbStrapProg = 0.0f;
    r.umbShakeCount = 0;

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

    // Choose either porch path (behind parked car) OR front meadow path (in front of parked car!) for natural 2.5D depth!
    float walkBaseY = (frand() < 0.52f) ? (house.y + frand(26.0f, 38.0f) * S) : house.y;

    if (strcmp(type, "parent_solo") == 0) {
        ResidentStyle st = (frand() < 0.5f) ? STYLE_DAD : STYLE_MOM;
        ResidentEnt r = makeResident(house, st, randAction(), 0.0f, W);
        r.baseY = walkBaseY;
        house.residents.push_back(r);
    } else if (strcmp(type, "child_solo") == 0) {
        ResidentEnt r = makeResident(house, STYLE_CHILD, randAction(), 0.0f, W);
        r.baseY = walkBaseY;
        house.residents.push_back(r);
    } else if (strcmp(type, "couple_walk") == 0) {
        // Leader (Mom, left) exits first; Follower (Dad, right) follows 0.55s later -> natural side-by-side hand-holding!
        ResidentEnt pL = makeResident(house, STYLE_MOM, RES_ACT_WALK_L, 0.0f,  W);
        ResidentEnt pR = makeResident(house, STYLE_DAD, RES_ACT_WALK_L, 0.55f, W);
        float pairGap = 4.7f * (pL.scale + pR.scale);
        pL.handHoldingDist = pairGap;
        pR.handHoldingDist = pairGap;
        pL.targetX = frand(W * 0.24f, W * 0.52f);
        pR.targetX = pL.targetX + pairGap;
        pL.baseY = walkBaseY; pR.baseY = walkBaseY;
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
        c.baseY = walkBaseY; p.baseY = walkBaseY;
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
        c.baseY = walkBaseY + 2.0f * S; m.baseY = walkBaseY; d.baseY = walkBaseY;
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

void NatureScene::spawnPuddleSplash() {
    if (puddleLevel < 0.55f) puddleLevel = 0.85f;
    house.residents.clear();
    house.doorOpen = 0.0f;
    house.ropeActive = false;
    house.taisoActive = false;

    ResidentEnt child = makeResident(house, STYLE_CHILD, RES_ACT_PUDDLE_SPLASH, 0.0f, W);
    child.targetX = puddles[0].x;
    child.baseY   = puddles[0].y + 1.0f * S;
    child.y       = house.y;
    child.splashTimer = 0.25f;
    child.wantsToWave = true;
    house.residents.push_back(child);
}

void NatureScene::triggerSeasonalFestival(SeasonalFestivalType fest) {
    debugFestival = fest;
    activeFestival = fest;
    festivalTime = 0.0f;
    if (fest == FEST_VALENTINE) {
        // 💝 Valentine's Day: Mom shyly gives Dad a ribboned chocolate box with floating pink hearts!
        house.residents.clear();
        house.doorOpen = 0.0f;
        house.ropeActive = false;
        float midX = frand(W * 0.40f, W * 0.52f);
        ResidentEnt mom = makeResident(house, STYLE_MOM, RES_ACT_VALENTINE, 0.0f,  W);
        ResidentEnt dad = makeResident(house, STYLE_DAD, RES_ACT_VALENTINE, 0.50f, W);
        mom.targetX = midX - 16.0f * S;
        dad.targetX = midX + 16.0f * S;
        mom.partnerIdx = 1; dad.partnerIdx = 0;
        mom.hasChocoBox = true;
        mom.chocoGiven = false;
        house.residents.push_back(mom);
        house.residents.push_back(dad);
    } else if (fest == FEST_HANAMI) {
        // 🌸 Hanami: Whole family sits cozily on the picnic blanket under the cherry blossom tree!
        activeSeason = SEASON_SPRING;
        house.residents.clear();
        house.doorOpen = 0.0f;
        house.ropeActive = false;
        float mx = W * 0.87f;
        ResidentEnt child = makeResident(house, STYLE_CHILD, RES_ACT_HANAMI, 0.0f,  W);
        ResidentEnt mom   = makeResident(house, STYLE_MOM,   RES_ACT_HANAMI, 0.45f, W);
        ResidentEnt dad   = makeResident(house, STYLE_DAD,   RES_ACT_HANAMI, 0.90f, W);
        child.targetX = mx - 24.0f * S; child.baseY = H * 0.715f;
        mom.targetX   = mx -  2.0f * S; mom.baseY   = H * 0.715f;
        dad.targetX   = mx + 22.0f * S; dad.baseY   = H * 0.715f;
        house.residents.push_back(child);
        house.residents.push_back(mom);
        house.residents.push_back(dad);
    } else if (fest == FEST_HALLOWEEN) {
        // 🎃 Halloween: Child wears pointy witch hat outside trick-or-treating beside glowing pumpkins!
        if (house.residents.empty()) {
            ResidentEnt child = makeResident(house, STYLE_CHILD, RES_ACT_JUMP, 0.0f, W);
            child.targetX = house.x - 58.0f * house.scale;
            child.isWitchHat = true;
            house.residents.push_back(child);
        }
    }
}

void NatureScene::spawnRandomResidents() {
    if (isFamilyAwayByCar()) return;
    // Rain / Drizzle: people stay cozily indoors, EXCEPT Child occasionally splashes in rain boots in a puddle during light rain!
    if (isRainyWeather()) {
        if (weather == WEATHER_DRIZZLE && puddleLevel > 0.35f && puddleSplashCooldown <= 0.0f && frand() < 0.55f) {
            puddleSplashCooldown = 1800.0f; // at most once per 30 min
            spawnPuddleSplash();
        } else if (!isSevereWeather() && frand() < 0.35f) {
            spawnHouseGroup("parent_solo");
        }
        return;
    }
    // Right after rain while puddles still glisten, Child loves jumping in puddles in rain boots!
    if (puddleLevel > 0.35f && puddleSplashCooldown <= 0.0f && frand() < 0.38f) {
        puddleSplashCooldown = 1800.0f;
        spawnPuddleSplash();
        return;
    }
    // Snowman: ONLY when real snow has actually fallen & accumulated deep enough on the meadow ground (max 1x/day)!
    if (snowLevel >= 0.68f && !snowman.active && house.lastSnowmanDay != curDay && frand() < 0.18f) {
        house.lastSnowmanDay = curDay;
        spawnFamilySnowman(false);
        return;
    }
    // NOTE: Morning Radio Taiso is triggered strictly ONCE per day at ~6:30 AM in updateHouse() (never repeated randomly!)
    float r = frand();
    if (r < 0.18f)       spawnHouseGroup("parent_solo");
    else if (r < 0.32f)  spawnHouseGroup("child_solo");
    else if (r < 0.46f)  spawnHouseGroup("parent_child_walk");
    else if (r < 0.56f)  spawnHouseGroup("family_3");
    else if (r < 0.64f)  triggerPondFishing();
    else if (r < 0.72f)  triggerFeedEvent(-1);
    else if (r < 0.80f)  triggerDogWalk();
    else if (r < 0.86f)  triggerDogFrisbee();
    else if (r < 0.88f && kissCooldown <= 0.0f) { kissCooldown = 7200.0f; spawnCoupleKiss(); } // Rare sweet moment (max 1x / 2h)
    else if (r < 0.94f)  spawnFamilyJumpRope();
    else                 spawnFamilyTag();

    // During Halloween week, give Child a cute pointy witch hat!
    if (activeFestival == FEST_HALLOWEEN) {
        for (auto& res : house.residents) if (res.isChild) res.isWitchHat = true;
    }
}

void NatureScene::checkRandomEvents() {
    float r = frand();
    float hF = currentHourFloat;
    bool isN = isNightAt(hF);
    bool rainy = isRainyWeather();
    bool snowy = (weather == WEATHER_SNOW);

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

    // Cloud spawning scaled by weather type (keep partly-cloudy richly clouded with small blue-sky gaps!)
    float cloudProb = (weather == WEATHER_TYPHOON) ? 0.88f
                    : ((weather == WEATHER_PARTLY_CLOUDY) ? 0.82f
                    : ((weather == WEATHER_CLOUDY || rainy || snowy) ? 0.72f
                    : (isN ? 0.10f : 0.28f)));
    if (r < cloudProb) {
        spawnCloud(false, rainy);
        if (weather == WEATHER_TYPHOON && !clouds.empty()) clouds.back().speed = frand(48.0f, 82.0f) * S;
    }

    if (isN) {
        if (weather != WEATHER_CLOUDY && !rainy && !snowy) {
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
            // Meteor shower: rare spectacle on clear nights, with authentic boosted activity on major annual peak dates!
            // (Quadrantids Jan 2-5, Perseids Aug 11-14, Geminids Dec 12-15)
            bool isPeakShower = (curMonth == 1 && curDay >= 2 && curDay <= 5) ||
                                (curMonth == 8 && curDay >= 11 && curDay <= 14) ||
                                (curMonth == 12 && curDay >= 12 && curDay <= 15);
            float showerProb = isPeakShower ? 0.0022f : 0.00022f;
            if (meteorCooldown <= 0.0f && frand() < showerProb && meteorShowers.empty()) {
                spawnMeteorShower();
                meteorCooldown = isPeakShower ? 5400.0f : 21600.0f;
            }
        }
        if (weather != WEATHER_TYPHOON && frand() < 0.010f) spawnNightAirplane();
        if (!isSevereWeather() && frand() < 0.0022f) spawnHelicopter();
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
        // Rainy weather: animals stay sheltered (ZERO ground animals or owls in rain!)
        if (!rainy) {
            float animalProb = snowy ? 0.004f : 0.008f;
            if (frand() < animalProb) {
                float ar = frand();
                if (ar < 0.08f)      spawnAnimalPair();
                else if (ar < 0.24f) spawnAnimalFamily();
                else                 spawnGroundAnimal();
            }
            // Night Owl (~once per 90 min on calm non-rainy nights)
            if (!snowy && !owl.active && frand() < 0.0009f) {
                spawnOwl();
            }
        }
        if (!isWetWeather() && activeSeason != SEASON_WINTER && frand() < 0.035f) {
            spawnInsect();
        }
        // REAL-WORLD TOTAL LUNAR ECLIPSE (皆既月食 / Blood Moon):
        // Strictly requires an authentic real-world Full Moon (満月) on a clear night!
        // Automatically syncs on actual Japan-visible Total Lunar Eclipse dates (2025-2035),
        // and remains ultra-rare on other real Full Moon nights (never fires outside Full Moon!).
        if (!eclipse.active && weather == WEATHER_CLEAR &&
            isRealFullMoon() && (hF >= 20.0f || hF <= 4.0f)) {
            int dateKey = curYear * 10000 + curMonth * 100 + curDay;
            bool realEcDate = isRealJapanLunarEclipseDate() && (lastRealEclipseDay != dateKey);
            if (realEcDate && frand() < 0.08f) {
                spawnLunarEclipse();
                lastRealEclipseDay = dateKey;
                eclipseCooldown = 86400.0f;
            } else if (!realEcDate && eclipseCooldown <= 0.0f && frand() < 0.000008f) {
                spawnLunarEclipse();
                eclipseCooldown = 259200.0f; // 3 full days minimum cooldown
            }
        }
        // MYTHIC ULTRA-RARE UFO Event on calm clear/partly-cloudy nights!
        if (!ufo.active && !santa.active && ufoCooldown <= 0.0f && !isWetWeather() && weather <= WEATHER_PARTLY_CLOUDY &&
            house.residents.empty() && frand() < 0.000018f) {
            spawnUfoEvent(frand() < 0.30f);
            ufoCooldown = 86400.0f;
        }
        // RARE HALLOWEEN EVENT: Flying Witch on Broomstick cruising across the moonlit sky!
        bool isHalloweenNight = (curMonth == 10 && curDay >= 25 && curDay <= 31) || (activeFestival == FEST_HALLOWEEN);
        if (isHalloweenNight && !witch.active && witch.cooldown <= 0.0f && !isSevereWeather() && frand() < 0.0028f) {
            spawnHalloweenWitch();
        }
        // NOCTURNAL / DUSK JAPANESE BATS (コウモリ — strictly twilight/night, calm dry skies, rarer in winter hibernation!)
        bool batHours = (currentHourFloat >= 17.65f || currentHourFloat <= 5.05f);
        if (batHours && !rainy && !snowy && !isSevereWeather() && bats.empty()) {
            float batProb = (activeSeason == SEASON_WINTER) ? 0.00045f : 0.0024f;
            if (frand() < batProb) {
                spawnBats(2 + (int)(esp_random() % 3));
            }
        }
    } else {
        // Birds ONLY fly in non-rainy, non-snowy weather (realistic calm cadence!)
        if (!rainy && !snowy) {
            float birdProb = (weather == WEATHER_WINDY) ? 0.012f : 0.036f;
            if (frand() < birdProb) spawnBirds(0, 0);
        }
        // Airplanes & Helicopters fly naturally even during light rain/drizzle (pausing only in thunderstorm/typhoon!)
        if (!isSevereWeather() && frand() < (rainy ? 0.008f : 0.011f)) {
            if (!rainy && frand() < 0.004f) spawnCircleSkywriting();
            else spawnAirplane();
        }
        if (!isSevereWeather() && frand() < (rainy ? 0.0035f : 0.0055f)) {
            spawnHelicopter();
        }
        // Peaceful Drifting Airship / Blimp on calm clear or partly-cloudy days!
        if (!airship.alive && !rainy && !snowy && !isSevereWeather() && weather <= WEATHER_PARTLY_CLOUDY && frand() < 0.0014f) {
            spawnAirship();
        }
        // RARE EVENT: Friendly Helicopter descends & lands on the meadow (Pilot greeting visit OR Family scenic ride!)
        if (!heliLanding.active && heliLanding.cooldown <= 0.0f && !isWetWeather() && !isSevereWeather() &&
            weather <= WEATHER_PARTLY_CLOUDY && hF >= 9.0f && hF <= 16.0f &&
            carEvent.mode == 0 && house.residents.empty() && !santa.active && !ufo.active && frand() < 0.00018f) {
            triggerHeliLanding(-1);
        }
        // Ultra-rare lingering post-rain morning/afternoon sunbeam rainbow (real-world physics + high rarity!)
        if (!rainbow.active && canFormRealRainbow(false) && frand() < 0.00018f) {
            spawnRainbow();
        }
        // REAL-WORLD TOTAL SOLAR ECLIPSE + DIAMOND RING (皆既日食):
        // Strictly requires an authentic real-world New Moon (新月) on clear midday skies!
        // Automatically syncs on actual Japan-visible Solar Eclipse dates (2030-06-01, 2035-09-02),
        // and remains mythic ultra-rare on other real New Moon days (never fires outside New Moon!).
        if (!eclipse.active && weather == WEATHER_CLEAR &&
            isRealNewMoon() && hF >= 9.0f && hF <= 15.3f) {
            int dateKey = curYear * 10000 + curMonth * 100 + curDay;
            bool realEcDate = isRealJapanSolarEclipseDate() && (lastRealEclipseDay != dateKey);
            if (realEcDate && frand() < 0.08f) {
                spawnSolarEclipse();
                lastRealEclipseDay = dateKey;
                eclipseCooldown = 86400.0f;
            } else if (!realEcDate && eclipseCooldown <= 0.0f && frand() < 0.000006f) {
                spawnSolarEclipse();
                eclipseCooldown = 259200.0f; // 3 full days minimum cooldown
            }
        }
        // Rainy weather: ZERO spontaneous ground animals (animals shelter from rain!)
        if (!rainy) {
            float animalProb = snowy ? 0.005f : (weather == WEATHER_WINDY ? 0.008f : 0.013f);
            if (frand() < animalProb) {
                float ar = frand();
                if (ar < 0.14f)      spawnAnimalFamily();
                else if (ar < 0.22f) spawnAnimalPair();
                else                 spawnGroundAnimal();
            }
        }
        // Seasonal Daytime Insects (ZERO in wet weather or winter!)
        if (!isWetWeather() && activeSeason != SEASON_WINTER && frand() < (weather == WEATHER_CLOUDY ? 0.025f : 0.05f)) {
            spawnInsect();
        }
    }

    // Only auto-clear weather when NOT locked by real-time weather API
    // (Real-world post-rain rainbow physics & rarity are handled directly inside setWeather!)
    if (!weatherLockedByRealApi && weather != WEATHER_CLEAR && frand() < 0.04f) {
        setWeather(WEATHER_CLEAR, false);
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
                    sp.x = W * 0.90f + frand(-58.0f, 36.0f) * S;
                    sp.y = H * 0.52f - frand(8.0f, 58.0f) * S;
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

    // Physics-based branch & roof snow accumulation: snow gradually piles up, weighs down the bough,
    // and ONLY sheds under gravity when load exceeds structural capacity (or a big gust pushes an overloaded bough)!
    float treeAnchorX = W * 0.90f;
    float treeAnchorY = H * 0.56f;
    for (int zi = 0; zi < 6; ++zi) {
        SnowLoadZone& z = snowZones[zi];
        if (weather == WEATHER_SNOW && snowLevel > 0.15f) {
            // Accumulate realistically (~22..35 seconds of snowfall to reach critical gravity overload!)
            float rate = (0.026f + 0.005f * (float)(zi % 3)) * (0.65f + 0.5f * snowLevel);
            z.load = fminf(1.25f, z.load + rate * dt);
        } else if (snowLevel < 0.12f) {
            z.load = fmaxf(0.0f, z.load - dt * 0.08f);
        } else {
            // When not actively snowing, snow settles calmly (gently tracks global snowLevel up to a safe non-falling resting cap!)
            float restingMax = fminf(snowLevel * 0.68f, z.capacity * 0.72f);
            if (z.load < restingMax) z.load = fminf(restingMax, z.load + dt * 0.04f);
            else if (z.load > snowLevel * 0.95f) z.load = fmaxf(snowLevel * 0.95f, z.load - dt * 0.006f);
        }

        // Elastic bough droop under heavy snow weight + damped spring rebound!
        float overloadFrac = constrain((z.load - 0.35f) / fmaxf(0.1f, z.capacity - 0.35f), 0.0f, 1.15f);
        float targetSag = z.isRoof ? 0.0f : (overloadFrac * overloadFrac * 6.2f * S);
        float springAcc = (targetSag - z.sag) * 42.0f - z.sagVel * 7.5f;
        z.sagVel += springAcc * dt;
        z.sag    += z.sagVel * dt;

        // Subtle warning snow grains trickle off right before a bough gives way (>84% capacity)!
        if (!z.isRoof && z.load > z.capacity * 0.84f && z.load < z.capacity &&
            frand() < 1.2f * dt && seasonalParticles.size() < 46) {
            SeasonalParticle w;
            w.kind = PARTICLE_SNOW_DUST;
            w.x = treeAnchorX + z.offX * 1.55f * S + frand(-8.0f, 8.0f) * S;
            w.y = treeAnchorY + z.offY * 1.55f * S + z.sag;
            w.groundY = (float)treeBaseY + frand(-2.0f, 3.0f) * S;
            w.vx = frand(-6.0f, 4.0f) * S;
            w.vy = frand(8.0f, 18.0f) * S;
            w.phase = frand(0, 6.283f);
            w.rotSpeed = 2.0f;
            w.size = frand(1.1f, 1.9f) * S;
            w.life = 0.0f;
            w.maxLife = 1.6f;
            seasonalParticles.push_back(w);
        }

        // Gravity overload! Heavy snow clump finally breaks free & drops, bough springs back up!
        float effectiveLoad = z.load + fmaxf(0.0f, currentWindSpeed - 1.1f) * 0.08f;
        if (effectiveLoad >= z.capacity && snowLevel > 0.22f && seasonalParticles.size() < 48) {
            float sx, sy, gndY;
            if (z.isRoof) {
                sx = house.x + z.offX * house.scale + frand(-6.0f, 6.0f) * S;
                sy = house.y + z.offY * house.scale;
                gndY = house.y + frand(-1.0f, 3.5f) * S;
            } else {
                sx = treeAnchorX + z.offX * 1.55f * S + frand(-8.0f, 8.0f) * S;
                sy = treeAnchorY + z.offY * 1.55f * S + z.sag;
                gndY = (float)treeBaseY + frand(-3.0f, 4.0f) * S;
            }

            // Heavy gravity-shed snow clump!
            SeasonalParticle clump;
            clump.kind = PARTICLE_SNOW_CLUMP;
            clump.x = sx;
            clump.y = sy;
            clump.groundY = gndY;
            clump.vx = frand(-6.0f, 3.0f) * S - currentWindSpeed * 5.0f * S;
            clump.vy = frand(8.0f, 20.0f) * S;
            clump.phase = frand(0, 6.283f);
            clump.rotSpeed = frand(2.0f, 4.5f);
            clump.size = frand(3.4f, 5.2f) * S; // Bigger, weightier clump since it truly accumulated!
            clump.life = 0.0f;
            clump.maxLife = 3.5f;
            seasonalParticles.push_back(clump);

            // Trailing powder burst from the breaking snow pillow!
            int dustCnt = 3 + (int)(esp_random() % 3);
            for (int k = 0; k < dustCnt; ++k) {
                SeasonalParticle d;
                d.kind = PARTICLE_SNOW_DUST;
                d.x = sx + frand(-7.0f, 7.0f) * S;
                d.y = sy + frand(-3.0f, 4.0f) * S;
                d.groundY = gndY + frand(-2.0f, 3.0f) * S;
                d.vx = frand(-14.0f, 6.0f) * S - currentWindSpeed * 8.0f * S;
                d.vy = frand(10.0f, 24.0f) * S;
                d.phase = frand(0, 6.283f);
                d.rotSpeed = frand(1.5f, 3.5f);
                d.size = frand(1.3f, 2.5f) * S;
                d.life = 0.0f;
                d.maxLife = frand(1.2f, 2.2f);
                seasonalParticles.push_back(d);
            }

            // Relieve weight & spring the bough elastically back upward!
            z.load = frand(0.16f, 0.28f);
            z.capacity = frand(0.84f, 0.98f);
            if (!z.isRoof) z.sagVel = -34.0f * S;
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
        } else if (sp.kind == PARTICLE_WATER_DROP) {
            // Sparkling water droplets flicked off an umbrella at the doorway!
            sp.vy += 240.0f * S * dt;
            sp.x += sp.vx * dt;
            sp.y += sp.vy * dt;
            float landY = (sp.groundY > 10.0f) ? sp.groundY : (house.y + 3.0f * S);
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
    bool rainy = isRainyWeather();
    // Authentic Sleep Schedule: lights turn OFF completely between 22:00 and 05:30 so the family truly sleeps (unless hosting visitors/events)!
    bool isSleepingTime = (hF >= 22.0f || hF < 5.5f) && !house.christmasMorningActive && !carEvent.visitorInside;
    bool isMealtime = (hF >= 7.0f && hF < 8.0f) || (hF >= 12.0f && hF < 13.0f) || (hF >= 18.5f && hF < 19.75f);

    if (isSleepingTime && !santa.santaInHouse && house.residents.empty() && !house.tvPowerOn && house.tvRemoteState == 0) {
        house.isLightsOn = false;
        house.silhouetteTimer = 0.0f;
        house.upstairsSilTimer = 0.0f;
    } else {
        bool autoLights = (hF >= (sunsetHour - 0.65f) && hF < 22.0f) || (hF >= 5.5f && hF < (sunriseHour + 1.0f));
        house.isLightsOn = autoLights || (house.silhouetteTimer > 0.0f) || rainy || carEvent.visitorInside ||
                           (weather == WEATHER_SNOW) || isMealtime || house.christmasMorningActive || santa.santaInHouse;
        if (carEvent.visitorInside) {
            house.silhouetteTimer = fmaxf(house.silhouetteTimer, 6.0f);
            if (house.silhouetteType == 0) house.silhouetteType = 1;
        }
    }

    if (house.christmasMorningActive) {
        house.christmasMorningTime += dt;
    }

    bool hasFireworks = !fireworkDisplays.empty() || !fireworks.empty();
    bool canSpawn = (!isNight || hasFireworks) && !isSleepingTime && !isMealtime && !isSevereWeather() && !santa.active;
    // Signature 6:30 AM daily morning Radio Taiso (6:25 - 6:45 AM, once per day on calm dry mornings!)
    if (!isSevereWeather() && !isWetWeather() && !santa.active && house.residents.empty() &&
        hF >= 6.41f && hF <= 6.75f && house.lastMorningTaisoDay != curDay) {
        house.lastMorningTaisoDay = curDay;
        spawnFamilyRadioTaiso();
    } else if (canSpawn && house.residents.empty()) {
        // Realistic unhurried outing cadence (~every 3-5 min sunny, ~rarely in rain except occasional puddle play!)
        float outProb = rainy ? ((weather == WEATHER_DRIZZLE && puddleLevel > 0.35f) ? 0.0012f : 0.00025f)
                      : ((weather == WEATHER_SNOW) ? 0.0018f : ((weather == WEATHER_WINDY) ? 0.0024f : 0.0042f));
        if (frand() < outProb * dt) {
            spawnRandomResidents();
        }
    }
    // Cozy visible family activity inside 1F/2F windows when awake (NEVER during sleep 22:00..05:30!)
    bool wantIndoorSilhouette = !isSleepingTime && (isNight || rainy || weather == WEATHER_SNOW || isMealtime) &&
                                house.isLightsOn && !house.christmasMorningActive && !santa.santaInHouse;
    if (isMealtime && !isSleepingTime) {
        house.silhouetteType = 1; // Everyone gathers in 1F Left dining room for breakfast/lunch/dinner!
        house.silhouetteTimer = fmaxf(house.silhouetteTimer, 5.0f);
        house.upstairsSilTimer = 0.0f;
    } else if (wantIndoorSilhouette && house.silhouetteTimer <= 0.0f && frand() < (rainy ? 0.042f : 0.018f) * dt) {
        house.silhouetteType = (uint8_t)((esp_random() % 3) + 1);
        house.silhouetteTimer = frand(10.0f, 22.0f);
        house.sil1FActivityL = (uint8_t)(esp_random() % 2);
        house.sil1FActivityR = (uint8_t)(esp_random() % 3);
    }
    if (house.silhouetteTimer > 0.0f && !isMealtime) {
        house.silhouetteTimer = fmaxf(0.0f, house.silhouetteTimer - dt);
    }
    if (!isMealtime && wantIndoorSilhouette && house.upstairsSilTimer <= 0.0f && frand() < (rainy ? 0.030f : 0.014f) * dt) {
        house.upstairsSilType = (uint8_t)((esp_random() % 3) + 1);
        house.upstairsSilTimer = frand(10.0f, 20.0f);
        house.sil2FActivityL = (uint8_t)(esp_random() % 2);
        house.sil2FActivityR = (uint8_t)(esp_random() % 2);
    }
    if (house.upstairsSilTimer > 0.0f) {
        house.upstairsSilTimer = fmaxf(0.0f, house.upstairsSilTimer - dt);
    }
    if (house.doorKnockWindow > 0.0f) {
        house.doorKnockWindow = fmaxf(0.0f, house.doorKnockWindow - dt);
        if (house.doorKnockWindow <= 0.0f) house.doorKnockCount = 0;
    }
    if (house.doorKnockFxTimer > 0.0f) {
        house.doorKnockFxTimer = fmaxf(0.0f, house.doorKnockFxTimer - dt);
    }

    // Automatic Privacy Curtain Schedule (closes smoothly ~15m after real sunset; opens smoothly in morning at max(6:00, sunrise)!)
    if (house.curtainDebugMode >= 0) {
        house.curtainTarget = (house.curtainDebugMode == 1) ? 1.0f : 0.0f;
    } else if (house.christmasMorningActive || (fishing.active && fishing.stage == 12)) {
        house.curtainTarget = 0.0f; // Open on Christmas morning & indoor fishing celebration so family joy is clearly visible!
    } else {
        float closeH = constrain(sunsetHour + 0.25f, 16.5f, 20.5f);
        float openH  = constrain(fmaxf(6.0f, sunriseHour - 0.15f), 5.5f, 7.5f);
        bool wantClosed = (hF >= closeH || hF < openH);
        house.curtainTarget = wantClosed ? 1.0f : 0.0f;
    }
    if (fabsf(house.curtainCloseAmt - house.curtainTarget) > 0.002f) {
        float cStep = dt * 0.42f; // Smooth ~2.4s animated curtain pull by resident!
        if (house.curtainCloseAmt < house.curtainTarget) house.curtainCloseAmt = fminf(house.curtainTarget, house.curtainCloseAmt + cStep);
        else                                             house.curtainCloseAmt = fmaxf(house.curtainTarget, house.curtainCloseAmt - cStep);
    }

    // 2nd-floor Sunny Futon & Laundry Drying Event (hangs out on sunny mornings, dries in sun, brings inside when dry or if rain starts!)
    bool isSunnyDry = (weather == WEATHER_CLEAR || weather == WEATHER_PARTLY_CLOUDY) && !isNight;
    if (house.laundryState == 0 && isSunnyDry && !house.balconyActive && !santa.active &&
        hF >= 8.25f && hF <= 12.0f && house.lastLaundryDay != curDay) {
        if (frand() < 0.015f * dt) {
            house.lastLaundryDay = curDay;
            triggerBalconyLaundry();
        }
    } else if (house.laundryState == 2) {
        // Drying warmly in the sunshine! Bring inside once dry, near dusk (>15:30), or immediately if rain/snow starts!
        house.laundryDryTimer -= dt;
        bool needBringIn = (house.laundryDryTimer <= 0.0f) || isRainyWeather() || (weather == WEATHER_SNOW) ||
                           isSevereWeather() || (hF >= 15.6f) || isNight;
        if (needBringIn && !house.balconyActive) {
            bool momOut = false, dadOut = false;
            for (const auto& r : house.residents) {
                if (!r.alive) continue;
                if (r.style == STYLE_MOM) momOut = true;
                if (r.style == STYLE_DAD) dadOut = true;
            }
            if (!(momOut && dadOut)) {
                house.laundryState = 3; // Adult goes out to bring the dry futon & laundry inside!
                house.laundryProgress = 1.0f;
                house.balconyActive = true;
                house.balconyPhase = 0;
                house.balconyDoorOpen = 0.0f;
                house.balconyX = 0.0f;
                house.balconyTargetX = -24.0f;
                house.balconyStyle = momOut ? STYLE_DAD : STYLE_MOM;
                house.balconyActivity = 5; // Gathering dry futon & laundry inside!
                house.balconyTimer = 4.2f;
                house.balconyAnimT = 0.0f;
            }
        }
    }

    // 2nd-floor Balcony Visitor State Machine (steps out through 2F glass door onto full-width balcony!)
    if (!house.balconyActive && !rainy && !isSevereWeather() && !santa.active &&
        (hF >= 6.0f && hF <= 22.5f)) {
        float balProb = (hasFireworks || (hF >= 17.0f && hF <= 19.0f) || (hF >= 6.0f && hF <= 8.5f)) ? 0.0028f : 0.0010f;
        if (frand() < balProb * dt) {
            spawnBalconyVisit();
        }
    }
    if (house.balconyActive) {
        house.balconyAnimT += dt;
        if ((rainy || isSevereWeather()) && house.balconyActivity != 5) {
            // Hurry back inside if rain starts (unless currently rushing to gather laundry!)
            if (house.balconyPhase < 3) house.balconyPhase = 3;
        }
        switch (house.balconyPhase) {
            case 0: // Wait for family member to smoothly walk out of their bedroom window before sliding 2F door open!
                if (house.indoor[(int)house.balconyStyle % 3].curRoom == 0) {
                    house.balconyDoorOpen = fminf(1.0f, house.balconyDoorOpen + dt * 2.2f);
                    if (house.balconyDoorOpen >= 0.95f) house.balconyPhase = 1;
                }
                break;
            case 1: { // Walk along 2F balcony to scenic spot!
                float diff = house.balconyTargetX - house.balconyX;
                float step = (house.balconyActivity == 5 ? 24.0f : 16.0f) * dt;
                if (fabsf(diff) <= step) { house.balconyX = house.balconyTargetX; house.balconyPhase = 2; }
                else house.balconyX += (diff > 0.0f ? step : -step);
                break;
            }
            case 2: // Enjoy the view / hang out laundry / gather dry laundry!
                house.balconyTimer -= dt;
                if (house.balconyActivity == 4 && house.laundryState == 1) {
                    // Walk smoothly across balcony hanging futon & clothes!
                    house.laundryProgress = fminf(1.0f, house.laundryProgress + dt * 0.22f);
                    house.balconyX = -24.0f + house.laundryProgress * 48.0f;
                    if (house.laundryProgress >= 1.0f) {
                        house.laundryState = 2; // Now drying warmly in the sun!
                        house.balconyPhase = 3;
                    }
                } else if (house.balconyActivity == 5 && house.laundryState == 3) {
                    // Gather dry futon & clothes back indoors!
                    house.laundryProgress = fmaxf(0.0f, house.laundryProgress - dt * 0.28f);
                    house.balconyX = -24.0f + (1.0f - house.laundryProgress) * 48.0f;
                    if (house.laundryProgress <= 0.01f) {
                        house.laundryProgress = 0.0f;
                        house.laundryState = 0; // All neatly brought inside!
                        house.balconyPhase = 3;
                    }
                } else if (house.balconyTimer <= 0.0f) {
                    house.balconyPhase = 3;
                }
                break;
            case 3: { // Walk back to 2F sliding door
                float diff = 0.0f - house.balconyX;
                float step = (house.balconyActivity == 5 ? 24.0f : 16.0f) * dt;
                if (fabsf(diff) <= step) { house.balconyX = 0.0f; house.balconyPhase = 4; }
                else house.balconyX += (diff > 0.0f ? step : -step);
                break;
            }
            case 4: // Step inside & slide door closed -> walk naturally down hallway back to bedroom!
                house.balconyDoorOpen = fmaxf(0.0f, house.balconyDoorOpen - dt * 2.2f);
                if (house.balconyDoorOpen <= 0.02f) {
                    house.balconyDoorOpen = 0.0f;
                    house.balconyActive = false;
                    int bm = (int)house.balconyStyle % 3;
                    house.indoor[bm].curRoom = 0;
                    house.indoor[bm].travelTimer = frand(1.8f, 2.8f);
                }
                break;
        }
    }

    // Smooth Per-Member Indoor Walker (ZERO teleportation between front door, hallway, stairs, 1F & 2F rooms!)
    {
        bool isSleepingNow = isFamilyAwayByCar() || ((hF >= 22.0f || hF < 5.5f) && !house.christmasMorningActive && !santa.santaInHouse && house.residents.empty() && !carEvent.visitorInside);
        bool isMealNow = !isSleepingNow && ((hF >= 7.0f && hF < 8.0f) ||
                                            (hF >= 12.0f && hF < 13.0f) ||
                                            (hF >= 18.5f && hF < 19.75f));
        auto hallwayEdge = [](int8_t room) -> float {
            // Front door & central stairs sit on the RIGHT edge of Left windows (1,3) and LEFT edge of Right windows (2,4)!
            return (room == 1 || room == 3) ? 1.05f : -0.05f;
        };

        int tvViewerIdx = -1;
        for (int m = 0; m < 3; ++m) {
            if (house.indoor[m].curRoom == 2 && !house.indoor[m].isWalking) { tvViewerIdx = m; break; }
        }
        bool tvWantsOffBeforeLeave = false;

        for (int m = 0; m < 3; ++m) {
            auto& im = house.indoor[m];
            bool outOrExiting = false;
            for (const auto& res : house.residents) {
                if (res.alive && ((int)res.style % 3) == m) { outOrExiting = true; break; }
            }
            bool onBalcony = house.balconyActive && (((int)house.balconyStyle % 3) == m);

            int8_t wantRoom = 0;
            float wantX = 0.50f;
            if (!outOrExiting && !onBalcony && !isSleepingNow) {
                if (isMealNow) {
                    wantRoom = 1;
                    wantX = (m == STYLE_DAD) ? 0.22f : ((m == STYLE_CHILD) ? 0.50f : 0.78f);
                } else if (carEvent.visitorInside && (m == STYLE_MOM || m == STYLE_DAD)) {
                    // Mom & Dad welcome visitors in 1F Left living/dining room!
                    wantRoom = 1;
                    wantX = (m == STYLE_MOM) ? 0.22f : 0.42f;
                } else if (m == STYLE_MOM) {
                    wantRoom = (house.silhouetteType == 2) ? 2 : 1;
                    wantX = (wantRoom == 2) ? 0.33f : 0.36f;
                } else if (m == STYLE_DAD) {
                    wantRoom = (house.upstairsSilType == 2 || house.upstairsSilType == 3) ? 4 : 2;
                    wantX = (wantRoom == 2) ? 0.19f : 0.52f;
                } else {
                    wantRoom = (house.upstairsSilType == 1 || house.upstairsSilType == 3) ? 3 : 1;
                    wantX = (wantRoom == 3) ? 0.50f : 0.70f;
                }
            }
            // If the viewer on the sofa is about to leave Room 2 (or go to sleep) while TV is ON,
            // hold them on the sofa for 1.25s so they physically point the TV remote to turn the TV OFF first!
            if (im.curRoom == 2 && m == tvViewerIdx && wantRoom != 2 && (house.tvPowerOn || house.tvRemoteState != 0)) {
                wantRoom = 2;
                wantX = 0.24f;
                if (house.tvPowerOn && house.tvRemoteState == 0) {
                    tvWantsOffBeforeLeave = true;
                }
            }

            if (im.curRoom != 0) {
                if (wantRoom != im.curRoom) {
                    // Smoothly walk across the window toward the hallway/door side before leaving the room!
                    float edge = hallwayEdge(im.curRoom);
                    float diff = edge - im.roomX;
                    float step = 0.58f * dt;
                    im.faceDir = (diff >= 0.0f) ? 1.0f : -1.0f;
                    im.isWalking = true;
                    im.walkAnim += dt * 8.5f;
                    if (fabsf(diff) <= step) {
                        int8_t prevRoom = im.curRoom;
                        im.curRoom = 0;
                        im.isWalking = false;
                        if (wantRoom != 0) {
                            bool changeFloor = ((prevRoom <= 2) != (wantRoom <= 2));
                            im.travelTimer = changeFloor ? frand(3.6f, 4.8f) : frand(2.0f, 2.8f);
                        } else {
                            im.travelTimer = 0.0f;
                        }
                    } else {
                        im.roomX += (diff > 0.0f ? step : -step);
                    }
                } else {
                    // Smoothly walk to target spot inside current room
                    float diff = wantX - im.roomX;
                    float step = 0.48f * dt;
                    if (fabsf(diff) <= step) {
                        im.roomX = wantX;
                        im.isWalking = false;
                    } else {
                        im.roomX += (diff > 0.0f ? step : -step);
                        im.faceDir = (diff > 0.0f) ? 1.0f : -1.0f;
                        im.isWalking = true;
                        im.walkAnim += dt * 8.0f;
                    }
                }
            } else {
                // Currently outside, on balcony, or walking through hallway/stairs!
                im.isWalking = false;
                if (wantRoom != 0) {
                    if (im.travelTimer > 0.0f) {
                        im.travelTimer = fmaxf(0.0f, im.travelTimer - dt);
                    } else {
                        // Enter target room smoothly FROM the hallway edge (never pop in center of window!)
                        im.curRoom = wantRoom;
                        im.roomX = hallwayEdge(wantRoom);
                        im.faceDir = (wantX >= im.roomX) ? 1.0f : -1.0f;
                        im.isWalking = true;
                    }
                } else {
                    im.travelTimer = 0.0f;
                }
            }
        }

        // Physical Living-Room TV Remote Control State Machine (human aims remote to turn TV ON / switch channel / turn TV OFF!)
        if (house.tvPowerOn) house.tvBroadcastTime += dt;
        int curTvViewer = -1;
        for (int m = 0; m < 3; ++m) {
            if (house.indoor[m].curRoom == 2 && !house.indoor[m].isWalking) { curTvViewer = m; break; }
        }
        if (curTvViewer >= 0) {
            if (tvWantsOffBeforeLeave && house.tvPowerOn && house.tvRemoteState == 0) {
                house.tvRemoteState = 2; // Physically point remote to turn TV OFF before leaving room!
                house.tvRemoteTimer = 0.0f;
            }
            if (house.tvRemoteState != 0) {
                float prevT = house.tvRemoteTimer;
                house.tvRemoteTimer += dt;
                if (prevT < 0.58f && house.tvRemoteTimer >= 0.58f) {
                    if (house.tvRemoteState == 1) {
                        house.tvPowerOn = true;
                        house.tvChannel = (uint8_t)(esp_random() % 4);
                        house.tvIdleTimer = frand(14.0f, 24.0f);
                    } else if (house.tvRemoteState == 2) {
                        house.tvPowerOn = false;
                        house.tvIdleTimer = frand(12.0f, 20.0f);
                    } else if (house.tvRemoteState == 3) {
                        house.tvChannel = (uint8_t)((house.tvChannel + 1) % 4);
                        house.tvIdleTimer = frand(14.0f, 24.0f);
                    }
                }
                if (house.tvRemoteTimer >= 1.25f) {
                    house.tvRemoteState = 0;
                    house.tvRemoteTimer = 0.0f;
                }
            } else {
                if (!house.tvPowerOn) {
                    if (house.tvDebugForceOff) {
                        house.tvIdleTimer -= dt;
                        if (house.tvIdleTimer <= 0.0f) {
                            house.tvDebugForceOff = false;
                            house.tvIdleTimer = 0.0f;
                        }
                    } else if (!isSleepingNow) {
                        house.tvIdleTimer += dt;
                        if (house.tvIdleTimer >= 1.8f) {
                            house.tvRemoteState = 1; // Human raises remote & turns TV ON!
                            house.tvRemoteTimer = 0.0f;
                            house.tvIdleTimer = 0.0f;
                        }
                    }
                } else {
                    house.tvIdleTimer -= dt;
                    if (house.tvIdleTimer <= 0.0f) {
                        if (frand() < 0.65f) {
                            house.tvRemoteState = 3; // Click remote to switch TV channel!
                        } else {
                            house.tvRemoteState = 2; // Click remote to turn TV OFF for a quiet break!
                            house.tvDebugForceOff = true;
                        }
                        house.tvRemoteTimer = 0.0f;
                    }
                }
            }
        } else {
            // Nobody in Room 2: cancel any mid-air remote animation (if nobody left to hold it) & ensure TV is OFF
            if (house.tvRemoteState != 0) {
                house.tvRemoteState = 0;
                house.tvRemoteTimer = 0.0f;
            }
            if (isSleepingNow || isFamilyAwayByCar()) {
                house.tvPowerOn = false;
            }
        }
    }

    // Smooth centralized door open/close control (opens for residents, pet cat entering/exiting, AND car visitors/family!)
    bool wantDoorOpen = false;
    for (const auto& r : house.residents) {
        if (!r.alive) continue;
        if ((r.state == 0 && r.exitDelay <= 0.35f) || r.state == 1 || r.state == 6 || r.state == 7 ||
            (r.action == RES_ACT_CAT_DOOR && r.state >= 1 && r.state <= 7)) {
            wantDoorOpen = true;
            break;
        }
    }
    // Pet cats CANNOT open human doors on their own! Only hold an ALREADY-open door briefly so it doesn't shut on the cat's tail while crossing the threshold.
    if (petCat.state == 9 && house.doorOpen > 0.35f) {
        wantDoorOpen = true;
    }
    // Car visitors / family stepping through front door (stays open until the LAST person has stepped inside/outside!)
    bool anyCarWalkerAtDoor = false;
    if (carEvent.mode == 6 && carEvent.subPhase == 2) {
        for (int v = 0; v < 3; ++v) {
            if (carEvent.visitorVisible[v] && carEvent.visitorX[v] > house.x - 24.0f * S) {
                anyCarWalkerAtDoor = true;
                break;
            }
        }
    }
    if ((carEvent.mode == 1 && carEvent.subPhase == 3 && carEvent.subTimer >= 0.60f) ||
        (carEvent.mode == 3 && carEvent.subPhase == 0) ||
        (carEvent.mode == 4 && carEvent.subPhase == 0) ||
        (fishing.active && fishing.celebrateMode == 0 && fishing.stage == 10) ||
        anyCarWalkerAtDoor) {
        wantDoorOpen = true;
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
            case 0: // Walk to entrance first (exitDelay counts down while walking out of window!), then open door & exit!
                r.isVisible = false;
                if (r.exitDelay > 0.0f) {
                    r.exitDelay = fmaxf(0.0f, r.exitDelay - dt);
                } else if (house.doorOpen >= 0.85f) {
                    r.isVisible = true;
                    r.state = 1;
                    if (wetNow && !r.umbrellaOpenedSfx) {
                        r.umbrellaOpenedSfx = true;
                        bool handsBusy = (r.action == RES_ACT_ROPE_TURN_L || r.action == RES_ACT_ROPE_TURN_R ||
                                          r.action == RES_ACT_ROPE_JUMP || r.action == RES_ACT_TAG_PLAY ||
                                          r.action == RES_ACT_BUILD_SNOWMAN || r.action == RES_ACT_RADIO_TAISO ||
                                          r.action == RES_ACT_CAT_DOOR);
                        bool shouldPlayUmb = !handsBusy && (r.role != ROLE_LEADER);
                        if (shouldPlayUmb && sound) sound->triggerSfx(SFX_UMBRELLA_OPEN, 0.80f);
                    }
                }
                break;

            case 1: // Step out through doorway smoothly from the EXACT room side (Left room -> step right out of left doorway; Right room -> step left!)
                r.isVisible = true;
                if (wetNow) r.umbOpenAmt = fminf(1.0f, r.umbOpenAmt + dt * 2.4f);
                if (r.insideX < r.doorStepX) {
                    r.facingLeft = false;
                    r.x += 26.0f * S * dt;
                    if (r.x >= r.doorStepX) {
                        r.x = r.doorStepX;
                        r.umbOpenAmt = 1.0f;
                        r.umbPhase = 0;
                        r.state = 3;
                    }
                } else {
                    r.facingLeft = true;
                    r.x -= 28.0f * S * dt;
                    if (r.x <= r.doorStepX) {
                        r.x = r.doorStepX;
                        r.umbOpenAmt = 1.0f;
                        r.umbPhase = 0;
                        r.state = 3;
                    }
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
                    r.y += (partner->y - r.y) * fminf(1.0f, dt * 4.2f);
                    r.facingLeft = partner->facingLeft;
                    if (partner->state >= 4 && fabsf(r.x - desiredX) < 4.0f) {
                        r.y = r.baseY;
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
                    // Smooth constant-slope diagonal walk from porch (house.y) to lawn/pond (r.baseY) — physically steering around parked cars!
                    float desiredY = r.baseY;
                    auto steerAroundCar = [&](float obsX, float obsY) {
                        if (fabsf(r.x - obsX) < 56.0f * S) {
                            // Never cut straight through a parked car's chassis: pass cleanly in front or behind!
                            if (desiredY > obsY - 7.5f * S && desiredY < obsY + 8.0f * S) {
                                desiredY = (r.baseY >= obsY) ? (obsY + 9.5f * S) : (obsY - 9.0f * S);
                            }
                            if (r.y > obsY - 6.5f * S && r.y < obsY + 6.5f * S) {
                                desiredY = (r.baseY >= obsY) ? (obsY + 9.5f * S) : (obsY - 9.0f * S);
                            }
                        }
                    };
                    if (carEvent.familyCarParked && carEvent.mode != 4 && carEvent.mode != 5 && carEvent.mode != 6) {
                        steerAroundCar(W * 0.568f, house.y + 20.0f * S);
                    }
                    if (carEvent.mode >= 1 && carEvent.mode <= 3) {
                        steerAroundCar(carEvent.carX, carEvent.carY);
                    }
                    if (fabsf(desiredY - r.y) > 0.25f) {
                        float dxRem = fmaxf(14.0f * S, fabsf(r.targetX - r.x));
                        float vy = (desiredY - r.y) * fmaxf((walkSpd * S) / dxRem, 1.8f);
                        float stepY = constrain(vy * dt, -34.0f * S * dt, 34.0f * S * dt);
                        if (fabsf(desiredY - r.y) <= fabsf(stepY)) r.y = desiredY;
                        else r.y += stepY;
                    }
                    r.facingLeft = (dir < 0.0f);
                    if (fabsf(r.x - r.targetX) < 2.2f) {
                        r.x = r.targetX;
                        r.y = r.baseY;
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
                        } else if (r.action == RES_ACT_PUDDLE_SPLASH) {
                            r.timer = 9.5f;  // joyful rain-boot puddle splashing!
                            r.splashTimer = 0.2f;
                        } else if (r.action == RES_ACT_VALENTINE) {
                            r.timer = 8.5f;
                            r.loveTimer = 0.55f;
                        } else if (r.action == RES_ACT_HANAMI) {
                            r.timer = 14.0f;
                        } else if (r.action == RES_ACT_OTSUKIMI) {
                            r.timer = 20.0f;
                        } else if (r.action == RES_ACT_FISHING) {
                            r.timer = 70.0f;
                        } else if (r.action == RES_ACT_STONE_SKIP) {
                            r.timer = 45.0f;
                        } else if (r.action == RES_ACT_DUCK_PRANK) {
                            r.timer = 38.0f;
                        } else if (r.action == RES_ACT_POND_WATCH) {
                            r.timer = 13.0f;
                        } else if (r.action == RES_ACT_DOG_WALK) {
                            r.timer = 4.5f;
                        } else if (r.action == RES_ACT_FRISBEE) {
                            r.timer = 30.0f;
                        } else if (r.action == RES_ACT_DOG_TRICKS) {
                            r.timer = 24.0f;
                        } else if (r.action == RES_ACT_DECOR_TASK) {
                            r.timer = 4.8f;
                        } else if (r.action == RES_ACT_CAT_DOOR) {
                            r.timer = 8.5f;
                            r.loveTimer = 0.25f;
                        } else if (r.action == RES_ACT_FEEDING || r.action == RES_ACT_BUG_CATCH) {
                            r.timer = 45.0f;
                        } else {
                            r.timer = hasFireworks ? frand(5.0f, 10.0f) : frand(1.8f, 3.8f);
                        }
                    }
                }
                break;

            case 4: // Pause / jump / kiss / jump-rope / tag / puddle splash / seasonal events / petting!
                if (r.petTimer > 0.0f) {
                    // Gently crouching & petting ("なでなで") a friendly meadow animal!
                    r.petTimer -= dt;
                    r.y = r.baseY;
                    r.timer = fmaxf(r.timer, 0.6f);
                } else if (r.action == RES_ACT_PUDDLE_SPLASH) {
                    // Child in yellow rain boots jumping "チャポン・チャポン!" in the rain puddle!
                    float hopCyc = sinf(r.animCycle * 1.15f);
                    float hop = fmaxf(0.0f, hopCyc);
                    r.y = r.baseY - hop * 9.5f * r.scale;
                    r.facingLeft = (sinf(r.animCycle * 0.25f) > 0.0f);
                    r.splashTimer -= dt;
                    if (hop < 0.08f && r.splashTimer <= 0.0f) {
                        r.splashTimer = 0.55f;
                        puddles[0].rippleT = 1.0f;
                        if (sound) sound->triggerSfx(SFX_PUDDLE_SPLASH, 0.82f);
                        for (int dk = 0; dk < 7 && seasonalParticles.size() < 56; ++dk) {
                            SeasonalParticle drop;
                            drop.kind = PARTICLE_WATER_DROP;
                            drop.x = r.x + frand(-4.0f, 4.0f) * S;
                            drop.y = r.baseY - 1.5f * S;
                            drop.groundY = r.baseY + frand(1.0f, 3.5f) * S;
                            drop.vx = frand(-56.0f, 56.0f) * S;
                            drop.vy = frand(-72.0f, -34.0f) * S;
                            drop.phase = 0.0f; drop.rotSpeed = 0.0f;
                            drop.size = frand(1.6f, 2.5f) * S;
                            drop.life = 0.0f; drop.maxLife = 0.72f;
                            seasonalParticles.push_back(drop);
                        }
                    }
                } else if (r.action == RES_ACT_VALENTINE) {
                    // Valentine's Day: Mom shyly hands chocolate box to Dad, hearts float up!
                    r.facingLeft = (r.style == STYLE_DAD);
                    r.y = r.baseY;
                    if (r.timer < 5.2f && !r.chocoGiven) {
                        r.chocoGiven = true;
                        if (r.style == STYLE_MOM && sound) sound->triggerSfx(SFX_TAG_POP, 0.70f);
                    }
                    if (r.style == STYLE_MOM && r.chocoGiven) {
                        r.loveTimer -= dt;
                        if (r.loveTimer <= 0.0f) {
                            r.loveTimer = 0.85f;
                            float midX = partner ? (r.x + partner->x) * 0.5f : (r.x + 8.0f * S);
                            LoveEffectEnt lv;
                            lv.x = midX + frand(-5.0f, 5.0f) * S;
                            lv.y = r.y - 23.0f * r.scale;
                            lv.age = 0.0f; lv.maxAge = 2.4f;
                            lv.baseScale = frand(0.75f, 1.05f);
                            lv.swayPhase = frand(0.0f, 6.283f);
                            lv.alive = true;
                            loveEffects.push_back(lv);
                        }
                    }
                } else if (r.action == RES_ACT_HANAMI || r.action == RES_ACT_OTSUKIMI) {
                    // Hanami / Otsukimi: sitting cozily on viewing mat gazing up & enjoying sakura/moon & dango!
                    r.facingLeft = (r.style == STYLE_DAD);
                    r.y = r.baseY + 4.0f * r.scale;
                } else if (r.action == RES_ACT_POND_WATCH) {
                    // Resident admiring pond ducks, koi, turtle & swimming swans with warm hearts!
                    r.facingLeft = true;
                    r.y = r.baseY;
                    r.loveTimer -= dt;
                    if (r.loveTimer <= 0.0f && loveEffects.size() < 20) {
                        r.loveTimer = 2.4f;
                        LoveEffectEnt lv;
                        lv.x = r.x - 4.0f * S; lv.y = r.y - 26.0f * r.scale;
                        lv.age = 0.0f; lv.maxAge = 2.0f; lv.baseScale = 0.62f; lv.swayPhase = frand(0, 6.283f); lv.alive = true;
                        loveEffects.push_back(lv);
                    }
                } else if (r.action == RES_ACT_CAT_DOOR) {
                    // Kindly holding the front door open, leaning down & beckoning warmly for the pet cat!
                    r.facingLeft = true;
                    r.y = r.baseY;
                    r.loveTimer -= dt;
                    if (r.loveTimer <= 0.0f && loveEffects.size() < 20) {
                        r.loveTimer = 2.1f;
                        LoveEffectEnt lv;
                        lv.x = r.x - 5.0f * S; lv.y = r.y - 24.0f * r.scale;
                        lv.age = 0.0f; lv.maxAge = 2.0f; lv.baseScale = 0.62f; lv.swayPhase = frand(0, 6.283f); lv.alive = true;
                        loveEffects.push_back(lv);
                    }
                    if (petCat.indoors && petCat.state != 7) {
                        // Cat is safely inside! Pause warmly for 0.65s then step back inside & close the door gently!
                        r.timer = fminf(r.timer, 0.65f);
                    } else if (!petCat.indoors && petCat.state != 8 && petCat.state != 9) {
                        // Cat slipped outside happily -> watch warmly for ~1.1s then step back in & close door!
                        r.timer = fminf(r.timer, 1.10f);
                    }
                } else if (r.action == RES_ACT_JUMP) {
                    // Purposeful playful hop: jumping up to catch/tap floating sparkling soap bubbles ("シャボン玉追いかけジャンプ")!
                    float hop = fmaxf(0.0f, sinf(r.animCycle * 0.85f));
                    r.y = r.baseY - powf(hop, 1.15f) * 11.0f * r.scale;
                } else if (r.action == RES_ACT_EXERCISE) {
                    r.y = r.baseY + fmaxf(0.0f, sinf(r.animCycle * 0.5f)) * 4.0f * r.scale;
                }
                // Context-aware sky reaction: if a plane, helicopter, rainbow, eclipse, shooting star or meteor shower is overhead,
                // strolling residents naturally pause & gaze/point up toward the sky!
                if (r.gazeUpTimer > 0.0f) r.gazeUpTimer = fmaxf(0.0f, r.gazeUpTimer - dt);
                if (r.action == RES_ACT_WALK_L || r.action == RES_ACT_WALK_R) {
                    bool skyWonder = !airplanes.empty() || !helicopters.empty() || rainbow.active ||
                                     eclipse.active || !meteorShowers.empty() || !shootingStars.empty();
                    if (skyWonder) r.gazeUpTimer = fmaxf(r.gazeUpTimer, 2.0f);
                }
                if (r.action == RES_ACT_ROPE_TURN_L) {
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

            case 5: // Walk home side-by-side WITHOUT crossing through partner OR clipping through parked cars!
                r.kissLean = fmaxf(0.0f, r.kissLean - dt * 5.0f);
                {
                    float goalHomeY = house.y;
                    // If still alongside or left of a parked car, stay cleanly in front/behind the car until past its front bumper!
                    if (carEvent.familyCarParked && carEvent.mode != 4 && carEvent.mode != 5 && carEvent.mode != 6) {
                        float famX = W * 0.568f, famY = house.y + 20.0f * S;
                        if (r.x < famX + 52.0f * S && r.y >= famY - 4.0f * S) {
                            goalHomeY = fmaxf(r.y, famY + 9.2f * S);
                        } else if (fabsf(r.x - famX) < 54.0f * S && r.y < famY - 4.0f * S) {
                            goalHomeY = fminf(goalHomeY, famY - 9.0f * S);
                        }
                    }
                    if (fabsf(r.y - goalHomeY) > 0.25f) {
                        float dxRem = fmaxf(14.0f * S, fabsf(r.doorStepX - r.x));
                        float vy = (goalHomeY - r.y) * fmaxf((28.0f * S) / dxRem, 1.8f);
                        float stepY = constrain(vy * dt, -34.0f * S * dt, 34.0f * S * dt);
                        if (fabsf(goalHomeY - r.y) <= fabsf(stepY)) {
                            r.y = goalHomeY;
                            if (goalHomeY == house.y) r.baseY = house.y;
                        } else {
                            r.y += stepY;
                        }
                    } else if (goalHomeY == house.y) {
                        r.baseY = house.y;
                        r.y = house.y;
                    }
                }
                if (r.petTimer > 0.0f) {
                    r.petTimer -= dt;
                    break;
                }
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
                        bool handsBusy = (r.action == RES_ACT_ROPE_TURN_L || r.action == RES_ACT_ROPE_TURN_R ||
                                          r.action == RES_ACT_ROPE_JUMP || r.action == RES_ACT_TAG_PLAY ||
                                          r.action == RES_ACT_BUILD_SNOWMAN || r.action == RES_ACT_RADIO_TAISO ||
                                          r.action == RES_ACT_CAT_DOOR);
                        if (wetNow && !handsBusy && r.role != ROLE_LEADER) {
                            r.state = 8; r.umbPhase = 1; r.umbTimer = 0.0f; r.umbOpenAmt = 1.0f; r.umbStrapProg = 0.0f; r.umbShakeCount = 0;
                        } else {
                            r.state = 6;
                        }
                    }
                } else if (r.role == ROLE_LEADER && partner) {
                    // Leader stays smoothly on the LEFT of Follower while walking back & while Follower folds umbrella!
                    bool partnerEntering = (partner->state == 6 || partner->state == 7);
                    float desiredX = partnerEntering ? r.doorStepX : (partner->x - r.handHoldingDist);
                    float diffR = desiredX - r.x;
                    float dirR = (diffR >= 0.0f) ? 1.0f : -1.0f;
                    r.facingLeft = partnerEntering ? (dirR < 0.0f) : (partner->state == 8 ? false : partner->facingLeft);
                    float step = 30.0f * S * dt;
                    if (fabsf(r.faceDir - (r.facingLeft ? -1.0f : 1.0f)) < 0.45f) {
                        if (fabsf(diffR) <= step) r.x = desiredX;
                        else r.x += (diffR > 0.0f ? step : -step);
                    }
                    if (partnerEntering && fabsf(r.x - r.doorStepX) < 2.5f) {
                        r.x = r.doorStepX;
                        if (r.wantsToWave) { r.state = 10; r.waveTimer = 2.15f; }
                        else               { r.state = 6; }
                    }
                } else {
                    // Disappointed empty-handed fishing return: trudge home slowly & glance back wistfully at the pond once!
                    bool sadFishHome = (r.action == RES_ACT_FISHING && fishing.active && fishing.disappointed);
                    if (sadFishHome && r.style == fishing.leadStyle && !fishing.lookBackDone &&
                        r.x >= (pond.cx + pond.rx + house.x) * 0.5f - 10.0f * S) {
                        fishing.lookBackDone = true;
                        fishing.lookBackTimer = 1.35f;
                    }
                    if (sadFishHome && fishing.lookBackTimer > 0.0f) {
                        // Brief wistful pause looking back toward the pond with a sigh!
                        r.facingLeft = true;
                        break;
                    }
                    float diffR = r.doorStepX - r.x;
                    float dirR = (diffR >= 0.0f) ? 1.0f : -1.0f;
                    r.facingLeft = (dirR < 0.0f);
                    float homeSpd = sadFishHome ? 15.5f : 28.0f;
                    if (fabsf(r.faceDir - dirR) < 0.45f) {
                        r.x += dirR * homeSpd * S * dt;
                    }
                    if (fabsf(r.x - r.doorStepX) < 2.5f) {
                        r.x = r.doorStepX;
                        bool handsBusy = (r.action == RES_ACT_ROPE_TURN_L || r.action == RES_ACT_ROPE_TURN_R ||
                                          r.action == RES_ACT_ROPE_JUMP || r.action == RES_ACT_TAG_PLAY ||
                                          r.action == RES_ACT_BUILD_SNOWMAN || r.action == RES_ACT_RADIO_TAISO ||
                                          r.action == RES_ACT_CAT_DOOR);
                        if (wetNow && !handsBusy && r.role != ROLE_LEADER) {
                            r.state = 8; r.umbPhase = 1; r.umbTimer = 0.0f; r.umbOpenAmt = 1.0f; r.umbStrapProg = 0.0f; r.umbShakeCount = 0;
                        } else if (r.wantsToWave) { r.state = 10; r.waveTimer = 2.15f; }
                        else                      { r.state = 6; }
                    }
                }
                break;

            case 8: // Porch Umbrella Care Routine: Close canopy -> Shake off water droplets -> Wrap strap -> Enter!
                r.y = r.baseY;
                r.facingLeft = true; // Face slightly outward away from doorway while shaking water off!
                r.umbTimer += dt;
                if (r.umbPhase == 1) {
                    // Step 1: Close umbrella canopy smoothly (0.0 -> 0.65s)
                    r.umbOpenAmt = constrain(1.0f - r.umbTimer / 0.65f, 0.0f, 1.0f);
                    if (r.umbTimer >= 0.65f) {
                        r.umbOpenAmt = 0.0f;
                        r.umbPhase = 2;
                        r.umbTimer = 0.0f;
                        r.umbShakePhase = 0.0f;
                        r.umbShakeCount = 0;
                    }
                } else if (r.umbPhase == 2) {
                    // Step 2: Shake closed umbrella 3 brisk times to flick water droplets off! (0.95s)
                    float prevS = sinf(r.umbShakePhase);
                    r.umbShakePhase += dt * 19.5f;
                    float curS = sinf(r.umbShakePhase);
                    // Spawn sparkling water droplets right at each downward flick peak!
                    if (prevS < 0.7f && curS >= 0.7f && r.umbShakeCount < 3) {
                        r.umbShakeCount++;
                        if (sound) sound->triggerSfx(SFX_UMBRELLA_SHAKE, 0.72f);
                        float tipX = r.x - 10.5f * r.scale;
                        float tipY = r.y - 6.5f * r.scale;
                        for (int dk = 0; dk < 5 && seasonalParticles.size() < 56; ++dk) {
                            SeasonalParticle drop;
                            drop.kind = PARTICLE_WATER_DROP;
                            drop.x = tipX + frand(-2.5f, 2.5f) * r.scale;
                            drop.y = tipY + frand(-2.0f, 2.0f) * r.scale;
                            drop.groundY = r.baseY + frand(0.5f, 2.5f) * S;
                            drop.vx = frand(-62.0f, -20.0f) * S;
                            drop.vy = frand(-32.0f, 18.0f) * S;
                            drop.phase = 0.0f;
                            drop.rotSpeed = 0.0f;
                            drop.size = frand(1.3f, 2.2f) * S;
                            drop.life = 0.0f;
                            drop.maxLife = 0.65f;
                            seasonalParticles.push_back(drop);
                        }
                    }
                    if (r.umbTimer >= 0.95f) {
                        r.umbPhase = 3;
                        r.umbTimer = 0.0f;
                        r.umbStrapProg = 0.0f;
                    }
                } else if (r.umbPhase == 3) {
                    // Step 3: Neatly wrap & fasten the strap (留めひも) around the folded umbrella! (0.90s)
                    r.facingLeft = false;
                    r.umbStrapProg = constrain(r.umbTimer / 0.85f, 0.0f, 1.0f);
                    if (r.umbTimer >= 0.95f) {
                        r.umbStrapProg = 1.0f;
                        r.umbPhase = 4;
                        if (r.wantsToWave && r.role == ROLE_NONE) {
                            r.state = 10; r.waveTimer = 1.65f;
                        } else {
                            r.state = 6;
                        }
                    }
                } else {
                    r.state = 6;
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
                r.facingLeft = (r.insideX < r.doorStepX);
                if (house.doorOpen >= 0.85f) r.state = 7;
                break;

            case 7: // Step smoothly back inside toward their EXACT origin room side -> realistic hallway/stair walk!
                {
                    bool goLeftInside = (r.insideX < r.doorStepX);
                    r.facingLeft = goLeftInside;
                    r.x += (goLeftInside ? -24.0f : 24.0f) * S * dt;
                    bool reachedInside = goLeftInside ? (r.x <= r.insideX) : (r.x >= r.insideX);
                    if (reachedInside) {
                        r.isVisible = false;
                        r.alive = false;
                        int rm = (int)r.style % 3;
                        house.indoor[rm].curRoom = 0;
                        // Realistic walking time from entrance hall (2.2-3.0s for 1F, 4.0-5.0s if heading up stairs to 2F!)
                        bool destUpstairs = (rm == STYLE_DAD && (house.upstairsSilType == 2 || house.upstairsSilType == 3)) ||
                                            (rm == STYLE_CHILD && (house.upstairsSilType == 1 || house.upstairsSilType == 3));
                        house.indoor[rm].travelTimer = destUpstairs ? frand(4.0f, 5.2f) : frand(2.2f, 3.2f);
                        if (currentHourFloat >= 5.5f && currentHourFloat < 22.0f) {
                            house.silhouetteTimer = fmaxf(house.silhouetteTimer, 24.0f);
                            house.upstairsSilTimer = fmaxf(house.upstairsSilTimer, 24.0f);
                        }
                    }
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

float NatureScene::computeRealMoonPhase(time_t utcEp) {
    // Jean Meeus (Astronomical Algorithms, Ch. 47) high-accuracy lunar elongation ephemeris (~±15 min accuracy!)
    // Returns 0.0 = New Moon (新月), 0.25 = First Quarter (上弦), 0.5 = Full Moon (満月), 0.75 = Last Quarter (下弦)
    double jd = (double)utcEp / 86400.0 + 2440587.5;
    double T = (jd - 2451545.0) / 36525.0;
    auto deg2rad = [](double deg) {
        double r = fmod(deg, 360.0);
        if (r < 0.0) r += 360.0;
        return r * 0.017453292519943295;
    };
    double Ddeg = 297.8501921 + 445267.1114034 * T - 0.0018819 * T * T;
    double D  = deg2rad(Ddeg);
    double Ms = deg2rad(357.5291092 +  35999.0502909 * T - 0.0001536 * T * T);
    double Mm = deg2rad(134.9633964 + 477198.8675055 * T + 0.0087414 * T * T);
    double dTrue = fmod(Ddeg
                        + 6.289 * sin(Mm) - 2.100 * sin(Ms)
                        + 1.274 * sin(2.0 * D - Mm) + 0.658 * sin(2.0 * D)
                        - 0.214 * sin(2.0 * Mm) - 0.110 * sin(D), 360.0);
    if (dTrue < 0.0) dTrue += 360.0;
    return (float)(dTrue / 360.0);
}

bool NatureScene::isRealFullMoon() const {
    // Within ±24 hours of true astronomical Full Moon (illumination >= 98.8%)
    return fabsf(moonPhase - 0.5f) <= 0.035f;
}

bool NatureScene::isRealNewMoon() const {
    // Within ±24 hours of true astronomical New Moon (illumination <= 1.2%)
    return (moonPhase <= 0.035f || moonPhase >= 0.965f);
}

bool NatureScene::isRealJapanLunarEclipseDate() const {
    // Actual Japan-visible Total Lunar Eclipse dates (2025-2035, local calendar dates)
    int y = curYear, m = curMonth, d = curDay;
    return (y == 2025 && m == 9  && d == 8)  ||
           (y == 2026 && m == 3  && d == 3)  ||
           (y == 2028 && m == 12 && d == 31) ||
           (y == 2029 && m == 1  && d == 1)  ||
           (y == 2029 && m == 6  && d == 26) ||
           (y == 2029 && m == 12 && d == 21) ||
           (y == 2032 && m == 10 && d == 18) ||
           (y == 2033 && m == 4  && d == 14) ||
           (y == 2033 && m == 10 && d == 8);
}

bool NatureScene::isRealJapanSolarEclipseDate() const {
    // Actual Japan-visible Solar Eclipse dates (2025-2035: Hokkaido 2030 annular, Honshu/Tokyo 2035 total!)
    int y = curYear, m = curMonth, d = curDay;
    return (y == 2030 && m == 6 && d == 1) ||
           (y == 2035 && m == 9 && d == 2);
}

void NatureScene::update(float dt, float hourFloat, int month1Based, int dayOfMonth,
                         SeasonType seasonSetting, bool southernHemisphere) {
    currentHourFloat = hourFloat;
    curMonth = month1Based;
    curDay = dayOfMonth;
    isSouthernHem = southernHemisphere;
    activeSeason = (seasonSetting == SEASON_AUTO)
                       ? computeSeasonFromDate(month1Based, southernHemisphere)
                       : seasonSetting;

    // Continuously keep real-world lunar phase & calendar year synced from live RTC/NTP clock (day & night!)
    time_t nowEp = time(nullptr);
    if (nowEp > 1700000000L && nowEp != lastMoonEpoch) {
        lastMoonEpoch = nowEp;
        moonPhase = computeRealMoonPhase(nowEp);
        struct tm tmNow;
        if (localtime_r(&nowEp, &tmNow)) {
            curYear = tmNow.tm_year + 1900;
        }
        if (!loggedMoonPhase) {
            loggedMoonPhase = true;
            float ageDays = moonPhase * 29.53058867f;
            float illumPct = 50.0f * (1.0f - cosf(moonPhase * 6.2831853f));
            const char* phaseName = isRealNewMoon() ? "New Moon"
                                  : isRealFullMoon() ? "Full Moon"
                                  : (moonPhase < 0.215f) ? "Waxing Crescent"
                                  : (moonPhase < 0.285f) ? "First Quarter"
                                  : (moonPhase < 0.465f) ? "Waxing Gibbous"
                                  : (moonPhase < 0.715f) ? "Waning Gibbous"
                                  : (moonPhase < 0.785f) ? "Last Quarter"
                                  : "Waning Crescent";
            Serial.printf("[Moon] Live Real Ephemeris: %04d-%02d-%02d | Phase=%.4f | Age=%.2fd | Illum=%.1f%% (%s)\n",
                          curYear, curMonth, curDay, moonPhase, ageDays, illumPct, phaseName);
        }
    }

    // Refresh real-world daily Sunrise & Sunset automatically every day (and on location/date change!)
    refreshDailySolarTimes();

    bool isN = isNightAt(hourFloat);

    float targetNight = isN ? 1.0f : 0.0f;
    float srStart = sunriseHour - 0.65f, srEnd = sunriseHour + 0.55f;
    float ssStart = sunsetHour  - 0.45f, ssEnd = sunsetHour  + 0.75f;
    if (hourFloat >= srStart && hourFloat <= srEnd) targetNight = 1.0f - (hourFloat - srStart) / (srEnd - srStart);
    else if (hourFloat >= ssStart && hourFloat <= ssEnd) targetNight = (hourFloat - ssStart) / (ssEnd - ssStart);
    nightBlend += (targetNight - nightBlend) * fminf(1.0f, dt * 4.0f);

    // Smooth atmospheric blends for all weather types (Partly Cloudy = 薄曇: soft bright milky thin overcast, NO vivid blue sky!)
    float tCloudy = (weather == WEATHER_CLOUDY) ? 0.94f
                  : (weather == WEATHER_DRIZZLE ? 0.88f
                  : (weather == WEATHER_RAIN ? 0.96f
                  : (weather == WEATHER_SNOW ? 0.72f
                  : (weather == WEATHER_THUNDERSTORM || weather == WEATHER_TYPHOON ? 0.98f
                  : (weather == WEATHER_PARTLY_CLOUDY ? 0.88f : 0.0f)))));
    float tSnowSky = (weather == WEATHER_SNOW) ? 0.78f : 0.0f;
    float tFog    = (weather == WEATHER_FOG) ? 0.85f : (weather == WEATHER_TYPHOON ? 0.35f : 0.0f);
    float tRain   = (weather == WEATHER_RAIN) ? 0.95f
                  : (weather == WEATHER_DRIZZLE ? 0.72f
                  : ((weather == WEATHER_THUNDERSTORM || weather == WEATHER_TYPHOON) ? 1.0f : 0.0f));
    float tStorm  = (weather == WEATHER_TYPHOON) ? 1.0f : ((weather == WEATHER_THUNDERSTORM) ? 0.92f : 0.0f);

    float k = fminf(1.0f, dt * 1.8f);
    cloudyBlend   += (tCloudy  - cloudyBlend) * k;
    snowSkyBlend  += (tSnowSky - snowSkyBlend) * k;
    fogBlend      += (tFog     - fogBlend) * k;
    rainSkyBlend  += (tRain    - rainSkyBlend) * k;
    stormSkyBlend += (tStorm   - stormSkyBlend) * k;
    fogScroll     += dt * 12.0f * S;

    if (eclipseCooldown > 0.0f) eclipseCooldown = fmaxf(0.0f, eclipseCooldown - dt);
    if (eclipse.active) {
        eclipse.progress += dt / fmaxf(10.0f, eclipse.duration);
        eclipse.twinklePhase += dt * 7.5f;
        if (eclipse.progress >= 1.0f) eclipse.active = false;
    }
    updateSkyLut(hourFloat);

    // 🎄 Automatic Christmas Rare Events (Dec 25th 00:00 Santa Delivery & Dec 25th Morning Presents!)
    if (month1Based == 12 && dayOfMonth == 25) {
        if (hourFloat >= 0.0f && hourFloat < 0.25f && !santa.active && house.santaVisitedDay != dayOfMonth) {
            house.santaVisitedDay = dayOfMonth;
            spawnSantaEvent();
        }
        if (hourFloat >= 5.5f && hourFloat < 11.5f) {
            house.christmasPresentsPlaced = true;
            if (!house.christmasMorningActive) {
                house.christmasMorningActive = true;
                house.christmasMorningTime = 0.0f;
            }
        } else if (!house.christmasMorningDebug) {
            house.christmasMorningActive = false;
        }
    } else if (!house.christmasMorningDebug) {
        house.christmasMorningActive = false;
    }

    windOffset += dt;
    if (windGustBoost > 0.0f) {
        windGustBoost = fmaxf(0.0f, windGustBoost - dt * 0.22f);
    }
    float effTargetWind = fmaxf(targetWindSpeed, windGustBoost);
    currentWindSpeed += (effTargetWind - currentWindSpeed) * fminf(1.0f, dt * 1.4f);

    // 🎏🎋🎃🌸💝 Automatic Seasonal Calendar Festivals (or Debug override!)
    festivalTime += dt;
    if (debugFestival != FEST_NONE) {
        activeFestival = debugFestival;
    } else {
        SeasonalFestivalType calFest = FEST_NONE;
        if (month1Based == 2 && dayOfMonth == 14)                               calFest = FEST_VALENTINE;
        else if ((month1Based == 3 && dayOfMonth >= 25) || (month1Based == 4 && dayOfMonth <= 15)) calFest = FEST_HANAMI;
        else if ((month1Based == 4 && dayOfMonth >= 25) || (month1Based == 5 && dayOfMonth <= 5))  calFest = FEST_KOINOBORI;
        else if (month1Based == 7 && dayOfMonth >= 1 && dayOfMonth <= 7)        calFest = FEST_TANABATA;
        else if (month1Based == 10 && dayOfMonth >= 25 && dayOfMonth <= 31)     calFest = FEST_HALLOWEEN;
        activeFestival = calFest;

        // Auto-trigger Valentine (once on Feb 14 daytime) & Hanami picnic (once per spring day!)
        if (calFest == FEST_VALENTINE && !isN && !isRainyWeather() && house.residents.empty() &&
            hourFloat >= 11.0f && hourFloat <= 16.5f && house.lastValentineDay != dayOfMonth) {
            house.lastValentineDay = dayOfMonth;
            triggerSeasonalFestival(FEST_VALENTINE);
            debugFestival = FEST_NONE;
        } else if (calFest == FEST_HANAMI && !isN && !isRainyWeather() && house.residents.empty() &&
                   hourFloat >= 11.5f && hourFloat <= 15.0f && house.lastHanamiDay != dayOfMonth) {
            house.lastHanamiDay = dayOfMonth;
            triggerSeasonalFestival(FEST_HANAMI);
            debugFestival = FEST_NONE;
        }
    }

    // Rain Puddle accumulation & gentle drying + splash ripple decay
    if (isRainyWeather()) {
        float fillRate = (weather == WEATHER_DRIZZLE) ? 0.028f : 0.065f;
        puddleLevel = fminf(1.0f, puddleLevel + fillRate * dt);
    } else {
        puddleLevel = fmaxf(0.0f, puddleLevel - 0.0045f * dt);
    }
    for (int pi = 0; pi < 3; ++pi) {
        if (puddles[pi].rippleT > 0.0f) puddles[pi].rippleT = fmaxf(0.0f, puddles[pi].rippleT - dt * 1.4f);
    }

    if (ufoCooldown > 0.0f)          ufoCooldown          = fmaxf(0.0f, ufoCooldown - dt);
    if (auroraCooldown > 0.0f)       auroraCooldown       = fmaxf(0.0f, auroraCooldown - dt);
    if (meteorCooldown > 0.0f)       meteorCooldown       = fmaxf(0.0f, meteorCooldown - dt);
    if (fireworksCooldown > 0.0f)    fireworksCooldown    = fmaxf(0.0f, fireworksCooldown - dt);
    if (swanCooldown > 0.0f)         swanCooldown         = fmaxf(0.0f, swanCooldown - dt);
    if (kissCooldown > 0.0f)         kissCooldown         = fmaxf(0.0f, kissCooldown - dt);
    if (puddleSplashCooldown > 0.0f) puddleSplashCooldown = fmaxf(0.0f, puddleSplashCooldown - dt);

    randomEventTimer += dt;
    if (randomEventTimer >= 5.0f) {
        randomEventTimer -= 5.0f;
        checkRandomEvents();
    }

    // Lightning ONLY during real Thunderstorm or Typhoon (never random lightning in plain calm Rain!)
    if (weather == WEATHER_THUNDERSTORM && frand() < 0.45f * dt) spawnLightning();
    else if (weather == WEATHER_TYPHOON && frand() < 0.25f * dt) spawnLightning();

    // Local ground/roof/tree snow accumulation: ONLY accumulates when real snow (WEATHER_SNOW) actually falls!
    // (Distant alpine mountain peaks keep their own seasonal snowcap in drawTerrain without faking local ground snow.)
    if (weather == WEATHER_SNOW) {
        if (snowLevel < 1.0f) snowLevel += dt * 0.020f;
    } else if (snowLevel > 0.0f) {
        float tempC = getEffectiveTempC();
        float meltRate = (isRainyWeather() && tempC > 1.0f) ? 0.008f
                       : ((weather == WEATHER_CLEAR && currentHourFloat >= 8.0f && currentHourFloat <= 16.0f && tempC > 1.0f) ? 0.0035f
                       : ((tempC <= 0.0f) ? 0.00025f : 0.0014f));
        snowLevel = fmaxf(0.0f, snowLevel - dt * meltRate);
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
    updateSantaEvent(dt);
    updateSeasonalParticles(dt);
    updateWildlifeAndSpecials(dt, isN);
    updateCountrysideLife(dt, isN);
    updateWildlifeInteractions(dt);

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
        if (b.startleIconTimer > 0.0f) b.startleIconTimer = fmaxf(0.0f, b.startleIconTimer - dt);
        if (b.friendlyHeartTimer > 0.0f) b.friendlyHeartTimer = fmaxf(0.0f, b.friendlyHeartTimer - dt);

        // Occasional natural species vocalization!
        b.callTimer -= dt;
        if (b.callTimer <= 0.0f && b.x > W * 0.08f && b.x < W * 0.92f) {
            b.callTimer = frand(4.2f, 8.5f);
            if (sound) {
                SoundEffectId bid = (b.species == BIRD_CROW) ? SFX_CROW_CAW
                                  : ((b.species == BIRD_UGUISU) ? SFX_UGUISU_CALL
                                  : ((b.species == BIRD_SWAN) ? SFX_SWAN_CALL
                                  : ((b.species == BIRD_PIGEON) ? SFX_PIGEON_COO : SFX_SPARROW_CHIRP)));
                sound->triggerSfx(bid, 0.58f);
            }
        }

        if (b.flightState == 1) {
            // Descending gracefully from sky toward landing spot on the meadow!
            float dx = b.landX - b.x;
            float dy = b.landY - b.y;
            float dist = sqrtf(dx * dx + dy * dy);
            float approachSpd = constrain(dist * 1.15f, 36.0f * S, 96.0f * S);
            if (dist > 1.0f) {
                float targetVx = (dx / dist) * approachSpd;
                float targetVy = (dy / dist) * approachSpd;
                b.speed += (targetVx - b.speed) * fminf(1.0f, dt * 4.2f);
                b.vy    += (targetVy - b.vy)    * fminf(1.0f, dt * 4.2f);
            }
            b.x += b.speed * dt;
            b.y += b.vy * dt;
            // Rapid landing wing-flare right before touchdown!
            float flareMul = (dist < 70.0f * S) ? 1.45f : 1.0f;
            b.wingPhase += dt * b.flapFreq * flareMul;
            b.glideBlend = 0.0f;
            if (dist < 10.0f * S || b.y >= b.landY - 2.0f * S) {
                b.x = b.landX;
                b.y = b.landY;
                b.vy = 0.0f;
                b.flightState = 2;
                b.isForaging = true;
                if (b.landMode == 3) {
                    // Graceful white Swan splash-landing on the pond surface!
                    spawnPondRipple(b.x, b.y, 24.0f * S, 2.8f);
                    if (sound) sound->triggerSfx(SFX_BOBBER_PLOP, 0.72f);
                    b.speed = ((b.speed >= 0.0f) ? 1.0f : -1.0f) * 12.0f * S;
                } else if (b.landMode == 2) {
                    // Pond shore drinking: face left toward the water!
                    b.speed = -8.0f * S;
                } else {
                    float dirRnd = (frand() < 0.5f) ? 1.0f : -1.0f;
                    b.speed = dirRnd * (b.species == BIRD_PIGEON ? frand(11.0f, 17.0f) : frand(13.0f, 23.0f)) * b.hopSpeedMul * S;
                    b.groundAct = (uint8_t)(esp_random() % 3);
                    b.groundActTimer = frand(0.7f, 2.2f);
                    b.groundVy = frand(-4.0f, 4.0f) * S;
                }
            }
            continue;
        }

        if (b.flightState == 2 || b.isForaging) {
            // Landed: meadow foraging, perched on central pond rock, drinking water at shore, OR Swan swimming on pond!
            b.isForaging = true;
            b.forageTimer -= dt;
            b.wingPhase += dt * ((b.species == BIRD_PIGEON ? 5.8f : 4.6f) * (0.78f + 0.44f * b.hopSpeedMul));
            if (b.landMode == 2 || b.landMode == 3) {
                float prevDip = sinf(b.drinkPhase);
                b.drinkPhase += dt * ((b.landMode == 2 ? 2.8f : 1.5f) * (0.80f + 0.40f * b.hopSpeedMul));
                float curDip = sinf(b.drinkPhase);
                if (prevDip < 0.85f && curDip >= 0.85f) {
                    float rx = b.x + ((b.speed >= 0.0f) ? 8.0f : -8.0f) * b.scale;
                    spawnPondRipple(rx, b.y + 1.0f * S, 11.0f * S, 1.8f);
                }
            }

            // Check nearby humans! (Swans swimming in pond & birds perched safely on central pond rock stay calm!)
            bool humanNear = false;
            float nearestResX = b.x;
            float scareDir = (b.speed >= 0.0f) ? 1.0f : -1.0f;
            if (b.landMode != 1 && b.landMode != 3) {
                for (const auto& res : house.residents) {
                    if (!res.alive || !res.isVisible) continue;
                    float dx = b.x - res.x;
                    float dy = b.y - res.y;
                    if (fabsf(dx) < 92.0f * S && fabsf(dy) < 68.0f * S) {
                        humanNear = true;
                        nearestResX = res.x;
                        scareDir = (dx >= 0.0f) ? 1.0f : -1.0f;
                        break;
                    }
                }
            }

            if (feedEvent.active && feedEvent.mode == 1 && b.species == BIRD_PIGEON) {
                // Feeding Event: Pigeons stay longer, eagerly waddle right to tossed golden seeds, eat them, and gather closely around the human!
                b.forageTimer = fmaxf(b.forageTimer, 6.0f);
                int bestP = -1;
                float bestD = 9999.0f;
                for (int pi = 0; pi < 14; ++pi) {
                    const auto& fp = feedEvent.pellets[pi];
                    if (!fp.active || !fp.landed || fp.inWater) continue;
                    float d2 = hypotf(fp.x - b.x, fp.y - b.y);
                    if (d2 < bestD) { bestD = d2; bestP = pi; }
                }
                if (bestP >= 0) {
                    auto& fp = feedEvent.pellets[bestP];
                    float dx = fp.x - b.x, dy = fp.y - b.y;
                    float dist = fmaxf(0.5f, hypotf(dx, dy));
                    if (dist > 6.5f * S) {
                        b.groundAct = 0;
                        b.speed = (dx >= 0.0f ? 1.0f : -1.0f) * 22.0f * S;
                        b.x += (dx / dist) * 22.0f * S * dt;
                        b.y += (dy / dist) * 14.0f * S * dt;
                    } else {
                        // Peck & eat the seed!
                        b.groundAct = 2;
                        fp.active = false;
                        if (b.friendlyHeartTimer <= 0.0f && loveEffects.size() < 20) {
                            b.friendlyHeartTimer = 2.0f;
                            LoveEffectEnt lv;
                            lv.x = b.x; lv.y = b.y - 14.0f * b.scale;
                            lv.age = 0.0f; lv.maxAge = 1.6f; lv.baseScale = 0.50f; lv.swayPhase = frand(0, 6.283f); lv.alive = true;
                            loveEffects.push_back(lv);
                            if (sound) sound->triggerSfx(SFX_PIGEON_COO, 0.54f);
                        }
                    }
                } else {
                    // Gather warmly around the feeder's feet!
                    float goalX = feedEvent.feederX - 18.0f * S;
                    float dx = goalX - b.x;
                    if (fabsf(dx) > 10.0f * S) {
                        b.groundAct = 0;
                        b.speed = (dx >= 0.0f ? 1.0f : -1.0f) * 15.0f * S;
                        b.x += b.speed * dt;
                    } else {
                        b.groundAct = 1;
                        b.speed = (feedEvent.feederX >= b.x ? 1.0f : -1.0f) * 8.0f * S;
                    }
                }
            } else if (humanNear && b.species == BIRD_PIGEON) {
                float toward = (nearestResX >= b.x) ? 1.0f : -1.0f;
                b.speed = toward * 10.0f * S;
                if (fabsf(nearestResX - b.x) > 22.0f * S) {
                    b.x += b.speed * dt;
                }
                if (b.friendlyHeartTimer <= 0.0f && loveEffects.size() < 20) {
                    b.friendlyHeartTimer = 2.6f;
                    LoveEffectEnt lv;
                    lv.x = b.x; lv.y = b.y - 16.0f * b.scale;
                    lv.age = 0.0f; lv.maxAge = 1.6f;
                    lv.baseScale = 0.50f; lv.swayPhase = frand(0.0f, 6.283f);
                    lv.alive = true;
                    loveEffects.push_back(lv);
                    if (sound) sound->triggerSfx(SFX_PIGEON_COO, 0.56f);
                }
            } else if ((humanNear && b.species != BIRD_PIGEON) || b.forageTimer <= 0.0f) {
                if (b.landMode == 3) {
                    spawnPondRipple(b.x, b.y, 26.0f * S, 2.8f);
                    if (sound) sound->triggerSfx(SFX_PUDDLE_SPLASH, 0.65f);
                }
                b.flightState = 3; // Take off gracefully up into the sky!
                b.isForaging = false;
                b.landMode = 0;
                b.startled = humanNear;
                b.startleIconTimer = humanNear ? 0.95f : 0.0f;
                float outDir = humanNear ? scareDir : ((frand() < 0.55f) ? ((b.speed >= 0.0f) ? 1.0f : -1.0f) : ((b.speed >= 0.0f) ? -1.0f : 1.0f));
                b.speed = outDir * (humanNear ? frand(24.0f, 40.0f) : frand(17.0f, 30.0f)) * S;
                b.vy = (humanNear ? -frand(50.0f, 72.0f) : -frand(38.0f, 56.0f)) * S;
                b.cruiseY = frand(H * 0.10f, H * 0.38f);
                if (humanNear) {
                    b.flapFreq *= frand(1.08f, 1.22f);
                    if (sound) sound->triggerSfx(SFX_ANIMAL_STARTLE, 0.65f);
                }
                continue;
            } else if (b.landMode == 3) {
                // Swan swimming serenely back & forth across the pond surface, steering smoothly around the central boulder!
                b.x += b.speed * dt;
                if (b.x < pond.cx - pond.rx * 0.54f && b.speed < 0.0f) b.speed = -b.speed;
                if (b.x > pond.cx + pond.rx * 0.52f && b.speed > 0.0f) b.speed = -b.speed;
                float rRx = 27.0f * S, rRy = 14.5f * S;
                float sdx = b.x - pond.centerRockX, sdy = b.y - pond.centerRockY;
                float snx = sdx / rRx, sny = sdy / rRy;
                if (snx * snx + sny * sny < 1.10f) {
                    float side = (sdy < 0.0f) ? -1.0f : 1.0f;
                    float needY = sqrtf(fmaxf(0.0f, 1.12f - fminf(0.98f, snx * snx))) * rRy;
                    b.y = constrain(pond.centerRockY + side * needY, pond.cy - pond.ry * 0.72f, pond.cy + pond.ry * 0.72f);
                }
            } else if (b.landMode == 1 || b.landMode == 2) {
                // Perched cleanly on central pond rock OR sipping water at the pond bank (stays put!)
                if (b.landMode == 2) b.speed = -8.0f * S;
            } else {
                // Independent per-bird meadow foraging state machine (0:hopping/strolling, 1:paused alert, 2:pecking seeds!)
                b.groundActTimer -= dt;
                if (b.groundActTimer <= 0.0f) {
                    float roll = frand();
                    if (roll < 0.48f) {
                        b.groundAct = 0; // Hop / stroll in an independent direction & speed!
                        b.groundActTimer = frand(1.1f, 2.8f);
                        float nd = (frand() < 0.55f) ? ((b.speed >= 0.0f) ? 1.0f : -1.0f) : ((b.speed >= 0.0f) ? -1.0f : 1.0f);
                        b.speed = nd * (b.species == BIRD_PIGEON ? frand(10.0f, 16.0f) : frand(12.0f, 23.0f)) * b.hopSpeedMul * S;
                        b.groundVy = frand(-4.5f, 4.5f) * S;
                    } else if (roll < 0.76f) {
                        b.groundAct = 1; // Pause & look around attentively
                        b.groundActTimer = frand(0.8f, 2.2f);
                        if (frand() < 0.45f) b.speed = -b.speed; // Quick curious glance the other way!
                    } else {
                        b.groundAct = 2; // Eagerly peck grass seeds on the spot!
                        b.groundActTimer = frand(0.9f, 2.0f);
                    }
                }
                if (b.groundAct == 0) {
                    float movePulse = (b.species == BIRD_PIGEON) ? 0.78f : (0.30f + 0.70f * fmaxf(0.0f, sinf(b.wingPhase)));
                    b.x += b.speed * dt * movePulse;
                    b.y = constrain(b.y + b.groundVy * dt * movePulse, H * 0.72f, H * 0.86f);
                    if (b.x < W * 0.34f && b.speed < 0.0f) b.speed = -b.speed;
                    if (b.x > W * 0.72f && b.speed > 0.0f) b.speed = -b.speed;
                }
            }
            continue;
        }

        // flightState == 0 (organic curving cruise) or flightState == 3 (natural curving exponential climb!)
        if (b.flightState == 3) {
            float dirSign = (b.speed >= 0.0f) ? 1.0f : -1.0f;
            float baseCruise = (b.species == BIRD_CROW ? 64.0f : (b.species == BIRD_PIGEON ? 62.0f : 74.0f)) * (0.82f + 0.34f * b.hopSpeedMul);
            float targetCruiseSpd = dirSign * baseCruise * S;
            // Smooth curved acceleration: accelerates faster as climb flattens out!
            float climbFrac = constrain((b.y - b.cruiseY) / fmaxf(40.0f * S, H * 0.42f), 0.0f, 1.0f);
            float accelRate = 0.85f + (1.0f - climbFrac) * 1.45f;
            b.speed += (targetCruiseSpd - b.speed) * fminf(1.0f, dt * accelRate);
            if (b.y <= b.cruiseY + 22.0f * S) {
                b.flightState = 0;
            }
        }
        b.x += b.speed * dt;

        // Authentic continuous wingbeat kinematics (each sparrow bounds on its OWN independent glidePeriod!)
        if (b.species == BIRD_SPARROW || b.species == BIRD_UGUISU) {
            b.glideTimer -= dt;
            if (b.glideTimer <= -b.glidePeriod) b.glideTimer = frand(0.16f, 0.30f);
            float targetTuck = (b.glideTimer > 0.0f && !b.startled && b.flightState == 0) ? 0.52f : 0.0f;
            b.glideBlend += (targetTuck - b.glideBlend) * fminf(1.0f, dt * 13.0f);
        } else {
            b.glideBlend = 0.0f;
        }

        b.wingPhase += dt * b.flapFreq * (1.0f - b.glideBlend * 0.48f);

        // Unique per-bird meandering aerodynamic trajectory (each bird has its OWN frequency, amplitude & phase!)
        float swoopWave = sinf(b.x * b.indivWaveFreq + b.indivPhase) * b.indivWaveAmp * S
                        + cosf(b.x * (b.indivWaveFreq * 0.46f) + b.indivPhase * 1.7f) * (b.indivWaveAmp * 0.55f) * S;
        float dynamicTargetY = constrain(b.cruiseY + swoopWave, H * 0.08f, H * 0.48f);
        float altRestore;
        if (b.flightState == 3) {
            // Steep curved takeoff arc that smoothly rounds over into level flight (ZERO straight-line ruler climb!)
            float remClimb = fmaxf(0.0f, b.y - dynamicTargetY);
            float curveClimb = -sqrtf(remClimb * 11.5f * S) - 8.0f * S;
            altRestore = constrain(curveClimb, (b.startled ? -72.0f : -54.0f) * S, -6.0f * S);
        } else {
            altRestore = constrain((dynamicTargetY - b.y) * 0.65f, -34.0f * S, 34.0f * S);
        }
        float liftAmp = (b.species == BIRD_SWAN) ? 14.0f : ((b.species == BIRD_CROW) ? 16.0f : 22.0f);
        float boundDip = (b.glideBlend > 0.1f) ? (b.glideBlend * 22.0f * S) : 0.0f;
        float liftVy = -cosf(b.wingPhase) * liftAmp * b.scale * (1.0f - b.glideBlend * 0.55f)
                       + boundDip + altRestore;
        b.vy += (liftVy - b.vy) * fminf(1.0f, dt * 3.6f);
        b.vy = constrain(b.vy, -76.0f * S, 56.0f * S);
        b.y += b.vy * dt;
        if (b.flightState == 0) b.y = constrain(b.y, H * 0.06f, H * 0.56f);

        if (b.x < -160.0f * S || b.x > W + 160.0f * S) b.alive = false;
    }
    birds.erase(std::remove_if(birds.begin(), birds.end(), [](const BirdEnt& e){ return !e.alive; }), birds.end());

    for (auto& m : meteorShowers) {
        m.duration -= dt;
        if (m.duration <= 0.0f) m.alive = false;
        m.spawnTimer -= dt;
        if (m.spawnTimer <= 0.0f) {
            spawnShowerMeteor(m.radiantAngle);
            if (frand() < 0.38f) spawnShowerMeteor(m.radiantAngle); // Natural meteor shower burst pair!
            m.spawnTimer = frand(0.11f, 0.34f);
        }
    }
    meteorShowers.erase(std::remove_if(meteorShowers.begin(), meteorShowers.end(), [](const MeteorShowerEnt& e){ return !e.alive; }), meteorShowers.end());

    for (auto& s : shootingStars) {
        s.x += cosf(s.angle) * s.speed * dt;
        s.y += sinf(s.angle) * s.speed * dt;
        s.len = fminf(220.0f * S, s.len + dt * 540.0f * S);
        if (s.x < -240.0f * S || s.x > W + 240.0f * S || s.y > H + 50.0f) s.alive = false;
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
            float cDist = (animalNoseReach(a.type, a.scale) + animalNoseReach(b.type, b.scale)) * 0.84f;
            // Require clean face-to-face spacing (dx >= 0.78*cDist) so they ALWAYS step FORWARD into contact and NEVER back up!
            if (dx >= cDist * 0.78f && dx < 48.0f * S && dy < 24.0f * S) {
                float dur = frand(3.4f, 4.8f);
                a.actionState = 3; b.actionState = 3;
                a.nuzzleTimer = dur; b.nuzzleTimer = dur;
                a.nuzzleTouching = false; b.nuzzleTouching = false;
                a.heartTimer = 0.25f; b.heartTimer = 99.0f; // a spawns shared hearts ONLY once touching!
                a.mateId = b.entityId; b.mateId = a.entityId;
                a.direction = (b.x >= a.x) ? 1 : -1;
                b.direction = -a.direction;
                // Smoothly target shared midY (converges during walk-in — zero sudden vertical snap!)
                float midY = (a.y + b.y) * 0.5f;
                a.targetY = midY; b.targetY = midY + 0.8f * S;
                playAnimalVoice(a.type, 0.55f);
                break;
            }
        }
    }

    // Human <-> Ground Animal Interactions!
    // - Friendly animals (cat/dog/sheep/goat/horse): human pauses & gently pets ("なでなで") with hearts!
    // - Shy wildlife (fox/tanuki/squirrel/bear/chicken/timid cat): startles ("!") & sprints quickly away!
    for (auto& a : animals) {
        if (!a.alive) continue;
        if (a.startleIconTimer > 0.0f) a.startleIconTimer = fmaxf(0.0f, a.startleIconTimer - dt);
        if (a.x < W * 0.04f || a.x > W * 0.96f) continue;

        for (auto& res : house.residents) {
            if (!res.alive || !res.isVisible) continue;
            float dx = a.x - res.x;
            float dy = a.y - res.y;
            float dist = sqrtf(dx * dx + dy * dy);
            if (a.isShy) {
                if (dist < 96.0f * S && a.actionState != 4) {
                    // Shy animal gets spooked by human -> pops "!", turns away & sprints off!
                    a.actionState = 4;
                    a.fleeTimer = frand(2.6f, 4.2f);
                    a.startleIconTimer = 1.15f;
                    a.nuzzleTimer = 0.0f;
                    a.direction = (dx >= 0.0f) ? 1 : -1;
                    // Also veer in depth away from the person!
                    a.targetY = constrain((dy >= 0.0f) ? (a.y + 34.0f * S) : (a.y - 26.0f * S), H * 0.68f, H * 0.88f);
                    if (sound) sound->triggerSfx(SFX_ANIMAL_STARTLE, 0.58f);
                    break;
                }
            } else {
                // Friendly animal meets a walking/paused human -> happy petting ("なでなで")!
                bool resFree = (res.state == 3 || res.state == 4 || res.state == 5) &&
                               res.petTimer <= 0.0f && res.role == ROLE_NONE &&
                               (res.action == RES_ACT_WALK_L || res.action == RES_ACT_WALK_R || res.action == RES_ACT_JUMP);
                if (resFree && dist < 44.0f * S && fabsf(dy) < 38.0f * S &&
                    a.actionState != 5 && a.actionState != 3 && a.nuzzleCooldown <= 0.0f) {
                    float dur = frand(3.0f, 4.4f);
                    a.actionState = 5;
                    a.petTimer = dur;
                    a.heartTimer = 0.45f;
                    a.direction = (res.x >= a.x) ? 1 : -1;
                    res.petTimer = dur;
                    res.petTargetAnimalId = a.entityId;
                    res.facingLeft = (a.x < res.x);
                    playAnimalVoice(a.type, 0.60f);
                    break;
                }
            }
        }
    }

    for (auto& a : animals) {
        // 2.5D Depth wandering + occasional Pond Water Drinking when strolling past the pond bank!
        if (a.targetY < H * 0.60f) a.targetY = a.y;
        if (a.drinkCooldown > 0.0f) a.drinkCooldown = fmaxf(0.0f, a.drinkCooldown - dt);
        a.depthTimer -= dt;
        if (a.depthTimer <= 0.0f && a.actionState == 0 && a.followId == 0) {
            a.depthTimer = frand(2.2f, 4.8f);
            // Never pick a random wandering target inside the pond basin!
            float maxY = (a.x < pond.cx + pond.rx + 64.0f * S)
                             ? fmaxf(H * 0.688f, pond.cy - pond.ry * 1.12f)
                             : (H * 0.858f);
            a.targetY = frand(H * 0.682f, maxY);
        }
        // Unified physical obstacle avoidance: parked cars, doghouse, snowman, house walls & deep pond water!
        steerAroundGroundObstacles(a.x, a.y, a.targetY, dt, false, (a.actionState == 7));
        // Feeding Event: Chickens & Chicks eagerly trot straight to tossed seeds, peck to eat them, and gather warmly near the human!
        if (feedEvent.active && feedEvent.mode == 1 &&
            (a.type == ANIMAL_CHICKEN || a.type == ANIMAL_CHICK) && a.actionState != 4) {
            int bestP = -1;
            float bestD = 9999.0f;
            for (int pi = 0; pi < 14; ++pi) {
                const auto& fp = feedEvent.pellets[pi];
                if (!fp.active || !fp.landed || fp.inWater) continue;
                float d2 = hypotf(fp.x - a.x, fp.y - a.y);
                if (d2 < bestD) { bestD = d2; bestP = pi; }
            }
            if (bestP >= 0) {
                auto& fp = feedEvent.pellets[bestP];
                float dx = fp.x - a.x, dy = fp.y - a.y;
                float dist = fmaxf(0.5f, hypotf(dx, dy));
                a.direction = (dx >= 0.0f) ? 1 : -1;
                if (dist > 7.5f * S) {
                    a.actionState = 0;
                    float spd = 25.0f * S;
                    a.x += (dx / dist) * spd * dt;
                    a.y += (dy / dist) * spd * 0.65f * dt;
                    a.animTime += dt * 7.0f;
                } else {
                    fp.active = false;
                    a.actionState = 1;
                    a.actionTimer = 0.85f;
                    a.heartTimer = 1.9f;
                    if (sound && frand() < 0.35f) sound->triggerSfx(SFX_CHICKEN_CLUCK, 0.52f);
                }
                a.faceDir += ((float)a.direction - a.faceDir) * fminf(1.0f, dt * 8.0f);
                continue;
            } else if (feedEvent.stage >= 1) {
                // Gather warmly near the feeder's feet!
                float goalX = feedEvent.feederX - 24.0f * S;
                float dx = goalX - a.x;
                a.direction = (dx >= 0.0f) ? 1 : -1;
                if (fabsf(dx) > 12.0f * S) {
                    a.actionState = 0;
                    a.x += a.direction * 18.0f * S * dt;
                    a.y += (feedEvent.feederY - a.y) * fminf(1.0f, dt * 1.4f);
                    a.animTime += dt * 5.5f;
                } else {
                    a.actionState = 1;
                    a.direction = (feedEvent.feederX >= a.x) ? 1 : -1;
                }
                a.faceDir += ((float)a.direction - a.faceDir) * fminf(1.0f, dt * 8.0f);
                continue;
            }
        }
        // Check if animal is strolling right beside the pond shore -> pause to drink cool pond water!
        float pondEdgeX = pond.cx + pond.rx * 1.02f;
        if (a.actionState == 0 && a.drinkCooldown <= 0.0f && a.followId == 0 &&
            fabsf(a.x - pondEdgeX) < 18.0f * S && fabsf(a.y - pond.cy) < pond.ry * 0.75f &&
            frand() < 0.45f * dt) {
            a.actionState = 7; // Drinking water at pond edge!
            a.drinkTimer = frand(3.6f, 5.4f);
            a.drinkCooldown = 36.0f;
            a.direction = -1; // Face left toward the water
        }

        if (a.actionState == 7) {
            // Gently lowering head to drink pond water with ripples!
            a.drinkTimer -= dt;
            a.direction = -1;
            if (fmodf(a.drinkTimer, 1.3f) < dt) {
                spawnPondRipple(a.x - 14.0f * a.scale, a.y - 1.0f * S, 12.0f * S, 1.9f);
            }
            if (a.drinkTimer <= 0.0f) {
                a.actionState = 0;
                a.actionTimer = frand(2.5f, 5.0f);
            }
        } else if (a.actionState == 5) {
            // Happily being petted ("なでなで") by a human — walk right up to the person's hand before showing hearts!
            a.petTimer -= dt;
            const ResidentEnt* petter = nullptr;
            for (const auto& res : house.residents) {
                if (res.alive && res.petTargetAnimalId == a.entityId) { petter = &res; break; }
            }
            bool closeToHand = true;
            if (petter) {
                float handGap = animalNoseReach(a.type, a.scale) + 5.5f * petter->scale;
                float dirToP = (petter->x >= a.x) ? 1.0f : -1.0f;
                a.direction = (int)dirToP;
                float wantX = petter->x - dirToP * handGap;
                float fwdGap = (wantX - a.x) * dirToP; // STRICTLY forward only — NEVER moonwalk backwards!
                float dyH = petter->y - a.y;
                if (fwdGap > 2.2f * S || fabsf(dyH) > 3.5f * S) {
                    closeToHand = false;
                    if (fwdGap > 0.0f) a.x += dirToP * fminf(fwdGap, 36.0f * S * dt);
                    float stepY = constrain(dyH, -20.0f * S * dt, 20.0f * S * dt);
                    a.y = constrain(a.y + stepY, H * 0.68f, H * 0.88f);
                }
            }
            if (closeToHand) {
                a.heartTimer -= dt;
                if (a.heartTimer <= 0.0f) {
                    a.heartTimer = 0.95f;
                    LoveEffectEnt lv;
                    lv.x = a.x + frand(-3.0f, 3.0f) * S;
                    lv.y = a.y - 22.0f * a.scale;
                    lv.age = 0.0f; lv.maxAge = 1.9f;
                    lv.baseScale = frand(0.58f, 0.82f);
                    lv.swayPhase = frand(0.0f, 6.283f);
                    lv.alive = true;
                    loveEffects.push_back(lv);
                }
            }
            if (a.petTimer <= 0.0f) {
                a.actionState = 0;
                a.actionTimer = frand(2.5f, 5.0f);
                a.nuzzleCooldown = 14.0f;
            }
        } else if (a.actionState == 4) {
            // Startled & sprinting away quickly in 2.5D (keeping calmly above pond bank — ZERO rapid vertical elevator!)
            a.fleeTimer -= dt;
            float dy = a.targetY - a.y;
            a.y += constrain(dy, -18.0f * S, 18.0f * S) * dt * 1.25f;
            a.y = constrain(a.y, H * 0.68f, H * 0.88f);
            if (a.fleeTimer <= 0.0f) {
                a.actionState = 0;
                a.actionTimer = frand(2.0f, 4.0f);
            }
        } else if (a.actionState == 3) {
            // Affectionate nuzzling ("すりすり"): walk ALL THE WAY into physical cheek-to-cheek contact FIRST,
            // THEN rub cheeks affectionately & spawn hearts directly above their touching faces!
            GroundAnimalEnt* mate = findAnimalById(a.mateId);
            if (mate && mate->actionState == 3) {
                a.direction = (mate->x >= a.x) ? 1 : -1;
                float midX = (a.x + mate->x) * 0.5f;
                float midY = (a.y + mate->y) * 0.5f;
                // Exact species- & scale-aware cheek-to-cheek touching distance!
                float contactDist = (animalNoseReach(a.type, a.scale) + animalNoseReach(mate->type, mate->scale)) * 0.84f;
                float targetX = midX - (float)a.direction * (contactDist * 0.5f);
                float fwdGap  = (targetX - a.x) * (float)a.direction; // STRICTLY forward only — NEVER back up!
                float dxToMate = fabsf(a.x - mate->x) - contactDist;
                float dyToMate = fabsf(a.y - mate->y);

                // Step strictly FORWARD toward mate into physical cheek contact (NEVER walking backwards!)
                if (fwdGap > 0.0f) {
                    a.x += (float)a.direction * fminf(fwdGap, 36.0f * S * dt);
                }
                float stepY = constrain((midY - a.y), -22.0f * S * dt, 22.0f * S * dt);
                a.y = constrain(a.y + stepY, H * 0.68f, H * 0.88f);

                bool touching = (dxToMate <= 1.8f * S) && (dyToMate <= 2.4f * S);
                a.nuzzleTouching = touching;
                if (touching) {
                    a.nuzzleTimer -= dt;
                    if (a.heartTimer < 50.0f) {
                        a.heartTimer -= dt;
                        if (a.heartTimer <= 0.0f) {
                            a.heartTimer = 0.92f;
                            LoveEffectEnt lv;
                            lv.x = midX + frand(-2.5f, 2.5f) * S;
                            lv.y = midY - fmaxf(a.scale, mate->scale) * 23.0f;
                            lv.age = 0.0f;
                            lv.maxAge = 2.0f;
                            lv.baseScale = frand(0.62f, 0.88f);
                            lv.swayPhase = frand(0.0f, 6.283f);
                            lv.alive = true;
                            loveEffects.push_back(lv);
                        }
                    }
                } else {
                    // Safety cap so unreachable animals never stall forever
                    a.nuzzleTimer -= dt * 0.25f;
                }
            } else {
                a.nuzzleTouching = false;
                a.nuzzleTimer = 0.0f;
            }
            if (a.nuzzleTimer <= 0.0f || !mate) {
                a.actionState = 0;
                a.nuzzleTouching = false;
                a.actionTimer = frand(2.5f, 5.0f);
                a.nuzzleCooldown = frand(9.0f, 15.0f);
            }
        } else if (a.followId != 0) {
            // Smoothly follow parent / herd leader in BOTH X and depth Y!
            GroundAnimalEnt* leader = findAnimalById(a.followId);
            if (leader) {
                float desiredX = leader->x - (float)leader->direction * a.followOffset;
                float diff = desiredX - a.x;
                a.targetY = constrain(leader->y + 2.5f * S, H * 0.68f, H * 0.88f);
                if (fabsf(diff) > 3.5f * S) {
                    a.direction = (diff >= 0.0f) ? 1 : -1;
                    a.actionState = 0;
                } else {
                    a.direction = leader->direction;
                    a.actionState = (leader->actionState == 0 || leader->actionState == 4) ? leader->actionState : 1;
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
                        bool roosterAllowed = (a.type != ANIMAL_CHICKEN && a.type != ANIMAL_CHICK) ||
                                              (currentHourFloat >= 4.5f && currentHourFloat <= 11.5f);
                        if (roosterAllowed && frand() < 0.38f) playAnimalVoice(a.type, 0.56f);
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
        bool fleeing = (a.actionState == 4);
        bool approachingMate = (a.actionState == 3 && !a.nuzzleTouching);
        bool walking = (a.actionState == 0 || fleeing) && (fabsf(a.faceDir - targetFace) < 0.45f);
        a.walkBlend += (((walking || approachingMate) ? 1.0f : 0.0f) - a.walkBlend) * fminf(1.0f, dt * 8.0f);
        if (approachingMate) {
            a.animTime += dt * 8.5f;
        }
        a.tailPhase += dt * ((a.actionState == 3 || a.actionState == 5) ? 9.0f : (walking ? 5.5f : 2.6f));
        if (walking && a.walkBlend > 0.02f) {
            bool isSmallCritter = (a.type == ANIMAL_RABBIT || a.type == ANIMAL_SQUIRREL ||
                                   a.type == ANIMAL_CHICKEN || a.type == ANIMAL_CHICK);
            float spdMul = fleeing ? (isSmallCritter ? 1.50f : 1.65f) : 1.0f;
            if (a.type == ANIMAL_RABBIT) {
                // Realistic discrete rabbit hops: calm rhythmic hops (NEVER a 300px/s supersonic furball!)
                a.animTime += dt * (fleeing ? 5.6f : 3.2f) * a.walkBlend;
                float rabU = fmodf(a.animTime * 0.42f, 1.0f);
                if (rabU < 0.44f) {
                    float leapEnv = sinf((rabU / 0.44f) * 3.1415926f);
                    float hopMove = (0.25f + 1.15f * leapEnv);
                    a.x += a.baseSpeed * spdMul * hopMove * a.walkBlend * a.direction * dt;
                    float dy = a.targetY - a.y;
                    if (fabsf(dy) > 1.0f * S) {
                        float yStep = constrain(dy, -14.0f * S, 14.0f * S) * dt * (fleeing ? 1.35f : 0.85f) * hopMove;
                        a.y = constrain(a.y + yStep, H * 0.68f, H * 0.88f);
                    }
                }
            } else {
                a.x += a.baseSpeed * spdMul * a.walkBlend * a.direction * dt;
                // Smooth diagonal 2.5D depth walk!
                float dy = a.targetY - a.y;
                if (fabsf(dy) > 1.0f * S) {
                    float yStep = constrain(dy, -14.0f * S, 14.0f * S) * dt * (fleeing ? 1.40f : 0.85f);
                    a.y = constrain(a.y + yStep, H * 0.68f, H * 0.88f);
                }
                a.animTime += dt * (fleeing ? 13.5f : 8.5f) * a.walkBlend;
            }
        }
        // Perspective depth scaling: farther animals look naturally smaller, closer animals slightly larger!
        float depthFrac = constrain((a.y - H * 0.68f) / fmaxf(1.0f, H * 0.20f), 0.0f, 1.0f);
        a.scale = a.baseScale * (0.78f + 0.38f * depthFrac) * S;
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
    auto fillSkySpan = [](uint16_t* row, int x0, int x1, uint16_t c, uint64_t c64) {
        if (x0 > x1) return;
        int x = x0;
        if (x1 - x >= 7) {
            while ((x & 3) && x <= x1) row[x++] = c;
            uint64_t* p64 = (uint64_t*)(row + x);
            int quads = (x1 - x + 1) >> 2;
            for (int k = 0; k < quads; ++k) p64[k] = c64;
            x += quads << 2;
        }
        while (x <= x1) row[x++] = c;
    };

    for (int y = 0; y < maxY; ++y) {
        uint16_t c = skyLut[y];
        uint32_t c32 = ((uint32_t)c << 16) | c;
        uint64_t c64 = ((uint64_t)c32 << 32) | c32;
        uint16_t* row = fb + y * W;
        if (y < firstTerrainY || terrainSpans[y].empty()) {
            uint64_t* row64 = (uint64_t*)row;
            int count = W >> 2;
            for (int i = 0; i < count; ++i) row64[i] = c64;
        } else {
            // Fill ONLY visible sky gaps around mountains/hills (ZERO double-writing terrain pixels!)
            int curX = 0;
            for (const auto& sp : terrainSpans[y]) {
                if ((int)sp.x0 > curX) {
                    fillSkySpan(row, curX, (int)sp.x0 - 1, c, c64);
                }
                if ((int)sp.x1 + 1 > curX) curX = (int)sp.x1 + 1;
            }
            if (curX < W) fillSkySpan(row, curX, W - 1, c, c64);
        }
    }
}

void NatureScene::drawStars(uint16_t* fb, float hF, float starAlpha) {
    // Dim stars smoothly under overcast clouds, fog, rain, or storm
    float clearSkyFactor = 1.0f - fminf(0.92f, cloudyBlend * 0.85f + fogBlend * 0.8f + rainSkyBlend * 0.85f + stormSkyBlend * 0.95f);
    float effStarA = starAlpha * clearSkyFactor;

    // 1. REALISTIC MULTI-MAGNITUDE & SPECTRAL-COLOR STARFIELD (drifts at true daily sidereal rate LST!)
    if (effStarA > 0.02f) {
        double lstDeg = computeLocalSiderealDeg(hF);
        float shift = (float)(lstDeg / 360.0) * (float)W;
        for (const auto& s : stars) {
            float cx = s.ix - shift;
            while (cx < 0.0f) cx += W;
            while (cx >= W) cx -= W;
            // Atmospheric scintillation: lower stars near horizon twinkle slightly more; faint stars sparkle delicately!
            float lowAir = 0.75f + 0.50f * constrain(s.iy / (H * 0.65f), 0.0f, 1.0f);
            float twinkleAmp = (s.magClass == 2 ? 0.16f : (s.magClass == 1 ? 0.24f : 0.34f)) * lowAir;
            float a = constrain(s.baseA + fastSin(s.tm) * twinkleAmp, 0.08f, 1.0f) * effStarA;
            if (s.magClass == 2) {
                // Brilliant 1st-magnitude star: colored atmospheric halo + crisp bright core + delicate 4-point scintillation spikes!
                fillGlowAdd(fb, W, H, cx, s.iy, s.sz * 3.8f, s.r8, s.g8, s.b8, a * 0.44f);
                float spLen = s.sz * 2.8f;
                drawGradLineBlend(fb, W, H, cx - spLen, s.iy, cx + spLen, s.iy, s.color, 0.0f, a * 0.36f, 1.0f);
                drawGradLineBlend(fb, W, H, cx, s.iy - spLen, cx, s.iy + spLen, s.color, 0.0f, a * 0.36f, 1.0f);
                fillCircleBlend(fb, W, H, cx, s.iy, s.sz, s.color, a);
                fillCircleBlend(fb, W, H, cx, s.iy, s.sz * 0.48f, rgb565(255, 255, 255), a * 0.90f);
            } else if (s.magClass == 1) {
                // Medium 2nd-3rd magnitude star: subtle tinted glow + crisp star point
                fillGlowAdd(fb, W, H, cx, s.iy, s.sz * 2.4f, s.r8, s.g8, s.b8, a * 0.24f);
                fillCircleBlend(fb, W, H, cx, s.iy, s.sz, s.color, a);
            } else {
                // Delicate 4th-5th magnitude pinpoint star
                fillCircleBlend(fb, W, H, cx, s.iy, s.sz, s.color, a * 0.88f);
            }
        }
    }

    // 2. REAL BRIGHT PLANETS — STEADY NON-TWINKLING PLANETARY SHINE (synced to real daily Sunrise/Sunset twilight!)
    if (clearSkyFactor > 0.10f) {
        float venusVis = 0.0f, vx = 0.0f, vy = 0.0f;
        float eveStart = sunsetHour - 0.55f, eveEnd = fminf(23.95f, sunsetHour + 4.8f);
        float mrnStart = fmaxf(0.10f, sunriseHour - 3.2f), mrnEnd = sunriseHour + 0.45f;
        if (hF >= eveStart && hF <= eveEnd) {
            // Evening Star (宵の明星): glows prominently in the west sky after real sunset!
            float u = (hF - eveStart) / fmaxf(0.5f, eveEnd - eveStart);
            float fadeIn  = constrain((hF - eveStart) / 0.45f, 0.0f, 1.0f);
            float fadeOut = constrain((eveEnd - hF) / 0.65f, 0.0f, 1.0f);
            venusVis = fminf(fadeIn, fadeOut) * clearSkyFactor;
            vx = W * (0.76f + u * 0.16f);
            vy = H * (0.24f + u * 0.24f);
        } else if (hF >= mrnStart && hF <= mrnEnd) {
            // Morning Star (明けの明星): rises gracefully in the pre-dawn eastern sky before real sunrise!
            float u = (hF - mrnStart) / fmaxf(0.5f, mrnEnd - mrnStart);
            float fadeIn  = constrain((hF - mrnStart) / 0.55f, 0.0f, 1.0f);
            float fadeOut = constrain((mrnEnd - hF) / 0.55f, 0.0f, 1.0f);
            venusVis = fminf(fadeIn, fadeOut) * clearSkyFactor;
            vx = W * (0.10f + u * 0.16f);
            vy = H * (0.44f - u * 0.22f);
        }
        if (venusVis > 0.03f) {
            float vr = 3.1f * fmaxf(0.75f, S);
            float steady = 0.96f + 0.04f * fastSin(windOffset * 1.1f);
            float va = venusVis * steady;
            uint16_t venusCol = rgb565(255, 250, 224);
            fillGlowAdd(fb, W, H, vx, vy, vr * 5.8f, 255, 244, 206, va * 0.48f);
            fillGlowAdd(fb, W, H, vx, vy, vr * 2.8f, 255, 252, 236, va * 0.72f);
            float spL = vr * 4.4f;
            drawGradLineBlend(fb, W, H, vx, vy, vx - spL, vy, venusCol, va * 0.78f, 0.0f, fmaxf(1.0f, 1.3f * S));
            drawGradLineBlend(fb, W, H, vx, vy, vx + spL, vy, venusCol, va * 0.78f, 0.0f, fmaxf(1.0f, 1.3f * S));
            drawGradLineBlend(fb, W, H, vx, vy, vx, vy - spL, venusCol, va * 0.78f, 0.0f, fmaxf(1.0f, 1.3f * S));
            drawGradLineBlend(fb, W, H, vx, vy, vx, vy + spL, venusCol, va * 0.78f, 0.0f, fmaxf(1.0f, 1.3f * S));
            fillCircleBlend(fb, W, H, vx, vy, vr, venusCol, va);
            fillCircleBlend(fb, W, H, vx, vy, vr * 0.62f, rgb565(255, 255, 252), va);
        }

        // (b) 木星 (Jupiter) & 火星 (Mars) gliding across the real night span (Sunset -> Sunrise)!
        if (effStarA > 0.12f && isNightAt(hF)) {
            float nightLen = fmaxf(2.0f, 24.0f - (sunsetHour - sunriseHour));
            float sinceSet = (hF >= sunsetHour) ? (hF - sunsetHour) : (hF + 24.0f - sunsetHour);
            float nightArc = constrain(sinceSet / nightLen, 0.0f, 1.0f);
            if (nightArc >= 0.04f && nightArc <= 0.96f) {
                float jx = W * (0.18f + nightArc * 0.58f);
                float jy = H * (0.28f - sinf(nightArc * 3.1415926f) * 0.16f);
                float jr = 2.35f * fmaxf(0.75f, S);
                uint16_t jCol = rgb565(255, 240, 202);
                fillGlowAdd(fb, W, H, jx, jy, jr * 4.4f, 255, 236, 188, effStarA * 0.44f);
                drawGradLineBlend(fb, W, H, jx - jr * 3.0f, jy, jx + jr * 3.0f, jy, jCol, 0.0f, effStarA * 0.40f, 1.0f);
                drawGradLineBlend(fb, W, H, jx, jy - jr * 3.0f, jx, jy + jr * 3.0f, jCol, 0.0f, effStarA * 0.40f, 1.0f);
                fillCircleBlend(fb, W, H, jx, jy, jr, jCol, effStarA * 0.96f);
                fillCircleBlend(fb, W, H, jx, jy, jr * 0.55f, rgb565(255, 255, 246), effStarA);

                float mx = W * (0.64f - nightArc * 0.44f);
                float my = H * (0.36f - sinf(nightArc * 3.1415926f) * 0.12f);
                float mr = 1.95f * fmaxf(0.72f, S);
                uint16_t mCol = rgb565(255, 136, 88);
                fillGlowAdd(fb, W, H, mx, my, mr * 4.0f, 255, 128, 82, effStarA * 0.46f);
                fillCircleBlend(fb, W, H, mx, my, mr, mCol, effStarA * 0.94f);
                fillCircleBlend(fb, W, H, mx, my, mr * 0.48f, rgb565(255, 214, 186), effStarA * 0.85f);
            }
        }
    }
}

void NatureScene::drawConstellation(uint16_t* fb) {
    // REAL-WORLD DAILY CONSTELLATIONS — ALWAYS synced to live Date, Time, Latitude & Longitude (LST -> Alt/Az)!
    // Every clear night, all visible real constellations shine at their true sky coordinates with real star magnitudes & spectral colors,
    // shifting naturally ~4 min westward every day & marching from East (left) -> South (center) -> West (right) across the night!
    float clearSkyFactor = 1.0f - fminf(0.92f, cloudyBlend * 0.85f + fogBlend * 0.80f + rainSkyBlend * 0.85f + stormSkyBlend * 0.95f);
    float ecStarBoost = 0.0f;
    if (eclipse.active && !eclipse.isLunar) {
        float dTot = fabsf(eclipse.progress - 0.50f);
        ecStarBoost = constrain(1.0f - dTot / 0.14f, 0.0f, 1.0f) * 0.85f;
    }
    float skyDark = fmaxf(nightBlend, ecStarBoost);
    float baseVis = skyDark * clearSkyFactor;
    if (baseVis <= 0.04f && !(constellation.active && constellation.alpha > 0.02f)) return;

    double lstDeg = computeLocalSiderealDeg(currentHourFloat);

    // Authentic stellar spectral-type RGB colors (O/B icy blue, A/F white, G gold, K orange, M red-orange!)
    static const uint8_t SPEC_RGB[5][3] = {
        { 186, 218, 255 }, // 0: O/B (Sirius, Rigel, Spica, Vega, Bellatrix)
        { 246, 248, 255 }, // 1: A/F (Deneb, Altair, Castor, Procyon)
        { 255, 242, 198 }, // 2: G   (Capella, Sadr)
        { 255, 204, 140 }, // 3: K   (Aldebaran, Arcturus, Pollux, Dubhe)
        { 255, 148, 102 }  // 4: M   (Betelgeuse, Antares, Scheat, Gacrux)
    };
    uint16_t lineCol = rgb565(146, 188, 242);
    float trim = 5.5f * S;

    for (int ci = 0; ci < REAL_CONST_COUNT; ++ci) {
        const auto& rc = REAL_CONSTELLATIONS[ci];
        float px[8], py[8], pAlt[8], pExt[8];
        bool  pVis[8];
        int visCount = 0;
        float sumAlt = 0.0f;
        for (int s = 0; s < rc.starCount; ++s) {
            pVis[s] = projectStarToSky(rc.stars[s].raH, rc.stars[s].decDeg, lstDeg,
                                       px[s], py[s], pAlt[s], pExt[s]);
            if (pVis[s]) {
                visCount++;
                sumAlt += pAlt[s];
            }
        }
        if (visCount == 0) continue;

        bool isHighlighted = (constellation.active && constellation.alpha > 0.02f &&
                              (constellation.zodiacIdx == ci || constellation.alpha > 0.25f));
        float hiBoost = (constellation.active && constellation.zodiacIdx == ci) ? constellation.alpha : 0.0f;
        float effVis = fmaxf(baseVis, hiBoost * clearSkyFactor * 0.85f);
        if (effVis <= 0.03f) continue;

        // 1. Ultra-delicate gossamer constellation lines (subtle natural ~0.11 presence when high in dark sky,
        //    gently blooming up to ~0.34 when highlighted — NEVER pasted-on!)
        float avgAlt = sumAlt / (float)visCount;
        float naturalLineA = (visCount >= 3 && avgAlt >= 14.0f)
                                 ? (constrain((skyDark - 0.45f) / 0.55f, 0.0f, 1.0f) * clearSkyFactor * 0.12f)
                                 : 0.0f;
        float lineVis = fmaxf(naturalLineA, (isHighlighted ? (hiBoost * 0.34f + constellation.alpha * 0.10f) : 0.0f) * clearSkyFactor);
        if (lineVis > 0.015f) {
            for (int l = 0; l < rc.lineCount; ++l) {
                uint8_t i0 = rc.lines[l][0], i1 = rc.lines[l][1];
                if (!pVis[i0] || !pVis[i1]) continue;
                float dx = px[i1] - px[i0], dy = py[i1] - py[i0];
                float len = sqrtf(dx * dx + dy * dy);
                // Guard against panoramic wrap-around across edges
                if (len > trim * 2.2f && len < (float)W * 0.38f) {
                    float invL = 1.0f / len;
                    float ax = px[i0] + dx * invL * trim, ay = py[i0] + dy * invL * trim;
                    float bx = px[i1] - dx * invL * trim, by = py[i1] - dy * invL * trim;
                    float mx = (ax + bx) * 0.5f, my = (ay + by) * 0.5f;
                    float segA = lineVis * fminf(pExt[i0], pExt[i1]);
                    drawGradLineBlend(fb, W, H, ax, ay, mx, my, lineCol, segA * 0.25f, segA, 1.0f);
                    drawGradLineBlend(fb, W, H, mx, my, bx, by, lineCol, segA, segA * 0.25f, 1.0f);
                }
            }
        }

        // 2. Real astronomical constellation stars at their exact Alt/Az coordinates, true magnitude & spectral color!
        for (int s = 0; s < rc.starCount; ++s) {
            if (!pVis[s]) continue;
            const auto& st = rc.stars[s];
            uint8_t sp = st.spec < 5 ? st.spec : 1;
            uint8_t r8 = SPEC_RGB[sp][0], g8 = SPEC_RGB[sp][1], b8 = SPEC_RGB[sp][2];
            uint16_t sCol = rgb565(r8, g8, b8);

            // Visual magnitude -> realistic apparent brightness & radius (-1.46 Sirius .. 3.8 faintest)
            float magNorm = constrain((3.8f - st.mag) / 4.8f, 0.08f, 1.12f);
            float lowAir = 0.75f + 0.45f * (1.0f - constrain(pAlt[s] / 60.0f, 0.0f, 1.0f));
            float twAmp = (st.mag < 1.2f ? 0.14f : 0.24f) * lowAir;
            float twinkle = 0.84f + twAmp * fastSin(windOffset * (1.4f + (float)((ci * 7 + s) % 9) * 0.28f) + (float)(ci * 13 + s) * 1.7f);
            float sa = constrain(effVis * pExt[s] * (0.48f + 0.52f * magNorm) * twinkle, 0.0f, 1.0f);
            if (sa <= 0.03f) continue;

            float sr = (0.95f + magNorm * 1.55f) * fmaxf(0.70f, S);
            if (st.mag < 1.35f) {
                // True 1st-magnitude jewel (Sirius, Betelgeuse, Rigel, Vega, Capella, Arcturus, Aldebaran, Antares, Spica, Altair, Deneb!)
                fillGlowAdd(fb, W, H, px[s], py[s], sr * 4.2f, r8, g8, b8, sa * 0.46f);
                float spL = sr * 3.0f;
                drawGradLineBlend(fb, W, H, px[s] - spL, py[s], px[s] + spL, py[s], sCol, 0.0f, sa * 0.42f, 1.0f);
                drawGradLineBlend(fb, W, H, px[s], py[s] - spL, px[s], py[s] + spL, sCol, 0.0f, sa * 0.42f, 1.0f);
                fillCircleBlend(fb, W, H, px[s], py[s], sr, sCol, sa);
                fillCircleBlend(fb, W, H, px[s], py[s], sr * 0.50f, rgb565(255, 255, 255), sa * 0.92f);
            } else {
                fillGlowAdd(fb, W, H, px[s], py[s], sr * 2.6f, r8, g8, b8, sa * 0.26f);
                fillCircleBlend(fb, W, H, px[s], py[s], sr, sCol, sa * 0.92f);
            }
        }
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
            int yLim = min(H, y + stepY);
            for (int yy = y; yy < yLim; ++yy) {
                uint16_t* row = fb + yy * W;
                for (int xx = x; xx < xLim; ++xx) row[xx] = add565(row[xx], ar, ag, ab);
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

    if (eclipse.active && !eclipse.isLunar) {
        // ULTRA-RARE TOTAL SOLAR ECLIPSE + PEARLY CORONA + DOUBLE DIAMOND RING!
        float p = eclipse.progress; // 0.0..1.0; totality centered at 0.50 (0.41..0.59)
        // Moon glides smoothly across Sun from right-bottom to left-top!
        float offNorm = (0.50f - p) * 2.45f; // +1.22 -> 0.00 -> -1.22 solar radii * 2
        float mx = sx + offNorm * r * 1.95f;
        float my = sy + offNorm * r * 0.42f;
        float dist = sqrtf((mx - sx) * (mx - sx) + (my - sy) * (my - sy));
        float overlap = constrain(1.0f - dist / (2.0f * r), 0.0f, 1.0f);
        float totality = constrain((0.12f * r - dist) / (0.12f * r), 0.0f, 1.0f);

        // Diamond Ring peaks right at 2nd & 3rd contact (when lunar limb is just kissing solar edge!)
        float dr1 = expf(-powf((p - 0.415f) / 0.028f, 2.0f));
        float dr2 = expf(-powf((p - 0.585f) / 0.028f, 2.0f));
        float diamondStr = fmaxf(dr1, dr2);

        // 1. Pearly-white Solar Corona & graceful equatorial streamers during near-totality & totality!
        float coronaStr = constrain((overlap - 0.78f) / 0.22f, 0.0f, 1.0f);
        if (coronaStr > 0.02f) {
            fillGlowAdd(fb, W, H, sx, sy, r * 3.2f, 185, 212, 255, 0.44f * coronaStr * visAlpha);
            fillGlowAdd(fb, W, H, sx, sy, r * 2.1f, 240, 246, 255, 0.68f * coronaStr * visAlpha);
            // Delicate asymmetric coronal streamers radiating outward
            for (int k = 0; k < 12; ++k) {
                float ang = k * (6.2831853f / 12.0f) + 0.18f;
                float lenMul = ((k % 6 == 0 || k % 6 == 1) ? 2.55f : 1.72f) + 0.12f * fastSin(eclipse.twinklePhase * 0.4f + k);
                float x1 = sx + cosf(ang) * (r * 1.02f), y1 = sy + sinf(ang) * (r * 1.02f);
                float x2 = sx + cosf(ang) * (r * lenMul), y2 = sy + sinf(ang) * (r * lenMul);
                drawGradLineBlend(fb, W, H, x1, y1, x2, y2, rgb565(228, 240, 255), 0.55f * coronaStr * visAlpha, 0.0f, fmaxf(2.0f, 3.8f * S));
            }
        }

        // 2. Solar disc (dims smoothly as totality approaches)
        float sunGlow = (1.0f - totality * 0.92f) * visAlpha;
        if (sunGlow > 0.04f) {
            fillGlowAdd(fb, W, H, sx, sy, r * 2.3f, 255, 195, 60, 0.75f * sunGlow);
            fillCircleBlend(fb, W, H, sx, sy, r, rgb565(255, 220, 48), sunGlow);
            fillCircleBlend(fb, W, H, sx, sy, r * 0.85f, rgb565(255, 246, 175), 0.55f * sunGlow);
        } else {
            // Thin glowing inner corona ring & rosy solar prominences around the eclipsed limb!
            fillCircleBlend(fb, W, H, sx, sy, r * 1.05f, rgb565(246, 250, 255), 0.92f * visAlpha);
            fillCircleBlend(fb, W, H, sx + r * 0.76f, sy - r * 0.68f, 3.2f * S, rgb565(255, 96, 152), 0.85f * totality);
            fillCircleBlend(fb, W, H, sx - r * 0.88f, sy + r * 0.48f, 2.8f * S, rgb565(255, 108, 162), 0.80f * totality);
        }

        // 3. Jet-black Moon silhouette eclipsing the Sun!
        uint16_t darkMoonC = lerp565(skyLut[constrain((int)sy, 0, H - 1)], rgb565(6, 10, 22), 0.78f);
        fillCircleBlend(fb, W, H, mx, my, r * 1.015f, darkMoonC, visAlpha);

        // 4. DAZZLING DIAMOND RING EFFECT (brilliant white-gold jewel + 6-point star flare right on the limb!)
        if (diamondStr > 0.04f) {
            float dAng = (dr1 >= dr2) ? (3.1415926f + 0.21f) : 0.21f; // Leading limb on ingress, trailing limb on egress!
            float dx = sx + cosf(dAng) * r * 1.01f;
            float dy = sy + sinf(dAng) * r * 1.01f;
            float pulse = 0.88f + 0.12f * fastSin(eclipse.twinklePhase * 2.2f);
            float ds = diamondStr * pulse * visAlpha;
            fillGlowAdd(fb, W, H, dx, dy, r * 1.55f * ds, 255, 250, 220, 0.92f * ds);
            fillGlowAdd(fb, W, H, dx, dy, r * 0.68f * ds, 255, 255, 255, 0.98f * ds);
            fillCircleBlend(fb, W, H, dx, dy, (4.5f + 5.5f * ds) * S, rgb565(255, 255, 248), ds);
            // 6 crisp diffraction star spikes!
            for (int sp = 0; sp < 6; ++sp) {
                float sa = sp * (3.1415926f / 3.0f) + 0.25f;
                float sLen = r * ((sp & 1) ? 1.05f : 1.75f) * ds;
                drawGradLineBlend(fb, W, H, dx, dy, dx + cosf(sa) * sLen, dy + sinf(sa) * sLen,
                                  rgb565(255, 252, 236), 0.95f * ds, 0.0f, fmaxf(1.4f, 2.2f * S));
                drawGradLineBlend(fb, W, H, dx, dy, dx - cosf(sa) * sLen, dy - sinf(sa) * sLen,
                                  rgb565(255, 252, 236), 0.95f * ds, 0.0f, fmaxf(1.4f, 2.2f * S));
            }
        }
        return;
    }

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

    // Real astronomical lunar phase is continuously synced via Jean Meeus Ch. 47 in NatureScene::update()!
    // ULTRA-RARE TOTAL LUNAR ECLIPSE (皆既月食 / COPPER-RED BLOOD MOON)!
    bool isLunarEc = (eclipse.active && eclipse.isLunar);
    float effPhase = isLunarEc ? 0.5f : moonPhase;

    // Illumination fraction: 0=new moon, 0.5=full moon, 1=new moon
    float illum = 0.5f * (1.0f - cosf(effPhase * 6.2831853f));
    if (illum < 0.015f) return; // True New Moon is virtually invisible!

    float r = moonRadius;
    // Northern Hemisphere: waxing moon is lit on RIGHT, waning on LEFT; Southern Hemisphere is mirrored!
    bool litRight = isSouthernHem ? (effPhase >= 0.5f) : (effPhase < 0.5f);

    // Earth's curved umbra shadow sweeping across the Full Moon during Total Lunar Eclipse!
    float umbraX = mx + (0.50f - eclipse.progress) * (r * 4.4f);
    float umbraY = my + (0.50f - eclipse.progress) * (r * 0.6f);
    float umbraR = r * 1.38f;
    float bloodTotality = isLunarEc ? constrain(1.0f - fabsf(eclipse.progress - 0.50f) / 0.22f, 0.0f, 1.0f) : 0.0f;

    // Draw ONLY the illuminated lunar phase + atmospheric halo radiating ONLY from the lit limb!
    // Unlit side of the Moon is 100% untouched transparent night sky (zero shadow disc, zero round glow behind dark side!)
    uint16_t moonLit   = rgb565(250, 248, 236);
    uint16_t moonMaria = rgb565(224, 220, 206);
    uint16_t moonTerm  = rgb565(198, 198, 190);
    uint16_t bloodLit  = rgb565(196, 62, 34);
    uint16_t bloodDark = rgb565(112, 28, 18);

    // Terminator cosine: +1 at new moon, 0 at quarter, -1 at full moon
    float cosPhase = cosf(effPhase * 6.2831853f);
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
            if (litRight) {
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

                float outerDist = litRight ? (litRightF - fx) : (fx - litLeftF);
                float termDist  = litRight ? (fx - litLeftF) : (litRightF - fx);
                float outerAA   = constrain(outerDist + 0.55f, 0.0f, 1.0f);
                // Smoothly dissolves to 0.0 right at the terminator line so zero dark disc or harsh edge ever shows!
                float termFade  = constrain(termDist / fmaxf(2.0f, discDx * 0.16f), 0.0f, 1.0f);
                float alpha     = outerAA * termFade * visAlpha;
                if (alpha <= 0.01f) continue;

                float nx = dx * invR;
                float maria = 0.5f + 0.5f * fastSin(nx * 5.2f + ny * 3.1f + 0.8f) * fastSin(nx * 3.4f - ny * 4.8f + 1.5708f);
                uint16_t col = (maria > 0.66f) ? moonMaria : moonLit;
                if (termFade < 0.92f) col = lerp565(moonTerm, col, termFade);
                if (isLunarEc) {
                    // Earth's curved umbra shadow turns eclipsed portion deep coppery-crimson Blood Moon!
                    float udx = fx - umbraX, udy = ((float)y + 0.5f) - umbraY;
                    float uDist = sqrtf(udx * udx + udy * udy);
                    float inUmbra = constrain((umbraR - uDist) / (r * 0.28f), 0.0f, 1.0f);
                    if (inUmbra > 0.01f) {
                        uint16_t bCol = (maria > 0.66f) ? bloodDark : bloodLit;
                        col = lerp565(col, bCol, inUmbra * 0.94f);
                    }
                }

                uint8_t a32 = (uint8_t)constrain((int)(alpha * 32.0f + 0.5f), 0, 32);
                if (a32 >= 32) row[x] = col;
                else if (a32 > 0) row[x] = blend565_32(row[x], col, a32);
            } else if (d2 < rGlow2 && (((x | y) & 1) == 0)) {
                // Soft outer moonlight glow ONLY radiating off the illuminated limb (2x2 fast block, zero sqrtf!)
                float radial = 1.0f - (d2 - r2) / fmaxf(1.0f, rGlow2 - r2);
                if (radial <= 0.0f) continue;
                float litSideCos = (litRight ? dx : -dx) * invR * 0.72f;
                float sideMask = constrain((litSideCos - cosPhase * 0.85f) / fmaxf(0.35f, 1.0f - cosPhase * 0.85f), 0.0f, 1.0f);
                float g = radial * radial * sideMask * (0.14f + 0.24f * illum) * visAlpha * (1.0f - bloodTotality * 0.45f);
                if (g <= 0.008f) continue;
                uint8_t ar = (uint8_t)((225.0f - 10.0f * bloodTotality) * g);
                uint8_t ag = (uint8_t)((238.0f - 170.0f * bloodTotality) * g);
                uint8_t ab = (uint8_t)((255.0f - 210.0f * bloodTotality) * g);
                uint16_t litC = add565(row[x], ar, ag, ab);
                row[x] = litC;
                if (x + 1 <= x1) row[x + 1] = litC;
                if (y + 1 <= y1) {
                    uint16_t* row2 = row + W;
                    row2[x] = litC;
                    if (x + 1 <= x1) row2[x + 1] = litC;
                }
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

    // Natural alpine snow palette: subtle gentle cool-blue gully shading (NO harsh half-split contrast!)
    uint16_t snowSun   = lerp565(rgb565(248, 251, 255), rgb565(172, 194, 218), nightBlend * 0.72f);
    uint16_t snowShade = lerp565(rgb565(224, 234, 246), rgb565(138, 160, 188), nightBlend * 0.74f);
    // Softer rock contrast as well so mountains blend organically
    mtn1Shade = lerp565(mtn1Sun, rgb565(24, 28, 40), 0.18f);
    mtn2Shade = lerp565(mtn2Sun, rgb565(28, 32, 44), 0.16f);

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

    // Distant alpine peaks naturally keep winter snowcaps even on clear sunny winter days,
    // while local ground/meadow/roof/tree snow strictly reflects real fallen snowLevel!
    float mtnSnow = fmaxf(snowLevel, (activeSeason == SEASON_WINTER) ? 0.38f : 0.0f);
    float capF    = constrain(mtnSnow * 1.12f, 0.0f, 0.96f);
    float frostF  = constrain((mtnSnow - 0.12f) * 0.58f, 0.0f, 0.52f);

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
            int len = x1 - x + 1;
            if (len >= 8) {
                while ((x & 3) && x <= x1) row[x++] = c;
                uint32_t c32 = ((uint32_t)c << 16) | c;
                uint64_t c64 = ((uint64_t)c32 << 32) | c32;
                uint64_t* p64 = (uint64_t*)(row + x);
                int quads = (x1 - x + 1) >> 2;
                for (int k = 0; k < quads; ++k) p64[k] = c64;
                x += quads << 2;
            }
            while (x <= x1) row[x++] = c;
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

void NatureScene::drawOvercastCanopy(uint16_t* fb) {
    // Baked directly into skyLut[y] inside updateSkyLut() for 0.0ms zero-overdraw performance!
    (void)fb;
}

void NatureScene::drawHouse(uint16_t* fb, bool isNight) {
    float s = house.scale, x = house.x, y = house.y;
    uint16_t wallCol    = lerp565(rgb565(236, 228, 216), rgb565( 56,  40,  34), nightBlend);
    uint16_t wall2Col   = lerp565(rgb565(242, 236, 226), rgb565( 62,  45,  38), nightBlend);
    uint16_t wallShade  = lerp565(rgb565(210, 200, 188), rgb565( 42,  30,  26), nightBlend);
    uint16_t roofCol    = lerp565(rgb565(174,  50,  46), rgb565( 38,  22,  18), nightBlend);
    uint16_t roofTrim   = lerp565(rgb565(138,  38,  36), rgb565( 28,  16,  14), nightBlend);
    uint16_t chimneyCol = lerp565(rgb565(132,  60,  54), rgb565( 32,  20,  16), nightBlend);
    uint16_t chimneyRim = lerp565(rgb565(104,  46,  42), rgb565( 24,  15,  12), nightBlend);
    uint16_t doorCol    = lerp565(rgb565(146, 102,  80), rgb565( 68,  44,  36), nightBlend);
    uint16_t frameCol   = lerp565(rgb565(116,  92,  80), rgb565( 34,  24,  18), nightBlend);
    uint16_t woodTrim   = lerp565(rgb565(136,  96,  72), rgb565( 46,  32,  24), nightBlend);

    // 0. True ground-plane parallel-ray cast shadow for the 2-story house (welded 100% flush to foundation line y!)
    {
        float sa, dxH, dyH;
        getCastShadowParams(sa, dxH, dyH, x);
        if (sa > 0.015f) {
            float hWall = 34.0f * s;
            float hPeak = 48.0f * s;
            float wx = dxH * hWall, wy = dyH * hWall;
            float px = dxH * hPeak, py = dyH * hPeak;
            uint16_t shCol = lerp565(rgb565(12, 22, 16), rgb565(6, 12, 22), nightBlend * 0.72f);
            // Single convex 5-vertex gabled house shadow flush along the exact foundation (x-48*s .. x+48*s, y)
            float hx[5] = {
                x - 48.0f * s, x + 48.0f * s,
                x + 48.0f * s + wx, x + px, x - 48.0f * s + wx
            };
            float hy[5] = {
                y, y,
                y + wy, y + py, y + wy
            };
            fillPolygonBlend(fb, W, H, hx, hy, 5, shCol, constrain(sa * 0.72f, 0.0f, 0.30f));
        }
    }

    // 1. Sturdy brick chimney on 2nd-story right roof slope (Santa climbs down & up right here!)
    int chX = (int)(x + 17.5f * s), chY = (int)(y - 107.0f * s), chW = max(6, (int)(13 * s)), chH = max(8, (int)(28 * s));
    fillRectBlend(fb, W, H, chX, chY, chW, chH, chimneyCol, 255);
    fillRectBlend(fb, W, H, chX - max(1, (int)(1.2f * s)), chY, chW + max(2, (int)(2.4f * s)), max(2, (int)(3.0f * s)), chimneyRim, 255);

    // 2. Two-Story Wall Bodies: 1F (y - 48*s .. y) + 2F (y - 84*s .. y - 48*s) + stone foundation
    fillRectBlend(fb, W, H, (int)(x - 48 * s), (int)(y - 48 * s), (int)(96 * s), (int)(48 * s), wallCol, 255);
    fillRectBlend(fb, W, H, (int)(x - 46 * s), (int)(y - 84 * s), (int)(92 * s), (int)(36 * s), wall2Col, 255);
    fillRectBlend(fb, W, H, (int)(x - 48 * s), (int)(y - 4.5f * s), (int)(96 * s), max(2, (int)(4.5f * s)), wallShade, 255);

    // Decorative wooden mid-floor belt course & cozy 2F eave shadow separating 1st & 2nd floor
    fillRectBlend(fb, W, H, (int)(x - 50 * s), (int)(y - 49.5f * s), (int)(100 * s), max(2, (int)(3.2f * s)), woodTrim, 255);
    fillRectBlend(fb, W, H, (int)(x - 48 * s), (int)(y - 46.3f * s), (int)(96 * s), max(1, (int)(2.0f * s)), wallShade, 220);

    // 3. Pitched 2-Story Roof Triangle (eaves at y - 83*s up to peak at y - 114*s!)
    float rx[3] = { x - 58 * s, x, x + 58 * s };
    float ry[3] = { y - 82.5f * s, y - 114.5f * s, y - 82.5f * s };
    fillPolygonBlend(fb, W, H, rx, ry, 3, roofCol, 1.0f);
    drawLineBlend(fb, W, H, x - 58 * s, y - 82.5f * s, x + 58 * s, y - 82.5f * s, roofTrim, 0.95f, fmaxf(1.5f, 2.2f * s));

    if (snowLevel > 0.22f) {
        // Organic rounded snowdrift blanket draped over 2F roof eaves & chimney rim
        uint16_t roofSnowTop   = lerp565(rgb565(248, 252, 255), rgb565(172, 194, 218), nightBlend * 0.72f);
        uint16_t roofSnowShade = lerp565(rgb565(198, 214, 232), rgb565(106, 128, 156), nightBlend * 0.74f);
        float snowA = constrain((snowLevel - 0.22f) * 1.25f, 0.0f, 0.96f);
        float thick = (2.4f + 2.8f * snowA) * s;
        drawLineBlend(fb, W, H, x - 57 * s, y - 81.8f * s, x, y - 113.0f * s, roofSnowShade, snowA * 0.85f, thick * 1.05f);
        drawLineBlend(fb, W, H, x, y - 113.0f * s, x + 57 * s, y - 81.8f * s, roofSnowShade, snowA * 0.85f, thick * 1.05f);
        for (int i = 0; i <= 7; ++i) {
            float t = (float)i / 7.0f;
            float lx = x - 56 * s + t * 56 * s;
            float ly = y - 83.0f * s - t * 31.5f * s;
            float rpx = x + t * 56 * s;
            float rpy = y - 114.5f * s + t * 31.5f * s;
            float puffR = thick * (0.72f + 0.20f * sinf(i * 1.9f));
            fillEllipseRot(fb, W, H, lx, ly - puffR * 0.22f, puffR * 1.32f, puffR * 0.78f, -0.52f, roofSnowTop, snowA);
            fillEllipseRot(fb, W, H, rpx, rpy - puffR * 0.22f, puffR * 1.32f, puffR * 0.78f,  0.52f, roofSnowTop, snowA);
        }
        // Chimney snow rim (split cleanly while Santa is climbing in/out!)
        if (!(santa.active && (santa.phase == 3 || santa.phase == 5))) {
            fillEllipseRot(fb, W, H, x + 24.0f * s, y - 107.5f * s, 7.6f * s, (1.5f + 1.5f * snowA) * s, 0.0f, roofSnowTop, snowA);
        }
    }

    bool rainyOrSnow = isRainyWeather() || (weather == WEATHER_SNOW);
    bool fishIndoorCel = (fishing.active && fishing.stage == 12);
    bool isSleepingNow = isFamilyAwayByCar() || ((currentHourFloat >= 22.0f || currentHourFloat < 5.5f) && !house.christmasMorningActive && !santa.santaInHouse && house.residents.empty() && !carEvent.visitorInside && !house.tvPowerOn && house.tvRemoteState == 0 && !fishIndoorCel);
    bool isMealNow = !isSleepingNow && ((currentHourFloat >= 7.0f && currentHourFloat < 8.0f) ||
                                        (currentHourFloat >= 12.0f && currentHourFloat < 13.0f) ||
                                        (currentHourFloat >= 18.5f && currentHourFloat < 19.75f));
    bool glowOn = !isSleepingNow && (isNight || nightBlend > 0.35f || rainyOrSnow || isMealNow || carEvent.visitorInside || house.christmasMorningActive || santa.santaInHouse || fishIndoorCel) && house.isLightsOn;
    uint16_t winDayCol = (cloudyBlend > 0.5f) ? rgb565(126, 152, 174) : rgb565(135, 206, 235);
    uint16_t winCol = glowOn ? rgb565(255, 234, 128) : ((isNight || nightBlend > 0.5f) ? rgb565(24, 18, 16) : winDayCol);
    uint16_t curtainCol = lerp565(rgb565(186, 86, 72), rgb565(120, 52, 46), nightBlend * 0.5f);
    uint16_t curtain2Col = lerp565(rgb565(92, 146, 186), rgb565(56, 86, 118), nightBlend * 0.5f);
    float cClose = constrain(house.curtainCloseAmt, 0.0f, 1.0f);
    bool curtainMoving = (fabsf(house.curtainCloseAmt - house.curtainTarget) > 0.04f);

    // STRICT 3-PERSON FAMILY SINGLE-LOCATION TRACKER driven by smooth indoor walker (ZERO TELEPORTATION & ZERO CLONES!):
    // memberRoom[m] reflects each member's ACTUAL current room (0 while outside/balcony/walking in hallway or stairs)!
    uint8_t memberRoom[3] = {
        (uint8_t)max((int8_t)0, house.indoor[0].curRoom),
        (uint8_t)max((int8_t)0, house.indoor[1].curRoom),
        (uint8_t)max((int8_t)0, house.indoor[2].curRoom)
    };
    if (isSleepingNow) {
        memberRoom[0] = memberRoom[1] = memberRoom[2] = 0;
    }

    // Unified True-Shape Indoor Person Renderer with Authentic Side-Profile & Seated Living Postures!
    // - Only pose==0 (actually pulling the curtain) faces the window; all daily-life activities face sideways INTO the room!
    // - isSilhouette=true (behind closed curtains): soft backlit shadow showing unmistakable side-profile posture, seated lap, book/mug/cooking!
    auto drawIndoorPerson = [&](float px, float floorY, ResidentStyle st, float pScale, bool isSilhouette,
                                float dirSign, uint8_t pose, float t, float alpha = 0.86f,
                                uint16_t customTop = 0, uint16_t customHair = 0, bool longHair = false,
                                bool isSeated = false) {
        float sc = pScale * s * (st == STYLE_CHILD ? 0.74f : (st == STYLE_MOM ? 0.92f : 1.0f));
        uint16_t silC = rgb565(46, 30, 24);
        uint16_t skinC = isSilhouette ? silC : lerp565(rgb565(252, 214, 184), rgb565(196, 164, 142), nightBlend * 0.3f);
        uint16_t hairC = isSilhouette ? silC : (customHair ? customHair : ((st == STYLE_MOM) ? rgb565(96, 56, 36) : rgb565(52, 38, 30)));
        uint16_t topC  = isSilhouette ? silC : (customTop ? customTop : ((st == STYLE_DAD) ? rgb565(78, 134, 168)
                                              : ((st == STYLE_MOM) ? rgb565(238, 134, 152) : rgb565(106, 186, 238))));
        float a = isSilhouette ? (alpha * 0.70f) : alpha;

        // Side-profile whenever dirSign != 0 (daily life inside room, NEVER staring out a closed curtain!)
        bool isProfile = (fabsf(dirSign) >= 0.35f) && (pose != 0);
        float pDir = (dirSign >= 0.0f) ? 1.0f : -1.0f;

        // Natural living posture lean & seated drop!
        float seatDrop = isSeated ? (1.8f * sc) : 0.0f;
        float leanX = 0.0f, headTiltY = 0.0f;
        if (isProfile) {
            if (pose == 1)      { leanX = pDir * 1.45f * sc; headTiltY = 0.75f * sc; } // Leaning over book/study desk
            else if (pose == 4) { leanX = pDir * 1.15f * sc; headTiltY = 0.45f * sc; } // Attentively cooking/stirring
            else if (pose == 2) { leanX = pDir * 0.75f * sc; headTiltY = 0.25f * sc; } // Dining / sipping tea
            else if (isSeated && (pose == 5 || pose == 7)) { leanX = -pDir * 0.55f * sc; } // Relaxed recline on sofa watching TV!
            else if (pose == 6) { leanX = pDir * 0.70f * sc; } // Walking naturally across room
        }

        float hipX = px;
        float hipY = floorY - 1.5f * sc + seatDrop * 0.55f;
        float shX  = px + leanX * 0.65f;
        float shY  = floorY - 7.8f * sc + seatDrop;
        float hdX  = px + leanX + (isProfile ? pDir * 0.45f * sc : 0.0f);
        float hdY  = floorY - 11.4f * sc + seatDrop + headTiltY;
        float headR = (st == STYLE_CHILD ? 2.85f : 2.65f) * sc;
        float baseChestW = (st == STYLE_DAD ? 2.7f : (st == STYLE_MOM ? 2.3f : 2.1f)) * sc;
        float chestW = isProfile ? (baseChestW * 0.70f) : baseChestW;
        float waistW = isProfile ? (baseChestW * 0.78f) : (st == STYLE_MOM || longHair ? 3.0f * sc : baseChestW * 1.05f);

        // Seated lap / thighs projecting forward in profile so seated people clearly sit on chairs/sofa!
        if (isSeated && isProfile) {
            float lapX = hipX + pDir * 3.8f * sc;
            float lapY = hipY + 0.4f * sc;
            drawLineBlend(fb, W, H, hipX, hipY + 0.5f * sc, lapX, lapY, topC, a, fmaxf(1.6f, 2.2f * sc));
            drawLineBlend(fb, W, H, lapX, lapY, lapX + pDir * 0.3f * sc, floorY, topC, a, fmaxf(1.3f, 1.8f * sc));
        }

        // Torso (slim angled side-profile when facing left/right inside room; front trapezoid only when facing window)
        float tx[4] = { shX - chestW, shX + chestW, hipX + waistW, hipX - waistW };
        float ty[4] = { shY - 0.3f * sc, shY - 0.3f * sc, hipY + 1.5f * sc, hipY + 1.5f * sc };
        fillPolygonBlend(fb, W, H, tx, ty, 4, topC, a);
        // Neck
        drawLineBlend(fb, W, H, shX, shY, hdX, hdY + 1.8f * sc, skinC, a, fmaxf(1.0f, 1.5f * sc));

        // Hair: in side-profile, long hair sweeps ONLY behind the head (unmistakable facing direction even in silhouette!)
        if (st == STYLE_MOM || longHair) {
            if (isProfile) {
                fillEllipseRot(fb, W, H, hdX - pDir * 2.1f * sc, hdY + 1.3f * sc, 1.45f * sc, 3.1f * sc, pDir * 0.22f, hairC, a);
                fillCircleBlend(fb, W, H, hdX - pDir * 2.4f * sc, hdY - 0.4f * sc, 1.25f * sc, hairC, a);
            } else {
                fillEllipseRot(fb, W, H, hdX - 2.1f * sc, hdY + 1.2f * sc, 1.3f * sc, 3.0f * sc,  0.14f, hairC, a);
                fillEllipseRot(fb, W, H, hdX + 2.1f * sc, hdY + 1.2f * sc, 1.3f * sc, 3.0f * sc, -0.14f, hairC, a);
            }
        }
        // Head + subtle side-profile nose/face contour + top hair
        fillCircleBlend(fb, W, H, hdX, hdY, headR, skinC, a);
        if (isProfile) {
            // Subtle recognizable side-profile nose/brow bump facing INTO the room!
            fillCircleBlend(fb, W, H, hdX + pDir * (headR * 0.84f), hdY + 0.15f * sc, fmaxf(0.7f, 0.95f * sc), skinC, a);
            fillUpperSemiCircle(fb, W, H, hdX - pDir * 0.25f * sc, hdY - 0.85f * sc, headR * 1.08f, hairC, a);
        } else {
            fillUpperSemiCircle(fb, W, H, hdX, hdY - 0.85f * sc, headR * 1.10f, hairC, a);
        }
        if (!isSilhouette) {
            // Crisp little eyes when room is visible through open curtain!
            if (!isProfile) {
                fillCircleBlend(fb, W, H, hdX - 0.9f * sc, hdY + 0.1f * sc, fmaxf(0.55f, 0.55f * sc), rgb565(30, 24, 24), a);
                fillCircleBlend(fb, W, H, hdX + 0.9f * sc, hdY + 0.1f * sc, fmaxf(0.55f, 0.55f * sc), rgb565(30, 24, 24), a);
            } else {
                fillCircleBlend(fb, W, H, hdX + pDir * 1.35f * sc, hdY, fmaxf(0.55f, 0.55f * sc), rgb565(30, 24, 24), a);
            }
        }

        // Expressive, natural human pose arms & daily-life props (clearly visible even in silhouette behind curtains!)
        float armW = fmaxf(1.1f, 1.45f * sc);
        if (pose == 0) {
            // Pulling/opening curtains with both hands (ONLY while curtains are actively moving!)
            float spread = (1.0f - cClose) * 4.5f * sc + 1.6f * sc;
            drawLineBlend(fb, W, H, shX - chestW * 0.8f, shY, shX - spread, shY - 2.4f * sc, topC, a, armW);
            drawLineBlend(fb, W, H, shX + chestW * 0.8f, shY, shX + spread, shY - 2.4f * sc, topC, a, armW);
        } else if (pose == 1) {
            // Reading a book / studying at desk in side-profile (with visible held book & gentle page turn!)
            float page = (fmodf(t, 4.2f) > 3.5f) ? sinf(((fmodf(t, 4.2f) - 3.5f) / 0.7f) * 3.14159f) : 0.0f;
            float bx = shX + pDir * 3.8f * sc, by = shY + 2.8f * sc;
            drawLineBlend(fb, W, H, shX + pDir * 0.8f * sc, shY + 0.6f * sc, bx, by, topC, a, armW);
            uint16_t bookC = isSilhouette ? silC : rgb565(245, 240, 224);
            drawLineBlend(fb, W, H, bx - pDir * 0.8f * sc, by - 2.0f * sc, bx, by, bookC, a, fmaxf(1.1f, 1.4f * sc));
            drawLineBlend(fb, W, H, bx, by, bx + pDir * 2.2f * sc, by - 1.9f * sc - page * 1.4f * sc, bookC, a, fmaxf(1.1f, 1.4f * sc));
        } else if (pose == 2) {
            // Dining / raising warm mug to sip tea/coffee in side-profile!
            float scy = fmodf(t, 5.2f);
            float lift = (scy > 1.8f && scy < 3.6f) ? sinf(((scy - 1.8f) / 1.8f) * 3.14159f) : 0.0f;
            float mx = shX + pDir * (3.7f - lift * 1.5f) * sc;
            float my = shY + (3.0f - lift * 3.2f) * sc;
            drawLineBlend(fb, W, H, shX + pDir * 0.8f * sc, shY + 0.6f * sc, mx, my, topC, a, armW);
            uint16_t mugC = isSilhouette ? silC : rgb565(248, 242, 232);
            fillRectBlend(fb, W, H, (int)(mx - 0.8f * sc), (int)(my - 1.0f * sc), max(2, (int)(1.9f * sc)), max(2, (int)(1.9f * sc)), mugC, isSilhouette ? 175 : 235);
        } else if (pose == 3) {
            // Cozy side-profile stretch (arms sweeping upward & slightly back in profile!)
            float scy = fmodf(t, 5.6f);
            float stA = (scy > 1.5f && scy < 4.1f) ? sinf(((scy - 1.5f) / 2.6f) * 3.14159f) : 0.0f;
            if (isProfile) {
                drawLineBlend(fb, W, H, shX, shY, shX + pDir * (2.2f - stA * 1.4f) * sc, shY + (2.6f - stA * 7.6f) * sc, topC, a, armW);
            } else {
                drawLineBlend(fb, W, H, shX - chestW * 0.8f, shY, shX - (3.2f + stA * 1.2f) * sc, shY + (3.4f - stA * 8.2f) * sc, topC, a, armW);
                drawLineBlend(fb, W, H, shX + chestW * 0.8f, shY, shX + (3.2f + stA * 1.2f) * sc, shY + (3.4f - stA * 8.2f) * sc, topC, a, armW);
            }
        } else if (pose == 4) {
            // Cooking / stirring pot at kitchen counter in side-profile (+ gentle steam!)
            float stir = sinf(t * 3.8f) * 1.3f * sc;
            float hx = shX + pDir * 4.4f * sc + stir, hy = shY + 2.4f * sc;
            drawLineBlend(fb, W, H, shX + pDir * 0.8f * sc, shY + 0.6f * sc, hx, hy, topC, a, armW);
            // Ladle / utensil + subtle rising warm steam wisp!
            drawLineBlend(fb, W, H, hx, hy, hx + pDir * 1.4f * sc, hy + 1.8f * sc, topC, a, fmaxf(1.0f, 1.0f * sc));
        } else if (pose == 6) {
            // Natural walking arm swing across room in profile!
            float sw = sinf(t) * 2.6f * sc;
            drawLineBlend(fb, W, H, shX, shY + 0.5f * sc, shX - sw, shY + 4.0f * sc, topC, a, armW);
            drawLineBlend(fb, W, H, shX, shY + 0.5f * sc, shX + sw, shY + 4.0f * sc, topC, a, armW);
        } else if (pose == 7) {
            // Pointing a sleek handheld TV Remote Control ("リモコン") right at the TV!
            float raise = sinf(constrain(t / 1.25f, 0.0f, 1.0f) * 3.1415926f);
            float hx = shX + pDir * (2.6f + 2.6f * raise) * sc;
            float hy = shY + (2.6f - 2.0f * raise) * sc;
            drawLineBlend(fb, W, H, shX + pDir * 0.8f * sc, shY + 0.6f * sc, hx, hy, topC, a, armW);
            fillCircleBlend(fb, W, H, hx, hy, fmaxf(0.8f, 0.9f * sc), skinC, a);
            if (!isSilhouette) {
                float rxEnd = hx + pDir * 2.6f * sc;
                drawLineBlend(fb, W, H, hx - pDir * 0.4f * sc, hy, rxEnd, hy - 0.3f * sc, rgb565(26, 30, 38), a, fmaxf(1.2f, 1.35f * sc));
                if (t >= 0.45f && t <= 0.80f) {
                    float irP = (t - 0.45f) / 0.35f;
                    fillCircleBlend(fb, W, H, rxEnd + pDir * 0.4f * sc, hy - 0.3f * sc, fmaxf(0.8f, 0.9f * sc), rgb565(255, 86, 86), 0.95f * (1.0f - irP * 0.5f));
                    drawLineBlend(fb, W, H, rxEnd + pDir * (1.4f + irP * 2.6f) * sc, hy - 1.3f * sc,
                                  rxEnd + pDir * (1.4f + irP * 2.6f) * sc, hy + 0.7f * sc, rgb565(255, 198, 128), 0.82f * (1.0f - irP), 1.0f);
                }
            }
        } else {
            // Relaxed seated watching TV or warm chatting gesture in profile!
            float nod = fmaxf(0.0f, sinf(t * 1.6f + px * 0.1f));
            drawLineBlend(fb, W, H, shX + pDir * 0.8f * sc, shY + 0.6f * sc, shX + pDir * 3.5f * sc, shY + (3.2f - nod * 1.4f) * sc, topC, a, armW);
        }
    };

    // Smoothly draws a family member at their live walking roomX inside a window (soft doorway fade at hallway edge!)
    auto drawRoomMember = [&](float wx, int ww, float fy, ResidentStyle st, float pScale, bool isSil,
                              float idleDir, uint8_t idlePose, float idleT, float baseAlpha, bool isSeated = false) {
        const auto& im = house.indoor[(int)st % 3];
        float rx = im.roomX;
        float edgeFade = constrain(fminf((rx + 0.04f) / 0.18f, (1.04f - rx) / 0.18f), 0.0f, 1.0f);
        if (edgeFade <= 0.03f) return;
        float drawX = wx + constrain(rx, 0.10f, 0.90f) * (float)ww;
        float bob = im.isWalking ? (fabsf(sinf(im.walkAnim)) * 0.95f * s) : 0.0f;
        float dir = im.isWalking ? im.faceDir : idleDir;
        uint8_t pose = im.isWalking ? 6 : idlePose;
        float tArg = im.isWalking ? im.walkAnim : idleT;
        bool seatedNow = isSeated && !im.isWalking;
        drawIndoorPerson(drawX, fy - bob, st, pScale, isSil, dir, pose, tArg, baseAlpha * edgeFade, 0, 0, false, seatedNow);
    };

    // Animated Curtain Overlay Helper — ALWAYS drawn IN FRONT of indoor people & furniture for true physical depth!
    // When lit & closed: translucent backlit cloth + unbroken vertical pleats pass OVER the recessed silhouettes behind it!
    auto drawWindowCurtains = [&](float wx, float wy, int ww, int wh, uint16_t cCol, bool lit) {
        uint16_t litCurtain = lit ? lerp565(cCol, rgb565(255, 226, 148), 0.56f) : cCol;
        uint16_t foldCol    = lerp565(litCurtain, rgb565(38, 22, 18), 0.30f);
        uint16_t railCol    = lerp565(frameCol, rgb565(28, 20, 16), 0.35f);
        float panelW = (3.0f * s) + cClose * ((float)ww * 0.50f - 2.6f * s);
        int pw = max(2, (int)roundf(panelW));
        // Translucent backlit fabric when room is lit & curtains closed (so recessed silhouettes glow softly BEHIND the cloth!)
        uint8_t clothA = lit ? (uint8_t)(208.0f - cClose * 42.0f) : (uint8_t)(226.0f + cClose * 24.0f);
        fillRectBlend(fb, W, H, (int)wx, (int)wy, pw, wh, litCurtain, clothA);
        fillRectBlend(fb, W, H, (int)wx + ww - pw, (int)wy, pw, wh, litCurtain, clothA);
        // Unbroken vertical fabric pleats running IN FRONT of recessed silhouettes -> unmistakable curtain-in-front depth!
        if (cClose > 0.22f) {
            int stepP = max(3, (int)(3.2f * s));
            uint8_t fa = (uint8_t)((lit ? 128.0f : 105.0f) * cClose);
            for (int fx = stepP; fx < pw - 1; fx += stepP) {
                fillRectBlend(fb, W, H, (int)wx + fx, (int)wy, 1, wh, foldCol, fa);
                fillRectBlend(fb, W, H, (int)wx + ww - fx, (int)wy, 1, wh, foldCol, fa);
            }
            // Subtle center seam where left & right curtain panels meet in front!
            if (cClose > 0.85f) {
                fillRectBlend(fb, W, H, (int)wx + ww / 2, (int)wy, 1, wh, foldCol, (uint8_t)(138.0f * cClose));
            }
        }
        // Subtle top curtain rod / valance shadow inside top edge of window frame (anchors curtain physically right behind glass!)
        fillRectBlend(fb, W, H, (int)wx, (int)wy, ww, max(1, (int)(1.5f * s)), railCol, 210);
    };

    // 4. First-Floor Living Room Windows (Open = colored room & real residents; Closed = warm backlit curtain + true-shape silhouettes ONLY!)
    auto draw1FWin = [&](float wx, float wy, bool isLeftWin, bool showSil) {
        int ww = (int)(20.5f * s);
        int wh = (int)(19.5f * s);
        if (glowOn) {
            fillGlowAdd(fb, W, H, wx + ww * 0.5f, wy + wh * 0.5f, 26.0f * s, 255, 170, 32, (isNight || nightBlend > 0.4f) ? 0.56f : 0.32f);
        }
        fillRectBlend(fb, W, H, (int)wx - 2, (int)wy - 2, ww + 4, wh + 4, frameCol, 255);
        // Warm indoor wall backdrop when curtains are open, or soft lit glass when closed
        uint16_t roomBg = glowOn ? rgb565(255, 236, 146) : ((isNight || nightBlend > 0.5f) ? rgb565(28, 18, 14) : lerp565(winDayCol, rgb565(232, 220, 198), 0.35f));
        fillRectBlend(fb, W, H, (int)wx, (int)wy, ww, wh, roomBg, glowOn ? 245 : 255);

        bool curtainsAreClosed = (cClose >= 0.55f);
        float fy = wy + wh - 1.2f * s;

        if (!curtainsAreClosed) {
            // === CURTAINS OPEN: Clear cozy home interior & real colored family members! ===
            if (glowOn || !isNight) {
                // Warm wooden baseboard / floor strip
                fillRectBlend(fb, W, H, (int)wx, (int)wy + wh - max(2, (int)(3.0f * s)), ww, max(2, (int)(3.0f * s)),
                              glowOn ? rgb565(198, 146, 76) : rgb565(132, 108, 86), 195);
            }
            if (glowOn && santa.santaInHouse && isLeftWin) {
                uint16_t sSil = rgb565(188, 38, 42);
                float cx = wx + ww * 0.44f;
                drawIndoorPerson(cx, fy, STYLE_DAD, 0.96f, false, 1.0f, 5, santa.timer, 0.95f);
                float hx[3] = { cx - 2.0f * s, cx + 2.4f * s, cx + 4.4f * s };
                float hy[3] = { fy - 12.2f * s, fy - 12.2f * s, fy - 15.6f * s };
                fillPolygonBlend(fb, W, H, hx, hy, 3, sSil, 0.96f);
                fillCircleBlend(fb, W, H, cx + 4.4f * s, fy - 15.6f * s, fmaxf(1.0f, 1.1f * s), rgb565(255, 255, 255), 0.98f);
                if (house.christmasPresentsPlaced) {
                    int gx = (int)(wx + ww * 0.64f), gy = (int)(fy - 4.4f * s), gs = max(3, (int)(4.4f * s));
                    fillRectBlend(fb, W, H, gx, gy, gs, gs, rgb565(220, 44, 52), 250);
                    drawLineBlend(fb, W, H, gx + gs * 0.5f, gy, gx + gs * 0.5f, gy + gs, rgb565(255, 224, 68), 0.95f, 1.0f);
                }
            } else if (glowOn && house.christmasMorningActive) {
                float t = house.christmasMorningTime;
                if (isLeftWin) {
                    float tx0 = wx + ww * 0.22f;
                    float tpx[3] = { tx0 - 4.2f * s, tx0, tx0 + 4.2f * s };
                    float tpy[3] = { fy - 1.0f * s, fy - 13.5f * s, fy - 1.0f * s };
                    fillPolygonBlend(fb, W, H, tpx, tpy, 3, rgb565(28, 118, 56), 0.95f);
                    fillCircleBlend(fb, W, H, tx0, fy - 14.0f * s, fmaxf(1.1f, 1.4f * s), rgb565(255, 224, 64), 1.0f);
                    bool opened = (fmodf(t, 14.0f) > 2.2f);
                    float bx = wx + ww * 0.48f;
                    int bw = max(4, (int)(4.8f * s)), bh = max(3, (int)(4.2f * s));
                    fillRectBlend(fb, W, H, (int)bx, (int)(fy - bh), bw, bh, rgb565(226, 44, 54), 250);
                    drawLineBlend(fb, W, H, bx + bw * 0.5f, fy - bh, bx + bw * 0.5f, fy, rgb565(255, 224, 72), 0.95f, 1.0f);
                    if (opened) {
                        drawLineBlend(fb, W, H, bx - 1.5f * s, fy - bh - 1.5f * s, bx + bw * 0.7f, fy - bh - 3.6f * s, rgb565(226, 44, 54), 0.95f, fmaxf(1.2f, 1.5f * s));
                    }
                    float hop = opened ? (fabsf(sinf(t * 7.2f)) * 2.8f * s) : 0.0f;
                    drawIndoorPerson(wx + ww * 0.76f, fy - hop, STYLE_CHILD, 0.92f, false, -1.0f, opened ? 3 : 2, t, 0.96f);
                } else {
                    drawIndoorPerson(wx + ww * 0.34f, fy, STYLE_DAD, 0.90f, false, 0.0f, 5, t, 0.94f);
                    drawIndoorPerson(wx + ww * 0.68f, fy, STYLE_MOM, 0.90f, false, 0.0f, 5, t, 0.94f);
                }
            } else if (curtainMoving && (glowOn || !isNight) && !isSleepingNow) {
                // Only draw whoever is actually assigned to this 1F room pulling the curtain!
                if (isLeftWin && memberRoom[STYLE_MOM] == 1) drawIndoorPerson(wx + ww * 0.50f, fy, STYLE_MOM, 0.94f, false, 0.0f, 0, windOffset, 0.92f);
                else if (!isLeftWin && memberRoom[STYLE_DAD] == 2) drawIndoorPerson(wx + ww * 0.50f, fy, STYLE_DAD, 0.94f, false, 0.0f, 0, windOffset, 0.92f);
            } else if (!isSleepingNow && (glowOn || !isNight)) {
                // Real colored family members & furniture — smoothly walking into/out of rooms (ZERO teleportation!)
                if (isLeftWin) {
                    if (fishing.active && fishing.stage == 12) {
                        // 🐟 Mode 1: Celebrating the caught fish cozily INSIDE the house (1F Left dining/living room)!
                        static const uint16_t F_MAIN[4] = { rgb565(242, 92, 46), rgb565(96, 178, 224), rgb565(244, 192, 52), rgb565(126, 188, 134) };
                        uint16_t fc = F_MAIN[fishing.caughtColorIdx & 3];
                        // Wooden dining table + blue fishing bucket sitting neatly on the floor beside Dad
                        fillRectBlend(fb, W, H, (int)(wx + ww * 0.28f), (int)(fy - 3.2f * s), max(6, (int)(10.0f * s)), max(2, (int)(3.2f * s)), rgb565(146, 98, 62), 235);
                        fillRectBlend(fb, W, H, (int)(wx + ww * 0.14f), (int)(fy - 3.0f * s), max(3, (int)(3.0f * s)), max(2, (int)(3.0f * s)), rgb565(58, 140, 210), 245);
                        // Lead angler (Dad OR Mom!) holds the realistic caught fish proudly up inside the room!
                        float leadX = wx + ww * 0.34f;
                        drawIndoorPerson(leadX, fy, fishing.leadStyle, 0.88f, false, 1.0f, 3, fishing.timer, 0.96f);
                        float fx = leadX + 3.4f * s, fyFish = fy - 11.2f * s + sinf(fishing.fishWiggle) * 0.35f * s;
                        fillEllipseRot(fb, W, H, fx, fyFish, 1.8f * s, 0.9f * s, 0.15f, fc, 0.98f);
                        drawLineBlend(fb, W, H, fx - 1.5f * s, fyFish, fx - 2.6f * s, fyFish - 0.8f * s, fc, 0.96f, fmaxf(1.0f, 0.9f * s));
                        drawLineBlend(fb, W, H, fx - 1.5f * s, fyFish, fx - 2.6f * s, fyFish + 0.8f * s, fc, 0.96f, fmaxf(1.0f, 0.9f * s));
                        // Companion (Child or Spouse) hopping happily beside the lead angler!
                        if (fishing.withChild) {
                            float chop = fabsf(sinf(fishing.timer * 7.4f)) * 2.2f * s;
                            float pSc = (fishing.partnerStyle == STYLE_CHILD) ? 0.84f : 0.88f;
                            drawIndoorPerson(wx + ww * 0.54f, fy - chop, fishing.partnerStyle, pSc, false, 1.0f, 3, fishing.timer + 0.5f, 0.96f);
                        }
                        // Greeter (Mom, Dad, or Child) clapping & admiring happily across the table + floating pink heart!
                        float gSc = (fishing.greeterStyle == STYLE_CHILD) ? 0.84f : 0.88f;
                        drawIndoorPerson(wx + ww * 0.74f, fy, fishing.greeterStyle, gSc, false, -1.0f, 5, fishing.timer * 2.6f, 0.96f);
                        float hFloat = sinf(fishing.timer * 4.0f) * 1.2f * s;
                        fillHeartBlend(fb, W, H, wx + ww * 0.55f, fy - 14.5f * s - hFloat, 0.32f * s, 0.32f * s, rgb565(255, 108, 152), 0.94f);
                    } else if (carEvent.visitorInside) {
                        // Guests & family chatting warmly together over tea in 1F Left living room!
                        fillRectBlend(fb, W, H, (int)(wx + ww * 0.24f), (int)(fy - 3.0f * s), max(6, (int)(11.0f * s)), max(2, (int)(3.0f * s)), rgb565(146, 98, 62), 235);
                        fillCircleBlend(fb, W, H, wx + ww * 0.38f, fy - 3.5f * s, 1.0f * s, rgb565(250, 248, 240), 0.95f);
                        fillCircleBlend(fb, W, H, wx + ww * 0.62f, fy - 3.5f * s, 1.0f * s, rgb565(250, 248, 240), 0.95f);
                        if (memberRoom[STYLE_MOM] == 1)   drawRoomMember(wx, ww, fy, STYLE_MOM,   0.86f, false, 1.0f, 2, windOffset, 0.95f);
                        if (memberRoom[STYLE_DAD] == 1)   drawRoomMember(wx, ww, fy, STYLE_DAD,   0.86f, false, 1.0f, 2, windOffset + 0.8f, 0.95f);
                        if (memberRoom[STYLE_CHILD] == 1) drawRoomMember(wx, ww, fy, STYLE_CHILD, 0.84f, false, 1.0f, 5, windOffset + 1.5f, 0.95f);
                        // Draw EVERY visiting guest (1 or 2 guests!) in their exact distinct stylish visitor outfit & hair!
                        VisitorStyleDef vs0 = getVisitorStyle(carEvent.carColorIdx, 0);
                        VisitorStyleDef vs1 = getVisitorStyle(carEvent.carColorIdx, 1);
                        uint16_t v0Coat = rgb565(vs0.coatR, vs0.coatG, vs0.coatB);
                        uint16_t v0Hair = rgb565(vs0.hairR, vs0.hairG, vs0.hairB);
                        uint16_t v1Coat = rgb565(vs1.coatR, vs1.coatG, vs1.coatB);
                        uint16_t v1Hair = rgb565(vs1.hairR, vs1.hairG, vs1.hairB);
                        if (carEvent.visitorCount >= 2) {
                            drawIndoorPerson(wx + ww * 0.60f, fy, STYLE_DAD, 0.86f, false, -1.0f, 2, windOffset + 1.4f, 0.95f, v0Coat, v0Hair, vs0.longHair);
                            drawIndoorPerson(wx + ww * 0.82f, fy, STYLE_MOM, 0.86f, false, -1.0f, 5, windOffset + 2.8f, 0.95f, v1Coat, v1Hair, vs1.longHair);
                        } else {
                            drawIndoorPerson(wx + ww * 0.72f, fy, STYLE_DAD, 0.88f, false, -1.0f, 2, windOffset + 1.8f, 0.95f, v0Coat, v0Hair, vs0.longHair);
                        }
                    } else if (isMealNow) {
                        // 🍽️ Breakfast / Lunch / Dinner seated together in side-profile at the wooden dining table!
                        fillRectBlend(fb, W, H, (int)(wx + ww * 0.20f), (int)(fy - 3.6f * s), max(6, (int)(12.4f * s)), max(2, (int)(3.6f * s)), rgb565(146, 98, 62), 235);
                        fillCircleBlend(fb, W, H, wx + ww * 0.34f, fy - 4.1f * s, 1.2f * s, rgb565(250, 248, 240), 0.95f);
                        fillCircleBlend(fb, W, H, wx + ww * 0.50f, fy - 4.1f * s, 1.2f * s, rgb565(250, 248, 240), 0.95f);
                        fillCircleBlend(fb, W, H, wx + ww * 0.66f, fy - 4.1f * s, 1.2f * s, rgb565(250, 248, 240), 0.95f);
                        if (memberRoom[STYLE_DAD] == 1)   drawRoomMember(wx, ww, fy, STYLE_DAD,   0.84f, false,  1.0f, 2, windOffset,        0.94f, true);
                        if (memberRoom[STYLE_CHILD] == 1) drawRoomMember(wx, ww, fy, STYLE_CHILD, 0.84f, false, -1.0f, 2, windOffset + 1.6f, 0.94f, true);
                        if (memberRoom[STYLE_MOM] == 1)   drawRoomMember(wx, ww, fy, STYLE_MOM,   0.84f, false, -1.0f, 2, windOffset + 3.1f, 0.94f, true);
                    } else {
                        // Everyday cozy kitchen/dining life (Mom cooking or sipping tea, Child reading seated at table!)
                        fillRectBlend(fb, W, H, (int)(wx + ww * 0.24f), (int)(fy - 3.2f * s), max(6, (int)(11.0f * s)), max(2, (int)(3.2f * s)), rgb565(146, 98, 62), 220);
                        if (memberRoom[STYLE_DAD] == 1)   drawRoomMember(wx, ww, fy, STYLE_DAD,   0.88f, false,  1.0f, 2, windOffset + 0.5f, 0.92f, true);
                        if (memberRoom[STYLE_MOM] == 1)   drawRoomMember(wx, ww, fy, STYLE_MOM,   0.90f, false,  1.0f, house.sil1FActivityL == 0 ? 4 : 2, windOffset, 0.92f, house.sil1FActivityL != 0);
                        if (memberRoom[STYLE_CHILD] == 1) drawRoomMember(wx, ww, fy, STYLE_CHILD, 0.88f, false, -1.0f, 1, windOffset + 1.1f, 0.92f, true);
                    }
                } else {
                    // 📺 1F Right Living Room: Cozy Sofa (left) + Unmistakable Widescreen 16:9 Flat-Panel TV on Wide Low Cabinet (right)!
                    uint16_t sofaCol   = lerp565(rgb565(178, 108, 76), rgb565(104, 64, 48), (glowOn ? 0.15f : nightBlend * 0.65f));
                    uint16_t sofaShade = lerp565(rgb565(138, 78, 54),  rgb565(74, 42, 32),  (glowOn ? 0.15f : nightBlend * 0.65f));
                    uint16_t standCol  = lerp565(rgb565(132, 88, 52),  rgb565(64, 44, 28),  (glowOn ? 0.15f : nightBlend * 0.65f));
                    uint16_t shelfDark = lerp565(rgb565(46, 32, 22),   rgb565(22, 16, 12),  (glowOn ? 0.15f : nightBlend * 0.65f));
                    // 1. Cozy fabric sofa backrest & seat cushion (left side of room, facing RIGHT toward TV!)
                    int sx = (int)(wx + ww * 0.05f), sw = max(6, (int)(ww * 0.36f));
                    int sh = max(4, (int)(5.5f * s));
                    fillRectBlend(fb, W, H, sx, (int)(fy - sh), max(2, (int)(2.2f * s)), sh, sofaShade, 245); // Backrest
                    fillRectBlend(fb, W, H, sx, (int)(fy - max(2, (int)(2.8f * s))), sw, max(2, (int)(2.8f * s)), sofaCol, 248); // Seat cushion

                    // 2. Family members seated relaxed on sofa watching TV (true side-profile facing RIGHT toward TV!)
                    uint8_t tvPose = (house.tvRemoteState != 0) ? 7 : 5;
                    float tvPoseT  = (house.tvRemoteState != 0) ? house.tvRemoteTimer : windOffset;
                    if (memberRoom[STYLE_DAD] == 2)   drawRoomMember(wx, ww, fy - 0.5f * s, STYLE_DAD,   0.86f, false, 1.0f, tvPose, tvPoseT, 0.95f, true);
                    if (memberRoom[STYLE_MOM] == 2)   drawRoomMember(wx, ww, fy - 0.5f * s, STYLE_MOM,   0.86f, false, 1.0f, tvPose, tvPoseT, 0.95f, true);
                    if (memberRoom[STYLE_CHILD] == 2) drawRoomMember(wx, ww, fy - 0.4f * s, STYLE_CHILD, 0.86f, false, 1.0f, tvPose, tvPoseT, 0.95f, true);

                    // 3. Wide low wooden TV console cabinet + thin pedestal + wide 16:9 Flat-Panel TV (NEVER looks like a person!)
                    int cabX = (int)(wx + ww * 0.49f), cabW = max(8, (int)(ww * 0.47f));
                    int cabH = max(2, (int)(2.6f * s));
                    int cabY = (int)(fy - cabH);
                    fillRectBlend(fb, W, H, cabX, cabY, cabW, cabH, standCol, 250);
                    // Dark horizontal AV receiver shelf recess inside the low cabinet
                    fillRectBlend(fb, W, H, cabX + 2, cabY + max(1, cabH / 3), max(4, cabW - 4), max(1, cabH / 3), shelfDark, 235);

                    int tvW = max(8, (int)(ww * 0.43f));
                    int tvH = max(5, (int)(tvW * 0.58f)); // Genuine 16:9 wide landscape TV proportion!
                    int tvX = cabX + (cabW - tvW) / 2;
                    int neckH = max(1, (int)(1.2f * s));
                    int tvY = cabY - neckH - tvH;
                    // Sleek thin metallic center pedestal stem + flat base foot
                    int neckW = max(2, (int)(1.6f * s));
                    fillRectBlend(fb, W, H, tvX + (tvW - neckW) / 2, cabY - neckH, neckW, neckH, rgb565(68, 74, 84), 255);
                    fillRectBlend(fb, W, H, tvX + tvW / 4, cabY - 1, max(3, tvW / 2), 1, rgb565(88, 96, 108), 255);
                    // Crisp thin dark TV bezel
                    fillRectBlend(fb, W, H, tvX, tvY, tvW, tvH, rgb565(20, 24, 30), 255);
                    int scrX = tvX + 1, scrY = tvY + 1, scrW = max(4, tvW - 2), scrH = max(3, tvH - 2);
                    if (house.tvPowerOn) {
                        // Animated miniature TV broadcast picture (4 distinct live channels!)
                        float bt = house.tvBroadcastTime;
                        uint8_t ch = house.tvChannel & 3;
                        if (ch == 0) {
                            // Ch 0: Nature/Travel documentary (blue sky + green rolling hills + drifting sun/cloud!)
                            int skyH = max(1, (scrH * 55) / 100);
                            fillRectBlend(fb, W, H, scrX, scrY, scrW, skyH, rgb565(96, 184, 248), 255);
                            fillRectBlend(fb, W, H, scrX, scrY + skyH, scrW, scrH - skyH, rgb565(64, 168, 76), 255);
                            int cxp = scrX + (int)(fmodf(bt * 1.4f, (float)scrW));
                            fillRectBlend(fb, W, H, cxp, scrY + 1, min(3, scrX + scrW - cxp), 1, rgb565(255, 252, 238), 245);
                            fillRectBlend(fb, W, H, scrX + scrW - 3, scrY + 1, 2, 2, rgb565(255, 224, 88), 250);
                        } else if (ch == 1) {
                            // Ch 1: News & Weather Studio (navy studio + right graphic card + moving yellow ticker bar!)
                            fillRectBlend(fb, W, H, scrX, scrY, scrW, scrH, rgb565(28, 62, 124), 255);
                            int mapW = max(2, scrW / 2 - 1);
                            fillRectBlend(fb, W, H, scrX + scrW - mapW - 1, scrY + 1, mapW, max(2, scrH - 3), rgb565(124, 212, 252), 245);
                            fillRectBlend(fb, W, H, scrX + 1, scrY + 1, max(2, scrW / 3), max(2, scrH - 3), rgb565(238, 198, 164), 235);
                            int barY = scrY + scrH - max(1, scrH / 4);
                            fillRectBlend(fb, W, H, scrX, barY, scrW, scrY + scrH - barY, rgb565(242, 198, 44), 250);
                            int tickX = scrX + (int)(fmodf(bt * 3.5f, (float)scrW));
                            fillRectBlend(fb, W, H, tickX, barY, min(2, scrX + scrW - tickX), scrY + scrH - barY, rgb565(232, 54, 54), 250);
                        } else if (ch == 2) {
                            // Ch 2: Live Sports / Soccer Match (bright green field + moving players & white ball!)
                            int topH = max(1, scrH / 3);
                            fillRectBlend(fb, W, H, scrX, scrY, scrW, topH, rgb565(142, 198, 240), 255);
                            fillRectBlend(fb, W, H, scrX, scrY + topH, scrW, scrH - topH, rgb565(46, 174, 72), 255);
                            int bx = scrX + 1 + (int)((0.5f + 0.45f * fastSin(bt * 2.6f)) * (float)(scrW - 2));
                            int by = scrY + topH + max(0, (scrH - topH) / 2);
                            fillRectBlend(fb, W, H, bx, by, 2, 2, rgb565(255, 255, 255), 255);
                            int p1 = scrX + 1 + (int)((0.28f + 0.18f * fastSin(bt * 1.9f)) * (float)(scrW - 2));
                            int p2 = scrX + 1 + (int)((0.70f - 0.18f * fastSin(bt * 2.1f)) * (float)(scrW - 2));
                            fillRectBlend(fb, W, H, p1, by - 1, 2, 2, rgb565(236, 56, 56), 250);
                            fillRectBlend(fb, W, H, p2, by - 1, 2, 2, rgb565(48, 112, 242), 250);
                        } else {
                            // Ch 3: Evening Variety / Fireworks Show (deep indigo stage + twinkling colorful spotlights!)
                            fillRectBlend(fb, W, H, scrX, scrY, scrW, scrH, rgb565(22, 24, 58), 255);
                            static const uint16_t SHOW_C[3] = { rgb565(255, 118, 174), rgb565(255, 224, 92), rgb565(108, 232, 255) };
                            for (int k = 0; k < 3; ++k) {
                                int px = scrX + 1 + (int)((0.5f + 0.42f * fastSin(bt * (1.8f + k * 0.7f) + k * 2.1f)) * (float)(scrW - 2));
                                int py = scrY + 1 + (int)((0.5f + 0.38f * fastSin(bt * (2.3f + k * 0.5f) + k * 1.3f)) * (float)(scrH - 2));
                                fillRectBlend(fb, W, H, px, py, 2, 2, SHOW_C[k], 245);
                            }
                        }
                        // Tiny green power-ON LED on bottom-right corner of bezel + soft TV room light glow!
                        fillRectBlend(fb, W, H, tvX + tvW - 2, tvY + tvH - 1, 1, 1, rgb565(56, 236, 102), 255);
                        float flicker = 0.80f + 0.20f * fastSin(bt * 6.5f);
                        fillGlowAdd(fb, W, H, wx + ww * 0.54f, (float)(tvY + tvH / 2), 6.8f * s, 148, 210, 255, 0.22f * flicker);
                    } else {
                        // OFF: PURE MATTE BLACK screen + tiny dim red standby LED (ZERO gray glare, ZERO glow!)
                        fillRectBlend(fb, W, H, scrX, scrY, scrW, scrH, rgb565(6, 8, 12), 255);
                        fillRectBlend(fb, W, H, tvX + tvW - 2, tvY + tvH - 1, 1, 1, rgb565(172, 34, 34), 240);
                    }
                }
                // Cute family Pet Cat curled up napping on the sunny 1F windowsill when indoors!
                if (petCat.indoors && ((isLeftWin && petCat.indoorRoom == 1) || (!isLeftWin && petCat.indoorRoom == 2))) {
                    float pcx = wx + ww * 0.24f, pcy = fy - 1.2f * s;
                    fillEllipseRot(fb, W, H, pcx, pcy, 2.8f * s, 1.6f * s, 0.0f, rgb565(246, 194, 118), 0.94f);
                    fillCircleBlend(fb, W, H, pcx + 1.8f * s, pcy - 1.2f * s, 1.3f * s, rgb565(246, 194, 118), 0.96f);
                    drawLineBlend(fb, W, H, pcx + 0.7f * s, pcy - 0.9f * s, pcx + 2.0f * s, pcy - 0.1f * s, rgb565(34, 158, 254), 1.0f, fmaxf(1.2f, 1.1f * s));
                    fillCircleBlend(fb, W, H, pcx + 2.0f * s, pcy + 0.1f * s, fmaxf(0.55f, 0.55f * s), rgb565(255, 226, 68), 1.0f);
                }
            } else if (glowOn && house.christmasPresentsPlaced && isLeftWin) {
                int gs = max(3, (int)(4.4f * s));
                fillRectBlend(fb, W, H, (int)(wx + ww * 0.36f), (int)(fy - gs), gs, gs, rgb565(222, 44, 52), 240);
            }
            // Draw gathered/gliding curtains in front of the open room!
            drawWindowCurtains(wx, wy, ww, wh, curtainCol, glowOn);
        } else {
            // === CURTAINS CLOSED: TRUE PHYSICAL DEPTH ORDER! ===
            // 1. Draw recessed family & room furniture silhouettes FIRST (deeper inside room: slightly smaller & higher off sill!)
            // 2. Draw translucent backlit curtain fabric + unbroken vertical pleats ON TOP so people are unmistakably BEHIND the curtain!
            if (glowOn && !isSleepingNow) {
                float deepFy = fy - 1.1f * s; // Perspective depth: deeper inside room behind the window plane!
                uint16_t furnSil = rgb565(42, 26, 18);
                if (curtainMoving) {
                    if (isLeftWin && memberRoom[STYLE_MOM] == 1) drawRoomMember(wx, ww, deepFy, STYLE_MOM, 0.84f, true, 0.0f, 0, windOffset, 0.92f);
                    else if (!isLeftWin && memberRoom[STYLE_DAD] == 2) drawRoomMember(wx, ww, deepFy, STYLE_DAD, 0.84f, true, 0.0f, 0, windOffset, 0.92f);
                } else if (santa.santaInHouse && isLeftWin) {
                    drawIndoorPerson(wx + ww * 0.46f, deepFy, STYLE_DAD, 0.86f, true, 1.0f, 5, santa.timer, 0.95f);
                } else if (carEvent.visitorInside && isLeftWin) {
                    fillRectBlend(fb, W, H, (int)(wx + ww * 0.24f), (int)(deepFy - 2.8f * s), max(6, (int)(11.0f * s)), max(2, (int)(2.8f * s)), furnSil, 175);
                    if (memberRoom[STYLE_MOM] == 1)   drawRoomMember(wx, ww, deepFy, STYLE_MOM,   0.78f, true,  1.0f, 2, windOffset, 0.92f, true);
                    if (memberRoom[STYLE_DAD] == 1)   drawRoomMember(wx, ww, deepFy, STYLE_DAD,   0.78f, true,  1.0f, 2, windOffset + 0.8f, 0.92f, true);
                    if (memberRoom[STYLE_CHILD] == 1) drawRoomMember(wx, ww, deepFy, STYLE_CHILD, 0.76f, true, -1.0f, 5, windOffset + 1.5f, 0.90f, true);
                    if (carEvent.visitorCount >= 2) {
                        drawIndoorPerson(wx + ww * 0.60f, deepFy, STYLE_DAD, 0.78f, true, -1.0f, 2, windOffset + 1.4f, 0.92f, 0, 0, false, true);
                        drawIndoorPerson(wx + ww * 0.82f, deepFy, STYLE_MOM, 0.78f, true, -1.0f, 5, windOffset + 2.8f, 0.92f, 0, 0, true,  true);
                    } else {
                        drawIndoorPerson(wx + ww * 0.72f, deepFy, STYLE_DAD, 0.80f, true, -1.0f, 2, windOffset + 1.8f, 0.92f, 0, 0, false, true);
                    }
                } else if (isMealNow && isLeftWin) {
                    fillRectBlend(fb, W, H, (int)(wx + ww * 0.20f), (int)(deepFy - 3.2f * s), max(6, (int)(12.4f * s)), max(2, (int)(3.2f * s)), furnSil, 180);
                    if (memberRoom[STYLE_DAD] == 1)   drawRoomMember(wx, ww, deepFy, STYLE_DAD,   0.76f, true,  1.0f, 2, windOffset,        0.92f, true);
                    if (memberRoom[STYLE_CHILD] == 1) drawRoomMember(wx, ww, deepFy, STYLE_CHILD, 0.76f, true, -1.0f, 2, windOffset + 1.6f, 0.92f, true);
                    if (memberRoom[STYLE_MOM] == 1)   drawRoomMember(wx, ww, deepFy, STYLE_MOM,   0.76f, true, -1.0f, 2, windOffset + 3.1f, 0.92f, true);
                } else {
                    if (isLeftWin) {
                        fillRectBlend(fb, W, H, (int)(wx + ww * 0.24f), (int)(deepFy - 3.0f * s), max(6, (int)(11.2f * s)), max(2, (int)(3.0f * s)), furnSil, 175);
                        if (memberRoom[STYLE_DAD] == 1)   drawRoomMember(wx, ww, deepFy, STYLE_DAD,   0.79f, true,  1.0f, 2, windOffset + 0.5f, 0.92f, true);
                        if (memberRoom[STYLE_MOM] == 1)   drawRoomMember(wx, ww, deepFy, STYLE_MOM,   0.80f, true,  1.0f, house.sil1FActivityL == 0 ? 4 : 2, windOffset, 0.92f, house.sil1FActivityL != 0);
                        if (memberRoom[STYLE_CHILD] == 1) drawRoomMember(wx, ww, deepFy, STYLE_CHILD, 0.78f, true, -1.0f, 1, windOffset + 1.1f, 0.90f, true);
                    } else {
                        fillRectBlend(fb, W, H, (int)(wx + ww * 0.05f), (int)(deepFy - 4.6f * s), max(2, (int)(2.2f * s)), max(4, (int)(4.6f * s)), furnSil, 170);
                        fillRectBlend(fb, W, H, (int)(wx + ww * 0.05f), (int)(deepFy - 2.4f * s), max(6, (int)(ww * 0.36f)), max(2, (int)(2.4f * s)), furnSil, 170);
                        fillRectBlend(fb, W, H, (int)(wx + ww * 0.54f), (int)(deepFy - 2.4f * s), max(6, (int)(ww * 0.40f)), max(2, (int)(2.4f * s)), furnSil, 165);
                        uint8_t tvPoseS = (house.tvRemoteState != 0) ? 7 : 5;
                        float tvPoseTS  = (house.tvRemoteState != 0) ? house.tvRemoteTimer : windOffset;
                        if (memberRoom[STYLE_DAD] == 2)   drawRoomMember(wx, ww, deepFy - 0.4f * s, STYLE_DAD,   0.78f, true, 1.0f, tvPoseS, tvPoseTS, 0.92f, true);
                        if (memberRoom[STYLE_MOM] == 2)   drawRoomMember(wx, ww, deepFy - 0.4f * s, STYLE_MOM,   0.78f, true, 1.0f, tvPoseS, tvPoseTS, 0.92f, true);
                        if (memberRoom[STYLE_CHILD] == 2) drawRoomMember(wx, ww, deepFy - 0.3f * s, STYLE_CHILD, 0.78f, true, 1.0f, tvPoseS, tvPoseTS, 0.90f, true);
                    }
                }
            }
            // Translucent backlit curtain + unbroken vertical folds drawn OVER TOP of the people -> true depth!
            drawWindowCurtains(wx, wy, ww, wh, curtainCol, glowOn);
            // Soft TV glow shining softly through the closed living-room curtain when TV is ON!
            if (glowOn && !isSleepingNow && !isLeftWin && house.tvPowerOn) {
                float flk = 0.75f + 0.25f * fastSin(house.tvBroadcastTime * 6.5f);
                fillGlowAdd(fb, W, H, wx + ww * 0.72f, fy - 5.5f * s, 6.5f * s, 142, 204, 255, 0.22f * flk);
            }
        }

        // Crisp window muntin bars & wooden sill (fast fillRectBlend!)
        int mt = max(1, (int)(1.2f * S));
        fillRectBlend(fb, W, H, (int)(wx + ww * 0.5f), (int)wy, mt, wh, frameCol, 195);
        fillRectBlend(fb, W, H, (int)wx, (int)(wy + wh * 0.5f), ww, mt, frameCol, 195);
        fillRectBlend(fb, W, H, (int)wx - 3, (int)wy + wh + 1, ww + 6, max(2, (int)(2.2f * s)), frameCol, 255);
    };
    draw1FWin(x - 38.5f * s, y - 36.5f * s, true,  (house.silhouetteType == 1 || house.silhouetteType == 3));
    draw1FWin(x + 18.0f * s, y - 36.5f * s, false, (house.silhouetteType == 2 || house.silhouetteType == 3));

    // 5. Second-Floor Cozy Bedroom Windows + Central Sliding Balcony Glass Door + FULL-WIDTH Balcony!
    auto draw2FWin = [&](float wx, float wy, bool isLeft, bool lit, bool showSil) {
        int ww = (int)(17.5f * s);
        int wh = (int)(16.5f * s);
        uint16_t wCol = lit ? rgb565(255, 228, 124) : ((isNight || nightBlend > 0.5f) ? rgb565(26, 18, 16) : lerp565(winDayCol, rgb565(232, 220, 198), 0.30f));
        if (lit) {
            fillGlowAdd(fb, W, H, wx + ww * 0.5f, wy + wh * 0.5f, 20.0f * s, 255, 178, 52, (isNight || nightBlend > 0.4f) ? 0.46f : 0.24f);
        }
        fillRectBlend(fb, W, H, (int)wx - 2, (int)wy - 2, ww + 4, wh + 4, frameCol, 255);
        fillRectBlend(fb, W, H, (int)wx, (int)wy, ww, wh, wCol, lit ? 245 : 255);
        float fy = wy + wh - 1.2f * s;
        bool curtainsAreClosed = (cClose >= 0.55f);

        bool showChild2FL = (isLeft  && memberRoom[STYLE_CHILD] == 3);
        bool showDad2FR   = (!isLeft && memberRoom[STYLE_DAD]   == 4);

        if (!curtainsAreClosed) {
            // Open curtains: cozy 2F study desk + smoothly walking/seated side-profile daily life!
            if (!isSleepingNow && (lit || !isNight)) {
                if (showChild2FL) {
                    fillRectBlend(fb, W, H, (int)(wx + ww * 0.56f), (int)(fy - 3.6f * s), max(4, (int)(ww * 0.36f)), max(2, (int)(3.6f * s)), rgb565(138, 96, 62), 220);
                    drawRoomMember(wx, ww, fy, STYLE_CHILD, 0.86f, false, 1.0f, curtainMoving ? 0 : 1, windOffset, 0.90f, !curtainMoving);
                } else if (showDad2FR) {
                    fillRectBlend(fb, W, H, (int)(wx + ww * 0.08f), (int)(fy - 3.6f * s), max(4, (int)(ww * 0.36f)), max(2, (int)(3.6f * s)), rgb565(138, 96, 62), 220);
                    drawRoomMember(wx, ww, fy, STYLE_DAD, 0.88f, false, -1.0f, curtainMoving ? 0 : (house.sil2FActivityR == 1 ? 1 : 2), windOffset, 0.90f, !curtainMoving);
                }
            }
            drawWindowCurtains(wx, wy, ww, wh, curtain2Col, lit);
        } else {
            // Closed curtains: TRUE depth order — draw recessed 2F study silhouette FIRST, then translucent curtain + pleats IN FRONT!
            if (lit && !isSleepingNow) {
                float deepFy = fy - 1.0f * s;
                uint16_t deskSil = rgb565(42, 26, 18);
                if (showChild2FL) {
                    fillRectBlend(fb, W, H, (int)(wx + ww * 0.56f), (int)(deepFy - 3.4f * s), max(4, (int)(ww * 0.36f)), max(2, (int)(3.4f * s)), deskSil, 170);
                    drawRoomMember(wx, ww, deepFy, STYLE_CHILD, 0.78f, true, 1.0f, curtainMoving ? 0 : 1, windOffset, 0.90f, !curtainMoving);
                } else if (showDad2FR) {
                    fillRectBlend(fb, W, H, (int)(wx + ww * 0.08f), (int)(deepFy - 3.4f * s), max(4, (int)(ww * 0.36f)), max(2, (int)(3.4f * s)), deskSil, 170);
                    drawRoomMember(wx, ww, deepFy, STYLE_DAD, 0.80f, true, -1.0f, curtainMoving ? 0 : (house.sil2FActivityR == 1 ? 1 : 2), windOffset, 0.90f, !curtainMoving);
                }
            }
            drawWindowCurtains(wx, wy, ww, wh, curtain2Col, lit);
        }
        int mt2 = max(1, (int)(1.1f * S));
        fillRectBlend(fb, W, H, (int)(wx + ww * 0.5f), (int)wy, mt2, wh, frameCol, 185);
        fillRectBlend(fb, W, H, (int)wx, (int)(wy + wh * 0.5f), ww, mt2, frameCol, 185);
    };
    bool upLeftLit  = !isSleepingNow && glowOn && (memberRoom[STYLE_CHILD] == 3 || house.christmasMorningActive);
    bool upRightLit = !isSleepingNow && glowOn && (memberRoom[STYLE_DAD] == 4 || house.balconyActive);
    draw2FWin(x - 39.5f * s, y - 75.5f * s, true,  upLeftLit,  house.upstairsSilTimer > 0.0f && (house.upstairsSilType == 1 || house.upstairsSilType == 3));
    draw2FWin(x + 22.0f * s, y - 75.5f * s, false, upRightLit, house.upstairsSilTimer > 0.0f && (house.upstairsSilType == 2 || house.upstairsSilType == 3));

    // Central 2nd-Floor Sliding Glass Balcony Door (slides open so family can step out onto the 2F balcony!)
    {
        float bdw = 22.0f * s, bdh = 28.0f * s;
        float bdx = x - bdw * 0.5f, bdy = y - 49.5f * s - bdh;
        uint16_t roomCol = (glowOn || house.balconyActive) ? rgb565(255, 224, 120) : rgb565(34, 28, 28);
        fillRectBlend(fb, W, H, (int)bdx - 2, (int)bdy - 2, (int)bdw + 4, (int)bdh + 2, frameCol, 255);
        // Warm interior visible when door slides open
        fillRectBlend(fb, W, H, (int)bdx, (int)bdy, (int)bdw, (int)bdh, roomCol, 240);
        // Left fixed glass pane + right sliding glass pane!
        float paneW = bdw * 0.52f;
        uint16_t glassCol = (glowOn || house.balconyActive) ? rgb565(252, 232, 154) : winDayCol;
        fillRectBlend(fb, W, H, (int)bdx, (int)bdy, (int)paneW, (int)bdh, glassCol, 195);
        float slideX = bdx + bdw * 0.48f - house.balconyDoorOpen * (bdw * 0.44f);
        fillRectBlend(fb, W, H, (int)slideX, (int)bdy, (int)paneW, (int)bdh, glassCol, 210);
        drawLineBlend(fb, W, H, slideX, bdy, slideX, bdy + bdh, frameCol, 0.90f, fmaxf(1.1f, 1.3f * s));
    }

    // Draw 2nd-Floor Balcony Visitor (standing ON the balcony behind the full-width railing!)
    if (house.balconyActive && house.balconyPhase >= 1 && house.balconyPhase <= 3) {
        float bFloorY = y - 49.8f * s;
        float bsc = (house.balconyStyle == STYLE_CHILD ? 1.15f : (house.balconyStyle == STYLE_MOM ? 1.48f : 1.58f)) * S;
        float bx = x + house.balconyX * s;
        float bdir = (house.balconyPhase == 1) ? (house.balconyTargetX >= 0.0f ? 1.0f : -1.0f)
                   : ((house.balconyPhase == 3) ? (house.balconyTargetX >= 0.0f ? -1.0f : 1.0f) : 0.0f);
        bool walkingB = (house.balconyPhase == 1 || house.balconyPhase == 3);
        float bob = walkingB ? fabsf(sinf(house.balconyAnimT * 9.0f)) * 0.9f * bsc : 0.0f;

        uint16_t skinC = lerp565(rgb565(252, 214, 184), rgb565(152, 130, 128), nightBlend * 0.55f);
        uint16_t hairC = (house.balconyStyle == STYLE_MOM) ? rgb565(96, 56, 36) : rgb565(52, 38, 30);
        uint16_t topC  = (house.balconyStyle == STYLE_DAD) ? rgb565(78, 134, 168)
                       : ((house.balconyStyle == STYLE_MOM) ? rgb565(238, 134, 152) : rgb565(106, 186, 238));
        topC = lerp565(topC, rgb565(46, 54, 72), nightBlend * 0.45f);
        uint16_t botC  = lerp565(rgb565(68, 78, 102), rgb565(32, 38, 52), nightBlend * 0.50f);

        float hipY = bFloorY - 7.5f * bsc - bob;
        float shY  = bFloorY - 14.5f * bsc - bob;
        float hdY  = bFloorY - 18.4f * bsc - bob;
        float headR = 3.1f * bsc;

        // Legs + Torso
        float stride = walkingB ? sinf(house.balconyAnimT * 9.0f) * 2.6f * bsc : 0.0f;
        drawLineBlend(fb, W, H, bx - 1.0f * bsc, hipY, bx - 1.0f * bsc - stride, bFloorY, botC, 1.0f, fmaxf(1.5f, 2.0f * bsc));
        drawLineBlend(fb, W, H, bx + 1.0f * bsc, hipY, bx + 1.0f * bsc + stride, bFloorY, botC, 1.0f, fmaxf(1.5f, 2.0f * bsc));
        fillRectBlend(fb, W, H, (int)(bx - 2.6f * bsc), (int)(shY - 0.5f * bsc), max(3, (int)(5.2f * bsc)), max(4, (int)(7.8f * bsc)), topC, 255);

        // Front-facing head & hair (clean smiling face looking out from the balcony!)
        if (house.balconyStyle == STYLE_MOM) {
            fillEllipseRot(fb, W, H, bx - 2.4f * bsc, hdY + 1.2f * bsc, 1.4f * bsc, 3.4f * bsc,  0.12f, hairC, 1.0f);
            fillEllipseRot(fb, W, H, bx + 2.4f * bsc, hdY + 1.2f * bsc, 1.4f * bsc, 3.4f * bsc, -0.12f, hairC, 1.0f);
        }
        fillCircleBlend(fb, W, H, bx, hdY, headR, skinC, 1.0f);
        fillUpperSemiCircle(fb, W, H, bx, hdY - 1.0f * bsc, headR * 1.08f, hairC, 1.0f);
        if (fabsf(bdir) < 0.3f) {
            fillCircleBlend(fb, W, H, bx - 1.0f * bsc, hdY + 0.1f * bsc, fmaxf(0.6f, 0.6f * bsc), rgb565(28, 24, 24), 0.95f);
            fillCircleBlend(fb, W, H, bx + 1.0f * bsc, hdY + 0.1f * bsc, fmaxf(0.6f, 0.6f * bsc), rgb565(28, 24, 24), 0.95f);
        } else {
            fillCircleBlend(fb, W, H, bx + bdir * 1.4f * bsc, hdY, fmaxf(0.6f, 0.6f * bsc), rgb565(28, 24, 24), 0.95f);
        }

        // Balcony activity arms!
        if (house.balconyPhase == 2 && house.balconyActivity == 1) {
            // Relaxing Morning Stretch overhead on the 2F balcony!
            float st = 0.5f + 0.5f * sinf(house.balconyAnimT * 2.0f);
            drawLineBlend(fb, W, H, bx - 2.2f * bsc, shY, bx - (3.8f + st * 1.6f) * bsc, shY - (1.0f + st * 6.5f) * bsc, topC, 1.0f, fmaxf(1.2f, 1.6f * bsc));
            drawLineBlend(fb, W, H, bx + 2.2f * bsc, shY, bx + (3.8f + st * 1.6f) * bsc, shY - (1.0f + st * 6.5f) * bsc, topC, 1.0f, fmaxf(1.2f, 1.6f * bsc));
        } else if (house.balconyPhase == 2 && house.balconyActivity == 3) {
            // Cheerfully waving down from the 2nd-floor balcony!
            float wv = sinf(house.balconyAnimT * 9.5f) * 2.6f * bsc;
            drawLineBlend(fb, W, H, bx - 2.2f * bsc, shY, bx - 3.2f * bsc, shY + 5.0f * bsc, topC, 1.0f, fmaxf(1.2f, 1.6f * bsc));
            drawLineBlend(fb, W, H, bx + 2.2f * bsc, shY, bx + 4.8f * bsc + wv, shY - 5.8f * bsc, topC, 1.0f, fmaxf(1.2f, 1.6f * bsc));
        } else if (house.balconyPhase == 2 && house.balconyActivity == 2) {
            // Holding a steaming warm coffee/tea mug on the balcony!
            drawLineBlend(fb, W, H, bx - 2.2f * bsc, shY, bx - 2.8f * bsc, shY + 4.5f * bsc, topC, 1.0f, fmaxf(1.2f, 1.6f * bsc));
            drawLineBlend(fb, W, H, bx + 2.2f * bsc, shY, bx + 3.6f * bsc, shY + 2.5f * bsc, topC, 1.0f, fmaxf(1.2f, 1.6f * bsc));
            fillRectBlend(fb, W, H, (int)(bx + 2.8f * bsc), (int)(shY + 1.4f * bsc), max(2, (int)(2.2f * bsc)), max(2, (int)(2.4f * bsc)), rgb565(245, 240, 230), 255);
            float stP = fmodf(house.balconyAnimT * 0.9f, 1.0f);
            fillCircleBlend(fb, W, H, bx + 3.8f * bsc + sinf(house.balconyAnimT * 3.0f) * bsc, shY - stP * 4.5f * bsc, fmaxf(0.8f, 1.0f * bsc), rgb565(250, 250, 255), (1.0f - stP) * 0.55f);
        } else {
            // Resting hands calmly on the balcony handrail gazing at the sky/stars!
            drawLineBlend(fb, W, H, bx - 2.2f * bsc, shY, bx - 3.4f * bsc, shY + 4.6f * bsc, topC, 1.0f, fmaxf(1.2f, 1.6f * bsc));
            drawLineBlend(fb, W, H, bx + 2.2f * bsc, shY, bx + 3.4f * bsc, shY + 4.6f * bsc, topC, 1.0f, fmaxf(1.2f, 1.6f * bsc));
        }
    }

    // FULL-WIDTH 2nd-Floor Balcony Railing ("2階ベランダの柵いっぱい!") drawn cleanly IN FRONT of balcony visitor!
    {
        float bLeft  = x - 50.0f * s;
        float bRight = x + 50.0f * s;
        float bDeckY = y - 49.5f * s;
        float bRailY = y - 61.5f * s;
        // Solid balcony floor deck & upper handrail
        fillRectBlend(fb, W, H, (int)bLeft, (int)(bDeckY - 1.2f * s), (int)(bRight - bLeft), max(2, (int)(3.4f * s)), woodTrim, 255);
        fillRectBlend(fb, W, H, (int)bLeft, (int)(bRailY - 1.2f * s), (int)(bRight - bLeft), max(2, (int)(2.4f * s)), woodTrim, 255);
        // Evenly spaced full-width vertical balusters (ultra-fast fillRectBlend instead of 17 SDF capsules!)
        int bH = max(2, (int)(bDeckY - bRailY));
        int bW = max(1, (int)(1.5f * s));
        for (int bi = -48; bi <= 48; bi += 6) {
            fillRectBlend(fb, W, H, (int)(x + (float)bi * s), (int)bRailY, bW, bH, woodTrim, 240);
        }
        // Subtle horizontal mid-rail bar for authentic Japanese wooden balcony feel
        fillRectBlend(fb, W, H, (int)bLeft, (int)((bRailY + bDeckY) * 0.52f), (int)(bRight - bLeft), max(1, (int)(1.2f * s)), woodTrim, 205);
        // Cute seasonal flower planter boxes tucked at both ends of the balcony!
        if (activeSeason != SEASON_WINTER) {
            uint16_t flw = (activeSeason == SEASON_SPRING) ? rgb565(255, 165, 195)
                         : ((activeSeason == SEASON_AUTUMN) ? rgb565(238, 134, 42) : rgb565(242, 86, 98));
            flw = lerp565(flw, rgb565(56, 36, 40), nightBlend * 0.65f);
            for (int side = -1; side <= 1; side += 2) {
                float fx = x + side * 38.0f * s;
                fillCircleBlend(fb, W, H, fx - 3.5f * s, bRailY - 1.2f * s, 1.6f * s, flw, 0.95f);
                fillCircleBlend(fb, W, H, fx,            bRailY - 1.6f * s, 1.7f * s, flw, 0.95f);
                fillCircleBlend(fb, W, H, fx + 3.5f * s, bRailY - 1.2f * s, 1.6f * s, flw, 0.95f);
            }
        }

        // ☀️ Sunny 2F Balcony Futon & Laundry Drying in the Sun! (draped over railing / fluttering on line!)
        if (house.laundryState > 0 && house.laundryProgress > 0.05f) {
            float prog = house.laundryProgress;
            float sway = fastSin(windOffset * (2.6f + currentWindSpeed * 1.4f)) * (1.2f + currentWindSpeed * 2.6f) * s;
            // Clothesline & fluttering shirts/towels (laundryType 1 or 2)
            if (house.laundryType == 1 || house.laundryType == 2) {
                float lineY = bRailY - 11.5f * s;
                drawLineBlend(fb, W, H, x + 6.0f * s, lineY, x + 44.0f * s, lineY, rgb565(212, 218, 226), 0.78f, 1.0f);
                static const uint16_t CL_COLS[3] = {
                    rgb565(250, 250, 252), rgb565(132, 206, 248), rgb565(252, 168, 188)
                };
                for (int ci = 0; ci < 3; ++ci) {
                    if (prog < (0.28f + ci * 0.26f)) continue;
                    float cx = x + (14.0f + ci * 12.0f) * s;
                    float cw = (ci == 0 ? 7.2f : 6.4f) * s;
                    float ch = (ci == 1 ? 8.8f : 7.6f) * s;
                    float sw = sway * (0.8f + ci * 0.25f);
                    uint16_t cCol = lerp565(CL_COLS[ci], rgb565(72, 78, 92), nightBlend * 0.65f);
                    float px[4] = { cx - cw * 0.5f, cx + cw * 0.5f, cx + cw * 0.5f + sw, cx - cw * 0.5f + sw };
                    float py[4] = { lineY + 0.5f * s, lineY + 0.5f * s, lineY + ch, lineY + ch };
                    fillPolygonBlend(fb, W, H, px, py, 4, cCol, 0.96f);
                }
            }
            // Fluffy Sun-Drying Futons draped warmly over the front 2F balcony railing! (laundryType 0 or 2)
            if (house.laundryType == 0 || house.laundryType == 2) {
                static const uint16_t FUT_MAIN[2] = { rgb565(252, 232, 236), rgb565(222, 238, 252) };
                static const uint16_t FUT_TRIM[2] = { rgb565(238, 146, 166), rgb565(126, 178, 228) };
                int nFut = (house.laundryType == 0) ? 2 : 1;
                for (int fi = 0; fi < nFut; ++fi) {
                    if (prog < (0.18f + fi * 0.40f)) continue;
                    float fx = x + (-36.0f + fi * 24.0f) * s;
                    float fw = 19.0f * s, fh = 12.5f * s;
                    uint16_t fm = lerp565(FUT_MAIN[fi], rgb565(82, 86, 98), nightBlend * 0.65f);
                    uint16_t ft = lerp565(FUT_TRIM[fi], rgb565(56, 62, 74), nightBlend * 0.65f);
                    // Rounded plump futon pillowing over the railing
                    fillRectBlend(fb, W, H, (int)fx, (int)(bRailY - 2.0f * s), (int)fw, (int)fh, fm, 250);
                    fillRectBlend(fb, W, H, (int)fx, (int)(bRailY + fh * 0.45f), (int)fw, max(2, (int)(2.2f * s)), ft, 240);
                    fillEllipseRot(fb, W, H, fx + fw * 0.5f, bRailY - 1.8f * s, fw * 0.50f, 2.2f * s, 0.0f, fm, 0.98f);
                }
            }
            // Subtle warm sunshine fluffiness sparkle while drying on a sunny day!
            if (house.laundryState == 2 && !isNight && weather == WEATHER_CLEAR) {
                float sp = sinf(windOffset * 3.8f);
                if (sp > 0.35f) {
                    float sx = x - 18.0f * s + sinf(windOffset * 0.9f) * 28.0f * s;
                    float sy = bRailY - 6.0f * s + cosf(windOffset * 1.4f) * 4.0f * s;
                    fillCircleBlend(fb, W, H, sx, sy, fmaxf(1.0f, 1.5f * s), rgb565(255, 250, 200), (sp - 0.35f) * 1.2f);
                }
            }
        }
    }

    // 6. Properly Tall Front Door (doorH = 38*s -> comfortably taller than Dad's head!) + Porch Awning!
    float doorW = 21.5f * s, doorH = 38.0f * s, doorX = x - 10.75f * s, doorY = y - doorH;
    fillRectBlend(fb, W, H, (int)doorX - 1, (int)doorY - 1, (int)doorW + 2, (int)doorH + 1, frameCol, 255);
    fillRectBlend(fb, W, H, (int)doorX, (int)doorY, (int)doorW, (int)doorH, rgb565(17, 17, 17), 255);
    int curDoorW = max(1, (int)(doorW * (1.0f - house.doorOpen * 0.8f)));
    fillRectBlend(fb, W, H, (int)doorX, (int)doorY, curDoorW, (int)doorH, doorCol, 255);
    // Decorative upper transom panel + warm brass doorknob
    if (house.doorOpen < 0.35f) {
        fillRectBlend(fb, W, H, (int)(doorX + 3.2f * s), (int)(doorY + 4.0f * s), max(3, (int)(curDoorW - 6.4f * s)), max(3, (int)(8.0f * s)),
                      glowOn ? rgb565(255, 224, 128) : rgb565(112, 162, 192), 210);
        fillCircleBlend(fb, W, H, doorX + curDoorW - 3.6f * s, doorY + doorH * 0.56f, fmaxf(1.0f, 1.35f * s), rgb565(240, 210, 120), 1.0f);
    }
    // Small cozy porch eave & warm glowing porch lantern above the tall door!
    fillRectBlend(fb, W, H, (int)(doorX - 3.5f * s), (int)(doorY - 4.2f * s), (int)(doorW + 7.0f * s), max(2, (int)(3.2f * s)), roofCol, 255);
    if (glowOn) {
        fillGlowAdd(fb, W, H, x, doorY - 5.2f * s, 11.0f * s, 255, 212, 108, 0.55f);
        fillCircleBlend(fb, W, H, x, doorY - 5.0f * s, fmaxf(1.1f, 1.5f * s), rgb565(255, 244, 180), 0.95f);
    }
    // Crisp visual knock ripple arcs right at the front door when tapped!
    if (house.doorKnockFxTimer > 0.0f) {
        float u = 1.0f - (house.doorKnockFxTimer / 0.42f);
        float a = (1.0f - u) * 0.92f;
        float kx = x, ky = doorY + doorH * 0.46f;
        uint16_t kCol = rgb565(255, 242, 186);
        float r1 = (4.0f + u * 14.0f) * s;
        float r2 = (2.0f + u * 9.0f) * s;
        for (int k = 0; k < 10; ++k) {
            float a0 = k * (6.283185f / 10.0f), a1 = (k + 1) * (6.283185f / 10.0f);
            drawLineBlend(fb, W, H, kx + cosf(a0) * r1, ky + sinf(a0) * r1, kx + cosf(a1) * r1, ky + sinf(a1) * r1, kCol, a, fmaxf(1.1f, 1.4f * S));
            drawLineBlend(fb, W, H, kx + cosf(a0) * r2, ky + sinf(a0) * r2, kx + cosf(a1) * r2, ky + sinf(a1) * r2, kCol, a * 0.65f, 1.0f);
        }
    }
}

void NatureScene::drawPuddles(uint16_t* fb) {
    if (puddleLevel <= 0.04f) return;

    // Grounded, organic rainwater puddles that blend seamlessly into the wet meadow (ZERO floating sticker edge!)
    uint16_t skyRef = skyLut[min(H - 1, (int)(H * 0.40f))];
    // Wet meadow / soil tint matching current season so shoreline dissolves organically into the ground
    uint16_t dampDay, grassTuftDay;
    switch (activeSeason) {
        case SEASON_SPRING: dampDay = rgb565(64, 108, 42); grassTuftDay = rgb565(96, 154, 58); break;
        case SEASON_AUTUMN: dampDay = rgb565(84,  64, 28); grassTuftDay = rgb565(126, 92, 36); break;
        case SEASON_WINTER: dampDay = rgb565(58,  76, 68); grassTuftDay = rgb565(88, 110, 98); break;
        case SEASON_SUMMER:
        default:            dampDay = rgb565(52,  92, 34); grassTuftDay = rgb565(82, 134, 46); break;
    }
    uint16_t dampGround = lerp565(dampDay, rgb565(10, 24, 16), nightBlend * 0.80f);
    uint16_t tuftCol    = lerp565(grassTuftDay, rgb565(12, 34, 20), nightBlend * 0.78f);

    // Clear sky-blue water reflection: deeper bank-shaded blue in back, bright cerulean sky-blue in center!
    uint16_t deepBankBlue = lerp565(rgb565( 36,  98, 152), rgb565( 16,  42,  78), nightBlend * 0.74f);
    uint16_t midWaterBlue = lerp565(lerp565(rgb565( 66, 152, 224), skyRef, 0.24f), rgb565( 28,  72, 132), nightBlend * 0.70f);
    uint16_t skySheenCol  = lerp565(rgb565(156, 218, 255), rgb565( 78, 128, 186), nightBlend * 0.68f);
    uint16_t rippleCol    = lerp565(rgb565(224, 246, 255), rgb565(138, 182, 224), nightBlend * 0.65f);
    bool rainingNow = isRainyWeather();

    for (int i = 0; i < 3; ++i) {
        const auto& pd = puddles[i];
        float sc = constrain(puddleLevel, 0.0f, 1.0f);
        float rx = pd.rx * (0.50f + 0.50f * sc);
        float ry = pd.ry * (0.50f + 0.50f * sc);
        float invRx = 1.0f / fmaxf(2.0f, rx);
        float invRy = 1.0f / fmaxf(1.5f, ry);
        float seed = (float)i * 2.37f + 0.8f;

        int x0 = max(0, (int)floorf(pd.x - rx * 1.24f));
        int x1 = min(W - 1, (int)ceilf(pd.x + rx * 1.24f));
        int y0 = max(0, (int)floorf(pd.y - ry * 1.24f));
        int y1 = min(H - 1, (int)ceilf(pd.y + ry * 1.24f));

        // 1. Organic feathered puddle scan: damp ground halo -> shallow translucent edge -> glossy blue sky reflection!
        for (int py = y0; py <= y1; ++py) {
            float ny = ((py + 0.5f) - pd.y) * invRy;
            float ny2 = ny * ny;
            if (ny2 > 1.48f) continue;
            uint16_t* row = fb + py * W;
            // Subtle vertical reflection gradient: back bank reflects darker grass/hill, center reflects bright sky!
            float bankT = constrain((ny + 0.95f) * 0.55f, 0.0f, 1.0f);
            uint16_t rowWater = lerp565(deepBankBlue, midWaterBlue, bankT);

            for (int px = x0; px <= x1; ++px) {
                float nx = ((px + 0.5f) - pd.x) * invRx;
                // Gentle organic irregular shoreline (never a rigid geometric oval!)
                float warp = 0.13f * fastSin(nx * 3.6f + seed) + 0.07f * fastSin(nx * 6.8f - ny * 2.4f + seed * 1.7f) + 0.06f * nx * ny;
                float d2 = nx * nx + ny2 + warp;
                if (d2 >= 1.32f) continue;

                if (d2 >= 0.96f) {
                    // Soft damp-soil/wet-grass transition zone seamlessly grounding the puddle into the lawn!
                    float dampF = (1.32f - d2) * (1.0f / 0.36f);
                    uint8_t da = (uint8_t)(dampF * dampF * 9.5f * sc);
                    if (da > 0) row[px] = blend565_32(row[px], dampGround, da);
                } else {
                    // Water body: feathered translucent edge -> clear sky-blue mirror in the interior!
                    float edgeFade = constrain((0.96f - d2) * 3.4f, 0.0f, 1.0f);
                    float waterAlpha = (0.28f + 0.46f * edgeFade) * sc;
                    uint16_t wCol = rowWater;
                    // Soft feathered sky-sheen reflection patch (offset slightly upper-left, zero hard oval!)
                    float hx = (nx + 0.14f) * 1.45f;
                    float hy = (ny + 0.10f) * 1.85f;
                    float hd2 = hx * hx + hy * hy;
                    if (hd2 < 1.0f) {
                        float sh = (1.0f - hd2);
                        wCol = lerp565(wCol, skySheenCol, sh * sh * 0.62f);
                    }
                    uint8_t a32 = (uint8_t)constrain((int)(waterAlpha * 32.0f + 0.5f), 1, 26);
                    row[px] = blend565_32(row[px], wCol, a32);
                }
            }
        }

        // 2. Delicate concentric raindrop / splash ripples strictly inside the water surface!
        float rip = pd.rippleT;
        if (rip > 0.01f || rainingNow) {
            float rp = (rip > 0.01f) ? (1.0f - rip) : fmodf(windOffset * 1.15f + pd.ripplePhase, 1.0f);
            float ra = (1.0f - rp) * sc * (rip > 0.01f ? 0.78f : 0.48f);
            if (ra > 0.04f) {
                uint8_t a32 = (uint8_t)constrain((int)(ra * 32.0f + 0.5f), 2, 24);
                float rrx = rx * (0.14f + 0.66f * rp);
                float rry = ry * (0.14f + 0.66f * rp);
                for (int k = 0; k < 24; ++k) {
                    float a0 = k * (6.283185f / 24.0f);
                    int rxp = (int)(pd.x + fastSin(a0 + 1.5708f) * rrx);
                    int ryp = (int)(pd.y + fastSin(a0) * rry);
                    putPixelBlend(fb, W, H, rxp, ryp, rippleCol, a32);
                }
                if (rip > 0.25f) {
                    float rp2 = fmaxf(0.0f, rp - 0.25f);
                    float rrx2 = rx * (0.10f + 0.60f * rp2);
                    float rry2 = ry * (0.10f + 0.60f * rp2);
                    uint8_t a2 = (uint8_t)max(2, (int)(a32 * 0.68f));
                    for (int k = 0; k < 18; ++k) {
                        float a0 = k * (6.283185f / 18.0f);
                        putPixelBlend(fb, W, H, (int)(pd.x + fastSin(a0 + 1.5708f) * rrx2), (int)(pd.y + fastSin(a0) * rry2), rippleCol, a2);
                    }
                }
            }
        }

        // 3. Tiny meadow grass tufts overlapping the front/side bank so the puddle is physically seated IN the grass!
        for (int t = 0; t < 6; ++t) {
            float ang = 0.22f + t * 0.52f; // front-side shoreline arc (0.22 .. 2.82 rad)
            float tx = pd.x + cosf(ang) * rx * 0.94f;
            float ty = pd.y + sinf(ang) * ry * 0.92f + 0.8f * S;
            float gh = (3.0f + (t & 1) * 1.4f) * S;
            float lean = (t % 2 == 0 ? -1.4f : 1.4f) * S + fastSin(windOffset * 2.2f + t) * 0.7f * S;
            drawLineBlend(fb, W, H, tx, ty, tx + lean, ty - gh, tuftCol, 0.82f * sc, fmaxf(1.0f, 1.3f * S));
        }
    }
}

void NatureScene::drawSeasonalFestivalDecor(uint16_t* fb, bool isNight) {
    if (activeFestival == FEST_NONE) return;
    float s = S;

    if (activeFestival == FEST_KOINOBORI) {
        // 🎏 Children's Day Koinobori (こいのぼり) pole beside the house, rippling gracefully in the wind!
        float px = house.x - 74.0f * house.scale;
        float baseY = house.y + 4.0f * s;
        float poleH = 175.0f * s;
        float topY = baseY - poleH;
        uint16_t poleCol = lerp565(rgb565(178, 146, 108), rgb565(64, 52, 42), nightBlend * 0.7f);
        uint16_t goldCol = lerp565(rgb565(248, 210, 68), rgb565(140, 118, 46), nightBlend * 0.7f);
        drawLineBlend(fb, W, H, px, baseY, px, topY, poleCol, 1.0f, fmaxf(2.0f, 3.4f * s));
        // Golden finial ball + spinning Yagurama wind-wheel!
        fillCircleBlend(fb, W, H, px, topY - 3.0f * s, 3.6f * s, goldCol, 1.0f);
        float spin = windOffset * (3.5f + currentWindSpeed * 4.0f);
        for (int sp = 0; sp < 6; ++sp) {
            float a = spin + sp * 1.0472f;
            drawLineBlend(fb, W, H, px, topY + 6.0f * s, px + cosf(a) * 8.5f * s, topY + 6.0f * s + sinf(a) * 8.5f * s, goldCol, 0.92f, fmaxf(1.0f, 1.4f * s));
        }

        // Billowing Streamers (吹き流し + 真鯉 Black + 緋鯉 Red + 子鯉 Blue)!
        static const uint16_t K_COLS[4] = {
            rgb565(120, 212, 248), rgb565(38, 42, 52), rgb565(232, 62, 62), rgb565(56, 142, 232)
        };
        static const float K_YOFF[4] = { 18.0f, 44.0f, 74.0f, 100.0f };
        static const float K_LEN[4]  = { 68.0f, 64.0f, 52.0f,  40.0f };
        static const float K_RAD[4]  = {  5.5f,  9.5f,  7.8f,   6.2f };
        float windLift = constrain(0.35f + currentWindSpeed * 0.55f, 0.35f, 1.0f);
        for (int k = 0; k < 4; ++k) {
            float sy = topY + K_YOFF[k] * s;
            float len = K_LEN[k] * s * (0.72f + 0.28f * windLift);
            float rad = K_RAD[k] * s;
            uint16_t col = lerp565(K_COLS[k], rgb565(24, 28, 38), nightBlend * 0.65f);
            // Rope tie to pole
            drawLineBlend(fb, W, H, px, sy, px - 7.0f * s, sy + 2.0f * s, rgb565(220, 218, 210), 0.85f, 1.0f);
            float sx0 = px - 7.0f * s;
            float prevX = sx0, prevY = sy + 2.0f * s;
            for (int seg = 1; seg <= 6; ++seg) {
                float u = (float)seg / 6.0f;
                float droop = (1.0f - windLift) * u * u * 16.0f * s;
                float wave = fastSin(windOffset * (4.5f + currentWindSpeed * 2.5f) - u * 4.2f + k * 1.1f) * (3.5f + 2.5f * windLift) * u * s;
                float cx = sx0 - u * len;
                float cy = sy + 2.0f * s + droop + wave;
                float thick = rad * (1.0f - u * 0.52f) * 1.7f;
                uint16_t segCol = col;
                if (k == 0 && (seg & 1)) segCol = lerp565(rgb565(248, 128, 168), rgb565(62, 42, 54), nightBlend * 0.65f);
                drawLineBlend(fb, W, H, prevX, prevY, cx, cy, segCol, 0.96f, fmaxf(2.0f, thick));
                prevX = cx; prevY = cy;
            }
            // Carp mouth ring & cute big eye!
            if (k >= 1) {
                fillCircleBlend(fb, W, H, sx0 - 6.0f * s, sy + 1.5f * s, fmaxf(1.6f, rad * 0.38f), rgb565(250, 250, 252), 0.95f);
                fillCircleBlend(fb, W, H, sx0 - 6.8f * s, sy + 1.5f * s, fmaxf(0.9f, rad * 0.20f), rgb565(20, 22, 26), 0.98f);
            }
        }
    } else if (activeFestival == FEST_TANABATA) {
        // 🎋 Tanabata Bamboo (笹飾り) with colorful swaying Tanzaku strips + Starry Milky Way (天の川)!
        if (isNight || nightBlend > 0.35f) {
            // Shimmering diagonal Milky Way band across the sky!
            float mwA = fmaxf(nightBlend, 0.35f) * (1.0f - cloudyBlend * 0.7f - rainSkyBlend * 0.85f);
            if (mwA > 0.08f) {
                for (int i = 0; i < 16; ++i) {
                    float u = (float)i / 15.0f;
                    float mx = W * (0.10f + u * 0.80f);
                    float my = H * (0.44f - u * 0.36f) + sinf(u * 6.0f) * 12.0f * s;
                    fillGlowAdd(fb, W, H, mx, my, 46.0f * s, 140, 185, 255, mwA * 0.14f);
                    fillCircleBlend(fb, W, H, mx + sinf(i * 3.7f) * 16.0f * s, my + cosf(i * 2.9f) * 10.0f * s,
                                    fmaxf(1.0f, 1.4f * s), rgb565(245, 250, 255), mwA * (0.55f + 0.45f * sinf(windOffset * 2.5f + i)));
                }
            }
        }
        float bx = house.x - 66.0f * house.scale;
        float by = house.y + 3.0f * s;
        float sway = fastSin(windOffset * 1.8f) * (4.0f + currentWindSpeed * 5.0f) * s;
        uint16_t bamCol = lerp565(rgb565(56, 152, 68), rgb565(18, 56, 28), nightBlend * 0.72f);
        uint16_t leafCol = lerp565(rgb565(74, 178, 82), rgb565(24, 68, 34), nightBlend * 0.72f);
        drawLineBlend(fb, W, H, bx, by, bx + sway * 0.4f, by - 55.0f * s, bamCol, 1.0f, fmaxf(2.0f, 3.0f * s));
        drawLineBlend(fb, W, H, bx + sway * 0.4f, by - 55.0f * s, bx + sway, by - 115.0f * s, bamCol, 1.0f, fmaxf(1.5f, 2.2f * s));
        static const uint16_t TAN_COLS[5] = {
            rgb565(248, 96, 126), rgb565(252, 220, 72), rgb565(96, 206, 252), rgb565(144, 232, 126), rgb565(212, 148, 252)
        };
        for (int bi = 0; bi < 5; ++bi) {
            float frac = 0.36f + bi * 0.14f;
            float nx = bx + sway * frac;
            float ny = by - 115.0f * s * frac;
            float side = (bi & 1) ? 1.0f : -1.0f;
            float tx = nx + side * (22.0f + (bi % 2) * 8.0f) * s + sway * 0.25f;
            float ty = ny - 10.0f * s;
            drawLineBlend(fb, W, H, nx, ny, tx, ty, leafCol, 0.96f, fmaxf(1.2f, 1.6f * s));
            fillEllipseRot(fb, W, H, tx, ty, 7.5f * s, 2.5f * s, side * -0.4f, leafCol, 0.95f);
            // Swaying colorful tanzaku paper strip!
            float tSway = fastSin(windOffset * 3.8f + bi * 1.3f) * (2.5f + currentWindSpeed * 3.0f) * s;
            uint16_t tc = lerp565(TAN_COLS[bi], rgb565(64, 68, 86), nightBlend * 0.45f);
            drawLineBlend(fb, W, H, tx, ty, tx + tSway, ty + 13.0f * s, tc, 0.96f, fmaxf(2.5f, 4.2f * s));
        }
    } else if (activeFestival == FEST_HALLOWEEN) {
        // 🎃 Halloween Jack-o'-lanterns glowing by the house + playful night ghost & bats!
        auto drawPumpkin = [&](float px, float py, float r) {
            uint16_t pCol = lerp565(rgb565(238, 122, 24), rgb565(128, 62, 14), nightBlend * 0.55f);
            fillEllipseRot(fb, W, H, px, py, r * 1.18f, r * 0.92f, 0.0f, pCol, 1.0f);
            drawLineBlend(fb, W, H, px, py - r * 0.9f, px + r * 0.2f, py - r * 1.35f, rgb565(62, 118, 44), 1.0f, fmaxf(1.4f, 2.0f * s));
            // Glowing carved eyes & toothy grin!
            float flick = 0.78f + 0.22f * sinf(windOffset * 11.0f + px);
            uint16_t glowC = rgb565(255, 224, 78);
            if (isNight || nightBlend > 0.35f) {
                fillGlowAdd(fb, W, H, px, py, r * 2.8f, 255, 160, 32, 0.45f * flick);
            }
            fillCircleBlend(fb, W, H, px - r * 0.38f, py - r * 0.16f, fmaxf(1.1f, r * 0.22f), glowC, 0.95f * flick);
            fillCircleBlend(fb, W, H, px + r * 0.38f, py - r * 0.16f, fmaxf(1.1f, r * 0.22f), glowC, 0.95f * flick);
            drawLineBlend(fb, W, H, px - r * 0.45f, py + r * 0.32f, px + r * 0.45f, py + r * 0.32f, glowC, 0.95f * flick, fmaxf(1.2f, r * 0.22f));
        };
        drawPumpkin(house.x - 56.0f * house.scale, house.y - 4.0f * s, 9.5f * s);
        drawPumpkin(house.x - 42.0f * house.scale, house.y - 2.0f * s, 7.2f * s);
        drawPumpkin(house.x + 54.0f * house.scale, house.y - 3.5f * s, 8.8f * s);

        // Cute floating little ghost & tiny bats around dusk/night!
        if (isNight || nightBlend > 0.28f || debugFestival == FEST_HALLOWEEN) {
            float gx = house.x - 95.0f * house.scale + sinf(windOffset * 1.1f) * 32.0f * s;
            float gy = house.y - 62.0f * s + cosf(windOffset * 2.1f) * 11.0f * s;
            fillGlowAdd(fb, W, H, gx, gy, 18.0f * s, 210, 230, 255, 0.32f);
            fillCircleBlend(fb, W, H, gx, gy - 4.0f * s, 6.8f * s, rgb565(246, 250, 255), 0.78f);
            fillRectBlend(fb, W, H, (int)(gx - 6.8f * s), (int)(gy - 4.0f * s), max(4, (int)(13.6f * s)), max(4, (int)(9.5f * s)), rgb565(246, 250, 255), 195);
            fillCircleBlend(fb, W, H, gx - 2.2f * s, gy - 4.5f * s, fmaxf(1.0f, 1.2f * s), rgb565(26, 28, 38), 0.95f);
            fillCircleBlend(fb, W, H, gx + 2.2f * s, gy - 4.5f * s, fmaxf(1.0f, 1.2f * s), rgb565(26, 28, 38), 0.95f);
            // 2 tiny fluttering bats circling above roof
            for (int bi = 0; bi < 2; ++bi) {
                float bx = house.x + sinf(windOffset * 1.5f + bi * 3.1f) * 85.0f * s;
                float by = house.y - 115.0f * house.scale - 18.0f * s + cosf(windOffset * 2.4f + bi * 2.0f) * 14.0f * s;
                float fl = sinf(windOffset * 14.0f + bi * 2.2f) * 4.5f * s;
                uint16_t batC = rgb565(28, 24, 38);
                drawLineBlend(fb, W, H, bx, by, bx - 7.5f * s, by - fl, batC, 0.95f, fmaxf(1.4f, 2.0f * s));
                drawLineBlend(fb, W, H, bx, by, bx + 7.5f * s, by - fl, batC, 0.95f, fmaxf(1.4f, 2.0f * s));
                fillCircleBlend(fb, W, H, bx, by, fmaxf(1.2f, 1.8f * s), batC, 0.95f);
            }
        }
    } else if (activeFestival == FEST_HANAMI) {
        // 🌸 Hanami picnic blanket with bento box & three-color dango under the cherry blossom tree!
        float mx = W * 0.87f;
        float my = H * 0.71f;
        uint16_t matCol = lerp565(rgb565(82, 168, 242), rgb565(34, 68, 108), nightBlend * 0.65f);
        uint16_t matTrim = lerp565(rgb565(255, 206, 224), rgb565(112, 86, 98), nightBlend * 0.65f);
        float px[4] = { mx - 46.0f * s, mx + 42.0f * s, mx + 52.0f * s, mx - 56.0f * s };
        float py[4] = { my - 5.0f * s,  my - 5.0f * s,  my + 11.0f * s, my + 11.0f * s };
        fillPolygonBlend(fb, W, H, px, py, 4, matCol, 0.92f);
        drawLineBlend(fb, W, H, px[0], py[0], px[1], py[1], matTrim, 0.85f, fmaxf(1.2f, 1.8f * s));
        // Cute stacked bento box + pink/white/green hanami dango!
        fillRectBlend(fb, W, H, (int)(mx - 7.0f * s), (int)(my - 2.0f * s), max(4, (int)(13.0f * s)), max(3, (int)(6.5f * s)), rgb565(198, 52, 48), 255);
        fillCircleBlend(fb, W, H, mx + 14.0f * s, my + 1.5f * s, 2.2f * s, rgb565(255, 166, 196), 1.0f);
        fillCircleBlend(fb, W, H, mx + 18.0f * s, my + 1.5f * s, 2.2f * s, rgb565(252, 250, 246), 1.0f);
        fillCircleBlend(fb, W, H, mx + 22.0f * s, my + 1.5f * s, 2.2f * s, rgb565(128, 202, 108), 1.0f);
    }
}

void NatureScene::drawTree(uint16_t* fb) {
    // Dynamic organic tree-canopy wind sway (shared identically by BOTH the cast shadow & tree foliage!)
    float treeH = (float)max(1, treeBaseY - treeTopY);
    float invTreeH = 1.0f / treeH;
    float gustWave = (fastSin(windOffset * 1.15f) + 0.45f * fastSin(windOffset * 2.7f) - 0.35f) * currentWindSpeed * 7.8f * S;
    float rustleAmp = currentWindSpeed * 1.1f * S;

    float sa = 0.0f, dxH = 0.0f, dyH = 0.0f;
    getCastShadowParams(sa, dxH, dyH, treeTrunkX);

    // 0. PHOTOREALISTIC RAY-CAST TREE SHADOW (Soft Distance-Widening Penumbra + Root Contact AO + Dancing Komorebi "木漏れ日"!):
    // Welded PIXEL-EXACTLY to the bottom of the trunk (h=0 -> y=treeTrunkBotY, x=[trX0..trX1])!
    if (sa > 0.015f && !treeSpans.empty()) {
        // Physically tinted shadow color: cool blue-green sky-bounce in daytime, deep violet-plum at golden hour, cool indigo at night!
        float golden = 0.0f;
        if (currentHourFloat >= 5.0f && currentHourFloat <= 7.4f)      golden = 1.0f - fabsf(currentHourFloat - 6.1f) / 1.3f;
        else if (currentHourFloat >= 16.4f && currentHourFloat <= 18.7f) golden = 1.0f - fabsf(currentHourFloat - 17.6f) / 1.2f;
        golden = constrain(golden, 0.0f, 1.0f);
        uint16_t daySh = lerp565(rgb565(12, 30, 26), rgb565(28, 18, 34), golden * 0.65f);
        uint16_t shCol = lerp565(daySh, rgb565(6, 12, 24), nightBlend * 0.78f);
        float baseAlpha = constrain(sa * 0.86f, 0.0f, 0.36f);

        static constexpr int MAX_SH_ROWS = 72;
        int16_t rawMinX[MAX_SH_ROWS];
        int16_t rawMaxX[MAX_SH_ROWS];
        for (int r = 0; r < MAX_SH_ROWS; ++r) { rawMinX[r] = 32000; rawMaxX[r] = -32000; }

        int baseRowY = (int)roundf(treeTrunkBotY);
        float dxProj = dxH * 0.72f;
        float dyProj = fmaxf(0.16f, dyH * 1.05f);
        int maxUsedRow = -1;

        for (const auto& sp : treeSpans) {
            float h = treeTrunkBotY - (float)sp.y;
            if (h < -0.5f) continue;
            if (h < 0.0f) h = 0.0f;
            int swayX = 0;
            if (!sp.isTrunk) {
                float hFrac = constrain((float)(treeBaseY - sp.y) * invTreeH, 0.0f, 1.0f);
                swayX = (int)roundf(gustWave * hFrac * hFrac);
            }
            int sx0 = (int)roundf((float)(sp.x0 + swayX) + dxProj * h);
            int sx1 = (int)roundf((float)(sp.x1 + swayX) + dxProj * h);
            int r0 = (int)floorf(dyProj * h);
            int r1 = (int)ceilf(dyProj * (h + 1.0f));
            if (r0 < 0) r0 = 0;
            if (r1 >= MAX_SH_ROWS) r1 = MAX_SH_ROWS - 1;
            for (int r = r0; r <= r1; ++r) {
                if (sx0 < rawMinX[r]) rawMinX[r] = (int16_t)sx0;
                if (sx1 > rawMaxX[r]) rawMaxX[r] = (int16_t)sx1;
                if (r > maxUsedRow) maxUsedRow = r;
            }
        }

        if (maxUsedRow >= 1) {
            // Smooth outer silhouette contour across rows (keeping r=0..1 welded pixel-exact to the trunk roots!)
            float smMinX[MAX_SH_ROWS], smMaxX[MAX_SH_ROWS];
            for (int r = 0; r <= maxUsedRow; ++r) {
                if (r <= 1 || r == maxUsedRow || rawMinX[r - 1] > rawMaxX[r - 1] || rawMinX[r + 1] > rawMaxX[r + 1]) {
                    smMinX[r] = (float)rawMinX[r];
                    smMaxX[r] = (float)rawMaxX[r];
                } else {
                    smMinX[r] = 0.25f * rawMinX[r - 1] + 0.50f * rawMinX[r] + 0.25f * rawMinX[r + 1];
                    smMaxX[r] = 0.25f * rawMaxX[r - 1] + 0.50f * rawMaxX[r] + 0.25f * rawMaxX[r + 1];
                }
            }

            float invMaxR = 1.0f / (float)max(1, maxUsedRow);
            float komoPhase = windOffset * 1.15f;
            float invS = (S > 0.01f) ? (1.0f / S) : 1.0f;

            // Soft feathered tip extension (3 extra penumbra rows beyond far crown edge!)
            int drawRows = min(MAX_SH_ROWS - 1, maxUsedRow + 3);
            for (int r = 0; r <= drawRows; ++r) {
                int py = baseRowY + r;
                if (py < 0 || py >= H) continue;
                int srcR = min(r, maxUsedRow);
                if (rawMinX[srcR] > rawMaxX[srcR]) continue;

                float rFrac = constrain((float)r * invMaxR, 0.0f, 1.0f);
                // Natural optical penumbra: crisp near trunk base, diffusing wider out at the crown AND softer at low sunset/sunrise sun!
                float lowSunSoft = 1.0f + constrain(fabsf(dxH) * 0.28f, 0.0f, 0.52f);
                float penumbra = (1.8f + rFrac * 9.2f) * lowSunSoft * S;
                float edgePad  = penumbra * 0.65f;
                float leftEdge  = smMinX[srcR] - edgePad;
                float rightEdge = smMaxX[srcR] + edgePad;
                float spanW = rightEdge - leftEdge;
                if (spanW < 1.0f) continue;

                // Soft vertical feather at far crown tip + gentle distance attenuation + subtle root contact AO!
                float tipFade = 1.0f;
                if (r > maxUsedRow) {
                    tipFade = 1.0f - (float)(r - maxUsedRow) / 3.5f;
                    tipFade = tipFade * tipFade;
                } else if (rFrac > 0.78f) {
                    float u = (1.0f - rFrac) / 0.22f;
                    tipFade = 0.45f + 0.55f * (u * u * (3.0f - 2.0f * u));
                }
                float distFade = (r <= 3) ? (1.16f - (float)r * 0.04f) : (1.02f - 0.34f * rFrac);
                float rowAlpha = baseAlpha * distFade * tipFade;
                if (rowAlpha <= 0.008f) continue;

                int x0 = max(0, (int)floorf(leftEdge));
                int x1 = min(W - 1, (int)ceilf(rightEdge));
                if (x0 > x1) continue;

                float invPen = 1.0f / fmaxf(1.2f, penumbra);
                bool inCanopy = (rFrac > 0.24f && spanW > 22.0f * S);
                float ky = (float)r * 0.26f * invS;
                uint16_t* row = fb + py * W;

                for (int xx = x0; xx <= x1; ++xx) {
                    float fx = (float)xx + 0.5f;
                    float dEdge = fminf(fx - leftEdge, rightEdge - fx);
                    if (dEdge <= 0.0f) continue;
                    float edgeF = (dEdge >= penumbra) ? 1.0f : (dEdge * invPen);
                    if (edgeF < 1.0f) edgeF = edgeF * edgeF * (3.0f - 2.0f * edgeF); // Silky cubic penumbra rolloff!

                    // Subtle dancing dappled sunlight ("木漏れ日") filtering organically through swaying outer foliage!
                    float komo = 1.0f;
                    if (inCanopy && edgeF > 0.15f) {
                        float kx = (fx - smMinX[srcR]) * 0.14f * invS;
                        float dapple = fastSin(kx * 1.45f + ky * 1.15f - komoPhase) * fastSin(kx * 0.95f - ky * 1.65f + komoPhase * 0.7f);
                        // Stronger leaf-dapple toward outer canopy fringe, denser solid shade in crown core!
                        float fringe = 1.0f - 0.55f * edgeF * (1.0f - rFrac * 0.5f);
                        komo = constrain(0.86f + dapple * 0.24f * fringe, 0.58f, 1.06f);
                    }

                    uint8_t a32 = (uint8_t)constrain((int)(rowAlpha * edgeF * komo * 32.0f + 0.5f), 0, 14);
                    if (a32 > 0) row[xx] = blend565_32(row[xx], shCol, a32);
                }
            }
        }
    } else {
        // Cloudy/overcast/rain: zero directional cast shadow, ONLY a super-soft diffuse root contact grounding shadow!
        uint16_t aoCol = lerp565(rgb565(16, 30, 22), rgb565(6, 12, 20), nightBlend * 0.75f);
        fillEllipseRot(fb, W, H, treeTrunkX, treeTrunkBotY + 1.0f * S, treeTrunkHalfW * 1.55f, 2.4f * S, 0.0f, aoCol, 0.11f);
    }

    // Directional Sun/Moon 3D self-shading on the tree trunk & foliage (sunlit side vs shadow side!)
    float lightDir = (sa > 0.02f) ? -constrain(dxH * 1.10f, -1.0f, 1.0f) : 0.0f; // -1:lit from left, +1:lit from right
    float lightStr = (sa > 0.02f) ? constrain(sa * 2.6f, 0.0f, 1.0f) : 0.0f;
    uint16_t trunkCol   = lerp565(rgb565(93, 64, 55), rgb565(18, 18, 18), nightBlend);
    uint16_t trunkLit   = lerp565(trunkCol, lerp565(rgb565(156, 114, 86), rgb565(52, 60, 74), nightBlend), 0.36f * lightStr);
    uint16_t trunkShade = lerp565(trunkCol, rgb565(16, 12, 16), 0.42f * (0.35f + 0.65f * lightStr));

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

    // Per-bough physical snow load colors + directional sun-side highlight (warm golden-amber at sunset/sunrise!) / shadow-side depth!
    float goldenRim = 0.0f;
    if (currentHourFloat >= 5.2f && currentHourFloat <= 7.4f)      goldenRim = 1.0f - fabsf(currentHourFloat - 6.2f) / 1.2f;
    else if (currentHourFloat >= 15.8f && currentHourFloat <= 18.2f) goldenRim = 1.0f - fabsf(currentHourFloat - 17.0f) / 1.2f;
    goldenRim = constrain(goldenRim, 0.0f, 1.0f);
    uint16_t snowTopCol = lerp565(rgb565(248, 252, 255), rgb565(170, 192, 218), nightBlend * 0.74f);
    uint16_t snowLipCol = lerp565(rgb565(192, 210, 230), rgb565( 96, 118, 150), nightBlend * 0.76f);
    uint16_t dayRimCol  = lerp565(rgb565(255, 242, 196), rgb565(255, 168, 86), goldenRim * 0.80f);
    uint16_t sunRimTint = lerp565(dayRimCol, rgb565(156, 184, 224), nightBlend);
    uint16_t shdTint    = lerp565(rgb565(16, 36, 28), rgb565(6, 12, 22), nightBlend);

    uint16_t snowBoughCol[4][3][3]; // [boughIdx][shade][snowZone]
    int boughSagY[4];
    for (int b = 0; b < 4; ++b) {
        float bSnow = constrain(fmaxf((snowLevel - 0.14f) * 0.65f, snowZones[b].load * 1.15f), 0.0f, 0.96f);
        if (snowLevel < 0.14f) bSnow = 0.0f;
        boughSagY[b] = (int)roundf(snowZones[b].sag);
        // Subtle 3D directional lighting on left (b=1) vs right (b=2) & lower underside (b=3) boughs!
        float dirBias = (b == 1) ? (-lightDir) : ((b == 2) ? lightDir : ((b == 3) ? -0.35f : 0.25f));
        for (int sh = 0; sh < 3; ++sh) {
            uint16_t lc = leafCol[sh];
            if (lightStr > 0.05f) {
                if (dirBias > 0.05f)      lc = lerp565(lc, sunRimTint, dirBias * 0.14f * lightStr);
                else if (dirBias < -0.05f) lc = lerp565(lc, shdTint, (-dirBias) * 0.22f * lightStr);
            }
            snowBoughCol[b][sh][0] = lc;
            snowBoughCol[b][sh][1] = (bSnow > 0.02f) ? lerp565(lc, snowLipCol, bSnow * 0.72f) : lc;
            snowBoughCol[b][sh][2] = (bSnow > 0.02f) ? lerp565(lc, snowTopCol, bSnow * 0.96f) : lc;
        }
    }

    // Draw 3D cylindrical shaded tree trunk & dynamic wind-swaying boughs!
    float invTrunkW = 1.0f / fmaxf(2.0f, treeTrunkHalfW * 2.0f);
    for (const auto& sp : treeSpans) {
        if (sp.isTrunk) {
            int x0 = max(0, (int)sp.x0);
            int x1 = min(W - 1, (int)sp.x1);
            if (x0 > x1) continue;
            // Upper trunk tucked right under the foliage canopy receives soft canopy shade!
            float underCanopy = constrain(((treeTrunkBotY - 22.0f * S) - (float)sp.y) / (18.0f * S), 0.0f, 1.0f);
            uint16_t* row = fb + sp.y * W;
            for (int xx = x0; xx <= x1; ++xx) {
                float u = ((float)xx - (treeTrunkX - treeTrunkHalfW)) * invTrunkW; // 0=left .. 1=right
                // Cylindrical lighting gradient aligned to Sun/Moon side (lightDir < 0 -> left lit; lightDir > 0 -> right lit)
                float litF = (lightDir >= 0.0f) ? u : (1.0f - u);
                uint16_t tc = (litF > 0.52f)
                                  ? lerp565(trunkCol, trunkLit, (litF - 0.52f) * 1.9f)
                                  : lerp565(trunkShade, trunkCol, litF * 1.92f);
                if (underCanopy > 0.02f) tc = lerp565(tc, trunkShade, underCanopy * 0.42f);
                row[xx] = tc;
            }
            continue;
        }
        uint16_t c = snowBoughCol[sp.boughIdx & 3][sp.shade][sp.snowZone];
        float hFrac = constrain((float)(treeBaseY - sp.y) * invTreeH, 0.0f, 1.0f);
        float rustle = fastSin(windOffset * 5.2f + sp.y * 0.25f) * rustleAmp * hFrac;
        int shiftX = (int)roundf(gustWave * hFrac * hFrac + rustle);
        int drawY = constrain((int)sp.y + boughSagY[sp.boughIdx & 3], 0, H - 1);
        int x0 = max(0, (int)sp.x0 + shiftX);
        int x1 = min(W - 1, (int)sp.x1 + shiftX);
        if (x0 > x1) continue;
        uint16_t* row = fb + drawY * W;
        int xx = x0;
        if (x1 - xx >= 4) {
            if ((uintptr_t)(row + xx) & 2) row[xx++] = c;
            uint32_t c32 = ((uint32_t)c << 16) | c;
            uint32_t* p32 = (uint32_t*)(row + xx);
            int pairs = (x1 - xx + 1) >> 1;
            for (int k = 0; k < pairs; ++k) p32[k] = c32;
            xx += pairs << 1;
        }
        while (xx <= x1) row[xx++] = c;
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

void NatureScene::drawResidents(uint16_t* fb, int onlyIdx) {
    if (onlyIdx == -2) {
        // Shared post-pass ONLY: Radio Taiso boombox & Tag sparkle burst!
        if (house.taisoActive) {
            float rx = house.taisoRadioX;
            float ry = house.y + 1.5f * S;
            float rs = S;
            drawGroundCastShadow(fb, rx, ry, 7.0f * rs, 1.8f * rs, 8.0f * rs, 0.85f);
            uint16_t antCol = lerp565(rgb565(216, 224, 234), rgb565(120, 130, 145), nightBlend * 0.6f);
            drawLineBlend(fb, W, H, rx + 3.5f * rs, ry - 7.5f * rs, rx + 8.5f * rs, ry - 16.5f * rs, antCol, 0.95f, fmaxf(1.0f, 1.1f * rs));
            fillCircleBlend(fb, W, H, rx + 8.5f * rs, ry - 16.5f * rs, fmaxf(0.9f, 1.1f * rs), antCol, 1.0f);
            uint16_t hndCol = lerp565(rgb565(75, 82, 92), rgb565(36, 40, 48), nightBlend * 0.6f);
            drawLineBlend(fb, W, H, rx - 3.5f * rs, ry - 8.2f * rs, rx + 3.5f * rs, ry - 8.2f * rs, hndCol, 1.0f, fmaxf(1.1f, 1.3f * rs));
            uint16_t bodyCol = lerp565(rgb565(228, 68, 62), rgb565(120, 36, 36), nightBlend * 0.65f);
            uint16_t trimCol = lerp565(rgb565(244, 238, 222), rgb565(138, 136, 128), nightBlend * 0.65f);
            fillRectBlend(fb, W, H, (int)(rx - 6.0f * rs), (int)(ry - 7.5f * rs), max(4, (int)(12.0f * rs)), max(4, (int)(7.5f * rs)), bodyCol, 255);
            fillCircleBlend(fb, W, H, rx - 2.4f * rs, ry - 3.6f * rs, 2.3f * rs, rgb565(46, 42, 42), 0.92f);
            fillRectBlend(fb, W, H, (int)(rx + 0.8f * rs), (int)(ry - 5.6f * rs), max(2, (int)(4.0f * rs)), max(2, (int)(2.2f * rs)), trimCol, 240);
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
        if (house.tagSparkleTimer > 0.0f) {
            float tNorm = house.tagSparkleTimer / 0.60f;
            float rad = (1.0f - tNorm) * 16.0f * S + 4.0f * S;
            uint16_t spCol = rgb565(255, 232, 96);
            for (int k = 0; k < 6; ++k) {
                float ang = k * (6.2831853f / 6.0f) + (1.0f - tNorm) * 0.8f;
                drawLineBlend(fb, W, H, house.tagSparkleX + cosf(ang) * (rad * 0.45f), house.tagSparkleY + sinf(ang) * (rad * 0.45f),
                              house.tagSparkleX + cosf(ang) * rad, house.tagSparkleY + sinf(ang) * rad, spCol, tNorm * 0.9f, fmaxf(1.2f, 1.8f * S));
            }
        }
        return;
    }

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
        bool isHappySkipHome = (r.isChild && r.action == RES_ACT_JUMP && r.state == 5);
        p.walkBob = fabsf(sinf(r.animCycle)) * (isHappySkipHome ? 3.8f : (isTagRunning ? 1.45f : 1.05f)) * sc * wb;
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
        } else if (isActing && r.action == RES_ACT_BUG_CATCH && bugCatch.active && bugCatch.stage == 1) {
            // Stealthy quiet crouch while creeping up on beetle/stag/butterfly with bug net!
            p.leanX = fdir * 2.2f * sc;
            p.leanY = 2.0f * sc;
        } else if (r.action == RES_ACT_FISHING && fishing.active &&
                   ((fishing.disappointed && (fishing.stage == 13 || fishing.stage == 9)) ||
                    (isActing && fishing.stage == 8 && fishing.timer >= 1.35f))) {
            // Slumped shoulders & bowed head when empty-handed ("ボウズ…" / inspecting empty hook after no bite!)
            bool deepSlump = (fishing.stage == 13 || fishing.lookBackTimer > 0.0f || fishing.stage == 8);
            p.leanX = fdir * (deepSlump ? 2.1f : 1.7f) * sc;
            p.leanY = (deepSlump ? 2.3f : 1.6f) * sc;
        } else if (isActing && r.action == RES_ACT_FISHING && fishing.active && r.style == fishing.leadStyle && fishing.stage == 7) {
            // Smooth forward-down lean toward the bucket as lead angler (Dad or Mom) places the caught fish inside BY HAND!
            float t = fishing.timer;
            float leanEnv = 0.0f;
            if (t >= 0.65f && t < 1.50f)      leanEnv = constrain((t - 0.65f) / 0.60f, 0.0f, 1.0f);
            else if (t >= 1.50f && t < 1.85f) leanEnv = 1.0f;
            else if (t >= 1.85f)              leanEnv = constrain(1.0f - (t - 1.85f) / 0.45f, 0.0f, 1.0f);
            float sEnv = leanEnv * leanEnv * (3.0f - 2.0f * leanEnv);
            p.leanX = sEnv * 2.5f * sc;
            p.leanY = sEnv * 3.1f * sc;
        } else if (isActing && r.action == RES_ACT_FISHING && fishing.active && r.style == fishing.leadStyle &&
                   ((fishing.stage == 2 && fishing.timer < 0.56f) ||
                    (fishing.stage == 5 && fishing.timer < 0.85f) ||
                    (fishing.stage == 8 && fishing.timer < 0.75f))) {
            // Athletic backward torso lean while winding rod back to cast OR pulling rod firmly backward!
            float leanAmt = constrain(fishing.rodAng, 0.0f, 1.0f);
            p.leanX = leanAmt * 2.2f * sc;
            p.leanY = -leanAmt * 0.4f * sc;
        } else if (isActing && r.action == RES_ACT_CAT_DOOR) {
            // Warm affectionate slight forward bend & gentle nodding toward the pet cat at the doorstep!
            float nod = sinf(r.animCycle * 0.7f) * 0.45f * sc;
            p.leanX = -2.3f * sc;
            p.leanY = 1.85f * sc + nod;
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
        // Subtle moving rope shadow on meadow ONLY when direct Sun/Moon light is present!
        if (sinP > 0.25f) {
            float sa, dxH, dyH;
            getCastShadowParams(sa, dxH, dyH, (x0 + x1) * 0.5f);
            if (sa > 0.02f) {
                drawLineBlend(fb, W, H, x0 + 6 * S + dxH * 4 * S, groundY + 1.5f * S, x1 - 6 * S + dxH * 4 * S, groundY + 1.5f * S,
                              rgb565(16, 28, 18), (sinP - 0.25f) * sa, fmaxf(1.0f, 1.5f * S));
            }
        }
    };

    // Draw rope BEHIND child when swinging overhead!
    if (onlyIdx < 0 || (onlyIdx >= 0 && (size_t)onlyIdx < nRes && house.residents[onlyIdx].action == RES_ACT_ROPE_JUMP)) {
        drawJumpRope(false);
    }

    for (size_t i = 0; i < nRes; ++i) {
        if (onlyIdx >= 0 && (int)i != onlyIdx) continue;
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
        // Active play (Jump Rope, Tag, Snowman, Radio Taiso, Puddle Splash) wears raincoats / yellow rain boots in wet weather!
        bool isDoorwayBrief = (r.action == RES_ACT_CAT_DOOR);
        bool isHandsBusyActivity = (r.action == RES_ACT_ROPE_TURN_L || r.action == RES_ACT_ROPE_TURN_R ||
                                    r.action == RES_ACT_ROPE_JUMP || r.action == RES_ACT_TAG_PLAY ||
                                    r.action == RES_ACT_BUILD_SNOWMAN || r.action == RES_ACT_RADIO_TAISO ||
                                    r.action == RES_ACT_PUDDLE_SPLASH || r.action == RES_ACT_VALENTINE ||
                                    r.action == RES_ACT_HANAMI || r.action == RES_ACT_STONE_SKIP ||
                                    r.action == RES_ACT_DUCK_PRANK || r.action == RES_ACT_FISHING ||
                                    r.action == RES_ACT_FEEDING || r.action == RES_ACT_BUG_CATCH);
        if (r.action == RES_ACT_PUDDLE_SPLASH) {
            // Bright yellow raincoat + yellow hood + tall bright yellow rain boots ("長靴")!
            o.isCoat = true;
            o.top = lerp565(rgb565(248, 202, 44), rgb565(132, 108, 28), nightBlend * 0.65f);
            o.topShade = lerp565(rgb565(212, 164, 24), rgb565(104, 82, 18), nightBlend * 0.65f);
            o.hatType = 3; o.hat = o.top;
            o.shoe = lerp565(rgb565(250, 212, 48), rgb565(142, 118, 30), nightBlend * 0.65f);
        } else if (wet && isHandsBusyActivity && !isDoorwayBrief) {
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

        // 1. Real Sun/Moon directional cast shadow (vanishes in cloudy/rainy, stretches with sun angle!)
        drawGroundCastShadow(fb, r.x, groundY, 4.0f * sc, 1.2f * sc, 21.0f * sc, 0.90f);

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
            // Shoe (or tall bright yellow rain boots when splashing in puddles!)
            if (r.action == RES_ACT_PUDDLE_SPLASH) {
                drawLineBlend(fb, W, H, (midX + fx) * 0.5f, (midY + fy) * 0.5f, fx, fy - 0.5f * sc, o.shoe, 1.0f, legThick * 1.15f);
                fillEllipseRot(fb, W, H, fx + 0.9f * sc * dir, fy - 0.5f * sc, 2.05f * sc, 1.15f * sc, 0.0f, o.shoe, 1.0f);
            } else {
                fillEllipseRot(fb, W, H, fx + 0.8f * sc * dir, fy - 0.5f * sc, 1.85f * sc, 1.0f * sc, 0.0f, o.shoe, 1.0f);
            }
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
        if (wet && !isHandsBusyActivity && !isDoorwayBrief) {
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
        } else if (r.petTimer > 0.0f) {
            // Gently reaching down & patting ("なでなで") a friendly animal!
            float pat = sinf(r.petTimer * 9.5f) * 1.4f * sc;
            drawArm(shoulderX, shoulderY, shoulderX + dirSign * 5.6f * sc, shoulderY + 6.4f * sc + pat, o.top, false);
        } else if (isActing && r.action == RES_ACT_PUDDLE_SPLASH) {
            // Child happily flinging arms out wide while splashing "チャポンチャポン!" in rain boots!
            float sp = fabsf(sinf(r.animCycle * 1.15f)) * 4.2f * sc;
            drawArm(shoulderX, shoulderY, shoulderX + dirSign * 4.8f * sc, shoulderY + 2.2f * sc - sp, o.top, false);
        } else if (isActing && r.action == RES_ACT_VALENTINE) {
            // Mom holds out cute pink ribboned Valentine chocolate box; Dad happily reaches out to receive it!
            float reach = r.chocoGiven ? 5.8f : 4.2f;
            float hx = shoulderX + dirSign * reach * sc;
            float hy = shoulderY + 2.8f * sc;
            drawArm(shoulderX, shoulderY, hx, hy, o.top, false);
            if (r.style == STYLE_MOM && r.hasChocoBox) {
                float bx = r.chocoGiven ? (hx + 2.4f * sc) : hx;
                int bs = max(3, (int)(3.8f * sc));
                fillRectBlend(fb, W, H, (int)(bx - bs * 0.5f), (int)(hy - bs * 0.6f), bs, bs, rgb565(242, 112, 152), 255);
                drawLineBlend(fb, W, H, bx, hy - bs * 0.6f, bx, hy + bs * 0.4f, rgb565(255, 224, 96), 0.98f, 1.0f);
                drawLineBlend(fb, W, H, bx - bs * 0.5f, hy - bs * 0.1f, bx + bs * 0.5f, hy - bs * 0.1f, rgb565(255, 224, 96), 0.98f, 1.0f);
            }
        } else if (isActing && r.action == RES_ACT_HANAMI) {
            // Cheerful picnic cup / sakura viewing wave while sitting on the blanket!
            float wv = sinf(r.animCycle * 1.1f + (float)i) * 1.8f * sc;
            drawArm(shoulderX, shoulderY, shoulderX + dirSign * 4.2f * sc, shoulderY + 1.5f * sc + wv, o.top, false);
        } else if (r.action == RES_ACT_FISHING && fishing.active) {
            // Far arm (behind torso): Lead angler (Dad or Mom) carries & sets down the fishing bucket cleanly in their far hand!
            float bHandleY = fishing.bucketY - (9.2f + 4.4f * fishing.bucketCarryBlend) * S;
            if (isActing && fishing.stage == 10) {
                if (r.style == fishing.leadStyle) {
                    if (fishing.bucketCarryBlend > 0.12f) {
                        drawArm(shoulderX, shoulderY, fishing.bucketX, bHandleY, o.topShade, true);
                    } else {
                        drawArm(shoulderX, shoulderY, shoulderX - 4.0f * sc, shoulderY + 4.6f * sc, o.topShade, true);
                    }
                } else if (r.style == fishing.greeterStyle) {
                    float clap = sinf(fishing.timer * 8.5f) * 1.4f * sc;
                    drawArm(shoulderX, shoulderY, shoulderX - 4.2f * sc, shoulderY - 1.5f * sc + clap, o.topShade, true);
                } else {
                    float ch = sinf(fishing.timer * 9.0f) * 2.0f * sc;
                    drawArm(shoulderX, shoulderY, shoulderX + 4.0f * sc, shoulderY - 4.8f * sc + ch, o.topShade, true);
                }
            } else if (isActing && ((fishing.stage >= 1 && fishing.stage <= 8) || fishing.stage == 14)) {
                if (fishing.withChild && r.style == fishing.partnerStyle) {
                    if (fishing.stage == 6 || (fishing.childStage == 8 && fishing.childTimer < 1.45f)) {
                        drawArm(shoulderX, shoulderY, shoulderX - 3.4f * sc, shoulderY - 4.6f * sc, o.topShade, true);
                    } else if (fishing.childStage == 1) {
                        drawArm(shoulderX - 0.8f * sc, shoulderY, shoulderX - 5.2f * sc, shoulderY + 1.2f * sc, o.topShade, true);
                    } else {
                        float rA = fishing.childRodAng;
                        float chx = shoulderX - 1.0f * sc + sinf(rA) * 3.2f * sc;
                        float chy = shoulderY + 1.4f * sc - cosf(rA) * 2.2f * sc;
                        drawArm(shoulderX, shoulderY, chx, chy, o.topShade, true);
                    }
                } else if (fishing.stage == 1) {
                    if (fishing.bucketCarryBlend > 0.12f) {
                        // Smoothly setting the bucket down onto the pond bank grass!
                        drawArm(shoulderX, shoulderY, fishing.bucketX, bHandleY, o.topShade, true);
                    } else {
                        // Far hand attaching bait onto the hook!
                        drawArm(shoulderX - 0.8f * sc, shoulderY, shoulderX - 5.6f * sc, shoulderY + 1.2f * sc, o.topShade, true);
                    }
                } else if (fishing.stage == 6 || (fishing.stage == 14 && fishing.childStage == 8 && fishing.childTimer < 1.45f)) {
                    drawArm(shoulderX, shoulderY, shoulderX - 3.8f * sc, shoulderY - 3.2f * sc, o.topShade, true);
                } else {
                    float rA = fishing.rodAng;
                    float dhx = shoulderX - 1.2f * sc + sinf(rA) * 3.8f * sc;
                    float dhy = shoulderY + 1.6f * sc - cosf(rA) * 2.4f * sc;
                    drawArm(shoulderX, shoulderY, dhx, dhy, o.topShade, true);
                }
            } else if (r.style == fishing.leadStyle) {
                if (fishing.stage == 0 || fishing.stage == 9 || fishing.stage == 11 || fishing.bucketCarryBlend > 0.12f) {
                    // Carrying the fishing bucket by its raised wire handle BOTH going to AND returning from the pond!
                    drawArm(shoulderX, shoulderY, fishing.bucketX, bHandleY, o.topShade, true);
                } else {
                    // Disappointed slump at bank while empty bucket rests on grass
                    drawArm(shoulderX, shoulderY, shoulderX - dirSign * 2.2f * sc, shoulderY + 5.8f * sc, o.topShade, true);
                }
            } else if (fishing.withChild && r.style == fishing.partnerStyle) {
                drawArm(shoulderX, shoulderY, shoulderX - armSwing * 0.7f, shoulderY + 5.6f * sc, o.topShade, true);
            } else {
                drawArm(shoulderX, shoulderY, shoulderX + armSwing, shoulderY + 6.2f * sc, o.topShade, true);
            }
        } else if (isActing && r.action == RES_ACT_STONE_SKIP && stoneSkip.active) {
            if (stoneSkip.stage == 1) {
                // Reaching down to pick up a flat skipping stone from the shore!
                drawArm(shoulderX, shoulderY, shoulderX - 3.6f * sc, shoulderY + 6.2f * sc, o.top, false);
            } else if (stoneSkip.stage == 2) {
                // Side-arm wind-up & brisk flick across the water!
                float sp = constrain(stoneSkip.timer / 0.65f, 0.0f, 1.0f);
                float sx = (sp < 0.55f) ? (3.5f * sc) : (-5.8f * sc);
                drawArm(shoulderX, shoulderY, shoulderX + sx, shoulderY + 1.8f * sc, o.top, false);
            } else if (stoneSkip.stage == 4 && stoneSkip.skipsDone >= 3) {
                // Happy cheer for 3+ consecutive stone skips!
                drawArm(shoulderX, shoulderY, shoulderX - 4.0f * sc, shoulderY - 5.2f * sc, o.top, false);
            } else {
                drawArm(shoulderX, shoulderY, shoulderX - 3.8f * sc, shoulderY + 2.4f * sc, o.top, false);
            }
        } else if (isActing && r.action == RES_ACT_DUCK_PRANK && duckPrank.active) {
            if (duckPrank.stage == 1) {
                drawArm(shoulderX, shoulderY, shoulderX - 3.4f * sc, shoulderY + 6.0f * sc, o.top, false);
            } else if (duckPrank.stage == 2) {
                float p = constrain(duckPrank.timer / 0.55f, 0.0f, 1.0f);
                drawArm(shoulderX, shoulderY, shoulderX + (p < 0.5f ? 3.2f : -5.6f) * sc, shoulderY - (p < 0.5f ? 1.0f : 3.2f) * sc, o.top, false);
            } else {
                float g = sinf(duckPrank.timer * 8.0f) * 1.4f * sc;
                drawArm(shoulderX, shoulderY, shoulderX - 4.2f * sc, shoulderY - 1.5f * sc + g, o.top, false);
            }
        } else if (isActing && r.action == RES_ACT_POND_WATCH) {
            // Pointing warmly toward ducks, koi, turtle & swimming swans in the pond!
            float g = sinf(r.animCycle * 0.8f) * 1.2f * sc;
            drawArm(shoulderX, shoulderY, shoulderX - 5.4f * sc, shoulderY + 0.8f * sc + g, o.top, false);
        } else if (isActing && r.action == RES_ACT_CAT_DOOR) {
            // Far arm (behind torso) gently holds the open front door!
            drawArm(shoulderX, shoulderY, shoulderX + 3.2f * sc, shoulderY + 2.8f * sc, o.topShade, true);
        } else if (isActing && r.action == RES_ACT_FEEDING) {
            // Far hand cradles the warm paper feed bag ("えさ袋")!
            drawArm(shoulderX, shoulderY, shoulderX - 2.6f * sc, shoulderY + 4.4f * sc, o.topShade, true);
            fillRectBlend(fb, W, H, (int)(shoulderX - 4.4f * sc), (int)(shoulderY + 3.2f * sc), max(3, (int)(3.6f * sc)), max(4, (int)(4.4f * sc)), rgb565(204, 158, 98), 248);
        } else if (isActing && r.action == RES_ACT_BUG_CATCH && bugCatch.active) {
            // Far hand holds flashlight (night) or balances during butterfly net swing!
            drawArm(shoulderX, shoulderY, shoulderX + dirSign * 4.2f * sc, shoulderY + 2.8f * sc, o.topShade, true);
        } else if (isActing && r.action == RES_ACT_JUMP) {
            // Reaching joyfully upward to catch & pop floating iridescent soap bubbles ("シャボン玉")!
            float reach = fmaxf(0.0f, sinf(r.animCycle * 0.85f));
            drawArm(shoulderX, shoulderY, shoulderX + dirSign * (3.6f + reach * 1.4f) * sc, shoulderY - (2.8f + reach * 4.4f) * sc, o.top, false);
            // Draw 3 floating shimmering soap bubbles right above/ahead of the jumping Child!
            static const uint16_t BUB_C[3] = { rgb565(186, 236, 255), rgb565(255, 206, 242), rgb565(214, 252, 224) };
            for (int bk = 0; bk < 3; ++bk) {
                float cyc = fmodf(r.animCycle * 0.18f + bk * 0.333f, 1.0f);
                float bx = r.x + dirSign * (6.5f + bk * 4.5f) * sc + sinf(r.animCycle * 0.9f + bk * 2.1f) * 3.5f * sc;
                float by = r.baseY - (26.0f + cyc * 24.0f) * sc;
                float br = (2.1f + (bk & 1) * 0.7f) * S;
                float ba = sinf(cyc * 3.14159f) * 0.72f;
                if (ba > 0.08f) {
                    fillCircleBlend(fb, W, H, bx, by, br, BUB_C[bk], ba * 0.55f);
                    fillCircleBlend(fb, W, H, bx - br * 0.35f, by - br * 0.35f, fmaxf(0.6f, br * 0.35f), rgb565(255, 255, 255), ba);
                }
            }
        } else if (isActing && r.gazeUpTimer > 0.0f) {
            // Context-aware sky reaction: raising hand & pointing up at planes, helicopters, rainbows, meteors, or eclipse!
            drawArm(shoulderX, shoulderY, shoulderX + dirSign * 4.4f * sc, shoulderY - 6.8f * sc, o.top, false);
        } else if (isActing && r.action == RES_ACT_DOG_TRICKS && petDog.state == 7) {
            if (petDog.trickStage == 1) {
                // 「おすわり！」 Firm raised hand command toward dog!
                drawArm(shoulderX, shoulderY, shoulderX + dirSign * 5.6f * sc, shoulderY - 2.6f * sc, o.top, false);
            } else if (petDog.trickStage == 2) {
                // 「おまわり！」 Hand circling playfully overhead cueing the dog to spin!
                float cx = cosf(petDog.spinPhase * 1.1f) * 2.2f * sc;
                float cy = sinf(petDog.spinPhase * 1.1f) * 1.4f * sc;
                drawArm(shoulderX, shoulderY, shoulderX + dirSign * 4.4f * sc + cx, shoulderY - 5.2f * sc + cy, o.top, false);
            } else if (petDog.trickStage == 3) {
                // 「よしよし！」 Reaching down to pat & praise the dog!
                float pat = sinf(petDog.trickTimer * 10.0f) * 1.3f * sc;
                drawArm(shoulderX, shoulderY, shoulderX + dirSign * 5.8f * sc, shoulderY + 5.2f * sc + pat, o.top, false);
            } else {
                drawArm(shoulderX, shoulderY, shoulderX + dirSign * 4.5f * sc, shoulderY + 2.5f * sc, o.top, false);
            }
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

        // 6. Neck + Head + Hair + Face (Clean front-facing smiling face when waving/Radio Taiso — ZERO back-hair over face!)
        drawLineBlend(fb, W, H, shoulderX, shoulderY, headX, headY + 2.2f * sc, o.skin, 1.0f, fmaxf(1.2f, 1.8f * sc));
        float headR = (r.style == STYLE_CHILD ? 3.5f : 3.25f) * sc;
        bool isFrontFace = (fabsf(dir) < 0.35f) || (r.state == 10) || isDoingTaiso;

        // Back hair drawn BEHIND head so it frames the face naturally when facing front!
        if (isFrontFace) {
            if (r.style == STYLE_MOM) {
                fillEllipseRot(fb, W, H, headX - 2.6f * sc, headY + 1.4f * sc, 1.6f * sc, 3.8f * sc,  0.14f, o.hair, 1.0f);
                fillEllipseRot(fb, W, H, headX + 2.6f * sc, headY + 1.4f * sc, 1.6f * sc, 3.8f * sc, -0.14f, o.hair, 1.0f);
            } else {
                fillCircleBlend(fb, W, H, headX, headY - 0.5f * sc, headR * 1.06f, o.hair, 1.0f);
            }
        }

        // Skin head circle
        fillCircleBlend(fb, W, H, headX, headY, headR, o.skin, 1.0f);

        // Top hair & bangs (strictly above eyes when front-facing so face is 100% clearly visible!)
        if (isFrontFace) {
            fillUpperSemiCircle(fb, W, H, headX, headY - 1.15f * sc, headR * 1.08f, o.hair, 1.0f);
            if (r.style == STYLE_MOM) {
                fillCircleBlend(fb, W, H, headX - 2.4f * sc, headY - 0.8f * sc, 1.2f * sc, o.hair, 1.0f);
                fillCircleBlend(fb, W, H, headX + 2.4f * sc, headY - 0.8f * sc, 1.2f * sc, o.hair, 1.0f);
            }
        } else if (r.style == STYLE_MOM) {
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

        // Cute eyes, rosy cheeks & warm smile (front-facing shows BOTH eyes, BOTH cheeks & friendly smile!)
        if (isKissing && r.kissLean > 0.62f) {
            float ex = headX + dir * 1.65f * sc;
            float ey = headY - 0.05f * sc;
            drawLineBlend(fb, W, H, ex - 0.85f * sc, ey - 0.15f * sc, ex + 0.85f * sc, ey + 0.15f * sc, eyeCol, 0.95f, fmaxf(0.9f, 0.85f * sc));
            fillCircleBlend(fb, W, H, headX + dir * 1.8f * sc, headY + 1.1f * sc, fmaxf(0.75f, 0.85f * sc), blushCol, 0.48f + 0.46f * r.kissLean);
        } else if (isFrontFace) {
            fillCircleBlend(fb, W, H, headX - 1.15f * sc, headY + 0.05f * sc, fmaxf(0.68f, 0.66f * sc), eyeCol, 0.96f);
            fillCircleBlend(fb, W, H, headX + 1.15f * sc, headY + 0.05f * sc, fmaxf(0.68f, 0.66f * sc), eyeCol, 0.96f);
            fillCircleBlend(fb, W, H, headX - 1.95f * sc, headY + 1.05f * sc, fmaxf(0.70f, 0.80f * sc), blushCol, 0.36f);
            fillCircleBlend(fb, W, H, headX + 1.95f * sc, headY + 1.05f * sc, fmaxf(0.70f, 0.80f * sc), blushCol, 0.36f);
            // Friendly warm smiling mouth facing the viewer!
            drawLineBlend(fb, W, H, headX - 0.95f * sc, headY + 1.55f * sc, headX, headY + 1.95f * sc, rgb565(188, 76, 86), 0.90f, fmaxf(0.8f, 0.75f * sc));
            drawLineBlend(fb, W, H, headX, headY + 1.95f * sc, headX + 0.95f * sc, headY + 1.55f * sc, rgb565(188, 76, 86), 0.90f, fmaxf(0.8f, 0.75f * sc));
        } else {
            fillCircleBlend(fb, W, H, headX + dir * 1.6f * sc, headY - 0.1f * sc, fmaxf(0.65f, 0.65f * sc), eyeCol, 0.95f);
            float blushA = (effTemp < 10.0f || r.action == RES_ACT_VALENTINE) ? 0.46f : 0.16f;
            fillCircleBlend(fb, W, H, headX + dir * 1.8f * sc, headY + 1.1f * sc, fmaxf(0.75f, 0.85f * sc), blushCol, blushA);
        }

        // Seasonal Hat (or cute pointy Halloween Witch Hat!)
        if (r.isWitchHat) {
            uint16_t wCol = rgb565(48, 32, 76);
            uint16_t bandC = rgb565(242, 138, 32);
            fillEllipseRot(fb, W, H, headX, headY - 2.1f * sc, headR * 1.75f, 1.1f * sc, 0.0f, wCol, 1.0f);
            float wx[3] = { headX - headR * 0.95f, headX + headR * 0.95f, headX - dir * 1.2f * sc };
            float wy[3] = { headY - 2.2f * sc, headY - 2.2f * sc, headY - headR * 3.1f };
            fillPolygonBlend(fb, W, H, wx, wy, 3, wCol, 1.0f);
            drawLineBlend(fb, W, H, headX - headR * 0.88f, headY - 2.5f * sc, headX + headR * 0.88f, headY - 2.5f * sc, bandC, 1.0f, fmaxf(1.0f, 1.2f * sc));
        } else if (o.hatType == 1) {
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
            } else if (r.state == 8 || r.umbPhase >= 1) {
                // Detailed Porch Umbrella Folding Routine: Close canopy -> Shake off water -> Wrap strap -> Carry closed inside!
                uint16_t strapCol = rgb565(246, 236, 212);
                if (r.umbPhase == 1) {
                    // Step 1: Closing canopy (umbrella lowers forward & canopy collapses smoothly from open dome to folded cone!)
                    float oAmt = r.umbOpenAmt;
                    float handX = shoulderX + dirSign * (4.6f - (1.0f - oAmt) * 0.8f) * sc;
                    float handY = shoulderY + (1.6f + (1.0f - oAmt) * 2.2f) * sc;
                    drawArm(shoulderX, shoulderY, handX, handY, o.top, false);
                    float topX = handX + dirSign * (1.0f - oAmt) * 2.5f * sc;
                    float topY = headY - (9.0f * oAmt + 1.5f * (1.0f - oAmt)) * sc;
                    float radW = (2.4f + 9.4f * oAmt) * sc;
                    drawLineBlend(fb, W, H, handX, handY + 2.0f * sc, topX, topY - 1.5f * sc, stickCol, 1.0f, fmaxf(1.1f, 1.2f * sc));
                    if (oAmt > 0.28f) {
                        fillUpperSemiCircle(fb, W, H, topX, topY, radW, o.umbrella, 1.0f);
                    } else {
                        // Collapsing furled umbrella cone!
                        float cx[3] = { topX, handX - 2.3f * sc, handX + 2.3f * sc };
                        float cy[3] = { topY - 1.2f * sc, handY + 0.5f * sc, handY + 0.5f * sc };
                        fillPolygonBlend(fb, W, H, cx, cy, 3, o.umbrella, 1.0f);
                    }
                } else if (r.umbPhase == 2) {
                    // Step 2: Shaking water droplets off! Closed umbrella tilted outward & briskly flicked!
                    float shake = sinf(r.umbShakePhase);
                    float handX = shoulderX - 4.4f * sc;
                    float handY = shoulderY + (3.2f + shake * 1.4f) * sc;
                    drawArm(shoulderX, shoulderY, handX, handY, o.top, false);
                    float tipX = handX - 7.8f * sc;
                    float tipY = handY + (4.2f + shake * 3.6f) * sc;
                    // Handle hook + shaft + folded umbrella body angled outward
                    drawLineBlend(fb, W, H, handX + 1.2f * sc, handY - 1.4f * sc, tipX, tipY, stickCol, 1.0f, fmaxf(1.1f, 1.25f * sc));
                    float ux = tipX - handX, uy = tipY - handY;
                    float ulen = fmaxf(1.0f, sqrtf(ux * ux + uy * uy));
                    float nx = -uy / ulen, ny = ux / ulen;
                    float cx[3] = { tipX, handX + ux * 0.22f + nx * 2.2f * sc, handX + ux * 0.22f - nx * 2.2f * sc };
                    float cy[3] = { tipY, handY + uy * 0.22f + ny * 2.2f * sc, handY + uy * 0.22f - ny * 2.2f * sc };
                    fillPolygonBlend(fb, W, H, cx, cy, 3, o.umbrella, 1.0f);
                } else if (r.umbPhase == 3) {
                    // Step 3: Neatly wrapping & fastening the tie-strap (留めひも) with both hands!
                    float sp = r.umbStrapProg;
                    float umbX = shoulderX + 4.4f * sc;
                    float topY = shoulderY + 0.2f * sc;
                    float tipY = groundY - 0.8f * sc;
                    float midY = (topY + tipY) * 0.52f;
                    // Umbrella held vertically in front; gets slimmer as strap cinches tight!
                    float halfW = (2.1f - sp * 0.85f) * sc;
                    // Both hands reaching to mid-shaft wrapping the fastener strap!
                    float wrapWiggle = sinf(sp * 9.42f) * 1.2f * sc * (1.0f - sp * 0.7f);
                    drawArm(shoulderX - 1.0f * sc, shoulderY, umbX - 1.2f * sc + wrapWiggle, midY - 0.6f * sc, o.topShade, true);
                    drawArm(shoulderX + 1.0f * sc, shoulderY, umbX + 1.2f * sc - wrapWiggle, midY + 0.6f * sc, o.top, false);
                    // Handle hook + shaft + sleek furled fabric cone
                    drawLineBlend(fb, W, H, umbX, topY - 1.8f * sc, umbX - 1.4f * sc, topY - 2.0f * sc, stickCol, 1.0f, fmaxf(1.0f, 1.1f * sc));
                    drawLineBlend(fb, W, H, umbX, topY - 1.8f * sc, umbX, tipY + 0.5f * sc, stickCol, 1.0f, fmaxf(1.0f, 1.15f * sc));
                    float cx[4] = { umbX - halfW * 0.85f, umbX + halfW * 0.85f, umbX + 0.7f * sc, umbX - 0.7f * sc };
                    float cy[4] = { topY + 1.2f * sc, topY + 1.2f * sc, tipY - 0.6f * sc, tipY - 0.6f * sc };
                    fillPolygonBlend(fb, W, H, cx, cy, 4, o.umbrella, 1.0f);
                    // Visible fastening strap wrapping & securing neatly around the middle!
                    float strapHalf = (halfW + 0.6f * sc) * fminf(1.0f, sp * 1.3f);
                    drawLineBlend(fb, W, H, umbX - strapHalf, midY, umbX + strapHalf, midY, strapCol, 0.98f, fmaxf(1.4f, 1.6f * sc));
                    if (sp > 0.75f) {
                        fillCircleBlend(fb, W, H, umbX + strapHalf * 0.4f, midY, fmaxf(0.8f, 0.9f * sc), rgb565(255, 224, 96), 0.95f);
                    }
                } else {
                    // Step 4: Neatly folded & strapped umbrella carried vertically at side while waving / stepping inside!
                    float umbX = shoulderX + (isFrontGoodbyeWave ? -4.2f : (dirSign * 3.6f)) * sc;
                    float handY = shoulderY + 4.8f * sc;
                    float tipY = groundY - 0.8f * sc;
                    float midY = (handY + tipY) * 0.52f;
                    drawArm(shoulderX + (isFrontGoodbyeWave ? -1.8f * sc : 0.0f), shoulderY, umbX, handY, o.top, false);
                    drawLineBlend(fb, W, H, umbX, handY - 1.4f * sc, umbX - 1.2f * sc, handY - 1.6f * sc, stickCol, 1.0f, fmaxf(1.0f, 1.1f * sc));
                    drawLineBlend(fb, W, H, umbX, handY - 1.4f * sc, umbX, tipY + 0.5f * sc, stickCol, 1.0f, fmaxf(1.0f, 1.15f * sc));
                    float cx[4] = { umbX - 1.25f * sc, umbX + 1.25f * sc, umbX + 0.65f * sc, umbX - 0.65f * sc };
                    float cy[4] = { handY + 0.6f * sc, handY + 0.6f * sc, tipY - 0.5f * sc, tipY - 0.5f * sc };
                    fillPolygonBlend(fb, W, H, cx, cy, 4, o.umbrella, 1.0f);
                    drawLineBlend(fb, W, H, umbX - 1.5f * sc, midY, umbX + 1.5f * sc, midY, strapCol, 0.98f, fmaxf(1.3f, 1.5f * sc));
                    if (isFrontGoodbyeWave) {
                        float waveOff = sinf(r.animCycle * 2.5f) * 2.8f * sc;
                        drawArm(shoulderX + 2.2f * sc, shoulderY, shoulderX + 5.2f * sc + waveOff, shoulderY - 5.6f * sc, o.top, false, 0.8f * sc);
                    }
                }
            } else {
                float oAmt = constrain(r.umbOpenAmt, 0.0f, 1.0f);
                float handX = shoulderX + (isFrontGoodbyeWave ? -4.4f : (dirSign * 5.0f)) * sc;
                float handY = shoulderY + 1.4f * sc;
                drawArm(shoulderX + (isFrontGoodbyeWave ? -1.6f * sc : 0.0f), shoulderY, handX, handY, o.top, false);

                float canopyX = handX - (isFrontGoodbyeWave ? -0.4f : (dirSign * 0.5f)) * sc;
                float canopyY = headY - (2.5f + 6.7f * oAmt) * sc;
                float canopyR = (2.8f + 9.0f * oAmt) * sc;

                drawLineBlend(fb, W, H, handX, handY + 2.2f * sc, handX - dirSign * 1.1f * sc, handY + 2.6f * sc, stickCol, 1.0f, fmaxf(1.0f, 1.1f * sc));
                drawLineBlend(fb, W, H, handX, handY + 2.2f * sc, canopyX, canopyY - 1.6f * sc, stickCol, 1.0f, fmaxf(1.1f, 1.2f * sc));
                fillUpperSemiCircle(fb, W, H, canopyX, canopyY, canopyR, o.umbrella, 1.0f);
                if (oAmt > 0.5f) {
                    fillUpperSemiCircle(fb, W, H, canopyX + dirSign * 1.2f * sc, canopyY - 0.5f * sc, canopyR * 0.55f, o.umbrellaHi, 0.45f * oAmt);
                }
                drawLineBlend(fb, W, H, canopyX, canopyY - canopyR, canopyX, canopyY - canopyR - 1.8f * sc, stickCol, 1.0f, fmaxf(1.0f, 1.1f * sc));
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
            // Strictly enforce realistic human arm length (<= 6.4*sc) so arms NEVER stretch unnaturally!
            auto drawClampedArm = [&](float tx, float ty) {
                float dx = tx - shoulderX, dy = ty - shoulderY;
                float len = sqrtf(dx * dx + dy * dy);
                float maxArm = 6.4f * sc;
                if (len > maxArm && len > 0.01f) {
                    float f = maxArm / len;
                    tx = shoulderX + dx * f;
                    ty = shoulderY + dy * f;
                }
                drawArm(shoulderX, shoulderY, tx, ty, o.top, false);
            };
            if (snowman.active && snowman.stage == 1) {
                // Natural pushing posture with hands pressed cleanly against snowball side!
                float targetBallX = r.isChild ? (snowman.headX - snowman.headR * 0.70f) : (snowman.botX + snowman.botR * 0.70f);
                float targetBallY = r.isChild ? (snowman.headY - snowman.headR * 0.15f) : (snowman.y - snowman.botR * 1.05f);
                drawClampedArm(targetBallX, targetBallY);
            } else if (snowman.active && snowman.stage == 2) {
                // Natural bent lifting motion (never stretching across the yard to the airborne snowball!)
                float liftWave = sinf(snowman.stageT * 3.1415926f);
                drawClampedArm(shoulderX + dir * 5.2f * sc, shoulderY + (2.4f - 6.8f * liftWave) * sc);
            } else if (snowman.active && snowman.stage == 3) {
                // Reaching gently to pat & decorate scarf, carrot nose & bucket hat!
                float reachY = shoulderY - 1.2f * sc + sinf(r.animCycle * 1.4f) * 2.0f * sc;
                drawClampedArm(shoulderX + dir * 5.6f * sc, reachY);
            } else {
                // Finished -> happy cheer!
                float cheer = sinf(r.animCycle * 2.0f) * 2.2f * sc;
                drawClampedArm(shoulderX + dir * 4.0f * sc, shoulderY - 5.2f * sc + cheer);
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
        } else if (r.petTimer > 0.0f) {
            // Gently reaching down & patting ("なでなで") a friendly animal!
            float pat = sinf(r.petTimer * 9.5f) * 1.4f * sc;
            drawArm(shoulderX, shoulderY, shoulderX + dirSign * 5.6f * sc, shoulderY + 6.4f * sc + pat, o.top, false);
        } else if (isActing && r.action == RES_ACT_PUDDLE_SPLASH) {
            // Child happily flinging arms out wide while splashing "チャポンチャポン!" in rain boots!
            float sp = fabsf(sinf(r.animCycle * 1.15f)) * 4.2f * sc;
            drawArm(shoulderX, shoulderY, shoulderX + dirSign * 4.8f * sc, shoulderY + 2.2f * sc - sp, o.top, false);
        } else if (isActing && r.action == RES_ACT_VALENTINE) {
            // Mom holds out cute pink ribboned Valentine chocolate box; Dad happily reaches out to receive it!
            float reach = r.chocoGiven ? 5.8f : 4.2f;
            float hx = shoulderX + dirSign * reach * sc;
            float hy = shoulderY + 2.8f * sc;
            drawArm(shoulderX, shoulderY, hx, hy, o.top, false);
            if (r.style == STYLE_MOM && r.hasChocoBox) {
                float bx = r.chocoGiven ? (hx + 2.4f * sc) : hx;
                int bs = max(3, (int)(3.8f * sc));
                fillRectBlend(fb, W, H, (int)(bx - bs * 0.5f), (int)(hy - bs * 0.6f), bs, bs, rgb565(242, 112, 152), 255);
                drawLineBlend(fb, W, H, bx, hy - bs * 0.6f, bx, hy + bs * 0.4f, rgb565(255, 224, 96), 0.98f, 1.0f);
                drawLineBlend(fb, W, H, bx - bs * 0.5f, hy - bs * 0.1f, bx + bs * 0.5f, hy - bs * 0.1f, rgb565(255, 224, 96), 0.98f, 1.0f);
            }
        } else if (isActing && r.action == RES_ACT_HANAMI) {
            // Cheerful picnic cup / sakura viewing wave while sitting on the blanket!
            float wv = sinf(r.animCycle * 1.1f + (float)i) * 1.8f * sc;
            drawArm(shoulderX, shoulderY, shoulderX + dirSign * 4.2f * sc, shoulderY + 1.5f * sc + wv, o.top, false);
        } else if (r.action == RES_ACT_FISHING && fishing.active) {
            if (isActing && fishing.stage == 10) {
                if (r.style == fishing.leadStyle) {
                    // Lead angler (Dad or Mom) proudly holding the caught fish up for family!
                    drawArm(shoulderX, shoulderY, shoulderX + 5.4f * sc, shoulderY - 3.6f * sc, o.top, false);
                } else if (r.style == fishing.greeterStyle) {
                    // Greeter (Mom, Dad, or Child) clapping/admiring happily!
                    float clap = sinf(fishing.timer * 8.5f) * 1.4f * sc;
                    drawArm(shoulderX, shoulderY, shoulderX - 4.2f * sc, shoulderY - 1.5f * sc + clap, o.top, false);
                } else {
                    // Companion cheering excitedly!
                    float ch = sinf(fishing.timer * 9.0f) * 2.0f * sc;
                    drawArm(shoulderX, shoulderY, shoulderX + 4.0f * sc, shoulderY - 4.8f * sc + ch, o.top, false);
                }
            } else if (isActing && ((fishing.stage >= 1 && fishing.stage <= 8) || fishing.stage == 14)) {
                if (fishing.withChild && r.style == fishing.partnerStyle) {
                    // Companion's hand locked 100% to unified physical childRodAng (backswing behind shoulder, whip cast, backward pull!)
                    if (fishing.stage == 6 || (fishing.childStage == 8 && fishing.childTimer < 1.45f)) {
                        drawArm(shoulderX, shoulderY, shoulderX - 3.4f * sc, shoulderY - 4.6f * sc, o.top, false);
                    } else if (fishing.childStage == 8 && fishing.childCaughtFish) {
                        // Companion physically carries their caught fish over to the bucket with their hand!
                        drawArm(shoulderX, shoulderY, fishing.childFishX, fishing.childFishY, o.top, false);
                    } else if (fishing.childStage == 1) {
                        float rA = fishing.childRodAng;
                        float chx = shoulderX - 1.0f * sc + sinf(rA) * 3.2f * sc;
                        float chy = shoulderY + 1.4f * sc - cosf(rA) * 2.2f * sc;
                        drawArm(shoulderX + 0.4f * sc, shoulderY, chx, chy, o.top, false);
                    } else {
                        float rA = fishing.childRodAng;
                        float chx = shoulderX - 1.0f * sc + sinf(rA) * 3.2f * sc;
                        float chy = shoulderY + 1.4f * sc - cosf(rA) * 2.2f * sc;
                        drawArm(shoulderX, shoulderY, chx, chy, o.top, false);
                    }
                } else if (fishing.stage == 1) {
                    // Near arm grips the rod handle cleanly (far arm is drawn behind torso setting bucket down / baiting hook!)
                    float rA = fishing.rodAng;
                    float dhx = shoulderX - 1.2f * sc + sinf(rA) * 3.8f * sc;
                    float dhy = shoulderY + 1.6f * sc - cosf(rA) * 2.4f * sc;
                    drawArm(shoulderX + 0.5f * sc, shoulderY, dhx, dhy, o.top, false);
                } else if (fishing.stage == 6 || (fishing.stage == 14 && fishing.childStage == 8 && fishing.childTimer < 1.45f)) {
                    // Joyful raised arm celebrating a caught fish!
                    drawArm(shoulderX, shoulderY, shoulderX - 3.8f * sc, shoulderY - 3.2f * sc, o.top, false);
                } else if (fishing.stage == 7) {
                    // Near arm physically grasps the fish, carries it over to the bucket rim, places it in & smoothly withdraws!
                    float t = fishing.timer;
                    float rA = fishing.rodAng;
                    float dhx = shoulderX - 1.2f * sc + sinf(rA) * 3.8f * sc;
                    float dhy = shoulderY + 1.6f * sc - cosf(rA) * 2.4f * sc;
                    float bRimX = fishing.bucketX, bRimY = fishing.bucketY - 10.6f * S;
                    if (t < 1.50f) {
                        drawArm(shoulderX, shoulderY, fishing.fishX, fishing.fishY, o.top, false);
                    } else if (t < 1.80f) {
                        drawArm(shoulderX, shoulderY, bRimX, bRimY, o.top, false);
                    } else {
                        float u = constrain((t - 1.80f) / 0.50f, 0.0f, 1.0f);
                        float su = u * u * (3.0f - 2.0f * u);
                        drawArm(shoulderX, shoulderY, bRimX + (dhx - bRimX) * su, bRimY + (dhy - bRimY) * su, o.top, false);
                    }
                } else {
                    // Lead angler's arm locked 100% to unified physical rodAng (swings BACK behind shoulder on wind-up & pull-up!)
                    float rA = fishing.rodAng;
                    float dhx = shoulderX - 1.2f * sc + sinf(rA) * 3.8f * sc;
                    float dhy = shoulderY + 1.6f * sc - cosf(rA) * 2.4f * sc;
                    drawArm(shoulderX, shoulderY, dhx, dhy, o.top, false);
                }
            } else if (r.style == fishing.leadStyle || (fishing.withChild && r.style == fishing.partnerStyle)) {
                // Walking to/from pond: near arm grips the fishing rod (drooping low if disappointed, jaunty on shoulder otherwise!)
                bool sadHold = fishing.disappointed && (fishing.stage == 13 || fishing.stage == 9);
                drawArm(shoulderX, shoulderY,
                        shoulderX + dirSign * (sadHold ? 2.2f : (r.isChild ? 2.4f : 2.6f)) * sc,
                        shoulderY + (sadHold ? 4.0f : 1.4f) * sc, o.top, false);
            } else {
                drawArm(shoulderX, shoulderY, shoulderX + armSwing, shoulderY + 6.2f * sc, o.top, false);
            }
        } else if (isActing && r.action == RES_ACT_STONE_SKIP && stoneSkip.active) {
            if (stoneSkip.stage == 1) {
                // Reaching down to pick up a flat skipping stone from the shore!
                drawArm(shoulderX, shoulderY, shoulderX - 3.6f * sc, shoulderY + 6.2f * sc, o.top, false);
            } else if (stoneSkip.stage == 2) {
                // Side-arm wind-up & brisk flick across the water!
                float sp = constrain(stoneSkip.timer / 0.65f, 0.0f, 1.0f);
                float sx = (sp < 0.55f) ? (3.5f * sc) : (-5.8f * sc);
                drawArm(shoulderX, shoulderY, shoulderX + sx, shoulderY + 1.8f * sc, o.top, false);
            } else if (stoneSkip.stage == 4 && stoneSkip.skipsDone >= 3) {
                // Happy cheer for 3+ consecutive stone skips!
                drawArm(shoulderX, shoulderY, shoulderX - 4.0f * sc, shoulderY - 5.2f * sc, o.top, false);
            } else {
                drawArm(shoulderX, shoulderY, shoulderX - 3.8f * sc, shoulderY + 2.4f * sc, o.top, false);
            }
        } else if (isActing && r.action == RES_ACT_DUCK_PRANK && duckPrank.active) {
            if (duckPrank.stage == 1) {
                drawArm(shoulderX, shoulderY, shoulderX - 3.4f * sc, shoulderY + 6.0f * sc, o.top, false);
            } else if (duckPrank.stage == 2) {
                float p = constrain(duckPrank.timer / 0.55f, 0.0f, 1.0f);
                drawArm(shoulderX, shoulderY, shoulderX + (p < 0.5f ? 3.2f : -5.6f) * sc, shoulderY - (p < 0.5f ? 1.0f : 3.2f) * sc, o.top, false);
            } else {
                float g = sinf(duckPrank.timer * 8.0f) * 1.4f * sc;
                drawArm(shoulderX, shoulderY, shoulderX - 4.2f * sc, shoulderY - 1.5f * sc + g, o.top, false);
            }
        } else if (isActing && r.action == RES_ACT_POND_WATCH) {
            // Pointing warmly toward ducks, koi, turtle & swimming swans in the pond!
            float g = sinf(r.animCycle * 0.8f) * 1.2f * sc;
            drawArm(shoulderX, shoulderY, shoulderX - 5.4f * sc, shoulderY + 0.8f * sc + g, o.top, false);
        } else if (isActing && r.action == RES_ACT_CAT_DOOR) {
            // Near arm (in front of torso) reaches down & beckons warmly toward the pet cat ("おいで、よしよし")!
            float beckon = sinf(r.animCycle * 1.15f);
            drawArm(shoulderX, shoulderY, shoulderX - (5.0f + beckon * 0.85f) * sc, shoulderY + (4.5f + beckon * 1.15f) * sc, o.top, false);
        } else if (isActing && r.action == RES_ACT_FEEDING) {
            // Near hand smoothly scoops & tosses golden feed pellets toward ducks/koi/pigeons/chickens!
            float tSwing = sinf(feedEvent.throwAnim * 3.1415926f);
            drawArm(shoulderX, shoulderY, shoulderX - (3.2f + tSwing * 4.2f) * sc, shoulderY + (3.6f - tSwing * 4.6f) * sc, o.top, false);
        } else if (isActing && r.action == RES_ACT_BUG_CATCH && bugCatch.active) {
            // Near hand grips & swings the wooden bug net pole cleanly!
            float sw = (bugCatch.stage == 2) ? sinf(bugCatch.swingProg * 3.1415926f) : 0.0f;
            float cheer = (bugCatch.stage == 3) ? (2.8f * sc) : 0.0f;
            drawArm(shoulderX, shoulderY, shoulderX + dirSign * (4.2f + sw * 2.2f) * sc, shoulderY + (1.8f - sw * 3.5f) * sc - cheer, o.top, false);
        } else if (isActing && r.action == RES_ACT_JUMP) {
            // Reaching joyfully upward to catch & pop floating iridescent soap bubbles ("シャボン玉")!
            float reach = fmaxf(0.0f, sinf(r.animCycle * 0.85f));
            drawArm(shoulderX, shoulderY, shoulderX + dirSign * (3.6f + reach * 1.4f) * sc, shoulderY - (2.8f + reach * 4.4f) * sc, o.top, false);
            // Draw 3 floating shimmering soap bubbles right above/ahead of the jumping Child!
            static const uint16_t BUB_C[3] = { rgb565(186, 236, 255), rgb565(255, 206, 242), rgb565(214, 252, 224) };
            for (int bk = 0; bk < 3; ++bk) {
                float cyc = fmodf(r.animCycle * 0.18f + bk * 0.333f, 1.0f);
                float bx = r.x + dirSign * (6.5f + bk * 4.5f) * sc + sinf(r.animCycle * 0.9f + bk * 2.1f) * 3.5f * sc;
                float by = r.baseY - (26.0f + cyc * 24.0f) * sc;
                float br = (2.1f + (bk & 1) * 0.7f) * S;
                float ba = sinf(cyc * 3.14159f) * 0.72f;
                if (ba > 0.08f) {
                    fillCircleBlend(fb, W, H, bx, by, br, BUB_C[bk], ba * 0.55f);
                    fillCircleBlend(fb, W, H, bx - br * 0.35f, by - br * 0.35f, fmaxf(0.6f, br * 0.35f), rgb565(255, 255, 255), ba);
                }
            }
        } else if (isActing && r.gazeUpTimer > 0.0f) {
            // Context-aware sky reaction: raising hand & pointing up at planes, helicopters, rainbows, meteors, or eclipse!
            drawArm(shoulderX, shoulderY, shoulderX + dirSign * 4.4f * sc, shoulderY - 6.8f * sc, o.top, false);
        } else if (isActing && r.action == RES_ACT_DOG_TRICKS && petDog.state == 7) {
            if (petDog.trickStage == 1) {
                // 「おすわり！」 Firm raised hand command toward dog!
                drawArm(shoulderX, shoulderY, shoulderX + dirSign * 5.6f * sc, shoulderY - 2.6f * sc, o.top, false);
            } else if (petDog.trickStage == 2) {
                // 「おまわり！」 Hand circling playfully overhead cueing the dog to spin!
                float cx = cosf(petDog.spinPhase * 1.1f) * 2.2f * sc;
                float cy = sinf(petDog.spinPhase * 1.1f) * 1.4f * sc;
                drawArm(shoulderX, shoulderY, shoulderX + dirSign * 4.4f * sc + cx, shoulderY - 5.2f * sc + cy, o.top, false);
            } else if (petDog.trickStage == 3) {
                // 「よしよし！」 Reaching down to pat & praise the dog!
                float pat = sinf(petDog.trickTimer * 10.0f) * 1.3f * sc;
                drawArm(shoulderX, shoulderY, shoulderX + dirSign * 5.8f * sc, shoulderY + 5.2f * sc + pat, o.top, false);
            } else {
                drawArm(shoulderX, shoulderY, shoulderX + dirSign * 4.5f * sc, shoulderY + 2.5f * sc, o.top, false);
            }
        } else if (isKissing) {
            // Warm affectionate embrace: Dad holds Mom's waist/back, Mom rests hand gently on Dad's shoulder!
            float embraceY = (r.style == STYLE_MOM) ? (shoulderY + 0.6f * sc) : (shoulderY + 3.2f * sc);
            drawArm(shoulderX, shoulderY, shoulderX + dir * 6.4f * sc, embraceY, o.top, false);
        } else {
            drawArm(shoulderX, shoulderY, shoulderX + armSwing, shoulderY + 6.2f * sc, o.top, false);
        }
    }

    // Draw rope IN FRONT of child when sweeping underfoot!
    if (onlyIdx < 0 || (onlyIdx >= 0 && (size_t)onlyIdx < nRes && house.residents[onlyIdx].action == RES_ACT_ROPE_JUMP)) {
        drawJumpRope(true);
    }
    if (onlyIdx >= 0) return;

    // Cute retro portable morning radio + floating musical notes during Family Radio Taiso!
    if (house.taisoActive) {
        float rx = house.taisoRadioX;
        float ry = house.y + 1.5f * S;
        float rs = S;
        // Soft Sun/Moon directional shadow for radio
        drawGroundCastShadow(fb, rx, ry, 7.0f * rs, 1.8f * rs, 8.0f * rs, 0.85f);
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
    uint16_t grassTip = lerp565(grassCol, lerp565(rgb565(126, 198, 86), rgb565(34, 72, 46), nightBlend), 0.28f);
    if (snowLevel > 0.6f) {
        uint16_t snow = lerp565(rgb565(225, 236, 245), rgb565(120, 140, 160), nightBlend);
        float sf = constrain((snowLevel - 0.6f) * 1.1f, 0.0f, 0.9f);
        grassCol = lerp565(grassCol, snow, sf);
        grassTip = lerp565(grassTip, snow, sf);
    }

    float wO = windOffset, wS = currentWindSpeed;
    const int count = min((int)grassBlades.size(), 640);
    int baseBladeW = max(2, (int)roundf(3.6f * S));
    int midBladeW  = max(1, (int)roundf(2.4f * S));

    // ULTRA-FAST ROW-BY-ROW L1/L2 CACHE-COHERENT FIXED-POINT PARABOLA GRASS!
    // Precomputes supple multi-wave bending per blade into tiny ~4KB L1-cache array, then writes
    // ONE horizontal scanline at a time bottom-to-top using 2 integer additions (x += dx; dx += ddx;):
    // ZERO vertical PSRAM cache-line misses -> ~30x FASTER & silky smooth supple waves!
    struct BladeRun {
        int32_t xFp;
        int32_t dxFp;
        int32_t ddxFp;
        int16_t topY;
        int16_t midY;
        int16_t tipY;
        uint16_t col;
    };
    static BladeRun runs[210];
    const int nBlades = min(count, 210);
    const float idxStep = (nBlades > 1) ? ((float)(count - 1) / (float)(nBlades - 1)) : 1.0f;

    // NATURAL FLOWING MEADOW WIND ("風が左から右へ通り抜けてしなやかになびく草原"):
    // - Matches cloud drift direction (left-to-right downwind!).
    // - Travelling wind-gust ripples visibly sweep across the meadow (NEVER synchronized left-right wipers!).
    // - Roots stay firmly anchored upright in soil while upper stems & tips bow in a supple parabolic C-curve!
    float windNorm    = constrain(wS / 2.2f, 0.0f, 1.0f);
    float waveSpeed1  = 1.15f + fminf(wS, 2.6f) * 0.68f; // Primary rolling gust sweeping left -> right
    float waveSpeed2  = 0.72f + fminf(wS, 2.6f) * 0.42f; // Broader secondary breeze swell
    float steadyLean  = tanhf(wS * 0.46f) * 0.52f;       // Steady downwind bend (+ = right, matching clouds!)
    int minTopY = H - 1;

    struct SusukiTip { float x, y, ang; };
    static SusukiTip susukiTips[32];
    int nSusuki = 0;
    bool isAutumnSusuki = (activeSeason == SEASON_AUTUMN && snowLevel < 0.35f);

    for (int idx = 0; idx < nBlades; ++idx) {
        const auto& gb = grassBlades[min(count - 1, (int)(idx * idxStep))];
        float x0 = gb.x;
        float iOrig = x0 / S;
        float h = gb.baseH;
        // Taller blades are naturally more supple & lag slightly behind shorter blades as each gust passes!
        float hNorm = constrain((h / S - 58.0f) / 74.0f, 0.0f, 1.0f);
        float flex  = 0.80f + 0.36f * hNorm + 0.08f * fastSin((float)idx * 1.17f);
        float lag   = hNorm * 0.55f;

        // Travelling downwind gust waves (wO*speed - iOrig*k -> visibly rolls LEFT-TO-RIGHT across the grass!)
        // Shaped with pow(..., 2.2) so blades gently lean downwind when a gust passes, then softly recover partway —
        // NEVER swinging symmetrically left-and-right like a metronome!
        float ph1 = wO * waveSpeed1 - iOrig * 0.0175f - lag;
        float ph2 = wO * waveSpeed2 - iOrig * 0.0088f + 1.35f - lag * 0.6f;
        float g1  = 0.5f + 0.5f * fastSin(ph1);
        g1 = g1 * g1 * (0.4f + 0.6f * g1); // Smooth rolling crest + relaxed trough
        float g2  = 0.5f + 0.5f * fastSin(ph2);
        g2 = g2 * g2;
        float gustSwell = g1 * 0.68f + g2 * 0.32f;

        // Delicate micro-ripple near tip only during gusts (soft & organic)
        float tipRipple = fastSin(wO * (2.1f + windNorm * 1.4f) - iOrig * 0.032f - lag) * (0.018f + 0.055f * windNorm) * (0.35f + 0.65f * gustSwell);

        // Gentle static lean fades cleanly into downwind bow as wind increases
        float rootLean = (gb.staticLean / fmaxf(18.0f * S, h)) * (0.55f - 0.35f * windNorm);
        float windBend = (steadyLean + gustSwell * (0.16f + 0.58f * windNorm)) * flex;
        float tipAng   = constrain(rootLean + windBend + tipRipple, -0.32f, 1.34f);

        // True anchored-root C-curve: bottom half bends gently (~28% of tip angle), upper half arcs gracefully!
        float midAng = tipAng * 0.28f + rootLean * 0.35f;
        float seg1 = h * 0.52f, seg2 = h * 0.50f;
        float midDx = sinf(midAng) * seg1;
        float tipDx = midDx + sinf(tipAng) * seg2;
        float effH  = fmaxf(10.0f, cosf(midAng) * seg1 + cosf(tipAng) * seg2);
        int topY = max(0, (int)(H - 1 - effH));
        if (topY < minTopY) minTopY = topY;

        if (isAutumnSusuki && (idx % 7 == 3) && nSusuki < 32 && h > 82.0f * S) {
            susukiTips[nSusuki++] = { x0 + tipDx, (float)topY, tipAng };
        }

        // Fit smooth parabola x(dy) = x0 + a*dy + b*dy^2 passing through root(0), mid(effH/2), tip(effH)!
        float invH = 1.0f / effH;
        float a = (4.0f * midDx - tipDx) * invH;
        float b = (2.0f * tipDx - 4.0f * midDx) * invH * invH;

        BladeRun& br = runs[idx];
        br.xFp   = (int32_t)(x0 * 65536.0f + 32768.0f);
        br.dxFp  = (int32_t)((a + b) * 65536.0f);
        br.ddxFp = (int32_t)((2.0f * b) * 65536.0f);
        br.topY  = (int16_t)topY;
        br.midY  = (int16_t)(H - 1 - (int)(effH * 0.40f));
        br.tipY  = (int16_t)(H - 1 - (int)(effH * 0.76f));
        br.col   = (idx & 1) ? grassCol : grassTip;
    }

    // Sequential scanline pass (100% cache-coherent horizontal writes!)
    for (int y = H - 1; y >= minTopY; --y) {
        uint16_t* row = fb + y * W;
        for (int idx = 0; idx < nBlades; ++idx) {
            BladeRun& br = runs[idx];
            if (y < br.topY) continue;
            int px = br.xFp >> 16;
            int bw = (y > br.midY) ? baseBladeW : ((y > br.tipY) ? midBladeW : 1);
            if ((unsigned)px < (unsigned)(W - bw)) {
                uint16_t c = br.col;
                row[px] = c;
                if (bw >= 2) row[px + 1] = c;
                if (bw >= 3) row[px + 2] = c;
            } else if (px >= 0 && px < W) {
                row[px] = br.col;
            }
            br.xFp  += br.dxFp;
            br.dxFp += br.ddxFp;
        }
    }

    // Autumn Japanese Pampas Grass (ススキ) feathery silvery-gold plumes waving smoothly in the autumn breeze!
    if (nSusuki > 0) {
        uint16_t plumeBase = lerp565(rgb565(228, 210, 168), rgb565(126, 128, 138), nightBlend * 0.72f);
        uint16_t plumeHi   = lerp565(rgb565(250, 242, 220), rgb565(168, 174, 188), nightBlend * 0.68f);
        for (int k = 0; k < nSusuki; ++k) {
            float sx = susukiTips[k].x, sy = susukiTips[k].y, ang = susukiTips[k].ang;
            float dx = sinf(ang) * 14.0f * S, dy = -cosf(ang) * 14.0f * S;
            drawLineBlend(fb, W, H, sx, sy, sx + dx, sy + dy, plumeBase, 0.90f, fmaxf(1.2f, 1.8f * S));
            fillEllipseRot(fb, W, H, sx + dx * 0.55f, sy + dy * 0.55f, 3.0f * S, 9.5f * S, ang, plumeBase, 0.78f);
            fillEllipseRot(fb, W, H, sx + dx * 0.78f, sy + dy * 0.78f, 2.2f * S, 6.2f * S, ang, plumeHi, 0.72f);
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
    bool isRubbing = (a.actionState == 3 && a.nuzzleTouching && a.nuzzleTimer > 0.0f);
    // Feet stay firmly planted on ground; ONLY head/cheek leans gently FORWARD & rubs up-and-down (NEVER backing up!)
    float nuzzleHeadX = isRubbing ? ((0.5f + 0.5f * sinf(a.tailPhase * 1.45f)) * 2.2f * s) : 0.0f;
    float nuzzleHeadY = isRubbing ? (cosf(a.tailPhase * 1.45f) * 1.2f * s) : 0.0f;

    // Gentle body bob synced to stride (damped smoothly to 0 when stopped) + shallow pond water wading submerge!
    float bounce = fabsf(sinf(a.animTime)) * 1.8f * s * wb;
    bool inWater = isPointInPondWater(a.x, a.y);
    float waterSink = inWater ? (3.2f * s) : 0.0f;
    float drinkDip = (a.actionState == 7) ? (3.8f * s * (0.65f + 0.35f * sinf(a.drinkTimer * 4.5f))) : 0.0f;
    float ox = a.x;
    float groundY = a.y + waterSink;
    float bodyY = groundY - bounce + drinkDip * 0.35f;

    auto tx = [&](float lx) { return ox + lx * dir; };
    auto ty = [&](float ly) { return bodyY + ly; };
    (void)bodyWidthMul;

    // Real Sun/Moon directional cast shadow for wild animals (vanishes completely when cloudy/rainy!)
    if (!inWater) {
        drawGroundCastShadow(fb, a.x, a.y, 9.0f * s, 2.2f * s, 16.0f * s, 0.82f);
    }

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

        // 3. Torso + neck + head (feet & torso planted; head leans gently forward & nuzzles cheek-to-cheek!)
        fillEllipseRot(fb, W, H, tx(0), ty(-11.0f * s), 11.5f * s, 6.2f * s, 0, mainCol);
        // Smooth neck connecting torso to head
        fillCircleBlend(fb, W, H, tx(7.5f * s + nuzzleHeadX * 0.5f), ty(-14.5f * s + nuzzleHeadY * 0.5f), 4.5f * s, mainCol, 1.0f);
        // Head
        fillCircleBlend(fb, W, H, tx(9.5f * s + nuzzleHeadX), ty(-18.5f * s + nuzzleHeadY), 6.2f * s, mainCol, 1.0f);

        // Ears (cleanly seated on top of head)
        float e1x[3] = { tx(5.5f * s + nuzzleHeadX), tx(4.2f * s + nuzzleHeadX), tx(9.2f * s + nuzzleHeadX) };
        float e1y[3] = { ty(-22.5f * s + nuzzleHeadY), ty(-28.0f * s + nuzzleHeadY), ty(-23.8f * s + nuzzleHeadY) };
        fillPolygonBlend(fb, W, H, e1x, e1y, 3, mainCol);
        float e2x[3] = { tx(10.0f * s + nuzzleHeadX), tx(13.2f * s + nuzzleHeadX), tx(13.8f * s + nuzzleHeadX) };
        float e2y[3] = { ty(-23.8f * s + nuzzleHeadY), ty(-28.0f * s + nuzzleHeadY), ty(-21.8f * s + nuzzleHeadY) };
        fillPolygonBlend(fb, W, H, e2x, e2y, 3, mainCol);
        // Subtle inner ear
        fillCircleBlend(fb, W, H, tx(11.8f * s + nuzzleHeadX), ty(-24.6f * s + nuzzleHeadY), 1.3f * s, earInCol, 0.9f);

        // Calico patches
        if (a.catColor == CAT_CALICO) {
            fillCircleBlend(fb, W, H, tx(-1.5f * s), ty(-13.0f * s), 4.2f * s, rgb565(216, 112, 34), 1.0f);
            fillCircleBlend(fb, W, H, tx( 5.5f * s + nuzzleHeadX), ty(-19.8f * s + nuzzleHeadY), 2.5f * s, rgb565(45, 45, 50), 1.0f);
        }
        // Cute eye
        fillCircleBlend(fb, W, H, tx(12.2f * s + nuzzleHeadX), ty(-19.0f * s + nuzzleHeadY), fmaxf(0.9f, 1.1f * s), eyeCol, 1.0f);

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
        fillCircleBlend(fb, W, H, tx(10.5f * s + nuzzleHeadX), ty(-15.5f * s + nuzzleHeadY), 7.2f * s, brown, 1.0f);
        // Round ears
        fillCircleBlend(fb, W, H, tx(6.5f * s + nuzzleHeadX),  ty(-21.2f * s + nuzzleHeadY), 2.8f * s, darkBrown, 1.0f);
        fillCircleBlend(fb, W, H, tx(13.5f * s + nuzzleHeadX), ty(-21.2f * s + nuzzleHeadY), 2.8f * s, darkBrown, 1.0f);
        // Iconic dark eye mask + snout + bright eye
        fillEllipseRot(fb, W, H, tx(13.0f * s + nuzzleHeadX), ty(-16.0f * s + nuzzleHeadY), 3.4f * s, 2.2f * s, 0, darkBrown);
        fillCircleBlend(fb, W, H, tx(16.8f * s + nuzzleHeadX), ty(-14.5f * s + nuzzleHeadY), 1.8f * s, belly, 1.0f);
        fillCircleBlend(fb, W, H, tx(18.0f * s + nuzzleHeadX), ty(-14.8f * s + nuzzleHeadY), 1.0f * s, rgb565(30, 25, 25), 1.0f);
        fillCircleBlend(fb, W, H, tx(13.5f * s + nuzzleHeadX), ty(-16.2f * s + nuzzleHeadY), fmaxf(0.8f, 1.0f * s), rgb565(255, 255, 255), 1.0f);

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
        fillCircleBlend(fb, W, H, tx(8.5f * s + nuzzleHeadX * 0.4f), ty(-12.2f * s), 3.8f * s, whiteTip, 1.0f); // fluffy white chest
        fillCircleBlend(fb, W, H, tx(9.5f * s + nuzzleHeadX), ty(-16.2f * s + nuzzleHeadY), 5.4f * s, foxCol, 1.0f);

        // Pointed muzzle + white cheek + black nose tip
        float sx[3] = { tx(10.0f * s + nuzzleHeadX), tx(19.5f * s + nuzzleHeadX), tx(10.0f * s + nuzzleHeadX) };
        float sy[3] = { ty(-13.2f * s + nuzzleHeadY), ty(-15.0f * s + nuzzleHeadY), ty(-18.5f * s + nuzzleHeadY) };
        fillPolygonBlend(fb, W, H, sx, sy, 3, foxCol);
        fillEllipseRot(fb, W, H, tx(13.0f * s + nuzzleHeadX), ty(-14.2f * s + nuzzleHeadY), 3.5f * s, 1.6f * s, 0, whiteTip);
        fillCircleBlend(fb, W, H, tx(19.2f * s + nuzzleHeadX), ty(-15.0f * s + nuzzleHeadY), 1.2f * s, rgb565(25, 22, 22), 1.0f);
        fillCircleBlend(fb, W, H, tx(12.2f * s + nuzzleHeadX), ty(-16.8f * s + nuzzleHeadY), fmaxf(0.8f, 1.0f * s), rgb565(25, 22, 22), 1.0f);

        // Tall pointed ears with dark tips
        float e1x[3] = { tx(5.5f * s + nuzzleHeadX), tx(3.8f * s + nuzzleHeadX), tx(8.8f * s + nuzzleHeadX) };
        float e1y[3] = { ty(-19.5f * s + nuzzleHeadY), ty(-27.2f * s + nuzzleHeadY), ty(-20.8f * s + nuzzleHeadY) };
        fillPolygonBlend(fb, W, H, e1x, e1y, 3, foxCol);
        float e2x[3] = { tx(9.5f * s + nuzzleHeadX), tx(13.8f * s + nuzzleHeadX), tx(13.0f * s + nuzzleHeadX) };
        float e2y[3] = { ty(-20.8f * s + nuzzleHeadY), ty(-27.2f * s + nuzzleHeadY), ty(-19.0f * s + nuzzleHeadY) };
        fillPolygonBlend(fb, W, H, e2x, e2y, 3, foxCol);
        fillCircleBlend(fb, W, H, tx(4.2f * s + nuzzleHeadX), ty(-26.2f * s + nuzzleHeadY), 1.2f * s, legCol, 1.0f);
        fillCircleBlend(fb, W, H, tx(13.4f * s), ty(-26.2f * s), 1.2f * s, legCol, 1.0f);

        // 4. Near-side slender legs (anchored cleanly at hip & shoulder!)
        drawLeg(-6.2f * s, -8.2f * s, legLen, 0.0f,     false, legCol, legThick);
        drawLeg( 7.0f * s, -8.2f * s, legLen, 3.14159f, true,  legCol, legThick);
    }
    if (inWater) {
        drawShallowWaterOverlay(fb, a.x, a.y + 1.2f * s, 9.5f * s);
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
        bool isSnowOrDrop = (sp.kind == PARTICLE_SNOW_CLUMP || sp.kind == PARTICLE_SNOW_DUST || sp.kind == PARTICLE_WATER_DROP);
        if (snowLayerOnly != isSnowOrDrop) continue;
        if (sp.kind == PARTICLE_SNOW_CLUMP) {
            float fade = fminf(1.0f, (sp.maxLife - sp.life) * 2.0f);
            fillEllipseRot(fb, W, H, sp.x, sp.y + 0.6f * S, sp.size * 1.05f, sp.size * 0.75f, sp.phase * 0.4f, snowShadeCol, 0.75f * fade);
            fillEllipseRot(fb, W, H, sp.x, sp.y, sp.size * 0.95f, sp.size * 0.70f, sp.phase * 0.4f, snowClumpCol, 0.95f * fade);
        } else if (sp.kind == PARTICLE_SNOW_DUST) {
            float fade = constrain(1.0f - sp.life / sp.maxLife, 0.0f, 1.0f);
            fillCircleBlend(fb, W, H, sp.x, sp.y, sp.size, snowClumpCol, 0.68f * fade);
        } else if (sp.kind == PARTICLE_WATER_DROP) {
            float fade = constrain(1.0f - sp.life / sp.maxLife, 0.0f, 1.0f);
            uint16_t dropCol = lerp565(rgb565(205, 234, 255), rgb565(135, 168, 205), nightBlend * 0.65f);
            drawFastGradLine(fb, W, H, sp.x - sp.vx * 0.025f, sp.y - sp.vy * 0.025f, sp.x, sp.y, dropCol, 0.12f * fade, 0.85f * fade, false);
            fillCircleBlend(fb, W, H, sp.x, sp.y, sp.size * 0.65f, dropCol, 0.88f * fade);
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
// LIFELIKE ARTICULATED JAPANESE BIRDS (スズメ・カラス・ウグイス・白鳥)
// =========================================================================
void NatureScene::drawBird(uint16_t* fb, const BirdEnt& b) {
    float dir = (b.speed >= 0.0f) ? 1.0f : -1.0f;
    float s = b.scale * (b.species == BIRD_SWAN ? 1.72f : (b.species == BIRD_CROW ? 1.52f : 1.30f));

    // Species plumage palettes (Sparrow, Crow, Uguisu, White Swan!)
    uint16_t bodyCol, bellyCol, wingNearCol, wingFarCol, beakCol, headCol;
    if (b.species == BIRD_CROW) { // カラス (Glossy Raven Black with subtle blue sheen)
        bodyCol     = lerp565(rgb565( 28,  32,  42), rgb565( 10,  12,  18), nightBlend * 0.72f);
        headCol     = lerp565(rgb565( 22,  26,  36), rgb565(  8,  10,  16), nightBlend * 0.72f);
        bellyCol    = lerp565(rgb565( 44,  50,  64), rgb565( 16,  18,  26), nightBlend * 0.72f);
        wingNearCol = lerp565(rgb565( 20,  24,  34), rgb565(  8,  10,  14), nightBlend * 0.72f);
        wingFarCol  = lerp565(rgb565( 12,  14,  20), rgb565(  6,   6,  10), nightBlend * 0.72f);
        beakCol     = lerp565(rgb565( 56,  58,  66), rgb565( 24,  24,  30), nightBlend * 0.70f);
    } else if (b.species == BIRD_UGUISU) { // ウグイス (Olive-Jade Japanese Bush Warbler!)
        bodyCol     = lerp565(rgb565(108, 134,  78), rgb565( 38,  48,  32), nightBlend * 0.74f);
        headCol     = lerp565(rgb565( 96, 122,  68), rgb565( 34,  44,  28), nightBlend * 0.74f);
        bellyCol    = lerp565(rgb565(228, 224, 198), rgb565( 84,  84,  78), nightBlend * 0.74f);
        wingNearCol = lerp565(rgb565( 86, 108,  62), rgb565( 30,  38,  24), nightBlend * 0.74f);
        wingFarCol  = lerp565(rgb565( 62,  78,  46), rgb565( 22,  28,  18), nightBlend * 0.74f);
        beakCol     = lerp565(rgb565(168, 132,  74), rgb565( 66,  54,  34), nightBlend * 0.72f);
    } else if (b.species == BIRD_SWAN) { // 白鳥 (Luminous Pure White Swan!)
        bodyCol     = lerp565(rgb565(250, 252, 255), rgb565(142, 154, 174), nightBlend * 0.68f);
        headCol     = bodyCol;
        bellyCol    = lerp565(rgb565(234, 240, 248), rgb565(118, 130, 152), nightBlend * 0.68f);
        wingNearCol = lerp565(rgb565(244, 248, 254), rgb565(128, 140, 162), nightBlend * 0.68f);
        wingFarCol  = lerp565(rgb565(198, 208, 224), rgb565( 92, 104, 124), nightBlend * 0.68f);
        beakCol     = lerp565(rgb565(248, 152,  32), rgb565(132,  82,  24), nightBlend * 0.68f);
    } else if (b.species == BIRD_PIGEON) { // ハト (Soft Dove-Gray Pigeon with iridescent neck sheen!)
        bodyCol     = lerp565(rgb565(162, 172, 186), rgb565( 58,  64,  76), nightBlend * 0.74f);
        headCol     = lerp565(rgb565(114, 124, 142), rgb565( 42,  48,  60), nightBlend * 0.74f);
        bellyCol    = lerp565(rgb565(196, 204, 214), rgb565( 72,  78,  92), nightBlend * 0.74f);
        wingNearCol = lerp565(rgb565(138, 148, 164), rgb565( 48,  54,  66), nightBlend * 0.74f);
        wingFarCol  = lerp565(rgb565( 92, 102, 118), rgb565( 32,  38,  48), nightBlend * 0.74f);
        beakCol     = lerp565(rgb565(212, 114,  88), rgb565( 88,  52,  44), nightBlend * 0.72f);
    } else { // スズメ (Warm Chestnut-Brown Tree Sparrow with white cheek & black dot!)
        bodyCol     = lerp565(rgb565(146,  98,  64), rgb565( 52,  36,  28), nightBlend * 0.76f);
        headCol     = lerp565(rgb565(126,  72,  46), rgb565( 44,  28,  20), nightBlend * 0.76f);
        bellyCol    = lerp565(rgb565(234, 222, 204), rgb565( 88,  84,  82), nightBlend * 0.76f);
        wingNearCol = lerp565(rgb565(118,  76,  48), rgb565( 40,  28,  20), nightBlend * 0.76f);
        wingFarCol  = lerp565(rgb565( 82,  54,  36), rgb565( 28,  20,  16), nightBlend * 0.76f);
        beakCol     = lerp565(rgb565( 78,  64,  54), rgb565( 34,  28,  26), nightBlend * 0.74f);
    }

    // 1. GRACEFUL WHITE SWAN SWIMMING IN THE POND! (S-curved white neck, buoyant floating body, gentle water wake!)
    if (b.isForaging && b.species == BIRD_SWAN && b.landMode == 3) {
        float bob = sinf(b.wingPhase * 0.55f) * 0.8f * s;
        float dip = (sinf(b.drinkPhase) > 0.65f) ? ((sinf(b.drinkPhase) - 0.65f) * 14.0f * s) : 0.0f;
        float bx = b.x, by = b.y - 2.2f * s + bob;
        uint16_t wakeC = lerp565(rgb565(194, 236, 255), rgb565(92, 134, 188), nightBlend * 0.68f);
        drawLineBlend(fb, W, H, bx - dir * 13.0f * s, b.y + 1.0f * s, bx + dir * 7.5f * s, b.y + 1.0f * s, wakeC, 0.55f, fmaxf(1.0f, 1.3f * s));
        // Plump buoyant floating swan torso & folded fluffy wings
        fillEllipseRot(fb, W, H, bx, by, 8.2f * s, 3.8f * s, -0.06f * dir, bodyCol, 1.0f);
        fillEllipseRot(fb, W, H, bx - 1.2f * s * dir, by - 1.8f * s, 6.4f * s, 2.5f * s, -0.14f * dir, wingNearCol, 0.96f);
        // Graceful S-curved long white swan neck!
        float nx0 = bx + 5.6f * s * dir, ny0 = by - 0.8f * s;
        float nx1 = bx + 8.0f * s * dir, ny1 = by - 6.8f * s + dip * 0.45f;
        float nx2 = bx + 6.8f * s * dir, ny2 = by - 11.2f * s + dip;
        drawLineBlend(fb, W, H, nx0, ny0, nx1, ny1, bodyCol, 1.0f, fmaxf(1.8f, 2.3f * s));
        drawLineBlend(fb, W, H, nx1, ny1, nx2, ny2, bodyCol, 1.0f, fmaxf(1.5f, 1.9f * s));
        fillCircleBlend(fb, W, H, nx2 + 0.8f * s * dir, ny2, 2.0f * s, headCol, 1.0f);
        drawLineBlend(fb, W, H, nx2 + 2.2f * s * dir, ny2 + 0.2f * s, nx2 + 5.0f * s * dir, ny2 + 0.9f * s, beakCol, 1.0f, fmaxf(1.2f, 1.5f * s));
        fillCircleBlend(fb, W, H, nx2 + 1.8f * s * dir, ny2 - 0.2f * s, fmaxf(0.6f, 0.7f * s), rgb565(24, 24, 28), 1.0f);
        return;
    }

    // 2. Cute perched/walking/pecking/drinking pose when landed on meadow, center pond rock, OR drinking at pond edge!
    if (b.isForaging) {
        bool hoppingOnGround = (b.landMode == 0 && b.groundAct == 0);
        bool peckingOnGround = (b.landMode == 0 && b.groundAct == 2);
        float hop = (!hoppingOnGround || b.species == BIRD_PIGEON) ? 0.0f : (fmaxf(0.0f, sinf(b.wingPhase)) * 2.8f * s);
        float headBob = (b.species == BIRD_PIGEON && hoppingOnGround) ? (sinf(b.wingPhase) * 1.4f * s * dir) : 0.0f;
        float drinkDip = (b.landMode == 2) ? (fmaxf(0.0f, sinf(b.drinkPhase)) * 4.4f * s)
                       : (peckingOnGround ? (fmaxf(0.0f, sinf(b.wingPhase * 2.1f)) * 3.8f * s) : 0.0f);
        float legWalk = (b.species == BIRD_PIGEON && hoppingOnGround) ? (sinf(b.wingPhase) * 1.4f * s) : 0.0f;
        float bx = b.x, by = b.y - 3.8f * s - hop;
        drawLineBlend(fb, W, H, bx - 1.2f * s, by + 2.0f * s, bx - 1.6f * s + legWalk, b.y, beakCol, 1.0f, fmaxf(1.0f, 1.15f * s));
        drawLineBlend(fb, W, H, bx + 1.2f * s, by + 2.0f * s, bx + 1.4f * s - legWalk, b.y, beakCol, 1.0f, fmaxf(1.0f, 1.15f * s));
        fillEllipseRot(fb, W, H, bx, by, (b.species == BIRD_PIGEON ? 5.6f : 4.8f) * s, (b.species == BIRD_PIGEON ? 3.4f : 3.0f) * s, (-0.18f + drinkDip * 0.08f) * dir, bodyCol, 1.0f);
        fillEllipseRot(fb, W, H, bx + 0.4f * s * dir, by + 1.0f * s, 3.6f * s, 1.8f * s, 0.0f, bellyCol, 0.92f);
        if (b.species == BIRD_PIGEON) {
            drawLineBlend(fb, W, H, bx - 1.8f * s * dir, by - 1.2f * s, bx - 0.2f * s * dir, by + 1.4f * s, rgb565(56, 62, 74), 0.85f, fmaxf(1.0f, 1.2f * s));
            fillCircleBlend(fb, W, H, bx + 3.2f * s * dir + headBob * 0.5f, by - 1.8f * s + drinkDip * 0.5f, 1.8f * s, rgb565(76, 148, 128), 0.85f);
        }
        fillCircleBlend(fb, W, H, bx + 3.8f * s * dir + headBob, by - 2.8f * s + drinkDip, 2.3f * s, headCol, 1.0f);
        if (b.species == BIRD_SPARROW) {
            fillCircleBlend(fb, W, H, bx + 4.2f * s * dir, by - 2.2f * s + drinkDip, 1.2f * s, bellyCol, 0.95f);
            fillCircleBlend(fb, W, H, bx + 4.3f * s * dir, by - 2.1f * s + drinkDip, fmaxf(0.6f, 0.65f * s), rgb565(24, 20, 20), 0.95f);
        } else if (b.species == BIRD_PIGEON) {
            fillCircleBlend(fb, W, H, bx + 4.4f * s * dir + headBob, by - 3.0f * s + drinkDip, fmaxf(0.65f, 0.75f * s), rgb565(246, 142, 48), 0.95f);
        }
        drawLineBlend(fb, W, H, bx + 5.6f * s * dir + headBob, by - 2.6f * s + drinkDip, bx + 8.0f * s * dir + headBob, by - 2.1f * s + drinkDip * 1.15f,
                      (b.species == BIRD_PIGEON ? rgb565(82, 86, 96) : beakCol), 1.0f, fmaxf(1.1f, 1.3f * s));
        drawLineBlend(fb, W, H, bx - 3.5f * s * dir, by - 0.5f * s, bx - 8.2f * s * dir, by - 2.2f * s, wingNearCol, 1.0f, fmaxf(1.3f, 1.8f * s));
        return;
    }

    float pitch = constrain(b.vy / (fabsf(b.speed) + 30.0f), -0.38f, 0.38f) * dir;
    float cp = cosf(pitch), sp = sinf(pitch);
    auto xf = [&](float lx, float ly, float& ox, float& oy) {
        lx *= dir;
        ox = b.x + lx * cp - ly * sp;
        oy = b.y + lx * sp + ly * cp;
    };

    // Energetic 2-segment articulated wingbeat with natural phase-lagged wrist flex (ZERO rigid glide!)
    float g = b.glideBlend;
    float shoulderFlap = sinf(b.wingPhase) * (1.0f - g) + (-0.10f) * g;
    float wristFlap    = sinf(b.wingPhase - 0.72f) * (1.0f - g) + (0.05f) * g;
    float spanMul = (b.species == BIRD_SWAN) ? 1.48f : ((b.species == BIRD_CROW) ? 1.26f : 1.0f);

    auto drawArticulatedWing = [&](float offX, float offY, float scaleW, uint16_t col) {
        float shFx = (offX + 2.4f) * s, shFy = (offY - 0.6f) * s;
        float shBx = (offX - 2.6f) * s, shBy = (offY + 0.7f) * s;
        float elbowX = (offX - 1.0f * spanMul) * s * scaleW;
        float elbowY = (offY - shoulderFlap * 7.2f * spanMul - 1.0f) * s * scaleW;
        float tipX = (offX - 7.8f * spanMul - fabsf(wristFlap) * 1.8f) * s * scaleW;
        float tipY = (offY - (shoulderFlap * 5.6f + wristFlap * 8.2f) * spanMul - 1.4f) * s * scaleW;

        float px[4], py[4];
        xf(shFx, shFy, px[0], py[0]);
        xf(elbowX + 1.1f * s, elbowY, px[1], py[1]);
        xf(tipX, tipY, px[2], py[2]);
        xf(shBx, shBy, px[3], py[3]);
        fillPolygonBlend(fb, W, H, px, py, 4, col, 1.0f);
        drawLineBlend(fb, W, H, px[1], py[1], px[2], py[2], col, 1.0f, fmaxf(1.0f, 1.3f * s));
    };

    // 1. Far wing
    drawArticulatedWing(1.2f, -1.0f, 0.86f, wingFarCol);

    // 2. Tail feathers
    float tx[4], ty[4];
    xf(-5.0f * s, -0.9f * s, tx[0], ty[0]);
    xf(-10.4f * s, -2.0f * s, tx[1], ty[1]);
    xf(-10.4f * s,  1.8f * s, tx[2], ty[2]);
    xf(-5.0f * s,  0.9f * s, tx[3], ty[3]);
    fillPolygonBlend(fb, W, H, tx, ty, 4, bodyCol, 1.0f);

    // 3. Body + Belly + Neck/Head + Beak (Long outstretched graceful neck for White Swans!)
    float bx, by, hx, hy;
    xf(0.0f, 0.0f, bx, by);
    fillEllipseRot(fb, W, H, bx, by, (b.species == BIRD_SWAN ? 6.6f : 5.4f) * s, (b.species == BIRD_SPARROW ? 2.6f : 2.3f) * s, pitch, bodyCol, 1.0f);
    float belX, belY;
    xf(0.5f * s, 0.85f * s, belX, belY);
    fillEllipseRot(fb, W, H, belX, belY, 4.0f * s, 1.25f * s, pitch, bellyCol, 0.92f);

    float neckLen = (b.species == BIRD_SWAN) ? 11.8f : ((b.species == BIRD_CROW) ? 6.2f : 5.2f);
    xf(neckLen * s, -0.7f * s, hx, hy);
    if (b.species == BIRD_SWAN) {
        float nx0, ny0;
        xf(4.5f * s, -0.3f * s, nx0, ny0);
        drawLineBlend(fb, W, H, nx0, ny0, hx, hy, bodyCol, 1.0f, fmaxf(1.6f, 2.2f * s));
    }
    fillCircleBlend(fb, W, H, hx, hy, fmaxf(1.2f, (b.species == BIRD_SWAN ? 1.75f : 1.95f) * s), headCol, 1.0f);
    if (b.species == BIRD_SPARROW) {
        float chX, chY;
        xf((neckLen + 0.3f) * s, -0.2f * s, chX, chY);
        fillCircleBlend(fb, W, H, chX, chY, fmaxf(0.9f, 1.1f * s), bellyCol, 0.95f);
        fillCircleBlend(fb, W, H, chX, chY, fmaxf(0.5f, 0.55f * s), rgb565(22, 18, 18), 0.95f);
    }

    // Beak (stout black beak for crow, bright orange beak for swan, dainty beak for sparrow/uguisu!)
    float beakLen = (b.species == BIRD_CROW || b.species == BIRD_SWAN) ? 4.4f : 3.2f;
    float bkX0, bkY0, bkX1, bkY1, bkX2, bkY2;
    xf((neckLen + 1.1f) * s, -1.2f * s, bkX0, bkY0);
    xf((neckLen + beakLen) * s, -0.3f * s, bkX1, bkY1);
    xf((neckLen + 1.1f) * s,  0.5f * s, bkX2, bkY2);
    float bkx[3] = { bkX0, bkX1, bkX2 };
    float bky[3] = { bkY0, bkY1, bkY2 };
    fillPolygonBlend(fb, W, H, bkx, bky, 3, beakCol, 1.0f);

    // 4. Near wing
    drawArticulatedWing(0.2f, 0.2f, 1.04f, wingNearCol);

    // Cute tiny startled "!" when a foraging bird takes off from an approaching human!
    if (b.startleIconTimer > 0.0f) {
        float mx = b.x, my = b.y - 11.0f * s;
        drawLineBlend(fb, W, H, mx, my - 3.5f * S, mx, my, rgb565(255, 224, 78), 0.95f, fmaxf(1.3f, 1.8f * S));
        fillCircleBlend(fb, W, H, mx, my + 2.2f * S, fmaxf(0.9f, 1.1f * S), rgb565(255, 224, 78), 0.95f);
    }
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
        if (p.x < -12.0f || p.x > W + 12.0f || p.y < -12.0f || p.y > H + 12.0f) continue;
        float a = fmaxf(0.0f, 1.0f - p.age / p.maxAge) * 0.6f;
        fillCircleBlend(fb, W, H, p.x, p.y, p.size, white, a);
    }

    for (const auto& a : airplanes) {
        drawPlaneSprite(fb, a.x, a.y, 0.0f, a.direction == -1, a.isNightPlane);
    }

    for (const auto& h : helicopters) {
        drawHelicopter(fb, h);
    }
    if (airship.alive) {
        drawAirship(fb, currentHourFloat < 6.0f || currentHourFloat >= 18.0f);
    }
    if (witch.active) {
        drawHalloweenWitch(fb);
    }
    if (!bats.empty()) {
        drawBats(fb);
    }
    if (heliLanding.active && heliLanding.y < H * 0.56f) {
        drawLandedHelicopter(fb, currentHourFloat < 6.0f || currentHourFloat >= 18.0f);
    }

    bool isN = (currentHourFloat < 6.0f || currentHourFloat >= 18.0f);
    for (const auto& c : skywritings) {
        drawPlaneSprite(fb, c.px, c.py, c.angle, false, isN);
    }

    int drawnBirds = 0;
    for (const auto& b : birds) {
        if (!b.visible) continue;
        if (b.x < -36.0f * S || b.x > W + 36.0f * S) continue;
        if (++drawnBirds > 16) break;
        drawBird(fb, b);
    }

    for (const auto& s : shootingStars) {
        float tx = s.x - cosf(s.angle) * s.len;
        float ty = s.y - sinf(s.angle) * s.len;
        uint16_t mCol = white;
        uint8_t gr = 255, gg = 255, gb = 255;
        if (s.colorIdx == 1)      { mCol = rgb565(255, 238, 178); gr = 255; gg = 224; gb = 140; }
        else if (s.colorIdx == 2) { mCol = rgb565(184, 240, 255); gr = 160; gg = 232; gb = 255; }
        else if (s.colorIdx == 3) { mCol = rgb565(255, 212, 232); gr = 255; gg = 196; gb = 222; }
        drawGradLineBlend(fb, W, H, s.x, s.y, tx, ty, mCol, 1.0f, 0.0f, s.thickness);
        fillGlowAdd(fb, W, H, s.x, s.y, s.thickness * 2.8f, gr, gg, gb, 0.78f);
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

    // Ground animals are now depth-sorted with cars, residents, pets & doghouse in drawGroundStageSorted()!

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
            float dx = p.speedX * 0.085f;
            drawFastGradLine(fb, W, H, p.x, p.y, p.x + dx, p.y + p.size, rainCol, 0.04f, 0.42f, false);
        } else if (p.type == WEATHER_TYPHOON) {
            float dx = p.speedX * 0.055f;
            float dy = p.size * 0.82f;
            drawFastGradLine(fb, W, H, p.x, p.y, p.x + dx, p.y + dy, rainCol, 0.12f, 0.72f, true);
        } else {
            float tipAlpha = (p.type == WEATHER_THUNDERSTORM) ? 0.68f : 0.54f;
            drawFastGradLine(fb, W, H, p.x, p.y, p.x + p.speedX * 0.085f, p.y + p.size, rainCol, 0.06f, tipAlpha, false);
        }
    }
    // Bouncing Raindrop Splash Droplets on Ground, Puddles & House Roof!
    if (isRainyWeather()) {
        uint16_t spCol = lerp565(rgb565(214, 236, 255), rgb565(102, 130, 168), nightBlend * 0.82f);
        for (int i = 0; i < 24; ++i) {
            const auto& sp = pond.rainSplashes[i];
            if (!sp.active || sp.onWater) continue;
            float t = sp.age / fmaxf(0.05f, sp.maxAge);
            float fade = 1.0f - t;
            float a = fade * fade * 0.76f;
            if (a <= 0.04f) continue;
            float str = sp.strength;
            float arcY = (t * (1.0f - t) * 4.0f) * (5.4f * str * S);
            float dx = (1.3f + t * 4.6f * str) * S;
            // Twin crisp upward-bouncing splash droplets + subtle impact flash!
            fillCircleBlend(fb, W, H, sp.x - dx, sp.y - arcY, fmaxf(0.85f, 1.15f * S), spCol, a);
            fillCircleBlend(fb, W, H, sp.x + dx, sp.y - arcY * 0.90f, fmaxf(0.85f, 1.15f * S), spCol, a);
            if (t < 0.45f) {
                drawLineBlend(fb, W, H, sp.x - dx * 0.6f, sp.y - arcY * 0.7f, sp.x, sp.y, spCol, a * 0.55f, 1.0f);
                drawLineBlend(fb, W, H, sp.x + dx * 0.6f, sp.y - arcY * 0.7f, sp.x, sp.y, spCol, a * 0.55f, 1.0f);
            }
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
            drawFastGradLine(fb, W, H, gx, gy, gx - glen, gy + 4.0f * S, gustCol, ribAlpha, 0.0f, true);
        }
    }
}

bool NatureScene::needsLiveBackground() const {
    return !fireworks.empty() || aurora.active || !lightnings.empty() || eclipse.active ||
           fogBlend > 0.05f || rainbow.active || (constellation.active && constellation.alpha > 0.02f);
}

uint32_t NatureScene::getBackgroundStateHash() const {
    uint32_t h = 2166136261U;
    auto mix = [&](uint32_t v) { h ^= v; h *= 16777619U; };
    mix((uint32_t)W);
    mix((uint32_t)activeSeason);
    mix((uint32_t)weather);
    mix((uint32_t)(currentHourFloat * 60.0f)); // updates every minute (or smooth twilight)
    mix((uint32_t)(nightBlend * 120.0f));
    mix((uint32_t)(cloudyBlend * 80.0f));
    mix((uint32_t)(rainSkyBlend * 80.0f));
    mix((uint32_t)(snowSkyBlend * 80.0f));
    mix((uint32_t)(stormSkyBlend * 80.0f));
    mix((uint32_t)(snowLevel * 80.0f));
    mix((uint32_t)(moonPhase * 400.0f));
    mix((uint32_t)(sunriseHour * 60.0f));
    mix((uint32_t)(sunsetHour * 60.0f));
    mix((uint32_t)(curYear * 400 + curMonth * 32 + curDay));
    mix((uint32_t)isSouthernHem);
    return h;
}

void NatureScene::drawBackgroundLayer(uint16_t* fb) {
    float cloudOccl = fmaxf(cloudyBlend * 1.15f, fmaxf(rainSkyBlend * 1.45f, fmaxf(snowSkyBlend * 1.35f, stormSkyBlend * 1.6f)));
    // Hide the direct Sun/Moon disc behind cloud cover in Partly Cloudy (薄曇), Cloudy, Drizzle, Rain, Snow, Storm & Fog!
    float celestialVis = (weather == WEATHER_PARTLY_CLOUDY || cloudyBlend > 0.42f)
                             ? 0.0f
                             : constrain(1.0f - fmaxf(cloudOccl, fogBlend * 0.90f), 0.0f, 1.0f);
    // During Total Solar Eclipse totality, stars magically emerge in the darkened daytime sky!
    float ecStarBoost = 0.0f;
    if (eclipse.active && !eclipse.isLunar) {
        float dTot = fabsf(eclipse.progress - 0.50f);
        ecStarBoost = constrain(1.0f - dTot / 0.14f, 0.0f, 1.0f) * 0.85f;
    }

    uint32_t ts0 = micros();
    drawSky(fb);
    drawStars(fb, currentHourFloat, fmaxf(nightBlend, ecStarBoost) * celestialVis);
    if (celestialVis > 0.15f) drawConstellation(fb);
    if (celestialVis > 0.10f) drawAurora(fb);
    drawSun(fb, currentHourFloat, celestialVis);
    drawMoon(fb, currentHourFloat, celestialVis);
    drawOvercastCanopy(fb);
    drawRainbow(fb);
    if (!fireworks.empty()) drawFireworks(fb);
    uint32_t ts1 = micros();

    drawTerrain(fb);
    drawFogLayers(fb, false);
    uint32_t ts2 = micros();

    profSkyUs = ts1 - ts0;
    profTerUs = ts2 - ts1;
}

void NatureScene::drawForegroundLayer(uint16_t* fb) {
    bool isN = isNightAt(currentHourFloat);

    uint32_t ts2 = micros();
    drawPondAndStream(fb, isN);
    drawPuddles(fb);
    drawSeasonalMeadowFlora(fb, isN);
    drawOtsukimiMatOnly(fb);
    drawHouse(fb, isN);
    drawHouseDecorations(fb, isN);
    drawSeasonalFestivalDecor(fb, isN);
    if (santa.active) drawSantaEvent(fb);
    uint32_t ts3 = micros();

    drawTree(fb);
    drawSeasonalParticles(fb, true); // Falling snow clumps, ground puffs & umbrella water droplets!
    if (owl.active) drawOwl(fb);
    // Unified 2.5D Painter's Algorithm Ground Stage: cars, humans, visitors, wild animals, pets, doghouse & snowman!
    drawGroundStageSorted(fb, isN);
    if (feedEvent.active) drawFeedPellets(fb);
    if (bugCatch.active) drawBugCatchProps(fb);
    if (cuteGhost.active) drawCuteGhost(fb);
    if (ufo.active) drawUfoAndAlien(fb);
    uint32_t ts4 = micros();

    drawForegroundGrass(fb);
    uint32_t ts5 = micros();

    drawEntities(fb);
    if (!insects.empty()) drawInsects(fb);
    drawSeasonalParticles(fb, false); // Drifting autumn leaves & sakura petals in foreground!
    drawFogLayers(fb, true);
    uint32_t ts6 = micros();

    if (!precipitations.empty() || weather == WEATHER_WINDY || windGustBoost > 0.6f) {
        drawPrecipitations(fb);
    }
    uint32_t ts7 = micros();

    profHouseUs  = ts3 - ts2;
    profTreeUs   = ts4 - ts3;
    profGrassUs  = ts5 - ts4;
    profEntUs    = ts6 - ts5;
    profPrecipUs = ts7 - ts6;
}

void NatureScene::draw(uint16_t* fb) {
    drawBackgroundLayer(fb);
    drawForegroundLayer(fb);
}

bool NatureScene::hasLivelyAnimations() const {
    return weather != WEATHER_CLEAR || windGustBoost > 0.2f ||
           !fireworks.empty() || !fireworkDisplays.empty() ||
           !shootingStars.empty() || !meteorShowers.empty() ||
           !lightnings.empty() || !airplanes.empty() || !helicopters.empty() || !skywritings.empty() ||
           !birds.empty() || !animals.empty() || !house.residents.empty() ||
           !fireflies.empty() || !loveEffects.empty() || !seasonalParticles.empty() ||
           !insects.empty() || owl.active || ufo.active || aurora.active || eclipse.active ||
           santa.active || cuteGhost.active || feedEvent.active || bugCatch.active ||
           house.christmasMorningActive || house.balconyActive ||
           house.doorKnockFxTimer > 0.0f || fabsf(house.curtainCloseAmt - house.curtainTarget) > 0.01f ||
           activeFestival != FEST_NONE;
}

int NatureScene::getTotalEntityCount() const {
    return (int)(clouds.size() + contrails.size() + airplanes.size() + helicopters.size() + skywritings.size() +
                 birds.size() + shootingStars.size() + meteorShowers.size() + fireflies.size() +
                 lightnings.size() + fireworkDisplays.size() + fireworks.size() + animals.size() +
                 loveEffects.size() + precipitations.size() + seasonalParticles.size() +
                 insects.size() + house.residents.size() + (owl.active ? 1 : 0) + (ufo.active ? 1 : 0) + (santa.active ? 1 : 0));
}

void NatureScene::fillAudioState(AmbientAudioState& out) const {
    out.hourFloat = currentHourFloat;
    out.sunriseHour = sunriseHour;
    out.sunsetHour = sunsetHour;
    out.season = activeSeason;
    out.weather = weather;
    out.windSpeed = currentWindSpeed;
    out.snowLevel = snowLevel;
    out.isNight = isNightAt(currentHourFloat);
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
    out.carEngineIntensity = carEvent.engineAudioLevel;
    out.hasFurinChime = (houseDecor.activeDecor == DECOR_SUMMER_FURIN && houseDecor.progress > 0.5f);

    // Umbrella rain patter ONLY while umbrella is actually open outside (stops once closed on porch!)
    bool umb = false;
    if (isWetWeather()) {
        for (const auto& r : house.residents) {
            bool handsBusy = (r.action == RES_ACT_ROPE_TURN_L || r.action == RES_ACT_ROPE_TURN_R ||
                              r.action == RES_ACT_ROPE_JUMP || r.action == RES_ACT_TAG_PLAY ||
                              r.action == RES_ACT_BUILD_SNOWMAN || r.action == RES_ACT_RADIO_TAISO);
            if (r.alive && r.isVisible && !handsBusy && r.state >= 1 && r.state <= 5 && r.umbOpenAmt > 0.45f) {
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

    // Helicopter overhead proximity & Doppler shift ("バタバタバタ…") + Landed/Hovering Rare Event Rotor!
    float bestHeli = 0.0f;
    float bestHeliDopp = 0.0f;
    for (const auto& h : helicopters) {
        if (!h.alive) continue;
        float dist = fabsf(h.x - halfW) / fmaxf(1.0f, halfW * 1.18f);
        float prox = constrain(1.0f - dist, 0.0f, 1.0f);
        prox = prox * (0.35f + 0.65f * prox);
        if (prox > bestHeli) {
            bestHeli = prox;
            float rel = (halfW - h.x) * (float)h.direction / fmaxf(1.0f, halfW);
            bestHeliDopp = constrain(rel, -1.0f, 1.0f);
        }
    }
    if (heliLanding.active) {
        float dist = fabsf(heliLanding.x - halfW) / fmaxf(1.0f, halfW * 1.35f);
        float prox = constrain(1.0f - dist, 0.0f, 1.0f);
        float rpmGain = 0.14f + 0.86f * heliLanding.rotorRpm;
        float hInt = prox * rpmGain * ((heliLanding.y > H * 0.50f) ? 0.92f : 0.58f);
        if (hInt > bestHeli) {
            bestHeli = hInt;
            // Lower pitch gently when rotor is idling/spooling down on the ground!
            bestHeliDopp = -0.55f * (1.0f - heliLanding.rotorRpm);
        }
    }
    out.helicopterIntensity = bestHeli;
    out.helicopterDoppler = bestHeliDopp;
}
