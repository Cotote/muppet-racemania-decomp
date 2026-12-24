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
extern short D_800DFF70;

/* switches the drawing mode back to the menu font's texture page */
void ResetDrawMode(void) {
    RECT tw;

    tw.x = 0;
    tw.y = 0;
    tw.w = 256;
    tw.h = 256;
    SetDrawMode(gPrimPtr, 1, 1, D_800DFF70 + 0x20, &tw);
    addPrim(gDrawBuf + 0x2B8, gPrimPtr);
    gPrimPtr += sizeof(DR_MODE);
}
