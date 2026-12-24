#include "common.h"
/* DrawProgressBar - draws the race-progress bar (tracks without a map picture; sibling of DrawMiniMap):
 * every racer's marker at its lap progress (f490 * 128 + f4A8) along a 256-pixel line, the next
 * checkpoint marker (cycled every 33 frames), the level-20 target, and the start/finish ticks
 * (D_800B0C90[], up to two) with black/white flag stripes in mode 3. */
typedef struct { u8 pad[10]; u8 u, v, clut, on; u8 pad2[6]; } Icon;
typedef struct { u8 u, v, w, h, f4, f5; } Marker;
typedef struct { short f0; char pad[30]; } Cell;
typedef struct {
    char pad0[0x440];
    short f440;
    char pad442[0x490 - 0x442];
    short f490;
    char pad492[0x496 - 0x492];
    u16 f496;
    char pad498[0x4A8 - 0x498];
    u8 f4A8;
    char pad4A9[0x4B2 - 0x4A9];
    u8 f4B2;
    char pad4B3[0x504 - 0x4B3];
} Player;
extern Icon gCharacterIcons[];
extern Marker D_800AC9C0[];
extern Player gRacers[];
extern int gCourse;
s8 gSplitScreen;
s8 D_800B068F;
extern short gNumRacers, gMode, gNumCameras, D_800B07E6, D_800B0CC8;
extern u16 gModeFlags;
extern int gRaceTime, gFrameCount, gTicks;
extern short gSinTable[];
extern s8 D_800B0EBC, D_800B0E32, D_800B0E38;
extern u8 D_800B0E94;
extern u16 gCourseFlags[][4][4];
extern Cell D_800E1B84[];
extern Cell D_800E2184[];
extern int D_800DD698[];
extern int D_800CB67C;
extern int D_800B0C90[];
void DrawSpriteRotated();
void DrawRect();

void DrawProgressBar(void) {
    short pos[2];
    short r[2];
    short cx;
    int cy;
    short i;
    Player *p;
    Marker *m;
    u16 s;
    short y;
    short x;

    cx = 0x80;
    cy = 0x1E;
    if (gSplitScreen == 1)
        cy = 0x78;
    p = gRacers;
    for (i = 0; i < gNumRacers; i++, p++) {
        if (gMode == 2 && p->f440 >= 1000)
            continue;
        if (p->f496 & 0x60) {
            r[0] = gSinTable[(gFrameCount & 0x3F) << 6] / 96;
            r[1] = (p->f496 & 0x20) ? r[0] & 0xFFF : -r[0] & 0xFFF;
            x = cx + ((p->f490 << 7) + p->f4A8 << 8) / (D_800B0CC8 << 7);
            DrawSpriteRotated(x, cy, 10, 10, 0, r[1],
                          gCharacterIcons[p->f4B2].u, gCharacterIcons[p->f4B2].v, 0x2F, 0x2F, 0x80, 0x80, 0x80,
                          gCharacterIcons[p->f4B2].clut, 0, 0x60);
        } else if (i < gNumCameras && D_800B0CC8 != 0) {
            if (gRaceTime % 150 >= 75)
                continue;
            x = cx + ((p->f490 << 7) + p->f4A8 << 8) / (D_800B0CC8 << 7);
            if (gSplitScreen != 0) {
                if (i == 0) {
                    y = cy;
                    r[0] = 4;
                } else {
                    y = cy - 1;
                    r[0] = 1;
                }
            } else {
                y = cy;
                r[0] = 0;
            }
            DrawSpriteRotated(x, y, 8, 8, r[0], 0,
                          gCharacterIcons[p->f4B2].u, gCharacterIcons[p->f4B2].v, 0x2F, 0x2F, 0x80, 0x80, 0x80,
                          gCharacterIcons[p->f4B2].clut, 0, 0x60);
        }
    }
    if (D_800B07E6 != 0 && D_800B0EBC != 0 && !(gCourseFlags[D_800B0E38][D_800B0E32][0] & 4)) {
        m = &D_800AC9C0[gCourse];
        s = gSinTable[(gFrameCount % 33) << 6];
        if (D_800E1B84[D_800B068F + 0x30].f0 == 1) {
            x = cx + (D_800DD698[D_800B068F] << 8) / (D_800B0CC8 << 7);
            y = cy;
            DrawSpriteRotated(x, y, m->w * (short)s / 65536,
                          m->h * (short)s / 65536, 0, 0, m->u, m->v, m->w - 1, m->h - 1, 0x80, 0x80, 0x80, m->f4,
                          m->f5, 0x60);
        }
        if ((gFrameCount - gTicks) / 33 < gFrameCount / 33) {
        again:
            D_800B068F = (D_800B068F + 1) % D_800B0EBC;
            if (D_800E2184[D_800B068F].f0 == 2)
                goto again;
        }
    }
    if (gMode == 0x14 && D_800CB67C != -1) {
        r[0] = (gSinTable[(gFrameCount & 0x3F) << 6] / 96) & 0xFFF;
        DrawSpriteRotated(cx + (short)((D_800CB67C << 8) / (D_800B0CC8 << 7)), cy, 9, 9, 0, r[0], 0xE0, 0x60, 0x1F,
                      0x1F, 0x80, 0x80, 0x80, gMode, 7, 0x60);
    }
    pos[1] = -1;
    pos[0] = -1;
    for (i = 0; i < (s8)D_800B0E94; i++)
        pos[i] = cx + (D_800B0C90[i] << 8) / (D_800B0CC8 << 7);
    if (pos[0] != -1) {
        if (gMode == 3 && (gModeFlags & 4)) {
            y = cy;
            DrawRect(pos[0] - 3, y - 3, 3, 2, 0xFF, 0xFF, 0xFF);
            DrawRect(pos[0] - 3, y + 1, 3, 2, 0xFF, 0xFF, 0xFF);
            DrawRect(pos[0] - 3, y - 5, 3, 10, 0, 0, 0);
            DrawRect(pos[0], y - 3, 3, 2, 0, 0, 0);
            DrawRect(pos[0], y + 1, 3, 2, 0, 0, 0);
            DrawRect(pos[0], y - 5, 3, 10, 0xFF, 0xFF, 0xFF);
        } else {
            DrawRect(pos[0] - 2, cy - 5, 4, 10, 0, 0, 0);
        }
    }
    if (pos[1] != -1) {
        if (gMode == 3 && !(gModeFlags & 4)) {
            y = cy;
            DrawRect(pos[1] - 3, y - 3, 3, 2, 0, 0, 0);
            DrawRect(pos[1] - 3, y + 1, 3, 2, 0, 0, 0);
            DrawRect(pos[1] - 3, y - 5, 3, 10, 0xFF, 0xFF, 0xFF);
            DrawRect(pos[1], y - 3, 3, 2, 0xFF, 0xFF, 0xFF);
            DrawRect(pos[1], y + 1, 3, 2, 0xFF, 0xFF, 0xFF);
            DrawRect(pos[1], y - 5, 3, 10, 0, 0, 0);
        } else {
            DrawRect(pos[1] - 2, cy - 6, 4, 10, 0, 0, 0);
        }
    }
    DrawRect(cx & 0xFFFF, cy - 2, 0x100, 4, 0, 0, 0);
}
