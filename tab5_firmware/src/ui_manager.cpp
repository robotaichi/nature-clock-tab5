#include "ui_manager.h"
#include "gfx_utils.h"
#include "clock_fonts.h"

using namespace gfx;

// =========================================================================
// ULTRA-CRISP 8-BIT ANTIALIASED BILINEAR CLOCK FONT RENDERER
// Zero pixelation / zero jaggedness at 640p, 1024p, and 1280p Native HD!
// =========================================================================
static uint32_t decodeUtf8Char(const char* s, int& idx, int len) {
    uint8_t c0 = (uint8_t)s[idx++];
    if (c0 < 0x80) return c0;
    if ((c0 & 0xE0) == 0xC0 && idx < len) {
        uint8_t c1 = (uint8_t)s[idx++];
        return ((uint32_t)(c0 & 0x1F) << 6) | (c1 & 0x3F);
    }
    if ((c0 & 0xF0) == 0xE0 && idx + 1 < len) {
        uint8_t c1 = (uint8_t)s[idx++];
        uint8_t c2 = (uint8_t)s[idx++];
        return ((uint32_t)(c0 & 0x0F) << 12) | ((uint32_t)(c1 & 0x3F) << 6) | (c2 & 0x3F);
    }
    if ((c0 & 0xF8) == 0xF0 && idx + 2 < len) {
        uint8_t c1 = (uint8_t)s[idx++];
        uint8_t c2 = (uint8_t)s[idx++];
        uint8_t c3 = (uint8_t)s[idx++];
        return ((uint32_t)(c0 & 0x07) << 18) | ((uint32_t)(c1 & 0x3F) << 12) | ((uint32_t)(c2 & 0x3F) << 6) | (c3 & 0x3F);
    }
    return '?';
}

static const AaGlyph* findAaGlyph(const AaFont& font, uint32_t cp) {
    int lo = 0, hi = (int)font.glyphCount - 1;
    while (lo <= hi) {
        int mid = (lo + hi) >> 1;
        uint32_t mcp = font.glyphs[mid].codepoint;
        if (mcp == cp) return &font.glyphs[mid];
        if (mcp < cp) lo = mid + 1;
        else hi = mid - 1;
    }
    return nullptr;
}

static bool measureAaString(const AaFont& font, const String& text, int& outW, int& outMinY, int& outMaxY) {
    const char* s = text.c_str();
    int len = (int)text.length();
    int idx = 0;
    int penX = 0;
    int minY = 9999, maxY = -9999;
    while (idx < len) {
        uint32_t cp = decodeUtf8Char(s, idx, len);
        const AaGlyph* g = findAaGlyph(font, cp);
        if (!g) return false;
        if (g->w > 0 && g->h > 0) {
            if (g->yOff < minY) minY = g->yOff;
            if (g->yOff + (int)g->h > maxY) maxY = g->yOff + (int)g->h;
        }
        penX += g->xAdv;
    }
    outW = max(1, penX);
    if (minY > maxY) { minY = 0; maxY = font.ascent; }
    outMinY = minY;
    outMaxY = maxY;
    return true;
}

// Pre-bake 8-bit alpha + offset drop-shadow into a SINGLE 4:4 packed byte buffer (high nibble=fg 0..15, low nibble=shadow 0..15).
// Eliminates ALL per-pixel offset math/bounds checks and enables 4-pixel-at-a-time transparent skips + 2-pixel opaque white stores!
static uint8_t* bakePacked44WithShadow(const uint8_t* rawAlpha, int rw, int rh,
                                       int shDx, int shDy, uint8_t shadowStrength,
                                       uint8_t*& reuseBuf, size_t& reuseCap,
                                       int& outPw, int& outPh, int& outOffX, int& outOffY) {
    int ox = (shDx < 0) ? -shDx : 0;
    int oy = (shDy < 0) ? -shDy : 0;
    int pw = (rw + abs(shDx) + 3) & ~3; // 4-byte aligned stride for fast 32-bit transparent skips!
    int ph = rh + abs(shDy);
    size_t need = (size_t)pw * (size_t)ph;
    if (need > reuseCap || !reuseBuf) {
        if (reuseBuf) free(reuseBuf);
        reuseBuf = (need <= 128 * 1024)
                       ? (uint8_t*)heap_caps_malloc(need, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)
                       : nullptr;
        if (!reuseBuf) reuseBuf = (uint8_t*)ps_malloc(need);
        if (!reuseBuf) reuseBuf = (uint8_t*)malloc(need);
        reuseCap = reuseBuf ? need : 0;
    }
    if (!reuseBuf) return nullptr;
    memset(reuseBuf, 0, need);

    const uint32_t shScale = (uint32_t)shadowStrength;
    for (int y = 0; y < ph; ++y) {
        int fy = y - oy;
        int sy = y - (oy + shDy);
        const uint8_t* fRow = (fy >= 0 && fy < rh) ? (rawAlpha + fy * rw) : nullptr;
        const uint8_t* sRow = (sy >= 0 && sy < rh) ? (rawAlpha + sy * rw) : nullptr;
        uint8_t* dst = reuseBuf + y * pw;
        for (int x = 0; x < pw; ++x) {
            int fx = x - ox;
            uint32_t af = (fRow && (unsigned)fx < (unsigned)rw) ? fRow[fx] : 0U;
            if (af >= 248U) {
                dst[x] = 0xF0U; // Pure opaque foreground fast-path sentinel!
                continue;
            }
            int sx = x - (ox + shDx);
            uint32_t as = (sRow && (unsigned)sx < (unsigned)rw) ? ((uint32_t)sRow[sx] * shScale) >> 8 : 0U;
            uint8_t fg4 = (uint8_t)((af + 8U) >> 4);
            if (fg4 > 15U) fg4 = 15U;
            uint8_t sh4 = (uint8_t)((as + 8U) >> 4);
            if (sh4 > 15U) sh4 = 15U;
            dst[x] = (fg4 == 15U) ? 0xF0U : (uint8_t)((fg4 << 4) | sh4);
        }
    }
    outPw = pw; outPh = ph; outOffX = ox; outOffY = oy;
    return reuseBuf;
}

// Blazing-fast 1-pass pre-baked 4:4 blit: 4-pixel zero skip + 2-pixel opaque white store (ZERO PSRAM reads on solid strokes!)
static void blitPacked44(uint16_t* fb, int fbW, int fbH,
                         const uint8_t* packedBuf, int pw, int ph,
                         int x0, int y0, uint16_t fgCol, uint16_t shCol, float uiAlpha) {
    if (!packedBuf || pw <= 0 || ph <= 0 || uiAlpha <= 0.02f) return;
    int clipX0 = max(0, x0), clipX1 = min(fbW, x0 + pw);
    int clipY0 = max(0, y0), clipY1 = min(fbH, y0 + ph);
    if (clipX0 >= clipX1 || clipY0 >= clipY1) return;

    static const uint8_t A4_TO_5[16] = { 0, 2, 4, 6, 9, 11, 13, 15, 17, 19, 21, 23, 26, 28, 30, 32 };
    const uint32_t fg32 = (fgCol | ((uint32_t)fgCol << 16)) & 0x07E0F81FU;
    const uint32_t sh32 = (shCol | ((uint32_t)shCol << 16)) & 0x07E0F81FU;
    const uint32_t fgPair = ((uint32_t)fgCol << 16) | fgCol;
    const bool fullAlpha = (uiAlpha >= 0.96f);
    const uint32_t uiScale = (uint32_t)(constrain(uiAlpha, 0.0f, 1.0f) * 32.0f + 0.5f);
    const int n = clipX1 - clipX0;
    const int srcOff = clipX0 - x0;

    for (int py = clipY0; py < clipY1; ++py) {
        const uint8_t* src = packedBuf + (py - y0) * pw + srcOff;
        uint16_t* dst = fb + py * fbW + clipX0;
        int i = 0;
        if (fullAlpha) {
            while (i + 3 < n) {
                uint32_t v4;
                memcpy(&v4, src + i, 4);
                if (v4 == 0U) {
                    i += 4;
                    continue;
                }
                if (v4 == 0xF0F0F0F0U) {
                    // 4 solid white pixels directly -> ZERO PSRAM reads!
                    if (((uintptr_t)(dst + i) & 2) == 0) {
                        uint32_t* d32 = (uint32_t*)(dst + i);
                        d32[0] = fgPair;
                        d32[1] = fgPair;
                    } else {
                        dst[i] = fgCol; dst[i + 1] = fgCol; dst[i + 2] = fgCol; dst[i + 3] = fgCol;
                    }
                    i += 4;
                    continue;
                }
                for (int k = 0; k < 4; ++k) {
                    uint8_t v = src[i + k];
                    if (v == 0U) continue;
                    if (v == 0xF0U) { dst[i + k] = fgCol; continue; }
                    uint16_t bg = dst[i + k];
                    uint8_t sh4 = v & 0x0FU;
                    if (sh4) {
                        uint32_t a5 = A4_TO_5[sh4];
                        uint32_t bg32 = (bg | ((uint32_t)bg << 16)) & 0x07E0F81FU;
                        uint32_t res = ((((sh32 - bg32) * a5) >> 5) + bg32) & 0x07E0F81FU;
                        bg = (uint16_t)(res | (res >> 16));
                    }
                    uint8_t fg4 = v >> 4;
                    if (fg4) {
                        uint32_t a5 = A4_TO_5[fg4];
                        uint32_t bg32 = (bg | ((uint32_t)bg << 16)) & 0x07E0F81FU;
                        uint32_t res = ((((fg32 - bg32) * a5) >> 5) + bg32) & 0x07E0F81FU;
                        bg = (uint16_t)(res | (res >> 16));
                    }
                    dst[i + k] = bg;
                }
                i += 4;
            }
        }
        for (; i < n; ++i) {
            uint8_t v = src[i];
            if (v == 0U) continue;
            if (fullAlpha && v == 0xF0U) { dst[i] = fgCol; continue; }
            uint16_t bg = dst[i];
            uint8_t sh4 = v & 0x0FU;
            if (sh4) {
                uint32_t a5 = (A4_TO_5[sh4] * uiScale) >> 5;
                if (a5) {
                    uint32_t bg32 = (bg | ((uint32_t)bg << 16)) & 0x07E0F81FU;
                    uint32_t res = ((((sh32 - bg32) * a5) >> 5) + bg32) & 0x07E0F81FU;
                    bg = (uint16_t)(res | (res >> 16));
                }
            }
            uint8_t fg4 = v >> 4;
            if (fg4) {
                uint32_t a5 = (A4_TO_5[fg4] * uiScale) >> 5;
                if (a5 >= 32U) bg = fgCol;
                else if (a5) {
                    uint32_t bg32 = (bg | ((uint32_t)bg << 16)) & 0x07E0F81FU;
                    uint32_t res = ((((fg32 - bg32) * a5) >> 5) + bg32) & 0x07E0F81FU;
                    bg = (uint16_t)(res | (res >> 16));
                }
            }
            dst[i] = bg;
        }
    }
}

// Rasterizes a single glyph into a tight 8-bit alpha buffer using 16.16 bilinear resampling (runs ONLY on cache miss!)
static void resampleAaGlyphToBuf(const AaFont& font, const AaGlyph& g, float scale,
                                 uint8_t* dstBuf, int dstStride, int dstW, int dstH,
                                 int dstX0, int dstY0) {
    if (g.w == 0 || g.h == 0) return;
    int outW = max(1, (int)roundf((float)g.w * scale));
    int outH = max(1, (int)roundf((float)g.h * scale));
    int clipX0 = max(0, dstX0), clipX1 = min(dstW, dstX0 + outW);
    int clipY0 = max(0, dstY0), clipY1 = min(dstH, dstY0 + outH);
    if (clipX0 >= clipX1 || clipY0 >= clipY1) return;

    const uint8_t* src = font.bitmap + g.dataOffset;
    const int sw = g.w, sh = g.h;
    const int32_t invScaleFp = (int32_t)roundf((1.0f / scale) * 65536.0f);
    const int32_t maxSxFp = (sw - 1) << 16;
    const int32_t maxSyFp = (sh - 1) << 16;

    for (int py = clipY0; py < clipY1; ++py) {
        int32_t syFp = ((py - dstY0) * invScaleFp) + (invScaleFp >> 1) - 32768;
        if (syFp < 0) syFp = 0;
        if (syFp > maxSyFp) syFp = maxSyFp;
        int sy0 = syFp >> 16;
        int sy1 = (sy0 + 1 < sh) ? (sy0 + 1) : sy0;
        uint32_t fy = (uint32_t)(syFp & 0xFFFF) >> 8;
        uint32_t ify = 256U - fy;
        const uint8_t* row0 = src + sy0 * sw;
        const uint8_t* row1 = src + sy1 * sw;
        uint8_t* outRow = dstBuf + py * dstStride;

        int32_t sxFp = ((clipX0 - dstX0) * invScaleFp) + (invScaleFp >> 1) - 32768;
        for (int px = clipX0; px < clipX1; ++px, sxFp += invScaleFp) {
            int32_t csx = (sxFp < 0) ? 0 : ((sxFp > maxSxFp) ? maxSxFp : sxFp);
            int sx0 = csx >> 16;
            int sx1 = (sx0 + 1 < sw) ? (sx0 + 1) : sx0;
            uint32_t fx = (uint32_t)(csx & 0xFFFF) >> 8;
            uint32_t ifx = 256U - fx;
            uint32_t top = (uint32_t)row0[sx0] * ifx + (uint32_t)row0[sx1] * fx;
            uint32_t bot = (uint32_t)row1[sx0] * ifx + (uint32_t)row1[sx1] * fx;
            uint8_t a = (uint8_t)((top * ify + bot * fy) >> 16);
            if (a > outRow[px]) outRow[px] = a;
        }
    }
}

// Per-glyph pre-baked 4:4 RAM cache for CLOCK_TIME_FONT ('0'-'9', ':', ' ', 'A', 'M', 'P')!
struct TimeGlyphCacheSlot {
    uint8_t* buf = nullptr;
    size_t cap = 0;
    int pw = 0, ph = 0, offX = 0, offY = 0;
    bool valid = false;
};
static TimeGlyphCacheSlot g_timeGlyphs[16];
static float g_timeGlyphCachedScale = -1.0f;

static bool drawSmoothTimeCached(uint16_t* fb, int fbW, int fbH,
                                 const String& text, int centerX, int centerY,
                                 float maxScale, float maxWidthPx, float uiAlpha,
                                 float shadowDx, float shadowDy, uint8_t shadowStrength = 155) {
    int rawW = 0, minY = 0, maxY = 0;
    if (!measureAaString(CLOCK_TIME_FONT, text, rawW, minY, maxY)) return false;
    float scale = fminf(maxScale, maxWidthPx / (float)rawW);

    if (fabsf(scale - g_timeGlyphCachedScale) > 0.002f) {
        for (int i = 0; i < 16; ++i) g_timeGlyphs[i].valid = false;
        g_timeGlyphCachedScale = scale;
    }

    int totalW = (int)roundf((float)rawW * scale);
    int totalH = (int)roundf((float)(maxY - minY) * scale);
    float penX = (float)(centerX - totalW / 2);
    int baseTopY = centerY - totalH / 2;
    int iShDx = (int)roundf(shadowDx);
    int iShDy = (int)roundf(shadowDy);

    const char* s = text.c_str();
    int len = (int)text.length();
    int idx = 0;
    while (idx < len) {
        uint32_t cp = decodeUtf8Char(s, idx, len);
        const AaGlyph* g = findAaGlyph(CLOCK_TIME_FONT, cp);
        if (!g) return false;
        int slotIdx = (int)(g - CLOCK_TIME_FONT.glyphs);
        if (g->w > 0 && g->h > 0 && slotIdx >= 0 && slotIdx < 16) {
            TimeGlyphCacheSlot& slot = g_timeGlyphs[slotIdx];
            if (!slot.valid) {
                int gw = max(1, (int)roundf((float)g->w * scale));
                int gh = max(1, (int)roundf((float)g->h * scale));
                size_t tmpNeed = (size_t)gw * (size_t)gh;
                uint8_t* tmpRaw = (uint8_t*)ps_malloc(tmpNeed);
                if (!tmpRaw) tmpRaw = (uint8_t*)malloc(tmpNeed);
                if (tmpRaw) {
                    memset(tmpRaw, 0, tmpNeed);
                    resampleAaGlyphToBuf(CLOCK_TIME_FONT, *g, scale, tmpRaw, gw, gw, gh, 0, 0);
                    if (bakePacked44WithShadow(tmpRaw, gw, gh, iShDx, iShDy, shadowStrength,
                                               slot.buf, slot.cap, slot.pw, slot.ph, slot.offX, slot.offY)) {
                        slot.valid = true;
                    }
                    free(tmpRaw);
                }
            }
            if (slot.valid && slot.buf) {
                int gx = (int)roundf(penX + (float)g->xOff * scale) - slot.offX;
                int gy = baseTopY + (int)roundf((float)(g->yOff - minY) * scale) - slot.offY;
                blitPacked44(fb, fbW, fbH, slot.buf, slot.pw, slot.ph,
                             gx, gy, rgb565(255, 255, 255), rgb565(8, 12, 18), uiAlpha);
            }
        }
        penX += (float)g->xAdv * scale;
    }
    return true;
}

// Per-line pre-baked 4:4 RAM cache for Date & City lines!
struct ClockTextLineCache {
    String lastText;
    int lastFbW = 0;
    float lastMaxScale = 0.0f;
    uint8_t* buf = nullptr;
    size_t bufCap = 0;
    int pw = 0, ph = 0, bw = 0, bh = 0, offX = 0, offY = 0;
    bool valid = false;
};

static ClockTextLineCache g_dateCache, g_cityCache;

static bool drawSmoothClockText(uint16_t* fb, int fbW, int fbH, const AaFont& font,
                                ClockTextLineCache& cache,
                                const String& text, int centerX, int centerY,
                                float maxScale, float maxWidthPx, float uiAlpha,
                                float shadowDx, float shadowDy, uint8_t shadowStrength = 148) {
    if (!cache.valid || cache.lastText != text || cache.lastFbW != fbW || fabsf(cache.lastMaxScale - maxScale) > 0.002f) {
        int rawW = 0, minY = 0, maxY = 0;
        if (!measureAaString(font, text, rawW, minY, maxY)) {
            cache.valid = false;
            return false;
        }
        float scale = fminf(maxScale, maxWidthPx / (float)rawW);
        int bw = max(4, (int)ceilf((float)rawW * scale) + 8);
        int bh = max(4, (int)ceilf((float)(maxY - minY) * scale) + 6);
        size_t rawNeed = (size_t)bw * (size_t)bh;
        uint8_t* tmpRaw = (uint8_t*)ps_malloc(rawNeed);
        if (!tmpRaw) tmpRaw = (uint8_t*)malloc(rawNeed);
        if (!tmpRaw) {
            cache.valid = false;
            return false;
        }
        memset(tmpRaw, 0, rawNeed);

        const char* s = text.c_str();
        int len = (int)text.length();
        int idx = 0;
        float penX = 4.0f;
        while (idx < len) {
            uint32_t cp = decodeUtf8Char(s, idx, len);
            const AaGlyph* g = findAaGlyph(font, cp);
            if (g) {
                if (g->w > 0 && g->h > 0) {
                    int gx = (int)roundf(penX + (float)g->xOff * scale);
                    int gy = (int)roundf(3.0f + (float)(g->yOff - minY) * scale);
                    resampleAaGlyphToBuf(font, *g, scale, tmpRaw, bw, bw, bh, gx, gy);
                }
                penX += (float)g->xAdv * scale;
            }
        }
        bool ok = bakePacked44WithShadow(tmpRaw, bw, bh, (int)roundf(shadowDx), (int)roundf(shadowDy),
                                         shadowStrength, cache.buf, cache.bufCap,
                                         cache.pw, cache.ph, cache.offX, cache.offY) != nullptr;
        free(tmpRaw);
        if (!ok) {
            cache.valid = false;
            return false;
        }
        cache.bw = bw;
        cache.bh = bh;
        cache.lastText = text;
        cache.lastFbW = fbW;
        cache.lastMaxScale = maxScale;
        cache.valid = true;
    }

    int x0 = centerX - cache.bw / 2 - cache.offX;
    int y0 = centerY - cache.bh / 2 - cache.offY;
    blitPacked44(fb, fbW, fbH, cache.buf, cache.pw, cache.ph,
                 x0, y0, rgb565(255, 255, 255), rgb565(8, 12, 18), uiAlpha);
    return true;
}

