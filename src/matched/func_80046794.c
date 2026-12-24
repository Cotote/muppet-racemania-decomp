#include "common.h"
#include "libgpu.h"
typedef struct { u32 tag; u8 r0, g0, b0, code; short x0, y0; short w, h; } TILE;
typedef struct { short x0, y0, x1, y1; } Box;
typedef struct { int pad; int h; int off; int r0, g0, b0, r1, g1, b1; int pad24[2]; } Sky;
typedef struct { short vx, vy, vz; } SV3;
typedef struct { u8 pad[0x19]; u8 r, g, b; u8 pad1C[0x2E80 - 0x1C]; u32 ot; } View;
short *gCosTable;
int D_800B0628;
short D_800B0C1A, D_800B0C9A;
char *gPrimEnd;
char *gPrimPtr;
extern short gSinTable[];
extern Sky D_800ABBA8, D_800ABBD4;
extern struct { u8 r, g, b; u8 pad[9]; } D_800ACB34[];
extern int D_800B0BE4;
extern int D_800B0CB8;
extern SV3 D_800B0F08;
extern int gCourse;
extern Box D_800B4960[];
extern int D_800D4B88[3];
#define D_800D4B8C D_800D4B88[1]
#define D_800D4B90 D_800D4B88[2]
extern void func_8001F54C(SV3 *, short (*)[3]);
extern void SetTile(void *);

#define T ((TILE *)gPrimPtr)

void UpdateSkyColor(View *vw) {
    int a[3];
    short m[3][3];
    Sky *sky;
    int x0, y0, x1, y1, i, ang;
    int unused[2]; /* reserves 8 bytes of stack in the original */

    if (D_800B0C1A + D_800B0C9A == 0) {
        vw->r = D_800ACB34[gCourse].r;
        vw->g = D_800ACB34[gCourse].g;
        vw->b = D_800ACB34[gCourse].b;
        return;
    }
    sky = &D_800ABBA8;
    x0 = 0xF0;
    if (D_800B0C9A != 0) sky = &D_800ABBD4;
    x1 = 0;
    y0 = 0xF0;
    y1 = 0;
    if (D_800B0CB8 == 1 && gCourse != 2) {
        for (i = 0; i < D_800B0BE4; i++) {
            if (D_800B4960[i].x0 < x0) x0 = D_800B4960[i].x0;
            if (x1 < D_800B4960[i].x1) x1 = D_800B4960[i].x1;
            if (D_800B4960[i].y0 < y0) y0 = D_800B4960[i].y0;
            if (y1 < D_800B4960[i].y1) y1 = D_800B4960[i].y1;
        }
    } else {
        x0 = 0;
        x1 = 0x200;
        y0 = 0;
        y1 = 0xF0;
    }
    if (x1 < x0 || y1 < y0) return;
    if (x0 < 0) x0 = 0;
    if (x1 < 0x200) x1 = 0x200;
    if (y0 < 0) y0 = 0;
    if (y1 < 0xF0) y1 = 0xF0;
    ang = -D_800B0F08.vy & 0xFFF;
    a[0] = gSinTable[ang];
    a[1] = 0;
    a[2] = gCosTable[ang];
    func_8001F54C(&D_800B0F08, m);
    D_800D4B88[0] = (a[0] * m[0][0] + a[1] * m[0][1] + a[2] * m[0][2]) / 4096;
    D_800D4B8C = (a[0] * m[1][0] + a[1] * m[1][1] + a[2] * m[1][2]) / 4096;
    D_800D4B90 = (a[0] * m[2][0] + a[1] * m[2][1] + a[2] * m[2][2]) / 1024;
    if (D_800D4B90 > 0x800)
        D_800D4B8C = D_800D4B8C * 0x280 / D_800D4B90 + sky->off;
    else {
        if (D_800D4B8C > 0) D_800D4B8C = 0x800;
        else D_800D4B8C = -0x800;
    }
    if (D_800B0628 != -0x8000) {
        D_800D4B8C = D_800B0628;
        D_800D4B90 = 0x4000;
    }
    if (gPrimPtr + 0xD0 < gPrimEnd) {
        if (D_800D4B8C - y0 > 0) {
            T->r0 = sky->r0;
            T->g0 = sky->g0;
            T->b0 = sky->b0;
            T->x0 = x0;
            T->y0 = y0;
            if (D_800D4B8C - y0 < 0xF0) {
                T->w = x1 - x0;
                T->h = D_800D4B8C - y0;
            } else {
                T->w = 0x200;
                T->h = 0xF0;
            }
            SetTile(gPrimPtr);
            addPrim(&vw->ot, gPrimPtr);
            gPrimPtr += sizeof(TILE);
            if (y1 - D_800D4B8C - sky->h > 0) {
                T->r0 = sky->r1;
                T->g0 = sky->g1;
                T->b0 = sky->b1;
                T->x0 = x0;
                T->y0 = D_800D4B8C + sky->h;
                T->w = x1 - x0;
                T->h = y1 - D_800D4B8C - sky->h;
                SetTile(gPrimPtr);
                addPrim(&vw->ot, gPrimPtr);
                gPrimPtr += sizeof(TILE);
            }
        } else if (y1 - D_800D4B8C - sky->h > 0) {
            T->r0 = sky->r1;
            T->g0 = sky->g1;
            T->b0 = sky->b1;
            T->x0 = x0;
            T->y0 = D_800D4B8C + sky->h;
            T->w = x1 - x0;
            T->h = y1 - D_800D4B8C - sky->h;
            SetTile(gPrimPtr);
            addPrim(&vw->ot, gPrimPtr);
            gPrimPtr += sizeof(TILE);
        }
    }
}
