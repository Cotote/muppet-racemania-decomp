#include "common.h"
/* InitViewRects - clears five small byte tables and sets up the 5 screen windows (full, top half,
 * bottom half, left half, right half): corners, then centre and size for each. */
typedef struct { short x0, y0, x1, y1, cx, cy, w, h; } Win;
extern u8 D_800E0C00[], D_800E37D8[], D_800E1B20[], D_800B0E18[], D_800B0AD8[];
extern Win D_800D7378[];
short D_800B07FA;
short D_800B07FC;

void InitViewRects(void) {
    short i;
    for (i = 0; i < 16; i++) D_800E0C00[i] = 0;
    for (i = 0; i < 16; i++) D_800E37D8[i] = 0;
    for (i = 0; i < 16; i++) D_800E1B20[i] = 0;
    for (i = 0; i < 8; i++) D_800B0E18[i] = 0;
    for (i = 0; i < 4; i++) D_800B0AD8[i] = 0;
    D_800B07FA = 0;
    D_800B07FC = 0;
    D_800D7378[0].x0 = 0;
    D_800D7378[0].y0 = 0;
    D_800D7378[0].x1 = 0x1FF;
    D_800D7378[0].y1 = 0xEF;
    D_800D7378[1].x0 = 0;
    D_800D7378[1].y0 = 0;
    D_800D7378[1].x1 = 0x1FF;
    D_800D7378[1].y1 = 0x77;
    D_800D7378[2].x0 = 0;
    D_800D7378[2].y0 = 0x78;
    D_800D7378[2].x1 = 0x1FF;
    D_800D7378[2].y1 = 0xEF;
    D_800D7378[3].x0 = 0;
    D_800D7378[3].y0 = 0;
    D_800D7378[3].x1 = 0xFF;
    D_800D7378[3].y1 = 0xEF;
    D_800D7378[4].x0 = 0x100;
    D_800D7378[4].y0 = 0;
    D_800D7378[4].x1 = 0x1FF;
    D_800D7378[4].y1 = 0xEF;
    for (i = 0; i < 5; i++) {
        D_800D7378[i].cx = (D_800D7378[i].x0 + D_800D7378[i].x1 + 1) / 2;
        D_800D7378[i].cy = (D_800D7378[i].y0 + D_800D7378[i].y1 + 1) / 2;
        D_800D7378[i].w = D_800D7378[i].x1 - D_800D7378[i].x0 + 1;
        D_800D7378[i].h = D_800D7378[i].y1 + D_800D7378[i].y0 + 1;
    }
}
