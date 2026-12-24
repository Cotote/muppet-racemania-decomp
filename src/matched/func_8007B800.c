#include "common.h"
/* MakeMatrixZY (MakeMatrixZY) is deliberately not declared here: the original called it undeclared, so GCC takes it to return
 * int, and that decides which register the second product of the x/y rows gets. */
typedef struct { int x, y, z; } P3;
typedef struct { short n; short pad; P3 e[1]; } P3Tbl;
typedef struct { short x, y, z; } SV;
typedef struct {
    int x;              /* 0x00 */
    int f4;             /* 0x04 */
    int z;              /* 0x08 */
    SV v[4];            /* 0x0C */
    u8 f24, f25, f26, f27, f28;
    u8 pad29;
    u8 f2A, f2B;
    short f2C;
    short pad2E;
} Obj;
typedef struct { short a, b; } AB;
typedef struct { u8 pad[8]; short f8, fA, fC; } Cam;
extern Obj gDecals[];
extern AB D_800AC168[];
extern P3Tbl *gLevelSections[];
extern Cam *gGroundFace;
extern int gGroundY;
extern short gAimPitch, gAimYaw;
s8 D_800B0B60;
s8 D_800B0EBC;
s8 D_800B0B98;
s8 D_800B0A52;
extern void QueryGround(int, int, int);
extern void AimAt(int, int, int);

void InitPadDecals(void) {
    MATRIX m;
    short i, t;
    short n;
    short base;
    int size;
    short pass;
    P3Tbl *tbl;
    P3 *p;
    Obj *o;
    short k;
    for (i = 0; i < 192; i++)
        gDecals[i + 6].f2A = 0;
    size = 8;
    base = 0;
    tbl = gLevelSections[21];
    pass = 2;
    if (D_800B0B60 == 0)
        goto next;
again:
    if (tbl != 0) {
        p = tbl->e;
        o = &gDecals[base + 6];
        n = tbl->n;
        k = size;
        for (i = base; i < base + n; i++, p++, o++) {
            o->x = p->x << 5;
            o->z = p->z << 5;
            QueryGround(o->x, p->y << 5, o->z);
            if (gGroundFace != 0) {
                o->f4 = gGroundY;
                AimAt(gGroundFace->f8, gGroundFace->fA, gGroundFace->fC);
                MakeMatrixZY(gAimPitch, gAimYaw, &m);
                for (t = 0; t < 4; t++) {
                    o->v[t].x = (D_800AC168[t].a * k / 16 * m.m[0][0] + D_800AC168[t].b * k / 16 * m.m[0][2]) >> 12;
                    o->v[t].y = (D_800AC168[t].a * k / 16 * m.m[1][0] + D_800AC168[t].b * k / 16 * m.m[1][2]) >> 12;
                    o->v[t].z = (D_800AC168[t].a * k / 16 * m.m[2][0] + D_800AC168[t].b * k / 16 * m.m[2][2]) >> 12;
                }
                o->f24 = 0xA0;
                o->f25 = 0x20;
                o->f27 = 0x20;
                o->f28 = 0x14;
                o->f2B = 0x80;
                o->f2C = 0x40;
                o->f26 = 0;
                o->f2A = 1;
            }
        }
    }
next:
    if (pass == 2) {
        if (D_800B0EBC != 0 && D_800B0B98 != 0) {
            size = 7;
            tbl = gLevelSections[14];
            base = 48;
            pass = 1;
            goto again;
        }
        pass = 1;
    }
    if (pass == 1 && D_800B0A52 != 0) {
        size = 4;
        tbl = gLevelSections[20];
        base = 64;
        pass = 0;
        goto again;
    }
}
