#include "memcard.h"
#include "libgpu.h"
typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    short x0, y0, w, h;
} TILE;
typedef struct {
    u32 tag;
    u32 code[2];
} DR_MODE;
extern char *gPrimPtr;
extern char *gDrawBuf;
u16 GetTPage(int, int, int, int);
void SetDrawMode(void *, int, int, int, RECT *);

/* fades the whole screen: 0x80 = normal, lower = darker */
void DrawFade(int r, int g, int b) {
    TILE *t;

    t = (TILE *)gPrimPtr;
    t->w = 512;
    t->h = 240;
    t->x0 = 0;
    t->y0 = 0;
    setlen(gPrimPtr, 3);
    setcode(gPrimPtr, 0x60);
    setcode(gPrimPtr, getcode(gPrimPtr) | 2);
    if (r != 0x80 || g != 0x80 || b != 0x80) {
        RECT tw;
        int r1, g1, b1;

        r1 = (0x80 - r) * 2;
        g1 = (0x80 - g) * 2;
        b1 = (0x80 - b) * 2;
        if (r1 > 255)
            r1 = 255;
        if (r1 < 0)
            r1 = 0;
        if (g1 > 255)
            g1 = 255;
        if (g1 < 0)
            g1 = 0;
        if (b1 > 255)
            b1 = 255;
        if (b1 < 0)
            b1 = 0;
        ((TILE *)gPrimPtr)->r0 = r1;
        ((TILE *)gPrimPtr)->g0 = g1;
        ((TILE *)gPrimPtr)->b0 = b1;
        addPrim(gDrawBuf + 0x2C0, gPrimPtr);
        gPrimPtr += sizeof(TILE);
        tw.x = 0;
        tw.y = 0;
        tw.w = 256;
        tw.h = 256;
        SetDrawMode(gPrimPtr, 1, 1, GetTPage(0, 2, 0, 0), &tw);
        addPrim(gDrawBuf + 0x2C0, gPrimPtr);
        gPrimPtr += sizeof(DR_MODE);
    }
}
