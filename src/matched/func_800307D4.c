#include "common.h"
/* DrawTriangle - draws a flat triangle (pointing up, width w, height h) at screen (x, y), turned by
 * `ang`, in colour (r, g, b); skipped when it is completely off screen (512x240). */
#include "libgpu.h"
typedef struct { char pad[0x2C0]; u32 ot; } DrawEnv;
typedef struct { u32 tag; u8 r0, g0, b0, code; short x0, y0, x1, y1, x2, y2; } POLY_F3;
extern char *gPrimEnd;
extern DrawEnv *gDrawBuf;
extern char *gPrimPtr;
extern short gSinTable[];
extern short *gCosTable;
#define gPOLY ((POLY_F3 *)gPrimPtr)

void DrawTriangle(short x, short y, short ang, u8 r, u8 g, u8 b, short w, int h) {
    short px[4];
    short py[4];
    short sx[4];
    short sy[4];
    short i;
    int s, c;
    char *p;

    if (gPrimPtr + 0x34 < gPrimEnd) {
        py[0] = -h;
        px[2] = -w;
        px[0] = 0;
        px[1] = w;
        py[1] = w;
        py[2] = w;
        s = gSinTable[ang];
        c = gCosTable[ang];
        for (i = 0; i < 3; i++) {
            sx[i] = x + (px[i] * c - py[i] * s) / 10240;
            sy[i] = y + (px[i] * s + py[i] * c) / 16384;
        }
        if ((sx[0] < 0 && sx[1] < 0 && sx[2] < 0) || (sx[0] >= 512 && sx[1] >= 512 && sx[2] >= 512))
            return;
        if ((sy[0] < 0 && sy[1] < 0 && sy[2] < 0) || (sy[0] >= 240 && sy[1] >= 240 && sy[2] >= 240))
            return;
        setlen(gPOLY, 4);
        setcode(gPOLY, 0x20);
        setSemiTrans(gPOLY, 0);
        gPOLY->x0 = sx[0];
        gPOLY->y0 = sy[0];
        gPOLY->x1 = sx[1];
        gPOLY->y1 = sy[1];
        gPOLY->x2 = sx[2];
        gPOLY->y2 = sy[2];
        gPOLY->r0 = r;
        gPOLY->g0 = g;
        gPOLY->b0 = b;
        p = gPrimPtr;
        gPrimPtr += sizeof(POLY_F3);
        addPrim(&gDrawBuf->ot, p);
    }
}