static const char* KB_LOWER[3][10] = {
    {"q","w","e","r","t","y","u","i","o","p"},
    {"a","s","d","f","g","h","j","k","l","-"},
    {"z","x","c","v","b","n","m","_",".","@"}
};
static const char* KB_UPPER[3][10] = {
    {"Q","W","E","R","T","Y","U","I","O","P"},
    {"A","S","D","F","G","H","J","K","L","-"},
    {"Z","X","C","V","B","N","M","_",".","@"}
};
static const char* KB_NUMS[10] = {"1","2","3","4","5","6","7","8","9","0"};
static const char* KB_SYMS[3][10] = {
    {"!","@","#","$","%","^","&","*","(",")"},
    {"-","_","=","+","[","]","{","}",";",":"},
    {"'","\"",",",".","/","?","\\","|","~","`"}
};

// Clean Categorized Debug Menu Data (4 spacious, high-contrast tabs!)
struct DebugEventDef {
    const char* label;
    uint32_t accentRgb;
};

static const DebugEventDef DBG_WEATHER[10] = {
    {"快晴",   0x3B82F6U}, {"薄曇",   0x60A5FAU}, {"くもり", 0x64748BU}, {"霧",     0xCBD5E1U}, {"小雨",   0x38BDF8U},
    {"雨",     0x2563EBU}, {"雪",     0xE0F2FEU}, {"雷雨",   0xF59E0BU}, {"台風",   0x7C3AEDU}, {"強風",   0x14B8A6U}
};
static const DebugEventDef DBG_SKY[10] = {
    {"風 (突風)",   0x2DD4BFU}, {"虹",         0xF59E0BU}, {"雷",         0xFACC15U}, {"雲 (通常)",  0x94A3B8U}, {"雲 (ハート)",0xF472B6U},
    {"流星群/流れ星",0x818CF8U},{"日食/月食(超レア)",0xFB7185U},{"オーロラ", 0x34D399U}, {"12星座",     0xC084FCU}, {"ホタル",     0xA3E635U}
};
static const DebugEventDef DBG_FAMILY[10] = {
    {"池:釣/石切/カモ", 0x38BDF8U}, {"犬:散歩/芸/フリ", 0xF59E0BU}, {"飼い猫の出入り",  0xFB923CU}, {"車: 来客談笑",    0x4ADE80U}, {"車: 家族で遠出",  0x2DD4BFU},
    {"なわとび/おにご", 0xF472B6U}, {"散歩/キス/家族",  0xFB7185U}, {"雪だるま/水たまり",0xBAE6FDU},{"2F洗濯/ラジオ体操",0xFACC15U},{"窓/カーテン/ベランダ",0x818CF8U}
};
static const DebugEventDef DBG_RARE[16] = {
    {"家の装飾 (順切替)",0xFACC15U},{"秋のお月見 (団子)",0xFDE047U},{"花見 / こいのぼり",0xF472B6U}, {"七夕 / バレンタイン",0x818CF8U},
    {"ハロウィン (仮装)",0xFB923CU},{"空飛ぶ魔女 (レア)",0xA855F7U},{"サンタ (25日0時)", 0xEF4444U}, {"クリスマスの朝",   0x22C55EU},
    {"花火大会 (夜)",    0xEC4899U},{"UFO (宇宙人/誘拐)",0xA3E635U},{"ヘリ着陸 (挨拶)", 0xF97316U}, {"ヘリ着陸 (家族飛行)",0xF59E0BU},
    {"飛行船 (空中散歩)",0x38BDF8U},{"ヘリ通過 (音付)",  0x60A5FAU},{"飛行機 (昼/夜)",   0x0EA5E9U}, {"飛行機 (円を描く)", 0x2DD4BFU}
};
static const DebugEventDef DBG_ANIMALS[15] = {
    {"ねこ (野良)",  0xFB923CU}, {"たぬき",       0xA16207U}, {"きつね",       0xEA580CU}, {"いぬ (野良)",  0xF59E0BU}, {"ひつじ・やぎ", 0xE2E8F0U},
    {"うま",         0xB45309U}, {"にわとり親子", 0xFBBF24U}, {"うさぎ",       0xF472B6U}, {"クマ/リス/親子/対",0x10B981U},{"ハト (人懐っこ)",0x94A3B8U},
    {"スズメ (群)",  0xD97706U}, {"カラス (群)",  0x64748BU}, {"ウグイス",     0x84CC16U}, {"白鳥 (レア)",  0xE0F2FEU}, {"フクロウ/カエル/亀",0x818CF8U}
};
static const DebugEventDef DBG_INSECTS[8] = {
    {"ちょうちょ",   0xFDE047U}, {"てんとう虫",   0xEF4444U}, {"カブトムシ",   0x92400EU}, {"クワガタ",     0x64748BU},
    {"セミ",         0xD97706U}, {"バッタ",       0x84CC16U}, {"コオロギ",     0xA16207U}, {"鈴虫",         0x38BDF8U}
};
static const DebugEventDef DBG_SOUNDS[12] = {
    {"ウグイス(ﾎｰﾎｹｷｮ)",0x84CC16U},{"カラス/スズメ/ハト",0xF59E0BU},{"フクロウ / 白鳥",  0x818CF8U}, {"鈴虫 / コオロギ",  0x38BDF8U},
    {"ひぐらし / 昼セミ",0x34D399U},{"キツネの声",       0xEA580CU},{"タヌキの声",       0xA16207U}, {"猫/犬/羊/馬/鶏/熊",0xFBBF24U},
    {"カエル / 夏の風鈴",0x4ADE80U},{"釣り/水たまり/雪", 0x60A5FAU},{"ノック/車ドア/フリ",0xFB923CU}, {"雷/ラジオ体操/鈴", 0xEF4444U}
};

void UiManager::begin(AppSettings* s, NatureScene* sc, TimeWifiManager* tw, SoundEngine* snd) {
    settings = s;
    scene = sc;
    timeWifi = tw;
    sound = snd;
}

void UiManager::showToast(const String& msg, float durationSec) {
    toastMsg = msg;
    toastTimer = durationSec;
}

void UiManager::update(float dt) {
    float targetAlpha = (uiHidden && modalMode == UI_NONE) ? 0.0f : 1.0f;
    uiAlpha += (targetAlpha - uiAlpha) * fminf(1.0f, dt * 16.0f);
    if (fabsf(targetAlpha - uiAlpha) < 0.02f) uiAlpha = targetAlpha;

    if (toastTimer > 0.0f) {
        toastTimer -= dt;
        if (toastTimer < 0.0f) toastTimer = 0.0f;
    }

    if (timeWifi) {
        WifiTaskState st = timeWifi->getState();
        if (st != lastSeenWifiState) {
            if (lastSeenWifiState == WIFI_SYNCING && (st == WIFI_DONE_OK || st == WIFI_DONE_ERR)) {
                showToast(timeWifi->getStatusMessage(), 2.8f);
            } else if (lastSeenWifiState == WIFI_SCANNING && st == WIFI_DONE_ERR) {
                showToast(timeWifi->getStatusMessage(), 2.5f);
            }
            lastSeenWifiState = st;
        }
    }
}

static void drawFitString(M5Canvas& canvas, const String& text, int x, int y, int maxW,
                          const lgfx::IFont* font, uint8_t datum, uint32_t color) {
    canvas.setFont(font);
    canvas.setTextSize(1.0f, 1.0f);
    canvas.setTextDatum(datum);
    canvas.setTextColor(color);
    int tw = canvas.textWidth(text);
    if (maxW <= 0 || tw <= maxW) {
        canvas.drawString(text, x, y);
        return;
    }
    if (tw * 0.78f <= (float)maxW) {
        float sc = (float)maxW / (float)tw;
        canvas.setTextSize(sc, sc);
        canvas.drawString(text, x, y);
        canvas.setTextSize(1.0f, 1.0f);
        return;
    }
    String s = text;
    while (s.length() > 3) {
        int cut = (int)s.length() - 1;
        while (cut > 0 && (((uint8_t)s[cut]) & 0xC0) == 0x80) --cut;
        s = s.substring(0, cut);
        if (canvas.textWidth(s + "...") <= maxW) {
            canvas.drawString(s + "...", x, y);
            return;
        }
    }
    canvas.drawString("...", x, y);
}

void UiManager::drawButton(M5Canvas& canvas, int x, int y, int w, int h,
                           const char* label, uint32_t bgRgb, uint32_t borderRgb,
                           uint32_t textRgb, const lgfx::IFont* font) {
    canvas.fillRoundRect(x, y, w, h, 10, bgRgb);
    canvas.drawRoundRect(x, y, w, h, 10, borderRgb);
    canvas.setFont(font);
    canvas.setTextSize(1.0f, 1.0f);
    int tw = canvas.textWidth(label);
    int maxW = max(16, w - 16);
    if (tw > maxW) {
        float sc = fmaxf(0.55f, (float)maxW / (float)tw);
        canvas.setTextSize(sc, sc);
    }
    canvas.setTextDatum(middle_center);
    canvas.setTextColor(textRgb);
    canvas.drawString(label, x + w / 2, y + h / 2);
    canvas.setTextSize(1.0f, 1.0f);
}

void UiManager::drawSlider(M5Canvas& canvas, int x, int y, int w, int h,
                           float value01, uint32_t fillRgb) {
    value01 = constrain(value01, 0.0f, 1.0f);
    canvas.fillRoundRect(x, y, w, h, h / 2, 0x2A2F3AU);
    int fw = max(h, (int)(w * value01));
    canvas.fillRoundRect(x, y, fw, h, h / 2, fillRgb);
    canvas.drawRoundRect(x, y, w, h, h / 2, 0x6C7A89U);
    int kx = x + (int)((w - h) * value01) + h / 2;
    canvas.fillCircle(kx, y + h / 2, h / 2 + 4, 0xFFFFFFU);
}

