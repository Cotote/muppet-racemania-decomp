/* The PS1's graphics chip in software: 1 MB of video memory and the drawing commands the game sends it. */
#include "port.h"
#include <string.h>
#include <stdlib.h>
u16 vram[512][1024];
Display disp = {0, 0, 512, 240, 0, 0, 0, 0, 0, 0};
u32 gpu_polys;
typedef struct { int x1, y1, x2, y2, ox, oy; int tpx, tpy, semi, depth, dither; int mx, my, wx, wy; u16 setmask; int chkmask; int plane; u32 polys; u16 pal[8][1024]; } Chip;
static Chip chip;
#define g (*G)
static inline u16 *spot(Chip *G, int x, int y) { (void)G; return &vram[y][x]; }
static u8 dith[4][4][512]; /* [y][x][value+128] -> 5 bit */

void gpu_reset(void) {
    Chip *G = &chip;
    static const s8 m[4][4] = {{-4, 0, -3, 1}, {2, -2, 3, -1}, {-3, 1, -4, 0}, {3, -1, 2, -2}};
    int x, y, v;
    memset(G, 0, sizeof *G); G->plane = -1;
    g.x2 = 1023; g.y2 = 511; g.mx = g.my = 255;
    for (y = 0; y < 4; y++) for (x = 0; x < 4; x++) for (v = 0; v < 512; v++) { int q = v + m[y][x]; dith[y][x][v] = (q < 0 ? 0 : q > 255 ? 255 : q) >> 3; }
}
static void set_tpage(Chip *G, u32 w) {
    g.tpx = (w & 15) * 64; g.tpy = (w >> 4 & 1) * 256; g.semi = w >> 5 & 3; g.depth = w >> 7 & 3;
    if (g.depth == 3) g.depth = 2;
}
static inline u16 blend(u16 b, u16 f, int mode) {
    int r = b & 31, gg = b >> 5 & 31, bb = b >> 10 & 31, fr = f & 31, fg = f >> 5 & 31, fb = f >> 10 & 31;
    switch (mode) {
    case 0: r = (r + fr) >> 1; gg = (gg + fg) >> 1; bb = (bb + fb) >> 1; break;
    case 1: r += fr; gg += fg; bb += fb; break;
    case 2: r -= fr; gg -= fg; bb -= fb; break;
    default: r += fr >> 2; gg += fg >> 2; bb += fb >> 2;
    }
    if (r < 0) r = 0; if (r > 31) r = 31; if (gg < 0) gg = 0; if (gg > 31) gg = 31; if (bb < 0) bb = 0; if (bb > 31) bb = 31;
    return r | gg << 5 | bb << 10 | (f & 0x8000);
}
static inline void put(Chip *G, int x, int y, u16 c, int semi) {
    u16 *p = spot(G, x, y);
    if (g.chkmask && (*p & 0x8000)) return;
    if (semi) c = blend(*p, c, g.semi);
    *p = c | g.setmask;
}
static inline u16 texel(Chip *G, int u, int v, int cx, int cy) {
    u = (u & g.mx) | g.wx; v = (v & g.my) | g.wy;
    v = (v + g.tpy) & 511;
    if (g.depth == 0) { u16 t = vram[v][(g.tpx + (u >> 2)) & 1023]; return *spot(G, (cx + (t >> ((u & 3) * 4) & 15)) & 1023, cy); }
    if (g.depth == 1) { u16 t = vram[v][(g.tpx + (u >> 1)) & 1023]; return *spot(G, (cx + (t >> ((u & 1) * 8) & 255)) & 1023, cy); }
    return vram[v][(g.tpx + u) & 1023];
}
typedef struct { int x, y, u, v, r, gr, b; } Vtx;
typedef struct { int tex, raw, semi, shade, cx, cy; } Mode;

