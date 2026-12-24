#include "common.h"
/* DrawFogBand - draws one coloured strip of the 256x5 "bar" texture row `row` into ordering-table slot
 * `ot`, bracketed by two draw-environment primitives (switch to the bar's draw env, then back). */
#include "libgpu.h"
typedef struct { u32 tag; u32 code[15]; } DR_ENV;
typedef struct { u32 tag; u8 r0, g0, b0, code; short x0, y0; u8 u0, v0; u16 clut; u16 w, h; } SPRT;
typedef struct {
    u8 pad000[0x170];
    DR_ENV envA;            /* 0x170 */
    DR_ENV envB;            /* 0x1B0 */
    u8 pad1F0[0x2C4 - 0x1F0];
    u32 ot[0xAF0];          /* 0x2C4 */
    DR_ENV envC;            /* 0x2E84 */
    DR_ENV envD;            /* 0x2EC4 */
} DrawEnv;
s8 gViewIndex;
s8 gSplitScreen;
char *gPrimEnd;
DrawEnv *gDrawBuf;
char *gPrimPtr;
#define gSPRT ((SPRT *)gPrimPtr)

void DrawFogBand(int ot, int row, s8 r, s8 g, int b) {
    if (gPrimPtr + 0x9C < gPrimEnd) {
        if (gSplitScreen != 0) {
            if (gViewIndex == 0)
                *(DR_ENV *)gPrimPtr = gDrawBuf->envD;
            else
                *(DR_ENV *)gPrimPtr = gDrawBuf->envC;
        } else {
            *(DR_ENV *)gPrimPtr = gDrawBuf->envA;
        }
        addPrim(&gDrawBuf->ot[ot], gPrimPtr);
        gPrimPtr += sizeof(DR_ENV);
        setlen(gSPRT, 4);
        setcode(gSPRT, 0x64);
        gSPRT->r0 = r;
        gSPRT->g0 = g;
        gSPRT->b0 = b;
        gSPRT->u0 = 0;
        gSPRT->v0 = row * 6 - 0x39;
        gSPRT->x0 = 0x100;
        gSPRT->y0 = 0xC1;
        gSPRT->w = 0x100;
        gSPRT->h = 5;
        addPrim(&gDrawBuf->ot[ot], gPrimPtr);
        gPrimPtr += sizeof(SPRT);
        *(DR_ENV *)gPrimPtr = gDrawBuf->envB;
        addPrim(&gDrawBuf->ot[ot], gPrimPtr);
        gPrimPtr += sizeof(DR_ENV);
    }
}