void UiManager::drawSceneClock(M5Canvas& canvas, const SystemTelemetry& tel) {
    if (!timeWifi || !settings) return;
    const int cw = canvas.width();
    const int ch = canvas.height();
    const float U = (float)cw / 640.0f; // 1.0 @ 640p, 1.5 @ 960p, 2.0 @ 1280p Native HD!
    uint16_t* fb = (uint16_t*)canvas.getBuffer();

    if (uiAlpha > 0.03f) {
        String dateStr = timeWifi->getFormattedDateJa();
        String timeStr = timeWifi->getFormattedTime(settings->use24Hour, settings->showSeconds);
        String cityLine = timeWifi->getCityLabel();

        RealWeatherData rw = timeWifi->getWeatherData();
        if (scene) {
            float dispTemp = rw.valid ? rw.temperatureC : scene->getEffectiveTempC();
            char wbuf[48];
            snprintf(wbuf, sizeof(wbuf), "  %s %.1f℃", weatherLabelJa(scene->getWeather()), dispTemp);
            cityLine += wbuf;
        }

        uint8_t txtVal = (uint8_t)(255.0f * uiAlpha);
        uint32_t fgCol = ((uint32_t)txtVal << 16) | ((uint32_t)txtVal << 8) | txtVal;
        uint32_t shCol = 0x0C1016U;
        int cx = cw / 2;

        // 1. Ultra-Crisp 8-bit Antialiased Date
        uint32_t tc0 = micros();
        int dateY = (int)(70 * U);
        if (!drawSmoothClockText(fb, cw, ch, CLOCK_SUB_FONT, g_dateCache, dateStr,
                                 cx, dateY, 0.57f * U, cw * 0.84f, uiAlpha,
                                 1.5f * U, 2.2f * U, 145)) {
            const lgfx::IFont* dateFont = (cw >= 960) ? (const lgfx::IFont*)&fonts::lgfxJapanGothicP_40
                                                      : (const lgfx::IFont*)&fonts::lgfxJapanGothicP_32;
            canvas.setFont(dateFont);
            canvas.setTextSize(1.0f, 1.0f);
            int baseDateW = max(1, (int)canvas.textWidth(dateStr));
            float dateScale = fminf((cw >= 960 ? 1.66f : 1.12f), (cw * 0.78f) / (float)baseDateW);
            canvas.setTextSize(dateScale, dateScale);
            canvas.setTextDatum(middle_center);
            canvas.setTextColor(shCol);
            canvas.drawString(dateStr, cx + (int)(2 * U), dateY + (int)(3 * U));
            canvas.setTextColor(fgCol);
            canvas.drawString(dateStr, cx, dateY);
        }
        uint32_t tc1 = micros();

        // 2. Ultra-High-Res Per-Glyph Cached Clock Time (ZERO per-second resampling spikes, single-pass composite!)
        int timeY = (int)(166 * U);
        if (!drawSmoothTimeCached(fb, cw, ch, timeStr,
                                  cx, timeY, 0.72f * U, cw * 0.90f, uiAlpha,
                                  2.8f * U, 3.8f * U, 155)) {
            canvas.setFont(&fonts::DejaVu72);
            canvas.setTextSize(1.0f, 1.0f);
            int baseTimeW = max(1, (int)canvas.textWidth(timeStr));
            float timeScale = fminf(2.26f * U, (cw * 0.88f) / (float)baseTimeW);
            canvas.setTextSize(timeScale, timeScale);
            canvas.setTextDatum(middle_center);
            canvas.setTextColor(shCol);
            canvas.drawString(timeStr, cx + (int)(3 * U), timeY + (int)(4 * U));
            canvas.setTextColor(fgCol);
            canvas.drawString(timeStr, cx, timeY);
        }
        uint32_t tc2 = micros();

        // 3. Ultra-Crisp Cached City + Real-Time Weather/Temp (NEVER re-rasterizes Flash font per frame!)
        int cityY = (int)(266 * U);
        if (!drawSmoothClockText(fb, cw, ch, CLOCK_SUB_FONT, g_cityCache, cityLine,
                                 cx, cityY, 0.48f * U, cw * 0.86f, uiAlpha,
                                 1.4f * U, 2.0f * U, 145)) {
            // Fast 1-line cached 4:4 fallback for any Japanese city/weather character missing from CLOCK_SUB_FONT!
            static uint8_t* s_cityPackBuf = nullptr;
            static size_t s_cityPackCap = 0;
            static String s_citySprText;
            static int s_cityPw = 0, s_cityPh = 0, s_cityW = 0, s_cityH = 0, s_cityOffX = 0, s_cityOffY = 0, s_citySprCw = 0;
            if (s_citySprText != cityLine || s_citySprCw != cw || !s_cityPackBuf) {
                const lgfx::IFont* cityFont = (cw >= 960) ? (const lgfx::IFont*)&fonts::lgfxJapanGothicP_36
                                                          : (const lgfx::IFont*)&fonts::lgfxJapanGothicP_24;
                canvas.setFont(cityFont);
                canvas.setTextSize(1.0f, 1.0f);
                int baseCityW = max(8, (int)canvas.textWidth(cityLine));
                float cityScale = fminf((cw >= 960 ? 1.24f : 1.08f), (cw * 0.80f) / (float)baseCityW);
                int sw = min(cw - 16, (int)ceilf(baseCityW * cityScale) + 16);
                int sh = (cw >= 960) ? 60 : 38;
                M5Canvas tmpSpr;
                tmpSpr.setColorDepth(8);
                if (tmpSpr.createSprite(sw, sh)) {
                    tmpSpr.fillSprite(0);
                    tmpSpr.setFont(cityFont);
                    tmpSpr.setTextSize(cityScale, cityScale);
                    tmpSpr.setTextDatum(middle_center);
                    tmpSpr.setTextColor(0xFFFFFFU);
                    tmpSpr.drawString(cityLine, sw / 2, sh / 2);
                    bakePacked44WithShadow((const uint8_t*)tmpSpr.getBuffer(), sw, sh,
                                           (int)(2 * U), (int)(2 * U), 145,
                                           s_cityPackBuf, s_cityPackCap,
                                           s_cityPw, s_cityPh, s_cityOffX, s_cityOffY);
                    s_cityW = sw; s_cityH = sh;
                    s_citySprText = cityLine;
                    s_citySprCw = cw;
                    tmpSpr.deleteSprite();
                }
            }
            if (s_cityPackBuf && s_cityPw > 0 && s_cityPh > 0) {
                int x0 = cx - s_cityW / 2 - s_cityOffX;
                int y0 = cityY - s_cityH / 2 - s_cityOffY;
                blitPacked44(fb, cw, ch, s_cityPackBuf, s_cityPw, s_cityPh,
                             x0, y0, rgb565(255, 255, 255), rgb565(8, 12, 18), uiAlpha);
            }
        }
        uint32_t tc3 = micros();
        profDateUs = tc1 - tc0;
        profTimeUs = tc2 - tc1;
        profCityUs = tc3 - tc2;

        // Fast segmented vector arc helper (zero slow M5GFX per-pixel drawArc!)
        auto drawFastArc = [&](float acx, float acy, float rad, float deg0, float deg1, uint16_t col565, float thick) {
            constexpr int SEGS = 7;
            float a0 = deg0 * 0.01745329f;
            float step = (deg1 - deg0) * 0.01745329f / (float)SEGS;
            float px0 = acx + cosf(a0) * rad, py0 = acy + sinf(a0) * rad;
            for (int k = 1; k <= SEGS; ++k) {
                float a1 = a0 + step * (float)k;
                float px1 = acx + cosf(a1) * rad, py1 = acy + sinf(a1) * rad;
                drawLineBlend(fb, cw, ch, px0, py0, px1, py1, col565, uiAlpha, thick);
                px0 = px1; py0 = py1;
            }
        };

        // 4. Clean Floating Top-Right Status Icons (Sleek Compact Battery with White Number ONLY — no % sign! + Snug Wi-Fi!)
        if (settings->showStatusBar) {
            String leftStr = "";
            if (timeWifi->isDebugTimeActive()) {
                leftStr += timeWifi->getDebugSpeed() > 0 ? "[24h早送り] " : "[時刻固定] ";
            }
            if (timeWifi->isBusy()) leftStr += "同期中 ";
            String numStr = (tel.batteryLevel >= 0) ? String(tel.batteryLevel) : "--";

            const lgfx::IFont* tagFont = (cw >= 1200) ? (const lgfx::IFont*)&fonts::lgfxJapanGothicP_24
                                       : ((cw >= 900) ? (const lgfx::IFont*)&fonts::lgfxJapanGothicP_16
                                                      : (const lgfx::IFont*)&fonts::lgfxJapanGothicP_12);
            const lgfx::IFont* batFont = (cw >= 960) ? (const lgfx::IFont*)&fonts::DejaVu18
                                                     : (const lgfx::IFont*)&fonts::DejaVu12;

            // Compact, sleek battery proportions (number ONLY, no '%' -> NOT stretched wide!)
            int bw = (int)(36 * U), bh = (int)(18 * U);
            int nubW = max(2, (int)(2.6f * U)), nubH = max(5, (int)(7.5f * U));
            int rightEdge = cw - (int)(11 * U);
            int bx = rightEdge - nubW - bw;
            int by = (int)(10 * U);
            int rad = max(3, (int)(3.4f * U));

            // Subtle dark shadow + high-contrast dark interior behind white digits
            canvas.drawRoundRect(bx + 1, by + 1, bw, bh, rad, 0x0A1018U);
            fillRectBlend(fb, cw, ch, bx + 1, by + 1, bw - 2, bh - 2, rgb565(16, 22, 32), (uint8_t)(195 * uiAlpha));

            int lv = constrain(tel.batteryLevel, 0, 100);
            // Rich deep tones so pure white digits inside battery always pop cleanly!
            uint16_t fill565 = tel.isCharging ? rgb565(3, 105, 161)
                             : (lv >= 50 ? rgb565(21, 128, 61) : (lv >= 20 ? rgb565(180, 83, 9) : rgb565(185, 28, 28)));
            int inset = max(2, (int)(2.0f * U));
            if (tel.batteryLevel >= 0) {
                int maxInnerW = max(1, bw - inset * 2);
                int innerW = max(2, (int)roundf(maxInnerW * (lv / 100.0f)));
                int innerH = max(2, bh - inset * 2);
                fillRectBlend(fb, cw, ch, bx + inset, by + inset, innerW, innerH, fill565, (uint8_t)(245 * uiAlpha));
            }
            // Crisp slim pure-white outline + positive terminal nub
            canvas.drawRoundRect(bx, by, bw, bh, rad, 0xFFFFFFU);
            fillRectBlend(fb, cw, ch, bx + bw, by + (bh - nubH) / 2, nubW, nubH, rgb565(255, 255, 255), (uint8_t)(250 * uiAlpha));

            // Pure bright WHITE battery number ONLY (no '%') centered inside the sleek battery!
            canvas.setFont(batFont);
            float numSc = (numStr.length() >= 3) ? 0.88f : 1.0f;
            canvas.setTextSize(numSc, numSc);
            canvas.setTextDatum(middle_center);
            canvas.setTextColor(0xFFFFFFU);
            canvas.drawString(numStr, bx + bw / 2, by + bh / 2 + 1);
            canvas.setTextSize(1.0f, 1.0f);

            // Snug spacing right beside the sleek battery!
            int curLeftX = bx - (int)(5 * U);
            if (tel.isCharging) {
                float lx = curLeftX - 3.5f * U, ly = by + 2.0f * U;
                uint16_t boltC = rgb565(56, 189, 248);
                drawLineBlend(fb, cw, ch, lx + 2.0f * U, ly, lx - 1.8f * U, ly + 6.5f * U, boltC, uiAlpha, fmaxf(1.2f, 1.5f * U));
                drawLineBlend(fb, cw, ch, lx - 1.8f * U, ly + 6.5f * U, lx + 2.2f * U, ly + 6.5f * U, boltC, uiAlpha, fmaxf(1.2f, 1.5f * U));
                drawLineBlend(fb, cw, ch, lx + 2.2f * U, ly + 6.5f * U, lx - 1.2f * U, ly + 13.5f * U, boltC, uiAlpha, fmaxf(1.2f, 1.5f * U));
                curLeftX -= (int)(9 * U);
            }

            // Floating Graphical Wi-Fi Status Icon (tucked snugly right beside battery, vertically centered!)
            WifiTaskState wst = timeWifi->getState();
            bool wifiOk = timeWifi->isWifiConnectedOk();
            bool hasSsid = settings->wifiSsid.length() > 0;
            uint16_t wifi565 = rgb565(203, 213, 225);
            if (wst == WIFI_SYNCING || wst == WIFI_SCANNING) wifi565 = rgb565(250, 204, 21);
            else if (wst == WIFI_DONE_ERR)                   wifi565 = rgb565(248, 113, 113);
            else if (wifiOk)                                 wifi565 = rgb565(74, 222, 128);
            else if (hasSsid)                                wifi565 = rgb565(56, 189, 248);

            // Exact optical vertical centering with battery ([by .. by+bh], center = by + bh*0.5)!
            float wx = (float)curLeftX - 7.5f * U;
            float wy = (float)by + (float)bh * 0.5f + 3.8f * U;
            uint16_t sh565 = rgb565(16, 22, 32);
            float wThick = fmaxf(1.4f, 1.8f * U);
            fillCircleBlend(fb, cw, ch, wx + 1.0f, wy + 1.0f, fmaxf(1.2f, 1.6f * U), sh565, 0.7f * uiAlpha);
            drawFastArc(wx + 1.0f, wy + 1.0f, 5.6f * U, 225.0f, 315.0f, sh565, wThick);
            drawFastArc(wx + 1.0f, wy + 1.0f, 10.2f * U, 225.0f, 315.0f, sh565, wThick);
            fillCircleBlend(fb, cw, ch, wx, wy, fmaxf(1.2f, 1.6f * U), wifi565, uiAlpha);
            drawFastArc(wx, wy, 5.6f * U, 225.0f, 315.0f, wifi565, wThick);
            drawFastArc(wx, wy, 10.2f * U, 225.0f, 315.0f, wifi565, wThick);
            if (!hasSsid && wst != WIFI_SCANNING) {
                drawLineBlend(fb, cw, ch, wx - 7.0f * U, wy - 9.0f * U, wx + 7.0f * U, wy + 1.0f * U, rgb565(203, 213, 225), uiAlpha, fmaxf(1.1f, 1.2f * U));
            }

            if (leftStr.length() > 0) {
                canvas.setFont(tagFont);
                canvas.setTextSize(1.0f, 1.0f);
                canvas.setTextDatum(middle_right);
                int tx = (int)wx - (int)(12 * U);
                int ty = by + bh / 2;
                canvas.setTextColor(0x101620U);
                canvas.drawString(leftStr, tx + 1, ty + 1);
                canvas.setTextColor(timeWifi->isDebugTimeActive() ? 0xFFD166U : 0xFFFFFFU);
                canvas.drawString(leftStr, tx, ty);
            }
        }

        // 5. Crisp Bottom-Right Circular Buttons: [Sound]  [Sync (時刻+天気)]  [Settings]
        uint8_t bgA = (uint8_t)(85 * uiAlpha);
        int r = (int)(18 * U);

        // Rightmost: Sleek Brushed Metallic Mechanical Settings Gear Icon (NOT flat white!)
        int sx = cw - (int)(32 * U), sy = ch - (int)(32 * U);
        fillCircleBlend(fb, cw, ch, (float)sx, (float)sy, (float)r, rgb565(10, 14, 22), (bgA + 25) / 255.0f);
        canvas.drawCircle(sx, sy, r, 0x94A3B8U);

        uint16_t gearShadow = rgb565( 26,  34,  48);
        uint16_t gearBody   = rgb565(172, 186, 204); // Brushed cool metallic silver-slate!
        uint16_t gearHi     = rgb565(214, 226, 240); // Crisp upper-left metallic bevel!
        uint16_t gearGroove = rgb565( 92, 108, 128); // Mechanical recessed collar ring!
        uint16_t gearBore   = rgb565( 20,  28,  40); // Deep hollow center shaft hole!

        // 8 crisp tapered mechanical gear teeth (metallic silver with subtle depth shadow!)
        for (int i = 0; i < 8; ++i) {
            float ang = i * 0.78539816f;
            float ca = cosf(ang), sa = sinf(ang);
            float txv = -sa, tyv = ca;
            float r0 = 6.4f * U, r1 = 10.8f * U;
            float w0 = 2.25f * U, w1 = 1.55f * U;
            float px[4] = {
                sx + ca * r0 - txv * w0, sx + ca * r0 + txv * w0,
                sx + ca * r1 + txv * w1, sx + ca * r1 - txv * w1
            };
            float py[4] = {
                sy + sa * r0 - tyv * w0, sy + sa * r0 + tyv * w0,
                sy + sa * r1 + tyv * w1, sy + sa * r1 - tyv * w1
            };
            float spx[4] = { px[0] + 1.0f, px[1] + 1.0f, px[2] + 1.0f, px[3] + 1.0f };
            float spy[4] = { py[0] + 1.0f, py[1] + 1.0f, py[2] + 1.0f, py[3] + 1.0f };
            fillPolygonBlend(fb, cw, ch, spx, spy, 4, gearShadow, 0.70f * uiAlpha);
            uint16_t tCol = (sa < -0.1f || ca < -0.1f) ? gearHi : gearBody;
            fillPolygonBlend(fb, cw, ch, px, py, 4, tCol, uiAlpha);
        }
        // Metallic gear wheel body + recessed inner mechanical ring + hollow center bore!
        fillCircleBlend(fb, cw, ch, sx + 1.0f, sy + 1.0f, 7.8f * U, gearShadow, 0.65f * uiAlpha);
        fillCircleBlend(fb, cw, ch, (float)sx, (float)sy, 7.8f * U, gearBody, uiAlpha);
        fillCircleBlend(fb, cw, ch, sx - 0.8f * U, sy - 0.8f * U, 6.2f * U, gearHi, 0.45f * uiAlpha);
        fillCircleBlend(fb, cw, ch, (float)sx, (float)sy, 5.2f * U, gearGroove, uiAlpha);
        fillCircleBlend(fb, cw, ch, (float)sx, (float)sy, 3.6f * U, gearBore, uiAlpha);

        // Immediately LEFT of Settings: Quick Sync Button (NTP Time + Real-time Weather!)
        int rx = cw - (int)(77 * U), ry = ch - (int)(32 * U);
        bool syncBusy = timeWifi->isBusy();
        bool syncOk   = timeWifi->isWifiConnectedOk();
        uint32_t syncCol = syncBusy ? 0xFACC15U : (syncOk ? 0x4ADE80U : 0x7DD3FCU);
        uint16_t sync565 = syncBusy ? rgb565(250, 204, 21) : (syncOk ? rgb565(74, 222, 128) : rgb565(125, 211, 252));
        fillCircleBlend(fb, cw, ch, (float)rx, (float)ry, (float)r, rgb565(10, 26, 20), bgA / 255.0f);
        canvas.drawCircle(rx, ry, r, syncCol);
        float spinDeg = syncBusy ? (float)((millis() / 4) % 360) : 0.0f;
        float sThick = fmaxf(1.6f, 2.1f * U);
        drawFastArc((float)rx, (float)ry, 8.1f * U, 20.0f + spinDeg, 165.0f + spinDeg, sync565, sThick);
        drawFastArc((float)rx, (float)ry, 8.1f * U, 200.0f + spinDeg, 345.0f + spinDeg, sync565, sThick);
        auto drawArrowTip = [&](float deg) {
            float radA = deg * 0.01745329f;
            float axp = rx + cosf(radA) * 8.1f * U;
            float ayp = ry + sinf(radA) * 8.1f * U;
            float txv = -sinf(radA), tyv = cosf(radA);
            float nxv = cosf(radA), nyv = sinf(radA);
            float px[3] = { axp + txv * 3.4f * U, axp - txv * 1.6f * U + nxv * 3.0f * U, axp - txv * 1.6f * U - nxv * 3.0f * U };
            float py[3] = { ayp + tyv * 3.4f * U, ayp - tyv * 1.6f * U + nyv * 3.0f * U, ayp - tyv * 1.6f * U - nyv * 3.0f * U };
            fillPolygonBlend(fb, cw, ch, px, py, 3, sync565, uiAlpha);
        };
        drawArrowTip(165.0f + spinDeg);
        drawArrowTip(345.0f + spinDeg);

        // Left of Sync: 1-tap Sound ON/OFF Speaker Button!
        int ax = cw - (int)(122 * U), ay = ch - (int)(32 * U);
        bool sndOn = settings->soundEnabled && settings->soundVolume > 0;
        uint32_t sndCol = sndOn ? 0x4ADE80U : 0x94A3B8U;
        uint16_t snd565 = sndOn ? rgb565(74, 222, 128) : rgb565(148, 163, 184);
        fillCircleBlend(fb, cw, ch, (float)ax, (float)ay, (float)r,
                        sndOn ? rgb565(10, 26, 20) : rgb565(20, 22, 28), bgA / 255.0f);
        canvas.drawCircle(ax, ay, r, sndCol);
        // Clean vector speaker cone
        fillRectBlend(fb, cw, ch, ax - (int)(8 * U), ay - (int)(3 * U), max(2, (int)(4 * U)), max(4, (int)(6 * U)), snd565, (uint8_t)(255 * uiAlpha));
        float spx[4] = { ax - 4.0f * U, ax + 2.0f * U, ax + 2.0f * U, ax - 4.0f * U };
        float spy[4] = { ay - 3.0f * U, ay - 8.0f * U, ay + 8.0f * U, ay + 3.0f * U };
        fillPolygonBlend(fb, cw, ch, spx, spy, 4, snd565, uiAlpha);
        if (sndOn) {
            drawFastArc(ax + 2.0f * U, (float)ay, 4.6f * U, -45.0f, 45.0f, snd565, fmaxf(1.3f, 1.6f * U));
            drawFastArc(ax + 2.0f * U, (float)ay, 8.1f * U, -45.0f, 45.0f, snd565, fmaxf(1.3f, 1.6f * U));
        } else {
            drawLineBlend(fb, cw, ch, ax + 4.0f * U, ay - 4.0f * U, ax + 10.0f * U, ay + 4.0f * U, snd565, uiAlpha, fmaxf(1.3f, 1.6f * U));
            drawLineBlend(fb, cw, ch, ax + 10.0f * U, ay - 4.0f * U, ax + 4.0f * U, ay + 4.0f * U, snd565, uiAlpha, fmaxf(1.3f, 1.6f * U));
        }
        profHudUs = micros() - tc3;
    }

    if (toastTimer > 0.0f) {
        const lgfx::IFont* toastFont = (cw >= 1200) ? (const lgfx::IFont*)&fonts::lgfxJapanGothicP_24
                                     : ((cw >= 900) ? (const lgfx::IFont*)&fonts::lgfxJapanGothicP_20
                                                    : (const lgfx::IFont*)&fonts::lgfxJapanGothicP_16);
        canvas.setFont(toastFont);
        canvas.setTextSize(1);
        int tw = canvas.textWidth(toastMsg);
        int pw = max((int)(140 * U), tw + (int)(28 * U));
        int ph = (int)(28 * U);
        int px = (cw - pw) / 2;
        int py = ch - (int)(54 * U);
        fillRectBlend(fb, cw, ch, px, py, pw, ph, rgb565(15, 23, 42), 220);
        canvas.drawRoundRect(px, py, pw, ph, (int)(7 * U), 0x38BDF8U);
        canvas.setTextDatum(middle_center);
        canvas.setTextColor(0xFFFFFFU);
        canvas.drawString(toastMsg, cw / 2, py + ph / 2);
    }
}

void UiManager::draw(M5Canvas& canvas, const SystemTelemetry& tel) {
    if (modalMode == UI_NONE) {
        if (uiAlpha > 0.03f) {
            drawClockOverlay(canvas, tel);
            drawCornerButtons(canvas);
        }
    } else {
        // Backdrop is already filled cleanly with 0x0C1018U by renderAndSubmitHdModal — zero 921,600-px CPU blend overhead!
        if (modalMode == UI_SETTINGS)      drawSettingsModal(canvas, tel);
        else if (modalMode == UI_DEBUG)    drawDebugModal(canvas, tel);
        else if (modalMode == UI_KEYBOARD) drawKeyboardModal(canvas);
    }

    if (toastTimer > 0.0f) {
        drawToast(canvas);
    }
}

void UiManager::drawClockOverlay(M5Canvas& canvas, const SystemTelemetry& tel) {
    (void)canvas; (void)tel;
}

void UiManager::drawCornerButtons(M5Canvas& canvas) {
    (void)canvas;
}

