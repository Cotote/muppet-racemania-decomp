/* The PS1's 3D maths chip (Geometry Transformation Engine), as an exact software copy: same rounding, same limits, same division. */
#include "port.h"
Gte gte;
#define D gte.d
#define C gte.c
#define FLAG C[31]
#define S16(x) ((s32)(s16)(x))
#define WIDE(x) S16(x)
#define SZ_MAX 0xFFFF
#define IR_MAX 0x7FFF
static u8 unr[257];
static int ready;

static void init(void) {
    int i;
    for (i = 0; i <= 256; i++) { int v = (0x40000 / (i + 0x100) + 1) / 2 - 0x101; unr[i] = v < 0 ? 0 : v; }
    ready = 1;
}
static u32 divide(u32 h, u32 z) { /* (h * 0x10000 / z), rounded the way the chip does it */
    int sh; u32 d, u; u64 n;
    if (!ready) init();
    if (h >= z * 2) { FLAG |= 1u << 17; return 0x1FFFF; }
    sh = __builtin_clz(z) - 16;
    n = (u64)h << sh; d = z << sh;
    u = unr[(d - 0x7FC0) >> 7] + 0x101;
    d = (0x2000080 - d * u) >> 8;
    d = (0x0000080 + d * u) >> 8;
    n = (n * d + 0x8000) >> 16;
    return n > 0x1FFFF ? 0x1FFFF : (u32)n;
}
static s64 chk44(int i, s64 v) { /* the three adders are 44 bits wide */
    if (v > 0x7FFFFFFFFFFLL) FLAG |= 1u << (31 - i);
    else if (v < -0x80000000000LL) FLAG |= 1u << (28 - i);
    return (s64)((u64)v << 20) >> 20;
}
static void set_mac0(s64 v) {
    if (v > 0x7FFFFFFFLL) FLAG |= 1 << 16; else if (v < -0x80000000LL) FLAG |= 1 << 15;
    D[24] = (u32)v;
}
static u32 lim_sz(s64 v) { if (v < 0) { FLAG |= 1 << 18; return 0; } if (v > SZ_MAX) { FLAG |= 1 << 18; return SZ_MAX; } return (u32)v; }
static s32 lim_xy(s64 v, int bit) { if (v < -0x400) { FLAG |= 1 << bit; return -0x400; } if (v > 0x3FF) { FLAG |= 1 << bit; return 0x3FF; } return (s32)v; }
static u32 lim_col(s32 v, int i) { if (v < 0) { FLAG |= 1 << (21 - i); return 0; } if (v > 255) { FLAG |= 1 << (21 - i); return 255; } return v; }
static void push_rgb(void) {
    u32 r = lim_col((s32)D[25] >> 4, 0), g = lim_col((s32)D[26] >> 4, 1), b = lim_col((s32)D[27] >> 4, 2);
    D[20] = D[21]; D[21] = D[22];
    D[22] = r | g << 8 | b << 16 | (D[6] & 0xFF000000);
}
static s32 mat(int m, int r, int c) { /* m: 0 rotation, 1 light, 2 colour */
    int i = r * 3 + c; u32 w;
    if (m == 3) return 0;
    w = C[m * 8 + i / 2];
    return i & 1 ? S16(w >> 16) : S16(w);
}
static s32 vec(int v, int i) {
    if (v == 3) return WIDE(D[9 + i]);
    return i == 0 ? S16(D[v * 2]) : i == 1 ? S16(D[v * 2] >> 16) : S16(D[v * 2 + 1]);
}
static void mvmva(int sh, int m, int v, int cv, int lm) {
    int i;
    s32 x = vec(v, 0), y = vec(v, 1), z = vec(v, 2);
    s64 t[3]; s32 r[3][3];
    for (i = 0; i < 9; i++) r[i / 3][i % 3] = mat(m, i / 3, i % 3);
    if (m == 3) {
        s32 ir0 = S16(D[8]), rr = (D[6] & 0xFF) << 4;
        r[0][0] = -rr; r[0][1] = rr; r[0][2] = ir0;
        r[1][0] = r[1][1] = r[1][2] = S16(C[1]); r[2][0] = r[2][1] = r[2][2] = S16(C[2]);
    }
    for (i = 0; i < 3; i++) t[i] = cv == 3 ? 0 : (s64)(s32)C[(cv == 0 ? 5 : cv == 1 ? 13 : 21) + i] << 12;
    for (i = 0; i < 3; i++) {
        s64 a;
        if (cv == 2) { /* a known fault in the chip: the far colour and first column are dropped */
            a = chk44(i + 1, t[i] + (s64)r[i][0] * x);
            { s32 q = (s32)(a >> sh); if (q < -0x8000 || q > 0x7FFF) FLAG |= 1u << (24 - i); }
            a = chk44(i + 1, (s64)r[i][1] * y);
        } else {
            a = chk44(i + 1, t[i] + (s64)r[i][0] * x);
            a = chk44(i + 1, a + (s64)r[i][1] * y);
        }
        a = chk44(i + 1, a + (s64)r[i][2] * z);
        D[25 + i] = (u32)(a >> sh);
    }
    for (i = 0; i < 3; i++) {
        s32 q = (s32)D[25 + i]; int lo = lm ? 0 : -0x8000;
        if (q < lo) { q = lo; FLAG |= 1u << (24 - i); } else if (q > 0x7FFF) { q = 0x7FFF; FLAG |= 1u << (24 - i); }
        D[9 + i] = q;
    }
}
static void ir_from_mac(int lm) {
    int i;
    for (i = 0; i < 3; i++) {
        s32 q = (s32)D[25 + i]; int lo = lm ? 0 : -0x8000;
        if (q < lo) { q = lo; FLAG |= 1u << (24 - i); } else if (q > 0x7FFF) { q = 0x7FFF; FLAG |= 1u << (24 - i); }
        D[9 + i] = q;
    }
}
static void mac3(s64 a, s64 b, s64 c, int sh, int lm) {
    D[25] = (u32)(chk44(1, a) >> sh); D[26] = (u32)(chk44(2, b) >> sh); D[27] = (u32)(chk44(3, c) >> sh);
    ir_from_mac(lm);
}
static void rtp(int v, int sh, int lm, int last) {
    s32 x = vec(v, 0), y = vec(v, 1), z = vec(v, 2);
    s64 a[3]; s32 q; u32 n; int i; s64 sx, sy, p;
    for (i = 0; i < 3; i++) {
        s64 t = chk44(i + 1, ((s64)(s32)C[5 + i] << 12) + (s64)mat(0, i, 0) * x);
        t = chk44(i + 1, t + (s64)mat(0, i, 1) * y);
        a[i] = chk44(i + 1, t + (s64)mat(0, i, 2) * z);
        D[25 + i] = (u32)(a[i] >> sh);
    }
    for (i = 0; i < 2; i++) {
        int lo = lm ? 0 : -IR_MAX - 1; q = (s32)D[25 + i];
        if (q < lo) { q = lo; FLAG |= 1u << (24 - i); } else if (q > IR_MAX) { q = IR_MAX; FLAG |= 1u << (24 - i); }
        D[9 + i] = q;
    }
    q = (s32)(a[2] >> 12);
    if (q < -IR_MAX - 1 || q > IR_MAX) FLAG |= 1u << 22; /* this one is always tested after the shift */
    q = (s32)D[27];
    { int lo = lm ? 0 : -0x8000; if (q < lo) q = lo; else if (q > 0x7FFF) q = 0x7FFF; }
    D[11] = q;
    D[16] = D[17]; D[17] = D[18]; D[18] = D[19];
    D[19] = lim_sz(a[2] >> 12);
    n = divide(C[26] & 0xFFFF, D[19]);
    sx = (s64)(s32)C[24] + (s64)(s32)D[9] * n; if (sx > 0x7FFFFFFFLL) FLAG |= 1 << 16; else if (sx < -0x80000000LL) FLAG |= 1 << 15;
    sy = (s64)(s32)C[25] + (s64)(s32)D[10] * n; if (sy > 0x7FFFFFFFLL) FLAG |= 1 << 16; else if (sy < -0x80000000LL) FLAG |= 1 << 15;
    D[12] = D[13]; D[13] = D[14];
    { s32 xx = lim_xy(sx >> 16, 14), yy = lim_xy(sy >> 16, 13); D[14] = (xx & 0xFFFF) | (u32)yy << 16; }
    if (last) {
        p = (s64)(s32)C[28] + (s64)S16(C[27]) * n;
        set_mac0(p);
        q = (s32)(p >> 12);
        if (q < 0) { q = 0; FLAG |= 1 << 12; } else if (q > 0x1000) { q = 0x1000; FLAG |= 1 << 12; }
        D[8] = q;
    }
}
/* colour = colour + (far colour - colour) * IR0 */
static void depth_cue(s64 r, s64 g, s64 b, int sh, int lm) {
    s32 i0 = S16(D[8]);
    mac3(((s64)(s32)C[21] << 12) - r, ((s64)(s32)C[22] << 12) - g, ((s64)(s32)C[23] << 12) - b, sh, 0);
    mac3(r + (s64)(s32)D[9] * i0, g + (s64)(s32)D[10] * i0, b + (s64)(s32)D[11] * i0, sh, lm);
}
#define R_ ((s64)(D[6] & 0xFF))
#define G_ ((s64)(D[6] >> 8 & 0xFF))
#define B_ ((s64)(D[6] >> 16 & 0xFF))
static void light(int v, int sh, int lm, int mode) { /* mode 0 plain, 1 with colour, 2 with colour and depth */
    if (v < 3) mvmva(sh, 1, v, 3, lm);
    mvmva(sh, 2, 3, 1, lm);
    if (mode == 1) mac3((R_ * (s32)D[9]) << 4, (G_ * (s32)D[10]) << 4, (B_ * (s32)D[11]) << 4, sh, lm);
    if (mode == 2) depth_cue((R_ * (s32)D[9]) << 4, (G_ * (s32)D[10]) << 4, (B_ * (s32)D[11]) << 4, sh, lm);
    push_rgb();
}
void gte_op(u32 op) {
    int sh = op >> 19 & 1 ? 12 : 0, lm = op >> 10 & 1, i;
    FLAG = 0;
    switch (op & 0x3F) {
    case 0x01: rtp(0, sh, lm, 1); break;
    case 0x30: rtp(0, sh, lm, 0); rtp(1, sh, lm, 0); rtp(2, sh, lm, 1); break;
    case 0x06: {
        s64 x0 = S16(D[12]), y0 = S16(D[12] >> 16), x1 = S16(D[13]), y1 = S16(D[13] >> 16), x2 = S16(D[14]), y2 = S16(D[14] >> 16);
        set_mac0(x0 * y1 + x1 * y2 + x2 * y0 - x0 * y2 - x1 * y0 - x2 * y1); break; }
    case 0x2D: { s64 v = (s64)S16(C[29]) * (s32)(D[17] + D[18] + D[19]); set_mac0(v); D[7] = lim_sz(v >> 12); } break;
    case 0x2E: { s64 v = (s64)S16(C[30]) * (s32)(D[16] + D[17] + D[18] + D[19]); set_mac0(v); D[7] = lim_sz(v >> 12); } break;
    case 0x12: mvmva(sh, op >> 17 & 3, op >> 15 & 3, op >> 13 & 3, lm); break;
    case 0x0C: {
        s64 d1 = S16(C[0]), d2 = S16(C[2]), d3 = S16(C[4]), a = (s32)D[9], b = (s32)D[10], c = (s32)D[11];
        mac3(d2 * c - d3 * b, d3 * a - d1 * c, d1 * b - d2 * a, sh, lm); break; }
    case 0x28: { s64 a = (s32)D[9], b = (s32)D[10], c = (s32)D[11]; mac3(a * a, b * b, c * c, sh, lm); break; }
    case 0x3D: { s64 k = S16(D[8]); mac3(k * (s32)D[9], k * (s32)D[10], k * (s32)D[11], sh, lm); push_rgb(); break; }
    case 0x3E: { s64 k = S16(D[8]); mac3(((s64)(s32)D[25] << sh) + k * (s32)D[9], ((s64)(s32)D[26] << sh) + k * (s32)D[10], ((s64)(s32)D[27] << sh) + k * (s32)D[11], sh, lm); push_rgb(); break; }
    case 0x10: depth_cue(R_ << 16, G_ << 16, B_ << 16, sh, lm); push_rgb(); break;
    case 0x2A: for (i = 0; i < 3; i++) { u32 c = D[20]; depth_cue((s64)(c & 255) << 16, (s64)(c >> 8 & 255) << 16, (s64)(c >> 16 & 255) << 16, sh, lm); push_rgb(); } break;
    case 0x11: depth_cue((s64)(s32)D[9] << 12, (s64)(s32)D[10] << 12, (s64)(s32)D[11] << 12, sh, lm); push_rgb(); break;
    case 0x29: depth_cue((R_ * (s32)D[9]) << 4, (G_ * (s32)D[10]) << 4, (B_ * (s32)D[11]) << 4, sh, lm); push_rgb(); break;
    case 0x1E: light(0, sh, lm, 0); break;
    case 0x20: for (i = 0; i < 3; i++) light(i, sh, lm, 0); break;
    case 0x1B: light(0, sh, lm, 1); break;
    case 0x3F: for (i = 0; i < 3; i++) light(i, sh, lm, 1); break;
    case 0x13: light(0, sh, lm, 2); break;
    case 0x16: for (i = 0; i < 3; i++) light(i, sh, lm, 2); break;
    case 0x1C: light(3, sh, lm, 1); break;
    case 0x14: light(3, sh, lm, 2); break;
    default: die("unknown 3D maths instruction %08X", op);
    }
    if (FLAG & 0x7F87E000) FLAG |= 0x80000000;
}
u32 gte_mfc(int r) {
    switch (r) {
    case 1: case 3: case 5: case 8: case 9: case 10: case 11: return (u32)S16(D[r]);
    case 7: case 16: case 17: case 18: case 19: return D[r] & 0xFFFF;
    case 15: return D[14];
    case 28: case 29: { int i; u32 v = 0; for (i = 0; i < 3; i++) { s32 q = (s32)S16(D[9 + i]) >> 7; if (q < 0) q = 0; if (q > 31) q = 31; v |= q << (i * 5); } return v; }
    }
    return D[r];
}
void gte_mtc(int r, u32 v) {
    switch (r) {
    case 1: case 3: case 5: case 8: case 9: case 10: case 11: D[r] = (u32)S16(v); break;
    case 7: case 16: case 17: case 18: case 19: D[r] = v & 0xFFFF; break;
    case 15: D[12] = D[13]; D[13] = D[14]; D[14] = v; break;
    case 28: D[9] = (v & 31) << 7; D[10] = (v >> 5 & 31) << 7; D[11] = (v >> 10 & 31) << 7; break;
    case 29: case 31: break;
    case 30: D[30] = v; { u32 x = (s32)v < 0 ? ~v : v; D[31] = x ? __builtin_clz(x) : 32; } break;
    default: D[r] = v;
    }
}
u32 gte_cfc(int r) {
    switch (r) { case 4: case 12: case 20: case 26: case 27: case 29: case 30: return (u32)S16(C[r]); }
    return C[r];
}
void gte_ctc(int r, u32 v) {
    switch (r) {
    case 4: case 12: case 20: case 27: case 29: case 30: v = (u32)S16(v); break;
    case 26: v &= 0xFFFF; break;
    case 31: v &= 0x7FFFF000; if (v & 0x7F87E000) v |= 0x80000000;
    }
    C[r] = v;
}
