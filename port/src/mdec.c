/* Movies: unpacks the PS1's picture format (a relative of MPEG-1) that Sony's decoder chip handled. */
#include "port.h"
#include <string.h>
#include <stdlib.h>
#include <math.h>
static int W = 320, H = 240;
void mdec_size(int w, int h) { if (w > 0 && w <= 640 && h > 0 && h <= 512) { W = w; H = h; } }
/* the MPEG-1 code table: {code, length}, for run 0 levels 1-40, run 1 levels 1-18, and so on */
static const u8 cnt[32] = {40, 18, 5, 4, 3, 3, 3, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1};
static const u8 code[111][2] = {
    {3, 2}, {4, 4}, {5, 5}, {6, 7}, {0x26, 8}, {0x21, 8}, {0xa, 10}, {0x1d, 12}, {0x18, 12}, {0x13, 12}, {0x10, 12}, {0x1a, 13}, {0x19, 13}, {0x18, 13}, {0x17, 13}, {0x1f, 14},
    {0x1e, 14}, {0x1d, 14}, {0x1c, 14}, {0x1b, 14}, {0x1a, 14}, {0x19, 14}, {0x18, 14}, {0x17, 14}, {0x16, 14}, {0x15, 14}, {0x14, 14}, {0x13, 14}, {0x12, 14}, {0x11, 14}, {0x10, 14}, {0x18, 15},
    {0x17, 15}, {0x16, 15}, {0x15, 15}, {0x14, 15}, {0x13, 15}, {0x12, 15}, {0x11, 15}, {0x10, 15},
    {3, 3}, {6, 6}, {0x25, 8}, {0xc, 10}, {0x1b, 12}, {0x16, 13}, {0x15, 13}, {0x1f, 15}, {0x1e, 15}, {0x1d, 15}, {0x1c, 15}, {0x1b, 15}, {0x1a, 15}, {0x19, 15}, {0x13, 16}, {0x12, 16}, {0x11, 16}, {0x10, 16},
    {5, 4}, {4, 7}, {0xb, 10}, {0x14, 12}, {0x14, 13}, {7, 5}, {0x24, 8}, {0x1c, 12}, {0x13, 13}, {6, 5}, {0xf, 10}, {0x12, 12}, {7, 6}, {9, 10}, {0x12, 13}, {5, 6}, {0x1e, 12}, {0x14, 16},
    {4, 6}, {0x15, 12}, {7, 7}, {0x11, 12}, {5, 7}, {0x11, 13}, {0x27, 8}, {0x10, 13}, {0x23, 8}, {0x1a, 16}, {0x22, 8}, {0x19, 16}, {0x20, 8}, {0x18, 16}, {0xe, 10}, {0x17, 16},
    {0xd, 10}, {0x16, 16}, {8, 10}, {0x15, 16}, {0x1f, 12}, {0x1a, 12}, {0x19, 12}, {0x17, 12}, {0x16, 12}, {0x1f, 13}, {0x1e, 13}, {0x1d, 13}, {0x1c, 13}, {0x1b, 13}, {0x1f, 16}, {0x1e, 16}, {0x1d, 16}, {0x1c, 16}, {0x1b, 16}};
