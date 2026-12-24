#include "common.h"
/* DrawItemCounters - draws the racer's item counters on the HUD (each row only if the options grid cell
 * enables it): the lap/goal counter with its icon, the held weapon count with the weapon's icon
 * (scaled to fit) and the track bonus count with a pulsing track icon; rows stack upwards. */
typedef struct { u8 pad[6]; u16 flags; } Cell;
typedef struct { u8 u, v, w, h, cx, cy, scale, pad; } Icon;
typedef struct { u8 u, v, w, h, cx, cy; } Icon6;
typedef struct {
    u8 pad000[0x4AC];
    u8 f4AC, f4AD, f4AE;
    u8 pad4AF[0x45];
    u8 item;                /* 0x4F4 */
} Racer;
extern Cell gBestTimes[9][4];
extern s8 D_800B0E32;
extern s8 D_800B0E38;
extern char gTextBuf[];
extern char D_800B06E0[];
extern s8 D_800B0B60;
extern s8 D_800B0A52;
extern s8 D_800B0EBC;
extern short D_800B0B90;
extern Icon D_800AC1B8[];
extern Icon6 D_800AC9C0[];
extern int gCourse;
extern int gFrameCount;
extern short gSinTable[];
extern int sprintf(char *, char *, ...);
extern int DrawText(char *, int, int, int, int, int, int);
extern int DrawSpriteRotated(int, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int);

void DrawItemCounters(Racer *r) {
    short y;
    short k;
    Icon6 *t;
    short s;

    y = 0xD2;
    if (!(gBestTimes[D_800B0E38][D_800B0E32].flags & 8)) {
        sprintf(gTextBuf, D_800B06E0, D_800B0B60 - r->f4AD);
        DrawText(gTextBuf, 0x30, y, 0, 1, 7, 0x60);
        DrawSpriteRotated(0x30, y - 0x10, 14, 14, 0, 0, 0xC0, 0x80, 0x37, 0x37, 0x80, 0x80, 0x80, 0x15, 0xB, 0x60);
        y -= 0x2D;
    }
    if (!(gBestTimes[D_800B0E38][D_800B0E32].flags & 0x10)) {
        k = (s8)r->item;
        sprintf(gTextBuf, D_800B06E0, D_800B0A52 - r->f4AE);
        DrawText(gTextBuf, 0x30, y, 0, 1, 6, 0x60);
        DrawSpriteRotated(0x30, y - 0x10, D_800AC1B8[k].w * 56 / (D_800AC1B8[k].scale * 4),
                      D_800AC1B8[k].h * 56 / (D_800AC1B8[k].scale * 4), 0, D_800B0B90,
                      D_800AC1B8[k].u, D_800AC1B8[k].v, D_800AC1B8[k].w - 1, D_800AC1B8[k].h - 1,
                      0x80, 0x80, 0x80, D_800AC1B8[k].cx, D_800AC1B8[k].cy, 0x60);
        y -= 0x2D;
    }
    if (!(gBestTimes[D_800B0E38][D_800B0E32].flags & 4)) {
        t = &D_800AC9C0[gCourse];
        s = gSinTable[(gFrameCount % 33) << 6];
        sprintf(gTextBuf, D_800B06E0, D_800B0EBC - r->f4AC);
        DrawText(gTextBuf, 0x30, y, 0, 1, 5, 0x60);
        DrawSpriteRotated(0x30, y - 0x10, t->w * s / 49152, t->h * s / 49152, 0, 0, t->u, t->v, t->w - 1, t->h - 1,
                      0x80, 0x80, 0x80, t->cx, t->cy, 0x60);
    }
}