void UiManager::drawDebugModal(M5Canvas& canvas, const SystemTelemetry& tel) {
    const int ox = 28, oy = 18, ow = SCREEN_W - 56, oh = SCREEN_H - 36;
    canvas.fillRoundRect(ox, oy, ow, oh, 20, 0x11151DU);
    canvas.drawRoundRect(ox, oy, ow, oh, 20, 0x38BDF8U);

    // Top Header Bar (Clear title + live status pill + action buttons)
    drawFitString(canvas, "デバッグメニュー", ox + 24, oy + 28, 240,
                  &fonts::lgfxJapanGothicP_28, middle_left, 0xF8FAFCU);
    char infoBuf[120];
    snprintf(infoBuf, sizeof(infoBuf), "FPS %.1f/%d  |  %s  |  %s  |  雪%d%%  |  Ent %d",
             tel.fps, tel.targetFps,
             scene ? seasonLabelJa(scene->getActiveSeason()) : "-",
             scene ? weatherLabelJa(scene->getWeather()) : "-",
             scene ? (int)roundf(scene->getSnowLevel() * 100.0f) : 0,
             scene ? scene->getTotalEntityCount() : 0);
    canvas.fillRoundRect(ox + 256, oy + 12, 408, 36, 10, 0x1A2232U);
    canvas.drawRoundRect(ox + 256, oy + 12, 408, 36, 10, 0x2F3F5AU);
    drawFitString(canvas, infoBuf, ox + 460, oy + 30, 388,
                  &fonts::lgfxJapanGothicP_16, middle_center, 0x93C5FDU);

    drawButton(canvas, ox + ow - 548, oy + 10, 122, 42,
               "全クリア", 0x7F1D1DU, 0xF87171U, 0xFFFFFFU, &fonts::lgfxJapanGothicP_20);
    drawButton(canvas, ox + ow - 418, oy + 10, 134, 42,
               "通常に戻す", 0x15803DU, 0x4ADE80U, 0xFFFFFFU, &fonts::lgfxJapanGothicP_20);
    drawButton(canvas, ox + ow - 276, oy + 10, 148, 42,
               debugKeepOpen ? "連続: ON" : "連続: OFF",
               debugKeepOpen ? 0x0284C7U : 0x263042U, 0x7DD3FCU, 0xFFFFFFU, &fonts::lgfxJapanGothicP_20);
    drawButton(canvas, ox + ow - 120, oy + 10, 100, 42,
               "閉じる", 0xF1F5F9U, 0xCBD5E1U, 0x1E293BU, &fonts::lgfxJapanGothicP_20);

    // Clean 4-Tab Category Switcher Bar
    static const char* TAB_LABELS[4] = { "1. 天気・時間・空", "2. 家族・クリスマス・レア", "3. 動物・鳥・虫", "4. サウンド・状態" };
    static const uint32_t TAB_ACC[4] = { 0x0284C7U, 0xDC2626U, 0x059669U, 0x7C3AEDU };
    int tabY = oy + 62, tabH = 48;
    int tabW = (ow - 48 - 3 * 12) / 4;
    for (int t = 0; t < 4; ++t) {
        int tx = ox + 24 + t * (tabW + 12);
        bool sel = (debugPage == (uint8_t)t);
        canvas.fillRoundRect(tx, tabY, tabW, tabH, 12, sel ? TAB_ACC[t] : 0x1A2130U);
        canvas.drawRoundRect(tx, tabY, tabW, tabH, 12, sel ? 0xFFFFFFU : 0x334155U);
        drawFitString(canvas, TAB_LABELS[t], tx + tabW / 2, tabY + tabH / 2, tabW - 18,
                      &fonts::lgfxJapanGothicP_20, middle_center, sel ? 0xFFFFFFU : 0x94A3B8U);
    }

    auto drawSectionTitle = [&](const char* title, int x, int y, uint32_t col) {
        canvas.fillRoundRect(x, y + 4, 6, 20, 3, col);
        drawFitString(canvas, title, x + 16, y + 14, 420,
                      &fonts::lgfxJapanGothicP_20, middle_left, 0xE2E8F0U);
    };

    auto drawDbgTile = [&](int x, int y, int w, int h, const char* label, uint32_t acc, bool active = false) {
        uint32_t bg  = active ? 0x1E3A5FU : 0x1A2232U;
        uint32_t brd = active ? 0x7DD3FCU : 0x334155U;
        canvas.fillRoundRect(x, y, w, h, 12, bg);
        canvas.fillRoundRect(x, y, 8, h, 4, acc);
        canvas.drawRoundRect(x, y, w, h, 12, brd);
        drawFitString(canvas, label, x + w / 2 + 4, y + h / 2, w - 20,
                      &fonts::lgfxJapanGothicP_20, middle_center, 0xF8FAFCU);
    };

    const int cx = ox + 24;
    const int cw = ow - 48;
    const int bodyY = oy + 122;

    if (debugPage == 0) {
        // === TAB 1: 天気・時間・空 ===
        drawSectionTitle("時間帯プレビュー", cx, bodyY, 0xF59E0BU);
        static const char* TIME_L[8] = { "未明 4:30", "朝焼 5:45", "昼 12:00", "夕焼 17:30", "薄暮 18:30", "深夜 23:00", "24h早送り", "実時刻" };
        int tw = (cw - 7 * 8) / 8;
        for (int i = 0; i < 8; ++i) {
            bool ffOn = (i == 6 && timeWifi->isDebugTimeActive() && timeWifi->getDebugSpeed() > 0.0f);
            drawButton(canvas, cx + i * (tw + 8), bodyY + 32, tw, 46, TIME_L[i],
                       ffOn ? 0xC2410CU : 0x1E293BU, ffOn ? 0xFDBA74U : 0x475569U, 0xFFFFFFU, &fonts::lgfxJapanGothicP_16);
        }

        int s2Y = bodyY + 90;
        drawSectionTitle("季節・積雪コントロール", cx, s2Y, 0xC084FCU);
        static const char* SEAS_L[7] = { "季節: 自動", "春 (桜)", "夏 (新緑)", "秋 (紅葉)", "冬 (雪)", "積雪 0%", "積雪 MAX" };
        int sw = (cw - 6 * 10) / 7;
        for (int i = 0; i < 7; ++i) {
            bool act = (i < 5 && settings->seasonOverride == i);
            drawButton(canvas, cx + i * (sw + 10), s2Y + 32, sw, 46, SEAS_L[i],
                       act ? 0x6D28D9U : 0x1E293BU, act ? 0xDDD6FEU : 0x475569U, 0xFFFFFFU, &fonts::lgfxJapanGothicP_20);
        }

        int s3Y = bodyY + 182;
        drawSectionTitle("天気の切替 (現在選択中は青枠)", cx, s3Y, 0x38BDF8U);
        int ww = (cw - 4 * 12) / 5, wh = 56;
        for (int i = 0; i < 10; ++i) {
            int r = i / 5, c = i % 5;
            bool act = (scene && (int)scene->getWeather() == i);
            drawDbgTile(cx + c * (ww + 12), s3Y + 34 + r * (wh + 10), ww, wh, DBG_WEATHER[i].label, DBG_WEATHER[i].accentRgb, act);
        }

        int s4Y = bodyY + 356;
        drawSectionTitle("空・気象イベント", cx, s4Y, 0x34D399U);
        for (int i = 0; i < 10; ++i) {
            int r = i / 5, c = i % 5;
            drawDbgTile(cx + c * (ww + 12), s4Y + 34 + r * (wh + 10), ww, wh, DBG_SKY[i].label, DBG_SKY[i].accentRgb, false);
        }
    } else if (debugPage == 1) {
        // === TAB 2: 家族・四季イベント・レア ===
        drawSectionTitle("家族・ペット・車・家のイベント", cx, bodyY, 0x38BDF8U);
        int fw = (cw - 4 * 12) / 5, fh = 60;
        for (int i = 0; i < 10; ++i) {
            int r = i / 5, c = i % 5;
            drawDbgTile(cx + c * (fw + 12), bodyY + 32 + r * (fh + 8), fw, fh, DBG_FAMILY[i].label, DBG_FAMILY[i].accentRgb, false);
        }

        int s2Y = bodyY + 174;
        drawSectionTitle("四季イベント・ヘリ着陸・飛行船・空飛ぶ魔女・UFO・サンタ", cx, s2Y, 0xF472B6U);
        int rw4 = (cw - 3 * 12) / 4, rh4 = 64;
        for (int i = 0; i < 16; ++i) {
            int r = i / 4, c = i % 4;
            bool festHi = (i <= 7);
            drawDbgTile(cx + c * (rw4 + 12), s2Y + 32 + r * (rh4 + 10), rw4, rh4, DBG_RARE[i].label, DBG_RARE[i].accentRgb, festHi);
        }
    } else if (debugPage == 2) {
        // === TAB 3: 動物・鳥・虫 ===
        drawSectionTitle("動物・鳥・フクロウ", cx, bodyY, 0xFB923CU);
        int aw = (cw - 4 * 12) / 5, ah = 68;
        for (int i = 0; i < 15; ++i) {
            int r = i / 5, c = i % 5;
            drawDbgTile(cx + c * (aw + 12), bodyY + 36 + r * (ah + 12), aw, ah, DBG_ANIMALS[i].label, DBG_ANIMALS[i].accentRgb, false);
        }

        int s2Y = bodyY + 292;
        drawSectionTitle("季節の虫", cx, s2Y, 0xA3E635U);
        int iw = (cw - 3 * 14) / 4, ih = 68;
        for (int i = 0; i < 8; ++i) {
            int r = i / 4, c = i % 4;
            drawDbgTile(cx + c * (iw + 14), s2Y + 36 + r * (ih + 12), iw, ih, DBG_INSECTS[i].label, DBG_INSECTS[i].accentRgb, false);
        }
    } else {
        // === TAB 4: サウンド・システム状態 ===
        drawSectionTitle("効果音・自然音テスト (1タップ個別確認)", cx, bodyY, 0xC084FCU);
        int sw = (cw - 3 * 12) / 4, sh = 62;
        for (int i = 0; i < 12; ++i) {
            int r = i / 4, c = i % 4;
            drawDbgTile(cx + c * (sw + 12), bodyY + 34 + r * (sh + 10), sw, sh, DBG_SOUNDS[i].label, DBG_SOUNDS[i].accentRgb, false);
        }

        int s2Y = bodyY + 254;
        drawSectionTitle("システム診断モニタ", cx, s2Y, 0x38BDF8U);
        canvas.fillRoundRect(cx, s2Y + 34, cw, 224, 14, 0x181E2BU);
        canvas.drawRoundRect(cx, s2Y + 34, cw, 224, 14, 0x2A3548U);
        int rw = 0, rh = 0;
        getResolutionDims(settings->resolutionMode, rw, rh);
        char l1[128], l2[128], l3[128], l4[128];
        snprintf(l1, sizeof(l1), "描画性能: %.1f / %d FPS   |   解像度: %d x %d (%s)", tel.fps, tel.targetFps, rw, rh, resolutionLabelJa(settings->resolutionMode));
        snprintf(l2, sizeof(l2), "環境: 季節=%s   天気=%s   積雪=%d%%   オブジェクト数=%d",
                 scene ? seasonLabelJa(scene->getActiveSeason()) : "-",
                 scene ? weatherLabelJa(scene->getWeather()) : "-",
                 scene ? (int)roundf(scene->getSnowLevel() * 100.0f) : 0,
                 scene ? scene->getTotalEntityCount() : 0);
        snprintf(l3, sizeof(l3), "設定永続化: 音量=%u%% (%s)   通常輝度=%u   夜間輝度=%u",
                 (unsigned)settings->soundVolume, settings->soundEnabled ? "ON" : "OFF",
                 (unsigned)settings->brightness, (unsigned)settings->nightBrightness);
        snprintf(l4, sizeof(l4), "電源・メモリ: 電池=%d%% (%dmV)   PSRAM=%.1fMB   Heap=%uKB",
                 tel.batteryLevel, tel.batteryVoltageMv, (float)tel.freePsramKb / 1024.0f, (unsigned)tel.freeHeapKb);
        drawFitString(canvas, l1, cx + 24, s2Y + 76,  cw - 48, &fonts::lgfxJapanGothicP_20, middle_left, 0x38BDF8U);
        drawFitString(canvas, l2, cx + 24, s2Y + 124, cw - 48, &fonts::lgfxJapanGothicP_20, middle_left, 0x4ADE80U);
        drawFitString(canvas, l3, cx + 24, s2Y + 172, cw - 48, &fonts::lgfxJapanGothicP_20, middle_left, 0xFBBF24U);
        drawFitString(canvas, l4, cx + 24, s2Y + 220, cw - 48, &fonts::lgfxJapanGothicP_20, middle_left, 0xCBD5E1U);
    }
}

// =========================================================================
// REFINED TABLET-CLASS VECTOR ICON & MODERN CARD WIDGETS
// =========================================================================
enum UiIconKind : uint8_t {
    ICON_CLOCK = 0, ICON_WEATHER, ICON_SUN, ICON_SPEAKER, ICON_WIFI,
    ICON_DEBUG, ICON_GLOBE, ICON_DISPLAY, ICON_SYNC, ICON_BATTERY, ICON_SENSOR
};

static void drawVectorIcon(M5Canvas& canvas, int cx, int cy, UiIconKind kind, uint32_t col) {
    switch (kind) {
        case ICON_CLOCK:
            canvas.drawCircle(cx, cy, 11, col);
            canvas.drawCircle(cx, cy, 10, col);
            canvas.drawWideLine(cx, cy, cx, cy - 6, 2.0f, col);
            canvas.drawWideLine(cx, cy, cx + 5, cy + 2, 2.0f, col);
            canvas.fillCircle(cx, cy, 2, col);
            break;
        case ICON_WEATHER:
            // Crisp Sun peeking behind a soft cloud
            canvas.fillCircle(cx + 4, cy - 4, 5, 0xFACC15U);
            canvas.fillCircle(cx - 4, cy + 2, 5, col);
            canvas.fillCircle(cx + 2, cy + 1, 6, col);
            canvas.fillRoundRect(cx - 9, cy + 2, 18, 6, 3, col);
            break;
        case ICON_SUN:
            canvas.fillCircle(cx, cy, 5, col);
            for (int i = 0; i < 8; ++i) {
                float a = i * 3.14159265f / 4.0f;
                canvas.drawWideLine(cx + (int)(cosf(a) * 7.5f), cy + (int)(sinf(a) * 7.5f),
                                    cx + (int)(cosf(a) * 11.0f), cy + (int)(sinf(a) * 11.0f), 1.8f, col);
            }
            break;
        case ICON_SPEAKER:
            canvas.fillRect(cx - 10, cy - 3, 5, 6, col);
            canvas.fillTriangle(cx - 5, cy - 3, cx + 2, cy - 8, cx + 2, cy + 8, col);
            canvas.fillTriangle(cx - 5, cy - 3, cx - 5, cy + 3, cx + 2, cy + 8, col);
            canvas.drawArc(cx + 2, cy, 4, 5, 315, 45, col);
            canvas.drawArc(cx + 2, cy, 8, 9, 315, 45, col);
            break;
        case ICON_WIFI:
            canvas.fillCircle(cx, cy + 7, 2, col);
            canvas.drawArc(cx, cy + 7, 6, 8, 225, 315, col);
            canvas.drawArc(cx, cy + 7, 12, 14, 225, 315, col);
            break;
        case ICON_DEBUG:
            // Clean terminal / tools icon
            canvas.drawRoundRect(cx - 11, cy - 9, 22, 18, 4, col);
            canvas.drawWideLine(cx - 6, cy - 3, cx - 2, cy + 1, 2.0f, col);
            canvas.drawWideLine(cx - 2, cy + 1, cx - 6, cy + 5, 2.0f, col);
            canvas.drawWideLine(cx + 1, cy + 4, cx + 7, cy + 4, 2.0f, col);
            break;
        case ICON_GLOBE:
            canvas.drawCircle(cx, cy, 10, col);
            canvas.drawFastHLine(cx - 9, cy, 19, col);
            canvas.drawFastVLine(cx, cy - 9, 19, col);
            canvas.drawEllipse(cx, cy, 5, 10, col);
            break;
        case ICON_DISPLAY:
            canvas.drawRoundRect(cx - 11, cy - 8, 22, 14, 3, col);
            canvas.drawFastHLine(cx - 5, cy + 9, 11, col);
            canvas.drawFastVLine(cx, cy + 6, 3, col);
            break;
        case ICON_SYNC:
            canvas.drawArc(cx, cy, 7, 9, 25, 165, col);
            canvas.drawArc(cx, cy, 7, 9, 205, 345, col);
            break;
        case ICON_BATTERY:
            canvas.drawRoundRect(cx - 11, cy - 6, 20, 12, 2, col);
            canvas.fillRect(cx + 9, cy - 3, 3, 6, col);
            canvas.fillRect(cx - 8, cy - 3, 10, 6, 0x4ADE80U);
            break;
        case ICON_SENSOR:
            canvas.drawCircle(cx, cy, 4, col);
            canvas.drawCircle(cx, cy, 9, col);
            break;
    }
}

static void drawSettingCard(M5Canvas& canvas, int x, int y, int w, int h,
                            const char* title, UiIconKind icon, uint32_t accent = 0x38BDF8U) {
    canvas.fillRoundRect(x, y, w, h, 14, 0x181E2BU);
    canvas.drawRoundRect(x, y, w, h, 14, 0x2A3548U);
    drawVectorIcon(canvas, x + 26, y + 24, icon, accent);
    drawFitString(canvas, title, x + 48, y + 24, w - 64,
                  &fonts::lgfxJapanGothicP_20, middle_left, 0xE2E8F0U);
    canvas.drawFastHLine(x + 16, y + 46, w - 32, 0x252F40U);
}

static void drawToggleSwitch(M5Canvas& canvas, int x, int y, bool isOn) {
    // Sleek 56x30 pill toggle switch
    uint32_t trackBg = isOn ? 0x22C55EU : 0x334155U;
    uint32_t trackBr = isOn ? 0x4ADE80U : 0x475569U;
    canvas.fillRoundRect(x, y, 56, 30, 15, trackBg);
    canvas.drawRoundRect(x, y, 56, 30, 15, trackBr);
    int kx = isOn ? (x + 41) : (x + 15);
    canvas.fillCircle(kx, y + 15, 11, 0xFFFFFFU);
}

static void drawToggleTile(M5Canvas& canvas, int x, int y, int w, int h,
                           const char* label, const char* sub, bool isOn) {
    canvas.fillRoundRect(x, y, w, h, 10, 0x121722U);
    canvas.drawRoundRect(x, y, w, h, 10, isOn ? 0x284B3AU : 0x242E3FU);
    int textMaxW = w - 84;
    if (sub && sub[0]) {
        drawFitString(canvas, label, x + 16, y + h / 2 - 10, textMaxW, &fonts::lgfxJapanGothicP_20, middle_left, 0xF1F5F9U);
        drawFitString(canvas, sub,   x + 16, y + h / 2 + 12, textMaxW, &fonts::lgfxJapanGothicP_16, middle_left, 0x94A3B8U);
    } else {
        drawFitString(canvas, label, x + 16, y + h / 2, textMaxW, &fonts::lgfxJapanGothicP_20, middle_left, 0xF1F5F9U);
    }
    drawToggleSwitch(canvas, x + w - 68, y + (h - 30) / 2, isOn);
}

static void drawSegmentedControl(M5Canvas& canvas, int x, int y, int w, int h,
                                 const char* const* labels, int count, int selIdx, uint32_t accentBg) {
    canvas.fillRoundRect(x, y, w, h, 12, 0x0F141EU);
    canvas.drawRoundRect(x, y, w, h, 12, 0x283244U);
    int pad = 4;
    int segW = (w - pad * 2) / count;
    for (int i = 0; i < count; ++i) {
        int sx = x + pad + i * segW;
        int sw = (i == count - 1) ? (x + w - pad - sx) : (segW - 2);
        bool sel = (i == selIdx);
        if (sel) {
            canvas.fillRoundRect(sx, y + pad, sw, h - pad * 2, 9, accentBg);
        }
        drawFitString(canvas, labels[i], sx + sw / 2, y + h / 2, sw - 10,
                      &fonts::lgfxJapanGothicP_20, middle_center, sel ? 0xFFFFFFU : 0x94A3B8U);
    }
}

void UiManager::drawSettingsModal(M5Canvas& canvas, const SystemTelemetry& tel) {
    const int ox = 44, oy = 28, ow = SCREEN_W - 88, oh = SCREEN_H - 56;
    // Outer refined dark glass container
    canvas.fillRoundRect(ox, oy, ow, oh, 20, 0x11151DU);
    canvas.drawRoundRect(ox, oy, ow, oh, 20, 0x334155U);

    // Left Navigation Rail (Icon + Clear Label)
    const int navX = ox + 16, navY = oy + 16, navW = 244, navH = oh - 32;
    canvas.fillRoundRect(navX, navY, navW, navH, 16, 0x161C27U);
    canvas.drawRoundRect(navX, navY, navW, navH, 16, 0x263042U);

    drawFitString(canvas, "設定", navX + 22, navY + 28, navW - 44, &fonts::lgfxJapanGothicP_28, middle_left, 0xF8FAFCU);
    drawFitString(canvas, "Nature Clock", navX + 94, navY + 32, navW - 108, &fonts::lgfxJapanGothicP_16, middle_left, 0x64748BU);
    canvas.drawFastHLine(navX + 16, navY + 56, navW - 32, 0x263042U);

    static const char* NAV_LABELS[5] = { "時計・表示", "季節・天気", "輝度・音量", "Wi-Fi接続", "デバッグ・情報" };
    static const UiIconKind NAV_ICONS[5] = { ICON_CLOCK, ICON_WEATHER, ICON_SUN, ICON_WIFI, ICON_DEBUG };
    static const uint32_t NAV_ACCENTS[5] = { 0x38BDF8U, 0x4ADE80U, 0xF59E0BU, 0x60A5FAU, 0xC084FCU };

    for (int i = 0; i < 5; ++i) {
        int iy = navY + 72 + i * 74;
        bool active = (settingsTab == (SettingsTab)i);
        if (active) {
            canvas.fillRoundRect(navX + 10, iy, navW - 20, 62, 12, 0x232D40U);
            canvas.fillRoundRect(navX + 10, iy + 12, 5, 38, 2, NAV_ACCENTS[i]);
            canvas.drawRoundRect(navX + 10, iy, navW - 20, 62, 12, 0x3B4D6BU);
        }
        drawVectorIcon(canvas, navX + 38, iy + 31, NAV_ICONS[i], active ? NAV_ACCENTS[i] : 0x7C8BA1U);
        drawFitString(canvas, NAV_LABELS[i], navX + 64, iy + 31, navW - 82,
                      &fonts::lgfxJapanGothicP_20, middle_left, active ? 0xFFFFFFU : 0x94A3B8U);
    }

    // Bottom Save & Close button in Left Rail
    drawButton(canvas, navX + 14, navY + navH - 68, navW - 28, 54,
               "保存して閉じる", 0x15803DU, 0x4ADE80U, 0xFFFFFFU, &fonts::lgfxJapanGothicP_20);

    // Right Content Area
    const int cx = navX + navW + 20;
    const int cy = oy + 18;
    const int cw = (ox + ow - 18) - cx;
    const int ch = oh - 36;

    if (settingsTab == TAB_CLOCK)        drawSettingsClockTab(canvas, cx, cy, cw, ch);
    else if (settingsTab == TAB_WEATHER) drawSettingsWeatherTab(canvas, cx, cy, cw, ch);
    else if (settingsTab == TAB_POWER)   drawSettingsPowerTab(canvas, cx, cy, cw, ch, tel);
    else if (settingsTab == TAB_WIFI)    drawSettingsWifiTab(canvas, cx, cy, cw, ch);
    else                                 drawSettingsDebugTab(canvas, cx, cy, cw, ch, tel);
}