static const u8 zz[64] = {0, 1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5, 12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6, 7, 14, 21, 28, 35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51, 58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63};
static const u8 quant[64] = {2, 16, 19, 22, 26, 27, 29, 34, 16, 16, 22, 24, 27, 29, 34, 37, 19, 22, 26, 27, 29, 34, 34, 38, 22, 22, 26, 27, 29, 34, 37, 40, 22, 26, 27, 29, 32, 35, 40, 48, 26, 27, 29, 32, 35, 40, 48, 58, 26, 27, 29, 34, 38, 46, 56, 69, 27, 29, 35, 38, 46, 56, 69, 83};
static struct { u8 len; s8 run; s16 level; } *lut; static float cs[8][8];
static const u16 *bp, *be; static u32 bits; static int nb;
static void fill(void) { while (nb <= 16) { bits |= (u32)(bp < be ? *bp++ : 0) << (16 - nb); nb += 16; } }
static u32 get(int n) { u32 r; fill(); r = bits >> (32 - n); bits <<= n; nb -= n; return r; }
static void init(void) {
    int r, l, i = 0, k, s, x, u;
    lut = calloc(1 << 17, sizeof *lut);
#define PUT(c, n, rr, lv) for (k = 0; k < 1 << (17 - (n)); k++) { int q = (c) << (17 - (n)) | k; lut[q].len = n; lut[q].run = rr; lut[q].level = lv; }
    for (r = 0; r < 32; r++) for (l = 1; l <= cnt[r]; l++, i++) for (s = 0; s < 2; s++) PUT(code[i][0] << 1 | s, code[i][1] + 1, r, s ? -l : l)
    PUT(2, 2, -1, 0) /* end of block */
    PUT(1, 6, -2, 0) /* spelled out */
    for (x = 0; x < 8; x++) for (u = 0; u < 8; u++) cs[x][u] = (u ? .5f : .35355339f) * cosf((2 * x + 1) * u * 3.14159265f / 16);
}
static int dcv3(int chroma, int *pred) { /* version 3 stores each block's brightness as a difference */
    static const u8 lc[9] = {4, 0, 1, 5, 6, 14, 30, 62, 126}, ln[9] = {3, 2, 2, 3, 3, 4, 5, 6, 7}, cc[9] = {0, 1, 2, 6, 14, 30, 62, 126, 254}, cn[9] = {2, 2, 2, 3, 4, 5, 6, 7, 8};
    const u8 *c = chroma ? cc : lc, *n = chroma ? cn : ln; int i, v;
    fill();
    for (i = 0; i < 9; i++) if (bits >> (32 - n[i]) == c[i]) break;
    if (i == 9) return *pred;
    get(n[i]);
    if (i) { v = get(i); if (!(v >> (i - 1))) v -= (1 << i) - 1; *pred += v * 4; }
    return *pred;
}
static int blk(float *o, int q, int ver, int n, int *pred) {
    float t[64], in[64]; int i = 0, x, y, u, dc, any = 0; memset(in, 0, sizeof in);
    dc = ver == 3 ? dcv3(n < 2, &pred[n < 2 ? n : 2]) : (s16)(get(10) << 6) >> 6;
    in[0] = dc * 2;
    for (;;) {
        int e, r, l; fill(); e = bits >> 15; if (!lut[e].len) return 0;
        r = lut[e].run; l = lut[e].level; bits <<= lut[e].len; nb -= lut[e].len;
        if (r == -1) break;
        if (r == -2) { r = get(6); l = (s16)(get(10) << 6) >> 6; }
        i += r + 1; if (i > 63) return 0;
        in[zz[i]] = (float)((l * quant[zz[i]] * q + 4) >> 3); any = 1;
    }
    if (!any) { for (i = 0; i < 64; i++) o[i] = in[0] / 8; return 1; }
    for (y = 0; y < 8; y++) for (x = 0; x < 8; x++) { float s = 0; for (u = 0; u < 8; u++) s += in[y * 8 + u] * cs[x][u]; t[y * 8 + x] = s; }
    for (x = 0; x < 8; x++) for (y = 0; y < 8; y++) { float s = 0; for (u = 0; u < 8; u++) s += t[u * 8 + x] * cs[y][u]; o[y * 8 + x] = s; }
    return 1;
}
static inline u8 sat(float f) { int i = (int)floorf(f + 128.5f); return i < 0 ? 0 : i > 255 ? 255 : i; }
static void decode(const u16 *p, u8 *rgb) {
    float b[6][64]; int mx, my, i, x, y, q = p[2], ver = p[3], pred[3] = {0, 0, 0}, mw = (W + 15) / 16, mh = (H + 15) / 16;
    if (!lut) init();
    bp = p + 4; be = p + 0x20000; bits = 0; nb = 0;
    for (mx = 0; mx < mw; mx++) for (my = 0; my < mh; my++) {
        for (i = 0; i < 6; i++) if (!blk(b[i], q, ver, i, pred)) return;
        for (y = 0; y < 16; y++) for (x = 0; x < 16; x++) {
            int c = (y >> 1) * 8 + (x >> 1); float Y = b[2 + (y >> 3) * 2 + (x >> 3)][(y & 7) * 8 + (x & 7)], cr = b[0][c], cb = b[1][c]; u8 *o = rgb + ((my * 16 + y) * mw * 16 + mx * 16 + x) * 3;
            o[0] = sat(Y + 1.402f * cr); o[1] = sat(Y - .3437f * cb - .7143f * cr); o[2] = sat(Y + 1.772f * cb);
        }
    }
}
static struct { u32 key; int w, h; u8 *rgb; } pic[2]; static int npic, cur_, strip, rgb24, pending, working; static void (*done)(void); static void *want; static int wantn;
void PSX(800E7080, psx_DecDCTReset)(int m) { (void)m; pending = working = 0; }
void PSX(800E731C, psx_DecDCToutCallback)(void (*f)(void)) { done = f; }
int PSX(800E7740, psx_DecDCTvlc)(const u16 *in, u32 *out) {
    int i;
    for (i = 0; i < 2; i++) if (pic[i].key == (u32)out) break;
    if (i == 2) { i = npic; npic ^= 1; pic[i].key = (u32)out; }
    if (!pic[i].rgb) pic[i].rgb = malloc(656 * 528 * 3);
    pic[i].w = (W + 15) / 16 * 16; pic[i].h = (H + 15) / 16 * 16;
    decode(in, pic[i].rgb); return 0;
}
void PSX(800E71E4, psx_DecDCTin)(u32 *buf, int mode) { int i; rgb24 = mode & 1; strip = 0; for (i = 0; i < 2; i++) if (pic[i].key == (u32)buf) cur_ = i; }
void PSX(800E7260, psx_DecDCTout)(void *buf, int words) {
    want = buf; wantn = words; pending = 1;
    if (working) return; /* asked for from inside the callback: the loop below picks it up */
    working = 1;
    while (pending) {
        u8 *o = want; int x, y, w = pic[cur_].w, h = rgb24 ? wantn * 4 / 48 : wantn * 4 / 32; pending = 0;
        for (y = 0; y < h && y < pic[cur_].h; y++) for (x = 0; x < 16; x++) {
            const u8 *p = pic[cur_].rgb + (y * w + (strip * 16 + x) % w) * 3;
            if (rgb24) { *o++ = p[0]; *o++ = p[1]; *o++ = p[2]; } else { *(u16 *)o = p[0] >> 3 | p[1] >> 3 << 5 | p[2] >> 3 << 10; o += 2; }
        }
        strip++;
        if (done) done();
    }
    working = 0;
}
