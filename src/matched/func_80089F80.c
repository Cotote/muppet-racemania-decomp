#include "common.h"
#include "libgpu.h"
typedef struct { u32 tag; u8 r0, g0, b0, code; short x0, y0; u8 u0, v0; u16 clut; short w, h; } SPRT;
typedef struct { char pad[0x2C0]; u32 ot; } DrawEnv;
u16 gLoadingBar;
extern char D_800AFED8[];
extern char *gPrimEnd;
extern DrawEnv *gDrawBuf;
extern char *gPrimPtr;
void SetDrawMode(void *, int, int, int, void *);

#define S ((SPRT *)gPrimPtr)
#define setSprt(p) setlen(p, 4), setcode(p, 0x64)

static inline void Sprite(short x, short y, short v, short w, short h, short c) {
    if (gPrimPtr + 0x68 < gPrimEnd) {
        setSprt(S);
        setSemiTrans(S, 0);
        S->x0 = x;
        S->y0 = y;
        S->u0 = 0;
        S->v0 = v;
        S->w = w;
        S->h = h;
        S->r0 = c;
        S->g0 = c;
        S->b0 = c;
        S->clut = 0x3030;
        addPrim(&gDrawBuf->ot, gPrimPtr);
        gPrimPtr += sizeof(SPRT);
        SetDrawMode(gPrimPtr, 1, 1, 0x9F, D_800AFED8);
        addPrim(&gDrawBuf->ot, gPrimPtr);
        gPrimPtr += 0xC;
    }
}

void DrawLoadingBar(void) {
    Sprite(0x103, 0xE6, 0xD4, 0x34, 0x1A, 0x80);
    Sprite(0xFE, 0xA6 - gLoadingBar, 0, 0x37, 0xD4, 0x80);
    Sprite(0xF3, 0xE6, 0xD4, 0x34, 0x1A, 0);
    Sprite(0xEE, 0xA6 - gLoadingBar, 0, 0x37, 0xD4, 0);
}