void UiManager::drawSettingsClockTab(M5Canvas& canvas, int ox, int oy, int ow, int oh) {
    (void)oh;
    // Card 1: Timezone & City
    drawSettingCard(canvas, ox, oy, ow, 200, "都市・タイムゾーン", ICON_GLOBE, 0x38BDF8U);
    int tzW = (ow - 48) / 3, tzH = 60;
    for (int i = 0; i < TIMEZONE_COUNT; ++i) {
        int r = i / 3, c = i % 3;
        int x = ox + 16 + c * (tzW + 8);
        int y = oy + 58 + r * (tzH + 10);
        bool sel = (settings->timezoneIdx == i);
        drawButton(canvas, x, y, tzW, tzH, TIMEZONES[i].labelJa,
                   sel ? 0x1D4ED8U : 0x121722U, sel ? 0x60A5FAU : 0x263144U,
                   sel ? 0xFFFFFFU : 0xCBD5E1U, &fonts::lgfxJapanGothicP_20);
    }

    // Card 2: Clean Toggle Switches (2x2)
    int y2 = oy + 216;
    drawSettingCard(canvas, ox, y2, ow, 220, "表示オプション", ICON_DISPLAY, 0x60A5FAU);
    int tileW = (ow - 44) / 2, tileH = 70;
    drawToggleTile(canvas, ox + 16,             y2 + 58, tileW, tileH, "24時間表示",       settings->use24Hour ? "00:00 - 23:59" : "AM / PM 12時間", settings->use24Hour);
    drawToggleTile(canvas, ox + 28 + tileW,     y2 + 58, tileW, tileH, "秒を表示",         "デジタル時計に秒を追加",                            settings->showSeconds);
    drawToggleTile(canvas, ox + 16,             y2 + 138, tileW, tileH, "ステータスバー",   "右上のWi-Fi・電池表示",                             settings->showStatusBar);
    drawToggleTile(canvas, ox + 28 + tileW,     y2 + 138, tileW, tileH, "画面を180°回転",  "USB端子の向きに合わせて反転",                       settings->flipRotation);

    // Card 3: Resolution Segmented Bar
    int y3 = oy + 452;
    drawSettingCard(canvas, ox, y3, ow, 170, "描画解像度 (画質と滑らかさ)", ICON_DISPLAY, 0x4ADE80U);
    static const char* RES_LABELS[3] = { "軽量 640p (最速)", "高画質 1024p (推奨)", "最高 1280p" };
    drawSegmentedControl(canvas, ox + 16, y3 + 60, ow - 32, 60, RES_LABELS, 3, settings->resolutionMode, 0x15803DU);
    drawFitString(canvas, "※時計画面をタップすると時計表示のON/OFFを切り替えられます",
                  ox + 20, y3 + 144, ow - 40, &fonts::lgfxJapanGothicP_16, middle_left, 0x94A3B8U);
}

void UiManager::drawSettingsWeatherTab(M5Canvas& canvas, int ox, int oy, int ow, int oh) {
    (void)oh;
    // Card 1: Four Seasons Segmented Bar
    drawSettingCard(canvas, ox, oy, ow, 146, "季節の演出 (四季)", ICON_WEATHER, 0xF472B6U);
    static const char* SEAS_OPTS[5] = { "自動 (日付)", "春 (桜)", "夏 (新緑)", "秋 (紅葉)", "冬 (雪)" };
    drawSegmentedControl(canvas, ox + 16, oy + 62, ow - 32, 62, SEAS_OPTS, 5, settings->seasonOverride, 0x7C3AEDU);

    // Card 2: Real-time Weather & Auto Sync
    int y2 = oy + 162;
    drawSettingCard(canvas, ox, y2, ow, 250, "リアルタイム天気・自動同期", ICON_SYNC, 0x38BDF8U);
    int halfW = (ow - 44) / 2;
    drawToggleTile(canvas, ox + 16, y2 + 58, halfW, 72, "天気の自動反映", "現実の天気・気温・風速を連動", settings->realWeatherEnabled);

    static const char* LOC_OPTS[2] = { "現在地 (自動)", "選択都市固定" };
    drawFitString(canvas, "位置情報の取得先", ox + 28 + halfW, y2 + 70, halfW, &fonts::lgfxJapanGothicP_16, middle_left, 0x94A3B8U);
    drawSegmentedControl(canvas, ox + 28 + halfW, y2 + 86, halfW, 44, LOC_OPTS, 2, settings->useAutoLocation ? 0 : 1, 0x15803DU);

    static const char* WINT_OPTS[3] = { "15分毎", "30分毎", "60分毎" };
    int wIntIdx = (settings->weatherIntervalMin == 15) ? 0 : (settings->weatherIntervalMin == 30 ? 1 : 2);
    drawFitString(canvas, "天気の更新間隔", ox + 16, y2 + 154, halfW, &fonts::lgfxJapanGothicP_16, middle_left, 0x94A3B8U);
    drawSegmentedControl(canvas, ox + 16, y2 + 172, halfW, 56, WINT_OPTS, 3, wIntIdx, 0x0284C7U);

    static const char* NTP_OPTS[4] = { "OFF", "6時間", "12時間", "24時間" };
    int ntpIdx = !settings->autoNtpSync ? 0 : (settings->ntpIntervalHours == 6 ? 1 : (settings->ntpIntervalHours == 12 ? 2 : 3));
    drawFitString(canvas, "時刻(NTP)の自動同期", ox + 28 + halfW, y2 + 154, halfW, &fonts::lgfxJapanGothicP_16, middle_left, 0x94A3B8U);
    drawSegmentedControl(canvas, ox + 28 + halfW, y2 + 172, halfW, 56, NTP_OPTS, 4, ntpIdx, 0x15803DU);

    // Card 3: Live Status & Manual Sync Actions
    int y3 = oy + 428;
    drawSettingCard(canvas, ox, y3, ow, 194, "現在の取得状況・今すぐ同期", ICON_GLOBE, 0x4ADE80U);
    RealWeatherData rw = timeWifi->getWeatherData();
    if (rw.valid) {
        char winfo[112];
        snprintf(winfo, sizeof(winfo), "取得済: %s  /  %s  %.1f℃  (風 %.0fkm/h)   |   最終NTP: %s",
                 rw.locationName.c_str(), weatherLabelJa(rw.weather), rw.temperatureC, rw.windSpeedKmh,
                 timeWifi->getLastSyncString().c_str());
        drawFitString(canvas, winfo, ox + 20, y3 + 74, ow - 40, &fonts::lgfxJapanGothicP_20, middle_left, 0x4ADE80U);
    } else {
        drawFitString(canvas, "天気未取得 (Wi-Fi接続後に自動取得されます)   |   最終NTP: " + timeWifi->getLastSyncString(),
                      ox + 20, y3 + 74, ow - 40, &fonts::lgfxJapanGothicP_16, middle_left, 0x94A3B8U);
    }
    bool busy = timeWifi && timeWifi->isBusy();
    drawButton(canvas, ox + 16, y3 + 114, halfW, 60,
               busy ? "同期中... しばらくお待ちください" : "今すぐ時刻を同期 (NTP)",
               busy ? 0x334155U : 0x15803DU, 0x4ADE80U, 0xFFFFFFU, &fonts::lgfxJapanGothicP_20);
    drawButton(canvas, ox + 28 + halfW, y3 + 114, halfW, 60,
               busy ? "同期中... しばらくお待ちください" : "今すぐ天気を同期 (現在地)",
               busy ? 0x334155U : 0x0284C7U, 0x7DD3FCU, 0xFFFFFFU, &fonts::lgfxJapanGothicP_20);
}

// Perceptual gamma slider mapping (gives ultra-fine control at low brightness 1..30!)
static inline float briToSlider01(uint8_t val, uint8_t maxVal) {
    float norm = constrain((float)(val - 1) / (float)(maxVal - 1), 0.0f, 1.0f);
    return sqrtf(norm);
}
static inline uint8_t slider01ToBri(float f, uint8_t maxVal) {
    f = constrain(f, 0.0f, 1.0f);
    int v = 1 + (int)roundf(f * f * (float)(maxVal - 1));
    return (uint8_t)constrain(v, 1, (int)maxVal);
}
static String formatBriLabel(uint8_t val) {
    if (val <= 1) return "極暗(1)";
    if (val <= 5) return "超低(" + String(val) + ")";
    int pct = max(1, (int)roundf(val * 100.0f / 255.0f));
    return String(pct) + "%";
}

void UiManager::drawSettingsPowerTab(M5Canvas& canvas, int ox, int oy, int ow, int oh, const SystemTelemetry& tel) {
    (void)oh;
    // Card 1: Brightness & Night Dimming
    drawSettingCard(canvas, ox, oy, ow, 206, "画面の明るさ・夜間減光", ICON_SUN, 0xF59E0BU);
    drawFitString(canvas, "通常輝度", ox + 20, oy + 76, 130, &fonts::lgfxJapanGothicP_20, middle_left, 0xCBD5E1U);
    drawFitString(canvas, formatBriLabel(settings->brightness), ox + 150, oy + 76, 95, &fonts::lgfxJapanGothicP_20, middle_left, 0xFBBF24U);
    drawSlider(canvas, ox + 256, oy + 62, ow - 278, 28, briToSlider01(settings->brightness, 255), 0xF59E0BU);

    drawToggleTile(canvas, ox + 16, oy + 114, 310, 74, "夕方〜夜間の自動減光", "日の入りに合わせて自動で暗く", settings->nightAutoDim);
    drawFitString(canvas, "最低/夜間: " + formatBriLabel(settings->nightBrightness), ox + 344, oy + 132, 240,
                  &fonts::lgfxJapanGothicP_16, middle_left, 0xA5B4FCU);
    drawSlider(canvas, ox + 344, oy + 152, ow - 366, 28, briToSlider01(settings->nightBrightness, 180), 0x6366F1U);

    // Card 2: Ambient & Foley Sound
    int y2 = oy + 222;
    drawSettingCard(canvas, ox, y2, ow, 148, "環境音・効果音", ICON_SPEAKER, 0x4ADE80U);
    bool sndOn = settings->soundEnabled;
    drawToggleTile(canvas, ox + 16, y2 + 60, 310, 70, "サウンド再生", sndOn ? "風・雨・動物・虫・花火の音" : "ミュート中", sndOn);
    drawFitString(canvas, sndOn ? ("音量: " + String(settings->soundVolume) + "%") : "音量: OFF",
                  ox + 344, y2 + 76, 240, &fonts::lgfxJapanGothicP_16, middle_left, sndOn ? 0x4ADE80U : 0x94A3B8U);
    drawSlider(canvas, ox + 344, y2 + 96, ow - 366, 28, (float)settings->soundVolume / 100.0f, sndOn ? 0x22C55EU : 0x475569U);

    // Card 3: Light Sensor & Power Saving
    int y3 = oy + 386;
    drawSettingCard(canvas, ox, y3, ow, 236, "照度センサー・自動省エネ", ICON_BATTERY, 0x38BDF8U);
    int halfW = (ow - 44) / 2;
    String alsSub = settings->autoLightSensor
                        ? (tel.lightSensorFound ? ("検出済: " + String((int)tel.ambientLux) + " lx で自動調光中") : "Port.A 外付DLight検索中")
                        : "Port.A 外付BH1750に対応";
    drawToggleTile(canvas, ox + 16, y3 + 58, halfW, 72, "外付照度センサー", alsSub.c_str(), settings->autoLightSensor);
    drawToggleTile(canvas, ox + 28 + halfW, y3 + 58, halfW, 72, "低バッテリー保護", "25%未満の放電時に自動で減光", settings->lowBatteryEco);

    drawFitString(canvas, "無操作時の自動減光タイマー", ox + 20, y3 + 150, 340, &fonts::lgfxJapanGothicP_16, middle_left, 0x94A3B8U);
    static const uint16_t IDLE_VALS[4] = { 0, 1, 5, 15 };
    static const char* IDLE_LABELS[4] = { "OFF", "1分", "5分", "15分" };
    int idleIdx = 0;
    for (int i = 0; i < 4; ++i) if (settings->idleDimMinutes == IDLE_VALS[i]) idleIdx = i;
    drawSegmentedControl(canvas, ox + 16, y3 + 168, halfW, 52, IDLE_LABELS, 4, idleIdx, 0x0284C7U);

    // Clean Always-On Eco Pill
    canvas.fillRoundRect(ox + 28 + halfW, y3 + 168, halfW, 52, 12, 0x12261EU);
    canvas.drawRoundRect(ox + 28 + halfW, y3 + 168, halfW, 52, 12, 0x2F684AU);
    canvas.fillCircle(ox + 48 + halfW, y3 + 194, 5, 0x4ADE80U);
    drawFitString(canvas, "自動省エネ 常時有効 (静穏時15fps)", ox + 62 + halfW, y3 + 194, halfW - 46,
                  &fonts::lgfxJapanGothicP_16, middle_left, 0x86EFACU);
}

void UiManager::drawSettingsWifiTab(M5Canvas& canvas, int ox, int oy, int ow, int oh) {
    (void)oh;
    WifiTaskState wst = timeWifi->getState();
    bool wifiOk = timeWifi->isWifiConnectedOk();
    bool wifiErr = (wst == WIFI_DONE_ERR);
    bool busy = timeWifi->isBusy();
    bool clearConfirmActive = (wifiClearConfirmUntilMs != 0 && millis() < wifiClearConfirmUntilMs);
    if (wifiClearConfirmUntilMs != 0 && millis() >= wifiClearConfirmUntilMs) {
        wifiClearConfirmUntilMs = 0;
    }

    // Card 1: Clean Connection Status Header (NO redundant top-right badge, NEVER displays scan count here!)
    drawSettingCard(canvas, ox, oy, ow, 146, "現在のWi-Fi接続状態", ICON_WIFI, wifiOk ? 0x4ADE80U : 0x60A5FAU);

    String ssidDisp = settings->wifiSsid.length() > 0 ? settings->wifiSsid : "(未設定 - 下の一覧から選択)";
    if (wifiOk && timeWifi->getLastIp().length() > 0) ssidDisp += "  [" + timeWifi->getLastIp() + "]";
    drawFitString(canvas, ssidDisp, ox + 20, oy + 76, ow - 340, &fonts::lgfxJapanGothicP_20, middle_left, wifiOk ? 0x86EFACU : 0xE2E8F0U);

    // Strictly show connection state in Card 1 (scan results live in Card 2 header!)
    String connSub;
    uint32_t statusCol = 0x94A3B8U;
    if (wst == WIFI_SYNCING) {
        connSub = timeWifi->getStatusMessage();
        statusCol = 0xFACC15U;
    } else if (wifiErr && timeWifi->getStatusMessage().indexOf("スキャン") < 0) {
        connSub = timeWifi->getStatusMessage();
        statusCol = 0xF87171U;
    } else if (wifiOk && settings->wifiSsid.length() > 0) {
        connSub = "接続済 (自動省エネ待機・最終同期: " + timeWifi->getLastSyncString() + ")";
        statusCol = 0x4ADE80U;
    } else if (settings->wifiSsid.length() > 0) {
        connSub = "保存済 (未接続 - 同期または再接続してください)";
        statusCol = 0x7DD3FCU;
    } else {
        connSub = "未接続 (下のネットワーク一覧から選んでください)";
        statusCol = 0x94A3B8U;
    }
    drawFitString(canvas, connSub, ox + 20, oy + 112, ow - 340, &fonts::lgfxJapanGothicP_16, middle_left, statusCol);

    // Compact right-aligned Manual SSID / PASS / 2-step guarded Clear buttons
    drawButton(canvas, ox + ow - 310, oy + 68, 92, 56, "SSID", 0x1E2636U, 0x475569U, 0xE2E8F0U, &fonts::lgfxJapanGothicP_16);
    drawButton(canvas, ox + ow - 210, oy + 68, 92, 56, "PASS", 0x1E2636U, 0x475569U, 0xE2E8F0U, &fonts::lgfxJapanGothicP_16);
    drawButton(canvas, ox + ow - 110, oy + 68, 94, 56,
               clearConfirmActive ? "本当に削除?" : "クリア",
               clearConfirmActive ? 0x9A3412U : 0x262E3DU,
               clearConfirmActive ? 0xFB923CU : 0x475569U,
               clearConfirmActive ? 0xFFFFFFU : 0xCBD5E1U,
               &fonts::lgfxJapanGothicP_16);

    // Card 2: Spacious Network Scanner List (with scan count cleanly in Card 2 title!)
    auto nets = timeWifi->getScannedNetworks();
    int y2 = oy + 162;
    int listH = 460;
    String listTitle = (wst == WIFI_SCANNING)
                           ? "周囲のWi-Fiネットワーク (スキャン中...)"
                           : (nets.empty()
                                  ? "周囲のWi-Fiネットワーク (タップして接続)"
                                  : ("周囲のWi-Fiネットワーク (" + String(nets.size()) + "件検出)") );
    drawSettingCard(canvas, ox, y2, ow, listH, listTitle.c_str(), ICON_GLOBE, 0x38BDF8U);
    drawButton(canvas, ox + ow - 186, y2 + 7, 170, 34,
               busy ? "スキャン中..." : "再スキャン",
               busy ? 0x334155U : 0x0284C7U, 0x7DD3FCU, 0xFFFFFFU, &fonts::lgfxJapanGothicP_16);
    if (nets.empty()) {
        drawFitString(canvas,
                      busy ? "周囲のWi-Fiを検索しています..." : "「再スキャン」をタップしてネットワークを表示",
                      ox + ow / 2, y2 + 230, ow - 48,
                      &fonts::lgfxJapanGothicP_20, middle_center, 0x64748BU);
    } else {
        const int perPage = 6;
        int total = (int)nets.size();
        if (wifiScrollOffset >= total) wifiScrollOffset = 0;
        int maxShow = min(perPage, total - wifiScrollOffset);
        for (int i = 0; i < maxShow; ++i) {
            int idx = i + wifiScrollOffset;
            const auto& n = nets[idx];
            int ny = y2 + 58 + i * 56;
            bool isSel = (n.ssid == settings->wifiSsid);
            bool isConn = isSel && wifiOk;
            uint32_t rowBg  = isConn ? 0x123222U : (isSel ? 0x182B4DU : 0x121722U);
            uint32_t rowBrd = isConn ? 0x4ADE80U : (isSel ? 0x60A5FAU : 0x263144U);
            canvas.fillRoundRect(ox + 16, ny, ow - 32, 48, 10, rowBg);
            canvas.drawRoundRect(ox + 16, ny, ow - 32, 48, 10, rowBrd);

            // Graphical 3-bar signal strength icon on the right
            int sigX = ox + ow - 48, sigY = ny + 34;
            int bars = (n.rssi > -62) ? 3 : ((n.rssi > -78) ? 2 : 1);
            uint32_t barCol = (bars == 3) ? 0x4ADE80U : (bars == 2 ? 0xFACC15U : 0x94A3B8U);
            for (int b = 0; b < 3; ++b) {
                int bh = 7 + b * 6;
                canvas.fillRect(sigX + b * 7, sigY - bh, 5, bh, (b < bars) ? barCol : 0x2C3648U);
            }

            String meta = isConn ? "接続済" : ((n.secure ? "保護 " : "公開 ") + String(n.rssi) + "dBm");
            drawFitString(canvas, meta, ox + ow - 64, ny + 24, 180,
                          &fonts::lgfxJapanGothicP_16, middle_right, isConn ? 0x4ADE80U : 0x94A3B8U);

            int labelX = ox + 32;
            if (isConn) {
                int cxk = ox + 38, cyk = ny + 25;
                canvas.drawWideLine(cxk - 6, cyk - 1, cxk - 1, cyk + 5, 2.5f, 0x4ADE80U);
                canvas.drawWideLine(cxk - 1, cyk + 5, cxk + 8, cyk - 6, 2.5f, 0x4ADE80U);
                labelX += 26;
            }
            drawFitString(canvas, n.ssid, labelX, ny + 24, ow - 290,
                          &fonts::lgfxJapanGothicP_20, middle_left, isConn ? 0x86EFACU : 0xF8FAFCU);
        }

        int navY = y2 + 402;
        if (total > perPage) {
            drawButton(canvas, ox + 16, navY, 136, 44, "< 前へ",
                       wifiScrollOffset > 0 ? 0x263246U : 0x151B26U, 0x475569U, 0xFFFFFFU, &fonts::lgfxJapanGothicP_20);
            char pgBuf[32];
            snprintf(pgBuf, sizeof(pgBuf), "%d / %d", (wifiScrollOffset / perPage) + 1, (total + perPage - 1) / perPage);
            drawFitString(canvas, pgBuf, ox + ow / 2, navY + 22, 120, &fonts::lgfxJapanGothicP_20, middle_center, 0xCBD5E1U);
            drawButton(canvas, ox + ow - 152, navY, 136, 44, "次へ >",
                       (wifiScrollOffset + perPage < total) ? 0x263246U : 0x151B26U, 0x475569U, 0xFFFFFFU, &fonts::lgfxJapanGothicP_20);
        } else {
            drawFitString(canvas, "SSIDをタップ → パスワード入力だけで自動接続＆天気・時刻同期",
                          ox + ow / 2, navY + 22, ow - 40, &fonts::lgfxJapanGothicP_16, middle_center, 0x93C5FDU);
        }
    }
}

