#include "names.h"
typedef struct { short x0, y0, x1, y1, cx, cy, f0C, f0E; } ViewRect;
extern short D_800B0A80;
extern short D_800B0E80;
extern short D_800B0E88;
extern short gViewX0;
extern short gViewY0;
extern short gViewX1;
extern short gViewY1;
extern short D_800B0F34;

void SetViewRect(ViewRect *r) {
    gViewX0 = r->x0;
    gViewY0 = r->y0;
    gViewX1 = r->x1;
    gViewY1 = r->y1;
    D_800B0E80 = r->cx;
    D_800B0E88 = r->cy;
    D_800B0F34 = r->f0C;
    D_800B0A80 = r->f0E;
}
