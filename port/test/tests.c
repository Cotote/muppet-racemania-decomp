/* Compares the PC versions of routines with the game's original machine code, run on the small PS1 processor. */
#include "../src/port.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
static u32 s = 12345;
static u32 rn(void) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
#define T 0x80700000u /* free memory for test data */
static int bad, total;
static Gte g0;
static void rnd_gte(void) {
    int i; memset(&gte, 0, sizeof gte);
    for (i = 0; i < 32; i++) { gte_mtc(i, rn() & (rn() & 1 ? 0x0FFF0FFF : 0xFFFFFFFF)); }
    for (i = 0; i < 31; i++) gte_ctc(i, rn() % 5 ? (rn() & 0x0FFF0FFF) : rn());
    for (i = 5; i < 8; i++) gte_ctc(i, (s32)rn() >> 18); gte_ctc(26, 160 + rn() % 400); gte_ctc(24, 256 << 16); gte_ctc(25, 120 << 16);
    gte_ctc(29, 0x155); gte_ctc(30, 0x100);
}
/* one comparison: same registers and memory for both, then compare the result, the memory and the chip */
typedef u32 (*F)(u32, u32, u32, u32, u32, u32, u32, u32, u32, u32, u32, u32, u32, u32, u32);
static int one(const char *name, u32 addr, u32 *a, int n, int ret, int chip, u32 mem, int memn) {
    static u8 m0[0x20000], m1[0x20000]; u32 r0, r1; Gte g1; static int said; static const char *lastn; if (lastn != name) said = 0; lastn = name;
    F f = (F)native_at(addr);
    total++;
    memcpy(m0, (void *)mem, memn); g0 = gte;
    interp_pure = 1; r0 = interp_call(addr, a, n); interp_pure = 0;
    memcpy(m1, (void *)mem, memn); g1 = gte;
    memcpy((void *)mem, m0, memn); gte = g0;
    r1 = f(a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7], a[8], a[9], a[10], a[11], a[12], a[13], a[14]);
    if ((ret && r0 != r1) || memcmp(m1, (void *)mem, memn) || (chip == 1 && memcmp(&g1, &gte, sizeof gte)) || (chip == 2 && memcmp(g1.c, gte.c, 31 * 4))) {
        bad++;
        if (said++ < 3) {
            int i; printf("  %s differs: returned %08X, original %08X;", name, r1, r0);
            for (i = 0; i < memn; i += 4) if (*(u32 *)(m1 + i) != *(u32 *)(mem + i)) { printf(" memory +%X: %08X, original %08X;", i, *(u32 *)(mem + i), *(u32 *)(m1 + i)); break; }
            if (chip) for (i = chip == 2 ? 32 : 0; i < 64; i++) if (((u32 *)&g1)[i] != ((u32 *)&gte)[i]) { printf(" chip %d: %08X, original %08X", i, ((u32 *)&gte)[i], ((u32 *)&g1)[i]); break; }
            printf("  args %08X %08X\n", a[0], a[1]);
        }
        memcpy((void *)mem, m1, memn); return 0;
    }
    return 1;
}
static void fill(u32 a, int n, u32 mask) { int i; for (i = 0; i < n; i += 4) *(u32 *)(a + i) = rn() & mask; }
static void report(const char *n) { static int b0, t0; printf("%-28s %6d tests, %d wrong\n", n, total - t0, bad - b0); b0 = bad; t0 = total; fflush(stdout); }
int run_draw_tests(void) __attribute__((weak));
int run_tests(void) {
    int k, i; u32 a[16] = {0};
#define LOOP(c) for (k = 0; k < (c); k++)
    LOOP(20000) { rnd_gte(); a[0] = rn() >> (rn() % 32); if ((s32)a[0] < 0) a[0] >>= 1; one("SquareRoot0", 0x80093D70, a, 1, 1, 0, T, 4); } report("SquareRoot0");
    LOOP(20000) { a[0] = (s32)rn() >> (rn() % 24 + 5); a[1] = (s32)rn() >> (rn() % 24 + 5); one("ratan2", 0x80095010, a, 2, 1, 0, T, 4); } report("ratan2");
    LOOP(5000) { rnd_gte(); for (i = 0; i < 4; i++) *(s32 *)(T + i * 4) = (s32)rn() >> (17 + rn() % 8); if (!*(int *)T) *(int *)T = 1; a[0] = T; a[1] = T + 32; one("VectorNormal", 0x80093EA0, a, 2, 0, 0, T, 64); } report("VectorNormal");
    LOOP(5000) { rnd_gte(); fill(T, 128, 0x1FFF1FFF); a[0] = T; a[1] = T + 32; a[2] = T + (rn() % 3) * 32; one("MulMatrix0", 0x800940B0, a, 3, 1, 1, T, 128); } report("MulMatrix0");
    LOOP(5000) { rnd_gte(); for (i = 0; i < 8; i++) *(s32 *)(T + i * 4) = (s32)rn() >> 18; a[0] = T; a[1] = T + 16; a[2] = T + 32; one("OuterProduct0", 0x8009440C, a, 3, 0, 1, T, 64); } report("OuterProduct0");
#define PTR(n) for (i = 0; i < (n); i++) a[i] = T + i * 16
    static const struct { const char *n; u32 a; int c, v; } p[] = {{"RotTransPers", 0x80094480, 4, 1}, {"RotTransPers4", 0x800944E0, 10, 4}, {"RotAverage3", 0x80094560, 8, 3}, {"RotAverage4", 0x800945C0, 10, 4}, {"RotAverageNclip3", 0x80094640, 9, 3}, {"RotAverageNclip4", 0x800946D0, 11, 4}};
    for (int q = 0; q < 6; q++) { LOOP(5000) { rnd_gte(); fill(T, 256, 0x01FF01FF); PTR(p[q].c); one(p[q].n, p[q].a, a, p[q].c, 1, 1, T, 256); } report(p[q].n); }
    LOOP(2000) { rnd_gte(); a[0] = rn(); a[1] = rn() & 0xFFFFFFF; a[2] = rn(); one("NormalClip", 0x800944B0, a, 3, 1, 0, T, 4); } report("NormalClip");
    LOOP(5000) { rnd_gte(); a[0] = rn(); a[1] = rn() & 0x1FFF; a[2] = rn() & 0x1FFF; a[3] = rn() & 0x1FFF; one("GteDepthCueLight", 0x800203BC, a, 4, 1, 0, T, 4); } report("GteDepthCueLight");
    *(s16 *)0x800ADE6C = 1024; *(s16 *)0x800ADE6E = 512; /* screen memory size, set by ResetGraph */
    LOOP(500) { fill(T, 64, 0xFFFFFFFF); *(s16 *)T = rn() % 1024; *(s16 *)(T + 2) = rn() % 512; *(s16 *)(T + 4) = rn() % 1024; *(s16 *)(T + 6) = rn() % 512; *(s16 *)(T + 8) = rn() % 1024; *(s16 *)(T + 10) = rn() % 512; *(u8 *)(T + 24) = rn() & 1; *(u32 *)(T + 28) = 0; a[0] = T + 28; a[1] = T; one("SetDrawEnv", 0x80096438, a, 2, 0, 0, T, 100); } report("SetDrawEnv");
    { /* sound: pitch and volume sums against Sony's own code, called with its variables set by hand */
        int snd_pitch(int, int, int, int); void snd_volume(int, int, int, int, int, int, int, int *, int *);
        LOOP(20000) { u32 r0, r1; a[0] = rn() % 128; a[1] = rn() % 256 - 64; a[2] = rn() % 128; a[3] = rn() % 128; interp_pure = 1; r0 = interp_call(0x8009CB14, a, 4) & 0xFFFF; interp_pure = 0; r1 = snd_pitch(a[0], (s16)a[1], a[2], a[3]); total++; if (r0 != r1 && bad++ < 5) printf("  pitch %d %d %d %d: %X, original %X\n", (int)a[0], (int)a[1], (int)a[2], (int)a[3], r1, r0); } report("sound pitch");
        LOOP(20000) {
            int l = rn() % 128, r = rn() & 1 ? l : (int)(rn() % 128), m, pan, ol, or_, x, y, ma = rn() % 128, pv = rn() % 128, pp = rn() % 128, tv = rn() % 128, tp = rn() % 128; u8 *g = (u8 *)0x800D8008;
            if (!l && !r) continue; if (l == r) { m = l; pan = 0x40; } else if (r < l) { m = l; pan = (r << 6) / l; } else { m = r; pan = 0x7F - (l << 6) / r; }
            fill(0x800D7FF0, 0x20, 0); *(u32 *)0x800D4218 = T; *(u8 *)(T + 0x18) = ma; g[-0x14] = m; g[-0xE] = pv; g[-0xB] = tv; g[-0xA] = tp; *(u8 *)0x800D7FFB = pp; *(u8 *)0x800D7FF5 = pan; *(s16 *)0x800D8004 = 0x21; *(s16 *)0x800D8008 = 3; *(s32 *)0x800D1598 = 0;
            a[0] = 1; a[1] = 0x1000; interp_pure = 1; interp_call(0x8009D2B0, a, 2); interp_pure = 0; ol = *(s16 *)(0x800D8B70 + 3 * 16); or_ = *(s16 *)(0x800D8B72 + 3 * 16);
            snd_volume(ma, pv, pp, tv, tp, l, r, &x, &y); total++; if ((x != ol || y != or_) && bad++ < 5) printf("  volume m%d %d %d %d %d l%d r%d: %d %d, original %d %d\n", ma, pv, pp, tv, tp, l, r, x, y, ol, or_);
        } report("sound volume");
    }
    { /* drawing routines the game never calls */
        static const struct { const char *n; u32 a; int args, chip; } q[] = {{"LightPoint", 0x8001059C, 2, 0}, {"ColourPoint", 0x800105C4, 2, 0}, {"SetTransByLight", 0x80010614, 1, 1}, {"SetTransXYZ", 0x80010648, 3, 1}, {"ScaleMatrixT", 0x80010700, 3, 1}, {"SetRotScaledOut", 0x800108B8, 3, 1}, {"SetRotProduct", 0x800109A8, 2, 1},
            {"SetRotWide", 0x80010C9C, 0, 1}, {"SetRotUnit", 0x80010CBC, 0, 1}, {"MatrixProduct", 0x80010CD8, 3, 1}, {"MatrixByLight", 0x80010DC8, 2, 1}, {"SetRot", 0x80010C70, 1, 1}, {"VectorLength", 0x8001136C, 3, 0}, {"CrossProduct", 0x800119D0, 3, 0}, {"SwapBack", 0x8001F6A8, 2, 1}, {"ReadScreenPoints", 0x8001F6D0, 1, 0}, {"SetColourColumns", 0x8001F6E0, 1, 1}, {"LightColour", 0x8001F71C, 3, 0}, {"ShineView", 0x8001F780, 0, 0}, {"ShinePosition", 0x8001F8B4, 3, 0}, {"AnglesToMatrix", 0x8001F54C, 2, 0}};
        for (int z = 0; z < 21; z++) { LOOP(3000) {
            int xyz = q[z].a == 0x80010648 || q[z].a == 0x8001136C; rnd_gte(); for (i = 0; i < 40; i++) *(s16 *)(T + i * 2) = (s16)rn() >> 3;
            a[0] = xyz ? (s32)rn() >> 21 : T; a[1] = xyz ? (s32)rn() >> 21 : q[z].a == 0x8001F6A8 || q[z].a == 0x8001F71C ? rn() : T + 32; a[2] = xyz ? (s32)rn() >> 21 : q[z].a == 0x8001F8B4 ? rn() & 0x01FF01FF : T + 64;
            if (q[z].a == 0x800119D0 || q[z].a == 0x8001059C || q[z].a == 0x800105C4 || q[z].a == 0x80010614) for (i = 0; i < 16; i++) *(s32 *)(T + i * 4) = (s32)rn() >> 18;
            if (q[z].a == 0x8001F8B4) a[1] = T + 32;
            one(q[z].n, q[z].a, a, q[z].args, q[z].a == 0x8001136C, q[z].chip ? 2 : 0, T, 128); } report(q[z].n); }
    }
    if (run_draw_tests) run_draw_tests();
    printf("%d tests, %d wrong\n", total, bad); return bad != 0;
}
int t_one(const char *name, u32 addr, u32 *a, int n, int ret, int chip, u32 mem, int memn) { return one(name, addr, a, n, ret, chip, mem, memn); }
void t_report(const char *n) { report(n); }
u32 t_rn(void) { return rn(); }
void t_gte(void) { rnd_gte(); }