void UiManager::drawSettingsDebugTab(M5Canvas& canvas, int ox, int oy, int ow, int oh, const SystemTelemetry& tel) {
    (void)oh;
    // Card 1: Launch Debug Mode & Restore Normal State
    drawSettingCard(canvas, ox, oy, ow, 224, "デバッグモード・イベントテスト", ICON_DEBUG, 0xC084FCU);
    drawFitString(canvas, "天気・時間帯・四季・UFO・花火・雪だるま・全動物・虫・効果音を自由にテストできます",
                  ox + 20, oy + 76, ow - 40, &fonts::lgfxJapanGothicP_16, middle_left, 0xCBD5E1U);

    int halfW = (ow - 44) / 2;
    drawButton(canvas, ox + 16, oy + 114, halfW, 84,
               "デバッグモードを開く (4タブ整理版)", 0x0284C7U, 0x7DD3FCU, 0xFFFFFFU, &fonts::lgfxJapanGothicP_24);
    drawButton(canvas, ox + 28 + halfW, oy + 114, halfW, 84,
               "通常モードに戻す (実時刻・現実天気)", 0x15803DU, 0x4ADE80U, 0xFFFFFFU, &fonts::lgfxJapanGothicP_20);

    // Card 2: Clean 2x2 Hardware Telemetry Tiles
    int y2 = oy + 240;
    drawSettingCard(canvas, ox, y2, ow, 382, "M5Stack Tab5 ハードウェア情報", ICON_BATTERY, 0x38BDF8U);
    int tw = (ow - 44) / 2, th = 142;

    auto drawInfoTile = [&](int x, int y, const char* title, UiIconKind icon, uint32_t acc,
                            const String& line1, const String& line2, const String& line3) {
        canvas.fillRoundRect(x, y, tw, th, 12, 0x121722U);
        canvas.drawRoundRect(x, y, tw, th, 12, 0x263144U);
        drawVectorIcon(canvas, x + 24, y + 26, icon, acc);
        drawFitString(canvas, title, x + 46, y + 26, tw - 60, &fonts::lgfxJapanGothicP_20, middle_left, acc);
        drawFitString(canvas, line1, x + 18, y + 64, tw - 36, &fonts::lgfxJapanGothicP_20, middle_left, 0xF1F5F9U);
        drawFitString(canvas, line2, x + 18, y + 94, tw - 36, &fonts::lgfxJapanGothicP_16, middle_left, 0x94A3B8U);
        drawFitString(canvas, line3, x + 18, y + 120, tw - 36, &fonts::lgfxJapanGothicP_16, middle_left, 0x94A3B8U);
    };

    char b1[64], b2[64], b3[64];
    if (tel.batteryLevel >= 0) {
        snprintf(b1, sizeof(b1), "残量 %d%% (%s)", tel.batteryLevel, tel.isCharging ? "充電中" : "放電中");
        snprintf(b2, sizeof(b2), "電圧: %d mV   電流: %d mA", tel.batteryVoltageMv, tel.batteryCurrentMa);
    } else {
        snprintf(b1, sizeof(b1), "USB給電中");
        snprintf(b2, sizeof(b2), "電圧: %d mV", tel.batteryVoltageMv);
    }
    snprintf(b3, sizeof(b3), "現在輝度: %d / 255", (int)tel.currentBrightness);
    drawInfoTile(ox + 16, y2 + 58, "バッテリー・電源", ICON_BATTERY, 0x4ADE80U, b1, b2, b3);

    int rw = 0, rh = 0;
    getResolutionDims(settings->resolutionMode, rw, rh);
    char r1[64], r2[64], r3[64];
    snprintf(r1, sizeof(r1), "%.1f / %d FPS", tel.fps, tel.targetFps);
    snprintf(r2, sizeof(r2), "解像度: %d x %d  (%s)", rw, rh, resolutionLabelJa(settings->resolutionMode));
    snprintf(r3, sizeof(r3), "描画オブジェクト数: %d", scene ? scene->getTotalEntityCount() : 0);
    drawInfoTile(ox + 28 + tw, y2 + 58, "描画パフォーマンス", ICON_DISPLAY, 0x38BDF8U, r1, r2, r3);

    char m1[64], m2[64], m3[64];
    snprintf(m1, sizeof(m1), "空きPSRAM: %.1f MB", (float)tel.freePsramKb / 1024.0f);
    snprintf(m2, sizeof(m2), "空き内部RAM: %u KB", (unsigned)tel.freeHeapKb);
    snprintf(m3, sizeof(m3), "環境音: %s (音量 %u%%)", settings->soundEnabled ? "ON" : "OFF", (unsigned)settings->soundVolume);
    drawInfoTile(ox + 16, y2 + 214, "メモリ・サウンド", ICON_SPEAKER, 0xF59E0BU, m1, m2, m3);

    String w1 = timeWifi->isWifiConnectedOk() ? ("接続済: " + settings->wifiSsid) : "未接続";
    String w2 = "IP: " + (timeWifi->getLastIp().length() > 0 ? timeWifi->getLastIp() : String("-"));
    String w3 = "最終NTP同期: " + timeWifi->getLastSyncString();
    drawInfoTile(ox + 28 + tw, y2 + 214, "ネットワーク・時刻", ICON_WIFI, 0x60A5FAU, w1, w2, w3);
}

void UiManager::drawKeyboardModal(M5Canvas& canvas) {
    const int ox = 40, oy = 36, ow = SCREEN_W - 80, oh = SCREEN_H - 72;
    canvas.fillRoundRect(ox, oy, ow, oh, 18, 0x181C24U);
    canvas.drawRoundRect(ox, oy, ow, oh, 18, 0x60A5FAU);

    canvas.setFont(&fonts::lgfxJapanGothicP_24);
    canvas.setTextDatum(middle_left);
    canvas.setTextColor(0x93C5FDU);
    canvas.drawString(kbTitle, ox + 24, oy + 32);

    if (kbForPassword) {
        drawButton(canvas, ox + ow - 220, oy + 12, 196, 42,
                   kbMaskText ? "文字を表示" : "文字を隠す",
                   0x334155U, 0x64748BU, 0xFFFFFFU, &fonts::lgfxJapanGothicP_20);
    }

    canvas.fillRoundRect(ox + 24, oy + 62, ow - 48, 62, 10, 0x0F172AU);
    canvas.drawRoundRect(ox + 24, oy + 62, ow - 48, 62, 10, 0x60A5FAU);
    String shown = kbBuffer;
    if (kbForPassword && kbMaskText) {
        shown = "";
        for (size_t i = 0; i < kbBuffer.length(); ++i) shown += "*";
    }
    canvas.setFont(&fonts::DejaVu24);
    canvas.setTextSize(1.2f, 1.2f);
    canvas.setTextDatum(middle_left);
    canvas.setTextColor(0xFFFFFFU);
    canvas.drawString(shown, ox + 40, oy + 93);

    // Blinking rectangular block cursor at exact current input position!
    int textW = shown.length() > 0 ? canvas.textWidth(shown) : 0;
    int cursorX = min(ox + ow - 54, ox + 40 + textW + 4);
    bool blinkOn = ((millis() / 480) % 2) == 0;
    if (blinkOn) {
        canvas.fillRect(cursorX, oy + 76, 15, 34, 0x38BDF8U);
    } else {
        canvas.drawRect(cursorX, oy + 76, 15, 34, 0x38BDF8U);
    }
    canvas.setTextSize(1.0f, 1.0f);

    const int kw = (ow - 48 - 9 * 10) / 10;
    const int kh = 76;
    const int startX = ox + 24;
    const int startY = oy + 142;

    for (int c = 0; c < 10; ++c) {
        drawButton(canvas, startX + c * (kw + 10), startY, kw, kh, KB_NUMS[c],
                   0x273040U, 0x475569U, 0xE2E8F0U, &fonts::DejaVu24);
    }
    for (int r = 0; r < 3; ++r) {
        int y = startY + (r + 1) * (kh + 10);
        for (int c = 0; c < 10; ++c) {
            const char* ch = kbSymbols ? KB_SYMS[r][c] : (kbShift ? KB_UPPER[r][c] : KB_LOWER[r][c]);
            drawButton(canvas, startX + c * (kw + 10), y, kw, kh, ch,
                       0x303848U, 0x5A6678U, 0xFFFFFFU, &fonts::DejaVu24);
        }
    }

    int ctrlY = startY + 4 * (kh + 10) + 6;
    drawButton(canvas, startX,       ctrlY, 150, 74, kbShift ? "SHIFT ON" : "shift",
               kbShift ? 0x2563EBU : 0x334155U, 0x64748BU, 0xFFFFFFU, &fonts::lgfxJapanGothicP_20);
    drawButton(canvas, startX + 162, ctrlY, 140, 74, kbSymbols ? "ABC" : "記号 #!",
               kbSymbols ? 0x7C3AEDU : 0x334155U, 0x64748BU, 0xFFFFFFU, &fonts::lgfxJapanGothicP_20);
    drawButton(canvas, startX + 314, ctrlY, 220, 74, "SPACE",
               0x334155U, 0x64748BU, 0xFFFFFFU, &fonts::lgfxJapanGothicP_20);
    drawButton(canvas, startX + 546, ctrlY, 140, 74, "1文字削除",
               0x9A3412U, 0xFB923CU, 0xFFFFFFU, &fonts::lgfxJapanGothicP_20);
    drawButton(canvas, startX + 698, ctrlY, 120, 74, "全消去",
               0x334155U, 0x64748BU, 0xFFFFFFU, &fonts::lgfxJapanGothicP_20);
    drawButton(canvas, startX + 830, ctrlY, 145, 74, "キャンセル",
               0x475569U, 0x94A3B8U, 0xFFFFFFU, &fonts::lgfxJapanGothicP_20);
    drawButton(canvas, startX + 987, ctrlY, ow - 48 - 987, 74,
               kbAutoConnect ? "接続する (OK)" : "決定 (OK)",
               0x16A34AU, 0x86EFACU, 0xFFFFFFU, &fonts::lgfxJapanGothicP_24);
}

void UiManager::drawToast(M5Canvas& canvas) {
    uint16_t* fb = (uint16_t*)canvas.getBuffer();
    canvas.setFont(&fonts::lgfxJapanGothicP_24);
    canvas.setTextSize(1);
    int tw = canvas.textWidth(toastMsg);
    int pw = max(240, tw + 48);
    int px = (SCREEN_W - pw) / 2;
    int py = SCREEN_H - 96;
    fillRectBlend(fb, SCREEN_W, SCREEN_H, px, py, pw, 52, rgb565(15, 23, 42), 220);
    canvas.drawRoundRect(px, py, pw, 52, 12, 0x38BDF8U);
    canvas.setTextDatum(middle_center);
    canvas.setTextColor(0xFFFFFFU);
    canvas.drawString(toastMsg, SCREEN_W / 2, py + 26);
}

// ======================= TOUCH HANDLING =======================

bool UiManager::handleTouchDown(int tx, int ty) {
    uint32_t now = millis();
    uint32_t minGap = (modalMode == UI_KEYBOARD) ? 55 : 75;
    if (now - lastTapActionMs < minGap) return false;

    bool handled = false;
    if (modalMode == UI_NONE)          handled = handleMainTouch(tx, ty);
    else if (modalMode == UI_SETTINGS) handled = handleSettingsTouch(tx, ty, false);
    else if (modalMode == UI_DEBUG)    handled = handleDebugTouch(tx, ty);
    else if (modalMode == UI_KEYBOARD) handled = handleKeyboardTouch(tx, ty);

    // Only arm debounce timer when an action actually triggered (a slightly missed tap never blocks immediate retry!)
    if (handled) lastTapActionMs = now;
    return handled;
}

bool UiManager::handleTouchDrag(int tx, int ty) {
    if (modalMode == UI_SETTINGS && settingsTab == TAB_POWER) {
        return handleSettingsTouch(tx, ty, true);
    }
    return false;
}

void UiManager::handleTouchUp() {
    if (pendingSliderSave && settings) {
        pendingSliderSave = false;
        settings->save();
        settingsChanged = true;
    }
}

bool UiManager::handleMainTouch(int tx, int ty) {
    if (!uiHidden) {
        // Rightmost: Settings Gear (center ~1216, 656)
        if (hitRect(tx, ty, SCREEN_W - 108, SCREEN_H - 115, 108, 115)) {
            modalMode = UI_SETTINGS;
            if (settingsTab == TAB_WIFI && timeWifi->getScannedNetworks().empty() && !timeWifi->isBusy()) {
                timeWifi->requestWifiScan();
            }
            return true;
        }
        // Immediately LEFT of Settings: Quick Sync button (center ~1126, 656)
        if (hitRect(tx, ty, SCREEN_W - 198, SCREEN_H - 115, 90, 115)) {
            if (timeWifi->isBusy()) {
                showToast("現在同期中です...", 1.5f);
            } else if (timeWifi->requestNtpSync(true)) {
                showToast("時刻＆現在地天気を同期中...", 2.2f);
            } else {
                showToast("設定からWi-Fiを接続してください", 2.2f);
                modalMode = UI_SETTINGS;
                settingsTab = TAB_WIFI;
            }
            return true;
        }
        // Left of Sync: 1-tap Sound ON/OFF button (center ~1036, 656; DBG moved cleanly into Settings!)
        if (hitRect(tx, ty, SCREEN_W - 288, SCREEN_H - 115, 90, 115)) {
            settings->soundEnabled = !settings->soundEnabled;
            if (settings->soundEnabled && settings->soundVolume == 0) settings->soundVolume = 50;
            settings->save();
            settingsChanged = true;
            showToast(settings->soundEnabled
                          ? ("環境音 ON (音量 " + String(settings->soundVolume) + "%)")
                          : "環境音 OFF (ミュート)", 1.5f);
            return true;
        }
    }
    // Front-door knock interaction (STRICTLY the door area only — 2 consecutive knocks calls someone out!)
    if (scene && scene->isDoorHit1280(tx, ty)) {
        scene->handleDoorKnockTap();
        return true;
    }
    uiHidden = !uiHidden;
    if (uiHidden) showToast("時計非表示 (画面タップで再表示)", 1.3f);
    return true;
}

