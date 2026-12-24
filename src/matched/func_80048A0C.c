#include "common.h"
/* DrawMiniMap - draws the track mini-map: the map picture (DrawSprite) for tracks that have one
 * (course flag 2; the map rectangle/world box comes from D_800AC6DC), every racer's marker
 * (spinning icon when boosting/hit, else a blinking dot), the next checkpoint marker (cycled every
 * 33 frames) and the level-20 target marker. */
typedef struct { u16 flags; char pad[10]; } CourseInfo;
typedef struct { u8 u, v, w, h; int x0, y0, x1, y1; } MapInfo;
typedef struct { u8 pad[7]; u8 f7, f8, f9, u, v, clut, on; u8 pad2[6]; } Icon;
typedef struct { u8 u, v, w, h, f4, f5; } Marker;
typedef struct { short f0; char pad[30]; } Cell;
typedef struct { int pad, x, z; } Pt;
typedef struct {
    int x, y, z;
    short fC, fE;
    char pad10[0x440 - 0x10];
    short f440;
    char pad442[0x496 - 0x442];
    u16 f496;
    char pad498[0x4B2 - 0x498];
    u8 f4B2;
    char pad4B3[0x504 - 0x4B3];
} Player;
extern CourseInfo D_800ACB3A[];
extern MapInfo D_800AC6DC[];
extern Icon gCharacterIcons[];
extern Marker D_800AC9C0[];
extern Player gRacers[];
extern int gCourse;
extern int D_800B0B6C, D_800B0B74, D_800B0B80, D_800B0B88;
s8 gSplitScreen;
s8 D_800B068F;
extern short gNumRacers, gNumExtraRacers, gMode, gNumCameras, D_800B07E6;
extern u16 gModeFlags;
extern int gRaceTime, gFrameCount, gTicks;
extern short gSinTable[];
extern s8 D_800B0EBC, D_800B0E32, D_800B0E38;
extern u16 gCourseFlags[][4][4];
extern Cell D_800E1B84[];
extern Cell D_800E2184[];
extern Pt *D_800D1C78;
extern int gChicken, D_800CB660;
void DrawSprite(short, short, u8, u8, int, int, int, int, int, int, int, int);
void DrawSpriteRotated(short, short, int, int, int, int, int, int, int, int, int, int, int, int, int, int);
void DrawTriangle(short, short, short, int, int, int, int, int);

void DrawMiniMap(void) {
    u8 a, b;
    int w;
    int h;
    int x0, y0, dx, dz, cx, cy;
    short i;
    short r[2];
    int x, y;
    u8 c;
    Player *p;
    Marker *m;
    Pt *q;
    u16 s;

    if (D_800ACB3A[gCourse].flags & 2) {
        a = D_800AC6DC[gCourse].u;
        b = D_800AC6DC[gCourse].v;
        w = abs(D_800AC6DC[gCourse].w);
        h = abs(D_800AC6DC[gCourse].h);
        x0 = D_800AC6DC[gCourse].x0;
        y0 = D_800AC6DC[gCourse].y0;
        dx = abs(D_800AC6DC[gCourse].x1 - x0);
        dz = abs(D_800AC6DC[gCourse].y1 - y0);
    } else {
        a = 0x80;
        b = 0xC0;
        w = 0x60;
        x0 = D_800B0B6C;
        y0 = D_800B0B88;
        h = 0x40;
        dx = D_800B0B74 - x0;
        dz = y0 - D_800B0B80;
    }
    cx = 0x1E0 - w;
    if (gSplitScreen == 1)
        cy = 0x78 - ((u32)h >> 1);
    else
        cy = 0xE1 - h;
    for (i = 0; i < gNumRacers + gNumExtraRacers; i++) {
        if ((gMode == 2 || gMode == 7 || (gModeFlags & 8)) && gRacers[i].f440 >= 1000)
            continue;
        x = cx + w * ((gRacers[i].x >> 5) - x0) / dx;
        y = cy - h * ((gRacers[i].z >> 5) - y0) / dz;
        c = gRacers[i].f4B2;
        if (gRacers[i].f496 & 0x60) {
            r[0] = gSinTable[(gFrameCount & 0x3F) << 6] / 96;
            r[1] = (gRacers[i].f496 & 0x20) ? r[0] & 0xFFF : -r[0] & 0xFFF;
            DrawSpriteRotated(x, y, 10, 10, 0, r[1], gCharacterIcons[c].u, gCharacterIcons[c].v, 0x2F, 0x2F, 0x80, 0x80, 0x80,
                          gCharacterIcons[c].clut, 0, 0x60);
        } else {
            if (i < gNumCameras) {
                if (gRaceTime % 150 >= 75)
                    continue;
                r[0] = 5;
                r[1] = 10;
            } else {
                r[0] = 4;
                r[1] = 8;
            }
            DrawTriangle(x, y, gRacers[i].fE, gCharacterIcons[c].f7, gCharacterIcons[c].f8, gCharacterIcons[c].f9, r[0], r[1]);
        }
    }
    if (D_800B07E6 != 0 && D_800B0EBC != 0 && !(gCourseFlags[D_800B0E38][D_800B0E32][0] & 4)) {
        m = &D_800AC9C0[gCourse];
        s = gSinTable[(gFrameCount % 33) << 6];
        if (D_800E1B84[D_800B068F + 0x30].f0 == 1) {
            q = &D_800D1C78[D_800B068F];
            DrawSpriteRotated(cx + w * (q->x - x0) / dx,
                          cy - h * (q[1].pad - y0) / dz, m->w * (short)s / 65536, m->h * (short)s / 65536,
                          0, 0, m->u, m->v, m->w - 1, m->h - 1, 0x80, 0x80, 0x80, m->f4, m->f5, 0x60);
        }
        if ((gFrameCount - gTicks) / 33 < gFrameCount / 33) {
        again:
                D_800B068F = (D_800B068F + 1) % D_800B0EBC;
            if (D_800E2184[D_800B068F].f0 == 2) goto again;
        }
    }
    if (gMode == 0x14) {
        r[0] = (gSinTable[(gFrameCount & 0x3F) << 6] / 96) & 0xFFF;
        DrawSpriteRotated(cx + w * ((gChicken >> 5) - x0) / dx, cy - h * ((D_800CB660 >> 5) - y0) / dz, 9, 9, 0, r[0],
                      0xE0, 0x60, 0x1F, 0x1F, 0x80, 0x80, 0x80, gMode, 7, 0x60);
    }
    if (D_800ACB3A[gCourse].flags & 2)
        DrawSprite(cx, cy, a, b, w, h, 0x80, 0x80, 0x80, 5, (b >> 6) * 4 + (a >> 6), 0x60);
}
