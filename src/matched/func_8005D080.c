#include "common.h"
#include "libgpu.h"
/* DrawSkyTiles - sky backdrop: keeps the sky scroll (D_800B0B40) in step with the camera yaw, then tiles
 * the sky texture (64-wide SPRTs, 32-pixel rows) across the screen, skipping tiles outside every
 * split-screen clip rect in the scratchpad, with a DR_MODE (texture page) before each half.
 * Matching notes: u doubles as the clip-copy counter, the tile y is recomputed as (v - skip) after the
 * DR_MODE call, vis/k are block-local */
typedef struct { u32 tag; u8 r0, g0, b0, code; short x0, y0; u8 u0, v0; u16 clut; short w, h; } SPRT;
typedef struct { short x, y, w, h; } RECT;
typedef struct { int vx, vy, vz, pad; } VEC;
typedef struct { short x0, y0, x1, y1; } Clip;
typedef struct { char pad[0x2E80]; u32 ot; } DrawEnv;
void SetDrawMode(void *, int, int, int, RECT *);

extern int D_800ABBA8;
extern int D_800ABBAC[];
extern int D_800B0BE4;
extern int D_800B0CB8;
extern short D_800B0D0E;
extern short D_800B0F0A;
extern Clip D_800B4960[];
extern VEC D_800D4B88;
extern short D_800DFFC0;
extern u16 D_800DFFC2;

int D_800B0624;
int D_800B0684;
int D_800B0B40;
int D_800B0BC4;
int D_800B0CDC;
u32 gPrimEnd;
DrawEnv *gDrawBuf;
char *gPrimPtr;

#define CLIPS ((Clip *)0x1F800000)
#define S ((SPRT *)gPrimPtr)

