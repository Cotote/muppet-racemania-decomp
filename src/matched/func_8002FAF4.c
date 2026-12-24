#include "common.h"
#include "libgpu.h"
typedef struct { char pad[0x2C0]; u32 ot; } DrawEnv;
typedef struct { short tpage; short clut; char pad[12]; } TexInfo;
extern short D_800B0B08;
extern char *gPrimEnd;
extern DrawEnv *gDrawBuf;
extern char *gPrimPtr;
extern TexInfo gTextures[];
#define gFT4 ((POLY_FT4 *)gPrimPtr)

void DrawSpriteScaled(short x, short y, int w, int h, u16 u, u16 v, u16 tw, u16 th, u8 r, u8 g, u8 b,
                   short tex, u16 clut, int mode) {
    if (gPrimPtr + 0x34 < gPrimEnd) {
        setPolyFT4(gFT4);
        if (mode == 0x60) {
            setSemiTrans(gFT4, 0);
        } else {
            setSemiTrans(gFT4, 1);
        }
        setRGB0(gFT4, r, g, b);
        setXYWH(gFT4, x, y, w, h);
        gFT4->clut = gTextures[tex].clut + clut;
        gFT4->tpage = gTextures[tex].tpage + mode;
        setUVWH(gFT4, u, v, tw, th);
        D_800B0B08 = tex;
        addPrim(&gDrawBuf->ot, gPrimPtr);
        gPrimPtr += sizeof(POLY_FT4);
    }
}
