#include "common.h"
#include "libgpu.h"
typedef struct { char pad[0x2C0]; u32 ot; } DrawEnv;
typedef struct { short tpage; short clut; char pad[12]; } TexInfo;
typedef struct { u32 tag; u8 r0, g0, b0, code; short x0, y0; short w, h; } TILE;
void SetTile(void *);
void SetDrawMode(void *, int, int, int, void *);
extern char D_800AFED8[];
extern short D_800B0B08;
extern char *gPrimEnd;
extern DrawEnv *gDrawBuf;
extern char *gPrimPtr;
extern TexInfo gTextures[];
#define gTILE ((TILE *)gPrimPtr)

/* adds a (semi-transparent) filled rectangle plus its draw mode */
void DrawRectBlend(short x, short y, short w, short h, u16 r, u16 g, u16 b, short mode) {
    char *p;

    if (gPrimPtr + 0x68 < gPrimEnd) {
        SetTile(gPrimPtr);
        if (mode == 0x60) {
            setSemiTrans(gTILE, 0);
        } else {
            setSemiTrans(gTILE, 1);
        }
        gTILE->x0 = x;
        gTILE->y0 = y;
        gTILE->w = w;
        gTILE->h = h;
        gTILE->r0 = r;
        gTILE->g0 = g;
        gTILE->b0 = b;
        p = gPrimPtr;
        gPrimPtr += sizeof(TILE);
        addPrim(&gDrawBuf->ot, p);
        SetDrawMode(gPrimPtr, 1, 1, gTextures[15].tpage + mode, D_800AFED8);
        D_800B0B08 = mode + 15;
        addPrim(&gDrawBuf->ot, gPrimPtr);
        gPrimPtr += 12;
    }
}