void DrawSkyTiles(void) {
    RECT rc;
    int i;
    int a;
    int skip, w, h, v, y, u, x, xx;
    Clip *c, *cc;

    if (D_800B0CB8 == 1 && D_800B0BE4 == 0)
        return;
    c = CLIPS;
    if (D_800B0CB8 == 1) {
        for (u = 0; u < D_800B0BE4; u++)
            CLIPS[u] = D_800B4960[u];
    } else {
        CLIPS[0].x0 = 0;
        D_800B0BE4 = 1;
        CLIPS[0].x1 = 0x200;
        CLIPS[0].y0 = 0xF0;
        CLIPS[0].y1 = 0;
    }
    if (D_800B0684 == -1) {
        int a0 = -D_800B0F0A;
        D_800B0CDC = a0;
        D_800B0BC4 = a0;
        D_800B0B40 = ((a0 * 0xE00 / 8192) & 0xFF) % D_800ABBA8;
    } else {
        D_800B0CDC = -D_800B0F0A - D_800B0CDC;
        if (D_800B0CDC < -0x800)
            D_800B0CDC += 0x1000;
        else if (D_800B0CDC > 0x800)
            D_800B0CDC -= 0x1000;
        D_800B0BC4 += D_800B0CDC;
        D_800B0CDC = -D_800B0F0A;
        a = (D_800B0BC4 * 0xE00 / 8192) & 0xFF;
        a -= D_800B0684;
        if (a < -0x80)
            a += 0x100;
        else if (a > 0x80)
            a -= 0x100;
        D_800B0B40 = (D_800B0B40 + a) % D_800ABBA8;
        while (D_800B0B40 < 0)
            D_800B0B40 += D_800ABBA8;
    }
    D_800B0684 = (D_800B0BC4 * 0xE00 / 8192) & 0xFF;
    if (D_800D4B88.vy < 0) {
        skip = -D_800D4B88.vy;
        D_800D4B88.vy = 0;
    } else {
        skip = 0;
    }
    if (D_800B0624 != -0x8000)
        D_800B0B40 = D_800B0624;
    if (D_800ABBAC[0] >= skip && skip >= 0 && D_800D4B88.vz > 0x800) {
    D_800B0D0E = D_800ABBAC[0] - skip;
    if (D_800B0D0E + D_800D4B88.vy > 0xF0)
        D_800B0D0E = 0xF0 - D_800D4B88.vy;
    skip -= D_800D4B88.vy;
    if (D_800ABBA8 <= 0x100)
        w = D_800ABBA8;
    if (D_800ABBA8 > 0x100)
        w = 0x100;
    h = 0x20;
    if (D_800B0D0E >= 0)
    for (v = 0; v < D_800ABBAC[0]; v += 0x20) {
        if (D_800ABBAC[0] < v + 0x20)
            h = D_800ABBAC[0] - v;
        if ((u32)((v - skip) + 0x1F) < 0x10F) {
            for (u = 0; u < w; u += 0x40) {
                for (xx = -D_800B0B40; xx + u < 0x200; xx += D_800ABBA8) {
                    x = u + xx;
                    if ((u32)(x + 0x3F) < 0x23F) {
                        int vis = 0;
                        int k;
                        if (D_800B0CB8 == 0) {
                            vis = 1;
                        } else {
                            for (k = 0; k < D_800B0BE4; k++) {
                                if (!(c[k].x1 < u + xx || u + xx + 0x40 < c[k].x0 || c[k].y1 < (v - skip) || (v - skip) + h < c[k].y0)) {
                                    vis = 1;
                                    break;
                                }
                            }
                        }
                        if (vis == 1 && (u32)(gPrimPtr + 0x34) < gPrimEnd) {
                            setlen(S, 4);
                            setcode(S, 0x64);
                            setcode(S, getcode(S) | 1);
                            S->clut = D_800DFFC2;
                            S->u0 = u;
                            S->v0 = v;
                            S->w = 0x40;
                            S->h = h;
                            S->x0 = u + xx;
                            S->y0 = (v - skip);
                            addPrim(&gDrawBuf->ot, gPrimPtr);
                            gPrimPtr += sizeof(SPRT);
                        }
                    }
                }
            }
            if ((u32)(gPrimPtr + 0x34) < gPrimEnd) {
                rc.w = 0x100;
                rc.h = 0x100;
                rc.x = 0;
                rc.y = 0;
                SetDrawMode(gPrimPtr, 1, 1, D_800DFFC0, &rc);
                addPrim(&gDrawBuf->ot, gPrimPtr);
                gPrimPtr += 0xC;
            }
            for (u = 0x100; u < D_800ABBA8; u += 0x40) {
                for (xx = -D_800B0B40; xx + u < 0x200; xx += D_800ABBA8) {
                    x = u + xx;
                    if ((u32)(x + 0x3F) < 0x23F) {
                        int vis = 0;
                        int k;
                        if (D_800B0CB8 == 0) {
                            vis = 1;
                        } else {
                            for (k = 0; k < D_800B0BE4; k++) {
                                if (!(c[k].x1 < x || x + 0x40 < c[k].x0 || c[k].y1 < (v - skip) || (v - skip) + 0x20 < c[k].y0)) {
                                    vis = 1;
                                    break;
                                }
                            }
                        }
                        if (vis == 1 && (u32)(gPrimPtr + 0x34) < gPrimEnd) {
                            setlen(S, 4);
                            setcode(S, 0x64);
                            setcode(S, getcode(S) | 1);
                            S->clut = D_800DFFC2;
                            S->u0 = u;
                            S->v0 = v;
                            S->w = 0x40;
                            S->h = 0x20;
                            S->x0 = u + xx;
                            S->y0 = (v - skip);
                            addPrim(&gDrawBuf->ot, gPrimPtr);
                            gPrimPtr += sizeof(SPRT);
                        }
                    }
                }
            }
            if ((u32)(gPrimPtr + 0x34) < gPrimEnd) {
                rc.h = rc.w = 0x100;
                rc.x = 0;
                rc.y = 0;
                SetDrawMode(gPrimPtr, 1, 1, D_800DFFC0 + 2, &rc);
                addPrim(&gDrawBuf->ot, gPrimPtr);
                gPrimPtr += 0xC;
            }
        }
    }
}
}
