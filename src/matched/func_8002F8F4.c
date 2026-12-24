#include "common.h"
#include "libgpu.h"
typedef struct { char pad[0x2C0]; u32 ot; } DrawEnv;
typedef struct { short tpage; short clut; char pad[12]; } TexInfo;
typedef struct { u32 tag; u8 r0, g0, b0, code; short x0, y0; u8 u0, v0; u16 clut; u16 w, h; } SPRT;
void SetDrawMode(void *, int, int, int, void *);
extern char D_800AFED8[];
extern short D_800B0B08;
extern char *gPrimEnd;
extern DrawEnv *gDrawBuf;
extern char *gPrimPtr;
extern TexInfo gTextures[];
#define gSPRT ((SPRT *)gPrimPtr)

/* adds a textured sprite plus its draw mode */
void DrawSprite(short x, short y, u8 u, u8 v, u16 w, u16 h, u8 r, u8 g, u8 b, short tex, u16 clut, int mode) {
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
        D_800B0B08 = tex + mode;
        gSPRT->clut = gTextures[tex].clut + clut;
        addPrim(&gDrawBuf->ot, gPrimPtr);
        gPrimPtr += sizeof(SPRT);
        SetDrawMode(gPrimPtr, 1, 1, gTextures[tex].tpage + mode, D_800AFED8);
        addPrim(&gDrawBuf->ot, gPrimPtr);
        gPrimPtr += 12;
    }
}
