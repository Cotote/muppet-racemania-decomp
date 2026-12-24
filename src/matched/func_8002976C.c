#include "common.h"
/* DrawRacerReflection - draws a racer's mirror image (reflection plane f39C on z for type 0, on x for type 2):
 * mirrors the position, sets the distance LOD f4B4, saves the three model matrices, flips one row of
 * each, draws (DrawRacerBody / DrawRacerModel) if on screen, then restores everything.
 * Notes: the row flip is a sign-token macro (+x copies as lhu/sh, -x negates); `if/else` with a store in
 * each arm (cross-jumped into one sb) keeps the f4B4 re-reads; the saved coordinates are a stack array. */
typedef struct {
    int x, y, z;          /* 0x00 */
    short fC, fE, f10;
    unsigned short f12;
    char pad14[0x18C - 0x14];
    MATRIX m[3];          /* 0x18C */
    char pad1EC[0x330 - 0x1EC];
    int f330;
    char pad334[0x340 - 0x334];
    int f340;
    char pad344[0x39C - 0x344];
    int f39C;
    char pad3A0[0x4B4 - 0x3A0];
    unsigned char f4B4;
    char pad4B5[0x4C2 - 0x4B5];
    unsigned char f4C2;
} Player;
typedef struct { char pad0[0x28]; int x, y, z; } Cam;
extern Cam *gCamera;
extern int gCourse;
extern MATRIX D_800D72F0;
extern MATRIX D_800D7310;
extern MATRIX D_800D7330;
short IsRacerOnScreen(Player *);
void DrawRacerBody(Player *, int);
void DrawRacerModel(Player *, int);

#define Flip(M, a, b, c) \
    ((M)->m[0][0] = a(M)->m[0][0], (M)->m[0][1] = a(M)->m[0][1], (M)->m[0][2] = a(M)->m[0][2], \
     (M)->m[1][0] = b(M)->m[1][0], (M)->m[1][1] = b(M)->m[1][1], (M)->m[1][2] = b(M)->m[1][2], \
     (M)->m[2][0] = c(M)->m[2][0], (M)->m[2][1] = c(M)->m[2][1], (M)->m[2][2] = c(M)->m[2][2])

void DrawRacerReflection(Player *p) {
    int sv[2];
    int dx, dy, dz, d;
    int v;

    switch (p->f4C2) {
    case 0:
        sv[0] = p->z;
        sv[1] = p->f340;
        p->f12 = 0;
        p->z = p->f39C - (p->z - p->f39C);
        p->f340 = p->f39C - (p->f340 - p->f39C);
        dx = (p->x - gCamera->x) >> 10;
        dy = (p->y - gCamera->y) >> 10;
        dz = (p->z - gCamera->z) >> 10;
        d = dx * dx + dy * dy + dz * dz;
        if (d > 0x24000)
            p->f4B4 = 32;
        else
            p->f4B4 = d / 4608;
        if (gCourse == 0x1E)
            v = p->f4B4 < 32;
        else
            v = p->f4B4 < 16;
        if (v && IsRacerOnScreen(p))
            p->f12 |= 0x4001;
        p->f12 |= 0x8000;
        D_800D72F0 = p->m[0];
        D_800D7310 = p->m[1];
        D_800D7330 = p->m[2];
        Flip(&p->m[0], +, +, -);
        Flip(&p->m[1], +, +, -);
        Flip(&p->m[2], +, +, -);
        if (p->f4B4 < 16 && IsRacerOnScreen(p)) {
            DrawRacerBody(p, 1);
            DrawRacerModel(p, 1);
        }
        p->z = sv[0];
        p->f340 = sv[1];
        break;
    case 2:
        sv[0] = p->x;
        sv[1] = p->f330;
        p->f12 = 0;
        p->x = p->f39C - (p->x - p->f39C);
        p->f330 = p->f39C - (p->f330 - p->f39C);
        dx = (p->x - gCamera->x) >> 10;
        dy = (p->y - gCamera->y) >> 10;
        dz = (p->z - gCamera->z) >> 10;
        d = dx * dx + dy * dy + dz * dz;
        if (d > 0x24000)
            p->f4B4 = 32;
        else
            p->f4B4 = d / 4608;
        if (gCourse == 0x1E)
            v = p->f4B4 < 32;
        else
            v = p->f4B4 < 16;
        if (v && IsRacerOnScreen(p))
            p->f12 |= 0x4001;
        p->f12 |= 0x8000;
        D_800D72F0 = p->m[0];
        D_800D7310 = p->m[1];
        D_800D7330 = p->m[2];
        Flip(&p->m[0], -, +, +);
        Flip(&p->m[1], -, +, +);
        Flip(&p->m[2], -, +, +);
        if (p->f4B4 < 16 && IsRacerOnScreen(p)) {
            DrawRacerBody(p, 1);
            DrawRacerModel(p, 1);
        }
        p->x = sv[0];
        p->f330 = sv[1];
        break;
    default:
        return;
    }
    p->m[0] = D_800D72F0;
    p->m[1] = D_800D7310;
    p->m[2] = D_800D7330;
}