static inline s64 dv(s64 n, int d) { return n / d; }
static void tri(Chip *G, const Vtx *a, const Vtx *b, const Vtx *c, const Mode *m) {
    const Vtx *t;
    int area, y, dith_on = g.dither && (m->shade || (m->tex && !m->raw));
    s64 dx[5], dy[5]; int k;
    int minx = a->x < b->x ? a->x : b->x, maxx = a->x > b->x ? a->x : b->x;
    if (c->x < minx) minx = c->x; if (c->x > maxx) maxx = c->x;
    if (b->y < a->y) { t = a; a = b; b = t; }
    if (c->y < a->y) { t = a; a = c; c = t; }
    if (c->y < b->y) { t = b; b = c; c = t; }
    if (c->y - a->y >= 512 || maxx - minx >= 1024 || a->y == c->y) return;
    area = (b->x - a->x) * (c->y - a->y) - (c->x - a->x) * (b->y - a->y);
    if (!area) return;
    G->polys++;
    { /* how much each value changes per step right and per step down (16.16, x4096 for accuracy) */
        const int *A = &a->u, *B = &b->u, *Cc = &c->u;
        for (k = 0; k < 5; k++) {
            s64 p = B[k] - A[k], q = Cc[k] - A[k];
            dx[k] = dv((p * (c->y - a->y) - q * (b->y - a->y)) * (1 << 24), area);
            dy[k] = dv((q * (b->x - a->x) - p * (c->x - a->x)) * (1 << 24), area);
        }
    }
    {
        /* edges are followed in 32.32; a pixel is drawn when its left edge is inside */
        s64 one = (s64)1 << 32, el = (((s64)(c->x - a->x)) * one) / (c->y - a->y), e1 = b->y > a->y ? (((s64)(b->x - a->x)) * one) / (b->y - a->y) : 0,
            e2 = c->y > b->y ? (((s64)(c->x - b->x)) * one) / (c->y - b->y) : 0;
        for (y = a->y; y < c->y; y++) {
            s64 xa = a->x * one + el * (y - a->y), xb = y < b->y ? a->x * one + e1 * (y - a->y) : b->x * one + e2 * (y - b->y), xt;
            int x1, x2, x; s64 q[5]; const u8 (*dr)[512] = (const u8 (*)[512])dith[y & 3]; u16 *line;
            if (y < g.y1) continue;
            if (y > g.y2) break;
            if (xa > xb) { xt = xa; xa = xb; xb = xt; }
            x1 = (int)((xa + one - 1 - (1 << 10)) >> 32); x2 = (int)((xb - 1 + one - (1 << 10)) >> 32); /* ceil, with the tiny error of the division taken off */
            if (x1 < g.x1) x1 = g.x1; if (x2 > g.x2 + 1) x2 = g.x2 + 1;
            if (x1 >= x2) continue;
            { const int *A = &a->u; for (k = 0; k < 5; k++) q[k] = ((s64)A[k] << 24) + (1 << 23) + dx[k] * (x1 - a->x) + dy[k] * (y - a->y); }
            line = vram[y];
            (void)line;
            for (x = x1; x < x2; x++) {
                u16 out; int semi = m->semi;
                if (m->tex) {
                    u16 tc = texel(G, (int)(q[0] >> 24) & 255, (int)(q[1] >> 24) & 255, m->cx, m->cy);
                    if (!tc) goto next;
                    if (!(tc & 0x8000)) semi = 0;
                    if (m->raw) out = tc;
                    else {
                        int r = (tc & 31) * (int)(q[2] >> 24) >> 4, gg = (tc >> 5 & 31) * (int)(q[3] >> 24) >> 4, bb = (tc >> 10 & 31) * (int)(q[4] >> 24) >> 4;
                        if (r < 0) r = 0; if (gg < 0) gg = 0; if (bb < 0) bb = 0;
                        if (r > 511) r = 511; if (gg > 511) gg = 511; if (bb > 511) bb = 511;
                        if (dith_on) { const u8 *dd = dr[x & 3]; out = dd[r] | dd[gg] << 5 | dd[bb] << 10; }
                        else out = (r > 255 ? 31 : r >> 3) | (gg > 255 ? 31 : gg >> 3) << 5 | (bb > 255 ? 31 : bb >> 3) << 10;
                        out |= tc & 0x8000;
                    }
                } else {
                    int r = (int)(q[2] >> 24), gg = (int)(q[3] >> 24), bb = (int)(q[4] >> 24);
                    if (r < 0) r = 0; if (gg < 0) gg = 0; if (bb < 0) bb = 0;
                    if (r > 255) r = 255; if (gg > 255) gg = 255; if (bb > 255) bb = 255;
                    if (dith_on) { const u8 *dd = dr[x & 3]; out = dd[r] | dd[gg] << 5 | dd[bb] << 10; }
                    else out = r >> 3 | gg >> 3 << 5 | bb >> 3 << 10;
                }
                put(G, x, y, out, semi);
            next:
                q[0] += dx[0]; q[1] += dx[1]; q[2] += dx[2]; q[3] += dx[3]; q[4] += dx[4];
            }
        }
    }
}
static void rect(Chip *G, int x, int y, int w, int h, int u, int v, u32 col, const Mode *m) {
    int i, j, r = col & 255, gg = col >> 8 & 255, b = col >> 16 & 255; u16 flat = r >> 3 | gg >> 3 << 5 | b >> 3 << 10;
    G->polys++;
    for (j = 0; j < h; j++) {
        int yy = y + j;
        if (yy < g.y1 || yy > g.y2) continue;
        for (i = 0; i < w; i++) {
            int xx = x + i, semi = m->semi; u16 c = flat;
            if (xx < g.x1) continue;
            if (xx > g.x2) break;
            if (m->tex) {
                u16 t = texel(G, (u + i) & 255, (v + j) & 255, m->cx, m->cy);
                if (!t) continue;
                if (!(t & 0x8000)) semi = 0;
                if (m->raw) c = t;
                else { int a = (t & 31) * r >> 7, bb = (t >> 5 & 31) * gg >> 7, cc = (t >> 10 & 31) * b >> 7; c = (a > 31 ? 31 : a) | (bb > 31 ? 31 : bb) << 5 | (cc > 31 ? 31 : cc) << 10 | (t & 0x8000); }
            }
            put(G, xx, yy, c, semi);
        }
    }
}
static void line(Chip *G, int x0, int y0, u32 c0, int x1, int y1, u32 c1, const Mode *m) {
    int dx = abs(x1 - x0), dy = abs(y1 - y0), n = dx > dy ? dx : dy, i, k;
    if (dx >= 1024 || dy >= 512) return;
    for (i = 0; i <= n; i++) {
        int x = n ? x0 + (int)((s64)(x1 - x0) * i * 2 + (x1 > x0 ? n : -n)) / (2 * n) : x0, y = n ? y0 + (int)((s64)(y1 - y0) * i * 2 + (y1 > y0 ? n : -n)) / (2 * n) : y0, v[3];
        for (k = 0; k < 3; k++) { int a = c0 >> (k * 8) & 255, b = c1 >> (k * 8) & 255; v[k] = n ? a + (b - a) * i / n : a; if (g.dither) v[k] = dith[y & 3][x & 3][v[k]]; else v[k] >>= 3; }
        if (x < g.x1 || x > g.x2 || y < g.y1 || y > g.y2) continue;
        put(G, x, y, v[0] | v[1] << 5 | v[2] << 10, m->semi);
    }
}
#define SX(v) (((s32)((u32)(v) << 21)) >> 21)
static void run(Chip *G, const u32 *w, int n) {
    while (n > 0) {
        u32 c = w[0]; int op = c >> 24, len = 1, i;
        Mode m = {0};
        if (op >= 0x20 && op < 0x40) {
            int quad = op & 8, tex = op & 4, sh = op & 16, nv = quad ? 4 : 3, p = 0; Vtx v[4];
            len = 1 + nv * (tex ? 2 : 1) + (sh ? nv - 1 : 0);
            if (len > n) break;
            m.tex = !!tex; m.raw = tex && (op & 1); m.semi = !!(op & 2); m.shade = !!sh;
            for (i = 0; i < nv; i++) {
                u32 col = i == 0 || sh ? w[p++] : c, xy = w[p++];
                v[i].r = col & 255; v[i].gr = col >> 8 & 255; v[i].b = col >> 16 & 255;
                v[i].x = SX(xy) + g.ox; v[i].y = SX(xy >> 16) + g.oy; v[i].u = v[i].v = 0;
                if (tex) { u32 t = w[p++]; v[i].u = t & 255; v[i].v = t >> 8 & 255; if (i == 0) { m.cx = (t >> 16 & 63) * 16; m.cy = t >> 22 & 511; } if (i == 1) set_tpage(G, t >> 16); }
            }
            tri(G, &v[0], &v[1], &v[2], &m);
            if (quad) tri(G, &v[1], &v[2], &v[3], &m);
        } else if (op >= 0x40 && op < 0x60) {
            int sh = op & 16;
            m.semi = !!(op & 2);
            if (op & 8) { /* a line with many points */
                u32 pc = c, pxy = w[1]; int k = 2;
                while (k < n && (w[k] & 0xF000F000) != 0x50005000) {
                    u32 nc = sh ? w[k++] : c, nxy = w[k++];
                    line(G, SX(pxy) + g.ox, SX(pxy >> 16) + g.oy, pc, SX(nxy) + g.ox, SX(nxy >> 16) + g.oy, nc, &m);
                    pc = nc; pxy = nxy;
                }
                len = k + 1;
            } else {
                len = sh ? 4 : 3;
                if (len > n) break;
                line(G, SX(w[1]) + g.ox, SX(w[1] >> 16) + g.oy, c, SX(w[len - 1]) + g.ox, SX(w[len - 1] >> 16) + g.oy, sh ? w[2] : c, &m);
            }
        } else if (op >= 0x60 && op < 0x80) {
            int tex = op & 4, sz = op >> 3 & 3, p = 2, u = 0, v = 0, rw, rh;
            len = 2 + (tex ? 1 : 0) + (sz == 0);
            if (len > n) break;
            m.tex = !!tex; m.raw = tex && (op & 1); m.semi = !!(op & 2);
            if (tex) { u = w[p] & 255; v = w[p] >> 8 & 255; m.cx = (w[p] >> 16 & 63) * 16; m.cy = w[p] >> 22 & 511; p++; }
            if (sz == 0) { rw = w[p] & 1023; rh = w[p] >> 16 & 511; } else rw = rh = sz == 1 ? 1 : sz == 2 ? 8 : 16;
            rect(G, SX(w[1]) + g.ox, SX(w[1] >> 16) + g.oy, rw, rh, u, v, c, &m);
        } else switch (op) {
        case 0x02: {
            int x = w[1] & 0x3F0, y = w[1] >> 16 & 511, ww = ((w[2] & 1023) + 15) & ~15, h = w[2] >> 16 & 511, j; u16 col = (c >> 3 & 31) | (c >> 11 & 31) << 5 | (c >> 19 & 31) << 10;
            len = 3;
            for (j = 0; j < h; j++) for (i = 0; i < ww; i++) *spot(G, (x + i) & 1023, (y + j) & 511) = col;
            break; }
        case 0x80: {
            int sx = w[1] & 1023, sy = w[1] >> 16 & 511, dx = w[2] & 1023, dy = w[2] >> 16 & 511, ww = (((w[3] & 0xFFFF) - 1) & 1023) + 1, h = (((w[3] >> 16) - 1) & 511) + 1, j;
            len = 4;
            for (j = 0; j < h; j++) for (i = 0; i < ww; i++) vram[(dy + j) & 511][(dx + i) & 1023] = vram[(sy + j) & 511][(sx + i) & 1023] | g.setmask;
            break; }
        case 0xA0: {
            int x = w[1] & 1023, y = w[1] >> 16 & 511, ww = (((w[2] & 0xFFFF) - 1) & 1023) + 1, h = (((w[2] >> 16) - 1) & 511) + 1, j; const u16 *s = (const u16 *)(w + 3);
            len = 3 + (ww * h + 1) / 2;
            if (len > n) break;
            for (j = 0; j < h; j++) for (i = 0; i < ww; i++) vram[(y + j) & 511][(x + i) & 1023] = *s++ | g.setmask;
            break; }
        case 0xE1: set_tpage(G, c); g.dither = c >> 9 & 1; break;
        case 0xE2: { int mx = (c & 31) * 8, my = (c >> 5 & 31) * 8; g.mx = ~mx & 255; g.my = ~my & 255; g.wx = (c >> 10 & 31) * 8 & mx; g.wy = (c >> 15 & 31) * 8 & my; break; }
        case 0xE3: g.x1 = c & 1023; g.y1 = c >> 10 & 511; break;
        case 0xE4: g.x2 = c & 1023; g.y2 = c >> 10 & 511; break;
        case 0xE5: g.ox = SX(c); g.oy = SX(c >> 11); break;
        case 0xE6: g.setmask = c & 1 ? 0x8000 : 0; g.chkmask = c >> 1 & 1; break;
        }
        w += len; n -= len;
    }
}
void gpu_gp0(const u32 *w, int n) { run(&chip, w, n); }
static void follow(Chip *G, u32 a) { /* follow the game's list of drawing commands */
    int guard = 0;
#define LINK 0x7FFFFC
#define LAST(h) ((h) & 0x800000)
    a &= 0x1FFFFF;
    for (;;) {
        u32 h = *(u32 *)(RAM_BASE + (a & LINK));
        if (h >> 24) run(G, (u32 *)(RAM_BASE + a + 4), h >> 24);
        if (LAST(h) || ++guard > 400000) break;
        a = h & 0xFFFFFF;
    }
}
void gpu_draw_list(u32 a) { follow(&chip, a); gpu_polys += chip.polys; chip.polys = 0; }
void gpu_present(void) {
    static u32 buf[1024 * 512];
    int x, y, w = disp.w, h = disp.h;
    if (w > 720) w = 720; if (h > 512) h = 512; if (w < 1) w = 1; if (h < 1) h = 1;
    for (y = 0; y < h; y++) {
        const u16 *s = vram[(disp.y + y) & 511]; u32 *d = buf + y * w;
        if (!disp.on) memset(d, 0, w * 4);
        else if (disp.rgb24) { const u8 *b = (const u8 *)(s + disp.x); for (x = 0; x < w; x++, b += 3) d[x] = b[0] << 16 | b[1] << 8 | b[2]; }
        else for (x = 0; x < w; x++) { u16 c = s[(disp.x + x) & 1023]; int r = c & 31, gg = c >> 5 & 31, bb = c >> 10 & 31; d[x] = (r << 3 | r >> 2) << 16 | (gg << 3 | gg >> 2) << 8 | (bb << 3 | bb >> 2); }
    }
    plat_present(buf, w, h);
}
