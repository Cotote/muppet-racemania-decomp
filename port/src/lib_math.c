/* Replacements for Sony's 3D maths library (libgte) and the small C library. The two number tables are read from the game's own data. */
#include "port.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#define d gte.d
#define c gte.c
typedef struct { s16 x, y, z, pad; } SV;
typedef struct { s32 x, y, z, pad; } LV;
typedef struct { s16 m[3][3]; s32 t[3]; } MATRIX;
#define RTPS 0x0180001
#define RTPT 0x0280030
#define NCLIP 0x1400006
#define AVSZ3 0x158002D
#define AVSZ4 0x168002E
#define MVMVA(sf, mx, v, cv, lm) (0x0400012 | (sf) << 19 | (mx) << 17 | (v) << 15 | (cv) << 13 | (lm) << 10)
static void setv(int i, const SV *v) { const u32 *p = (const u32 *)v; d[i * 2] = p[0]; d[i * 2 + 1] = (s16)p[1]; }
static s32 lzc(u32 a) { gte_mtc(30, a); return d[31]; }

void PSX(80093CE8, psx_InitGeom)(void) { /* same starting values as Sony's */
    gte_ctc(29, 0x155); gte_ctc(30, 0x100); gte_ctc(26, 1000); gte_ctc(27, (u32)-4194); gte_ctc(28, 0x1400000); gte_ctc(24, 0); gte_ctc(25, 0);
}
int PSX(80093D70, psx_SquareRoot0)(s32 a) {
    int n = lzc(a), t, sh, q;
    if (n == 32) return 0;
    t = n & ~1; sh = (31 - t) >> 1;
    q = t >= 24 ? a << (t - 24) : a >> (24 - t);
    q -= 64;
    return (u32)(((s16 *)0x800AD2E8)[q] << (sh & 31)) >> 12;
}
void PSX(80093EA0, psx_VectorNormal)(const LV *a, LV *o) {
    /* length from the chip's squares, then a table of 1/sqrt */
    s32 x = a->x, y = a->y, z = a->z, s, t, sh, k; int n;
    d[9] = (s16)x; d[10] = (s16)y; d[11] = (s16)z;
    gte_op(0x0A00428);
    s = d[25] + d[26] + d[27];
    n = lzc(s); t = n & ~1; sh = (31 - t) >> 1;
    k = t >= 24 ? s << (t - 24) : s >> (24 - t);
    gte_mtc(8, ((s16 *)0x800AD47C)[k - 64]); gte_mtc(9, x); gte_mtc(10, y); gte_mtc(11, z);
    gte_op(0x190003D);
    o->x = (s32)d[25] >> sh; o->y = (s32)d[26] >> sh; o->z = (s32)d[27] >> sh;
}
MATRIX *PSX(800940B0, psx_MulMatrix0)(const MATRIX *a, const MATRIX *b, MATRIX *o) {
    int j, i; s16 r[3][3]; const u32 *p = (const u32 *)a;
    for (i = 0; i < 5; i++) gte_ctc(i, p[i]);
    for (j = 0; j < 3; j++) {
        d[0] = (u16)b->m[0][j] | (u32)b->m[1][j] << 16; d[1] = (s32)b->m[2][j];
        gte_op(MVMVA(1, 0, 0, 3, 0));
        for (i = 0; i < 3; i++) r[i][j] = (s16)d[9 + i];
    }
    for (i = 0; i < 3; i++) for (j = 0; j < 3; j++) o->m[i][j] = r[i][j];
    *(s32 *)&o->m[2][2] = (s32)(s16)r[2][2];
    return o;
}
MATRIX *PSX(800941C0, psx_TransMatrix)(MATRIX *m, const LV *v) { m->t[0] = v->x; m->t[1] = v->y; m->t[2] = v->z; return m; }
void PSX(800941F0, psx_SetRotMatrix)(const MATRIX *m) { int i; for (i = 0; i < 5; i++) gte_ctc(i, ((const u32 *)m)[i]); }
void PSX(80094220, psx_SetTransMatrix)(const MATRIX *m) { c[5] = m->t[0]; c[6] = m->t[1]; c[7] = m->t[2]; }
void PSX(80094240, psx_SetGeomOffset)(s32 x, s32 y) { c[24] = x << 16; c[25] = y << 16; }
void PSX(80094260, psx_SetGeomScreen)(s32 h) { gte_ctc(26, h); }
void PSX(8009440C, psx_OuterProduct0)(const LV *a, const LV *b, LV *o) {
    u32 s0 = c[0], s2 = c[2], s4 = c[4];
    gte_ctc(0, a->x); gte_ctc(2, a->y); gte_ctc(4, a->z);
    gte_mtc(11, b->z); gte_mtc(9, b->x); gte_mtc(10, b->y);
    gte_op(0x170000C);
    o->x = d[25]; o->y = d[26]; o->z = d[27];
    c[0] = s0; c[2] = s2; c[4] = s4;
}
int PSX(80094480, psx_RotTransPers)(const SV *v, u32 *sxy, s32 *p, s32 *flag) {
    setv(0, v); gte_op(RTPS);
    *sxy = d[14]; *p = d[8]; *flag = c[31];
    return (s32)d[19] >> 2;
}
int PSX(800944B0, psx_NormalClip)(u32 a, u32 b, u32 e) { d[12] = a; d[13] = b; d[14] = e; gte_op(NCLIP); return d[24]; }
static void three(const SV *a, const SV *b, const SV *e) { setv(0, a); setv(1, b); setv(2, e); gte_op(RTPT); }
int PSX(800944E0, psx_RotTransPers4)(const SV *v0, const SV *v1, const SV *v2, const SV *v3, u32 *s0, u32 *s1, u32 *s2, u32 *s3, s32 *p, s32 *flag) {
    u32 f;
    three(v0, v1, v2); *s0 = d[12]; *s1 = d[13]; *s2 = d[14]; f = c[31];
    setv(0, v3); gte_op(RTPS); *s3 = d[14]; *p = d[8]; *flag = f | c[31];
    return (s32)d[19] >> 2;
}
int PSX(80094560, psx_RotAverage3)(const SV *v0, const SV *v1, const SV *v2, u32 *s0, u32 *s1, u32 *s2, s32 *p, s32 *flag) {
    three(v0, v1, v2); *s0 = d[12]; *s1 = d[13]; *s2 = d[14]; *p = d[8]; *flag = c[31];
    gte_op(AVSZ3); return d[7];
}
int PSX(800945C0, psx_RotAverage4)(const SV *v0, const SV *v1, const SV *v2, const SV *v3, u32 *s0, u32 *s1, u32 *s2, u32 *s3, s32 *p, s32 *flag) {
    psx_RotTransPers4(v0, v1, v2, v3, s0, s1, s2, s3, p, flag);
    gte_op(AVSZ4); return d[7];
}
int PSX(80094640, psx_RotAverageNclip3)(const SV *v0, const SV *v1, const SV *v2, u32 *s0, u32 *s1, u32 *s2, s32 *p, s32 *otz, s32 *flag) {
    s32 n;
    three(v0, v1, v2); *flag = c[31]; gte_op(NCLIP); n = d[24];
    if (n > 0) { *s0 = d[12]; *s1 = d[13]; *s2 = d[14]; *p = d[8]; gte_op(AVSZ3); *otz = d[7]; }
    return n;
}
int PSX(800946D0, psx_RotAverageNclip4)(const SV *v0, const SV *v1, const SV *v2, const SV *v3, u32 *s0, u32 *s1, u32 *s2, u32 *s3, s32 *p, s32 *otz, s32 *flag) {
    s32 n; u32 f;
    three(v0, v1, v2); *flag = f = c[31]; gte_op(NCLIP); n = d[24];
    if (n > 0) {
        *s0 = d[12]; *s1 = d[13]; *s2 = d[14];
        setv(0, v3); gte_op(RTPS); *s3 = d[14]; *flag = f | c[31]; *p = d[8];
        gte_op(AVSZ4); *otz = d[7];
    }
    return n;
}
int PSX(80095010, psx_ratan2)(s32 y, s32 x) {
    const s16 *t = (const s16 *)0x800AD608; int nx = 0, ny = 0; s32 v;
    if (x < 0) { nx = 1; x = -x; }
    if (y < 0) { ny = 1; y = -y; }
    if (x == 0 && y == 0) return 0;
    if (y < x) v = t[(y & 0x7FE00000) ? y / (x >> 10) : (y << 10) / x];
    else v = 1024 - t[(x & 0x7FE00000) ? x / (y >> 10) : (x << 10) / y];
    if (nx) v = 2048 - v;
    return ny ? -v : v;
}
#undef d
#undef c
/* ---- C library ---- */
static u32 rnd = 1;
int PSX(80093350, psx_rand)(void) { rnd = rnd * 1103515245u + 12345u; return rnd >> 16 & 0x7FFF; }
char *PSX(800932D0, psx_strcat)(char *a, const char *b) { return strcat(a, b); }
int PSX(800932E0, psx_strcmp)(const char *a, const char *b) { return strcmp(a, b); }
int PSX(800932F0, psx_strncmp)(const char *a, const char *b, int n) { return strncmp(a, b, n); }
char *PSX(80093300, psx_strcpy)(char *a, const char *b) { return memmove(a, b, strlen(b) + 1); }
int PSX(80093310, psx_strlen)(const char *a) { return strlen(a); }
int PSX(80093320, psx_toupper)(int ch) { return ch >= 'a' && ch <= 'z' ? ch - 32 : ch; }
void *PSX(80093330, psx_memcpy)(u8 *a, const u8 *b, int n) { u8 *r = a; while (n-- > 0) *a++ = *b++; return r; } /* first byte first: the game relies on it when the two overlap */
void *PSX(80093340, psx_memset)(u8 *a, int v, int n) { u8 *r = a; while (n-- > 0) *a++ = v; return r; }
int PSX(80093C90, psx_memcmp)(const void *a, const void *b, int n) { return memcmp(a, b, n); }
void PSX(80093360, psx_free)(void *p) { (void)p; }
int PSX(80093370, psx_printf)(const char *f, ...) { char b[512]; va_list v; va_start(v, f); vsnprintf(b, sizeof b, f, v); va_end(v); logf_("game: %s", b); return 0; }
int PSX(80093380, psx_sprintf)(char *o, const char *f, ...) { char b[1024]; int n; va_list v; va_start(v, f); n = vsnprintf(b, sizeof b, f, v); va_end(v); memcpy(o, b, n + 1); return n; }
