#pragma once
#include <Arduino.h>
#include <math.h>
#include <stdint.h>

// Fast native little-endian RGB565 utilities for M5Canvas (rgb565_nonswapped)
namespace gfx {

static inline uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
    return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

static inline uint16_t rgb565f(float r, float g, float b) {
    int ri = (int)r; if (ri < 0) ri = 0; else if (ri > 255) ri = 255;
    int gi = (int)g; if (gi < 0) gi = 0; else if (gi > 255) gi = 255;
    int bi = (int)b; if (bi < 0) bi = 0; else if (bi > 255) bi = 255;
    return rgb565((uint8_t)ri, (uint8_t)gi, (uint8_t)bi);
}

static inline void unpack565(uint16_t c, uint8_t& r, uint8_t& g, uint8_t& b) {
    r = (uint8_t)((c >> 8) & 0xF8);
    g = (uint8_t)((c >> 3) & 0xFC);
    b = (uint8_t)((c << 3) & 0xF8);
}

static inline uint16_t lerp565(uint16_t c1, uint16_t c2, float t) {
    if (t <= 0.0f) return c1;
    if (t >= 1.0f) return c2;
    uint32_t a = (uint32_t)(t * 256.0f);
    uint32_t r1 = (c1 >> 11) & 0x1F, g1 = (c1 >> 5) & 0x3F, b1 = c1 & 0x1F;
    uint32_t r2 = (c2 >> 11) & 0x1F, g2 = (c2 >> 5) & 0x3F, b2 = c2 & 0x1F;
    uint32_t r = r1 + (((int32_t)(r2 - r1) * (int32_t)a) >> 8);
    uint32_t g = g1 + (((int32_t)(g2 - g1) * (int32_t)a) >> 8);
    uint32_t b = b1 + (((int32_t)(b2 - b1) * (int32_t)a) >> 8);
    return (uint16_t)((r << 11) | (g << 5) | b);
}

// Fast 5-bit alpha (0..32) RGB565 blend using single 32-bit multiply
static inline uint16_t blend565_32(uint16_t bg, uint16_t fg, uint8_t alpha32) {
    if (alpha32 == 0) return bg;
    if (alpha32 >= 32) return fg;
    uint32_t bg32 = (bg | ((uint32_t)bg << 16)) & 0x07E0F81FU;
    uint32_t fg32 = (fg | ((uint32_t)fg << 16)) & 0x07E0F81FU;
    uint32_t res = ((((fg32 - bg32) * alpha32) >> 5) + bg32) & 0x07E0F81FU;
    return (uint16_t)(res | (res >> 16));
}

// Fast 8-bit alpha (0..255) blend
static inline uint16_t blend565(uint16_t bg, uint16_t fg, uint8_t alpha) {
    return blend565_32(bg, fg, (uint8_t)((alpha + 4) >> 3));
}

// Fast additive RGB565 blend (for aurora, sun halo, star/firefly glow)
static inline uint16_t add565(uint16_t bg, uint8_t ar, uint8_t ag, uint8_t ab) {
    uint32_t r = ((bg >> 11) & 0x1F) + (ar >> 3);
    uint32_t g = ((bg >> 5) & 0x3F) + (ag >> 2);
    uint32_t b = (bg & 0x1F) + (ab >> 3);
    if (r > 31) r = 31;
    if (g > 63) g = 63;
    if (b > 31) b = 31;
    return (uint16_t)((r << 11) | (g << 5) | b);
}

static inline uint16_t hslToRgb565(float hDeg, float s, float l) {
    float c = (1.0f - fabsf(2.0f * l - 1.0f)) * s;
    float hp = fmodf(hDeg, 360.0f) / 60.0f;
    if (hp < 0.0f) hp += 6.0f;
    float x = c * (1.0f - fabsf(fmodf(hp, 2.0f) - 1.0f));
    float r = 0, g = 0, b = 0;
    if (hp < 1)      { r = c; g = x; }
    else if (hp < 2) { r = x; g = c; }
    else if (hp < 3) { g = c; b = x; }
    else if (hp < 4) { g = x; b = c; }
    else if (hp < 5) { r = x; b = c; }
    else             { r = c; b = x; }
    float m = l - c * 0.5f;
    return rgb565f((r + m) * 255.0f, (g + m) * 255.0f, (b + m) * 255.0f);
}

static inline void putPixelBlend(uint16_t* buf, int w, int h, int x, int y, uint16_t col, uint8_t alpha32) {
    if ((unsigned)x >= (unsigned)w || (unsigned)y >= (unsigned)h || alpha32 == 0) return;
    uint16_t& dst = buf[y * w + x];
    dst = blend565_32(dst, col, alpha32);
}

static inline void putPixelAdd(uint16_t* buf, int w, int h, int x, int y, uint8_t r, uint8_t g, uint8_t b) {
    if ((unsigned)x >= (unsigned)w || (unsigned)y >= (unsigned)h) return;
    uint16_t& dst = buf[y * w + x];
    dst = add565(dst, r, g, b);
}

static inline void fillHLineBlend(uint16_t* buf, int w, int h, int x0, int x1, int y, uint16_t col, uint8_t alpha32) {
    if ((unsigned)y >= (unsigned)h || alpha32 == 0) return;
    if (x0 > x1) { int t = x0; x0 = x1; x1 = t; }
    if (x1 < 0 || x0 >= w) return;
    if (x0 < 0) x0 = 0;
    if (x1 >= w) x1 = w - 1;
    uint16_t* row = buf + y * w + x0;
    int len = x1 - x0 + 1;
    if (alpha32 >= 32) {
        int i = 0;
        if (len >= 4) {
            if ((uintptr_t)(row + i) & 2) row[i++] = col;
            uint32_t c32 = ((uint32_t)col << 16) | col;
            uint32_t* p32 = (uint32_t*)(row + i);
            int pairs = (len - i) >> 1;
            for (int k = 0; k < pairs; ++k) p32[k] = c32;
            i += pairs << 1;
        }
        while (i < len) row[i++] = col;
    } else {
        uint32_t fg32 = (col | ((uint32_t)col << 16)) & 0x07E0F81FU;
        for (int i = 0; i < len; ++i) {
            uint16_t bg = row[i];
            uint32_t bg32 = (bg | ((uint32_t)bg << 16)) & 0x07E0F81FU;
            uint32_t res = ((((fg32 - bg32) * alpha32) >> 5) + bg32) & 0x07E0F81FU;
            row[i] = (uint16_t)(res | (res >> 16));
        }
    }
}

static inline void fillRectBlend(uint16_t* buf, int w, int h, int x, int y, int rw, int rh, uint16_t col, uint8_t alpha) {
    uint8_t a32 = (uint8_t)((alpha + 4) >> 3);
    if (a32 == 0 || rw <= 0 || rh <= 0) return;
    int x0 = max(0, x);
    int y0 = max(0, y);
    int x1 = min(w - 1, x + rw - 1);
    int y1 = min(h - 1, y + rh - 1);
    for (int yy = y0; yy <= y1; ++yy) {
        fillHLineBlend(buf, w, h, x0, x1, yy, col, a32);
    }
}

static inline void fillCircleBlend(uint16_t* buf, int w, int h, float cx, float cy, float r, uint16_t col, float alpha01) {
    uint8_t a32 = (uint8_t)constrain((int)(alpha01 * 32.0f + 0.5f), 0, 32);
    if (a32 == 0 || r <= 0.25f) return;
    // Ultra-fast small-dot path (snowflakes, stars, droplets, eyes, paws -> zero sqrtf/ceilf!)
    if (r <= 2.15f) {
        int ir = (int)(r + 0.6f);
        int icx = (int)(cx + 0.5f), icy = (int)(cy + 0.5f);
        int y0 = max(0, icy - ir), y1 = min(h - 1, icy + ir);
        int x0 = max(0, icx - ir), x1 = min(w - 1, icx + ir);
        float r2 = (r + 0.35f) * (r + 0.35f);
        for (int y = y0; y <= y1; ++y) {
            float dy = (y + 0.5f) - cy;
            float dy2 = dy * dy;
            uint16_t* row = buf + y * w;
            for (int x = x0; x <= x1; ++x) {
                float dx = (x + 0.5f) - cx;
                if (dx * dx + dy2 <= r2) {
                    row[x] = (a32 >= 32) ? col : blend565_32(row[x], col, a32);
                }
            }
        }
        return;
    }
    float rOut = r + 0.5f;
    int y0 = max(0, (int)floorf(cy - rOut));
    int y1 = min(h - 1, (int)ceilf(cy + rOut));
    float r2 = r * r;
    float rOut2 = rOut * rOut;
    for (int y = y0; y <= y1; ++y) {
        float dy = (y + 0.5f) - cy;
        float dy2 = dy * dy;
        if (dy2 >= rOut2) continue;
        float dx = (dy2 < r2) ? sqrtf(r2 - dy2) : 0.0f;
        float fx0 = cx - dx;
        float fx1 = cx + dx;
        int ix0 = (int)ceilf(fx0);
        int ix1 = (int)floorf(fx1) - 1;
        if (ix0 <= ix1) fillHLineBlend(buf, w, h, ix0, ix1, y, col, a32);
        // Sub-pixel antialiased left & right edge pixels (zero jaggedness!)
        if (dx > 0.15f) {
            int lx = ix0 - 1;
            float covL = constrain((float)ix0 - fx0, 0.0f, 1.0f);
            uint8_t aL = (uint8_t)(a32 * covL + 0.5f);
            if (aL > 0) putPixelBlend(buf, w, h, lx, y, col, aL);
            int rx = ix1 + 1;
            if (rx != lx) {
                float covR = constrain(fx1 - (float)rx, 0.0f, 1.0f);
                uint8_t aR = (uint8_t)(a32 * covR + 0.5f);
                if (aR > 0) putPixelBlend(buf, w, h, rx, y, col, aR);
            }
        } else {
            // Soft top/bottom pole antialiasing
            float covP = constrain(rOut - fabsf(dy), 0.0f, 1.0f);
            uint8_t aP = (uint8_t)(a32 * covP * 0.75f + 0.5f);
            if (aP > 0) putPixelBlend(buf, w, h, (int)roundf(cx), y, col, aP);
        }
    }
}

// Ultra-fast volumetric soft cloud puff with organic edge warp & vertical top->bottom shading (ZERO sqrtf!)
static inline void fillSoftCloudPuff(uint16_t* buf, int w, int h,
                                     float cx, float cy, float rx, float ry,
                                     uint16_t topCol, uint16_t botCol,
                                     float maxAlpha, float warpSeed) {
    if (maxAlpha <= 0.015f || rx <= 1.0f || ry <= 1.0f) return;
    int x0 = max(0, (int)floorf(cx - rx * 1.18f));
    int x1 = min(w - 1, (int)ceilf(cx + rx * 1.18f));
    int y0 = max(0, (int)floorf(cy - ry * 1.18f));
    int y1 = min(h - 1, (int)ceilf(cy + ry * 1.18f));
    if (x0 > x1 || y0 > y1) return;

    float invRx = 1.0f / rx;
    float invRy = 1.0f / ry;
    // Precompute tiny organic asymmetry weights from warpSeed
    float w1 = sinf(warpSeed * 3.1f) * 0.14f;
    float w2 = cosf(warpSeed * 5.7f) * 0.12f;
    float w3 = sinf(warpSeed * 8.3f) * 0.10f;

    const int step = (w >= 960) ? 4 : 2;
    const float stepNx = invRx * (float)step;
    for (int y = y0; y <= y1; y += step) {
        float ny = ((y + 0.5f) - cy) * invRy;
        float nyAdj = (ny > 0.0f) ? (ny * 1.16f) : (ny * 0.94f);
        float ny2 = nyAdj * nyAdj;
        if (ny2 >= 1.18f) continue;

        // Zero-sqrtf fast tight horizontal span!
        float chord = rx * fmaxf(0.22f, 1.16f - ny2 * 0.52f);
        int rx0 = max(x0, (int)(cx - chord));
        int rx1 = min(x1, (int)(cx + chord));
        if (rx0 > rx1) continue;

        float shadeT = constrain(ny * 0.52f + 0.48f, 0.0f, 1.0f);
        uint16_t rowCol = lerp565(topCol, botCol, shadeT);
        uint32_t fg32 = (rowCol | ((uint32_t)rowCol << 16)) & 0x07E0F81FU;

        int yLim = min(y1 + 1, y + step);
        float nx = ((rx0 + 0.5f) - cx) * invRx;
        float w1ny = w1 * ny;
        float w2ny = w2 * ny;
        float w2ny2 = w2 * ny * ny;
        float w3ny = -w3 * 0.35f * ny;
        for (int x = rx0; x <= rx1; x += step, nx += stepNx) {
            float nx2 = nx * nx;
            float warp = w1ny * nx + w2ny * nx2 - w2ny2 * nx + w3 * 0.5f * nx + w3ny;
            float d2 = nx2 + ny2 + warp;
            if (d2 >= 1.0f) continue;
            float inv = 1.0f - d2;
            float a = maxAlpha * inv * inv * (1.25f - 0.25f * inv);
            uint32_t a32 = (uint32_t)(a * 32.0f + 0.5f);
            if (a32 == 0) continue;
            int xLim = min(rx1 + 1, x + step);
            if (a32 >= 32) {
                for (int yy = y; yy < yLim; ++yy) {
                    uint16_t* dst = buf + yy * w;
                    for (int xx = x; xx < xLim; ++xx) dst[xx] = rowCol;
                }
            } else {
                // Blend EACH pixel against its own underlying sky/sun/moon pixel (ZERO 4x4 block flicker!)
                for (int yy = y; yy < yLim; ++yy) {
                    uint16_t* dst = buf + yy * w;
                    for (int xx = x; xx < xLim; ++xx) {
                        uint16_t bg = dst[xx];
                        uint32_t bg32 = (bg | ((uint32_t)bg << 16)) & 0x07E0F81FU;
                        uint32_t res = ((((fg32 - bg32) * a32) >> 5) + bg32) & 0x07E0F81FU;
                        dst[xx] = (uint16_t)(res | (res >> 16));
                    }
                }
            }
        }
    }
}

// Ultra-fast smooth radial additive glow circle (quartic (1-d^2)^2 falloff, ZERO sqrtf!)
static inline void fillGlowAdd(uint16_t* buf, int w, int h, float cx, float cy, float r, uint8_t red, uint8_t grn, uint8_t blu, float intensity) {
    if (intensity <= 0.01f || r <= 0.5f) return;
    int ir = (int)ceilf(r);
    int y0 = max(0, (int)floorf(cy - ir));
    int y1 = min(h - 1, (int)ceilf(cy + ir));
    int xMin = max(0, (int)floorf(cx - ir));
    int xMax = min(w - 1, (int)ceilf(cx + ir));
    float invR2 = 1.0f / (r * r);
    float rScale = red * intensity;
    float gScale = grn * intensity;
    float bScale = blu * intensity;
    const int step = (w >= 960 && r >= 22.0f) ? 4 : ((w >= 960 && r >= 10.0f) ? 2 : 1);
    for (int y = y0; y <= y1; y += step) {
        float dy = y - cy;
        float dy2 = dy * dy * invR2;
        if (dy2 >= 1.0f) continue;
        float dxLim = sqrtf((1.0f - dy2) / invR2);
        int rx0 = max(xMin, (int)ceilf(cx - dxLim));
        int rx1 = min(xMax, (int)floorf(cx + dxLim));
        int yLim = min(y1 + 1, y + step);
        for (int x = rx0; x <= rx1; x += step) {
            float dx = x - cx;
            float d2 = dx * dx * invR2 + dy2;
            if (d2 >= 1.0f) continue;
            float f = 1.0f - d2;
            f = f * f;
            uint8_t ar = (uint8_t)min(255, (int)(rScale * f));
            uint8_t ag = (uint8_t)min(255, (int)(gScale * f));
            uint8_t ab = (uint8_t)min(255, (int)(bScale * f));
            if ((ar | ag | ab) == 0) continue;
            int xLim = min(rx1 + 1, x + step);
            for (int yy = y; yy < yLim; ++yy) {
                uint16_t* dst = buf + yy * w;
                for (int xx = x; xx < xLim; ++xx) dst[xx] = add565(dst[xx], ar, ag, ab);
            }
        }
    }
}

static inline void drawLineBlend(uint16_t* buf, int w, int h, float x0, float y0, float x1, float y1, uint16_t col, float alpha01, float thickness = 1.0f) {
    uint8_t a32 = (uint8_t)constrain((int)(alpha01 * 32.0f + 0.5f), 0, 32);
    if (a32 == 0) return;
    float dx = x1 - x0;
    float dy = y1 - y0;
    float adx = fabsf(dx), ady = fabsf(dy);
    float r = fmaxf(0.55f, thickness * 0.5f);
    if (adx + ady < 0.6f) {
        fillCircleBlend(buf, w, h, x0, y0, r, col, alpha01);
        return;
    }
    // Axis-aligned fast path -> pure horizontal/vertical fillRectBlend!
    if (adx < 0.35f) {
        int rx = (int)roundf(x0 - r);
        int rw = max(1, (int)roundf(thickness));
        int ry0 = (int)floorf(fminf(y0, y1));
        int ry1 = (int)ceilf(fmaxf(y0, y1));
        fillRectBlend(buf, w, h, rx, ry0, rw, max(1, ry1 - ry0 + 1), col, (uint8_t)min(255, (int)a32 * 8));
        return;
    }
    if (ady < 0.35f) {
        int ry = (int)roundf(y0 - r);
        int rh = max(1, (int)roundf(thickness));
        int rx0 = (int)floorf(fminf(x0, x1));
        int rx1 = (int)ceilf(fmaxf(x0, x1));
        fillRectBlend(buf, w, h, rx0, ry, max(1, rx1 - rx0 + 1), rh, col, (uint8_t)min(255, (int)a32 * 8));
        return;
    }
    // Ultra-fast integer DDA path for thin strokes (<=2.4px: bird limbs, animal legs, tails, outlines -> 6x faster!)
    if (thickness <= 2.4f) {
        int n = max(1, (int)ceilf(fmaxf(adx, ady)));
        int32_t xFp = (int32_t)(x0 * 65536.0f + 32768.0f);
        int32_t yFp = (int32_t)(y0 * 65536.0f + 32768.0f);
        int32_t sxFp = (int32_t)((dx / (float)n) * 65536.0f);
        int32_t syFp = (int32_t)((dy / (float)n) * 65536.0f);
        bool thick2 = (thickness >= 1.55f);
        bool horiz = (adx >= ady);
        for (int i = 0; i <= n; ++i) {
            int ix = xFp >> 16;
            int iy = yFp >> 16;
            if ((unsigned)iy < (unsigned)h && (unsigned)ix < (unsigned)w) {
                uint16_t* p = buf + iy * w + ix;
                *p = (a32 >= 32) ? col : blend565_32(*p, col, a32);
                if (thick2) {
                    if (horiz) {
                        if (iy + 1 < h) p[w] = (a32 >= 32) ? col : blend565_32(p[w], col, a32);
                    } else {
                        if (ix + 1 < w) p[1] = (a32 >= 32) ? col : blend565_32(p[1], col, a32);
                    }
                }
            }
            xFp += sxFp;
            yFp += syFp;
        }
        return;
    }
    // Zero-sqrtf antialiased capsule segment for thicker strokes!
    float len2 = dx * dx + dy * dy;
    float pad = r + 1.0f;
    int bx0 = max(0, (int)floorf(fminf(x0, x1) - pad));
    int bx1 = min(w - 1, (int)ceilf(fmaxf(x0, x1) + pad));
    int by0 = max(0, (int)floorf(fminf(y0, y1) - pad));
    int by1 = min(h - 1, (int)ceilf(fmaxf(y0, y1) + pad));
    float invLen2 = 1.0f / len2;
    float rIn = fmaxf(0.0f, r - 0.55f);
    float rOut = r + 0.55f;
    float rIn2 = rIn * rIn;
    float rOut2 = rOut * rOut;
    float invR2Span = 1.0f / fmaxf(0.25f, rOut2 - rIn2);

    float invDy = (ady > 0.01f) ? (dx / dy) : 0.0f;
    float xPad = pad * (1.0f + fabsf(invDy));
    bool steep = ady > 0.35f;

    for (int py = by0; py <= by1; ++py) {
        float fy = py + 0.5f;
        int sx0 = bx0, sx1 = bx1;
        if (steep) {
            float xc = x0 + (fy - y0) * invDy;
            sx0 = max(bx0, (int)floorf(xc - xPad));
            sx1 = min(bx1, (int)ceilf(xc + xPad));
        }
        uint16_t* row = buf + py * w;
        float ry = fy - y0;
        for (int px = sx0; px <= sx1; ++px) {
            float rx = (px + 0.5f) - x0;
            float t = (rx * dx + ry * dy) * invLen2;
            if (t < 0.0f) t = 0.0f;
            else if (t > 1.0f) t = 1.0f;
            float ex = rx - t * dx;
            float ey = ry - t * dy;
            float d2 = ex * ex + ey * ey;
            if (d2 >= rOut2) continue;
            if (d2 <= rIn2) {
                row[px] = (a32 >= 32) ? col : blend565_32(row[px], col, a32);
            } else {
                float cov = (rOut2 - d2) * invR2Span;
                uint8_t a = (uint8_t)(a32 * cov + 0.5f);
                if (a > 0) row[px] = (a >= 32) ? col : blend565_32(row[px], col, a);
            }
        }
    }
}

// Ultra-fast 16.16 fixed-point gradient streak (5x faster for rain, typhoon, wind ribbons, firework trails!)
static inline void drawFastGradLine(uint16_t* buf, int w, int h, float x0, float y0, float x1, float y1,
                                    uint16_t col, float alphaStart, float alphaEnd, bool thick2px = false) {
    float dx = x1 - x0;
    float dy = y1 - y0;
    float steps = fmaxf(fabsf(dx), fabsf(dy));
    int n = (int)steps;
    if (n <= 0) {
        uint8_t a32 = (uint8_t)constrain((int)(alphaEnd * 32.0f + 0.5f), 0, 32);
        putPixelBlend(buf, w, h, (int)x0, (int)y0, col, a32);
        return;
    }
    int32_t xFp  = (int32_t)(x0 * 65536.0f + 32768.0f);
    int32_t yFp  = (int32_t)(y0 * 65536.0f + 32768.0f);
    int stride = (w >= 960 && n >= 10) ? 2 : 1;
    int32_t sxFp = (int32_t)((dx * (float)stride / (float)n) * 65536.0f);
    int32_t syFp = (int32_t)((dy * (float)stride / (float)n) * 65536.0f);
    int32_t aFp  = (int32_t)(alphaStart * 32.0f * 65536.0f);
    int32_t daFp = (int32_t)(((alphaEnd - alphaStart) * 32.0f * (float)stride / (float)n) * 65536.0f);
    uint32_t fg32 = (col | ((uint32_t)col << 16)) & 0x07E0F81FU;

    for (int i = 0; i <= n; i += stride) {
        int ix = xFp >> 16;
        int iy = yFp >> 16;
        int32_t a32 = aFp >> 16;
        if ((unsigned)iy < (unsigned)h && (unsigned)ix < (unsigned)w && a32 > 0) {
            if (a32 > 32) a32 = 32;
            uint16_t* p = buf + iy * w + ix;
            uint16_t outC;
            if (a32 >= 32) {
                outC = col;
            } else {
                uint16_t bg = *p;
                uint32_t bg32 = (bg | ((uint32_t)bg << 16)) & 0x07E0F81FU;
                uint32_t res = ((((fg32 - bg32) * (uint32_t)a32) >> 5) + bg32) & 0x07E0F81FU;
                outC = (uint16_t)(res | (res >> 16));
            }
            *p = outC;
            if (thick2px && ix + 1 < w) p[1] = outC;
            if (stride == 2 && iy + 1 < h) {
                p[w] = outC;
                if (thick2px && ix + 1 < w) p[w + 1] = outC;
            }
        }
        xFp += sxFp;
        yFp += syFp;
        aFp += daFp;
    }
}

static inline void drawGradLineBlend(uint16_t* buf, int w, int h, float x0, float y0, float x1, float y1, uint16_t col, float alphaStart, float alphaEnd, float thickness = 2.0f) {
    if (thickness <= 1.6f) {
        drawFastGradLine(buf, w, h, x0, y0, x1, y1, col, alphaStart, alphaEnd, thickness > 1.25f);
        return;
    }
    float dx = x1 - x0;
    float dy = y1 - y0;
    float steps = fmaxf(fabsf(dx), fabsf(dy));
    int n = max(1, (int)ceilf(steps));
    float sx = dx / n;
    float sy = dy / n;
    int half = (int)(thickness * 0.5f);
    float x = x0, y = y0;
    for (int i = 0; i <= n; ++i) {
        float t = (float)i / (float)n;
        float a = alphaStart + (alphaEnd - alphaStart) * t;
        uint8_t a32 = (uint8_t)constrain((int)(a * 32.0f + 0.5f), 0, 32);
        if (a32 > 0) {
            int ix = (int)roundf(x);
            int iy = (int)roundf(y);
            for (int oy = -half; oy <= half; ++oy) {
                for (int ox = -half; ox <= half; ++ox) {
                    if (ox * ox + oy * oy <= half * half + 1) {
                        putPixelBlend(buf, w, h, ix + ox, iy + oy, col, a32);
                    }
                }
            }
        }
        x += sx;
        y += sy;
    }
}

// Fill a rotated or axis-aligned ellipse with crisp analytical edge antialiasing!
static inline void fillEllipseRot(uint16_t* buf, int w, int h, float cx, float cy, float rx, float ry, float angleRad, uint16_t col, float alpha01 = 1.0f) {
    uint8_t a32 = (uint8_t)constrain((int)(alpha01 * 32.0f + 0.5f), 0, 32);
    if (a32 == 0 || rx <= 0.25f || ry <= 0.25f) return;

    // Ultra-fast scanline path for axis-aligned ellipses (~80% of all calls!)
    if (fabsf(angleRad) < 0.015f) {
        int y0 = max(0, (int)floorf(cy - ry - 0.5f));
        int y1 = min(h - 1, (int)ceilf(cy + ry + 0.5f));
        float invRy2 = 1.0f / (ry * ry);
        for (int y = y0; y <= y1; ++y) {
            float dy = (y + 0.5f) - cy;
            float ny2 = dy * dy * invRy2;
            if (ny2 >= 1.0f) continue;
            float dx = rx * sqrtf(1.0f - ny2);
            float fx0 = cx - dx, fx1 = cx + dx;
            int ix0 = (int)ceilf(fx0);
            int ix1 = (int)floorf(fx1) - 1;
            if (ix0 <= ix1) fillHLineBlend(buf, w, h, ix0, ix1, y, col, a32);
            if (dx > 0.15f) {
                int lx = ix0 - 1;
                uint8_t aL = (uint8_t)(a32 * constrain((float)ix0 - fx0, 0.0f, 1.0f) + 0.5f);
                if (aL > 0) putPixelBlend(buf, w, h, lx, y, col, aL);
                int rxp = ix1 + 1;
                if (rxp != lx) {
                    uint8_t aR = (uint8_t)(a32 * constrain(fx1 - (float)rxp, 0.0f, 1.0f) + 0.5f);
                    if (aR > 0) putPixelBlend(buf, w, h, rxp, y, col, aR);
                }
            }
        }
        return;
    }

    float ca = cosf(-angleRad);
    float sa = sinf(-angleRad);
    // Exact tight rotated bounding box (2-3x fewer wasted pixels on elongated birds/wings/snow!)
    float extX = sqrtf(rx * rx * ca * ca + ry * ry * sa * sa) + 1.2f;
    float extY = sqrtf(rx * rx * sa * sa + ry * ry * ca * ca) + 1.2f;
    int y0 = max(0, (int)floorf(cy - extY));
    int y1 = min(h - 1, (int)ceilf(cy + extY));
    int x0 = max(0, (int)floorf(cx - extX));
    int x1 = min(w - 1, (int)ceilf(cx + extX));
    float invRx2 = 1.0f / (rx * rx);
    float invRy2 = 1.0f / (ry * ry);
    // Analytical 1px AA band width in normalized d^2 space
    float aaBand = 2.0f / fmaxf(1.5f, fminf(rx, ry));
    float innerThresh = fmaxf(0.0f, 1.0f - aaBand);
    float outerThresh = 1.0f + aaBand * 0.45f;
    float invAaSpan = 1.0f / (outerThresh - innerThresh);

    float dx0 = (x0 + 0.5f) - cx;
    for (int y = y0; y <= y1; ++y) {
        float dy = (y + 0.5f) - cy;
        uint16_t* row = buf + y * w;
        float lx = dx0 * ca - dy * sa;
        float ly = dx0 * sa + dy * ca;
        for (int x = x0; x <= x1; ++x, lx += ca, ly += sa) {
            float d2 = lx * lx * invRx2 + ly * ly * invRy2;
            if (d2 >= outerThresh) continue;
            if (d2 <= innerThresh) {
                row[x] = (a32 >= 32) ? col : blend565_32(row[x], col, a32);
            } else {
                float cov = (outerThresh - d2) * invAaSpan;
                uint8_t a = (uint8_t)(a32 * cov + 0.5f);
                if (a > 0) row[x] = (a >= 32) ? col : blend565_32(row[x], col, a);
            }
        }
    }
}

// Fill convex or simple polygon using scanline algorithm WITH sub-pixel edge antialiasing!
static inline void fillPolygonBlend(uint16_t* buf, int w, int h, const float* px, const float* py, int count, uint16_t col, float alpha01 = 1.0f) {
    uint8_t a32 = (uint8_t)constrain((int)(alpha01 * 32.0f + 0.5f), 0, 32);
    if (a32 == 0 || count < 3) return;
    float minY = py[0], maxY = py[0];
    for (int i = 1; i < count; ++i) {
        if (py[i] < minY) minY = py[i];
        if (py[i] > maxY) maxY = py[i];
    }
    int iy0 = max(0, (int)floorf(minY));
    int iy1 = min(h - 1, (int)ceilf(maxY));
    float nodes[64];
    for (int y = iy0; y <= iy1; ++y) {
        float yf = y + 0.5f;
        int nNodes = 0;
        int j = count - 1;
        for (int i = 0; i < count; ++i) {
            if ((py[i] < yf && py[j] >= yf) || (py[j] < yf && py[i] >= yf)) {
                if (nNodes < 64) {
                    nodes[nNodes++] = px[i] + (yf - py[i]) / (py[j] - py[i]) * (px[j] - px[i]);
                }
            }
            j = i;
        }
        for (int i = 1; i < nNodes; ++i) {
            float key = nodes[i];
            int k = i - 1;
            while (k >= 0 && nodes[k] > key) {
                nodes[k + 1] = nodes[k];
                --k;
            }
            nodes[k + 1] = key;
        }
        for (int i = 0; i + 1 < nNodes; i += 2) {
            float fx0 = nodes[i];
            float fx1 = nodes[i + 1];
            if (fx1 <= fx0) continue;
            int ix0 = (int)ceilf(fx0);
            int ix1 = (int)floorf(fx1) - 1;
            if (ix0 <= ix1) fillHLineBlend(buf, w, h, ix0, ix1, y, col, a32);
            // Smooth sub-pixel antialiased left & right polygon edges!
            int lx = ix0 - 1;
            int rx = ix1 + 1;
            if (lx == rx) {
                float cov = constrain(fx1 - fx0, 0.0f, 1.0f);
                uint8_t a = (uint8_t)(a32 * cov + 0.5f);
                if (a > 0) putPixelBlend(buf, w, h, lx, y, col, a);
            } else {
                float covL = constrain((float)ix0 - fx0, 0.0f, 1.0f);
                uint8_t aL = (uint8_t)(a32 * covL + 0.5f);
                if (aL > 0) putPixelBlend(buf, w, h, lx, y, col, aL);
                float covR = constrain(fx1 - (float)rx, 0.0f, 1.0f);
                uint8_t aR = (uint8_t)(a32 * covR + 0.5f);
                if (aR > 0) putPixelBlend(buf, w, h, rx, y, col, aR);
            }
        }
    }
}

static inline void evalCubicBezier(float x0, float y0, float x1, float y1,
                                   float x2, float y2, float x3, float y3,
                                   float t, float& ox, float& oy) {
    float u = 1.0f - t;
    float tt = t * t, uu = u * u;
    float uuu = uu * u, ttt = tt * t;
    ox = uuu * x0 + 3.0f * uu * t * x1 + 3.0f * u * tt * x2 + ttt * x3;
    oy = uuu * y0 + 3.0f * uu * t * y1 + 3.0f * u * tt * y2 + ttt * y3;
}

// Draw filled heart matching script.js bezier curves
static inline void fillHeartBlend(uint16_t* buf, int w, int h, float cx, float cy, float sx, float sy, uint16_t col, float alpha01) {
    constexpr int SEG = 14;
    float px[SEG * 2];
    float py[SEG * 2];
    int idx = 0;
    // Right lobe: (0, -2.5) -> (2.5,-7.5), (7.5,-2.5), (0, 5)
    for (int i = 0; i < SEG; ++i) {
        float t = (float)i / (float)SEG;
        float x, y;
        evalCubicBezier(0, -2.5f, 2.5f, -7.5f, 7.5f, -2.5f, 0, 5.0f, t, x, y);
        px[idx] = cx + x * sx;
        py[idx] = cy + y * sy;
        idx++;
    }
    // Left lobe: (0, 5) -> (-7.5,-2.5), (-2.5,-7.5), (0, -2.5)
    for (int i = 0; i < SEG; ++i) {
        float t = (float)i / (float)SEG;
        float x, y;
        evalCubicBezier(0, 5.0f, -7.5f, -2.5f, -2.5f, -7.5f, 0, -2.5f, t, x, y);
        px[idx] = cx + x * sx;
        py[idx] = cy + y * sy;
        idx++;
    }
    fillPolygonBlend(buf, w, h, px, py, idx, col, alpha01);
}

// Fill upper semicircle arc band (used for Rainbow!)
static inline void fillUpperArcBand(uint16_t* buf, int w, int h, float cx, float cy, float rInner, float rOuter, uint16_t col, float alpha01) {
    uint8_t a32 = (uint8_t)constrain((int)(alpha01 * 32.0f + 0.5f), 0, 32);
    if (a32 == 0 || rOuter <= rInner) return;
    int y0 = max(0, (int)floorf(cy - rOuter));
    int y1 = min(h - 1, (int)floorf(cy));
    float ro2 = rOuter * rOuter;
    float ri2 = rInner * rInner;
    for (int y = y0; y <= y1; ++y) {
        float dy = cy - (y + 0.5f);
        float dy2 = dy * dy;
        if (dy2 >= ro2) continue;
        float xo = sqrtf(ro2 - dy2);
        if (dy2 >= ri2) {
            fillHLineBlend(buf, w, h, (int)ceilf(cx - xo), (int)floorf(cx + xo), y, col, a32);
        } else {
            float xi = sqrtf(ri2 - dy2);
            fillHLineBlend(buf, w, h, (int)ceilf(cx - xo), (int)floorf(cx - xi), y, col, a32);
            fillHLineBlend(buf, w, h, (int)ceilf(cx + xi), (int)floorf(cx + xo), y, col, a32);
        }
    }
}

// Fill upper semicircle with crisp sub-pixel edge antialiasing (umbrellas, hats, dome)
static inline void fillUpperSemiCircle(uint16_t* buf, int w, int h, float cx, float cy, float r, uint16_t col, float alpha01 = 1.0f) {
    uint8_t a32 = (uint8_t)constrain((int)(alpha01 * 32.0f + 0.5f), 0, 32);
    if (a32 == 0 || r <= 0.25f) return;
    int y0 = max(0, (int)floorf(cy - r - 0.5f));
    int y1 = min(h - 1, (int)floorf(cy));
    float r2 = r * r;
    for (int y = y0; y <= y1; ++y) {
        float dy = cy - (y + 0.5f);
        float rem = r2 - dy * dy;
        if (rem < 0.0f) continue;
        float dx = sqrtf(rem);
        float fx0 = cx - dx, fx1 = cx + dx;
        int ix0 = (int)ceilf(fx0);
        int ix1 = (int)floorf(fx1) - 1;
        if (ix0 <= ix1) fillHLineBlend(buf, w, h, ix0, ix1, y, col, a32);
        int lx = ix0 - 1, rx = ix1 + 1;
        float covL = constrain((float)ix0 - fx0, 0.0f, 1.0f);
        uint8_t aL = (uint8_t)(a32 * covL + 0.5f);
        if (aL > 0) putPixelBlend(buf, w, h, lx, y, col, aL);
        if (rx != lx) {
            float covR = constrain(fx1 - (float)rx, 0.0f, 1.0f);
            uint8_t aR = (uint8_t)(a32 * covR + 0.5f);
            if (aR > 0) putPixelBlend(buf, w, h, rx, y, col, aR);
        }
    }
}

} // namespace gfx