bool UiManager::handleDebugTouch(int tx, int ty) {
    const int ox = 28, oy = 18, ow = SCREEN_W - 56, oh = SCREEN_H - 36;

    if (!hitRect(tx, ty, ox, oy, ow, oh) || hitRect(tx, ty, ox + ow - 126, oy + 4, 114, 54)) {
        modalMode = UI_NONE;
        return true;
    }
    if (hitRect(tx, ty, ox + ow - 552, oy + 4, 130, 54)) {
        scene->clearAllEvents();
        showToast("全イベントをクリアしました");
        if (!debugKeepOpen) modalMode = UI_NONE;
        return true;
    }
    if (hitRect(tx, ty, ox + ow - 422, oy + 4, 142, 54)) {
        timeWifi->clearDebugTime();
        settings->seasonOverride = SEASON_AUTO;
        settings->save();
        RealWeatherData rw = timeWifi->getWeatherData();
        scene->restoreNormalState(rw.valid && settings->realWeatherEnabled, rw.weather, rw.windSpeedKmh, rw.temperatureC);
        showToast("通常モード (実時刻・現実の天気・自動季節) に戻しました", 2.4f);
        if (!debugKeepOpen) modalMode = UI_NONE;
        return true;
    }
    if (hitRect(tx, ty, ox + ow - 280, oy + 4, 156, 54)) {
        debugKeepOpen = !debugKeepOpen;
        return true;
    }

    // 4-Tab Category Switcher
    int tabY = oy + 62, tabH = 48;
    int tabW = (ow - 48 - 3 * 12) / 4;
    for (int t = 0; t < 4; ++t) {
        if (hitRect(tx, ty, ox + 20 + t * (tabW + 12), tabY - 4, tabW + 8, tabH + 8)) {
            debugPage = (uint8_t)t;
            return true;
        }
    }

    const int cx = ox + 24;
    const int cw = ow - 48;
    const int bodyY = oy + 122;

    if (debugPage == 0) {
        // Time-of-Day bar (8 buttons)
        int tw = (cw - 7 * 8) / 8;
        for (int i = 0; i < 8; ++i) {
            if (hitRect(tx, ty, cx - 4 + i * (tw + 8), bodyY + 28, tw + 8, 54)) {
                switch (i) {
                    case 0: timeWifi->setDebugTime(4.5f, 0.0f);  showToast("時刻: 未明 4:30"); break;
                    case 1: timeWifi->setDebugTime(5.75f, 0.0f); showToast("時刻: 朝焼け 5:45"); break;
                    case 2: timeWifi->setDebugTime(12.0f, 0.0f); showToast("時刻: 昼 12:00"); break;
                    case 3: timeWifi->setDebugTime(17.5f, 0.0f); showToast("時刻: 夕焼け 17:30"); break;
                    case 4: timeWifi->setDebugTime(18.5f, 0.0f); showToast("時刻: 薄暮 18:30"); break;
                    case 5: timeWifi->setDebugTime(23.0f, 0.0f); showToast("時刻: 深夜 23:00"); break;
                    case 6: timeWifi->setDebugTime(timeWifi->getHourFloat(), 0.8f); showToast("24時間早送り開始"); break;
                    case 7: timeWifi->clearDebugTime(); showToast("実時刻に戻しました"); break;
                }
                if (!debugKeepOpen) modalMode = UI_NONE;
                return true;
            }
        }
        // Season & Snow bar (7 buttons)
        int s2Y = bodyY + 90;
        int sw = (cw - 6 * 10) / 7;
        for (int i = 0; i < 7; ++i) {
            if (hitRect(tx, ty, cx - 4 + i * (sw + 10), s2Y + 28, sw + 8, 54)) {
                if (i < 5) {
                    settings->seasonOverride = (uint8_t)i;
                    settings->save();
                    showToast(String("季節設定: ") + seasonLabelJa((SeasonType)i));
                } else if (i == 5) {
                    scene->setSnowLevel(0.0f); showToast("積雪を0%にリセット");
                } else {
                    scene->setSnowLevel(1.0f); showToast("積雪を100%に設定");
                }
                if (!debugKeepOpen && i < 5) modalMode = UI_NONE;
                return true;
            }
        }
        // Weather 2x5
        int s3Y = bodyY + 182;
        int ww = (cw - 4 * 12) / 5, wh = 56;
        for (int i = 0; i < 10; ++i) {
            int r = i / 5, c = i % 5;
            if (hitRect(tx, ty, cx + c * (ww + 12) - 5, s3Y + 34 + r * (wh + 10) - 4, ww + 10, wh + 8)) {
                scene->setWeather((WeatherType)i);
                showToast(String("天気: ") + DBG_WEATHER[i].label);
                if (!debugKeepOpen) modalMode = UI_NONE;
                return true;
            }
        }
        // Sky events 2x5
        int s4Y = bodyY + 356;
        for (int i = 0; i < 10; ++i) {
            int r = i / 5, c = i % 5;
            if (hitRect(tx, ty, cx + c * (ww + 12) - 5, s4Y + 34 + r * (wh + 10) - 4, ww + 10, wh + 8)) {
                switch (i) {
                    case 0: scene->triggerWindGust(2.1f); break;
                    case 1: scene->spawnRainbow(); break;
                    case 2: scene->spawnLightning(); break;
                    case 3: scene->spawnCloud(false); break;
                    case 4: scene->spawnCloud(true); break;
                    case 5: {
                        static uint8_t mMode = 0;
                        if ((mMode++ & 1) == 0) { scene->spawnMeteorShower(); showToast("実行: 流星群!"); }
                        else                    { scene->spawnShootingStar(); showToast("実行: 流れ星!"); }
                        if (!debugKeepOpen) modalMode = UI_NONE;
                        return true;
                    }
                    case 6: {
                        static uint8_t eMode = 0;
                        scene->setWeather(WEATHER_CLEAR);
                        if ((eMode++ & 1) == 0) {
                            timeWifi->setDebugTime(12.2f, 0.0f);
                            scene->spawnSolarEclipse();
                            showToast("超レア: 皆既日食＆ダイヤモンドリング!", 2.8f);
                        } else {
                            timeWifi->setDebugTime(22.5f, 0.0f);
                            scene->spawnLunarEclipse();
                            showToast("超レア: 皆既月食 (赤銅色のブラッドムーン)!", 2.8f);
                        }
                        if (!debugKeepOpen) modalMode = UI_NONE;
                        return true;
                    }
                    case 7: scene->spawnAurora(); break;
                    case 8: scene->spawnConstellation(timeWifi->getMonth1Based(), timeWifi->getDayOfMonth()); break;
                    case 9: scene->spawnFireflies(3 + (int)(esp_random() % 3)); break;
                }
                showToast(String("実行: ") + DBG_SKY[i].label);
                if (!debugKeepOpen) modalMode = UI_NONE;
                return true;
            }
        }
    } else if (debugPage == 1) {
        int fw = (cw - 4 * 12) / 5, fh = 60;
        for (int i = 0; i < 10; ++i) {
            int r = i / 5, c = i % 5;
            if (hitRect(tx, ty, cx + c * (fw + 12) - 5, bodyY + 32 + r * (fh + 8) - 4, fw + 10, fh + 8)) {
                switch (i) {
                    case 0: {
                        static uint8_t pMode = 0;
                        uint8_t m = pMode++ % 5;
                        if (m == 0) {
                            scene->triggerDuckPrank();
                            showToast("子どもがカモに小石いたずら (カモ逃げる→落ち着くと戻る)!", 2.5f);
                        } else if (m == 1) {
                            scene->triggerPondWatch();
                            showToast("池の生き物 (カモ・鯉・亀・白鳥) をのんびり観賞!", 2.4f);
                        } else if (m == 2) {
                            scene->triggerStoneSkipping();
                            showToast("池で石切り (水切り・連続バウンド→ポチャン)!", 2.4f);
                        } else if (m == 3) {
                            scene->triggerPondFishing(1);
                            showToast("親子で池釣り (釣れたらママに見せに行くよ!)", 2.4f);
                        } else {
                            scene->triggerPondFishing(0);
                            showToast("パパの池釣り (物理曲線糸→家族にお披露目!)", 2.4f);
                        }
                        break;
                    }
                    case 1: {
                        static uint8_t dMode = 0;
                        uint8_t m = dMode++ % 3;
                        if (m == 0)      { scene->triggerDogTricks(); showToast("犬と芸あそび (おすわり→おまわり→よしよし)!"); }
                        else if (m == 1) { scene->triggerDogWalk();   showToast("ペットの犬とお散歩!"); }
                        else             { scene->triggerDogFrisbee(); showToast("ペットの犬とフリスビー遊び!"); }
                        break;
                    }
                    case 2:
                        scene->triggerPetCatToggle();
                        showToast("飼い猫 (鈴付き) のおでかけ / 帰宅!");
                        break;
                    case 3:
                        scene->triggerVisitorCar();
                        showToast("車で来客 (到着→室内で談笑 / 再押しで帰宅)!");
                        break;
                    case 4:
                        scene->triggerFamilyCarTrip();
                        showToast("家族3人で車でお出かけ (再押しで帰宅)!");
                        break;
                    case 5: {
                        static uint8_t pMode = 0;
                        if ((pMode++ & 1) == 0) { scene->spawnFamilyJumpRope(); showToast("家族でなわとび!"); }
                        else                    { scene->spawnFamilyTag(); showToast("家族でおにごっこ!"); }
                        break;
                    }
                    case 6: {
                        static uint8_t wMode = 0;
                        uint8_t m = wMode++ % 3;
                        if (m == 0)      { scene->spawnHouseGroup("couple_walk"); showToast("夫婦でお散歩!"); }
                        else if (m == 1) { scene->spawnHouseGroup("family_3"); showToast("家族3人でお散歩!"); }
                        else             { scene->spawnCoupleKiss(); showToast("仲良しハグ＆キス!"); }
                        break;
                    }
                    case 7: {
                        static uint8_t sMode = 0;
                        if ((sMode++ & 1) == 0) { scene->spawnFamilySnowman(); showToast("雪だるま作り!"); }
                        else { scene->setWeather(WEATHER_DRIZZLE); scene->spawnPuddleSplash(); showToast("雨の長靴で水たまりチャポン!"); }
                        break;
                    }
                    case 8: {
                        static uint8_t bMode = 0;
                        if ((bMode++ & 1) == 0) {
                            scene->setWeather(WEATHER_CLEAR);
                            timeWifi->setDebugTime(10.0f, 0.0f);
                            scene->triggerBalconyLaundry();
                            showToast("晴れの2Fベランダ布団・洗濯干し!");
                        } else {
                            scene->spawnFamilyRadioTaiso();
                            showToast("朝のラジオ体操!");
                        }
                        break;
                    }
                    case 9: {
                        static uint8_t cTog = 0;
                        uint8_t m = cTog++ % 3;
                        if (m == 0) {
                            scene->toggleCurtainsDebug();
                            showToast("カーテンを開閉 (閉じ=人影 / 開き=室内TV・ソファ)!");
                        } else if (m == 1) {
                            scene->spawnBalconyVisit();
                            showToast("2Fベランダに出る!");
                        } else {
                            scene->triggerWindowSilhouette();
                            showToast("室内の明かり＆窓の家族シルエット・TV鑑賞!");
                        }
                        break;
                    }
                }
                if (!debugKeepOpen) modalMode = UI_NONE;
                return true;
            }
        }
        int s2Y = bodyY + 174;
        int rw4 = (cw - 3 * 12) / 4, rh4 = 64;
        for (int i = 0; i < 16; ++i) {
            int r = i / 4, c = i % 4;
            if (hitRect(tx, ty, cx + c * (rw4 + 12) - 5, s2Y + 32 + r * (rh4 + 10) - 4, rw4 + 10, rh4 + 8)) {
                switch (i) {
                    case 0: {
                        static uint8_t decCycle = 0;
                        static const HouseDecorType DEC_SEQ[5] = {
                            DECOR_SUMMER_FURIN, DECOR_HALLOWEEN, DECOR_CHRISTMAS, DECOR_NEWYEAR_KADOMATSU, DECOR_NONE
                        };
                        static const char* DEC_MSG[5] = {
                            "夏: 風鈴を飾る (音付き!)", "ハロウィン: かぼちゃを飾る!",
                            "冬: 縦横イルミ＆玄関ツリーを飾る!", "お正月: 門松を飾る!", "季節の装飾を片付ける!"
                        };
                        uint8_t k = decCycle++ % 5;
                        if (k == 2) timeWifi->setDebugTime(20.0f, 0.0f);
                        scene->triggerDecorDebug(DEC_SEQ[k]);
                        showToast(DEC_MSG[k], 2.4f);
                        break;
                    }
                    case 1:
                        settings->seasonOverride = SEASON_AUTUMN;
                        timeWifi->setDebugTime(20.5f, 0.0f);
                        scene->setWeather(WEATHER_CLEAR);
                        scene->triggerOtsukimi();
                        showToast("秋の満月・お月見 (お団子＆ススキ)!", 2.4f);
                        break;
                    case 2: {
                        static uint8_t hk = 0;
                        settings->seasonOverride = SEASON_SPRING;
                        if ((hk++ & 1) == 0) { scene->triggerSeasonalFestival(FEST_HANAMI); showToast("春のお花見ピクニック!", 2.2f); }
                        else { scene->triggerSeasonalFestival(FEST_KOINOBORI); scene->triggerWindGust(1.4f); showToast("端午の節句・こいのぼり!", 2.2f); }
                        break;
                    }
                    case 3: {
                        static uint8_t tv = 0;
                        if ((tv++ & 1) == 0) {
                            timeWifi->setDebugTime(21.5f, 0.0f);
                            settings->seasonOverride = SEASON_SUMMER;
                            scene->triggerSeasonalFestival(FEST_TANABATA);
                            showToast("七夕・笹飾り＆天の川!", 2.2f);
                        } else {
                            scene->triggerSeasonalFestival(FEST_VALENTINE);
                            showToast("バレンタインデー (チョコ贈呈!)", 2.2f);
                        }
                        break;
                    }
                    case 4:
                        timeWifi->setDebugTime(19.5f, 0.0f);
                        settings->seasonOverride = SEASON_AUTUMN;
                        scene->triggerSeasonalFestival(FEST_HALLOWEEN);
                        showToast("ハロウィン (カボチャ＆おばけ!)", 2.2f);
                        break;
                    case 5:
                        timeWifi->setDebugTime(20.5f, 0.0f);
                        settings->seasonOverride = SEASON_AUTUMN;
                        scene->spawnHalloweenWitch();
                        showToast("ハロウィンレア: 空飛ぶ魔女＆黒猫!", 2.5f);
                        break;
                    case 6:
                        timeWifi->setDebugTime(0.0f, 0.0f);
                        settings->seasonOverride = SEASON_WINTER;
                        scene->setSnowLevel(0.75f);
                        scene->spawnSantaEvent();
                        showToast("12/25 0:00 サンタクロース到来!", 2.5f);
                        break;
                    case 7:
                        timeWifi->setDebugTime(7.5f, 0.0f);
                        settings->seasonOverride = SEASON_WINTER;
                        scene->triggerChristmasMorning();
                        showToast("12/25 朝 プレゼントを開けて大喜び!", 2.5f);
                        break;
                    case 8: scene->spawnFireworksDisplay(); showToast("実行: 花火大会"); break;
                    case 9: {
                        static uint8_t uMode = 0;
                        if ((uMode++ & 1) == 0) { scene->spawnUfoEvent(false); showToast("実行: UFO (宇宙人と遊ぶ)"); }
                        else                    { scene->spawnUfoEvent(true);  showToast("実行: UFO (連れ去り未遂)"); }
                        break;
                    }
                    case 10:
                        scene->triggerHeliLanding(0);
                        showToast("レア: ヘリ着陸 (パイロット挨拶!)", 2.5f);
                        break;
                    case 11:
                        scene->triggerHeliLanding(1);
                        showToast("レア: ヘリ着陸 (家族で遊覧飛行!)", 2.5f);
                        break;
                    case 12:
                        scene->spawnAirship();
                        showToast("実行: 飛行船 (ゆったり空中散歩!)", 2.4f);
                        break;
                    case 13:
                        scene->spawnHelicopter();
                        showToast("実行: ヘリコプター通過 (ローター音付!)");
                        break;
                    case 14: {
                        static uint8_t pDay = 0;
                        if ((pDay++ & 1) == 0) { scene->spawnAirplane();      showToast("実行: 飛行機・昼 (通過音付)"); }
                        else                   { scene->spawnNightAirplane(); showToast("実行: 飛行機・夜 (通過音付)"); }
                        break;
                    }
                    case 15:
                        scene->spawnCircleSkywriting();
                        showToast("実行: 飛行機 (円を描く)");
                        break;
                }
                if (!debugKeepOpen) modalMode = UI_NONE;
                return true;
            }
        }
    } else if (debugPage == 2) {
        int aw = (cw - 4 * 12) / 5, ah = 68;
        for (int i = 0; i < 15; ++i) {
            int r = i / 5, c = i % 5;
            if (hitRect(tx, ty, cx + c * (aw + 12) - 5, bodyY + 36 + r * (ah + 12) - 5, aw + 10, ah + 10)) {
                String msg = String("出現: ") + DBG_ANIMALS[i].label;
                switch (i) {
                    case 0:  scene->spawnGroundAnimal(ANIMAL_CAT); break;
                    case 1:  scene->spawnGroundAnimal(ANIMAL_TANUKI); break;
                    case 2:  scene->spawnGroundAnimal(ANIMAL_FOX); break;
                    case 3:  scene->spawnGroundAnimal(ANIMAL_DOG); break;
                    case 4:  { static uint8_t sg = 0; bool isG = ((sg++ & 1) != 0); scene->spawnGroundAnimal(isG ? ANIMAL_GOAT : ANIMAL_SHEEP); msg = isG ? "出現: ヤギ" : "出現: ヒツジ"; break; }
                    case 5:  scene->spawnGroundAnimal(ANIMAL_HORSE); break;
                    case 6:  scene->spawnAnimalFamily(ANIMAL_CHICKEN); break;
                    case 7:  scene->spawnGroundAnimal(ANIMAL_RABBIT); break;
                    case 8:  {
                        static uint8_t bsf = 0;
                        uint8_t m = bsf++ % 4;
                        if (m == 0)      { scene->spawnGroundAnimal(ANIMAL_BEAR);     msg = "出現: クマ"; }
                        else if (m == 1) { scene->spawnGroundAnimal(ANIMAL_SQUIRREL); msg = "出現: リス"; }
                        else if (m == 2) { scene->spawnAnimalFamily(-1);              msg = "出現: 動物の親子"; }
                        else             { scene->spawnAnimalPair(-1);                msg = "出現: 仲良し動物ペア (ハート!)"; }
                        break;
                    }
                    case 9:  scene->spawnBirdSpecies(BIRD_PIGEON, 3); break;
                    case 10: scene->spawnBirdSpecies(BIRD_SPARROW, 4); break;
                    case 11: scene->spawnBirdSpecies(BIRD_CROW, 3); break;
                    case 12: scene->spawnBirdSpecies(BIRD_UGUISU, 2); break;
                    case 13: scene->spawnBirdSpecies(BIRD_SWAN, 4); break;
                    case 14: {
                        static uint8_t owc = 0;
                        uint8_t m = owc++ % 3;
                        if (m == 0)      { scene->spawnOwl(-1);             msg = "出現: フクロウ (木に止まる/飛ぶ)"; }
                        else if (m == 1) { scene->spawnRainCritters(true);  msg = "出現: 雨のカエル＆カタツムリ!"; }
                        else             { scene->spawnPondTurtle();        msg = "出現: 池の亀 (岩で甲羅干し!)"; }
                        break;
                    }
                }
                showToast(msg);
                if (!debugKeepOpen) modalMode = UI_NONE;
                return true;
            }
        }
        int s2Y = bodyY + 292;
        int iw = (cw - 3 * 14) / 4, ih = 68;
        for (int i = 0; i < 8; ++i) {
            int r = i / 4, c = i % 4;
            if (hitRect(tx, ty, cx + c * (iw + 14) - 6, s2Y + 36 + r * (ih + 12) - 5, iw + 12, ih + 10)) {
                scene->spawnInsect((InsectType)i);
                showToast(String("出現: ") + DBG_INSECTS[i].label);
                if (!debugKeepOpen) modalMode = UI_NONE;
                return true;
            }
        }
    } else {
        int sw = (cw - 3 * 12) / 4, sh = 62;
        for (int i = 0; i < 12; ++i) {
            int r = i / 4, c = i % 4;
            if (hitRect(tx, ty, cx + c * (sw + 12) - 5, bodyY + 34 + r * (sh + 10) - 4, sw + 10, sh + 8)) {
                if (sound) {
                    switch (i) {
                        case 0: sound->triggerSfx(SFX_UGUISU_CALL, 1.0f); showToast("音: ウグイス (ホーホケキョ!)"); break;
                        case 1: {
                            static uint8_t bc = 0;
                            uint8_t m = bc++ % 3;
                            if (m == 0)      { sound->triggerSfx(SFX_CROW_CAW, 1.0f);      showToast("音: カラス (カーカー)"); }
                            else if (m == 1) { sound->triggerSfx(SFX_SPARROW_CHIRP, 1.0f); showToast("音: スズメ (チュンチュン)"); }
                            else             { sound->triggerSfx(SFX_PIGEON_COO, 1.0f);    showToast("音: ハト (ポッポー)"); }
                            break;
                        }
                        case 2: {
                            static uint8_t so = 0;
                            bool isOwl = ((so++ & 1) == 0);
                            sound->triggerSfx(isOwl ? SFX_OWL_HOOT : SFX_SWAN_CALL, 1.0f);
                            showToast(isOwl ? "音: フクロウ (ホーホー)" : "音: 白鳥");
                            break;
                        }
                        case 3: {
                            static uint8_t insIdx = 0;
                            bool isSuzu = ((insIdx++ & 1U) == 0);
                            sound->triggerSfx(isSuzu ? SFX_SUZUMUSHI : SFX_CRICKET, 1.0f);
                            showToast(isSuzu ? "虫の声: すずむし" : "虫の声: コオロギ", 1.6f);
                            break;
                        }
                        case 4: {
                            static uint8_t ci = 0;
                            bool isHig = ((ci++ & 1) == 0);
                            sound->triggerSfx(isHig ? SFX_HIGURASHI : SFX_CICADA_DAY, 1.0f);
                            showToast(isHig ? "音: ひぐらし" : "音: セミ (昼)");
                            break;
                        }
                        case 5:
                            sound->triggerSfx(SFX_FOX_YIP, 1.0f);
                            showToast("動物の声: キツネ (キャンッ・コンッ!)", 1.8f);
                            break;
                        case 6:
                            sound->triggerSfx(SFX_TANUKI, 1.0f);
                            showToast("動物の声: タヌキ (クッ…クゥーン…)", 1.8f);
                            break;
                        case 7: {
                            static uint8_t aIdx = 0;
                            static const SoundEffectId ASFX[7] = {
                                SFX_CAT_MEOW, SFX_DOG_BARK, SFX_SHEEP_BAA, SFX_HORSE_NEIGH,
                                SFX_CHICKEN_CLUCK, SFX_BEAR_GROWL, SFX_SQUIRREL_CHIRP
                            };
                            static const char* ANAMES[7] = {
                                "ねこ", "いぬ", "ひつじ・やぎ", "うま", "にわとり・ひよこ", "クマ", "リス"
                            };
                            sound->triggerSfx(ASFX[aIdx % 7], 1.0f);
                            showToast(String("動物の声: ") + ANAMES[aIdx % 7], 1.6f);
                            aIdx++;
                            break;
                        }
                        case 8: {
                            static uint8_t fc = 0;
                            bool isFrog = ((fc++ & 1) == 0);
                            sound->triggerSfx(isFrog ? SFX_FROG_CROAK : SFX_WIND_CHIME, 1.0f);
                            showToast(isFrog ? "音: カエル (ケロケロ!)" : "音: 夏の風鈴 (チリーン)");
                            break;
                        }
                        case 9: {
                            static uint8_t wfx = 0;
                            uint8_t m = wfx++ % 3;
                            if (m == 0)      { sound->triggerSfx(SFX_BOBBER_PLOP, 1.0f);   showToast("音: 釣りの浮きポチャン!"); }
                            else if (m == 1) { sound->triggerSfx(SFX_PUDDLE_SPLASH, 1.0f); showToast("音: 水たまりチャポン!"); }
                            else             { sound->triggerSfx(SFX_SNOW_PAT, 1.0f);      showToast("音: 雪を丸める音"); }
                            break;
                        }
                        case 10: {
                            static uint8_t lfx = 0;
                            uint8_t m = lfx++ % 3;
                            if (m == 0)      { sound->triggerSfx(SFX_DOOR_KNOCK, 1.0f);    showToast("音: 玄関ドアノック (コンコン)"); }
                            else if (m == 1) { sound->triggerSfx(SFX_CAR_DOOR, 1.0f);      showToast("音: 車のドア (バタン)"); }
                            else             { sound->triggerSfx(SFX_FRISBEE_THROW, 1.0f); showToast("音: フリスビー (シュッ!)"); }
                            break;
                        }
                        case 11: {
                            static uint8_t sfx = 0;
                            uint8_t m = sfx++ % 3;
                            if (m == 0)      { sound->triggerSfx(SFX_THUNDER, 1.0f);     showToast("音: 遠雷 (ゴロゴロ…)"); }
                            else if (m == 1) { sound->triggerSfx(SFX_RADIO_TAISO, 1.0f); showToast("音: ラジオ体操チャイム!"); }
                            else             { sound->triggerSfx(SFX_SANTA_BELLS, 1.0f); showToast("音: サンタの鈴 (シャンシャン!)"); }
                            break;
                        }
                    }
                }
                if (!debugKeepOpen) modalMode = UI_NONE;
                return true;
            }
        }
    }
    return false;
}

