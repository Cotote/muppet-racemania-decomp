/* With VERIFY=1, every call of a hand-written drawing routine runs the original PS1 code first, then the C version from the same
 * starting point, and compares all of the game's memory. */
#define _GNU_SOURCE
#include "../src/port.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef u32 (*F)(u32, u32, u32, u32, u32, u32, u32, u32, u32, u32, u32, u32, u32, u32, u32);
#define N 0x200000
static u8 *m0, *m1; static u8 s0[1024], s1[1024];
static struct { u32 a; int calls, bad; } st[64]; static int nst;
static void report(void) { int i; for (i = 0; i < nst; i++) fprintf(stderr, "verify %08X %7d calls, %d different\n", st[i].a, st[i].calls, st[i].bad); }
__attribute__((force_align_arg_pointer)) u32 verify_call(u32 addr, void *fn, u32 ret, u32 a, u32 b, u32 c, u32 d, u32 e, u32 f, u32 g, u32 h, u32 i8, u32 i9, u32 i10, u32 i11, u32 i12, u32 i13, u32 i14) {
    static int on = -1, depth; u32 r0, r1, args[15] = {a, b, c, d, e, f, g, h, i8, i9, i10, i11, i12, i13, i14}; Gte g0, g1; int i, k; (void)ret;
    if (on < 0) { on = getenv("VERIFY") ? atoi(getenv("VERIFY")) : 0; if (on) { m0 = malloc(N); m1 = malloc(N); atexit(report); } }
    if (!on || depth) return ((F)fn)(a, b, c, d, e, f, g, h, i8, i9, i10, i11, i12, i13, i14);
    depth++;
    for (i = 0; i < nst; i++) if (st[i].a == addr) break;
    if (i == nst) st[nst++].a = addr;
    st[i].calls++;
    if (on > 1 && st[i].calls % on) { depth--; return ((F)fn)(a, b, c, d, e, f, g, h, i8, i9, i10, i11, i12, i13, i14); }
    memcpy(m0, (void *)RAM_BASE, N); memcpy(s0, (void *)SCRATCH, 1024); g0 = gte;
    interp_pure = 1; r0 = interp_call(addr, args, 15); interp_pure = 0;
    memcpy(m1, (void *)RAM_BASE, N); memcpy(s1, (void *)SCRATCH, 1024); g1 = gte;
    memcpy((void *)RAM_BASE, m0, N); memcpy((void *)SCRATCH, s0, 1024); gte = g0;
    r1 = ((F)fn)(a, b, c, d, e, f, g, h, i8, i9, i10, i11, i12, i13, i14);
    {
        u32 prim = *(u32 *)(m1 + 0xB0EEC) & (N - 1), end = prim + 0x34 * 4; const char *what = NULL; u32 at = 0, x = 0, y = 0;
        static const u32 rets[] = {0x80010000, 0x8001031C, 0x80011774, 0x80012390, 0x8001A304};
        for (k = 0; k < 5; k++) if (rets[k] == addr && r0 != r1) { what = "result"; x = r1; y = r0; }
        if (!what && memcmp(m1, (void *)RAM_BASE, N)) for (k = 0; k < N; k += 4) if (*(u32 *)(m1 + k) != *(u32 *)(RAM_BASE + k) && !(k >= (int)prim && k < (int)end)) { what = "memory"; at = k + RAM_BASE; x = *(u32 *)(RAM_BASE + k); y = *(u32 *)(m1 + k); break; }
        if (!what) for (k = 0x20; k < 0xC4; k += 4) if (((k >= 0x20 && k < 0x54 && k != 0x28) || (k >= 0x60 && k < 0x70) || k == 0x80 || k == 0x88 || (k >= 0xAC && k < 0xC4)) && *(u32 *)(s1 + k) != *(u32 *)(SCRATCH + k)) { what = "fast memory"; at = k; x = *(u32 *)(SCRATCH + k); y = *(u32 *)(s1 + k); break; }
        if (!what) for (k = 0; k < 31; k++) if (gte.c[k] != g1.c[k]) { what = "chip setting"; at = k; x = gte.c[k]; y = g1.c[k]; break; }
        if (!what && addr != 0x80012390 && addr != 0x8001A304 && gte.d[25] != g1.d[25]) { what = "MAC1"; x = gte.d[25]; y = g1.d[25]; }
        if (addr == 0x80094780) { what = r0 != r1 ? "result" : NULL; for (k = i12 & (N - 1); !what && k < (int)(r0 & (N - 1)); k += 4) if (*(u32 *)(m1 + k) != *(u32 *)(RAM_BASE + k)) { what = "shape"; at = k; x = *(u32 *)(RAM_BASE + k); y = *(u32 *)(m1 + k); } } /* its work area also holds PS1 return addresses */
        if (addr == 0x80010B74 && what && !strcmp(what, "chip setting")) what = NULL; /* loads two settings from registers it never filled; nothing reads them afterwards */
        if (what && st[i].bad == 0 && getenv("PRIMS")) {
            u32 p0 = *(u32 *)(m0 + 0xB0EEC) & (N - 1), q; int w = atoi(getenv("PRIMS")), n;
            for (q = p0, n = 0; n < 40; n++, q += w * 4) { fprintf(stderr, "orig"); for (k = 0; k < w; k++) fprintf(stderr, " %08X", *(u32 *)(m1 + q + k * 4)); fprintf(stderr, "\nmine"); for (k = 0; k < w; k++) fprintf(stderr, " %08X", *(u32 *)(RAM_BASE + q + k * 4)); fprintf(stderr, "\n"); }
        }
        if (what && getenv("LIST") && st[i].bad < 2) { int q = 0; for (k = 0; k < N && q < 40; k += 4) if (*(u32 *)(m1 + k) != *(u32 *)(RAM_BASE + k)) { q++; fprintf(stderr, "   %08X mine %08X orig %08X before %08X\n", k + RAM_BASE, *(u32 *)(RAM_BASE + k), *(u32 *)(m1 + k), *(u32 *)(m0 + k)); } }
        if (what && st[i].bad++ < 3) fprintf(stderr, "DIFFERENT %08X call %d at picture %u: %s %08X is %08X, original %08X\n", addr, st[i].calls, vblank_count, what, at, x, y);
    }
    depth--;
    (void)r0; return r1;
}
