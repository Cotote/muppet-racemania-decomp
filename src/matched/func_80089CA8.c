#include "common.h"
#include "libgpu.h"
/* PickRandomCourse - picks a random track id from the 7x4 track table that is allowed (row 6 only if
 * unlocked) and is not one of the last three picks.
 * AddLoadingSprite - adds a textured sprite (texture page 0x9F, CLUT 0x3030) plus its draw mode. */
typedef struct { char pad[0x2C0]; u32 ot; } DrawEnv;
typedef struct { u32 tag; u8 r0, g0, b0, code; short x0, y0; u8 u0, v0; u16 clut; short w, h; } SPRT;
void SetDrawMode(void *, int, int, int, void *);
extern char D_800AFED8[];
extern char *gPrimEnd;
extern DrawEnv *gDrawBuf;
extern char *gPrimPtr;
extern s8 gCourseGrid[9][4];
extern u8 *gRandomBytes;
extern short gCourseFlags[7][4][4];
s8 D_800B0A1C;
s8 D_800B0A1D;
s8 D_800B0A1E;
#define gSPRT ((SPRT *)gPrimPtr)

s8 PickRandomCourse(void) {
    s8 cup;
    int slot;
    s8 t;

again:
    cup = *gRandomBytes++ % 7;
    slot = *gRandomBytes++ & 3;
    if (cup < 6 && slot == 3)
        goto again;
    if (cup == 6 && !(gCourseFlags[cup][slot][0] & 1))
        goto again;
    t = gCourseGrid[cup][slot];
    if (t == -1 || t == D_800B0A1C || t == D_800B0A1D || t == D_800B0A1E)
        goto again;
    D_800B0A1E = D_800B0A1D;
    D_800B0A1D = D_800B0A1C;
    D_800B0A1C = t;
    return t;
}

void AddLoadingSprite(short x, short y, u8 u, u8 v, u16 w, u16 h, u8 r, u8 g, u8 b, short mode) {
    char *p;

    if (gPrimPtr + 0x68 < gPrimEnd) {
        setlen(gSPRT, 4);
        setcode(gSPRT, 0x64);
        if (mode == 0x60) {
            setSemiTrans(gSPRT, 0);
        } else {
            setSemiTrans(gSPRT, 1);
        }
        gSPRT->x0 = x;
        gSPRT->y0 = y;
        gSPRT->u0 = u;
        gSPRT->v0 = v;
        gSPRT->w = w;
        gSPRT->h = h;
        gSPRT->r0 = r;
        gSPRT->g0 = g;
        gSPRT->b0 = b;
        gSPRT->clut = 0x3030;
        p = gPrimPtr;
        gPrimPtr += sizeof(SPRT);
        addPrim(&gDrawBuf->ot, p);
        SetDrawMode(gPrimPtr, 1, 1, 0x9F, D_800AFED8);
        addPrim(&gDrawBuf->ot, gPrimPtr);
        gPrimPtr += 12;
    }
}