bool UiManager::handleSettingsTouch(int tx, int ty, bool isDragging) {
    const int ox = 44, oy = 28, ow = SCREEN_W - 88, oh = SCREEN_H - 56;
    const int navX = ox + 16, navY = oy + 16, navW = 244, navH = oh - 32;
    const int cx = navX + navW + 20;
    const int cy = oy + 18;
    const int cw = (ox + ow - 18) - cx;

    if (isDragging) {
        if (settingsTab == TAB_POWER) {
            if (hitRect(tx, ty, cx + 244, cy + 48, cw - 256, 54)) {
                float f = constrain((float)(tx - (cx + 256)) / (float)(cw - 278), 0.0f, 1.0f);
                settings->brightness = slider01ToBri(f, 255);
                M5.Display.setBrightness(settings->brightness);
                if (settings->brightness == 1) ledcWrite(22, 1);
                pendingSliderSave = true;
                return true;
            }
            if (hitRect(tx, ty, cx + 332, cy + 136, cw - 344, 56)) {
                float f = constrain((float)(tx - (cx + 344)) / (float)(cw - 366), 0.0f, 1.0f);
                settings->nightBrightness = slider01ToBri(f, 180);
                pendingSliderSave = true;
                return true;
            }
            int y2 = cy + 222;
            if (hitRect(tx, ty, cx + 332, y2 + 80, cw - 344, 56)) {
                float f = constrain((float)(tx - (cx + 344)) / (float)(cw - 366), 0.0f, 1.0f);
                settings->soundVolume = (uint8_t)constrain((int)roundf(f * 100.0f), 0, 100);
                if (settings->soundVolume > 0) settings->soundEnabled = true;
                pendingSliderSave = true;
                return true;
            }
        }
        return false;
    }

    // Outside modal or Save & Close button at bottom of Left Rail (generous padding!)
    if (!hitRect(tx, ty, ox, oy, ow, oh) || hitRect(tx, ty, navX + 6, navY + navH - 76, navW - 12, 70)) {
        settings->save();
        timeWifi->applyTimezone();
        settingsChanged = true;
        modalMode = UI_NONE;
        showToast("設定を保存しました", 1.5f);
        return true;
    }

    // Left Navigation Rail (5 icon+label categories — full-row zero-gap hitboxes for instant effortless switching!)
    for (int i = 0; i < 5; ++i) {
        int iy = navY + 66 + i * 74;
        if (hitRect(tx, ty, navX, iy, navW, 74)) {
            wifiClearConfirmUntilMs = 0;
            settingsTab = (SettingsTab)i;
            if (settingsTab == TAB_WIFI && timeWifi->getScannedNetworks().empty() && !timeWifi->isBusy()) {
                timeWifi->requestWifiScan();
            }
            return true;
        }
    }

    if (settingsTab == TAB_CLOCK) {
        int tzW = (cw - 48) / 3, tzH = 60;
        for (int i = 0; i < TIMEZONE_COUNT; ++i) {
            int r = i / 3, c = i % 3;
            if (hitRect(tx, ty, cx + 12 + c * (tzW + 8), cy + 53 + r * (tzH + 10), tzW + 8, tzH + 10)) {
                settings->timezoneIdx = i;
                timeWifi->applyTimezone();
                return true;
            }
        }
        int y2 = cy + 216, tileW = (cw - 44) / 2, tileH = 70;
        if (hitRect(tx, ty, cx + 10,         y2 + 53,  tileW + 10, tileH + 10)) { settings->use24Hour = !settings->use24Hour; return true; }
        if (hitRect(tx, ty, cx + 24 + tileW, y2 + 53,  tileW + 10, tileH + 10)) { settings->showSeconds = !settings->showSeconds; return true; }
        if (hitRect(tx, ty, cx + 10,         y2 + 133, tileW + 10, tileH + 10)) { settings->showStatusBar = !settings->showStatusBar; return true; }
        if (hitRect(tx, ty, cx + 24 + tileW, y2 + 133, tileW + 10, tileH + 10)) {
            settings->flipRotation = !settings->flipRotation;
            rotationChanged = true;
            return true;
        }
        int y3 = cy + 452;
        if (hitRect(tx, ty, cx + 8, y3 + 48, cw - 16, 86)) {
            int seg = constrain((tx - (cx + 16)) * 3 / (cw - 32), 0, 2);
            if (settings->resolutionMode != (uint8_t)seg) {
                settings->resolutionMode = (uint8_t)seg;
                resolutionChanged = true;
                showToast(String(resolutionLabelJa(settings->resolutionMode)) + " に変更しました", 1.8f);
            }
            return true;
        }
    } else if (settingsTab == TAB_WEATHER) {
        // 5-way Season Segmented Bar (generous full-card height hitbox so fingers never miss!)
        if (hitRect(tx, ty, cx + 8, cy + 48, cw - 16, 92)) {
            int seg = constrain((tx - (cx + 16)) * 5 / (cw - 32), 0, 4);
            settings->seasonOverride = (uint8_t)seg;
            return true;
        }
        int y2 = cy + 162, halfW = (cw - 44) / 2;
        // Toggle: Real-time weather
        if (hitRect(tx, ty, cx + 8, y2 + 50, halfW + 14, 88)) {
            settings->realWeatherEnabled = !settings->realWeatherEnabled;
            return true;
        }
        // Location source (includes label row above segmented bar -> tall 88px hitbox!)
        if (hitRect(tx, ty, cx + 22 + halfW, y2 + 50, halfW + 14, 88)) {
            int seg = constrain((tx - (cx + 28 + halfW)) * 2 / halfW, 0, 1);
            settings->useAutoLocation = (seg == 0);
            return true;
        }
        // Weather interval (includes label row above -> tall 94px hitbox!)
        if (hitRect(tx, ty, cx + 8, y2 + 142, halfW + 14, 98)) {
            int seg = constrain((tx - (cx + 16)) * 3 / halfW, 0, 2);
            static const uint16_t WVALS[3] = { 15, 30, 60 };
            settings->weatherIntervalMin = WVALS[seg];
            return true;
        }
        // NTP auto-sync interval (includes label row above -> tall 94px hitbox!)
        if (hitRect(tx, ty, cx + 22 + halfW, y2 + 142, halfW + 14, 98)) {
            int seg = constrain((tx - (cx + 28 + halfW)) * 4 / halfW, 0, 3);
            if (seg == 0) settings->autoNtpSync = false;
            else {
                settings->autoNtpSync = true;
                static const uint8_t NVALS[4] = { 12, 6, 12, 24 };
                settings->ntpIntervalHours = NVALS[seg];
            }
            return true;
        }
        int y3 = cy + 428;
        if (hitRect(tx, ty, cx + 8, y3 + 102, halfW + 14, 82)) {
            settings->save();
            if (timeWifi->requestTimeOnly()) showToast("NTP時刻の同期を開始しました");
            else showToast("「Wi-Fi接続」からネットワークを設定してください");
            return true;
        }
        if (hitRect(tx, ty, cx + 22 + halfW, y3 + 102, halfW + 14, 82)) {
            settings->save();
            if (timeWifi->requestWeatherOnly()) showToast("現在地の天気同期を開始しました");
            else showToast("「Wi-Fi接続」からネットワークを設定してください");
            return true;
        }
    } else if (settingsTab == TAB_POWER) {
        if (hitRect(tx, ty, cx + 236, cy + 40, cw - 244, 68)) {
            float f = constrain((float)(tx - (cx + 256)) / (float)(cw - 278), 0.0f, 1.0f);
            settings->brightness = slider01ToBri(f, 255);
            M5.Display.setBrightness(settings->brightness);
            if (settings->brightness == 1) ledcWrite(22, 1);
            settings->save();
            settingsChanged = true;
            return true;
        }
        if (hitRect(tx, ty, cx + 8, cy + 108, 324, 88)) {
            settings->nightAutoDim = !settings->nightAutoDim;
            settings->save();
            settingsChanged = true;
            return true;
        }
        if (hitRect(tx, ty, cx + 332, cy + 114, cw - 340, 82)) {
            float f = constrain((float)(tx - (cx + 344)) / (float)(cw - 366), 0.0f, 1.0f);
            settings->nightBrightness = slider01ToBri(f, 180);
            settings->save();
            settingsChanged = true;
            return true;
        }
        int y2 = cy + 222;
        if (hitRect(tx, ty, cx + 8, y2 + 52, 324, 86)) {
            settings->soundEnabled = !settings->soundEnabled;
            if (settings->soundEnabled && settings->soundVolume == 0) settings->soundVolume = 50;
            settings->save();
            settingsChanged = true;
            if (settings->soundEnabled && sound) sound->triggerSfx(SFX_BIRD_CHIRP, 0.7f);
            return true;
        }
        if (hitRect(tx, ty, cx + 332, y2 + 56, cw - 340, 84)) {
            float f = constrain((float)(tx - (cx + 344)) / (float)(cw - 366), 0.0f, 1.0f);
            settings->soundVolume = (uint8_t)constrain((int)roundf(f * 100.0f), 0, 100);
            if (settings->soundVolume > 0) settings->soundEnabled = true;
            settings->save();
            settingsChanged = true;
            if (sound && settings->soundEnabled) sound->triggerSfx(SFX_TAG_POP, 0.75f);
            return true;
        }
        int y3 = cy + 386, halfW = (cw - 44) / 2;
        if (hitRect(tx, ty, cx + 8, y3 + 50, halfW + 14, 86)) {
            settings->autoLightSensor = !settings->autoLightSensor;
            settings->save();
            settingsChanged = true;
            showToast(settings->autoLightSensor ? "外付照度センサー(Port.A DLight)を有効化" : "外付照度センサーをOFFにしました");
            return true;
        }
        if (hitRect(tx, ty, cx + 22 + halfW, y3 + 50, halfW + 14, 86)) {
            settings->lowBatteryEco = !settings->lowBatteryEco;
            settings->save();
            settingsChanged = true;
            return true;
        }
        if (hitRect(tx, ty, cx + 8, y3 + 144, halfW + 14, 84)) {
            int seg = constrain((tx - (cx + 16)) * 4 / halfW, 0, 3);
            static const uint16_t IDLE_VALS[4] = { 0, 1, 5, 15 };
            settings->idleDimMinutes = IDLE_VALS[seg];
            settings->save();
            settingsChanged = true;
            return true;
        }
    } else if (settingsTab == TAB_WIFI) {
        // Manual SSID / PASS / 2-step guarded Clear in top card (generous hitboxes!)
        if (hitRect(tx, ty, cx + cw - 314, cy + 58, 98, 74)) {
            wifiClearConfirmUntilMs = 0;
            openKeyboard("Wi-Fi SSIDを入力", settings->wifiSsid, false, false);
            return true;
        }
        if (hitRect(tx, ty, cx + cw - 214, cy + 58, 98, 74)) {
            wifiClearConfirmUntilMs = 0;
            openKeyboard("パスワード入力 → 接続: " + settings->wifiSsid, settings->wifiPass, true, settings->wifiSsid.length() > 0);
            return true;
        }
        if (hitRect(tx, ty, cx + cw - 114, cy + 58, 102, 74)) {
            if (settings->wifiSsid.length() == 0 && settings->wifiPass.length() == 0) {
                showToast("Wi-Fi情報はすでに未設定です", 1.5f);
                wifiClearConfirmUntilMs = 0;
                return true;
            }
            uint32_t nowMs = millis();
            if (wifiClearConfirmUntilMs != 0 && nowMs < wifiClearConfirmUntilMs) {
                wifiClearConfirmUntilMs = 0;
                settings->wifiSsid = "";
                settings->wifiPass = "";
                settings->wifiEverConnected = false;
                settings->lastWifiIp = "";
                settings->save();
                showToast("Wi-Fi接続情報をクリアしました", 2.0f);
            } else {
                wifiClearConfirmUntilMs = nowMs + 4000UL;
                showToast("もう一度「本当に削除?」を押すとWi-Fi情報を削除します", 3.5f);
            }
            return true;
        }
        wifiClearConfirmUntilMs = 0;
        // Rescan button (generous top-right tap zone!)
        int y2 = cy + 162;
        if (hitRect(tx, ty, cx + cw - 200, y2 - 2, 192, 54)) {
            wifiScrollOffset = 0;
            if (timeWifi->requestWifiScan()) showToast("周囲のWi-Fiをスキャン中...");
            return true;
        }
        // Network rows (zero vertical gap!)
        auto nets = timeWifi->getScannedNetworks();
        const int perPage = 6;
        int total = (int)nets.size();
        int maxShow = min(perPage, max(0, total - wifiScrollOffset));
        for (int i = 0; i < maxShow; ++i) {
            int idx = i + wifiScrollOffset;
            int ny = y2 + 54 + i * 56;
            if (hitRect(tx, ty, cx + 10, ny, cw - 20, 56)) {
                bool sameSsid = (settings->wifiSsid == nets[idx].ssid);
                settings->wifiSsid = nets[idx].ssid;
                if (nets[idx].secure) {
                    openKeyboard("パスワード入力 → 接続: " + nets[idx].ssid,
                                 sameSsid ? settings->wifiPass : "", true, true);
                } else {
                    settings->wifiPass = "";
                    settings->save();
                    timeWifi->requestNtpSync(true);
                    showToast(nets[idx].ssid + " に接続・天気＆時刻同期中...");
                }
                return true;
            }
        }
        if (total > perPage) {
            int navY = y2 + 394;
            if (hitRect(tx, ty, cx + 8, navY, 160, 60) && wifiScrollOffset > 0) {
                wifiScrollOffset = max(0, wifiScrollOffset - perPage);
                return true;
            }
            if (hitRect(tx, ty, cx + cw - 168, navY, 160, 60) && (wifiScrollOffset + perPage < total)) {
                wifiScrollOffset += perPage;
                return true;
            }
        }
    } else if (settingsTab == TAB_DEBUG) {
        int halfW = (cw - 44) / 2;
        if (hitRect(tx, ty, cx + 8, cy + 104, halfW + 14, 104)) {
            modalMode = UI_DEBUG;
            return true;
        }
        if (hitRect(tx, ty, cx + 22 + halfW, cy + 104, halfW + 14, 104)) {
            timeWifi->clearDebugTime();
            settings->seasonOverride = SEASON_AUTO;
            settings->save();
            RealWeatherData rw = timeWifi->getWeatherData();
            scene->restoreNormalState(rw.valid && settings->realWeatherEnabled, rw.weather, rw.windSpeedKmh, rw.temperatureC);
            showToast("通常モード (実時刻・現実の天気・自動季節) に戻しました", 2.4f);
            modalMode = UI_NONE;
            return true;
        }
    }
    return false;
}

void UiManager::openKeyboard(const String& title, const String& initial, bool isPass, bool autoConnect) {
    kbTitle = title;
    kbBuffer = initial;
    kbForPassword = isPass;
    kbAutoConnect = autoConnect;
    kbMaskText = false;
    kbShift = false;
    kbSymbols = false;
    modalMode = UI_KEYBOARD;
}

void UiManager::commitKeyboard() {
    if (kbForPassword) settings->wifiPass = kbBuffer;
    else               settings->wifiSsid = kbBuffer;
    settings->save();
    modalMode = UI_SETTINGS;
    settingsTab = TAB_WIFI;

    if (kbAutoConnect && settings->wifiSsid.length() > 0) {
        timeWifi->requestNtpSync(true);
        showToast(settings->wifiSsid + " に接続・天気＆時刻同期中...", 2.6f);
    } else {
        showToast(kbForPassword ? "パスワードを設定しました" : "SSIDを設定しました", 1.5f);
    }
}

bool UiManager::handleKeyboardTouch(int tx, int ty) {
    const int ox = 40, oy = 36, ow = SCREEN_W - 80, oh = SCREEN_H - 72;
    const int kw = (ow - 48 - 9 * 10) / 10;
    const int kh = 76;
    const int startX = ox + 24;
    const int startY = oy + 142;

    if (kbForPassword && hitRect(tx, ty, ox + ow - 220, oy + 12, 196, 42)) {
        kbMaskText = !kbMaskText;
        return true;
    }

    for (int c = 0; c < 10; ++c) {
        if (hitRect(tx, ty, startX + c * (kw + 10) - 5, startY - 5, kw + 10, kh + 10)) {
            if (kbBuffer.length() < 64) kbBuffer += KB_NUMS[c];
            return true;
        }
    }
    for (int r = 0; r < 3; ++r) {
        int y = startY + (r + 1) * (kh + 10);
        for (int c = 0; c < 10; ++c) {
            if (hitRect(tx, ty, startX + c * (kw + 10) - 5, y - 5, kw + 10, kh + 10)) {
                if (kbBuffer.length() < 64) {
                    const char* ch = kbSymbols ? KB_SYMS[r][c] : (kbShift ? KB_UPPER[r][c] : KB_LOWER[r][c]);
                    kbBuffer += ch;
                }
                return true;
            }
        }
    }

    int ctrlY = startY + 4 * (kh + 10) + 6;
    if (hitRect(tx, ty, startX - 5,       ctrlY - 5, 160, 84)) { kbShift = !kbShift; kbSymbols = false; return true; }
    if (hitRect(tx, ty, startX + 157,     ctrlY - 5, 150, 84)) { kbSymbols = !kbSymbols; return true; }
    if (hitRect(tx, ty, startX + 309,     ctrlY - 5, 230, 84)) { if (kbBuffer.length() < 64) kbBuffer += " "; return true; }
    if (hitRect(tx, ty, startX + 541,     ctrlY - 5, 150, 84)) { if (kbBuffer.length() > 0) kbBuffer.remove(kbBuffer.length() - 1); return true; }
    if (hitRect(tx, ty, startX + 693,     ctrlY - 5, 130, 84)) { kbBuffer = ""; return true; }
    if (hitRect(tx, ty, startX + 825,     ctrlY - 5, 155, 84)) { modalMode = UI_SETTINGS; return true; }
    if (hitRect(tx, ty, startX + 982,     ctrlY - 5, ow - 48 - 982 + 5, 84)) { commitKeyboard(); return true; }
    return false;
}
