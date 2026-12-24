#include "common.h"
#include "libgpu.h"
typedef struct { char pad[0x2C0]; u32 ot; } DrawEnv;
typedef struct { u32 tag; u8 r0, g0, b0, code; short x0, y0; short w, h; } TILE;
void SetTile(void *);
extern char *gPrimEnd;
extern DrawEnv *gDrawBuf;
extern char *gPrimPtr;

void DrawRect(short x, short y, short w, short h, u8 r, u8 g, u8 b) {
    if (gPrimPtr + 0x34 < gPrimEnd) {
        SetTile(gPrimPtr);
        ((TILE *)gPrimPtr)->x0 = x;
        ((TILE *)gPrimPtr)->y0 = y;
        ((TILE *)gPrimPtr)->w = w;
        ((TILE *)gPrimPtr)->h = h;
        ((TILE *)gPrimPtr)->r0 = r;
        ((TILE *)gPrimPtr)->g0 = g;
        ((TILE *)gPrimPtr)->b0 = b;
        addPrim(&gDrawBuf->ot, gPrimPtr);
        gPrimPtr += sizeof(TILE);
    }
}
